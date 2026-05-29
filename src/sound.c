#include "gba/gba.h"
#include "sound.h"
#include "audio_data.h"

#if AUDIO_FORMAT == 2
#include "ulc_decoder.h"
extern void ulc_Sync(void);
#endif

#if AUDIO_FORMAT == 2
void Timer1Handler(void) {
    ulc_Sync();
    REG_IF = INTR_FLAG_TIMER1;
}
#endif

void SoundInit(void) {
    REG_SOUNDCNT_X = SOUND_MASTER_ENABLE;
    REG_SOUNDCNT_H = SOUND_A_MIX_FULL | SOUND_A_RIGHT_OUTPUT | 
                     SOUND_A_LEFT_OUTPUT | SOUND_A_FIFO_RESET;

#if AUDIO_FORMAT == 1
    // Configuración del bias solo para ADPCM (necesario para evitar distorsión)
    // Escritura directa: bias = 0x200 (512), resolución 8 bits (bit 14 = 1)
    REG_SOUNDBIAS = 0x200 | (1 << 14);
#endif

#if AUDIO_FORMAT == 2
    REG_TM1CNT_L = 0x10000 - 512;
    REG_TM1CNT_H = 0xC0;
    INTR_VECTOR = Timer1Handler;
    REG_IE |= INTR_FLAG_TIMER1;
#endif
}