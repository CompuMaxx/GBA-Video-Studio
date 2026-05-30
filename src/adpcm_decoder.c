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
u32 gSkipNextVblankSwap = 0;  // Bandera: 1 = saltar swap en próximo VBlank

// Estado del predictor — extern en adpcm_decoder.iwram.c
int sLastSample = 0;
int sLastIndex  = 0;

void AdpcmDecoder_init(void) {
    sLastSample  = 0;
    sLastIndex   = 0;
    gAdpcmOffset = 0;
    gCurMixBuf   = 0;
    gSkipNextVblankSwap = 0;
}

void AdpcmDecoder_seek(u32 offset) {
    // Deshabilitar interrupciones durante el seek para evitar race condition
    // con el ISR que accede a sLastSample, sLastIndex y gAdpcmOffset.
    u16 ime = REG_IME;
    REG_IME = 0;

    sLastSample  = 0;
    sLastIndex   = 0;
    gCurMixBuf   = 0;  // Buffer activo = 0, buffer inactivo = 1

    // Warm-up: retroceder N bloques antes del offset objetivo y decodificar
    // en modo scratch para que el predictor converja antes de llegar al punto
    // de seek. IMA ADPCM puede tardar varios cientos de samples en converger
    // desde predictor=0. Con 32 bloques (~9728 samples) la convergencia es
    // casi garantizada para cualquier señal de audio.
    #define WARMUP_BLOCKS 32
    u32 warmup_bytes = (u32)(MIXBUF_SIZE / 2) * WARMUP_BLOCKS;

    if (offset >= warmup_bytes)
        gAdpcmOffset = offset - warmup_bytes;
    else
        gAdpcmOffset = 0;

    // Asegurar que el punto de inicio del warm-up sea par (alineado a byte completo).
    // En ADPCM 4-bit cada byte tiene 2 nibbles; empezar en byte impar
    // invertiría el orden de los nibbles y corrompería el predictor.
    gAdpcmOffset &= ~1u;

    // Decodificar bloques de warm-up en scratch (gMixBuf[0]).
    // Al terminar, gAdpcmOffset == offset y el predictor está convergido.
    u32 i;
    for (i = 0; i < WARMUP_BLOCKS; i++)
        AdpcmDecoder_decodeBlock(gMixBuf[0]);

    // Si el stream era más corto que warmup_bytes (offset cercano al inicio),
    // el warm-up consumió menos bytes de los esperados. Forzar el offset exacto
    // y aceptar el pequeño transitorio — es inevitable en ese caso.
    if (gAdpcmOffset < offset)
        gAdpcmOffset = offset;

    // Pre-decodificar ambos buffers con el predictor ya convergido.
    // Buffer 0: será reproducido inmediatamente por el DMA (gCurMixBuf = 0)
    // Buffer 1: ya está listo para el primer VBlank
    AdpcmDecoder_decodeBlock(gMixBuf[0]);
    AdpcmDecoder_decodeBlock(gMixBuf[1]);
    
    // Marcar que el próximo VBlank no debe hacer swap (ya estamos en buffer 0)
    gSkipNextVblankSwap = 1;

    REG_IME = ime;
}

#endif
