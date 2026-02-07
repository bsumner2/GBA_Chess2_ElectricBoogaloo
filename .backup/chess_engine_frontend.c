#include <GBAdev_types.h>
#include <GBAdev_util_macros.h>
#include "chess_engine_bitboard.h"
#include "chess_engine_predefs.h"
#include "chess_engine_types.h"
#include "chess_engine_testing.h"

IWRAM_CODE bool Chess_Engine_AttackOverlap(u64 mask,
                                           const Chess_BoardState_t *state,
                                           u32 attack_side);


IWRAM_CODE u32 Chess_MoveList_Castle_VerifyClearance(const u64 occupancy,
                                           u32 side_to_move);

IWRAM_CODE bool Chess_Engine_VerifyCastleAbility(
                                               const Chess_BoardState_t *state, 
                                               Chess_Move_t move);

static u64 Chess_Board_Get_Attack_Mask(const Chess_BoardState_t *board_state, 
                                       u32 square);

static u64 Chess_Board_Get_Pawn_Moves_Mask(
                                         const Chess_BoardState_t *board_state,
                                         u32 square,
                                         u32 side_to_move);

INLINE u64 Chess_Board_Get_Rook_Attack_Mask(const Chess_BoardState_t *state,
                                            u32 square,
                                            u32 side_to_move);


INLINE u64 Chess_Board_Get_Bishop_Attack_Mask(const Chess_BoardState_t *state, 
                                              u32 square,
                                              u32 side_to_move);

u64 Chess_Board_Get_Rook_Attack_Mask(const Chess_BoardState_t *state,
                                     u32 square,
                                     u32 side_to_move) {

  u64 occ = state->board,
      occ_submask = NORTH_BLOCKER_CANDIDATES_MASK(square)|
                    SOUTH_BLOCKER_CANDIDATES_MASK(square)|
                    EAST_BLOCKER_CANDIDATES_MASK(square)|
                    WEST_BLOCKER_CANDIDATES_MASK(square);
  occ_submask&=occ;
  u64 factor = Magic_Rook_SlideTable_HashFactors[square];
  u32 shamt = Magic_Rook_SlideTable_HashShamts[square];
  occ = side_to_move ? state->occupancies.by_struct.black_occupancy
                     : state->occupancies.by_struct.white_occupancy;
  return Magic_Rook_SlideTables[square]
    [(Magic_Rook_SlideTable_HashFactors[square]
        *occ_submask)
      >>Magic_Rook_SlideTable_HashShamts[square]]&~occ;
}

u64 Chess_Board_Get_Bishop_Attack_Mask(const Chess_BoardState_t *state, 
                                       u32 square,
                                       u32 side_to_move) {
  u64 occ = state->board,
      occ_submask = NORTHEAST_BLOCKER_CANDIDATES_MASK(square)|
                    SOUTHEAST_BLOCKER_CANDIDATES_MASK(square)|
                    NORTHWEST_BLOCKER_CANDIDATES_MASK(square)|
                    SOUTHWEST_BLOCKER_CANDIDATES_MASK(square);
  occ_submask&=occ;
  u64 factor = Magic_Bishop_SlideTable_HashFactors[square];
  u32 shamt = Magic_Bishop_SlideTable_HashShamts[square];
  occ = side_to_move ? state->occupancies.by_struct.black_occupancy
                     : state->occupancies.by_struct.white_occupancy;
  return Magic_Bishop_SlideTables[square]
    [(Magic_Bishop_SlideTable_HashFactors[square]
        *occ_submask)
      >>Magic_Bishop_SlideTable_HashShamts[square]]&~occ;
}

u64 Chess_Board_Get_Queen_Attack_Mask(const Chess_BoardState_t *state, 
                                      u32 square,
                                      u32 side_to_move) {
  return Chess_Board_Get_Bishop_Attack_Mask(state, square, side_to_move)
    |Chess_Board_Get_Rook_Attack_Mask(state, square, side_to_move);
}

u64 Chess_Board_Get_Pawn_Moves_Mask(const Chess_BoardState_t *board_state,
                                    u32 square,
                                    u32 side_to_move) {
  // Since attack mask only regards capture moves, we gotta AND it with:
  // (opp team occ subset mask ORR valid en passent dest square mask)
  const u64 EP_FILE_MASK = 0 > board_state->game_state.ep_file
    ? 0ULL 
    : FILE_A<<board_state->game_state.ep_file;
  u64 base_mask =  side_to_move
    ? Chess_Bitboard_Masks_BlackPawn_Attacks[square]
      & (
          board_state->occupancies.by_struct.white_occupancy
          | (EP_FILE_MASK&RANK_3))
    : Chess_Bitboard_Masks_WhitePawn_Attacks[square]
      & (
          board_state->occupancies.by_struct.black_occupancy
          | (EP_FILE_MASK&RANK_6));
  // Now ORR in the forward pushes
  if (side_to_move) {
    u64 push = 1ULL<<square>>8;
    if (0ULL==(board_state->board&push))
      base_mask |= push;
    if (R6==(Chess_BoardSquare_RankMask&square)) {
      push>>=8;  // Get double push square mask
      if (0ULL==(board_state->board&push))
        base_mask|=push;
    }
  } else {
    u64 push = 1ULL<<square<<8;
    if (0ULL==(board_state->board&push))
      base_mask |= push;
    if (R2==(Chess_BoardSquare_RankMask&square)) {
      push<<=8;  // Get double push square mask
      if (0ULL==(board_state->board&push))
        base_mask|=push;
    }
  }
  return base_mask;
  
}

u64 Chess_Board_Get_PreliminaryAttack_Mask(const Chess_BoardState_t *board_state,
                                u32 square) {
  u64 attack_mask;
  u32 type;
  square&=63;
  type = board_state->board_map.by_square[square];
  if ((type&CHESS_PIECE_TYPE_BLACK_FLAGBIT) 
      != board_state->game_state.side_to_move)
    return 0xFFFFFFFFFFFFFFFFULL;
  switch ((Chess_Piece_Type_e)(7&type)) {
  case CHESS_PIECE_TYPE_PAWN:
    return Chess_Board_Get_Pawn_Moves_Mask(
                                          board_state, 
                                          square,
                                          type&CHESS_PIECE_TYPE_BLACK_FLAGBIT);
  case CHESS_PIECE_TYPE_ROOK:
    attack_mask = Chess_Board_Get_Rook_Attack_Mask(board_state, square, type&CHESS_PIECE_TYPE_BLACK_FLAGBIT);
  case CHESS_PIECE_TYPE_KNIGHT:
    if (type&CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
      return Chess_Bitboard_Masks_Knight_Attacks[square]&~board_state->occupancies.by_struct.black_occupancy;
    } else {
      return Chess_Bitboard_Masks_Knight_Attacks[square]&~board_state->occupancies.by_struct.white_occupancy;
    }
  case CHESS_PIECE_TYPE_BISHOP:
    return Chess_Board_Get_Bishop_Attack_Mask(board_state, square, type&CHESS_PIECE_TYPE_BLACK_FLAGBIT);
  case CHESS_PIECE_TYPE_QUEEN:
    return Chess_Board_Get_Queen_Attack_Mask(board_state, square, type&CHESS_PIECE_TYPE_BLACK_FLAGBIT);
  case CHESS_PIECE_TYPE_KING:
    if (type*CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
      attack_mask = Chess_Bitboard_Masks_King_Attacks[square]&~board_state->occupancies.by_struct.black_occupancy;
      if (E8!=square)
        return attack_mask;
      // recycle type var to hold castle rights
      type = Chess_MoveList_Castle_VerifyClearance(
                                              board_state->board,
                                              CHESS_PIECE_TYPE_BLACK_FLAGBIT)
        &(board_state->game_state.castle_rights>>CASTLE_RIGHTS_BLACK_SHAMT);
      if (!type)
        return attack_mask;
      if (type&CASTLE_STATE_KINGSIDE_FLAGBIT && Chess_Engine_VerifyCastleAbility(board_state, Chess_Move_Construct(ORIGIN, E8, DEST, G8, FLAGS, MOVE_FLAG_CASTLING, ATTACKER, CHESS_PIECE_BLACK_KING)))
        attack_mask|=1ULL<<G8;
      if (type&CASTLE_STATE_QUEENSIDE_FLAGBIT && Chess_Engine_VerifyCastleAbility(board_state, Chess_Move_Construct(ORIGIN, E8, DEST, C8, FLAGS, MOVE_FLAG_CASTLING, ATTACKER, CHESS_PIECE_BLACK_KING)))
        attack_mask|=1ULL<<C8;
    } else {
      attack_mask = Chess_Bitboard_Masks_King_Attacks[square]&~board_state->occupancies.by_struct.white_occupancy;
      if (E1!=square)
        return attack_mask;
      // recycle type var to hold castle rights
      type = Chess_MoveList_Castle_VerifyClearance(
                                              board_state->board,
                                              0)
        &board_state->game_state.castle_rights;
      if (!type)
        return attack_mask;
      static_assert(0==CASTLE_RIGHTS_WHITE_SHAMT);
      if ((type&CASTLE_STATE_KINGSIDE_FLAGBIT) && Chess_Engine_VerifyCastleAbility(board_state, Chess_Move_Construct(ORIGIN, E1, DEST, G1, FLAGS, MOVE_FLAG_CASTLING, ATTACKER, CHESS_PIECE_WHITE_KING)))
        attack_mask|=1ULL<<G1;
      if (type&CASTLE_STATE_QUEENSIDE_FLAGBIT && Chess_Engine_VerifyCastleAbility(board_state, Chess_Move_Construct(ORIGIN, E1, DEST, C1, FLAGS, MOVE_FLAG_CASTLING, ATTACKER, CHESS_PIECE_WHITE_KING)))
        attack_mask|=1ULL<<C1;
    }
    return attack_mask;
  default:
    return 0xFFFFFFFFFFFFFFFFULL;
  }
}

u64 Chess_Board_GetAttack_Mask(const Chess_BoardState_t *board_state, 
                               u32 square) {
  u64 ret = Chess_Board_Get_PreliminaryAttack_Mask(board_state, square);
  u32 piece = board_state->board_map.by_square[square], cursq;
  if (CHESS_PIECE_TYPE_KING == (piece&CHESS_PIECE_TYPE_MASK)) {
    for (u64 curb=ret&-ret, mask=ret; mask; mask ^= curb, curb = mask&-mask) {
      cursq = Chess_BitOps_GetSquare(curb);
      Chess_Engine_Assert(cursq!=0xFFFFFFFFUL);
      if (Chess_Engine_AttackOverlap(curb, board_state, board_state->game_state.side_to_move^CHESS_PIECE_TYPE_BLACK_FLAGBIT))
        ret ^= curb;
    }
    return ret;
  } else {

  }

}
