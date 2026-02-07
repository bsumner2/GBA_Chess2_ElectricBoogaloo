    .section .bss
    .align 2
    .global KEY_CURR
    .type KEY_CURR %object
    .size KEY_CURR, 2
    .global KEY_PREV
    .type KEY_PREV %object
    .size KEY_PREV, 2
KEY_CURR:
    .zero 2
KEY_PREV:
    .zero 2


    .section .text
    .align 2
    .thumb_func
    .global Key_Poll
    .type Key_Poll %function
Key_Poll:
    MOV r0, #1
    LSL r1, r0, #12
    SVC #0x04
    LDR r0, =KEY_CURR
    LDR r0, [r0]
    BX lr
    .size Key_Poll, .-Key_Poll
    


    .section .iwram,"ax", %progbits
    .align 2
    .arm
    .global Chess_BitOps_Popcount64
    .type Chess_BitOps_Popcount64 %function
Chess_BitOps_Popcount64:
    LDR r2, =0xAAAAAAAA

    ANDS r3, r2, r0  // r3 = (lowest sig WORD of u64 param)&0xAAAAAAAA
    SUBNE r0, r0, r3, LSR #1  // r0-=(0xAAAAAAAA&r0)>>1
    
    ANDS r3, r2, r1  // same thing but now for MSW or param0:u64
    SUBNE r1, r1, r3, LSR #1


    LDR r2, =0x33333333

    AND r3, r2, r0, LSR #2
    ANDS r0, r0, r2
    ADDNE r0, r0, r3
    MOVEQ r0, r3

    AND r3, r2, r1, LSR #2
    ANDS r1, r1, r2
    ADDNE r1, r1, r3
    MOVEQ r1, r3


    LDR r2, =0x0F0F0F0F

    AND r3, r2, r0, LSR #4
    ANDS r0, r0, r2
    ADDNE r0, r0, r3
    MOVEQ r0, r3
    
    AND r3, r2, r1, LSR #4
    ANDS r1, r1, r2
    ADDNE r1, r1, r3
    MOVEQ r1, r3

    
    // r2 &= r2>>3 
    // := r2 = 0x0F0F0F0F&(0x0F0F0F0F>>3) = 0x0F0F0F0F&0x01E1E1E1 = 0x01010101
    AND r2, r2, r2, LSR #3
    MUL r3, r0, r2
    MLA r0, r1, r2, r3
    LSR r0, r0, #24

    BX lr
/*
.if 0
.LChess_BitOps_Popcount_Masks:
    .word 0xAAAAAAAA
    .word 0x33333333
    .word 0x0F0F0F0F
.endif
*/
    .size Chess_BitOps_Popcount64, .-Chess_BitOps_Popcount64


     .align 2
    .arm
    .global Chess_BitOps_CLZ64
    .type Chess_BitOps_CLZ64 %function
Chess_BitOps_CLZ64:
    TEQ r1, #0
    MOVEQ r1, r0
    MOVEQ r0, #32
    MOVNE r0, #0
/*
    TEQ r1, #0
    MOVEQS r0, r0, LSL #1
    MOVEQ r0, #32
    TEQNE r1, #0
    BXEQ lr
*/
    TEQEQ r1, #0
    MOVEQ r0, r0, LSL #1
    BXEQ lr

    MVN r3, #0x10000
    ADD r3, r3, #1
    
    TST r1, r3
    ORREQ r0, r0, #16
    LSLEQ r1, r1, #16
    LSL r3, r3, #8
    
    TST r1, r3
    ORREQ r0, r0, #8
    LSLEQ r1, r1, #8
    LSL r3, r3, #4

    TST r1, r3
    ORREQ r0, r0, #4
    LSLEQ r1, r1, #4
    LSL r3, r3, #2

    TST r1, r3
    ORREQ r0, r0, #2
    LSLEQ r1, r1, #2
    LSL r3, r3, #1
    
    TST r1, r3
    ORREQ r0, r0, #1    

    BX lr
    .size Chess_BitOps_CLZ64, .-Chess_BitOps_CLZ64


    .align 2
    .arm
    .global Chess_BitOps_RelWordCTZ64
    .type Chess_BitOps_RelWordCTZ64 %function
    // Params: r0: Relevant word to count flipped isolated trailing zeros from
    //         r1: Either 32 or 0 depending on whether least sig bit was on
    //             lower 32bit word or the upper 32bit word.
Chess_BitOps_RelWordCTZ64:
    LDR r2, =0xAAAAAAAA

    ANDS r3, r2, r0  // r3 = rel_word&0xAAAAAAAA
    SUBNE r0, r0, r3, LSR #1  // r0-=r3:=r0=(0xAAAAAAAA&r0)>>1
    // r0 = rel_word - ((rel_word&0xAAAAAAAA)>>1)

    LDR r2, =0x33333333

    AND r3, r2, r0, LSR #2
    ANDS r0, r0, r2
    ADDNE r0, r0, r3
    MOVEQ r0, r3

    LDR r2, =0x0F0F0F0F

    AND r3, r2, r0, LSR #4
    ANDS r0, r0, r2
    ADDNE r0, r0, r3
    MOVEQ r0, r3
    
    // r2 &= r2>>3 
    // := r2 = 0x0F0F0F0F&(0x0F0F0F0F>>3) = 0x0F0F0F0F&0x01E1E1E1 = 0x01010101
    AND r2, r2, r2, LSR #3
    MUL r3, r0, r2
    ADD r0, r1, r3, LSR #24
    
    BX lr


    LDR r2, =0xAAAAAAAA

    ANDS r3, r2, r0  // r3 = rel_word&0xAAAAAAAA
    SUBNE r0, r0, r3, LSR #1  // r0-=r3:=r0=(0xAAAAAAAA&r0)>>1
    // r0 = rel_word - ((rel_word&0xAAAAAAAA)>>1)

    LDR r2, =0x33333333

    AND r3, r2, r0, LSR #2
    ANDS r0, r0, r2
    ADDNE r0, r0, r3
    MOVEQ r0, r3

    LDR r2, =0x0F0F0F0F

    AND r3, r2, r0, LSR #4
    ANDS r0, r0, r2
    ADDNE r0, r0, r3
    MOVEQ r0, r3
    
    // r2 &= r2>>3 
    // := r2 = 0x0F0F0F0F&(0x0F0F0F0F>>3) = 0x0F0F0F0F&0x01E1E1E1 = 0x01010101
    AND r2, r2, r2, LSR #3
    MUL r3, r0, r2
    ADD r0, r1, r3, LSR #24
    
    BX lr
    .size Chess_BitOps_RelWordCTZ64, .-Chess_BitOps_RelWordCTZ64

    .align 2
    .arm
    .global Chess_BitOps_CTZ64
    .type Chess_BitOps_CTZ64 %function
Chess_BitOps_CTZ64:
    TEQ r0, #0
    MOVEQ r0, r1
    MOVEQ r1, #32
    MOVNE r1, #0

    TEQEQ r0, #0
    MOVEQ r0, r1, LSL #1
    BXEQ lr

    // r0 = relevant word (word containing LSB. all other words irrelevant),
    //    = rel_word (for short).

    NEG r2, r0  // r2 = NEGATE(r0) = -rel_word
    AND r0, r0, r2  // r0 &= r2 := r0 &= NEGATE(r0) := rel_word&-rel_word
    SUB r0, r0, #1  // r0 = (rel_word&-rel_word)-1 := ISOLATE_LSBIT(rel_word)-1
    
    B Chess_BitOps_RelWordCTZ64
    
    .size Chess_BitOps_CTZ64, .-Chess_BitOps_CTZ64

    .align 2
    .arm
    .global Chess_BitOps_GetSquare
    .type Chess_BitOps_GetSquare %function
Chess_BitOps_GetSquare:
    TEQ r0, #0
    MOVEQ r0, r1
    MOVEQ r1, #32
    MOVNE r1, #0

    TEQEQ r0, #0
    MVNEQ r0, #0
    BXEQ lr
    
    STMDB sp!, { r0, lr }
    SUB r0, r0, #1
    BL Chess_BitOps_RelWordCTZ64
    
    LDMIA sp!, { r1, lr }
    LSR r1, r1, r0
    TEQ r1, #1
    MVNNE r0, #0
    BX lr
    .size Chess_BitOps_GetSquare, .-Chess_BitOps_GetSquare
