// adpcm_decoder.iwram.c
// Funciones críticas del decoder ADPCM colocadas en IWRAM.
// Se ejecutan desde el ISR del VBlank, por lo que deben estar en IWRAM
// para evitar latencia de acceso a ROM y garantizar timing correcto.

#include "gba/gba.h"
#include "audio_data.h"
#include "adpcm_decoder.h"

#if AUDIO_FORMAT == 1

// Tablas en IWRAM para acceso de ciclo único desde el decoder
static const signed char sIma9StepIndices[16] = {
    -1, -1, -1, -1, 2, 4, 7, 12,
    -1, -1, -1, -1, 2, 4, 7, 12
};

static const unsigned short sImaStepTable[89] = {
        7,    8,    9,   10,   11,   12,   13,   14,   16,   17,
       19,   21,   23,   25,   28,   31,   34,   37,   41,   45,
       50,   55,   60,   66,   73,   80,   88,   97,  107,  118,
      130,  143,  157,  173,  190,  209,  230,  253,  279,  307,
      337,  371,  408,  449,  494,  544,  598,  658,  724,  796,
      876,  963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066,
     2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358,
     5894, 6484, 7132, 7845, 8630, 9493,10442,11487,12635,13899,
    15289,16818,18500,20350,22385,24623,27086,29794,32767
};

// Estado del decodificador — extern desde adpcm_decoder.c
extern int sLastSample;
extern int sLastIndex;
extern u32 gSkipNextVblankSwap;

static inline int Ima9Rescale(int step, unsigned int code) {
    int diff = step >> 3;
    if (code & 1) diff += step >> 2;
    if (code & 2) diff += step >> 1;
    if (code & 4) diff += step;
    if ((code & 7) == 7) diff += step >> 1;
    if (code & 8) diff = -diff;
    return diff;
}

// Decodifica MIXBUF_SIZE samples ADPCM en dst.
// Llamada desde el ISR — debe completarse en menos de un VBlank (~280K ciclos).
// Con MIXBUF_SIZE=304 y ~100 ciclos/sample → ~30K ciclos. Holgado.
void AdpcmDecoder_decodeBlock(s8 *dst) {
    int last_sample = sLastSample;
    int index       = sLastIndex;
    unsigned int by = 0;
    u32 written     = 0;

    if (audio_data_len == 0 || gAdpcmOffset >= audio_data_len) {
        for (; written < MIXBUF_SIZE; written++)
            dst[written] = 0;
        return;
    }

    while (written < MIXBUF_SIZE) {
        int step, diff;
        unsigned int code;

        if (index < 0)  index = 0;
        if (index > 88) index = 88;
        step = sImaStepTable[index];

        if (written & 1) {
            code = by >> 4;
        } else {
            if (gAdpcmOffset >= audio_data_len) {
                for (; written < MIXBUF_SIZE; written++)
                    dst[written] = 0;
                break;
            }
            by   = audio_data[gAdpcmOffset++];
            code = by & 0x0F;
        }

        diff = Ima9Rescale(step, code);
        index += sIma9StepIndices[code & 0x07];

        last_sample += diff;
        if (last_sample < -32768) last_sample = -32768;
        if (last_sample >  32767) last_sample =  32767;

        dst[written++] = (s8)(last_sample >> 8);
    }

    sLastSample = last_sample;
    sLastIndex  = index;
}

// Swap de buffers + reconfiguración del DMA. Llamada al inicio del ISR.
void AdpcmDecoder_vblank(void) {
    // Bandera para saltar swap después de seek
    extern u32 gSkipNextVblankSwap;
    
    if (gSkipNextVblankSwap) {
        // No hacer swap, solo reconfigurar DMA con buffer actual
        gSkipNextVblankSwap = 0;
    } else {
        // gCurMixBuf apunta al buffer que el DMA está reproduciendo.
        // Hacemos swap: el buffer recién decodificado (^1) pasa a reproducirse.
        gCurMixBuf ^= 1;
    }

    REG_DMA1CNT_H = 0;
    REG_DMA1SAD   = (u32)gMixBuf[gCurMixBuf];
    REG_DMA1DAD   = 0x040000A0;   // REG_FIFO_A
    REG_DMA1CNT_L = 1;
    REG_DMA1CNT_H = DMA_DEST_FIXED | DMA_SRC_INC | DMA_REPEAT |
                    DMA_32BIT | DMA_START_SPECIAL | DMA_ENABLE;
}

// Decodifica el siguiente bloque en el buffer inactivo. Llamada desde el ISR.
void AdpcmDecoder_mixer(void) {
    AdpcmDecoder_decodeBlock(gMixBuf[gCurMixBuf ^ 1]);
}

#endif
