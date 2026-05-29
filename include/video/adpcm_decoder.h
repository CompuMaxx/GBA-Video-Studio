#ifndef ADPCM_DECODER_H
#define ADPCM_DECODER_H

#include "gba/types.h"
#include "audio_data.h"
#include "video_data.h"

#if AUDIO_FORMAT == 1

#define SAMPLES_PER_FRAME_TMP ((SAMPLE_RATE * 10000) / VIDEO_FPS)
#define MIXBUF_SIZE (((SAMPLES_PER_FRAME_TMP / 10) + 3) & ~3)  // múltiplo de 4

extern s8 gMixBuf[2][MIXBUF_SIZE];
extern u32 gCurMixBuf;
extern u32 gAdpcmOffset;

void AdpcmDecoder_init(void);
void AdpcmDecoder_decodeBlock(s8 *dst);
void AdpcmDecoder_vblank(void);
void AdpcmDecoder_mixer(void);
void AdpcmDecoder_seek(u32 offset);

#endif
#endif