#define Chess_AI__INTERNAL_Quiesce Chess_BoardState_Score
    .equ CHESS_PIECE_ALL_TYPES_COUNT,                   12

    .equ CHESS_PIECE_BLACK_TYPES_IDX_OFS,               6
    
    .equ CHESS_BOARD_STATE_GENERATION_OFS,              184

    .equ CHESS_TTABLE_ENTRY_DEPTH_FIELD_OFS,            14
    .equ CHESS_TTABLE_ENTRY_GEN_FIELD_OFS,              15
    .equ CHESS_TTABLE_ENTRY_TIME_TO_LIVE,               (MAX_DEPTH/2 + 2)
    .equ CHESS_PIECE_TYPE_PAWN, 0x00
    .equ CHESS_PIECE_TYPE_ROOK, 0x01
    .equ CHESS_PIECE_TYPE_KNIGHT, 0x02
    .equ CHESS_PIECE_TYPE_BISHOP, 0x03
    .equ CHESS_PIECE_TYPE_QUEEN, 0x04
    .equ CHESS_PIECE_TYPE_KING, 0x05

    .equ CHESS_PIECE_WHITE_PAWN, 0x00
    .equ CHESS_PIECE_WHITE_ROOK, 0x01
    .equ CHESS_PIECE_WHITE_KNIGHT, 0x02
    .equ CHESS_PIECE_WHITE_BISHOP, 0x03
    .equ CHESS_PIECE_WHITE_QUEEN, 0x04
    .equ CHESS_PIECE_WHITE_KING, 0x05

    .equ CHESS_PIECE_BLACK_PAWN, 0x80
    .equ CHESS_PIECE_BLACK_ROOK, 0x81
    .equ CHESS_PIECE_BLACK_KNIGHT, 0x82
    .equ CHESS_PIECE_BLACK_BISHOP, 0x83
    .equ CHESS_PIECE_BLACK_QUEEN, 0x84
    .equ CHESS_PIECE_BLACK_KING, 0x85

    .equ MOVE_FLAG_NONE,                                0x00
    .equ MOVE_FLAG_CAPTURE,                             0x01
    .equ MOVE_FLAG_DOUBLE_PUSH,                         0x02
    .equ MOVE_FLAG_EN_PASSENT,                          0x04
    .equ MOVE_FLAG_CASTLING,                            0x08
    .equ MOVE_FLAG_MVTYPE_MASK,                         0x0F
 
    .equ MOVE_FLAG_PROMO_QUEEN,                         0x10
    .equ MOVE_FLAG_PROMO_ROOK,                          0x20
    .equ MOVE_FLAG_PROMO_BISHOP,                        0x40
    .equ MOVE_FLAG_PROMO_KNIGHT,                        0x80
    .equ MOVE_FLAG_PROMO_MASK,                          0xF0

    .equ CHESS_MOVE_DEST_MASK,                          0x0000003F
    .equ CHESS_MOVE_ORIGIN_MASK,                        0x00000FC0
    .equ CHESS_MOVE_CAPTURE_MASK,                       0x0000F000
    .equ CHESS_MOVE_ATTACKER_MASK,                      0x000F0000
    .equ CHESS_MOVE_FLAGS_MASK,                         0xFF000000

    .equ CHESS_MOVE_DEST_SHAMT,                         0
    .equ CHESS_MOVE_ORIGIN_SHAMT,                       6
    .equ CHESS_MOVE_CAPTURE_SHAMT,                      12
    .equ CHESS_MOVE_ATTACKER_SHAMT,                     16
    .equ CHESS_MOVE_FLAGS_SHAMT,                        24

    .equ CHESS_ZOBRIST_BOARD_KEY_OFS,                   0
    .equ CHESS_ZOBRIST_SIDE_TO_MOVE_KEY_OFS,            6144
    .equ CHESS_ZOBRIST_CASTLE_RIGHTS_KEY_OFS,           6152
    .equ CHESS_ZOBRIST_CASTLE_FORFEITURE_KEY_OFS,       6280
    .equ CHESS_ZOBRIST_EN_PASSENT_KEY_OFS,              6408
    .equ CHESS_ZOBRIST_WHITE_PAWN_KEYS_REL_OFS,         0
    .equ CHESS_ZOBRIST_WHITE_ROOK_KEYS_REL_OFS,         512
    .equ CHESS_ZOBRIST_WHITE_KNIGHT_KEYS_REL_OFS,       1024
    .equ CHESS_ZOBRIST_WHITE_BISHOP_KEYS_REL_OFS,       1536
    .equ CHESS_ZOBRIST_WHITE_QUEEN_KEYS_REL_OFS,        2048
    .equ CHESS_ZOBRIST_WHITE_KING_KEYS_REL_OFS,         2560
    .equ CHESS_ZOBRIST_BLACK_PAWN_KEYS_REL_OFS,         3072
    .equ CHESS_ZOBRIST_BLACK_ROOK_KEYS_REL_OFS,         3584
    .equ CHESS_ZOBRIST_BLACK_KNIGHT_KEYS_REL_OFS,       4096
    .equ CHESS_ZOBRIST_BLACK_BISHOP_KEYS_REL_OFS,       4608
    .equ CHESS_ZOBRIST_BLACK_QUEEN_KEYS_REL_OFS,        5120
    .equ CHESS_ZOBRIST_BLACK_KING_KEYS_REL_OFS,         5632
    .equ CHESS_ZOBRIST_PIECE_TYPE_BOARD_KEYS_REL_OFS,   512
    .equ CHESS_ENGINE_KILLERMOVES_TABLE_SIZE,           (MAX_DEPTH*2*4)
    .equ CHESS_ENGINE_HISTORY_HEURISTICS_TABLE_SIZE,    (64*64*4)
    .equ CHESS_ENGINE_COUNTERMOVES_TABLE_SIZE,          (64*64*4)


    .macro ASSERT_ON_FAIL caller, failure_cond, expr_descriptor
        
        LDR\failure_cond r0, =Chess_AI_Search_FileName
        LDR\failure_cond r1, =__LINE__
        LDR\failure_cond r2, =\caller
        LDR\failure_cond r3, =\expr_descriptor
        LDR\failure_cond r12, =__ensure_func
        
        BX\failure_cond r12
    .endm

    .extern __assert_func
    .extern Chess_MoveList_Create
    .extern Chess_BitOps_RelWordCTZ64
    .extern Chess_MoveList__INTERNAL__QuickSort
    .extern Chess_Engine_Stack_SetToEWRAM
    .extern chess_engine_zobrist_table
    .extern Chess_Engine_MakeMove
    .extern Chess_Engine_UnmakeMove
    .extern Chess_Engine_AttackOverlap
    .extern Chess_BoardState_Score
    .section .rodata
    .align 2
    .type Chess_AI_Search_FileName %object
Chess_AI_Search_FileName:
    .asciz "asm/chess_ai_search.s"
    .size Chess_AI_Search_FileName, .-Chess_AI_Search_FileName

    .align 2
    .type Chess_Piece_Importance_Map %object
Chess_Piece_Importance_Map:
    .word 1,6,3,4,9,100
    .zero 8  /* 8 bytes of padding, for black pieces starting at word idx 8 */
    .word 1,6,3,4,9,100
    .size Chess_Piece_Importance_Map, .-Chess_Piece_Importance_Map

    .section .bss
    .align 2
    .type chess_movelist_sort_scores_buffer %object
    .size chess_movelist_sort_scores_buffer, (MAX_MOVES*4)
chess_movelist_sort_scores_buffer:
    .zero MAX_MOVES*4
    .section .sbss
    .align 2
    .global chess_engine_transposition_table
    .global chess_engine_killermoves_table 
    .global chess_engine_history_heuristics_table
    .global chess_engine_countermoves_table
    .type chess_engine_history_heuristics_table %object
    .type chess_engine_transposition_table %object
    .type chess_engine_killermoves_table %object
    .type chess_engine_countermoves_table %object
    .size chess_engine_transposition_table, 131080
    .size chess_engine_killermoves_table, CHESS_ENGINE_KILLERMOVES_TABLE_SIZE 
    .size chess_engine_history_heuristics_table, CHESS_ENGINE_HISTORY_HEURISTICS_TABLE_SIZE
    .size chess_engine_countermoves_table, CHESS_ENGINE_COUNTERMOVES_TABLE_SIZE
chess_engine_transposition_table:
    .zero 131080
chess_engine_killermoves_table:
    .zero CHESS_ENGINE_KILLERMOVES_TABLE_SIZE
chess_engine_history_heuristics_table:
    .zero CHESS_ENGINE_HISTORY_HEURISTICS_TABLE_SIZE
chess_engine_countermoves_table:
    .zero CHESS_ENGINE_COUNTERMOVES_TABLE_SIZE

    .section .iwram,"ax", %progbits
    .align 2
    .arm
    .global Chess_Engine_ZobristHash_Compute
    .type Chess_Engine_ZobristHash_Compute %function
    // r0: Occupancy Array r1: game state
Chess_Engine_ZobristHash_Compute:
    STMDB sp!, { r4-r10, lr }
    LDR r10, =chess_engine_zobrist_table
    MOV r9, r0  // r9: occupancy array
    MOV r8, r1  // r8: game state
    MOV r6, #0  // r6 = hash#lsw
    MOV r7, r6  // r7 = hash#msw
    MOV r5, r6  // r5 = piece type
    MOV r12, r6  // r12 = bit ofs (0:in lsw, 32: in msw)
    B .LChess_Engine_ZobristHash_Compute_BoardKeysLoop_FirstPass
.LChess_Engine_ZobristHash_Compute_BoardKeysLoop:
        ADD r5, r5, #1
        ADD r10, r10, #CHESS_ZOBRIST_PIECE_TYPE_BOARD_KEYS_REL_OFS
        CMP r5, #CHESS_PIECE_ALL_TYPES_COUNT
        BGE .LChess_Engine_ZobristHash_Compute_GameStateKeys
        TEQ r5, #CHESS_PIECE_BLACK_TYPES_IDX_OFS
        ADDEQ r9, r9, #16  // Skip over the middle two occupancy masks, which are
                           // type-invariant occ masks by team, put in middle to 
                           // keep white and black piece occupancies aligned at
                           // index 8
.LChess_Engine_ZobristHash_Compute_BoardKeysLoop_FirstPass:
            LDR r4, [r9], #4
            TEQ r4, #0
            TEQEQ r12, #32
            BEQ .LChess_Engine_ZobristHash_Compute_BoardKeysLoop
            TEQ r4, #0
            MOVEQ r12, #32
            BEQ .LChess_Engine_ZobristHash_Compute_BoardKeysLoop_FirstPass
.LChess_Engine_ZobristHash_Compute_BoardKeysLoop_CurWord:
            NEG r0, r4
            AND r0, r0, r4  // r0:= curword&-curword
            EOR r4, r4, r0
            SUB r0, r0, #1
            MOV r1, r12
            BL Chess_BitOps_RelWordCTZ64
            ADD r0, r10, r0, LSL #3
            LDM r0, { r0,r1 }
            EOR r6, r6, r0
            EOR r7, r7, r1
            TEQ r4, #0
            BNE .LChess_Engine_ZobristHash_Compute_BoardKeysLoop_CurWord
            EORS r12, r12, #32
            BEQ .LChess_Engine_ZobristHash_Compute_BoardKeysLoop
            BNE .LChess_Engine_ZobristHash_Compute_BoardKeysLoop_FirstPass
.LChess_Engine_ZobristHash_Compute_GameStateKeys:
     // Now Cold Registers: 4 (was occ#curword), 5 (was piece type), 
     //                     9 (was occ array), 12 (was bit ofs)
    LDRB r4, [r8, #2]!
    TEQ r4, #0
    LDMEQIA r10!, { r4, r5 }
    EOREQ r6, r6, r4
    EOREQ r7, r7, r5
    MOV r9, #0
    LDRB r4, [r8, #1]!
.LChess_Engine_ZobristHash_Compute_CastleRights_Loop:
        TEQ r9, #0
        ANDEQ r5, r4, #15
        ADDEQ r5, r10, r5, LSL #3
        ANDNE r5, r4, #0xF0
        ADDNE r5, r10, r5, LSR #1
        ADD r10, r10, #128
        LDMIA r5, { r0, r1 }
        EOR r6, r6, r0
        EOR r7, r7, r1
        TEQ r9, #0
        MOVEQ r9, #1
        BEQ .LChess_Engine_ZobristHash_Compute_CastleRights_Loop
    MOV r0, r6
    MOV r1, r7
    MOV r2, r10
    ADD r3, r8, #1
    LDMIA sp!, { r4-r10, lr }
    LDRB r3, [r3]
    CMP r3, #8
    BXHS lr
    ADD r2, r2, r3, LSL #3
    LDM r2, { r2, r3 }
    EOR r0, r0, r2
    EOR r1, r1, r3
    BX lr
    .size Chess_Engine_ZobristHash_Compute, .-Chess_Engine_ZobristHash_Compute

    .align 2
    .arm
    .global Chess_MoveList_Sort
    .type Chess_MoveList_Sort %function
Chess_MoveList_Sort:
    // r0: movelist:Chess_Move_t* r1: move_ct:u32 r2: ply:u32 r3: tt_move:Chess_Move_t Stack+0: prev_move:Chess_Move_t
    TEQ r1, #0
    BXEQ lr
    STMDB sp!, { r0-r1, r4-r10, r12 }
    LDR r4, =chess_movelist_sort_scores_buffer
    LDR r10, =chess_engine_killermoves_table
    ADD r2, r10, r2, LSL #3

    MOV r12, #CHESS_MOVE_DEST_MASK
    ORR r12, r12, r12, LSL #CHESS_MOVE_ORIGIN_SHAMT
    LDR r10, =Chess_Piece_Importance_Map
    ADD r5, sp, #(4*(1+1+1+1+10-4))  // 1(r0)+1(r1)+1(r12)+(1+10-4)(r4-r10 u-l+1 = number of registers in range)*4bytes/reg
    LDR r5, [r5]  // dig prev_move param out of the stack
    TEQ r5, #0
    LDR r7, =chess_engine_history_heuristics_table

    LDRNE r6, =chess_engine_countermoves_table
    ANDNE r5, r5, r12  // r5 = prev_move#(dest,origin)
    ADDNE r6, r6, r5, LSL #2  // r6:= &((u32*)chess_engine_countermoves_table)[prev_move#origin][prev_move#dest]
    LDRNE r6, [r6]  // r6 = countermoves[prev_move#(dest,origin)]. If there is a countermove, itll be non-zero,
                    //      Otherwise, if prev_move == NO_MOVE(:=0) or if NO_MOVE==countermoves[prev_move#(dest,origin)], then
                    //      countermove (r6) :=0.
    
    B .LChess_MoveList_Sort_ScoreLoop_FirstPass
.LChess_MoveList_Sort_ScoreLoop:
        SUBS r1, r1, #1
        BCC .LChess_MoveList_Sort_ScoreLoopBreak
.LChess_MoveList_Sort_ScoreLoop_FirstPass:
        LDR r5, [r0], #4
        TEQ r3, r5
        MOVEQ r8, #0x01000000
        STREQ r8, [r4], #4
        BEQ .LChess_MoveList_Sort_ScoreLoop
        // r0: &moves[i+1] r1:loop_iters_remaining r2: &killer_mvs[ply]
        // r4: &score_buffer[i+1] r5: moves[i]
        // r6 countermove[prev_move#(dest,origin) r7 = &history_heuristics_table
        // r8: score
        // r12: heuristics table index mask (formed by: getting bits for origin
        //      and dest squares from move bitfield)
        MOV r8, #15
        TST r5, #(MOVE_FLAG_CAPTURE<<CHESS_MOVE_FLAGS_SHAMT)

        ANDNE r9, r8, r5, LSR #CHESS_MOVE_ATTACKER_SHAMT
        ANDNE r8, r8, r5, LSR #CHESS_MOVE_CAPTURE_SHAMT
        // Get importance mapping of captured type
        LDRNE r8, [r10, r8, LSL #2]
        // Get importance mapping of attacker type
        LDRNE r9, [r10, r9, LSL #2] 
        // r8:= importance[captured]<<3-importance[attacker]
        RSBNE r8, r9, r8, LSL #3
        // r8:=0x00800000 + importance[captured]<<3 - importance[attacker]
        ADDNE r8, r8, #0x00800000
        STRNE r8, [r4], #4
        BNE .LChess_MoveList_Sort_ScoreLoop
        
        LDR r8, [r2]  // r8: killer_moves[ply][0]
        TEQ r5, r8  // Test move[i]^killer_moves[ply][0]
        MOVEQ r8, #0x00400000
        MOVNE r8, #0x00300000
        TEQNE r5, r6  // TEST EQUALITY (move[i], countermove)
        STREQ r8, [r4], #4
        BEQ .LChess_MoveList_Sort_ScoreLoop

        LDR r8, [r2, #4]
        TEQ r5, r8
        MOVEQ r8, #0x0020000
        ANDNE r8, r5, r12  // r8 = move[i]&CHESS_MOVE_DEST_MASK|CHESS_MOVE_ORIGIN_MASK
        ADDNE r8, r7, r8, LSL #2  // r8 = &history_heuristics_table[move[i]#(dest,origin)]
        LDRNE r8, [r8]  // r8 = history_heuristics_table[move[i]#(dest,origin)]
        STR r8, [r4], #4
        SUBS r1, r1, #1
        BCS .LChess_MoveList_Sort_ScoreLoop_FirstPass
.LChess_MoveList_Sort_ScoreLoopBreak:
    LDM sp, { r0, r2 }
    STR lr, [sp, #4]
    LDR r1, =chess_movelist_sort_scores_buffer
    BL Chess_MoveList__INTERNAL__QuickSort
    LDMIA sp!, { r0,r1, r4-r10, r12 }
    BX r1
    .size Chess_MoveList_Sort, .-Chess_MoveList_Sort
    

    .section .rodata
    .align 2
    .type Chess_Engine_TTable_Probe__FUNC__Str %object
    .type Chess_Engine_TTable_Probe_AssertExpr1 %object
Chess_Engine_TTable_Probe__FUNC__Str:
    .asciz "Chess_Engine_TTable_Probe"
    .size Chess_Engine_TTable_Probe__FUNC__Str, .-Chess_Engine_TTable_Probe__FUNC__Str
    .align 2
Chess_Engine_TTable_Probe_AssertExpr1:
    .asciz "0ULL!=Chess_Engine_Zobrist_Hash(state)"
    .size Chess_Engine_TTable_Probe_AssertExpr1, .-Chess_Engine_TTable_Probe_AssertExpr1
    .section .iwram,"ax", %progbits
    .align 2
    .arm
    .global Chess_TTable_Probe
    .type Chess_TTable_Probe %function
    // r0: state:const Chess_BoardState_t*, r1 = depth
Chess_TTable_Probe:
    STMDB sp!, { r4-r5, r12, lr }
    MOV r4, r1  // r4 = depth
    LDRB r5, [r0, #CHESS_BOARD_STATE_GENERATION_OFS]  // r5 = cur gen

    BL Chess_Engine_ZobristHash_Compute
    TEQ r0, #0
    TEQEQ r1, #0
    ASSERT_ON_FAIL Chess_Engine_TTable_Probe__FUNC__Str, EQ, Chess_Engine_TTable_Probe_AssertExpr1
    LDR r3, =chess_engine_transposition_table
    MOV r2, #CHESS_TTABLE_SIZE
    SUB r2, r2, #1
    ANDS r2, r0, r2
    ADDNE r3, r3, r2, LSL #5  // r3=&ttable[(ttable_size-1)&zhash]
    LDM r3, { r2, r12 }   // r2,r12=ttable[(ttable_size-1)&zhash][SLOT_0].key:u64
    TEQ r2, r0
    TEQEQ r12, r1
    ADDNE r3, r3, #16
    BNE .LChess_TTable_Probe_CheckSlot2
    LDRB r2, [r3, #13]  // r2 = ttable_slot.depth
    CMP r4, r2
    ADDLT r3, r3, #16
    BLT .LChess_TTable_Probe_CheckSlot2
    LDRB r2, [r3, #14]
    RSB r2, r2, r5
    RSBS r2, r2, #CHESS_TTABLE_ENTRY_TIME_TO_LIVE
    MOVCS r0, r3
    LDMCSIA sp!, { r4-r5, r12, lr }
    BXCS lr
    MOV r2, #0
    MOV r12, #0
    STMIA r3!, { r2, r12 }
    ADD r3, r3, #8
.LChess_TTable_Probe_CheckSlot2:
    LDM r3, { r2, r12 }
    TEQ r2, r0
    TEQEQ r12, r1
    LDMNEIA sp!, { r4-r5, r12, lr }
    MOVNE r0, #0
    BXNE lr
    LDRB r2, [r3, #CHESS_TTABLE_ENTRY_DEPTH_FIELD_OFS]  // r2 = ttable_slot.depth
    CMP r4, r2
    LDMLTIA sp!, { r4-r5, r12, lr }
    MOVLT r0, #0
    BXLT lr
    LDRB r2, [r3, #CHESS_TTABLE_ENTRY_GEN_FIELD_OFS]
    RSB r2, r2, r5
    RSBS r2, r2, #CHESS_TTABLE_ENTRY_TIME_TO_LIVE
    MOVCS r0, r3
    MOVCC r0, #0
    MOVCC r1, r0
    STMCC r3, { r0, r1}
    LDMIA sp!, { r4-r5, r12, lr }
    BX lr
    .size Chess_TTable_Probe, .-Chess_TTable_Probe


    
    .align 2
    .arm
    .type Chess_TTable_Decode_Special %function
Chess_TTable_Decode_Special:
    STMDB sp!, { r1-r3 }
    TEQ r8, #0
    BNE .LChess_TTable_Decode_Special_King
    MOV r9, #7
    AND r3, r1, r9
    AND r2, r9, r1, LSR #6
    TEQ r2, r3
    LDMNEIA sp!, { r1-r3 }
    MOVNE r9, #0
    BXNE lr
    AND r3, r9, r1, LSR #(CHESS_MOVE_DEST_SHAMT+3)
    AND r2, r9, r1, LSR #(CHESS_MOVE_ORIGIN_SHAMT+3)  // r2 = origin#rank r3: dest#rank
    TEQ r7, #CHESS_PIECE_BLACK_PAWN
    SUBNE r3, r3, r2  // if piece is white, dest#rank > origin#rank, so do dest-origin
    SUBEQ r3, r2, r3  // if piece is black then origin#rank > dest#rank, so do origin-dest
    CMP r3, #2
    MOVEQ r9, #MOVE_FLAG_DOUBLE_PUSH
    MOVNE r9, #0
    BX lr
.LChess_TTable_Decode_Special_King:
    MOV r9, #0x38
    AND r2, r9, r1
    AND r3, r9, r1, LSR #6
    TEQ r2, r3
    LDMNEIA sp!, { r1-r3 }
    MOVNE r9, #0
    BXNE lr
    TEQ r7, #0x80
    MOVEQ r3, #0x38
    MOVNE r3, #0
    TEQ r2, r3
    LDMNEIA sp!, { r1-r3}
    MOVNE r9, #0
    BXNE lr
    ANDS r3, r1, #7
    TEQ r3, #2  // if dest#file == 2 -> dest#file==FILE C => return castling
    TEQNE r3, #6  // else if dest#file == 6 -> dest#file==FILE G => return castling
    MOVNE r9, #0  // else no castling return 0
    MOVEQ r9, #MOVE_FLAG_CASTLING
    LDMIA sp!, { r1-r3 }
    BX lr
    .size Chess_TTable_Decode_Special, .-Chess_TTable_Decode_Special


    


    .align 2
    .arm
    .type Chess_TTable_Expand_Move %function
Chess_TTable_Expand_Move:
    // r0: state r1: move16
    STMDB sp!, { r4-r9, lr }
    MOV r4, #1
    MOV r2, #3
    TST r1, #0x8000
    ANDNE r3, r2, r1, LSR #6
    // r3: promo shamt
    ORRNE r3, r3, #4
    LSLNE r3, r4, r3
    MOVEQ r3, #0
    ADD r0, r0, #8
    ORR r2, r2, r2, LSL #1
    TST r1, #0x4000
    // EN_PASSENT_16FLAG LOW
    RSBEQ r6, r4, r4, LSL #6
    ANDEQ r6, r6, r1  // ? r6 = move#dest
    ANDNE r6, r2, r1  // : r6 = move#dest#file
    ANDNE r7, r1, r2, LSL #9  // : r7 = move#origin#rank
    ORRNE r6, r6, r7, LSR #6  // : r6 = move#origin#rank>>6|move#origin#file
    ORR r3, #(MOVE_FLAG_EN_PASSENT)
    LDRSB r6, [r0, r6]
    MVNS r7, r6
    ORRNE r3, r3, #MOVE_FLAG_CAPTURE

    RSB r7, r4, r4, LSL #6
    AND r7, r7, r1, LSR #CHESS_MOVE_ORIGIN_SHAMT
    LDRSB r7, [r0, r7]
    ANDS r8, r7, #7
    CMPNE r8, #CHESS_PIECE_TYPE_KING
    BLEQ Chess_TTable_Decode_Special
    MOVNE r9, #0
    CMP r9, #0
    MOVNE r3, r9
    
    LSL r3, r3, #24
    LSL r7, r7, #CHESS_MOVE_ATTACKER_SHAMT
    RSB r8, r4, r4, LSL #12
    AND r8, r8, r1
    ORR r8, r8, r3
    ORR r8, r8, r7
    ORR r8, r8, r6, LSL #12
    MOV r0, r8
    LDMIA sp!, {r4-r9, pc }
    .size Chess_TTable_Expand_Move, .-Chess_TTable_Expand_Move


    
    .align 2
    .arm
    .type Chess_AI__INTERNAL__Search %function
    // r4: board state ptr r5: alpha r6: beta r7: depth r8: prev_move
Chess_AI__INTERNAL__Search:

    CMP r7, #0
    BLE Chess_AI__INTERNAL_Quiesce
    STMDB sp!, { r8-r11, lr }
    MOV r11, sp   // frame ptr
    MOV r0, #MAX_MOVES
    LSL r0, r0, #2
    ADD r0, r0, #4
    SUB sp, sp, r0
    MOV r0, r4
    MOV r1, r7
    BL Chess_TTable_Probe
    TEQ r0, #0
    MOVNE r9, r0
    LDRNEH r1, [r0, #8]
    MOVNE r0, r4
    BLNE Chess_TTable_Expand_Move
    MOV r0, r4
    MOV r1, sp
    BL Chess_MoveList_Create
    CMP r0, #0
    MOVEQ sp, r11  // recover caller stack frame from fp to sp
    LDMEQIA sp!, { r8-r11, lr }
    BXEQ lr
     // r0: movelist:Chess_Move_t* r1: move_ct:u32 r2: ply:u32 r3: tt_move:Chess_Move_t Stack+0: prev_move:Chess_Move_t
    MOV r0, sp
    MOV r1, #MAX_MOVES
    ADD r1, r0, r1, LSL #2  // r1:= stack_obj(move_list)->move_ct
    MOV r2, r7
    MOV r3, r9
    STMDB sp!, { r8 }
    BL Chess_MoveList_Sort
    ADD sp, sp, #4
    // Make move; verify board state validity; 
    // NOT(valid board state)?unmake move & continue :carry on w/ cur loop
    ADD r0, r4, #186  // r0 = &(state->game_state)
    LDM r0, { r3, r12 }
    MOV r0, #0
    MOV r1, r5
    MOV r2, r6
    MOV r9, sp
    STMDB sp!, { r0-r3, r12 }
    MOV r0, #0
    SUB r10, r11, #4
    LDR r10, [r10]
    B .Lchess_ai_search_loop_FirstPass
.Lchess_ai_search_loop:
    MOV r0, r4
    ADD r1, sp, #12
    MOV r2, r8
    BL Chess_Engine_UnmakeMove
.Lchess_ai_search_loop_FirstPass:
        MOV r0, r4
        LDR r1, [r9], #4
        MOV r8, r1
        BL Chess_Engine_MakeMove
        TEQ r0, #0
        SUBEQS r10, r10, #1
        BCS .Lchess_ai_search_loop_FirstPass
        LDMCCIA sp!, { r0,r1 }
        MOVCC sp, r11
        LDMCCIA sp!, { r8-r11, lr }
        BXCC lr
        LDRB r0, [sp, #14]
        EOR r3, r0, #0x80
        MOV r2, r4
        ADD r1, r2, #72
        ORR r0, r0, #CHESS_PIECE_TYPE_KING
        ADD r0, r1, r0, LSL #3
        LDM r0, { r0,r1}
        BL Chess_Engine_AttackOverlap
        TEQ r0, #1
        SUBEQS r10, r10, #1
        BCS .Lchess_ai_search_loop
        BCC .Lchess_ai_unmake_and_exit
        SUB r7, r7, #1
        // Alpha, beta saved . Decrement depth
        NEG r3, r5
        NEG r5, r6
        MOV r6, r0
        BL Chess_AI__INTERNAL__Search
        ADD r7, r7, #1  // Reset depth
        NEG r1, r1  // set returned score to -score
        ADD r6, sp, #4  // get sp offsetted to ptr to pushed alpha beta
        LDM r6, { r5, r6 }
        CMP r1, r6  // if -score >= beta then return tuple(last_mv,beta)
        STRGE r8, [sp]
        STRGE r6, [sp, #4]
        BGE .Lchess_ai_unmake_and_exit
        CMP r1, r5  // if -score > alpha then alpha=-score, best_mv = last_mv
        STRGT r8, [sp]
        STRGT r5, [sp, #4]
        SUBS r10, r10, #1
        BCS .Lchess_ai_search_loop
        BCC .Lchess_ai_unmake_and_exit
.Lchess_ai_unmake_and_exit:
    MOV r0, r4  // r0: board state
    ADD r1, sp, #12  // r1: prev game state
    MOV r2, r8  // r2: last mv
    BL Chess_Engine_UnmakeMove
    MOV r0, r4
    LDM sp, { r1, r2 }
    BL Chess_Engine_TTable_Insert
    

    

    MOV sp, r11
    LDMIA sp!, { r8-r11, lr }
    BX lr
    .size Chess_AI__INTERNAL__Search, .-Chess_AI__INTERNAL__Search


    .section .rodata
    .align 2
    .type Chess_AI_Search__FUNC__Str %object
    .type Chess_AI_Search_AssertExpr1 %object
Chess_AI_Search__FUNC__Str:
    .asciz "Chess_AI_Search"
    .size Chess_AI_Search__FUNC__Str, .-Chess_AI_Search__FUNC__Str
    .align 2
Chess_AI_Search_AssertExpr1:
    .asciz "Chess_Engine_Stack_SetToEWRAM()  / *(returns bool) */"
    .size Chess_AI_Search_AssertExpr1, .-Chess_AI_Search_AssertExpr1


    .section .iwram,"ax", %progbits
    .align 2
    .arm
    .global Chess_AI_Search
    .type Chess_AI_Search %function
    // r0: board state ptr r1: prev move
Chess_AI_Search:
    STMDB sp!, { r4-r12, lr }
    MOV r4, r0
    MOV r5, sp
    MOV r8, r1
    BL Chess_Engine_Stack_SetToEWRAM
    TEQ r0, #0
    TEQEQ r5, sp
    ASSERT_ON_FAIL Chess_AI_Search__FUNC__Str, EQ, Chess_AI_Search_AssertExpr1
    STMDB sp!, { r5 }  // ewstack[top] = IWRAM_sp (old sp)
    
    LDRH r1, [r4, #CHESS_BOARD_STATE_GENERATION_OFS]
    ADD r1, r1, #1
    STRH r1, [r4, #CHESS_BOARD_STATE_GENERATION_OFS]
    MVN r5, #0
    MVN r6, #0x80000000
    MOV r7, #MAX_DEPTH
    BL Chess_AI__INTERNAL__Search
    



    LDR sp, [sp]  // load from ewram stack old irwam sp, directly into sp reg
    LDMIA sp!, { r4-r12, lr }  // restore all caller reg values
    BX lr

    .size Chess_AI_Search, .-Chess_AI_Search
    
