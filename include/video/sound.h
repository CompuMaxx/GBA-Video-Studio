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

#if AUDIO_FORMAT == 0
static inline void SoundPlay(const u8 *data) {
    SoundStop();
    REG_TM0CNT_L = TimerReload(SAMPLE_RATE);
    REG_TM0CNT_H = TIMER_ENABLE;
    DmaSet(1, data, &REG_FIFO_A,
        (DMA_ENABLE | DMA_START_SPECIAL | DMA_32BIT |
         DMA_SRC_INC | DMA_DEST_FIXED | DMA_REPEAT) << 16);
}

#elif AUDIO_FORMAT == 1
#include "adpcm_decoder.h"
#include "debug.h"
#include "video_data.h"

// Calcular el valor del timer usando solo preprocesador
#define CPU_FREQ 16777216
#define TIMER_CYCLES_PER_SAMPLE (CPU_FREQ / 11025)
#define TIMER_CYCLES_PER_FRAME (TIMER_CYCLES_PER_SAMPLE * MIXBUF_SIZE)
#define TIMER_VALUE ((u16)(0x10000 - TIMER_CYCLES_PER_FRAME))

static inline void SoundPlayStart(void) {
    Debug_PutWord(40, 0xAAAA0001);
    Debug_PutWord(41, MIXBUF_SIZE);
    Debug_PutWord(42, TIMER_CYCLES_PER_FRAME);
    Debug_PutWord(43, TIMER_VALUE);
    Debug_PutWord(44, (0x10000 - TIMER_VALUE));
    AdpcmDecoder_init();
    AdpcmDecoder_decodeBlock(gMixBuf[0]);
    
    REG_TM0CNT_L = TimerReload(SAMPLE_RATE);
    REG_TM0CNT_H = TIMER_ENABLE;
    
    REG_DMA1CNT_H = 0;
    REG_DMA1SAD = (u32)gMixBuf[0];
    REG_DMA1DAD = 0x040000A0;
    REG_DMA1CNT_L = MIXBUF_SIZE / 4;
    REG_DMA1CNT_H = DMA_DEST_FIXED | DMA_SRC_INC | DMA_REPEAT | DMA_32BIT | DMA_START_SPECIAL | DMA_ENABLE;
    
    gCurMixBuf = 0;
    
    Debug_PutWord(40, 0xAAAA0002);
}

#elif AUDIO_FORMAT == 2
#include "ulc_decoder.h"
#include "debug.h"

static inline void SoundPlayPcmOffset(u32 pcm_offset) {
    SoundStop();
    
    Debug_PutWord(30, pcm_offset);
    Debug_PutWord(31, gUlcPcmLen);
    
    if (pcm_offset >= gUlcPcmLen) pcm_offset = 0;
    pcm_offset &= ~3u;
    
    if (gUlcPcmLen > 0 && pcm_offset < gUlcPcmLen) {
        s8* buf = (s8*)gUlcPcmBuf + pcm_offset;
        Debug_PutWord(32, buf[0] | (buf[1] << 8) | (buf[2] << 16) | (buf[3] << 24));
    }
    
    REG_TM0CNT_L = TimerReload(SAMPLE_RATE);
    REG_TM0CNT_H = TIMER_ENABLE;
    
    DmaSet(1, (const u8 *)gUlcPcmBuf + pcm_offset, &REG_FIFO_A,
        (DMA_ENABLE | DMA_START_SPECIAL | DMA_32BIT |
         DMA_SRC_INC | DMA_DEST_FIXED | DMA_REPEAT) << 16);
    
    Debug_PutWord(33, 0x0000AAAA);
}
#endif

#endif // GUARD_SOUND_H