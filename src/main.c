// main.c
#include "gba/gba.h"
#include <string.h>
#include "gba_video.h"
#include "video_data.h"
#include "video_renderer.h"
#include "video_decoder.h"
#include "audio_data.h"
#include "sound.h"
#include "debug.h"

#if AUDIO_FORMAT == 1
#include "adpcm_decoder.h"
#endif


static volatile u32   sVbl            = 0;
static volatile u32   sAcc            = 0;
static volatile bool8 sShouldCopy     = FALSE;
static volatile bool8 sForceAudioSync = TRUE;
static bool8 sAudioMuted              = FALSE;
static u16   sPrevKeys                = 0;
static s32   sFrame                   = 0;
#if AUDIO_FORMAT != 1
static u16   sDelayedFrame            = 0;
#endif
#if AUDIO_FORMAT != 1
static bool8 sControlsEnabled         = TRUE;
static bool8 sPaused                  = FALSE;
#endif

#if AUDIO_FORMAT != 1
#define SEEK_SECONDS(sec) ((sec) * VIDEO_FPS / 10000)
#endif
#define LCD_FPS 597275

IWRAM_CODE void VBlankIntrHandler(void) {
    u32 flags = REG_IF;

    if (flags & INTR_FLAG_VBLANK) {
        ++sVbl;
        sAcc += VIDEO_FPS;
        if (sAcc >= LCD_FPS) {
#if AUDIO_FORMAT != 1
            sDelayedFrame += sShouldCopy & 1;
#endif
            sShouldCopy = TRUE;
            sAcc -= LCD_FPS;
        }
        REG_IF = INTR_FLAG_VBLANK;
        INTR_CHECK |= INTR_FLAG_VBLANK;
    }

#if AUDIO_FORMAT == 1
    if (flags & INTR_FLAG_TIMER1) {
        AdpcmDecoder_timer1_isr();
        REG_IF = INTR_FLAG_TIMER1;
        INTR_CHECK |= INTR_FLAG_TIMER1;
    }
#endif

    if (flags & INTR_FLAG_DMA1) {
        REG_IF = INTR_FLAG_DMA1;
    }
}

void RunVideoPlayer(void) {
    SoundInit();
    VideoDecoder_reset_codebook();
    sForceAudioSync = TRUE;
    // ADPCM: seek and SoundResumeTimer fire on the first frame
    // via sForceAudioSync, syncing to exact frame 0.

    while (TRUE) {
        const u8 *frameData = video_data + frame_offsets[sFrame];

        VideoRenderer_render_frame(frameData);

        while (!sShouldCopy) {
            if (VideoDecoder_is_rgb555_codebook_preloaded()) {
                VBlankIntrWait();
                continue;
            }
            s32 next = VideoDecoder_get_next_i_frame();
            if (next == -1) {
                VideoDecoder_find_next_i_frame(video_data, sFrame + 1);
                if (!sShouldCopy)
                    VBlankIntrWait();
                continue;
            }
            VideoDecoder_preload_codebook(video_data + frame_offsets[next]);
        }
        sShouldCopy = FALSE;

        DmaCopy32(3, VideoRenderer_get_buffer(), (void *)VRAM,
                  DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(u16));

#ifdef FRAME_AUDIO_OFFSET_COUNT
        if (sForceAudioSync
#if AUDIO_FORMAT != 1
            || sDelayedFrame
#endif
        ) {
            if (!sAudioMuted) {
#if AUDIO_FORMAT == 0
                SoundPlay(audio_data + frame_audio_offsets[sFrame]);
#elif AUDIO_FORMAT == 1
                if (sForceAudioSync) {
                    AdpcmDecoder_seek(frame_audio_offsets[sFrame]);
                    VBlankIntrWait();
                    SoundResumeTimer();
                }
#endif
            } else {
                SoundStop();
            }
            sForceAudioSync = FALSE;
#if AUDIO_FORMAT != 1
            sDelayedFrame   = 0;
#endif
        }
#endif

        sFrame++;
        if (sFrame >= VIDEO_FRAME_COUNT) {
            sFrame = 0;
            SoundStop();
            VideoDecoder_reset_codebook();
            sForceAudioSync = TRUE;
            // sForceAudioSync will fire seek+resume on the first frame of the loop.
        }

        // Controls
        REG_KEYINPUT;
        u16 keys    = ~REG_KEYINPUT & KEY_MASK_ALL;

#if AUDIO_FORMAT != 1   // All interactive controls disabled for ADPCM:
                        // the IMA predictor accumulates state from the stream
                        // start and cannot be rewound or interrupted without
                        // corrupting audio. Pause/mute both require a seek or
                        // timer restart, which breaks predictor state.

        u16 pressed = keys & ~sPrevKeys;

        if (pressed & KEY_SELECT) sControlsEnabled = !sControlsEnabled;
        if (!sControlsEnabled) { sPrevKeys = keys; continue; }

        if (pressed & (KEY_START | KEY_A)) {
            sPaused = !sPaused;
            if (sPaused) { SoundStop(); sForceAudioSync = TRUE; }
            else if (!sAudioMuted) sForceAudioSync = TRUE;
        }
        if (pressed & KEY_B) {
            sAudioMuted = !sAudioMuted;
            if (sAudioMuted) SoundStop(); else sForceAudioSync = TRUE;
        }

        if (sPaused) {
            while (TRUE) {
                VBlankIntrWait();
                REG_KEYINPUT;
                keys    = ~REG_KEYINPUT & KEY_MASK_ALL;
                pressed = keys & ~sPrevKeys;
                if (pressed & (KEY_START | KEY_A)) {
                    sPaused = FALSE;
                    if (!sAudioMuted) sForceAudioSync = TRUE;
                    sPrevKeys = keys; break;
                }
                if (pressed & KEY_B) {
                    sAudioMuted = !sAudioMuted;
                    if (sAudioMuted) SoundStop(); else sForceAudioSync = TRUE;
                }
                if (pressed & KEY_SELECT) sControlsEnabled = !sControlsEnabled;
                sPrevKeys = keys;
            }
            continue;
        }

        if (keys & KEY_RIGHT) {
            SoundStop();
            sShouldCopy = FALSE;
            sFrame += SEEK_SECONDS(3);
            if (sFrame >= VIDEO_FRAME_COUNT) sFrame = 0;
            while (!VideoDecoder_is_i_frame(video_data + frame_offsets[sFrame])) {
                sFrame++;
                if (sFrame >= VIDEO_FRAME_COUNT) sFrame = 0;
            }
            VideoDecoder_reset_codebook();
            VideoDecoder_preload_codebook_blocking(video_data + frame_offsets[sFrame]);
#if AUDIO_FORMAT == 0
            SoundPlay(audio_data + frame_audio_offsets[sFrame]);
#endif
            sForceAudioSync = FALSE;
            sPrevKeys = keys; continue;
        }
        if (keys & KEY_LEFT) {
            SoundStop();
            sShouldCopy = FALSE;
            sFrame -= SEEK_SECONDS(3);
            if (sFrame <= 0) sFrame = 0;
            while (!VideoDecoder_is_i_frame(video_data + frame_offsets[sFrame])) {
                if (sFrame == 0) break;
                sFrame--;
            }
            VideoDecoder_reset_codebook();
            VideoDecoder_preload_codebook_blocking(video_data + frame_offsets[sFrame]);
#if AUDIO_FORMAT == 0
            SoundPlay(audio_data + frame_audio_offsets[sFrame]);
#endif
            sForceAudioSync = FALSE;
        }

#endif  // AUDIO_FORMAT != 1
        sPrevKeys = keys;
    }
}

int main(void) {
    REG_DISPCNT = DISPCNT_MODE_3 | DISPCNT_BG2_ON;
    INTR_VECTOR = VBlankIntrHandler;
    REG_DISPSTAT |= DISPSTAT_VBLANK_INTR;
    REG_IE = INTR_FLAG_VBLANK | INTR_FLAG_DMA1 | INTR_FLAG_TIMER1;
    REG_IME = 1;
    VideoRenderer_init();
    RunVideoPlayer();
    return 0;
}
