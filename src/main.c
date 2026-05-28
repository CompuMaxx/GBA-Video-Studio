// GBA Video Player - Main entry point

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

#if AUDIO_FORMAT == 2
#include "ulc_decoder.h"
#endif

static volatile u32   sVbl            = 0;
static volatile u32   sAcc            = 0;
static volatile bool8 sShouldCopy     = FALSE;
static volatile bool8 sForceAudioSync = TRUE;
static bool8 sFreePlayMode            = FALSE;
static bool8 sControlsEnabled         = TRUE;
static bool8 sPaused                  = FALSE;
static bool8 sAudioMuted              = FALSE;
static u16   sPrevKeys                = 0;
static s32   sFrame                   = 0;
static u16   sDelayedFrame            = 0;

#define SEEK_SECONDS(sec) ((sec) * VIDEO_FPS / 10000)
#define LCD_FPS 597275

IWRAM_CODE void VBlankIntrHandler(void) {
    u32 flags = REG_IF;
    
    if (flags & INTR_FLAG_VBLANK) {
        ++sVbl;
        sAcc += VIDEO_FPS;
        if (sAcc >= LCD_FPS) {
            sDelayedFrame += sShouldCopy & 1;
            sShouldCopy = TRUE;
            sAcc -= LCD_FPS;
        }
        REG_IF = INTR_FLAG_VBLANK;
        INTR_CHECK |= INTR_FLAG_VBLANK;
    }
    
    // ADPCM: cambiar buffers en VBlank (como en el original)
#if AUDIO_FORMAT == 1
    AdpcmDecoder_vblank();
#endif
    
    if (flags & INTR_FLAG_DMA1) {
        REG_IF = INTR_FLAG_DMA1;
    }
}

void RunVideoPlayer(void) {
    SoundInit();
    VideoDecoder_reset_codebook();
    sForceAudioSync = TRUE;

#if AUDIO_FORMAT == 1
    // Iniciar reproducción ADPCM
    SoundPlayStart();
#endif

    while (TRUE) {
        // Decodificar el siguiente bloque (en el buffer que no suena)
#if AUDIO_FORMAT == 1
        AdpcmDecoder_mixer();
#endif

        const u8 *frameData = video_data + frame_offsets[sFrame];
        VideoRenderer_render_frame(frameData);

        while (!sShouldCopy && !sFreePlayMode) {
            if (VideoDecoder_is_rgb555_codebook_preloaded()) {
                VBlankIntrWait(); continue;
            }
            if (VideoDecoder_get_next_i_frame() == -1) {
                VideoDecoder_find_next_i_frame(video_data, sFrame + 1);
                if (!sShouldCopy) VBlankIntrWait();
                continue;
            }
            VideoDecoder_preload_codebook(
                video_data + frame_offsets[VideoDecoder_get_next_i_frame()]);
        }
        sShouldCopy = FALSE;

        DmaCopy32(3, VideoRenderer_get_buffer(), (void *)VRAM,
                  DISPLAY_WIDTH * DISPLAY_HEIGHT * sizeof(u16));

#ifdef FRAME_AUDIO_OFFSET_COUNT
        if (sDelayedFrame || sForceAudioSync) {
            if (!sAudioMuted) {
#if AUDIO_FORMAT == 0
                SoundPlay(audio_data + frame_audio_offsets[sFrame]);
#elif AUDIO_FORMAT == 1
                Debug_PutWord(50, MIXBUF_SIZE);
                Debug_PutWord(51, TIMER_VALUE);
                Debug_PutWord(52, VIDEO_FPS);
#elif AUDIO_FORMAT == 2
                u32 pcm_offset = UlcGetPcmOffset(frame_audio_offsets[sFrame]);
                SoundPlayPcmOffset(pcm_offset);
#endif
            } else { SoundStop(); }
            sForceAudioSync = FALSE;
            sDelayedFrame   = 0;
        }
#endif

        sFrame++;
        if (sFrame >= VIDEO_FRAME_COUNT) {
            sFrame = 0;
            SoundStop();
#if AUDIO_FORMAT == 1
            // Reiniciar completamente el decoder
            AdpcmDecoder_init();
            AdpcmDecoder_decodeBlock(gMixBuf[0]);
            AdpcmDecoder_decodeBlock(gMixBuf[1]);  // Predecodificar el segundo buffer
            gCurMixBuf = 0;
            SoundPlayStart();  // Reiniciar el DMA
#endif
            VideoDecoder_reset_codebook();
            sForceAudioSync = TRUE;
        }

        REG_KEYINPUT;
        u16 keys    = ~REG_KEYINPUT & KEY_MASK_ALL;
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
            sFrame += SEEK_SECONDS(3);
            if (sFrame >= VIDEO_FRAME_COUNT) sFrame = 0;
            while (!VideoDecoder_is_i_frame(video_data + frame_offsets[sFrame])) {
                sFrame++;
                if (sFrame >= VIDEO_FRAME_COUNT) sFrame = 0;
            }
            VideoDecoder_reset_codebook();
#if AUDIO_FORMAT == 1
            AdpcmDecoder_init();
            AdpcmDecoder_decodeBlock(gMixBuf[0]);
            gCurMixBuf = 0;
            AdpcmDecoder_vblank();
#endif
            sForceAudioSync = TRUE;
            sPrevKeys = keys; continue;
        }
        if (keys & KEY_LEFT) {
            SoundStop();
            sFrame -= SEEK_SECONDS(3);
            if (sFrame <= 0) sFrame = 0;
            while (!VideoDecoder_is_i_frame(video_data + frame_offsets[sFrame])) {
                if (sFrame == 0) break;
                sFrame--;
            }
            VideoDecoder_reset_codebook();
#if AUDIO_FORMAT == 1
            AdpcmDecoder_init();
            AdpcmDecoder_decodeBlock(gMixBuf[0]);
            gCurMixBuf = 0;
            AdpcmDecoder_vblank();
#endif
            sForceAudioSync = TRUE;
        }
        sPrevKeys = keys;
    }
}

int main(void) {
    REG_DISPCNT = DISPCNT_MODE_3 | DISPCNT_BG2_ON;
    INTR_VECTOR = VBlankIntrHandler;
    REG_DISPSTAT |= DISPSTAT_VBLANK_INTR;
    
    // HABILITAR VBLANK Y DMA1
    REG_IE = INTR_FLAG_VBLANK | INTR_FLAG_DMA1;
    
    REG_IME = 1;
    VideoRenderer_init();
    RunVideoPlayer();
    return 0;
}