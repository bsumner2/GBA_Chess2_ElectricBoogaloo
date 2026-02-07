/* Copyright (C) 2026 Burt O Sumner */
/* Free to use, but this copyright message must remain here */

#ifndef _CHESS_ENGINE_ZOBRIST_H_
#define _CHESS_ENGINE_ZOBRIST_H_

#ifdef __cplusplus
extern "C" {
#endif  /* C++ name mangler guard */

#include "chess_engine_predefs.h"

typedef enum e_zobrist_piece_id {
  WHITE_PAWN_ZID=0,
  WHITE_ROOK_ZID,
  WHITE_KNIGHT_ZID,
  WHITE_BISHOP_ZID,
  WHITE_QUEEN_ZID,
  WHITE_KING_ZID,
  BLACK_PAWN_ZID,
  BLACK_ROOK_ZID,
  BLACK_KNIGHT_ZID,
  BLACK_BISHOP_ZID,
  BLACK_QUEEN_ZID,
  BLACK_KING_ZID
} ZobristPieceID_t;

#define CHESS_PIECE_ZID(piece_type)  \
    (((0>(i32)(piece_type))  \
      ? 0xFFFFFFFFUL  \
      : ((CHESS_PIECE_TYPE_BLACK_FLAGBIT&(u32)(piece_type))  \
          ? ((u32)(piece_type) - 2)  \
          : (u32)(piece_type))))


#define ZOBRIST_SIZE 809
#define ZOBRIST_PIECE_ID_COUNT 12
#define ZOBRIST_CASTLE_ID_COUNT 16
#define ZOBRIST_EN_PASSENT_ID_COUNT 8

#define ZOBRIST_CASTLE_ID_MASK (ZOBRIST_CASTLE_ID_COUNT-1)
#define ZOBRIST_EN_PASSENT_ID_MASK (ZOBRIST_EN_PASSENT_ID_COUNT-1)

#define BOARD_ZKEY_OFS 0
#define BOARD_ZKEY_COUNT (RANK_COUNT*FILE_COUNT*ZOBRIST_PIECE_ID_COUNT)
#define SIDE_TO_MOVE_ZKEY_OFS (BOARD_ZKEY_OFS + BOARD_ZKEY_COUNT)
#define SIDE_TO_MOVE_ZKEY_COUNT 1
#define CASTLE_ZKEY_OFS (SIDE_TO_MOVE_ZKEY_OFS + SIDE_TO_MOVE_ZKEY_COUNT)
#define CASTLE_ZKEY_COUNT ZOBRIST_CASTLE_ID_COUNT
#define CASTLE_FORFEITURE_ZKEY_OFS (CASTLE_ZKEY_OFS + CASTLE_ZKEY_COUNT)
#define CASTLE_FORFEITURE_ZKEY_COUNT ZOBRIST_CASTLE_ID_COUNT
#define EN_PASSENT_ZKEY_OFS  \
    (CASTLE_FORFEITURE_ZKEY_OFS+CASTLE_FORFEITURE_ZKEY_COUNT)
#define EN_PASSENT_ZKEY_COUNT ZOBRIST_EN_PASSENT_ID_COUNT

static_assert(SIDE_TO_MOVE_ZKEY_OFS==BOARD_ZKEY_OFS+BOARD_ZKEY_COUNT);
static_assert(CASTLE_ZKEY_OFS==SIDE_TO_MOVE_ZKEY_OFS+SIDE_TO_MOVE_ZKEY_COUNT);
static_assert(CASTLE_FORFEITURE_ZKEY_OFS==CASTLE_ZKEY_OFS+CASTLE_ZKEY_COUNT);
static_assert(EN_PASSENT_ZKEY_OFS==CASTLE_FORFEITURE_ZKEY_OFS+CASTLE_FORFEITURE_ZKEY_COUNT);
static_assert(EN_PASSENT_ZKEY_OFS+EN_PASSENT_ZKEY_COUNT==ZOBRIST_SIZE);

#define BOARD_ZKEY_ENTS(table)  \
    (*(const u64(*)[ZOBRIST_PIECE_ID_COUNT][RANK_COUNT][FILE_COUNT])  \
     (&table[BOARD_ZKEY_OFS]))
#define SIDE_TO_MOVE_ZKEY_ENT(table) (table[SIDE_TO_MOVE_ZKEY_OFS])
#define CASTLE_ZKEY_ENTS(table)  \
  (*(const u64(*)[ZOBRIST_CASTLE_ID_COUNT])  \
    (&table[CASTLE_ZKEY_OFS]))
#define CASTLE_FORFEITURE_ZKEY_ENTS(table)  \
  (*(const u64(*)[ZOBRIST_CASTLE_ID_COUNT])  \
    (&table[CASTLE_FORFEITURE_ZKEY_OFS]))
#define EN_PASSENT_ZKEY_ENTS(table)  \
  (*(const u64(*)[ZOBRIST_EN_PASSENT_ID_COUNT])  \
    (&table[EN_PASSENT_ZKEY_OFS]))

extern const unsigned long long int chess_engine_zobrist_table[ZOBRIST_SIZE];

#ifdef __cplusplus
}
#endif  /* C++ name mangler guard closer */

#endif /* _CHESS_ENGINE_ZOBRIST_H_ */
