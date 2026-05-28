/**************************************/
#include "../../include/video/AsmMacros.h"
/**************************************/
#include "../../include/video/ulc_Specs.h"
/**************************************/

.section .iwram, "ax", %progbits
.balign 4
.arm

@ Macros
.macro NextNybble
    ADDS    r6, r6, #0x20000000
    LDRCS   r7, [r6, #0x04]!
    MOVCC   r7, r7, lsr #0x04
.endm

@ Función que decodifica un bloque
.global ulc_DecodeBlock
ulc_DecodeBlock:
    STMFD   sp!, {r4-fp,lr}
    LDR     r4, =ulc_State
    LDR     r3, =ulc_OutputBuffer
    
    LDR     r2, [r4, #0x08]
    CMP     r2, #0x00
    BEQ     .LDecodeBlock_Exit
    
    LDR     r1, [r4, #0x04]
    MOVS    r0, r1, lsl #0x1F
    BMI     .LDecodeBlock_Exit
    
    SUBS    r1, r1, #0x04
    STR     r1, [r4, #0x04]
    
    LDRH    fp, [r2, #0x04]
    LDR     r6, [r4, #0x0C]
    LDRH    r4, [r4, #0x02]
    
    @ Usar instrucción MOV con constante rotada
    MOV     r9, #0x5000
    ADD     r9, r9, #0x45
    ADD     r9, r9, #0x0F00
    
    AND     ip, r6, #0x03
    LDR     r7, [r6, -ip]!
    ORR     r6, r6, ip, lsl #29
    MOVS    ip, ip, lsl #3
    MOVNE   r7, r7, lsr ip
    
    AND     r5, r7, #0x0F
    ORR     r9, r9, r5, lsl #16
    NextNybble
    
    B       .LDecodeCoefs_ChangeQuant

.LDecodeCoefs_ChangeQuant:
    AND     r5, r7, #0x0F
    NextNybble
    CMP     r5, #0x0E
    BHI     .LDecodeCoefs_Stop_NoiseFill
    MOVCC   lr, r5
    BCC     1f
0:  AND     r5, r7, #0x0F
    NextNybble
    CMP     r5, #0x0F
    SUBEQ   r5, r0, fp, asr #0x10
    BEQ     .LDecodeCoefs_ZerosRun_PostBiasCore
    ADD     lr, r5, #0x0E
1:  ADDCC   r5, r9, lr, lsl #0x07
    STRH    r5, .LDecodeCoefs_Normal_Shifter

.LDecodeCoefs_DecodeLoop:
    SUBS    r5, r0, r7, lsl #0x1C
    BVS     .LDecodeCoefs_NoiseFill
    BEQ     .LDecodeCoefs_ZerosRun
    CMP     r5, #0x10000000
    BEQ     .LDecodeCoefs_EscapeCode
    CMN     r5, #0x10000000
    BEQ     .LDecodeCoefs_ZerosRunLong

.LDecodeCoefs_Normal:
    ADR     ip, .LDecodeCoefs_Normal_Uncompanded
    LDR     r5, [ip, r5, lsr #0x1C-2]
    NextNybble
.LDecodeCoefs_Normal_Shifter:
    MOV     r5, r5, asr #0x00
    STR     r5, [sl], #0x04
    ADDS    fp, fp, #0x00010000
    BCC     .LDecodeCoefs_DecodeLoop
    B       .LDecodeCoefs_NoMoreCoefs

.LDecodeCoefs_Normal_Uncompanded:
    .word 0x00000000,0x01000000,0x04000000,0x09000000
    .word 0x10000000,0x19000000,0x24000000,0x31000000
    .word 0x00000000,-0x31000000,-0x24000000,-0x19000000
    .word -0x10000000,-0x09000000,-0x04000000,-0x01000000

.LDecodeCoefs_EscapeCode:
    NextNybble
    B       .LDecodeCoefs_ChangeQuant

.LDecodeCoefs_NoiseFill:
    NextNybble
    AND     r5, r7, #0x0F
    NextNybble
    AND     ip, r7, #0x0F
    NextNybble
    ORR     r5, ip, r5, lsl #0x04
    AND     ip, r7, #0x0F
    NextNybble
    MOVS    ip, ip, lsr #0x01
    ADC     r5, r5, r5
    ADD     ip, ip, #0x01
    MOV     r2, ip
    MUL     ip, r2, ip
    ADD     r5, r5, #0x10
    MOV     ip, ip, lsl #8
    MOVS    ip, ip, lsr lr
    ADCS    ip, ip, #0x00
    BEQ     .LDecodeCoefs_ZerosRun_PostBiasCore
    ADD     fp, fp, r5, lsl #0x10
0:  SUB     lr, lr, r5, lsl #0x08
    EOR     r5, r6, r7, ror #0x17
1:  EOR     r5, r5, r5, lsl #0x0D
    EOR     r5, r5, r5, lsr #0x11
    EORS    r5, r5, r5, lsl #0x05
    RSBMI   ip, ip, #0x00
    ADDS    lr, lr, #0x00000100
    STR     ip, [sl], #0x04
    BCC     1b
2:  CMP     fp, #0x00010000
    BCS     .LDecodeCoefs_DecodeLoop
    B       .LDecodeCoefs_NoMoreCoefs

.LDecodeCoefs_ZerosRun:
    NextNybble
    AND     r5, r7, #0x0F
    NextNybble
    ADD     r5, r5, #0x01
.LDecodeCoefs_ZerosRun_PostBiasCore:
    ADD     fp, fp, r5, lsl #0x10
0:  MOVS    ip, r5, lsl #0x1F
    STRMI   r0, [sl], #0x04
    STMCSIA sl!, {r0-r1}
    MOVS    r5, r5, lsr #0x02
1:  STMNEIA sl!, {r0-r3}
    SUBNES  r5, r5, #0x01
    BNE     1b
2:  CMP     fp, #0x00010000
    BCS     .LDecodeCoefs_DecodeLoop
    B       .LDecodeCoefs_NoMoreCoefs

.LDecodeCoefs_ZerosRunLong:
    NextNybble
    AND     r5, r7, #0x0F
    NextNybble
    AND     ip, r7, #0x0F
    NextNybble
    ORR     r5, ip, r5, lsl #0x04
    ADD     r5, r5, #0x21
    B       .LDecodeCoefs_ZerosRun_PostBiasCore

.LDecodeCoefs_Stop_NoiseFill:
    AND     ip, r7, #0x0F
    NextNybble
    AND     r5, r7, #0x0F
    NextNybble
    ORR     r5, r5, r7, lsl #0x1C
    MOV     r5, r5, ror #0x1C
    NextNybble
1:  ADD     ip, ip, #0x01
    MUL     r1, ip, ip
    MUL     r2, r5, r5
    MOV     r1, r1, lsl #6
    SUBS    r2, r0, r2, lsl #13
    MVNEQ   r2, #0x00
    EOR     r5, r6, r7, ror #0x17
1:  EOR     r5, r5, r5, lsl #0x0D
    EOR     r5, r5, r5, lsr #0x11
    EORS    r5, r5, r5, lsl #0x05
    MOV     r3, r1, lsr lr
    RSBMI   r3, r3, #0x00
    UMULL   r0, r1, r2, r1
    ADDS    fp, fp, #0x00010000
    STR     r3, [sl], #0x04
    BCC     1b

.LDecodeCoefs_NoMoreCoefs:
    LDR     r5, =ulc_State
    STRH    r4, [r5, #0x02]
    B       .LDecodeBlock_Exit

.LDecodeBlock_Exit:
    LDMFD   sp!, {r4-fp,lr}
    BX      lr