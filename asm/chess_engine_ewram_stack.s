    .extern _sbrk_r
    .extern __getreent
    .section .bss
    .align 2
    .global Chess_Engine_EWRAM_Stack_Top
    .global Chess_Engine_EWRAM_Stack_Bottom
    .type Chess_Engine_EWRAM_Stack_Top %object
    .type Chess_Engine_EWRAM_Stack_Bottom %object
    .size Chess_Engine_EWRAM_Stack_Top, .-Chess_Engine_EWRAM_Stack_Top
    .size Chess_Engine_EWRAM_Stack_Bottom, .-Chess_Engine_EWRAM_Stack_Bottom
Chess_Engine_EWRAM_Stack_Bottom:
    .zero 4
Chess_Engine_EWRAM_Stack_Top:
    .zero 4


    .section .iwram,"ax", %progbits
    .align 2
    .arm
    .global Chess_Engine_Stack_SetToEWRAM
    .type Chess_Engine_Stack_SetToEWRAM %function
Chess_Engine_Stack_SetToEWRAM:
    LDR r0, =Chess_Engine_EWRAM_Stack_Top  // &(EWRAM_Stack_Top_ptr)
    LDR r0, [r0]  // EWRAM_Stack_Top_ptr
    TEQ r0, #0  // is EWRAM_Stack_Top_Ptr NULL? I.e.: not allocated and inited
    BXEQ lr  // If EWRAM_Stack_Top_Ptr==NULL: never inited -> return FALSE
    MOV sp, r0
    MOV r0, #1
    BX lr
    .size Chess_Engine_Stack_SetToEWRAM, .-Chess_Engine_Stack_SetToEWRAM

    .align 2
    .arm
    .type Chess_Engine_Get_StackPageBreak %function
Chess_Engine_Get_StackPageBreak:
    // r0: alloc_size
    STMDB sp!, { r0, lr }
    TEQ r0, #0
    MOVEQ r1, r0
    ADDEQ r0, r0, #4
    lDMEQIA sp!, { pc }
    BL __getreent
    LDR r1, [sp]
    BL _sbrk_r
    CMP r0, #-1
    MOVEQ r0, #0
    MOVEQ r1, r0
    ADDEQ sp, sp, #4
    LDMEQIA sp!, { pc }
    LDMIA sp!, { r1 }
    ADDS r1, r1, r0
    LDMIA sp!, { pc }
    .size Chess_Engine_Get_StackPageBreak, .-Chess_Engine_Get_StackPageBreak


    .align 2
    .arm
    .global Chess_Engine_Initialize_EWRAM_StackRegion
    .type Chess_Engine_Initialize_EWRAM_StackRegion %function
    // Region size
Chess_Engine_Initialize_EWRAM_StackRegion:
    STMDB sp!, {r4, r5, lr}
    LDR r4, =Chess_Engine_EWRAM_Stack_Bottom
    LDR r5, =Chess_Engine_EWRAM_Stack_Top
    LDR r1, [r4]  // Chess_Engine_EWRAM_Stack_Bottom
    LDR r2, [r5]  // Chess_Engine_EWRAM_Stack_Top
    MOV r3, #0
    TEQ r1, #0  // if (Chess_Engine_EWRAM_Stack_Bottom!=NULL)
    ORRNE r3, r3, #1
    TEQ r2, #0
    ORRNE r3, r3, #2
    TEQ r3, #0
    BNE .LChess_Engine_SomeVarsAlready_Inited
    MVN r1, #3
    AND r0, r0, r1  // r0 &= ~3 = 0xFFFFFFFCUL => set buf size to nearest 
                     // word-aligned size
    BL Chess_Engine_Get_StackPageBreak
    TEQ r0, #0
    TEQNE r1, #0
    // If either buffer was not set, even if only 1 not set, then failure case
    // -> return FALSE
    LDMEQIA sp!, { r4, r5, lr }
    BXEQ lr
    STR r0, [r4]  // Bottom := returned ptr from _sbrk_r
    STR r1, [r5]  // Top := Bottom + FLOOR<Base4>(param#stack_buffer_size)
    LDMIA sp!, { r4, r5, lr }
    MOV r0, #1
    BX lr
 .LChess_Engine_SomeVarsAlready_Inited:
    LDMIA sp!, { r4, r5, lr }
    TEQ r3, #3
    MOVEQ r0, #1  // ==3 implies both stack ptrs, top & bottom are inited. 
                  // Successful State -> return TRUE.
    MOVNE r0, #0  // !=0 && !=3 implies one stack ptr inited, but not other.
                  // Failure State -> return FALSE
    BX lr
    .size Chess_Engine_Initialize_EWRAM_StackRegion, .-Chess_Engine_Initialize_EWRAM_StackRegion
