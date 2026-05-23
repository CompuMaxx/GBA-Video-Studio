// GBA Video Player - Main entry point
// Mode 3 single-buffer + YUV -> RGB555 + strip inter-frame diff decode
// + unified codebook vector quantization

#include "gba/gba.h"
#include <string.h>

#include "gba_video.h"
#include "video_data.h"
#include "video_renderer.h"
#include "video_decoder.h"
#include "audio_data.h"
#include "sound.h"

static volatile u32  sVbl         = 0;
static volatile u32  sAcc         = 0;
static volatile bool8 sShouldCopy = FALSE;
static volatile bool8 sForceAudioSync = TRUE;
static bool8 sFreePlayMode        = FALSE;
static bool8 sControlsEnabled     = TRUE;
static bool8 sPaused              = FALSE;
static bool8 sAudioMuted          = FALSE;
static u16 sPrevKeys              = 0;

static s32 sFrame        = 0;
static u16 sDelayedFrame = 0;

#define SEEK_SECONDS(sec) ((sec) * VIDEO_FPS / 10000)

// LCD_FPS = 59.7275 * 10000 (GBA screen refresh rate scaled by 10000)
#define LCD_FPS 597275

// INTR_CHECK is defined in gba/defines.h as (*(u16 *)0x3007FF8)
// VBlankIntrWait polls this — the handler must set the matching bit here.

// VBlank interrupt handler
// Must acknowledge both REG_IF and INTR_CHECK for VBlankIntrWait to work.
IWRAM_CODE void VBlankIntrHandler(void) {
    ++sVbl;
    sAcc += VIDEO_FPS;

    if (sAcc >= LCD_FPS) {
        sDelayedFrame += sShouldCopy & 1;
        sShouldCopy = TRUE;
        sAcc -= LCD_FPS;
    }

    // Acknowledge interrupt in both hardware register and BIOS flag
    REG_IF      = INTR_FLAG_VBLANK;
    INTR_CHECK |= INTR_FLAG_VBLANK;
}

IWRAM_CODE void RunVideoPlayer(void) {
    // Initialize audio playback
    SoundInit();
    VideoDecoder_reset_codebook();
    sForceAudioSync = TRUE;

    while (TRUE) { // main display loop
        const u8 *frameData = video_data + frame_offsets[sFrame];

        // Render current frame into EWRAM buffer
        VideoRenderer_render_frame(frameData);

        // Wait until it's time to display the next frame
        while (!sShouldCopy && !sFreePlayMode) {
            if (VideoDecoder_is_rgb555_codebook_preloaded()) {
                VBlankIntrWait();
                continue;
            }
            if (VideoDecoder_get_next_i_frame() == -1) {
                VideoDecoder_find_next_i_frame(video_data, sFrame + 1);
                if (!sShouldCopy)
                    VBlankIntrWait();
                continue;
            }
            VideoDecoder_preload_codebook(video_data + frame_offsets[VideoDecoder_get_next_i_frame()]);
        }
        sShouldCopy = FALSE;

        // DMA copy EWRAM buffer to VRAM
        DmaCopy32(3, VideoRenderer_get_buffer(), (void *)VRAM,
                  DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(u16));

#ifdef I_FRAME_AUDIO_OFFSET_COUNT
        if (sDelayedFrame || sForceAudioSync) {
            if (!sAudioMuted) {
                // Resync audio from the current frame's audio offset
                const u8 *audioPtr = audio_data + frame_audio_offsets[sFrame];
                SoundPlay(audioPtr);
            } else {
                SoundStop();
            }
            sForceAudioSync = FALSE;
            sDelayedFrame = 0;
        }
#endif

        sFrame++;
        if (sFrame >= VIDEO_FRAME_COUNT) {
            sFrame = 0;
            SoundStop();
            VideoDecoder_reset_codebook();
            sForceAudioSync = TRUE; // restart audio on loop
        }

        REG_KEYINPUT; // latch keys
        u16 keys = ~REG_KEYINPUT & KEY_MASK_ALL;
        u16 pressed = keys & ~sPrevKeys;

        // SELECT: toggle control lock
        if (pressed & KEY_SELECT) {
            sControlsEnabled = !sControlsEnabled;
        }

        if (!sControlsEnabled) {
            sPrevKeys = keys;
            continue;
        }

        // START or A: toggle pause/resume
        if (pressed & (KEY_START | KEY_A)) {
            sPaused = !sPaused;
            if (sPaused) {
                SoundStop();
                sForceAudioSync = TRUE;
            } else if (!sAudioMuted) {
                sForceAudioSync = TRUE;
            }
        }

        // B: toggle audio mute
        if (pressed & KEY_B) {
            sAudioMuted = !sAudioMuted;
            if (sAudioMuted) {
                SoundStop();
            } else {
                sForceAudioSync = TRUE;
            }
        }

        if (sPaused) {
            while (TRUE) {
                VBlankIntrWait();
                REG_KEYINPUT;
                keys = ~REG_KEYINPUT & KEY_MASK_ALL;
                pressed = keys & ~sPrevKeys;

                if (pressed & (KEY_START | KEY_A)) {
                    sPaused = FALSE;
                    if (!sAudioMuted)
                        sForceAudioSync = TRUE;
                    sPrevKeys = keys;
                    break;
                }

                if (pressed & KEY_B) {
                    sAudioMuted = !sAudioMuted;
                    if (sAudioMuted)
                        SoundStop();
                    else
                        sForceAudioSync = TRUE;
                }

                if (pressed & KEY_SELECT) {
                    sControlsEnabled = !sControlsEnabled;
                }

                sPrevKeys = keys;
            }

            continue;
        }

        // RIGHT: fast forward 3 seconds
        if (keys & KEY_RIGHT) {
            SoundStop();
            sFrame += SEEK_SECONDS(3);
            if (sFrame >= VIDEO_FRAME_COUNT)
                sFrame = 0;
            while (!VideoDecoder_is_i_frame(video_data + frame_offsets[sFrame])) {
                sFrame++;
                if (sFrame >= VIDEO_FRAME_COUNT)
                    sFrame = 0;
            }
            VideoDecoder_reset_codebook();
            sForceAudioSync = TRUE;
            sPrevKeys = keys;
            continue;
        }

        // LEFT: rewind 3 seconds
        if (keys & KEY_LEFT) {
            SoundStop();
            sFrame -= SEEK_SECONDS(3);
            if (sFrame <= 0)
                sFrame = 0;
            while (!VideoDecoder_is_i_frame(video_data + frame_offsets[sFrame])) {
                if (sFrame == 0)
                    break;
                sFrame--;
            }
            VideoDecoder_reset_codebook();
            sForceAudioSync = TRUE;
        }

        sPrevKeys = keys;
    }
}

int main(void) {
    REG_DISPCNT = DISPCNT_MODE_3 | DISPCNT_BG2_ON;

    // Set up VBlank interrupt using the GBA BIOS interrupt dispatcher.
    // The BIOS ISR at 0x3007FFC is called on any interrupt; it reads REG_IE,
    // calls our handler, then returns. We must also enable DISPSTAT and REG_IE.
    INTR_VECTOR   = VBlankIntrHandler; // 0x3007FFC — BIOS jumps here on IRQ
    REG_DISPSTAT |= DISPSTAT_VBLANK_INTR;
    REG_IE        = INTR_FLAG_VBLANK;
    REG_IME       = 1;

    // Initialize video renderer (also initializes decoder)
    VideoRenderer_init();

    RunVideoPlayer();

    return 0;
}
