// adpcm_decoder.c - Copia EXACTA de playad.iwram.c de Damian Yerrick
#include "gba/gba.h"
#include "audio_data.h"
#include "adpcm_decoder.h"

#if AUDIO_FORMAT == 1

// IMA9 step indices (original)
static const signed char ima9_step_indices[16] = {
    -1, -1, -1, -1, 2, 4, 7, 12,
    -1, -1, -1, -1, 2, 4, 7, 12
};

// Tabla de pasos (original)
static const unsigned short ima_step_table[89] = {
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

// IMA9 rescale (original)
static inline int ima9_rescale(int step, unsigned int code) {
    int diff = step >> 3;
    if (code & 1) diff += step >> 2;
    if (code & 2) diff += step >> 1;
    if (code & 4) diff += step;
    if ((code & 7) == 7) diff += step >> 1;
    if (code & 8) diff = -diff;
    return diff;
}

// Buffers (EWRAM)
__attribute__((section(".sbss"))) s8 gMixBuf[2][MIXBUF_SIZE];
u32 gCurMixBuf = 0;
u32 gAdpcmOffset = 0;

static int sLastSample = 0;
static int sLastIndex = 0;

void AdpcmDecoder_init(void) {
    sLastSample = 0;
    sLastIndex = 0;
    gAdpcmOffset = 0;
    gCurMixBuf = 0;
    // Limpiar buffers para que el primer buffer suene a silencio (como en el original)
    for (int i = 0; i < MIXBUF_SIZE; i++) {
        gMixBuf[0][i] = 0;
        gMixBuf[1][i] = 0;
    }
}

void AdpcmDecoder_decodeBlock(s8 *dst) {
    int last_sample = sLastSample;
    int index = sLastIndex;
    unsigned int by = 0;
    u32 written = 0;
    
    // Protección: si no hay datos, llenar con silencio
    if (audio_data_len == 0 || gAdpcmOffset >= audio_data_len) {
        for (written = 0; written < MIXBUF_SIZE; written++)
            dst[written] = 0;
        return;
    }
    
    while (written < MIXBUF_SIZE) {
        int step, diff;
        unsigned int code;
        
        if (index < 0) index = 0;
        if (index > 88) index = 88;
        step = ima_step_table[index];
        
        if (written & 1) {
            code = by >> 4;
        } else {
            if (gAdpcmOffset >= audio_data_len) {
                for (; written < MIXBUF_SIZE; written++)
                    dst[written] = 0;
                break;
            }
            by = audio_data[gAdpcmOffset++];
            code = by & 0x0F;
        }
        
        diff = ima9_rescale(step, code);
        index += ima9_step_indices[code & 0x07];
        
        last_sample += diff;
        if (last_sample < -32768) last_sample = -32768;
        if (last_sample > 32767) last_sample = 32767;
        
        dst[written++] = (s8)(last_sample >> 8);
    }
    
    sLastSample = last_sample;
    sLastIndex = index;
}

// Esta función se llama en VBlank (exactamente igual que dsound_switch_buffers)
void AdpcmDecoder_vblank(void) {
    // Configurar DMA con el buffer ACTUAL (sin alternar aún)
    REG_DMA1CNT_H = 0;
    REG_DMA1SAD = (u32)gMixBuf[gCurMixBuf];
    REG_DMA1DAD = 0x040000A0;
    REG_DMA1CNT_L = 1;                        // 1 palabra por petición FIFO
    REG_DMA1CNT_H = DMA_DEST_FIXED | DMA_SRC_INC | DMA_REPEAT |
                    DMA_32BIT | DMA_START_SPECIAL | DMA_ENABLE;
    // Luego alternamos el índice para que mixer() llene el otro buffer
    gCurMixBuf ^= 1;
}

// Esta función se llama después del VBlank (en el bucle principal)
void AdpcmDecoder_mixer(void) {
    // Llenar el buffer opuesto al que acaba de ser configurado para DMA
    AdpcmDecoder_decodeBlock(gMixBuf[gCurMixBuf ^ 1]);
}

#endif