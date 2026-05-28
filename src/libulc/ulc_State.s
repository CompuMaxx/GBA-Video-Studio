/**************************************/
#include "../../include/video/AsmMacros.h"
/**************************************/
#include "../../include/video/ulc_Specs.h"
/**************************************/

.section .sbss, "aw", %nobits
.balign 4

.global ulc_State
ulc_State:
    .byte  0 @ [00h] RdBufIdx
    .byte  0 @ [01h] nBufProc
    .hword 0 @ [02h] LastSubBlockSize
    .word  0 @ [04h] WrBufIdx | Pause<<1 | nBlkRem<<2
    .word  0 @ [08h] &SoundFile
    .word  0 @ [0Ch] &NextData

.global ulc_OutputBuffer
ulc_OutputBuffer:
    .space (0x01 * ULC_MAX_BLOCK_SIZE) * (1+ULC_STEREO_SUPPORT)

/**************************************/
//! EOF
/**************************************/
