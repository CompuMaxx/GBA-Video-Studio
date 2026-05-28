// ulc_decoder.h
#ifndef ULC_DECODER_H
#define ULC_DECODER_H

#include "gba/types.h"
#include "audio_data.h"

#if AUDIO_FORMAT == 2

// ---------------------------------------------------------------------------
// PCM output buffer in EWRAM — mismo tamaño que ADPCM usa
// 180224 bytes = 16.35 segundos @ 11025 Hz
// ---------------------------------------------------------------------------
#define ULC_PCM_BUF_BYTES  180224

extern s8  gUlcPcmBuf[ULC_PCM_BUF_BYTES];
extern u32 gUlcPcmLen;   // bytes válidos en el buffer

// ---------------------------------------------------------------------------
// Decodificar TODO el stream ULC en gUlcPcmBuf
// (llamar una vez al inicio del video)
// ---------------------------------------------------------------------------
u32 UlcDecoder_decodeAll(const u8 *ulc_src, u32 ulc_bytes);

// ---------------------------------------------------------------------------
// Decodificar empezando en ulc_byte_offset
// Resetea el estado del decoder (causa un pequeño click en seek, igual que PCM)
// ---------------------------------------------------------------------------
u32 UlcDecoder_decodeFrom(const u8 *ulc_src, u32 ulc_bytes, u32 ulc_byte_offset);

// ---------------------------------------------------------------------------
// Convertir offset ADPCM a offset PCM (para seek)
// ---------------------------------------------------------------------------
u32 UlcDecoder_ulcOffsetToPcm(u32 ulc_pos, u32 ulc_base_offset);

#endif // AUDIO_FORMAT == 2

#endif // ULC_DECODER_H