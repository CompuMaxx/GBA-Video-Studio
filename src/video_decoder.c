// video_decoder.c
// Non-hot-path decoder functions: init, codebook loading, public accessors.
// Hot-path decode functions are in video_decoder.iwram.c (placed in IWRAM).

#include "gba/gba.h"
#include <string.h>
#include "gba_video.h"
#include "video_decoder.h"

// ---------------------------------------------------------------------------
// Decoder state — non-static so video_decoder.iwram.c can access them
// ---------------------------------------------------------------------------

u8       sCodebookRaw[UNIFIED_CODEBOOK_SIZE * sizeof(YuvBlock) + 4]
             __attribute__((aligned(32)));
YuvBlock *sCodebook = NULL;

bool8 sCodebookLoaded = FALSE;
s32   sLastCheckFrame = -1;
s32   sNextIFrame     = -1;

Rgb555Block  sRgb555Buf[2][UNIFIED_CODEBOOK_SIZE];
s32          sRgb555Idx      = 1;
Rgb555Block *sRgb555Codebook = NULL;
bool8        sRgb555Loaded   = FALSE;

// Lookup tables
u8  gClipLookupTableRaw[2048];
u8 *gClipLookupTable = NULL;

// Offset tables: computed at init, stored in BSS
u16 gBigBlockOffsets[240/4 * 160/4];
u16 gZoneBlockOffsets[240];
u16 gZoneMotionBlockOffsets[240];

// ---------------------------------------------------------------------------
// Public accessors
// ---------------------------------------------------------------------------

bool8 VideoDecoder_is_codebook_preloaded(void)        { return sCodebookLoaded; }
bool8 VideoDecoder_is_rgb555_codebook_preloaded(void) { return sRgb555Loaded; }
s32   VideoDecoder_get_next_i_frame(void)              { return sNextIFrame; }

void VideoDecoder_reset_codebook(void) {
    sCodebookLoaded = FALSE;
    sRgb555Loaded   = FALSE;
    sLastCheckFrame = -1;
    sNextIFrame     = -1;
}

// ---------------------------------------------------------------------------
// Helper: motion block offset within a zone
// ---------------------------------------------------------------------------
static inline s32 CalMotionBlockOffset(s32 blockIdx) {
    s32 row = blockIdx / MOTION_BLOCKS_8X8_PER_ZONE_ROW;
    s32 col = blockIdx % MOTION_BLOCKS_8X8_PER_ZONE_ROW;
    return row * MOTION_BLOCK_8X8_SIZE * DISPLAY_WIDTH + col * MOTION_BLOCK_8X8_SIZE;
}

// ---------------------------------------------------------------------------
// Init: build lookup tables
// ---------------------------------------------------------------------------
void VideoDecoder_init(void) {
    const s32 offset = 1024;
    gClipLookupTable = gClipLookupTableRaw + offset;
    s32 i;
    for (i = -offset; i < (s32)(sizeof(gClipLookupTableRaw)) - offset; i++) {
        u8 v = (i <= 0) ? 0 : (i >= 255) ? 255 : (u8)i;
        gClipLookupTable[i] = v >> 3;
    }

    u16 bpr = VIDEO_WIDTH  / (BLOCK_WIDTH  * 2);
    u16 bpc = VIDEO_HEIGHT / (BLOCK_HEIGHT * 2);
    s32 idx;
    for (idx = 0; idx < bpr * bpc; idx++) {
        u16 bx = idx % bpr;
        u16 by = idx / bpr;
        gBigBlockOffsets[idx] =
            (by * BLOCK_HEIGHT * 2 * DISPLAY_WIDTH) + (bx * BLOCK_WIDTH * 2);
    }

    u16 zbw = VIDEO_WIDTH / (BLOCK_WIDTH * 2);
    for (idx = 0; idx < 240; idx++) {
        u16 bx = idx % zbw;
        u16 by = idx / zbw;
        gZoneBlockOffsets[idx] =
            (by * BLOCK_HEIGHT * 2 * DISPLAY_WIDTH) + (bx * BLOCK_WIDTH * 2);
        gZoneMotionBlockOffsets[idx] = (u16)CalMotionBlockOffset(idx);
    }

    sRgb555Codebook = sRgb555Buf[sRgb555Idx];
}

// ---------------------------------------------------------------------------
// Codebook copy (alignment-safe, DMA for bulk transfer)
// ---------------------------------------------------------------------------
void CopyCodebook(u8 *dstRaw, const u8 *src, YuvBlock **outPtr, s32 size) {
    u8 *dst = dstRaw + 4;
    *outPtr = (YuvBlock *)dst;
    s32 remain = size * BYTES_PER_BLOCK;

    if ((u32)src & 1) {
        u8 d = *src++;
        dst[-1] = dst[-3] = d;
        *outPtr = (YuvBlock *)((u32)*outPtr - 1);
        remain--;
    }
    if ((u32)src & 2) {
        dst[-2] = *src++;
        dst[-1] = *src++;
        *outPtr = (YuvBlock *)((u32)*outPtr - 2);
        remain -= 2;
    }

    DmaCopy32(3, src, dst, remain & ~3);
    s32 tail = remain & 3;
    src += remain - tail;
    dst += remain - tail;
    while (tail--) *dst++ = *src++;
}

// ---------------------------------------------------------------------------
// YUV -> RGB555 codebook conversion
// ---------------------------------------------------------------------------
void ConvertYuvToRgb555(const YuvBlock *yuv, Rgb555Block *rgb, s32 size) {
    u8 *lut = gClipLookupTableRaw + 1024;
    s32 i, y, x;
    for (i = 0; i < size; i++) {
        s8 cb = yuv[i].cb;
        s8 cr = yuv[i].cr;
        s32 dR =  (cr << 1);
        s32 dG =  (cb >> 1) + cr;
        s32 dB =  (cb << 1);
        for (y = 0; y < 2; y++) {
            for (x = 0; x < 2; x++) {
                u8  yv = yuv[i].y[y][x];
                u16 r  = lut[yv + dR];
                u16 g  = lut[yv - dG];
                u16 b  = lut[yv + dB];
                rgb[i].row[y].u16_vals[x] = r | (g << 5) | (b << 10);
            }
        }
    }
}

// ---------------------------------------------------------------------------
// Public API: codebook loading (called from IWRAM code via long_call)
// ---------------------------------------------------------------------------
void VideoDecoder_load_codebook_and_convert(const u8 *src) {
    if (!sCodebookLoaded)
        CopyCodebook(sCodebookRaw, src, &sCodebook, UNIFIED_CODEBOOK_SIZE);
    if (!sRgb555Loaded)
        ConvertYuvToRgb555(sCodebook,
                           sRgb555Buf[sRgb555Idx ^ 1],
                           UNIFIED_CODEBOOK_SIZE);
}

void VideoDecoder_preload_codebook(const u8 *src) {
    u8 type = src[0];
    if (type != FRAME_TYPE_I || sRgb555Loaded) {
        VBlankIntrWait();
        return;
    }
    if (!sCodebookLoaded) {
        CopyCodebook(sCodebookRaw, src + 1, &sCodebook, UNIFIED_CODEBOOK_SIZE);
        sCodebookLoaded = TRUE;
        return;
    }
    if (!sRgb555Loaded) {
        ConvertYuvToRgb555(sCodebook,
                           sRgb555Buf[sRgb555Idx ^ 1],
                           UNIFIED_CODEBOOK_SIZE);
        sRgb555Loaded = TRUE;
    }
}

void VideoDecoder_preload_codebook_blocking(const u8 *src) {
    // Llama a preload_codebook repetidamente hasta que el codebook RGB555
    // esté completamente listo. Necesita exactamente 2 llamadas:
    //   1ra: copia el codebook YUV (sCodebookLoaded = TRUE)
    //   2da: convierte YUV → RGB555 (sRgb555Loaded = TRUE)
    // Cada llamada hace VBlankIntrWait() internamente, por lo que esta
    // función bloquea ~2 VBlanks (~33ms) — aceptable en un seek.
    while (!VideoDecoder_is_rgb555_codebook_preloaded())
        VideoDecoder_preload_codebook(src);
}

void VideoDecoder_find_next_i_frame(const u8 *videoData, s32 startFrame) {
    const s32 kMaxSearch = 30;
    if (sLastCheckFrame == -1)
        sLastCheckFrame = startFrame;
    s32 i;
    for (i = 0; i < kMaxSearch; i++) {
        if (VideoDecoder_is_i_frame(videoData + frame_offsets[sLastCheckFrame])) {
            sNextIFrame     = sLastCheckFrame;
            sLastCheckFrame = -1;
            return;
        }
        sLastCheckFrame++;
    }
}
