// ulc_decoder.c
#include "gba/gba.h"
#include "audio_data.h"
#include "ulc_decoder.h"

#if AUDIO_FORMAT == 2

struct ulc_FileHeader_t {
    u32 Magic;
    u16 BlockSize;
    u16 MaxBlockSize;
    u32 nBlocks;
    u32 RateHz;
    u16 nChan;
    u16 RateKbps;
    u32 StreamOffs;
};

struct ulc_State_t {
    u8  RdBufIdx;
    u8  nBufProc;
    u16 LastSubBlockSize;
    u32 WrBufIdx:1;
    u32 PauseBit:1;
    u32 nBlkRem:30;
    const struct ulc_FileHeader_t *SoundFile;
    const void *NextData;
} extern ulc_State;

extern s8 ulc_OutputBuffer[];
extern void ulc_DecodeBlock(void);

__attribute__((section(".sbss"))) s8 gUlcPcmBuf[ULC_PCM_BUF_BYTES];
u32 gUlcPcmLen = 0;

#ifndef ULC_MAX_BLOCK_SIZE
#define ULC_MAX_BLOCK_SIZE 512
#endif

static u32 CopyOutputToBuffer(s8* dst, u32 max_bytes) {
    const s8* src = ulc_OutputBuffer;
    u32 available = ulc_State.LastSubBlockSize;
    if (available == 0) available = ULC_MAX_BLOCK_SIZE;
    if (available > max_bytes) available = max_bytes;
    
    for (u32 copied = 0; copied < available; copied++) {
        dst[copied] = src[copied];
    }
    return available;
}

u32 UlcDecoder_decodeAll(const u8 *ulc_src, u32 ulc_bytes) {
    (void)ulc_bytes;
    
    const struct ulc_FileHeader_t* header = (const struct ulc_FileHeader_t*)ulc_src;
    
    // Verificar magic
    if (header->Magic != 0x32434C55) {
        gUlcPcmLen = 0;
        return 0;
    }
    
    // Configurar estado
    ulc_State.SoundFile = header;
    ulc_State.NextData = (const u8*)header + header->StreamOffs;
    ulc_State.nBlkRem = header->nBlocks;
    ulc_State.PauseBit = 0;
    ulc_State.WrBufIdx = 0;
    ulc_State.LastSubBlockSize = 0;
    ulc_State.RdBufIdx = 0;
    ulc_State.nBufProc = 0;
    
    // Decodificar todos los bloques
    while (ulc_State.nBlkRem > 0) {
        ulc_DecodeBlock();
    }
    
    // Copiar PCM al buffer
    gUlcPcmLen = CopyOutputToBuffer(gUlcPcmBuf, ULC_PCM_BUF_BYTES);
    
    // Alinear a 4 bytes
    while (gUlcPcmLen % 4 != 0 && gUlcPcmLen < ULC_PCM_BUF_BYTES) {
        gUlcPcmBuf[gUlcPcmLen++] = 0;
    }
    
    return gUlcPcmLen;
}

u32 UlcDecoder_decodeFrom(const u8 *ulc_src, u32 ulc_bytes, u32 ulc_byte_offset) {
    (void)ulc_byte_offset;
    return UlcDecoder_decodeAll(ulc_src, ulc_bytes);
}

u32 UlcDecoder_ulcOffsetToPcm(u32 ulc_pos, u32 ulc_base_offset) {
    if (ulc_pos <= ulc_base_offset) return 0;
    u32 pcm = (ulc_pos - ulc_base_offset) * 4;
    if (pcm >= gUlcPcmLen) pcm = gUlcPcmLen > 0 ? gUlcPcmLen - 1 : 0;
    return pcm & ~3u;
}

#endif