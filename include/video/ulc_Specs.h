/**************************************/
// ulc_Specs.h
// Configuración para GBA Video Player
// - Mono, 512 muestras por bloque, single buffer
// - Sin gestión de hardware (el video player maneja DMA)
/**************************************/
#pragma once

/*!
  File header magic value.
!*/
#define ULC_FILE_MAGIC ('U' | 'L'<<8 | 'C'<<16 | '2'<<24)

/*!
  Este controla el tamaño máximo de bloque permitido.
  512 muestras = 46ms @ 11025 Hz (tiempo razonable para seek)
!*/
#define ULC_MIN_BLOCK_SIZE_LOG2 6   // 64 muestras
#define ULC_MIN_BLOCK_SIZE (1 << ULC_MIN_BLOCK_SIZE_LOG2)
#define ULC_MAX_BLOCK_SIZE_LOG2 9   // 512 muestras
#define ULC_MAX_BLOCK_SIZE (1 << ULC_MAX_BLOCK_SIZE_LOG2)

/*!
  Stereo deshabilitado (tu video player es mono)
!*/
#define ULC_STEREO_SUPPORT 0

/*!
  Precisión interna de coeficientes (15 bits es seguro)
!*/
#define ULC_COEF_PRECISION 15

/*!
  Usar transformada in-place (ahorra memoria en IWRAM)
!*/
#define ULC_USE_INPLACE_XFM 1

/*!
  DCT precisa (no aproximada)
!*/
#define ULC_PRECISE_DCT 0

/*!
  Deshabilitar 64-bit math (ahorra tiempo, 32-bit es suficiente con 15 bits de precisión)
!*/
#define ULC_USE_64BIT_MATH 0

/*!
  NO usar setup automático de hardware — tu player maneja DMA
!*/
#define ULC_USER_HWSETUP 0

/*!
  Single buffer — decodificar todo el audio de una vez es más simple
  para tu modelo de video player (como ADPCM)
!*/
#define ULC_SINGLE_BUFFER 1

/**************************************/
//! EOF
/**************************************/