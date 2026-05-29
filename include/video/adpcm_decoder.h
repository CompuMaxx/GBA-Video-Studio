#ifndef ADPCM_DECODER_H
#define ADPCM_DECODER_H

#include "gba/types.h"
#include "audio_data.h"

#if AUDIO_FORMAT == 1

#define MIXBUF_SIZE 304

extern s8 gMixBuf[2][MIXBUF_SIZE];
extern u32 gCurMixBuf;
extern u32 gAdpcmOffset;

void AdpcmDecoder_init(void);
void AdpcmDecoder_decodeBlock(s8 *dst);
void AdpcmDecoder_vblank(void);
void AdpcmDecoder_mixer(void);

#endif
#endif