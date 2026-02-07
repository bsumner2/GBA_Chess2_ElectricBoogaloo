#include <GBAdev_types.h>
#include <GBAdev_functions.h>
#include <GBAdev_util_macros.h>
#include <string.h>
#include <GBAdev_OAM.h>
#include <GBAdev_memdef.h>
#include "chess_engine_bitboard.h"
#include "chess_engine_predefs.h"
#include "chess_engine_types.h"
#include "chess_engine_testing.h"
#include "chess_game_key_input.h"
#include "chess_graphics.h"


IWRAM_CODE bool Chess_Engine_VerifyNoRevealCheck(Chess_BoardState_t *state,
                                                 u32 ep_dst,
                                                 u32 origin,
                                                 u32 side_to_mv);

IWRAM_CODE bool Chess_Engine_VerifyNoRevealCheck_EnPassent(Chess_BoardState_t *state,
                                             u32 ep_dst,
                                             u32 origin,
                                             u32 side_to_mv);

IWRAM_CODE bool Chess_Engine_AttackOverlap(u64 mask,
                                           const Chess_BoardState_t *state,
                                           u32 attack_side);


IWRAM_CODE u32 Chess_MoveList_Castle_VerifyClearance(const u64 occupancy,
                                           u32 side_to_move);

IWRAM_CODE bool Chess_Engine_VerifyCastleAbility(
                                               const Chess_BoardState_t *state, 
                                               Chess_Move_t move);

static u64 Chess_Board_Get_PreliminaryAttack_Mask(
                                       const Chess_BoardState_t *board_state, 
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
    [(factor
        *occ_submask)
      >>shamt]&~occ;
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
    [(factor
        *occ_submask)
      >>shamt]&~occ;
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
    return Chess_Board_Get_Rook_Attack_Mask(board_state, square, type&CHESS_PIECE_TYPE_BLACK_FLAGBIT);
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

u64 Chess_Board_Get_Attack_Mask(const Chess_BoardState_t *board_state,
                                u32 square) {
  if (board_state->game_state.side_to_move!=(board_state->board_map.by_square[square]&CHESS_PIECE_TYPE_BLACK_FLAGBIT))
    return (u64)-1LL;
  u64 ret = Chess_Board_Get_PreliminaryAttack_Mask(board_state, square);
  if (!(~ret))
    return ret;
  u32 piece = board_state->board_map.by_square[square], cursq;
  if (CHESS_PIECE_TYPE_KING == (piece&CHESS_PIECE_TYPE_MASK)) {
    for (u64 curb=ret&-ret, mask=ret; mask; mask ^= curb, curb = mask&-mask) {
      cursq = Chess_BitOps_GetSquare(curb);
      Chess_Engine_Assert(cursq!=0xFFFFFFFFUL);
      if (Chess_Engine_AttackOverlap(curb, board_state, board_state->game_state.side_to_move^CHESS_PIECE_TYPE_BLACK_FLAGBIT))
        ret ^= curb;
    }
    return ret;
  }
  Chess_BoardState_t state_cpy;
  u32 sq;
  static_assert(0UL==(sizeof(Chess_BoardState_t)%sizeof(WORD)));
  Fast_Memcpy32(&state_cpy, board_state, sizeof(Chess_BoardState_t)/sizeof(WORD));
  if (CHESS_PIECE_TYPE_PAWN==(piece&CHESS_PIECE_TYPE_MASK) && state_cpy.game_state.ep_file!=(i8)-1) {
    u64 ep_mask = FILE_A<<state_cpy.game_state.ep_file;
    if (state_cpy.game_state.side_to_move)
      ep_mask&=RANK_3;
    else
     ep_mask &= RANK_6;
    if (ret&ep_mask) {
      sq = Chess_BitOps_GetSquare(ep_mask);
      Chess_Engine_Assert(sq!=0xFFFFFFFFUL);
      if (!Chess_Engine_VerifyNoRevealCheck_EnPassent(&state_cpy, sq, square, state_cpy.game_state.side_to_move))
        ret ^= ep_mask;
      Chess_Engine_Assert(!memcmp(&state_cpy, board_state, sizeof(Chess_BoardState_t)));
    }
  }
  for (u64 msk=ret, cb; msk; msk^=cb) {
    cb = msk&-msk;
    sq = Chess_BitOps_GetSquare(cb);
    Chess_Engine_Assert(sq!=0xFFFFFFFFUL);
    if (!Chess_Engine_VerifyNoRevealCheck(&state_cpy, sq, square, state_cpy.game_state.side_to_move))
      ret ^= cb;
    Chess_Engine_Assert(!memcmp(&state_cpy, board_state, sizeof(Chess_BoardState_t)));
  }
  return ret;
}


Chess_Move_t Chess_Engine_PromptUserForMove(const Chess_BoardState_t *state) {
  Chess_Move_t mv = 0xFFFFFFFFUL;
  
  u64 sel_mask = 0;
  i32 sel_square_origin=-1L, sel_square_dest=-1L;
  u32 square=0, square_prev, sel_idx=0;
  u16 kin;
  do {
    kin = Key_Sync(KEY_DPAD, KEY_AB);
    SUPERVISOR_CALL(0x05);
    SUPERVISOR_CALL(0x05);
    square_prev = square;
    switch (kin) {
    case KEY_A:
      if (0==sel_idx) {
        sel_mask = Chess_Board_Get_Attack_Mask(state, square);
        if (!~sel_mask)
          continue;
        sel_square_origin=square;
        sel_idx = 1;
        Chess_Gfx_SelObjs_Update(square, 0);
        Chess_Gfx_SelObjs_Update(square, 1);
        Chess_Gfx_Board_Squares_Update(sel_mask);
      } else if ((1ULL<<square)&sel_mask){
        sel_square_dest = square;
      }
      break;
    case KEY_B:
      if (0==sel_idx)
        break;
      sel_idx = 0;
      Chess_Gfx_SelObjs_Hide();
      sel_mask = 0ULL;
      Chess_Gfx_Board_Squares_Update(sel_mask);
      Chess_Gfx_SelObjs_Update(square, 0);
      break;
    case KEY_UP: 
      square+=8;
      break;
    case KEY_DOWN:
      square-=8;
      break;
    case KEY_LEFT:
      if (square&7)
        square-=1;
      else
        square|=7;
      break;
    case KEY_RIGHT:
      if ((square&7)==7)
        square&=~7;
      else
        square+=1;
      break;
    case KEY_FLAGS(UP, LEFT):
      square+=7;
      break;
    case KEY_FLAGS(UP, RIGHT):
      square+=9;
      break;
    case KEY_FLAGS(DOWN, LEFT):
      square-=9;
      break;
    case KEY_FLAGS(DOWN, RIGHT):
      square-=7;
      break;
    default:
      break;
    }
    Chess_Gfx_SelObjs_Update(square, sel_idx);
  } while (0>sel_square_dest);
  i8 mv_piece = state->board_map.by_square[sel_square_origin],
    cap_piece = state->board_map.by_square[sel_square_dest];
  mv = Chess_Move_Construct(ORIGIN, sel_square_origin,
                            DEST, sel_square_dest,
                            ATTACKER, mv_piece);
  if (CHESS_PIECE_TYPE_PAWN == (unsigned)(mv_piece&CHESS_PIECE_TYPE_MASK)) {

    if ((sel_square_origin&7)!=(sel_square_dest&7)) {
      if (CHESS_PIECE_EMPTY==cap_piece) {
        cap_piece = state->board_map.by_square[
          Chess_BoardSquare_IsolateFile(sel_square_dest)
            |Chess_BoardSquare_IsolateRank(sel_square_origin)];

        Chess_Engine_Assert(
            (CHESS_PIECE_TYPE_PAWN|
              (CHESS_PIECE_TYPE_BLACK_FLAGBIT
               ^state->game_state.side_to_move))==cap_piece);
        mv |= Chess_Move_Construct(FLAGS, MOVE_FLAG_CAPTURE|MOVE_FLAG_EN_PASSENT, 
                                   CAPTURE, cap_piece);
        return mv;
      }
      Chess_Engine_Assert((mv_piece&CHESS_PIECE_TYPE_BLACK_FLAGBIT)
                            !=state->game_state.side_to_move);
      mv |= Chess_Move_Construct(FLAGS, MOVE_FLAG_CAPTURE,
                                 CAPTURE, cap_piece);
    } else {
      u32 vdiff;

      mv |= Chess_Move_Construct(CAPTURE, CHESS_PIECE_TYPE_EMPTY_U);
      if (CHESS_PIECE_TYPE_BLACK_FLAGBIT&mv_piece)
        vdiff = Chess_BoardSquare_GetRank(sel_square_origin)-Chess_BoardSquare_GetRank(sel_square_dest);
      else
        vdiff = Chess_BoardSquare_GetRank(sel_square_dest)-Chess_BoardSquare_GetRank(sel_square_origin);
      Chess_Engine_Assert(3>vdiff);
      if (2==vdiff)
        mv |= Chess_Move_Construct(FLAGS, MOVE_FLAG_DOUBLE_PUSH);
    }
    u32 tmp = Chess_BoardSquare_IsolateRank(sel_square_dest);
    if (R8==tmp || R1==tmp) {
      Chess_Engine_Assert(R8==tmp 
          ? 0==state->game_state.side_to_move 
          : CHESS_PIECE_TYPE_BLACK_FLAGBIT==state->game_state.side_to_move);
      tmp = 0;
      extern Obj_Attr_u objs[36];
      static const u32 PROMO_TYPES[] = {CHESS_PIECE_TYPE_QUEEN, CHESS_PIECE_TYPE_ROOK, CHESS_PIECE_TYPE_BISHOP, CHESS_PIECE_TYPE_KNIGHT};
      const Obj_Attr_u orig = objs[33];

#define SEL_OBJ_PALBANK                     0x2
      objs[33].raw = OBJ_ATTR_VALUES(
                                REGULAR,
                                SIZE,
                                OBJ_SIZE_SQUARE_16x16,
                                SPRITE_IDX,
                                CHESS_PIECE_TYPE_QUEEN<<2,
                                PAL16_BANK,
                                SEL_OBJ_PALBANK);
      OAM_Copy(OAM_ATTR+33, &objs->attrs+33, 1);

      do {
        kin = Key_Sync(KEY_DPAD_HORIZONTAL, KEY_A);
        if (kin&KEY_A) {
          break;
        }
        if (kin&KEY_DPAD_HORIZONTAL) {
          if (KEY_LEFT&kin) {
            --tmp;
          } else {
            ++tmp;
          }
          tmp&=3;
          objs[33].raw &= OBJ_ATTR_FIELD_RESET_MASK(REGULAR, SPRITE_IDX);
          objs[33].raw 
            |= OBJ_ATTR_VALUE(REGULAR, SPRITE_IDX, PROMO_TYPES[tmp]<<2);
          OAM_Copy(OAM_ATTR+33, &objs->attrs+33, 1);
        }
      } while (1);
      objs[33] = orig;

      OAM_Copy(OAM_ATTR+33, &objs->attrs+33, 1);
      tmp &= 3;  // j.i.c
      mv |= Chess_Move_Construct(FLAGS, MOVE_FLAG_PROMO_QUEEN<<tmp);
    }
    return mv;
  } else if (CHESS_PIECE_TYPE_KING==(CHESS_PIECE_TYPE_MASK&mv_piece)) {
    if (Chess_BoardSquare_GetFile(sel_square_origin)==FE) {
      if (Chess_BoardSquare_GetFile(sel_square_dest)==FC ||
          Chess_BoardSquare_GetFile(sel_square_dest)==FG) {
        Chess_Engine_Assert((Chess_BoardSquare_GetRank(sel_square_origin) 
            == Chess_BoardSquare_GetRank(sel_square_dest))
            && (Chess_BoardSquare_GetRank(sel_square_dest)
              ==((mv_piece&CHESS_PIECE_TYPE_BLACK_FLAGBIT) ? R8 : R1)));
        mv |= Chess_Move_Construct(FLAGS, MOVE_FLAG_CASTLING);
        return mv;
      }
    }
  }

  if (CHESS_PIECE_EMPTY != cap_piece) {
    Chess_Engine_Assert((CHESS_PIECE_TYPE_BLACK_FLAGBIT^state->game_state.side_to_move)==(cap_piece&CHESS_PIECE_TYPE_BLACK_FLAGBIT));
    mv |= Chess_Move_Construct(FLAGS, MOVE_FLAG_CAPTURE, CAPTURE, cap_piece);
  } else {
    mv |= Chess_Move_Construct(CAPTURE, CHESS_PIECE_TYPE_EMPTY_U);
  }
  return mv;
}


const char *Chess_Piece_ToStr(Chess_Piece_e pc) {
  if (pc==15)
    pc = CHESS_PIECE_EMPTY;
  switch (pc) {
  case CHESS_PIECE_WHITE_PAWN:
    return "\x1c[$FG=0x10A5$BG=0x7FFF]White Pawn\x1b[0m";
  case CHESS_PIECE_WHITE_ROOK:
    return "\x1c[$FG=0x10A5$BG=0x7FFF]White Rook\x1b[0m";
  case CHESS_PIECE_WHITE_KNIGHT:
    return "\x1c[$FG=0x10A5$BG=0x7FFF]White Knight\x1b[0m";
  case CHESS_PIECE_WHITE_BISHOP:
    return "\x1c[$FG=0x10A5$BG=0x7FFF]White Bishop\x1b[0m";
  case CHESS_PIECE_WHITE_QUEEN:
    return "\x1c[$FG=0x10A5$BG=0x7FFF]White Queen\x1b[0m";
  case CHESS_PIECE_WHITE_KING:
    return "\x1c[$FG=0x10A5$BG=0x7FFF]White King\x1b[0m";
  case CHESS_PIECE_BLACK_PAWN:
    return "\x1c[$FG=0x7FFF$BG=0x10A5]Black Pawn\x1b[0m";
  case CHESS_PIECE_BLACK_ROOK:
    return "\x1c[$FG=0x7FFF$BG=0x10A5]Black Rook\x1b[0m";
  case CHESS_PIECE_BLACK_KNIGHT:
    return "\x1c[$FG=0x7FFF$BG=0x10A5]Black Knight\x1b[0m";
  case CHESS_PIECE_BLACK_BISHOP:
    return "\x1c[$FG=0x7FFF$BG=0x10A5]Black Bishop \x1b[0m";
  case CHESS_PIECE_BLACK_QUEEN:
    return "\x1c[$FG=0x7FFF$BG=0x10A5]Black Queen\x1b[0m";
  case CHESS_PIECE_BLACK_KING:
    return "\x1c[$FG=0x7FFF$BG=0x10A5]Black King\x1b[0m";
  case CHESS_PIECE_EMPTY:
    return "\x1c[$FG=0x7FFF$BG=0x182F]EMPTY\x1b[0m";
    break;
  }
}

const char *Chess_MoveFlags_ToStr(u32 flags, char *buf, u32 max_len) {
  static IWRAM_BSS char rbuf[32];
  if (NULL==buf || 0==max_len) {
    buf=rbuf;
    max_len=31;
  }
  if (0==flags) {
    strncpy(buf, "None", LSTRLEN("None"));
    buf[LSTRLEN("None")] = '\0';
    return buf;
  }
  if ((MOVE_FLAG_CASTLING|MOVE_FLAG_DOUBLE_PUSH)&flags) {
    if (MOVE_FLAG_DOUBLE_PUSH&flags) {
      strncpy(buf, "DoublePush", LSTRLEN("DoublePush"));
      buf[LSTRLEN("DoublePush")] = '\0';
      return buf;
    }
    strncpy(buf, "Castling", LSTRLEN("Castling"));
    buf[LSTRLEN("Castling")] = '\0';
    return buf;
  }
  char *csr = buf;
  if (MOVE_FLAG_CAPTURE&flags) {
    strncpy(csr, "Capture", LSTRLEN("Capture"));
    csr+= LSTRLEN("Capture");
    *csr++ = '|';
    if (MOVE_FLAG_EN_PASSENT&flags) {
      strncpy(csr, "EnPassent", LSTRLEN("EnPassent"));
      csr[LSTRLEN("EnPassent")] = '\0';
      return buf;
    }
  }
  switch (MOVE_FLAG_PROMO_MASK&flags) {
  case MOVE_FLAG_PROMO_QUEEN:
    strncpy(csr, "Promo_Queen", LSTRLEN("Promo_Queen"));
    csr += LSTRLEN("Promo_Queen");
    break;
  case MOVE_FLAG_PROMO_ROOK:
    strncpy(csr, "Promo_Rook", LSTRLEN("Promo_Rook"));
    csr += LSTRLEN("Promo_Rook");
    break;
  case MOVE_FLAG_PROMO_BISHOP:
    strncpy(csr, "Promo_Bishop", LSTRLEN("Promo_Bishop"));
    csr += LSTRLEN("Promo_Bishop");
    break;
  case MOVE_FLAG_PROMO_KNIGHT:
    strncpy(csr, "Promo_Knight", LSTRLEN("Promo_Knight"));
    csr += LSTRLEN("Promo_Knight");
    break;
  case 0:
    --csr;
    break;
  default:
    Chess_Engine_Ensuref(0, "Default switch case is failure state. Invalid move flag: %02lX\n",
        flags&MOVE_FLAG_PROMO_MASK);
    break;
  }
  *csr = '\0';
  return buf;
}

char *Chess_Square_ToStr(u32 square) {
  switch ((Chess_BitBoard_Square_Shamt_e)square) {
  case A1: return "A1";
  case B1: return "B1";
  case C1: return "C1";
  case D1: return "D1";
  case E1: return "E1";
  case F1: return "F1";
  case G1: return "G1";
  case H1: return "H1";
  case A2: return "A2";
  case B2: return "B2";
  case C2: return "C2";
  case D2: return "D2";
  case E2: return "E2";
  case F2: return "F2";
  case G2: return "G2";
  case H2: return "H2";
  case A3: return "A3";
  case B3: return "B3";
  case C3: return "C3";
  case D3: return "D3";
  case E3: return "E3";
  case F3: return "F3";
  case G3: return "G3";
  case H3: return "H3";
  case A4: return "A4";
  case B4: return "B4";
  case C4: return "C4";
  case D4: return "D4";
  case E4: return "E4";
  case F4: return "F4";
  case G4: return "G4";
  case H4: return "H4";
  case A5: return "A5";
  case B5: return "B5";
  case C5: return "C5";
  case D5: return "D5";
  case E5: return "E5";
  case F5: return "F5";
  case G5: return "G5";
  case H5: return "H5";
  case A6: return "A6";
  case B6: return "B6";
  case C6: return "C6";
  case D6: return "D6";
  case E6: return "E6";
  case F6: return "F6";
  case G6: return "G6";
  case H6: return "H6";
  case A7: return "A7";
  case B7: return "B7";
  case C7: return "C7";
  case D7: return "D7";
  case E7: return "E7";
  case F7: return "F7";
  case G7: return "G7";
  case H7: return "H7";
  case A8: return "A8";
  case B8: return "B8";
  case C8: return "C8";
  case D8: return "D8";
  case E8: return "E8";
  case F8: return "F8";
  case G8: return "G8";
  case H8: return "H8";
  default: return "[Invalid Square]";
  }
}


// Fuschia: 0x303F Dark Fuschia: 0x182F
