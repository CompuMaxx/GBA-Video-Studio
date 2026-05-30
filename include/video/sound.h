#ifndef GUARD_SOUND_H
#define GUARD_SOUND_H

#include "gba/gba.h"
#include "gba_video.h"
#include "audio_data.h"

#define TIMER_FREQ 16777216

static inline u16 TimerReload(u32 sampleRate) {
    return (u16)(0x10000 - (TIMER_FREQ / sampleRate));
}

void SoundInit(void);

static inline void SoundStop(void) {
    REG_DMA1CNT_H = 0;
    REG_TM0CNT_H  = 0;
}

#if AUDIO_FORMAT == 0   // PCM 8-bit signed
static inline void SoundPlay(const u8 *data) {
    SoundStop();
    REG_TM0CNT_L = TimerReload(SAMPLE_RATE);
    REG_TM0CNT_H = TIMER_ENABLE;
    DmaSet(1, data, &REG_FIFO_A,
        (DMA_ENABLE | DMA_START_SPECIAL | DMA_32BIT |
         DMA_SRC_INC | DMA_DEST_FIXED | DMA_REPEAT) << 16);
}

#elif AUDIO_FORMAT == 1   // IMA ADPCM 4-bit
#include "adpcm_decoder.h"

static inline void SoundPlayStart(void) {
    AdpcmDecoder_init();
    // gCurMixBuf = 0 tras init. El primer VBlank hará swap a 1 y reproducirá gMixBuf[1].
    // Pre-decodificar el buffer 1 para que el primer VBlank tenga datos listos.
    AdpcmDecoder_decodeBlock(gMixBuf[1]);
    REG_TM0CNT_L = TimerReload(SAMPLE_RATE);
    REG_TM0CNT_H = TIMER_ENABLE;
    REG_DMA1CNT_H = 0;
}

#endif

#endif // GUARD_SOUND_H
