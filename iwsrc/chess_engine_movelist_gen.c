#include "chess_engine_nonsliding_bitboard_masks.h"
#include "chess_engine_types.h"
#include "chess_engine_testing.h"
#include "chess_engine_bitboard.h"
#include "chess_engine_predefs.h"
#include <stdlib.h>


typedef struct s_chess_move_list {
  u32 moves[MAX_MOVES];
  u32 ct;
} Chess_MoveList_t;

bool Chess_MoveList_Create(const Chess_BoardState_t *state,
                           Chess_MoveList_t *moves_out);

IWRAM_CODE u32 Chess_MoveList_Castle_VerifyClearance(const u64 occupancy,
                                           u32 side_to_move);

static IWRAM_CODE i32 Chess_MoveList_InvariantPieceMoveGen(u64,
                                                const Chess_BoardState_t*,
                                                u32,
                                                u32,
                                                Chess_MoveList_t*);

static IWRAM_CODE i32 Chess_MoveList_AddPawnMoves(const Chess_BoardState_t*,
                                u32,
                                u32,
                                Chess_MoveList_t*);
static IWRAM_CODE i32 Chess_MoveList_AddRookMoves(const Chess_BoardState_t*,
                                u32,
                                u32,
                                Chess_MoveList_t*);
static IWRAM_CODE i32 Chess_MoveList_AddKnightMoves(const Chess_BoardState_t*,
                                u32,
                                u32,
                                Chess_MoveList_t*);
static IWRAM_CODE i32 Chess_MoveList_AddBishopMoves(const Chess_BoardState_t*,
                                u32,
                                u32,
                                Chess_MoveList_t*);
static IWRAM_CODE i32 Chess_MoveList_AddQueenMoves(const Chess_BoardState_t*,
                                u32,
                                u32,
                                Chess_MoveList_t*);
static IWRAM_CODE i32 Chess_MoveList_AddKingMoves(const Chess_BoardState_t*,
                                       u32,
                                       u32,
                                       Chess_MoveList_t*);


IWRAM_CODE u64 Chess_Board_GetRookMask(u64 occ, u32 square);
IWRAM_CODE u64 Chess_Board_GetBishopMask(u64 occ, u32 square);


static i32 (*const Chess_MoveListGeneratorTypes[6])(const Chess_BoardState_t*,
                                u32,
                                u32,
                                Chess_MoveList_t*) = {
  Chess_MoveList_AddPawnMoves,
  Chess_MoveList_AddRookMoves,
  Chess_MoveList_AddKnightMoves,
  Chess_MoveList_AddBishopMoves,
  Chess_MoveList_AddQueenMoves,
  Chess_MoveList_AddKingMoves

};

IWRAM_CODE i32 Chess_MoveList_AddPawnMoves(const Chess_BoardState_t *state,
                                u32 square,
                                u32 side_to_move,
                                Chess_MoveList_t *moves_out) {
  u64 attack_mask, tmp;
  u32 *mv_buf = &moves_out->moves[moves_out->ct], curmove, added_mv_ct = 0,
      promo;
  i32 cap_piece;
  const u32 MAX_ADDABLE_MVS = MAX_MOVES-moves_out->ct;
  const i32 EPF = state->game_state.ep_file;
  i32 cap_dest;
  if ((MAX_ADDABLE_MVS&0x80000000UL) || !MAX_ADDABLE_MVS)
    return -1;
  if (-1!=EPF) {
    tmp = FILE_A<<EPF;
    Chess_Engine_Assert((7&EPF)==EPF);
    // To start cap_dest will hold ep dest.
    cap_dest = EPF;
  } else {
    tmp = 0;
    Chess_Engine_Assert(-1==EPF);
    cap_dest = -1;
  }
  if (side_to_move==CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
    attack_mask = Chess_Bitboard_Masks_BlackPawn_Attacks[square];
    // start off validity filter by taking into account en passent
    tmp &= RANK_3;
    tmp |= state->occupancies.by_struct.white_occupancy;
    cap_dest |= 020;

    static_assert((RANK_1<<020)==RANK_3);
  } else {
    attack_mask = Chess_Bitboard_Masks_WhitePawn_Attacks[square];
    // start off validity filter by taking into account en passent
    tmp &= RANK_6;
    tmp |= state->occupancies.by_struct.black_occupancy;
    cap_dest |= 050;
    static_assert((RANK_1<<050)==RANK_6);
  }
  attack_mask&=tmp;
  tmp = 0>cap_dest?0:1ULL<<cap_dest;
  if (attack_mask&tmp) {
    cap_piece = state->board_map.by_square[(square&070)|EPF];
    /* ATTACKER:= side_to_move is essentially just 
     * side_to_move|CHESS_PIECE_TYPE_PAWN, but since CHESS_PIECE_TYPE_PAWN == 0,
     * omitted the | CHESS_PIECE_TYPE_PAWN. */
    *mv_buf++ = Chess_Move_Construct(
                                ORIGIN, square,
                                DEST, cap_dest,
                                CAPTURE, cap_piece,
                                ATTACKER, side_to_move,
                                FLAGS, MOVE_FLAG_CAPTURE|MOVE_FLAG_EN_PASSENT);

    ++added_mv_ct;
    if (added_mv_ct>=MAX_ADDABLE_MVS) {
      moves_out->ct += added_mv_ct;
      return added_mv_ct;
    }
  }
  if (attack_mask&(RANK_1|RANK_8)) do {
    tmp = attack_mask&-attack_mask;
    attack_mask ^= tmp;
    cap_dest=Chess_BitOps_GetSquare(tmp);
    Chess_Engine_Ensuref(
        -1!=cap_dest,
        "-1 returned by Chess_BitOps_GetSquare is a failure state");
    
    cap_piece = state->board_map.by_square[cap_dest];
    Chess_Engine_Assert(
        (cap_piece&CHESS_PIECE_TYPE_BLACK_FLAGBIT)!=side_to_move
        && -1!=cap_piece);
    
    curmove = Chess_Move_Construct(ORIGIN, square,
                                   DEST, (u32)cap_dest,
                                   CAPTURE, cap_piece,
                                   ATTACKER, side_to_move,
                                   FLAGS, MOVE_FLAG_CAPTURE);
    for (promo=MOVE_FLAG_PROMO_QUEEN; promo&MOVE_FLAG_PROMO_MASK; promo<<=1) {
      *mv_buf++ = curmove|Chess_Move_Construct(FLAGS, promo);
      ++added_mv_ct;
      if (added_mv_ct>=MAX_ADDABLE_MVS) {
        moves_out->ct += added_mv_ct;
        return added_mv_ct;
      }
    }
  } while (attack_mask); else if (attack_mask) do {
    tmp = attack_mask&-attack_mask;
    attack_mask ^= tmp;
    Chess_Engine_Ensuref(
        -1!=(cap_dest=Chess_BitOps_GetSquare(tmp)),
        "-1 returned by Chess_BitOps_GetSquare is a failure state");
    
    cap_piece = state->board_map.by_square[cap_dest];
    Chess_Engine_Assert(
        (cap_piece&CHESS_PIECE_TYPE_BLACK_FLAGBIT)!=side_to_move
        && -1!=cap_piece);
    
    *mv_buf++ = Chess_Move_Construct(ORIGIN, square,
                                     DEST, (u32)cap_dest,
                                     CAPTURE, cap_piece,
                                     ATTACKER, side_to_move,
                                     FLAGS, MOVE_FLAG_CAPTURE);
    ++added_mv_ct;
    
    if (added_mv_ct>=MAX_ADDABLE_MVS) {
      moves_out->ct += added_mv_ct;
      return added_mv_ct;
    }
  } while (attack_mask);
  if (side_to_move==CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
    attack_mask = 1ULL<<(square-8);
    if (060==(square&070)) {
      attack_mask |=1ULL<<(square-16);
    }
  } else {
    attack_mask = 1ULL<<(square+8);
    if (010==(square&070)) {
      attack_mask |=1ULL<<(square+16);
    }
  }
  attack_mask&=~state->board;  // Filter out any forward push candidates that
                               // lie on occupied squares.
  
  if (attack_mask&(RANK_1|RANK_8)) {
    cap_dest=Chess_BitOps_GetSquare(attack_mask);
    Chess_Engine_Ensuref(-1!=cap_dest, "Chess_BitOps_GetSquare returning -1 "
        "is a failure state.\n");
    Chess_Engine_Assert(
        CHESS_PIECE_TYPE_EMPTY==state->board_map.by_square[cap_dest]);

    for (curmove=Chess_Move_Construct(
                            ORIGIN, square,
                            DEST, cap_dest,
                            CAPTURE, CHESS_PIECE_TYPE_EMPTY_U,
                            ATTACKER, side_to_move),
        promo = MOVE_FLAG_PROMO_QUEEN; MOVE_FLAG_PROMO_MASK&promo; promo<<=1) {
      *mv_buf++ = curmove|Chess_Move_Construct(FLAGS, promo);
      ++added_mv_ct;
      if (added_mv_ct>=MAX_ADDABLE_MVS)
        break;
    }
  } else {
    while (attack_mask) {
      tmp=attack_mask&-attack_mask;
      attack_mask^=tmp;
      cap_dest = Chess_BitOps_GetSquare(tmp);
      Chess_Engine_Ensuref(-1!=cap_dest, "Chess_BitOps_GetSquare returning -1 "
          "is a failure state.\n");
      Chess_Engine_Assert(
          CHESS_PIECE_TYPE_EMPTY==state->board_map.by_square[cap_dest]);
      *mv_buf++ = Chess_Move_Construct(ORIGIN, square, 
                                       DEST, cap_dest,
                                       CAPTURE, CHESS_PIECE_TYPE_EMPTY_U,
                                       ATTACKER, side_to_move);
      ++added_mv_ct;
      if (added_mv_ct>=MAX_ADDABLE_MVS)
        break;
    }
  }
  moves_out->ct+=added_mv_ct;
  return added_mv_ct;
}



IWRAM_CODE i32 Chess_MoveList_AddRookMoves(const Chess_BoardState_t *state,
                                u32 square,
                                u32 side_to_move,
                                Chess_MoveList_t *moves_out) {
  return Chess_MoveList_InvariantPieceMoveGen(
                                  Chess_Board_GetRookMask(state->board, square),
                                  state,
                                  square,
                                  side_to_move|CHESS_PIECE_TYPE_ROOK,
                                  moves_out);
}

IWRAM_CODE i32 Chess_MoveList_AddKnightMoves(const Chess_BoardState_t *state,
                                u32 square,
                                u32 side_to_move,
                                Chess_MoveList_t *moves_out) {
  return Chess_MoveList_InvariantPieceMoveGen(
                                  Chess_Bitboard_Masks_Knight_Attacks[square],
                                  state,
                                  square,
                                  side_to_move|CHESS_PIECE_TYPE_KNIGHT,
                                  moves_out);
}

IWRAM_CODE i32 Chess_MoveList_AddBishopMoves(const Chess_BoardState_t *state,
                                u32 square,
                                u32 side_to_move,
                                Chess_MoveList_t *moves_out) {
  return Chess_MoveList_InvariantPieceMoveGen(
                                Chess_Board_GetBishopMask(state->board,square), 
                                state,
                                square,
                                side_to_move|CHESS_PIECE_TYPE_BISHOP,
                                moves_out);
}

IWRAM_CODE i32 Chess_MoveList_AddQueenMoves(const Chess_BoardState_t *state,
                                u32 square,
                                u32 side_to_move,
                                Chess_MoveList_t *moves_out) {
  return Chess_MoveList_InvariantPieceMoveGen(
                            (Chess_Board_GetRookMask(state->board, square)
                             | Chess_Board_GetBishopMask(state->board,square)), 
                            state,
                            square,
                            side_to_move|CHESS_PIECE_TYPE_QUEEN,
                            moves_out);
}

#define QUEENSIDE_CLEARANCE_MASK 0b00001110ULL
#define KINGSIDE_CLEARANCE_MASK  0b01100000ULL

IWRAM_CODE u32 Chess_MoveList_Castle_VerifyClearance(const u64 occupancy,
                                    u32 side_to_move) {
  u32 ret = CASTLE_STATE_QUEENSIDE_FLAGBIT|CASTLE_STATE_KINGSIDE_FLAGBIT,
      relevant_rank;
  if (side_to_move)
    relevant_rank = 0xFFUL&(occupancy>>A8);
  else
    relevant_rank = 0xFFUL&occupancy;
  if (QUEENSIDE_CLEARANCE_MASK&relevant_rank)
    ret ^= CASTLE_STATE_QUEENSIDE_FLAGBIT;
  if (KINGSIDE_CLEARANCE_MASK&relevant_rank)
    ret ^= CASTLE_STATE_KINGSIDE_FLAGBIT;
  return ret;
}

IWRAM_CODE i32 Chess_MoveList_AddKingMoves(const Chess_BoardState_t *state,
                                       u32 square,
                                       u32 side_to_move,
                                       Chess_MoveList_t *moves_out) {
  u32 castle_count, total_move_ct = moves_out->ct;
  if (MAX_MOVES<=total_move_ct)
    return -1L;
  {
    u32 castle_mask
         = side_to_move 
              ? ((state->game_state.castle_rights&CASTLE_RIGHTS_BLACK_MASK)
                      >>CASTLE_RIGHTS_BLACK_SHAMT)
              : (state->game_state.castle_rights&CASTLE_RIGHTS_WHITE_MASK);
    Chess_Engine_Assert((castle_mask&CASTLE_STATE_MASK)==castle_mask);
    if (castle_mask) {
      u32 rook_subset_relevant_rank, expected;
      Chess_Engine_Ensuref(square == (side_to_move?E8:E1), 
                           "Castle rights set, but king not at home square -> "
                           "Invalid state.");
      rook_subset_relevant_rank = (u32)(0xFFUL&
            (state->occupancies.by_array[side_to_move|CHESS_PIECE_TYPE_ROOK]
             >>(side_to_move?A8:A1))), expected=0UL;
      
      switch (castle_mask) {
      case CASTLE_STATE_QUEENSIDE_FLAGBIT:
        expected = 0x01UL;
        break;
      case CASTLE_STATE_KINGSIDE_FLAGBIT:
        expected = 0x80UL;
        break;
      case CASTLE_STATE_KINGSIDE_FLAGBIT|CASTLE_STATE_QUEENSIDE_FLAGBIT:
        expected = 0x81UL;
        break;
      default:
        break;
      }
 
      Chess_Engine_Ensuref(0UL!=expected, "This is an invalid state; variable, "
                                          "expected, should've been set to a\n"
                                          "non-zero mask by preceeding switch "
                                          "statement.");
      
      Chess_Engine_Assert(rook_subset_relevant_rank==expected);
      
      
    }
    castle_mask &= Chess_MoveList_Castle_VerifyClearance(state->board,
                                                         side_to_move);
    castle_count = castle_mask-(1&(castle_mask>>1));
    Chess_Engine_Assert(castle_count<=2);
    for (u32 *moves = &moves_out->moves[total_move_ct],
             curbit = castle_count==2?1:castle_mask,
             move_base = Chess_Move_Construct(
                                  ORIGIN, square, 
                                  CAPTURE, CHESS_PIECE_TYPE_EMPTY_U,
                                  ATTACKER, side_to_move|CHESS_PIECE_TYPE_KING,
                                  FLAGS, MOVE_FLAG_CASTLING);
         castle_mask;
         curbit<<=1) {
      castle_mask^=curbit;
      switch (curbit) {
      case CASTLE_STATE_QUEENSIDE_FLAGBIT:
        *moves++ = move_base|Chess_Move_Construct(DEST, (square&070)|C1);
      case CASTLE_STATE_KINGSIDE_FLAGBIT:
        *moves++ = move_base|Chess_Move_Construct(DEST, (square&070)|G1);
      default:
        Chess_Engine_Ensuref(0, "Default switch case is invalid state here.\n");
      }
      ++total_move_ct;
      if (MAX_MOVES <= total_move_ct) {
        i32 ret = total_move_ct-moves_out->ct;
        moves_out->ct = total_move_ct;
        return ret;
      }
    }
    moves_out->ct = total_move_ct;
  }
  if (total_move_ct<MAX_MOVES)
    return castle_count + Chess_MoveList_InvariantPieceMoveGen(
                                    Chess_Bitboard_Masks_King_Attacks[square],
                                    state,
                                    square,
                                    side_to_move|CHESS_PIECE_TYPE_KING,
                                    moves_out);
  return castle_count;
}


IWRAM_CODE i32 Chess_MoveList_InvariantPieceMoveGen(u64 attack_mask,
                                         const Chess_BoardState_t *state,
                                         u32 square,
                                         u32 mv_piece,
                                         Chess_MoveList_t *moves_out) {
  u64 opp_occ, tmp;
  u32 *mv_buf = &moves_out->moves[moves_out->ct], curmove, added_mv_ct = 0;
  u32 side_to_move = mv_piece&CHESS_PIECE_TYPE_BLACK_FLAGBIT;
  i32 cap_piece, dest;
  const u32 MAX_ADDABLE_MVS = MAX_MOVES-moves_out->ct;
  if ((MAX_ADDABLE_MVS&0x80000000UL) || !MAX_ADDABLE_MVS)
    return -1;
  if (CHESS_PIECE_TYPE_BLACK_FLAGBIT==side_to_move) {
    attack_mask &= ~state->occupancies.by_struct.black_occupancy;
    opp_occ = state->occupancies.by_struct.white_occupancy;
  } else {
    attack_mask &= ~state->occupancies.by_struct.white_occupancy;

    opp_occ = state->occupancies.by_struct.black_occupancy;
  }
  if (!attack_mask)
    return 0;
  
  while (attack_mask) {
    tmp = attack_mask&-attack_mask;
    attack_mask^=tmp;
    dest = Chess_BitOps_GetSquare(tmp);
    Chess_Engine_Assert(-1!=dest);
    if (tmp&opp_occ) {
      cap_piece = state->board_map.by_square[dest];
      Chess_Engine_Assert((cap_piece&CHESS_PIECE_TYPE_BLACK_FLAGBIT)
                            !=side_to_move);
      curmove = Chess_Move_Construct(ORIGIN, square,
                                     DEST, dest,
                                     CAPTURE, cap_piece,
                                     ATTACKER, mv_piece,
                                     FLAGS, MOVE_FLAG_CAPTURE);
    } else {
      curmove = Chess_Move_Construct(ORIGIN, square,
                                     DEST, dest,
                                     CAPTURE, CHESS_PIECE_TYPE_EMPTY_U,
                                     ATTACKER, mv_piece);
    }
    *mv_buf++ = curmove;
    ++added_mv_ct;
    if (added_mv_ct>=MAX_ADDABLE_MVS)
      break;

    
  }
  moves_out->ct += added_mv_ct;
  return added_mv_ct;
}


IWRAM_CODE u64 Chess_Board_GetRookMask(u64 occ, u32 square) {
  u64 occ_submask = NORTH_BLOCKER_CANDIDATES_MASK(square)|
            SOUTH_BLOCKER_CANDIDATES_MASK(square)|
            EAST_BLOCKER_CANDIDATES_MASK(square)|
            WEST_BLOCKER_CANDIDATES_MASK(square);
  occ_submask&=occ;
  return Magic_Rook_SlideTables[square]
    [(Magic_Rook_SlideTable_HashFactors[square]
        *occ_submask)
      >>Magic_Rook_SlideTable_HashShamts[square]];

}

IWRAM_CODE u64 Chess_Board_GetBishopMask(u64 occ, u32 square) {
  u64 occ_submask = NORTHEAST_BLOCKER_CANDIDATES_MASK(square)|
            SOUTHEAST_BLOCKER_CANDIDATES_MASK(square)|
            NORTHWEST_BLOCKER_CANDIDATES_MASK(square)|
            SOUTHWEST_BLOCKER_CANDIDATES_MASK(square);
  occ_submask&=occ;
  return Magic_Bishop_SlideTables[square]
    [(Magic_Bishop_SlideTable_HashFactors[square]
        *occ_submask)
      >>Magic_Bishop_SlideTable_HashShamts[square]];
}

IWRAM_CODE bool Chess_MoveList_Create(const Chess_BoardState_t *state,
                           Chess_MoveList_t *moves) {
  u64 side_occ, cur_occ_sub, lsb;
  
  const u32 SIDE = state->game_state.side_to_move;
  const u64 *OCC_SUBS;

  i32 (*move_gen_cb)(const Chess_BoardState_t*, u32, u32, Chess_MoveList_t*);

  u32 cur_piece_type,
      square;
  moves->ct = 0UL;
  
  if (SIDE&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
    OCC_SUBS = &state->occupancies.by_array[OCC_SUBS_BLACK_PAWNS_SUBSET_IDX];
    side_occ = state->occupancies.by_struct.black_occupancy;
  } else {
    OCC_SUBS = &state->occupancies.by_array[OCC_SUBS_WHITE_PAWNS_SUBSET_IDX];
    side_occ = state->occupancies.by_struct.white_occupancy;
  }


  for (cur_piece_type = CHESS_PIECE_TYPE_PAWN, cur_occ_sub=*OCC_SUBS++; cur_piece_type<CHESS_PIECE_TYPE_COUNT; ++cur_piece_type, cur_occ_sub=*OCC_SUBS++) {
    if (0ULL==cur_occ_sub)
      continue;
    side_occ ^= cur_occ_sub;
    Chess_Engine_Assert(0ULL == (side_occ&cur_occ_sub));
    move_gen_cb = Chess_MoveListGeneratorTypes[cur_piece_type];
    do {
      lsb = cur_occ_sub&-cur_occ_sub;
      cur_occ_sub^=lsb;
      square = Chess_BitOps_GetSquare(lsb);
      Chess_Engine_Assert(0xFFFFFFFFUL!=square);
      Chess_Engine_Assert(-1!=move_gen_cb(state, square, SIDE, moves));
        
      
    } while (0ULL!=cur_occ_sub);
  }
  
  return moves->ct!=0UL;
}

IWRAM_CODE void Chess_MoveList__INTERNAL__QuickSort(u32 *move_buf, 
                                                    i32 *score_buf,
                                                    i32 ct) {
  typedef struct s_stack_elem {
    u16 ofs; i16 ct;
  } QuickSort_Stack_t;
  QuickSort_Stack_t stack[ct+1];
  QuickSort_Stack_t cur;
  u32 *const MOVE_BUF_BASE=move_buf;
  i32 *const SCORE_BUF_BASE = score_buf;
  u32 up, lo, top = -1, tmpu;
  i32 tmp, pivot;
  bool break_flag;
  stack[++top] = (QuickSort_Stack_t){ .ofs=0, .ct=ct};
  do {
    cur = stack[top--];
    move_buf = MOVE_BUF_BASE+cur.ofs;
    score_buf = SCORE_BUF_BASE+cur.ofs;
    ct = cur.ct;
    if (2>=ct) {
      if (2!=ct)
        continue;
      if (score_buf[0]>score_buf[1]) {
        tmp = score_buf[0];
        tmpu = move_buf[0];
        score_buf[0] = score_buf[1];
        move_buf[0] = move_buf[1];
        score_buf[1] = tmp;
        move_buf[1] = tmpu;
        continue;
      }
    }
    tmpu = ct>>1;
    tmpu = (u32)(tmpu + (i32)rand()%(tmpu>>1));
    pivot = score_buf[tmpu];
    for (lo = 0, up = ct-1, break_flag=false; !break_flag; ) {
      while (lo<up && score_buf[lo] < pivot) ++lo;
      while (lo<up && score_buf[up] > pivot) --up;
      if (break_flag=lo>=up, !break_flag) {
        tmp = score_buf[lo];
        tmpu = move_buf[lo];
        score_buf[lo] = score_buf[up];
        move_buf[lo] = move_buf[up];
        score_buf[up] = tmp;
        move_buf[up] = tmpu;
      }
    }
    if (2<=up) {
      Chess_Engine_Assert(top+1<=sizeof(stack));
      cur.ct = up;
      stack[++top] = cur;
    }
    cur.ofs += up;
    cur.ct = (ct-=up);
    if (2<= ct) {
      Chess_Engine_Assert(top+1<=sizeof(stack));
      stack[++top] = cur;
    }
  } while (-1 < top);
}
