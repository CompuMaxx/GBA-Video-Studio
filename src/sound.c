#include "gba/gba.h"
#include "sound.h"
#include "audio_data.h"

void SoundInit(void) {
    REG_SOUNDCNT_X = SOUND_MASTER_ENABLE;
    REG_SOUNDCNT_H = SOUND_A_MIX_FULL | SOUND_A_RIGHT_OUTPUT |
                     SOUND_A_LEFT_OUTPUT | SOUND_A_FIFO_RESET;

#if AUDIO_FORMAT == 1
    // Configuración del bias para ADPCM (evita distorsión)
    // bias = 0x200 (512), resolución 8 bits (bit 14 = 1)
    REG_SOUNDBIAS = 0x200 | (1 << 14);
#endif
}
