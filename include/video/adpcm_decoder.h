#ifndef ADPCM_DECODER_H
#define ADPCM_DECODER_H

#include "gba/types.h"
#include "audio_data.h"
#include "video_data.h"

#if AUDIO_FORMAT == 1

// Calcular samples por frame usando solo preprocesador
// VIDEO_FPS está en unidades de 10000 (ej: 59727 = 5.9727 fps)
// samples = (SAMPLE_RATE * 10000) / VIDEO_FPS
#define SAMPLES_PER_FRAME_TMP ((11025 * 10000) / VIDEO_FPS)

// Ajustar a múltiplo de 4 para DMA
#define MIXBUF_SIZE (((SAMPLES_PER_FRAME_TMP) + 3) & ~3)

extern s8 gMixBuf[2][MIXBUF_SIZE];
extern u32 gCurMixBuf;
extern u32 gAdpcmOffset;

void AdpcmDecoder_init(void);
void AdpcmDecoder_decodeBlock(s8 *dst);
void AdpcmDecoder_vblank(void);
void AdpcmDecoder_mixer(void);

#endif
#endif