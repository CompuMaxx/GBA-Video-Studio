#ifndef GUARD_SOUND_H
#define GUARD_SOUND_H

#include "gba/gba.h"
#include "gba_video.h"
#include "audio_data.h"

#define TIMER_FREQ 16777216  // GBA master clock = 16.777216 MHz

static inline u16 TimerReload(u32 sampleRate) {
    return (u16)(0x10000 - (TIMER_FREQ / sampleRate));
}

void SoundInit(void);

static inline void SoundStop(void) {
    REG_DMA1CNT   = 0;
    REG_TM0CNT_H  = 0;
    REG_FIFO_A    = 0; // flush FIFO
}

static inline void SoundPlay(const u8 *data) {
    SoundStop();

    // Timer 0 controls the sample rate
    REG_TM0CNT_L = TimerReload(SAMPLE_RATE);
    REG_TM0CNT_H = TIMER_ENABLE;

    // DMA1: repeat, 32-bit, special (sound FIFO), destination fixed
    DmaSet(1, data, &REG_FIFO_A,
        (DMA_ENABLE | DMA_START_SPECIAL | DMA_32BIT |
         DMA_SRC_INC | DMA_DEST_FIXED | DMA_REPEAT) << 16);
}

#endif // GUARD_SOUND_H
