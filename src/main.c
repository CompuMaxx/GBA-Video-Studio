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
#if AUDIO_FORMAT == 0
static bool8 sControlsEnabled = TRUE;
#endif
static bool8 sPaused          = FALSE;

#if AUDIO_FORMAT != 1
#define SEEK_SECONDS(sec) ((sec) * VIDEO_FPS / 10000)
#endif
#define LCD_FPS 597275

void VBlankIntrHandler(void) {
    u32 flags = REG_IF;

    if (flags & INTR_FLAG_VBLANK) {
        ++sVbl;
        sAcc += VIDEO_FPS;
        if (sAcc >= LCD_FPS) {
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

    while (TRUE) {
        const u8 *frameData;
        u16 keys;
        u16 pressed;

        /* --- Input handling (top of loop so pause blocks before decode) --- */
        REG_KEYINPUT;
        keys    = ~REG_KEYINPUT & KEY_MASK_ALL;
        pressed = keys & ~sPrevKeys;

#if AUDIO_FORMAT == 0
        /* PCM: full controls — pause, mute, seek, SELECT toggle */
        if (pressed & KEY_SELECT) sControlsEnabled = !sControlsEnabled;
        if (sControlsEnabled) {
            if (pressed & (KEY_START | KEY_A)) {
                sPaused = !sPaused;
                if (sPaused) {
                    SoundStop();
                } else {
                    if (!sAudioMuted) sForceAudioSync = TRUE;
                }
            }
            if (pressed & KEY_B) {
                sAudioMuted = !sAudioMuted;
                if (sAudioMuted) SoundMute(); else SoundUnmute();
            }
        }

        /* Pause loop — freeze frame, keep reading input */
        if (sPaused) {
            sPrevKeys = keys;
            while (TRUE) {
                VBlankIntrWait();
                REG_KEYINPUT;
                keys    = ~REG_KEYINPUT & KEY_MASK_ALL;
                pressed = keys & ~sPrevKeys;
                if (pressed & KEY_SELECT) sControlsEnabled = !sControlsEnabled;
                if (sControlsEnabled) {
                    if (pressed & (KEY_START | KEY_A)) {
                        sPaused = FALSE;
                        if (!sAudioMuted) sForceAudioSync = TRUE;
                        sPrevKeys = keys;
                        break;
                    }
                    if (pressed & KEY_B) {
                        sAudioMuted = !sAudioMuted;
                        if (sAudioMuted) SoundMute(); else SoundUnmute();
                    }
                }
                sPrevKeys = keys;
            }
            continue; /* re-read input at top */
        }

        /* Seek controls (PCM only — ADPCM cannot seek) */
        if (sControlsEnabled) {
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
#ifdef FRAME_AUDIO_OFFSET_COUNT
                SoundPlay(audio_data + frame_audio_offsets[sFrame]);
#endif
                sForceAudioSync = FALSE;
                sPrevKeys = keys;
                continue;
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
#ifdef FRAME_AUDIO_OFFSET_COUNT
                SoundPlay(audio_data + frame_audio_offsets[sFrame]);
#endif
                sForceAudioSync = FALSE;
            }
        }

#elif AUDIO_FORMAT == 1
        /* ADPCM: pause and mute available; seek disabled (predictor is cumulative) */
        if (pressed & (KEY_START | KEY_A)) {
            sPaused = !sPaused;
            if (sPaused) {
                SoundStop();
            } else {
                /* Resume: re-arm DMA and timers from current buffer. */
                if (!sAudioMuted) SoundResumeTimer();
            }
        }
        if (pressed & KEY_B) {
            sAudioMuted = !sAudioMuted;
            if (sAudioMuted) {
                SoundMute();
            } else {
                SoundUnmute();
            }
        }

        /* Pause loop for ADPCM — audio stopped, ADPCM decoder keeps state */
        if (sPaused) {
            sPrevKeys = keys;
            while (TRUE) {
                VBlankIntrWait();
                REG_KEYINPUT;
                keys    = ~REG_KEYINPUT & KEY_MASK_ALL;
                pressed = keys & ~sPrevKeys;
                if (pressed & (KEY_START | KEY_A)) {
                    sPaused = FALSE;
                    if (!sAudioMuted) SoundResumeTimer();
                    sPrevKeys = keys;
                    break;
                }
                if (pressed & KEY_B) {
                    sAudioMuted = !sAudioMuted;
                    if (sAudioMuted) SoundMute(); else SoundUnmute();
                }
                sPrevKeys = keys;
            }
            continue;
        }
#endif
        sPrevKeys = keys;

        /* --- Decode and display current frame --- */
        frameData = video_data + frame_offsets[sFrame];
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

        CpuFastCopy(VideoRenderer_get_buffer(), (void *)VRAM,
                    DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(u16));

#ifdef FRAME_AUDIO_OFFSET_COUNT
        if (sForceAudioSync) {
#if AUDIO_FORMAT == 0
            SoundPlay(audio_data + frame_audio_offsets[sFrame]);
#elif AUDIO_FORMAT == 1
            AdpcmDecoder_seek(frame_audio_offsets[sFrame]);
            VBlankIntrWait();
            SoundResumeTimer();
#endif
            if (sAudioMuted) SoundMute();
            sForceAudioSync = FALSE;
        }
#endif

        sFrame++;
        if (sFrame >= VIDEO_FRAME_COUNT) {
            sFrame = 0;
            SoundStop();
            VideoDecoder_reset_codebook();
            sForceAudioSync = TRUE;
        }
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
