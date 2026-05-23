#include "gba/gba.h"
#include "sound.h"
#include "audio_data.h"

void SoundInit(void) {
    REG_SOUNDCNT_X = SOUND_MASTER_ENABLE;

    REG_SOUNDCNT_H =
        SOUND_A_MIX_FULL    |
        SOUND_A_RIGHT_OUTPUT |
        SOUND_A_LEFT_OUTPUT  |
        SOUND_A_FIFO_RESET;  // DirectSound A: both channels, full volume
}
