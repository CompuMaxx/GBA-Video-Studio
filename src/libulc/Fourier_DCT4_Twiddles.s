@ Fourier_DCT4_Twiddles.s
#include "../../include/video/AsmMacros.h"
#include "../../include/video/ulc_Specs.h"

.section .rodata
.balign 4

.global Fourier_DCT4_TwiddleTable
Fourier_DCT4_TwiddleTable:
    .hword 0x7FD9,0x0648 @ N = 16
    .hword 0x7FF6,0x0324 @ N = 32
    .hword 0x7FFE,0x0192 @ N = 64
    .hword 0x7FFF,0x00C9 @ N = 128
    .hword 0x8000,0x0065 @ N = 256
    .hword 0x8000,0x0032 @ N = 512
    .hword 0x8000,0x0019 @ N = 1024
    .hword 0x8000,0x000D @ N = 2048
