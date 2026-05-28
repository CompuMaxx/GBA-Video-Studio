@ ulc_Sync.s - Versión dummy para SINGLE_BUFFER=1
@ No hace nada porque no necesitamos sync de DMA

.section .iwram, "ax", %progbits
.balign 4
.arm

.global ulc_Sync
.global ulc_Sync1ch
.global ulc_Sync2ch

ulc_Sync:
ulc_Sync1ch:
ulc_Sync2ch:
    bx  lr

.size   ulc_Sync, .-ulc_Sync
.size   ulc_Sync1ch, .-ulc_Sync1ch
.size   ulc_Sync2ch, .-ulc_Sync2ch