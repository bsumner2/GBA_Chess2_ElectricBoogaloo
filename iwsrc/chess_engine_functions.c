/* Jan 25 2026 (C) Burt O Sumner */
/* Transient src implementation. Will be migrated to ASM after testing */

#include <GBAdev_memdef.h>
#include "chess_engine_bitboard.h"
#include "chess_engine_nonsliding_bitboard_masks.h"
#include "chess_engine_testing.h"
#include "chess_engine_types.h"
#include "chess_engine_predefs.h"
#include "chess_engine_transposition_table.h"

IWRAM_CODE u64 Chess_Board_GetRookMask(u64 occ, u32 square);
IWRAM_CODE u64 Chess_Board_GetBishopMask(u64 occ, u32 square);
IWRAM_CODE bool Chess_Engine_AttackOverlap(u64 mask,
                                           const Chess_BoardState_t *state,
                                           u32 attack_side);
IWRAM_CODE bool Chess_Engine_VerifyCastleAbility(
                                               const Chess_BoardState_t *state,
                                               Chess_Move_t move);

IWRAM_CODE bool Chess_Engine_VerifyNoRevealCheck_EnPassent(
                                             Chess_BoardState_t *state,
                                             u32 ep_dst,
                                             u32 origin,
                                             u32 side_to_mv);

IWRAM_CODE bool Chess_Engine_VerifyNoRevealCheck(Chess_BoardState_t *state,
                                                 u32 ep_dst,
                                                 u32 origin,
                                                 u32 side_to_mv);


bool Chess_Engine_VerifyNoRevealCheck(Chess_BoardState_t *state,
                                      u32 dest,
                                      u32 origin,
                                      u32 side_to_mv) {
  u64 origin_mask=1ULL<<origin,
      cap_mask=1ULL<<dest,
      side_bitflip_mask = origin_mask|cap_mask,
      king;
  i32 cap_type = -1;
  bool ret;
  if (side_to_mv) {
    state->occupancies.by_struct.black_occupancy ^= side_bitflip_mask;
    cap_mask &= state->occupancies.by_struct.white_occupancy;
    if (cap_mask) {
      state->occupancies.by_struct.white_occupancy ^= cap_mask;
      for (u32 i=0; CHESS_PIECE_TYPE_COUNT>i; ++i) {
        if (state->occupancies.by_array[i]&cap_mask) {
          cap_type = i;
          state->occupancies.by_array[i]^=cap_mask;
          break;
        }
      }
      Chess_Engine_Assert(-1!=cap_type);
    }

    king = state->occupancies.by_struct.black_king;
  } else {
    state->occupancies.by_struct.white_occupancy ^= side_bitflip_mask;
    cap_mask &= state->occupancies.by_struct.black_occupancy;
    if (cap_mask) {
      state->occupancies.by_struct.black_occupancy ^= cap_mask;
      for (u32 i=0; CHESS_PIECE_TYPE_COUNT>i; ++i) {
        if (state->occupancies.by_array[CHESS_PIECE_TYPE_BLACK_FLAGBIT|i]
            &cap_mask) {
          cap_type = i|CHESS_PIECE_TYPE_BLACK_FLAGBIT;
          state->occupancies.by_array[cap_type]^=cap_mask;
          break;
        }
      }
      Chess_Engine_Assert(-1!=cap_type);
    }
    king = state->occupancies.by_struct.white_king;
  }
  // so now popcount should be 3, and bits should be en passent-attacking pawn's
  // origin square & its dest square, and en passent-captured pawn's square.
  // This is so that state->board ^= ep_mask will flip attacker origin sqbit &
  // captured piece location sqbit low, and flip attacker dest sqbit high.
  state->board ^= origin_mask;
  ret = Chess_Engine_AttackOverlap(king, state, side_to_mv^CHESS_PIECE_TYPE_BLACK_FLAGBIT);
  state->board ^= origin_mask;
  if (side_to_mv) {
    state->occupancies.by_struct.black_occupancy ^= side_bitflip_mask;
    state->occupancies.by_struct.white_occupancy |= cap_mask;
  } else {
    state->occupancies.by_struct.white_occupancy ^= side_bitflip_mask;
    state->occupancies.by_struct.black_occupancy |= cap_mask;
  }
  if (-1!=cap_type) {
    state->occupancies.by_array[cap_type] |= cap_mask;
  }

  return ret;
}




IWRAM_CODE bool Chess_Engine_VerifyNoRevealCheck_EnPassent(Chess_BoardState_t *state, 
                                             u32 ep_dst,
                                             u32 origin,
                                             u32 side_to_mv) {
  u64 ep_cap, ep_mask, side_mask = 1ULL<<ep_dst|1ULL<<origin, king;
  bool ret;
  if (side_to_mv) {
    ep_cap = 1ULL<<ep_dst<<8;
    state->occupancies.by_struct.black_occupancy ^= side_mask;
    state->occupancies.by_struct.black_pawns ^= side_mask;
    state->occupancies.by_struct.white_occupancy &= ~ep_cap;
    state->occupancies.by_struct.white_pawns &= ~ep_cap;
    king = state->occupancies.by_struct.black_king;
  } else {
    ep_cap = 1ULL<<ep_dst>>8;
    state->occupancies.by_struct.white_occupancy ^= side_mask;
    state->occupancies.by_struct.white_pawns ^= side_mask;
    state->occupancies.by_struct.black_occupancy &= ~ep_cap;
    state->occupancies.by_struct.black_pawns &= ~ep_cap;
    king = state->occupancies.by_struct.white_king;
  }
  ep_mask = ep_cap|side_mask;
  // so now popcount should be 3, and bits should be en passent-attacking pawn's
  // origin square & its dest square, and en passent-captured pawn's square.
  // This is so that state->board ^= ep_mask will flip attacker origin sqbit &
  // captured piece location sqbit low, and flip attacker dest sqbit high.
  state->board ^= ep_mask;
  ret = Chess_Engine_AttackOverlap(king, state, side_to_mv^CHESS_PIECE_TYPE_BLACK_FLAGBIT);
  state->board ^= ep_mask;
  if (side_to_mv) {
    state->occupancies.by_struct.black_occupancy ^= side_mask;
    state->occupancies.by_struct.black_pawns ^= side_mask;
    state->occupancies.by_struct.white_occupancy |= ep_cap;
    state->occupancies.by_struct.white_pawns |= ep_cap;
  } else {
    state->occupancies.by_struct.white_occupancy ^= side_mask;
    state->occupancies.by_struct.white_pawns ^= side_mask;
    state->occupancies.by_struct.black_occupancy |= ep_cap;
    state->occupancies.by_struct.black_pawns |= ep_cap;
  }
  return ret;
}


IWRAM_CODE bool Chess_Engine_VerifyCastleAbility(
                                               const Chess_BoardState_t *state, 
                                               Chess_Move_t move) {
  u64 king_trajectory_mask;
  if ((Chess_Move_Get_Field(DEST, move)&7) == 2) {
    // queenside
    king_trajectory_mask = 0b00011100ULL;
  } else {
    Chess_Engine_Assert((Chess_Move_Get_Field(DEST,move)&7)==6);
    king_trajectory_mask = 0b01110000ULL;
}
  if (Chess_Move_Get_Field(ATTACKER, move)&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
    return !Chess_Engine_AttackOverlap(king_trajectory_mask<<38, state, 0);
  } else {
    return !Chess_Engine_AttackOverlap(king_trajectory_mask,
                                       state,
                                       CHESS_PIECE_TYPE_BLACK_FLAGBIT);
  }


}

IWRAM_CODE bool Chess_Engine_AttackOverlap(u64 mask,
                                           const Chess_BoardState_t *state,
                                           u32 attack_side) {
  const u64 *PAWN_ATTACK_TABLE;
  u64 enemy_attack_mask, cur_occ, cur_bit;
  u32 sq;
  const i8 *bmap = state->board_map.by_square;
  i8 type;
  if (attack_side&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
    cur_occ = state->occupancies.by_struct.black_occupancy;
    PAWN_ATTACK_TABLE = Chess_Bitboard_Masks_BlackPawn_Attacks;
  } else {
    cur_occ = state->occupancies.by_struct.white_occupancy;
    PAWN_ATTACK_TABLE = Chess_Bitboard_Masks_WhitePawn_Attacks;
  }

  for (cur_bit = cur_occ&-cur_occ; cur_occ; cur_bit = cur_occ&-cur_occ) {
    cur_occ ^= cur_bit;
    sq = Chess_BitOps_GetSquare(cur_bit);
    Chess_Engine_Assert(0xFFFFFFFFUL!=sq);
    type = bmap[sq];
    Chess_Engine_Assert(CHESS_PIECE_TYPE_EMPTY!= type);
    switch ((Chess_Piece_Type_e)type) {
    case CHESS_PIECE_TYPE_PAWN:
      enemy_attack_mask = PAWN_ATTACK_TABLE[sq];
      break; 
    case CHESS_PIECE_TYPE_ROOK:
      enemy_attack_mask = Chess_Board_GetRookMask(state->board, sq);
      break;
    case CHESS_PIECE_TYPE_KNIGHT:
      enemy_attack_mask = Chess_Bitboard_Masks_Knight_Attacks[sq];
      break;
    case CHESS_PIECE_TYPE_BISHOP:
      enemy_attack_mask = Chess_Board_GetBishopMask(state->board, sq);
      break;
    case CHESS_PIECE_TYPE_QUEEN:
      enemy_attack_mask = Chess_Board_GetRookMask(state->board, sq)
                          |Chess_Board_GetBishopMask(state->board, sq);
      break;
    case CHESS_PIECE_TYPE_KING:
      enemy_attack_mask = Chess_Bitboard_Masks_King_Attacks[sq];
      break;
    default:
      Chess_Engine_Ensuref(0, "Default switch case => failure state.\n");
      break;
    }
    if (enemy_attack_mask&mask)
      return TRUE;
  }
  return FALSE;
}

IWRAM_CODE BOOL Chess_Engine_MakeMove(Chess_BoardState_t *state, Chess_Move_t move) {
  u32 origin = Chess_Move_Get_Field(ORIGIN, move), 
      dest = Chess_Move_Get_Field(DEST, move),
      flags = Chess_Move_Get_Field(FLAGS, move);

  i8  cap = flags&MOVE_FLAG_CAPTURE ? Chess_Move_Get_Field(CAPTURE, move) 
                : CHESS_PIECE_TYPE_EMPTY,
      mover = Chess_Move_Get_Field(ATTACKER, move);
  if (mover==0xF) mover = CHESS_PIECE_TYPE_EMPTY;
  Chess_Engine_Assert(mover!=CHESS_PIECE_TYPE_EMPTY);
  if (MOVE_FLAG_CASTLING&flags) {
    if (!Chess_Engine_VerifyCastleAbility(state, move))
      return FALSE;
  }
  if (MOVE_FLAG_CAPTURE&flags) {
    u32 cap_loc;
    if (flags&MOVE_FLAG_EN_PASSENT) {
      cap_loc = (dest&7)|(origin&0x38);
      if ((cap_loc&7)!=state->game_state.ep_file)
        return FALSE;
    } else {
      cap_loc = dest;
    }
    Chess_Engine_Assert(state->board_map.by_square[cap_loc]==(i8)cap);
    state->board_map.by_square[cap_loc] = CHESS_PIECE_EMPTY;  // update map
    state->board&=~(1ULL<<cap_loc);  // update global bitboard
    state->occupancies.by_array[cap] &= ~(1ULL<<cap_loc);  // update type-specific bitboard
    if (cap&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
      state->occupancies.by_struct.black_occupancy &= ~(1ULL<<cap_loc);
    } else {
      state->occupancies.by_struct.white_occupancy &= ~(1ULL<<cap_loc);
    }
  }
  if (flags&MOVE_FLAG_PROMO_MASK) {
    u32 promo = MOVE_FLAG_PROMO_MASK&flags;
    switch ((Chess_Move_Flag_e)promo) {
    case MOVE_FLAG_PROMO_QUEEN:
      promo = CHESS_PIECE_TYPE_QUEEN;
      break;
    case MOVE_FLAG_PROMO_ROOK:
      promo = CHESS_PIECE_TYPE_ROOK;
      break;
    case MOVE_FLAG_PROMO_BISHOP:
      promo = CHESS_PIECE_TYPE_BISHOP;
      break;
    case MOVE_FLAG_PROMO_KNIGHT:
      promo = CHESS_PIECE_TYPE_KNIGHT;
      break;
    default:
      Chess_Engine_Ensuref(0, "Invalid promo flag");
      break;
    }
    promo|=mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT;
    Chess_Engine_Assert((mover&CHESS_PIECE_TYPE_MASK)==CHESS_PIECE_TYPE_PAWN);
    Chess_Engine_Assert(state->board_map.by_square[origin]==(i8)mover);
    state->board_map.by_square[origin] = CHESS_PIECE_EMPTY;
    state->board_map.by_square[dest] = promo;
    state->board&=~(1ULL<<origin);
    state->occupancies.by_array[mover] &= ~(1ULL<<origin);
    state->occupancies.by_array[promo] |= 1ULL<<dest;
    state->board |= 1ULL<<dest;
    if (mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
      state->occupancies.by_struct.black_occupancy ^= (1ULL<<origin|1ULL<<dest);
    } else {
      state->occupancies.by_struct.white_occupancy ^= (1ULL<<origin|1ULL<<dest);
    }
  } else {
    Chess_Engine_Assert(state->board_map.by_square[origin]==(i8)mover);
    state->board_map.by_square[origin] = CHESS_PIECE_EMPTY;
    state->board_map.by_square[dest] = mover;
    state->board&=~(1ULL<<origin);
    state->occupancies.by_array[mover] &= ~(1ULL<<origin);
    state->occupancies.by_array[mover] |= 1ULL<<dest;
    state->board |= 1ULL<<dest;
    if (mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
      state->occupancies.by_struct.black_occupancy ^= (1ULL<<origin|1ULL<<dest);
    } else {
      state->occupancies.by_struct.white_occupancy ^= (1ULL<<origin|1ULL<<dest);
    }
  }

  if (mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
    ++state->game_state.fullmove_number;
  }
  if (0!=(flags&MOVE_FLAG_CAPTURE) 
      || (mover&CHESS_PIECE_TYPE_MASK)==CHESS_PIECE_TYPE_PAWN) {
    state->game_state.halfmove_clock = 0;
  } else {
    ++state->game_state.halfmove_clock;
  }

  state->game_state.side_to_move ^= CHESS_PIECE_TYPE_BLACK_FLAGBIT;

  if (flags&MOVE_FLAG_DOUBLE_PUSH) {
    state->game_state.ep_file = dest&7;
  } else {
    state->game_state.ep_file = 0xFF;
    if (flags&MOVE_FLAG_CASTLING) {
      u64 *side_occ;
      u32 rook_start, rook_end = (dest&7)==2 ? 3 : 5;
      u32 piece_type = CHESS_PIECE_TYPE_ROOK;
      rook_start = rook_end > dest ? 0 : 7;
      if (mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
        rook_start |= 0x38, rook_end |= 0x38;
        state->game_state.castle_rights &= ~(CASTLE_RIGHTS_BLACK_MASK);
        side_occ = &state->occupancies.by_struct.black_occupancy;
        piece_type |= CHESS_PIECE_TYPE_BLACK_FLAGBIT;
      } else {
        state->game_state.castle_rights &= ~(CASTLE_RIGHTS_WHITE_MASK);
        side_occ = &state->occupancies.by_struct.white_occupancy;
      }
      
      state->board_map.by_square[rook_start] = CHESS_PIECE_EMPTY;
      state->board_map.by_square[rook_end] = piece_type;
      state->board ^= (1ULL<<rook_start|1ULL<<rook_end);
      *side_occ ^= (1ULL<<rook_start|1ULL<<rook_end);
      state->occupancies.by_array[piece_type] 
                ^= (1ULL<<rook_start|1ULL<<rook_end);
    } else {
      u32 cur_castle_rights = state->game_state.castle_rights,
          shamt;
      if (CHESS_PIECE_TYPE_BLACK_FLAGBIT&mover) {
        cur_castle_rights &= CASTLE_RIGHTS_BLACK_MASK;
        cur_castle_rights>>=(shamt = CASTLE_RIGHTS_BLACK_SHAMT);
      } else {
        cur_castle_rights &= CASTLE_RIGHTS_WHITE_MASK;
        cur_castle_rights >>= (shamt = CASTLE_RIGHTS_WHITE_SHAMT);
      }
      if (CHESS_PIECE_TYPE_KING==(mover&CHESS_PIECE_TYPE_MASK)) {
        state->game_state.castle_rights |= cur_castle_rights<<(shamt+4);
        state->game_state.castle_rights &= ~(CASTLE_STATE_MASK<<shamt);
      } else if (CHESS_PIECE_TYPE_ROOK==(CHESS_PIECE_TYPE_MASK&mover)) {
        u32 queenside_rook_origin = 0, kingside_rook_origin = 7;
        if (CHESS_PIECE_TYPE_BLACK_FLAGBIT&mover)
          queenside_rook_origin |= 0x38, kingside_rook_origin|=0x38;
          
        if (queenside_rook_origin == origin) {
          if (CASTLE_STATE_QUEENSIDE_FLAGBIT&cur_castle_rights) {
            cur_castle_rights = CASTLE_STATE_QUEENSIDE_FLAGBIT;
          }
        } else if (kingside_rook_origin ==origin) {
          if (CASTLE_STATE_KINGSIDE_FLAGBIT&cur_castle_rights) {
            cur_castle_rights = CASTLE_STATE_KINGSIDE_FLAGBIT;
          }
        } else {
          cur_castle_rights = 0;
        }
     
        if (0!=cur_castle_rights) {
          state->game_state.castle_rights |= cur_castle_rights<<(4+shamt);
          state->game_state.castle_rights ^= cur_castle_rights<<shamt;
        }
      }
    }
  }
  return TRUE;
}

void Chess_Engine_UnmakeMove(Chess_BoardState_t *state,
                      const Chess_GameState_t *old_gamestate,
                      u32 move) {
  u32 flags = Chess_Move_Get_Field(FLAGS, move),
      dest = Chess_Move_Get_Field(DEST, move),
      origin = Chess_Move_Get_Field(ORIGIN, move);

  i8  mover = Chess_Move_Get_Field(ATTACKER, move),
      capture = Chess_Move_Get_Field(CAPTURE, move);
  if (0xF==capture) capture=CHESS_PIECE_TYPE_EMPTY;
  if (0xF==mover) mover=CHESS_PIECE_TYPE_EMPTY;
  Chess_Engine_Assert(CHESS_PIECE_TYPE_EMPTY!=mover);
  state->game_state = *old_gamestate;
  if (flags&MOVE_FLAG_CASTLING) {

    u32 castle_rook_piece_id = CHESS_PIECE_TYPE_ROOK
                             |(mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT);
    Chess_Engine_Assert(CHESS_PIECE_TYPE_KING==(mover&CHESS_PIECE_TYPE_MASK));
    
    u64 kmask = state->occupancies.by_array[mover];
    if (kmask&FILE_C) {
      Chess_Engine_Assert((kmask&~FILE_C)==0ULL);
      u32 square = kmask&RANK_1 ? C1 : C8;
      Chess_Engine_Assert((1ULL<<square) == kmask);
      static_assert((1ULL<<C1<<1) == (1ULL<<D1));
      state->board &= ~(kmask|kmask<<1);
      state->board |= kmask>>2|kmask<<2;
      static_assert((1ULL<<C1>>2|1ULL<<C1<<2) == (1ULL<<A1|1ULL<<E1));
      state->board_map.by_square[square] = CHESS_PIECE_TYPE_EMPTY;
      // Remove rook from D1/D8
      state->board_map.by_square[square+1] = CHESS_PIECE_TYPE_EMPTY;
      // and place them back @ A1/A8
      state->board_map.by_square[square-2] = castle_rook_piece_id;
      // and finally place king back at E1/E8
      state->board_map.by_square[square+2] = mover;
      if (mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
        state->occupancies.by_struct.black_occupancy &= ~(1ULL<<C8|1ULL<<D8);
        state->occupancies.by_struct.black_occupancy |= 1ULL<<A8|1ULL<<E8;
        Chess_Engine_Assert((1ULL<<C8) 
                      == state->occupancies.by_array[CHESS_PIECE_BLACK_KING]);
        state->occupancies.by_array[CHESS_PIECE_BLACK_KING] = 1ULL<<E8;
        state->occupancies.by_array[CHESS_PIECE_BLACK_ROOK] ^= 1ULL<<D8|1ULL<<A8;
        Chess_Engine_Assert(
            (state->occupancies.by_array[CHESS_PIECE_BLACK_ROOK]
             &(1ULL<<D8|1ULL<<A8)) == (1ULL<<A8));
      } else {
        state->occupancies.by_struct.white_occupancy &= ~(1ULL<<C1|1ULL<<D1);
        state->occupancies.by_struct.white_occupancy |= 1ULL<<A1|1ULL<<E1;

        Chess_Engine_Assert((1ULL<<C1)
                      == state->occupancies.by_array[CHESS_PIECE_WHITE_KING]);
        state->occupancies.by_array[CHESS_PIECE_WHITE_KING] = 1ULL<<E1;
        state->occupancies.by_array[CHESS_PIECE_WHITE_ROOK] ^= 1ULL<<D1|1ULL<<A1;
        Chess_Engine_Assert(
            (state->occupancies.by_array[CHESS_PIECE_WHITE_ROOK]
             &(1ULL<<D1|1ULL<<A1)) == (1ULL<<A1));
      }
    } else {
      Chess_Engine_Assert(((RANK_1|RANK_8)&FILE_G)==kmask);
      u32 square = kmask&RANK_1 ? G1 : G8;
      Chess_Engine_Assert((1ULL<<square) == kmask);
      static_assert((1ULL<<G1>>1) == (1ULL<<F1));
      state->board &= ~(kmask|kmask>>1);
      state->board |= kmask>>2|kmask<<1;
      static_assert((1ULL<<G1>>2|1ULL<<G1<<1) == (1ULL<<H1|1ULL<<E1));

      state->board_map.by_square[square] = CHESS_PIECE_TYPE_EMPTY;
      // Remove rook from F1/F8
      state->board_map.by_square[square-1] = CHESS_PIECE_TYPE_EMPTY;
      // and place them back @ H1/H8
      state->board_map.by_square[square+1] = castle_rook_piece_id;
      // and finally place king back at E1/E8
      state->board_map.by_square[square-2] = mover;
      if (mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
        state->occupancies.by_struct.black_occupancy &= ~(1ULL<<G8|1ULL<<F8);
        state->occupancies.by_struct.black_occupancy |= 1ULL<<H8|1ULL<<E8;
        Chess_Engine_Assert((1ULL<<G8) 
                      == state->occupancies.by_array[CHESS_PIECE_BLACK_KING]);
        state->occupancies.by_array[CHESS_PIECE_BLACK_KING] = 1ULL<<E8;
        state->occupancies.by_array[CHESS_PIECE_BLACK_ROOK] ^= 1ULL<<F8|1ULL<<H8;
        Chess_Engine_Assert(
            (state->occupancies.by_array[CHESS_PIECE_BLACK_ROOK]
             &(1ULL<<F8|1ULL<<H8)) == (1ULL<<H8));
      } else {
        state->occupancies.by_struct.white_occupancy &= ~(1ULL<<G1|1ULL<<F1);
        state->occupancies.by_struct.white_occupancy |= 1ULL<<H1|1ULL<<E1;
        Chess_Engine_Assert((1ULL<<G1) 
                      == state->occupancies.by_array[CHESS_PIECE_WHITE_KING]);
        state->occupancies.by_array[CHESS_PIECE_WHITE_KING] = 1ULL<<E1;
        state->occupancies.by_array[CHESS_PIECE_WHITE_ROOK] ^= 1ULL<<F1|1ULL<<H1;
        Chess_Engine_Assert(
            (state->occupancies.by_array[CHESS_PIECE_WHITE_ROOK]
             &(1ULL<<F1|1ULL<<H1)) == (1ULL<<H1));
      }
    }
    return;
  }
  if (flags&MOVE_FLAG_PROMO_MASK) {
    Chess_Engine_Assert((mover&CHESS_PIECE_TYPE_MASK)==CHESS_PIECE_TYPE_PAWN);
    u64 *team_occ = mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT 
      ? &state->occupancies.by_struct.black_occupancy
      : &state->occupancies.by_struct.white_occupancy;
    u32 promo_type;
    if (flags&(MOVE_FLAG_PROMO_QUEEN|MOVE_FLAG_PROMO_ROOK)) {
      promo_type = flags&MOVE_FLAG_PROMO_QUEEN 
        ? CHESS_PIECE_TYPE_QUEEN:CHESS_PIECE_TYPE_ROOK;
    } else {
      Chess_Engine_Assert((MOVE_FLAG_PROMO_BISHOP|MOVE_FLAG_PROMO_KNIGHT)==flags);
      promo_type = flags&MOVE_FLAG_PROMO_BISHOP
        ? CHESS_PIECE_TYPE_BISHOP : CHESS_PIECE_TYPE_KNIGHT;
    }
    promo_type |= mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT;
    Chess_Engine_Assert(state->occupancies.by_array[promo_type]&(1ULL<<dest));
    state->occupancies.by_array[promo_type]^=1ULL<<dest;
    state->occupancies.by_array[mover] |= 1ULL<<origin;
    *team_occ ^= 1ULL<<dest|1ULL<<origin;
    Chess_Engine_Assert(
        ((1ULL<<dest|1ULL<<origin) &
         (*team_occ)) ==
        (1ULL<<origin));
    state->board ^= 1ULL<<dest|1ULL<<origin;
    Chess_Engine_Assert(
        ((1ULL<<dest|1ULL<<origin) &
         (state->board)) ==
        (1ULL<<origin));
  } else {
    u64 *team_occ = mover&CHESS_PIECE_TYPE_BLACK_FLAGBIT
      ? &state->occupancies.by_struct.black_occupancy
      : &state->occupancies.by_struct.white_occupancy;

    Chess_Engine_Assert(
        (state->occupancies.by_array[mover]&(1ULL<<dest|1ULL<<origin)) == 
        (1ULL<<dest));
    state->occupancies.by_array[mover]^=1ULL<<dest|1ULL<<origin;
    *team_occ ^= 1ULL<<dest|1ULL<<origin;
    Chess_Engine_Assert(
        ((1ULL<<dest|1ULL<<origin) &
         (*team_occ)) ==
        (1ULL<<origin));
    state->board ^= 1ULL<<dest|1ULL<<origin;
    Chess_Engine_Assert(
        ((1ULL<<dest|1ULL<<origin) &
         (state->board)) ==
        (1ULL<<origin));
  }
  if (flags&MOVE_FLAG_CAPTURE) {
    Chess_Engine_Assert(CHESS_PIECE_TYPE_EMPTY!=capture);

    u32 cap_loc = dest;
    i8 cap_piece;
    if (flags&MOVE_FLAG_EN_PASSENT) {
      cap_loc &=7;
      Chess_Engine_Assert((cap_loc&7)==old_gamestate->ep_file);
      cap_loc |= origin&0x380;
      Chess_Engine_Assert(CHESS_PIECE_TYPE_EMPTY
          ==state->board_map.by_square[cap_loc]);
    } else {
      Chess_Engine_Assert(mover == state->board_map.by_square[cap_loc]);
    }

    state->board_map.by_square[cap_loc] = capture;
    if (capture&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
      state->occupancies.by_struct.black_occupancy |= 1ULL<<cap_loc;
    } else {
      state->occupancies.by_struct.white_occupancy |= 1ULL<<cap_loc;
    }
    state->occupancies.by_array[capture] |= 1ULL<<cap_loc;
    state->board |= 1ULL<<cap_loc;
  } else {
    state->board_map.by_square[origin] = mover;
    state->board_map.by_square[dest] = CHESS_PIECE_TYPE_EMPTY;
  }
}

extern u64 Chess_Engine_ZobristHash_Compute(const u64 *occupancies_by_array, 
                                            const Chess_GameState_t *gstate);
IWRAM_CODE void Chess_Engine_TTable_Insert(const Chess_BoardState_t *state,
                                           Chess_Move_t move,
                                           i32 score,
                                           u32 depth) {
  chess_engine_transposition_table.generation = state->gen;
  u64 hash = Chess_Engine_ZobristHash_Compute(state->occupancies.by_array, &state->game_state);
  Chess_TTableEnt_t 
    *cluster = chess_engine_transposition_table.slots[
                                            hash&CHESS_TTABLE_IDX_MASK].buckets, 
    *dst_cluster = NULL;


  {
    u32 flags = Chess_Move_Get_Field(FLAGS, move), promo, compressed_flags;
    promo = flags>>4;
    if (promo) {
      compressed_flags = 0x8000;
      promo = __builtin_ctz(flags);
    } else {
      compressed_flags = 0;
    }
    if (flags&MOVE_FLAG_EN_PASSENT)
      compressed_flags |= 0x4000;
    assert(3>=promo);
    move &= CHESS_TTABLE_MOVE_DATA_ORIGIN_MASK|CHESS_TTABLE_MOVE_DATA_DEST_MASK;
    move |= Chess_TTable_Move_Data_Construct(FLAGS, compressed_flags,
        PROMO, promo);
     

  }
  for (u32 i=0; CHESS_TTABLE_CLUSTER_SIZE>i; ++i) {
    if (!cluster[i].key) {
      dst_cluster = &cluster[i];
      break;
    }
    if (cluster[i].gen!=chess_engine_transposition_table.generation) {
      dst_cluster = &cluster[i];
      break;
    }
    if (cluster[i].depth < depth) {
      dst_cluster = &cluster[i];
      break;
    }

  }


  if (NULL == dst_cluster)
    return;
  *dst_cluster = (Chess_TTableEnt_t) {
    .key = hash,
    .score = score,
    .move = move,
    .depth = depth,
    .gen = chess_engine_transposition_table.generation
  }; 
}

IWRAM_CODE i32 Chess_BoardState_Score(Chess_BoardState_t *state) {
  i32 r=0;
  r+=100*(Chess_BitOps_Popcount64(state->occupancies.by_struct.white_pawns)-Chess_BitOps_Popcount64(state->occupancies.by_struct.black_pawns));
  r+=320*(Chess_BitOps_Popcount64(state->occupancies.by_struct.white_knights)-Chess_BitOps_Popcount64(state->occupancies.by_struct.black_knights));
  r+=500*(Chess_BitOps_Popcount64(state->occupancies.by_struct.white_rooks)-Chess_BitOps_Popcount64(state->occupancies.by_struct.black_rooks));
  r+=330*(Chess_BitOps_Popcount64(state->occupancies.by_struct.white_bishops)-Chess_BitOps_Popcount64(state->occupancies.by_struct.black_bishops));
  r+=900*(Chess_BitOps_Popcount64(state->occupancies.by_struct.white_queens)-Chess_BitOps_Popcount64(state->occupancies.by_struct.black_queens));
  return state->game_state.side_to_move?-r:r;
}
