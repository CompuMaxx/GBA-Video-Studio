// adpcm_decoder.c - IMA9 ADPCM
// Funciones no críticas: init, seek, estado global.
// Las funciones llamadas desde el ISR (decodeBlock, vblank, mixer)
// están en adpcm_decoder.iwram.c para garantizar acceso de ciclo único.

#include "gba/gba.h"
#include "audio_data.h"
#include "adpcm_decoder.h"

#if AUDIO_FORMAT == 1

// Estado global — accedido desde adpcm_decoder.iwram.c
__attribute__((section(".sbss"))) s8 gMixBuf[2][MIXBUF_SIZE];
u32 gCurMixBuf  = 0;
u32 gAdpcmOffset = 0;

// Estado del predictor — extern en adpcm_decoder.iwram.c
int sLastSample = 0;
int sLastIndex  = 0;

void AdpcmDecoder_init(void) {
    sLastSample  = 0;
    sLastIndex   = 0;
    gAdpcmOffset = 0;
    gCurMixBuf   = 0;
}

void AdpcmDecoder_seek(u32 offset) {
    sLastSample  = 0;
    sLastIndex   = 0;
    gAdpcmOffset = offset;
    gCurMixBuf   = 0;
    // Pre-decodificar el buffer 1: el primer VBlank tras el seek
    // hará swap a gCurMixBuf=1 y reproducirá gMixBuf[1].
    AdpcmDecoder_decodeBlock(gMixBuf[1]);
}

#endif
