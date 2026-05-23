#ifndef VIDEO_DATA_H
#define VIDEO_DATA_H

#define VIDEO_FRAME_COUNT   99
#define VIDEO_WIDTH         240
#define VIDEO_HEIGHT        160
#define VIDEO_TOTAL_BYTES   691878
#define VIDEO_FPS           199092
#define UNIFIED_CODEBOOK_SIZE 256
#define EFFECTIVE_UNIFIED_CODEBOOK_SIZE 254

// Frame type definitions
#define FRAME_TYPE_I        0x00
#define FRAME_TYPE_P        0x01

// Special markers
#define COLOR_BLOCK_MARKER  0xFF

// Block parameters
#define BLOCK_WIDTH         2
#define BLOCK_HEIGHT        2
#define BYTES_PER_BLOCK     6

extern const unsigned char video_data_bin[VIDEO_TOTAL_BYTES];
extern const unsigned char frame_offsets_bin[VIDEO_FRAME_COUNT * 4];

#define video_data video_data_bin
#define frame_offsets ((const unsigned int *)frame_offsets_bin)

#endif // VIDEO_DATA_H
