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

// Inicio desde el principio: resetea el decoder y arranca el timer.
static inline void SoundPlayStart(void) {
    AdpcmDecoder_init();
    // gCurMixBuf = 0 tras init. El primer VBlank hará swap a 1 y reproducirá gMixBuf[1].
    // Pre-decodificar el buffer 1 para que el primer VBlank tenga datos listos.
    AdpcmDecoder_decodeBlock(gMixBuf[1]);
    REG_TM0CNT_L = TimerReload(SAMPLE_RATE);
    REG_TM0CNT_H = TIMER_ENABLE;
    REG_DMA1CNT_H = 0;
}

// Reanuda el timer/DMA sin tocar el estado del decoder.
// Usar después de AdpcmDecoder_seek() para no sobreescribir los buffers
// que seek() ya pre-decodificó con el offset correcto.
static inline void SoundResumeTimer(void) {
    // Resetear FIFO para descartar cualquier dato viejo antes de reanudar.
    REG_SOUNDCNT_H = SOUND_A_MIX_FULL | SOUND_A_RIGHT_OUTPUT |
                     SOUND_A_LEFT_OUTPUT | SOUND_A_FIFO_RESET;
    REG_TM0CNT_L = TimerReload(SAMPLE_RATE);
    REG_TM0CNT_H = TIMER_ENABLE;
    
    // Iniciar DMA inmediatamente con el buffer 0 (gCurMixBuf ya es 0 después de seek)
    REG_DMA1CNT_H = 0;
    REG_DMA1SAD   = (u32)gMixBuf[0];
    REG_DMA1DAD   = 0x040000A0;   // REG_FIFO_A
    REG_DMA1CNT_L = 1;
    REG_DMA1CNT_H = DMA_DEST_FIXED | DMA_SRC_INC | DMA_REPEAT |
                    DMA_32BIT | DMA_START_SPECIAL | DMA_ENABLE;
}

#endif

#endif // GUARD_SOUND_H
