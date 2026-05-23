#ifndef AUDIO_DATA_H
#define AUDIO_DATA_H

#include <gba_types.h>

// Audio parameters
#define SAMPLE_RATE 11025
#define AUDIO_BYTES_PER_SECOND 11025
#define AUDIO_DURATION_MS 4972
#define audio_data_len 54952

// I-frame audio offset count
#define I_FRAME_AUDIO_OFFSET_COUNT 0

extern const unsigned char audio_data_bin[audio_data_len];
#define audio_data audio_data_bin
#define FRAME_AUDIO_OFFSET_COUNT 99
extern const unsigned char frame_audio_offsets_bin[396];
#define frame_audio_offsets ((const unsigned int *)frame_audio_offsets_bin)

#endif // AUDIO_DATA_H
