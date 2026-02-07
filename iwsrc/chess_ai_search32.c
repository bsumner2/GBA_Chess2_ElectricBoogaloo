#define __TTABLE_DECL_FILE__
#include "chess_engine_transposition_table.h"
#include "chess_engine_types.h"
#include "chess_engine_testing.h"
#include "chess_engine_predefs.h"
#include "chess_engine_bitboard.h"
#include "chess_engine_zobrist.h"
#include <GBAdev_types.h>
#include <GBAdev_util_macros.h>



static const u32 Chess_Piece_Importance_Map[14] = {
  1,6,3,4,9,100,  // White pieces' importance mappings
  0,0,  // Filler
  1,6,3,4,9,100,  // That of Black
};


static IWRAM_BSS i32 chess_movelist_sort_scores_buffer[MAX_MOVES];
static EWRAM_BSS Chess_Move_t chess_engine_killermoves_table[MAX_DEPTH][2];
static EWRAM_BSS Chess_Move_t chess_engine_countermoves_table[SQUARE_COUNT]
                                                             [SQUARE_COUNT];
static EWRAM_BSS i32 chess_engine_history_heuristics_table[SQUARE_COUNT]
                                                          [SQUARE_COUNT];

u64 Chess_Engine_ZobristHash_Compute(const Chess_BoardState_t *state) {
  const u64 (*PIECE_SQUARE_ZIDS)[SQUARE_COUNT]
    = ((const u64(*)[SQUARE_COUNT])
      BOARD_ZKEY_ENTS(chess_engine_zobrist_table)[WHITE_PAWN_ZID]),
    *OCC_SUBS,
    *ZIDS;
  u64 ret = 0ULL;
  u32 tmp = 0;
for (u64 occ, curb; 
      CHESS_PIECE_TYPE_BLACK_FLAGBIT>=tmp;
      tmp+=CHESS_PIECE_TYPE_BLACK_FLAGBIT) {
    OCC_SUBS = &state->occupancies.by_array[tmp];
    for (u32 type = CHESS_PIECE_TYPE_PAWN, square;
        CHESS_PIECE_TYPE_COUNT>type; ++type) {
      for (occ=*OCC_SUBS++,ZIDS=*PIECE_SQUARE_ZIDS++; 0ULL!=occ; occ^=curb) {
        curb = occ&-occ;
        square = Chess_BitOps_GetSquare(curb);
        Chess_Engine_Assert(64>square);
        ret ^= ZIDS[square];
      }
    }
  }

  if (state->game_state.side_to_move)
    ret ^= SIDE_TO_MOVE_ZKEY_ENT(chess_engine_zobrist_table);
  tmp = state->game_state.castle_rights;
  ret ^= CASTLE_ZKEY_ENTS(chess_engine_zobrist_table)[tmp&15];
  tmp>>=4;
  ret ^= CASTLE_FORFEITURE_ZKEY_ENTS(chess_engine_zobrist_table)[tmp&15];
  if (-1!=state->game_state.ep_file) {
    ret ^= EN_PASSENT_ZKEY_ENTS(chess_engine_zobrist_table)[state->game_state.ep_file];
  }
  return ret;
}



