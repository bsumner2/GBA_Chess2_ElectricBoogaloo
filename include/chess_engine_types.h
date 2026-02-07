/** (C) 3 of January, 2026 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _CHESS_ENGINE_TYPES_H_
#define _CHESS_ENGINE_TYPES_H_

#include <GBAdev_types.h>
#include "chess_util_macros.h"
#include <assert.h>
#include <stddef.h>
#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */



typedef struct s_chess_board_state Chess_BoardState_t;
typedef struct s_chess_game_state Chess_GameState_t;
typedef union u_chess_board_map {
  i8 by_rank[8][8];
  i8 by_square[64];
} Chess_BoardMap_t;
typedef u64 Chess_Board_t;
typedef u64 Chess_BoardMask_t;




struct s_chess_game_state {
  u16 fullmove_number;
  u8 side_to_move;
  u8 castle_rights;
  i8 ep_file;
  u8 halfmove_clock;
} __attribute__ ( ( aligned ( 2 ) ) );

#define CASTLE_RIGHTS_WHITE_MASK            0x03
#define CASTLE_RIGHTS_BLACK_MASK            0x0C
#define CASTLE_RIGHTS_WHITE_SHAMT           0
#define CASTLE_RIGHTS_BLACK_SHAMT           2

#define CASTLE_FORFEITURE_WHITE_MASK      0x30
#define CASTLE_FORFEITURE_BLACK_MASK      0xC0
#define CASTLE_FORFEITURE_WHITE_SHAMT     4
#define CASTLE_FORFEITURE_BLACK_SHAMT     6

#define CASTLE_STATE_QUEENSIDE_FLAGBIT  0x01
#define CASTLE_STATE_KINGSIDE_FLAGBIT   0x02
#define CASTLE_STATE_MASK               0x03

typedef enum e_chess_piece_type {
  CHESS_PIECE_TYPE_PAWN=0x00,
  CHESS_PIECE_TYPE_ROOK,
  CHESS_PIECE_TYPE_KNIGHT,
  CHESS_PIECE_TYPE_BISHOP,
  CHESS_PIECE_TYPE_QUEEN,
  CHESS_PIECE_TYPE_KING,
  CHESS_PIECE_TYPE_COUNT,
  CHESS_PIECE_TYPE_BLACK_FLAGBIT=8,
  CHESS_PIECE_TYPE_EMPTY=(i8)-1
} __attribute__ ((packed)) Chess_Piece_Type_e;

#define CHESS_PIECE_TYPE_EMPTY_U 0xFF
typedef enum e_chess_piece {
  CHESS_PIECE_WHITE_PAWN=0x00,
  CHESS_PIECE_WHITE_ROOK,
  CHESS_PIECE_WHITE_KNIGHT,
  CHESS_PIECE_WHITE_BISHOP,
  CHESS_PIECE_WHITE_QUEEN,
  CHESS_PIECE_WHITE_KING,
  CHESS_PIECE_BLACK_PAWN=0x08,
  CHESS_PIECE_BLACK_ROOK,
  CHESS_PIECE_BLACK_KNIGHT,
  CHESS_PIECE_BLACK_BISHOP,
  CHESS_PIECE_BLACK_QUEEN,
  CHESS_PIECE_BLACK_KING,
  CHESS_PIECE_EMPTY=CHESS_PIECE_TYPE_EMPTY
} __attribute__ ((packed)) Chess_Piece_e;
static_assert(1==sizeof(Chess_Piece_Type_e));
#define CHESS_PIECE_TYPE_MASK 0x7
typedef u32 Chess_Move_t;

#define CHESS_MOVE_DEST_MASK        0x0000003FUL
#define CHESS_MOVE_ORIGIN_MASK      0x00000FC0UL
#define CHESS_MOVE_CAPTURE_MASK     0x0000F000UL
#define CHESS_MOVE_ATTACKER_MASK    0x000F0000UL
#define CHESS_MOVE_FLAGS_MASK       0xFF000000UL

#define CHESS_MOVE_DEST_SHAMT       0
#define CHESS_MOVE_ORIGIN_SHAMT     6
#define CHESS_MOVE_CAPTURE_SHAMT    12
#define CHESS_MOVE_ATTACKER_SHAMT   16
#define CHESS_MOVE_FLAGS_SHAMT      24





#define Chess_Move_Construct(field0, value0, ...)  \
  ((((value0) << CHESS_MOVE_##field0##_SHAMT) & CHESS_MOVE_##field0##_MASK)  \
   __VA_OPT__ ( | Chess_VA_Helper_Exp(Chess_VA_Helper_MvCons_VA_FOLD(  \
         __VA_ARGS__))))

#define Chess_Move_Get_Field(field, move)  \
  ((CHESS_MOVE_##field##_MASK & (move)) >> CHESS_MOVE_##field##_SHAMT)



typedef enum e_chess_move_flag {
  MOVE_FLAG_NONE=0x00,
  MOVE_FLAG_CAPTURE=0x01,
  MOVE_FLAG_DOUBLE_PUSH=0x02,
  MOVE_FLAG_EN_PASSENT=0x04,
  MOVE_FLAG_CASTLING=0x08,
  MOVE_FLAG_MVTYPE_MASK=0x0F,
 
  MOVE_FLAG_PROMO_QUEEN=0x10,
  MOVE_FLAG_PROMO_ROOK=0x20,
  MOVE_FLAG_PROMO_BISHOP=0x40,
  MOVE_FLAG_PROMO_KNIGHT=0x80,
  MOVE_FLAG_PROMO_MASK=0xF0 
} Chess_Move_Flag_e;



#define Chess_BoardState_OccupancyMask_Count 14
typedef struct s_chess_board_occupancy_subset_masks
                                          Chess_Board_OccupancyMasks_t;


#define OCC_SUBS_WHITE_PAWNS_SUBSET_IDX 0
#define OCC_SUBS_WHITE_ROOKS_SUBSET_IDX 1
#define OCC_SUBS_WHITE_KNIGHTS_SUBSET_IDX 2
#define OCC_SUBS_WHITE_BISHOPS_SUBSET_IDX 3
#define OCC_SUBS_WHITE_QUEENS_SUBSET_IDX 4
#define OCC_SUBS_WHITE_KING_SUBSET_IDX 5
#define OCC_SUBS_WHITE_PIECES_SUBSET_IDX 6
#define OCC_SUBS_BLACK_PIECES_SUBSET_IDX 7
#define OCC_SUBS_BLACK_PAWNS_SUBSET_IDX 8
#define OCC_SUBS_BLACK_ROOKS_SUBSET_IDX 9
#define OCC_SUBS_BLACK_KNIGHTS_SUBSET_IDX 10
#define OCC_SUBS_BLACK_BISHOPS_SUBSET_IDX 11
#define OCC_SUBS_BLACK_QUEENS_SUBSET_IDX 12
#define OCC_SUBS_BLACK_KING_SUBSET_IDX 13



typedef union u_chess_board_occupancy_subset_masks {
  Chess_BoardMask_t by_array[Chess_BoardState_OccupancyMask_Count];
  struct s_chess_board_occupancy_subset_masks {
    Chess_BoardMask_t white_pawns,
                      white_rooks,
                      white_knights,
                      white_bishops,
                      white_queens,
                      white_king,
                      white_occupancy,
                      black_occupancy,
                      black_pawns,
                      black_rooks,
                      black_knights,
                      black_bishops,
                      black_queens,
                      black_king;
  } by_struct;
} Chess_Board_OccupancyMasks_u;
static_assert(
    (sizeof(Chess_Board_OccupancyMasks_u)
      ==sizeof(Chess_BoardMask_t[Chess_BoardState_OccupancyMask_Count]))
    && 
    (sizeof(Chess_Board_OccupancyMasks_u)
      ==sizeof(Chess_Board_OccupancyMasks_t))
  );




struct s_chess_board_state {
  Chess_Board_t board;
  Chess_BoardMap_t board_map;
  Chess_Board_OccupancyMasks_u occupancies;
  u16 gen;
  Chess_GameState_t game_state;
};


#define Chess_VA_Helper_MvCons_VA_FOLD(field_n, value_n, ...)  \
  (((value_n)<<CHESS_MOVE_##field_n##_SHAMT)&CHESS_MOVE_##field_n##_MASK)  \
  __VA_OPT__(|Chess_VA_Helper_MvConsVAF_Helper Chess_VA_Helper_Prnthsis  \
      (__VA_ARGS__))

#define Chess_VA_Helper_MvConsVAF_Helper() Chess_VA_Helper_MvCons_VA_FOLD

#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _CHESS_ENGINE_TYPES_H_ */
