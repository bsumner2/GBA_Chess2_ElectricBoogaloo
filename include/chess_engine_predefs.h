/** (C) 6 of January, 2026 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _CHESS_ENGINE_PREDEFS_H_
#define _CHESS_ENGINE_PREDEFS_H_

#include <GBAdev_util_macros.h>
#include <GBAdev_types.h>
#include "chess_engine_types.h"
#include "chess_engine_magic_bitboard_slidetables.h"
#include "chess_engine_nonsliding_bitboard_masks.h"
#include "chess_engine_init_state_predef.h"
#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */

#define RANK_COUNT    8
#define FILE_COUNT    8
#define SQUARE_COUNT  64

typedef enum e_bitboard_square_shamt {
  A1=0x00, B1, C1, D1, E1, F1, G1, H1,
  A2=0x08, B2, C2, D2, E2, F2, G2, H2,
  A3=0x10, B3, C3, D3, E3, F3, G3, H3,
  A4=0x18, B4, C4, D4, E4, F4, G4, H4,
  A5=0x20, B5, C5, D5, E5, F5, G5, H5,
  A6=0x28, B6, C6, D6, E6, F6, G6, H6,
  A7=0x30, B7, C7, D7, E7, F7, G7, H7,
  A8=0x38, B8, C8, D8, E8, F8, G8, H8,
} Chess_BitBoard_Square_Shamt_e;

typedef enum e_bitboard_file_mask {
  FILE_A=0x0101010101010101ULL,
  FILE_B=0x0202020202020202ULL,
  FILE_C=0x0404040404040404ULL,
  FILE_D=0x0808080808080808ULL,
  FILE_E=0x1010101010101010ULL,
  FILE_F=0x2020202020202020ULL,
  FILE_G=0x4040404040404040ULL,
  FILE_H=0x8080808080808080ULL,
} Chess_BitBoard_File_Mask_e;

typedef enum e_bitboard_rank_mask {
  RANK_1 = 0x00000000000000FFULL,
  RANK_2 = 0x000000000000FF00ULL,
  RANK_3 = 0x0000000000FF0000ULL,
  RANK_4 = 0x00000000FF000000ULL,
  RANK_5 = 0x000000FF00000000ULL,
  RANK_6 = 0x0000FF0000000000ULL,
  RANK_7 = 0x00FF000000000000ULL,
  RANK_8 = 0xFF00000000000000ULL,
} Chess_BitBoard_Rank_Mask_e;


typedef enum e_bitboard_rightward_diagonal_mask {
  RDIAGONAL_A1H8 = 0x8040201008040201ULL,
  RDIAGONAL_B1H7 = 0x0080402010080402ULL,
  RDIAGONAL_C1H6 = 0x0000804020100804ULL,
  RDIAGONAL_D1H5 = 0x0000008040201008ULL,
  RDIAGONAL_E1H4 = 0x0000000080402010ULL,
  RDIAGONAL_F1H3 = 0x0000000000804020ULL,
  RDIAGONAL_G1H2 = 0x0000000000008040ULL,
  RDIAGONAL_A2G8 = 0x4020100804020100ULL,
  RDIAGONAL_A3F8 = 0x2010080402010000ULL,
  RDIAGONAL_A4E8 = 0x1008040201000000ULL,
  RDIAGONAL_A5D8 = 0x0804020100000000ULL,
  RDIAGONAL_A6C8 = 0x0402010000000000ULL,
  RDIAGONAL_A7B8 = 0x0201000000000000ULL,
} Chess_BitBoard_RightDiagonal_Mask_e;

typedef enum e_bitboard_leftward_diagonal_mask {
  LDIAGONAL_H1A8 = 0x0102040810204080ULL,
  LDIAGONAL_G1A7 = 0x0001020408102040ULL,
  LDIAGONAL_F1A6 = 0x0000010204081020ULL,
  LDIAGONAL_E1A5 = 0x0000000102040810ULL,
  LDIAGONAL_D1A4 = 0x0000000001020408ULL,
  LDIAGONAL_C1A3 = 0x0000000000010204ULL,
  LDIAGONAL_B1A2 = 0x0000000000000102ULL,
  LDIAGONAL_H2B8 = 0x0204081020408000ULL,
  LDIAGONAL_H3C8 = 0x0408102040800000ULL,
  LDIAGONAL_H4D8 = 0x0810204080000000ULL,
  LDIAGONAL_H5E8 = 0x1020408000000000ULL,
  LDIAGONAL_H6F8 = 0x2040800000000000ULL,
  LDIAGONAL_H7G8 = 0x4080000000000000ULL,
} Chess_BitBoard_LeftDiagonal_Mask_e;

static_assert(0xFFFFFFFFFFFFFFFFLL==
    (i64)(FILE_A|FILE_B|FILE_C|FILE_D|FILE_E|FILE_F|FILE_G|FILE_H));


#define NORTH_RAY(square)  \
  (((1ULL<<(square))^(-1LL<<(square)))  \
    &(0x0101010101010101ULL<<((square)&7)))
#define SOUTH_RAY(square)  \
  (((1ULL<<(square))-1)&(0x0101010101010101ULL<<((square)&7)))
#define EAST_RAY(square)  \
  (((1ULL<<(square))^(-1LL<<(square)))&(0xFFULL<<((square)&~7)))
#define WEST_RAY(square)  \
  (((1ULL<<(square))-1)&(0xFFULL<<((square)&~7)))

INLINE u64 NORTHEAST_RAY(u32 square) {
  u64 ray = 0x8040201008040201ULL;
  u32 shamt = (square>>3)-(square&7);
  if (shamt) {
    if (shamt&0x80000000UL) {
      shamt = -shamt;
      ray>>=(shamt<<3);
    } else {
      ray<<=(shamt<<3);
    }
  }
  return ((1ULL<<square)^(-1LL<<square))&ray;
}


INLINE u64 NORTHWEST_RAY(u32 square) {
  u64 ray = 0x0102040810204080ULL;
  u32 shamt = (square>>3)-7+(square&7);
  if (shamt) {
    if (shamt&0x80000000UL) {
      shamt = -shamt;
      ray>>=(shamt<<3);
    } else {
      ray<<=(shamt<<3);
    }
  }
  return ((1ULL<<square)^(-1LL<<square))&ray;
}


INLINE u64 SOUTHWEST_RAY(u32 square) {
  u64 ray = 0x8040201008040201ULL;
  u32 shamt = (square>>3)-(square&7);
  if (shamt) {
    if (shamt&0x80000000UL) {
      shamt = -shamt;
      ray>>=(shamt<<3);
    } else {
      ray<<=(shamt<<3);
    }
  }
  return ((1ULL<<square)-1)&ray;
}


INLINE u64 SOUTHEAST_RAY(u32 square) {
  u64 ray = 0x0102040810204080ULL;
  u32 shamt = (square>>3)-7+(square&7);
  if (shamt) {
    if (shamt&0x80000000UL) {
      shamt = -shamt;
      ray>>=(shamt<<3);
    } else {
      ray<<=(shamt<<3);
    }
  }
  return ((1ULL<<square)-1)&ray;
}

#define NORTH_BLOCKER_CANDIDATES_MASK(square)  \
  (((1ULL<<(square))^(-1LL<<(square)))  \
    &(0x0001010101010101ULL<<((square)&7)))
#define SOUTH_BLOCKER_CANDIDATES_MASK(square)  \
  (((1ULL<<(square))-1)&(0x0101010101010100ULL<<((square)&7)))
#define EAST_BLOCKER_CANDIDATES_MASK(square)  \
  (((1ULL<<(square))^(-1LL<<(square)))&(0x7FULL<<((square)&~7)))
#define WEST_BLOCKER_CANDIDATES_MASK(square)  \
  (((1ULL<<(square))-1)&(0xFEULL<<((square)&~7)))

static inline u64 NORTHEAST_BLOCKER_CANDIDATES_MASK(u32 square) {
  u64 ray;
  u32 shamt = (square>>3)-(square&7);
  if (shamt) {
    if (shamt&0x80000000UL) {
      shamt = -shamt;
      ray = 0x0040201008040201ULL>>(shamt<<3);
    } else {
      ray = 0x8040201008040201ULL<<(shamt<<3);
      ray &= 0x00FFFFFFFFFFFFFFULL;
    }
  } else {
    ray = 0x0040201008040201ULL;

  }
  return ((1ULL<<square)^(-1LL<<square))&ray;
}


static inline u64 NORTHWEST_BLOCKER_CANDIDATES_MASK(u32 square) {
  u64 ray;
  u32 shamt = (square>>3)-7+(square&7);
  if (shamt) {
    if (shamt&0x80000000UL) {
      shamt = -shamt;
      ray = 0x0002040810204080ULL >>(shamt<<3);
    } else {
      ray = 0x0102040810204080ULL<<(shamt<<3);
      ray &= 0x00FFFFFFFFFFFFFFULL;
    }
  } else {
    ray = 0x0002040810204080ULL;
  }
  return ((1ULL<<square)^(-1LL<<square))&ray;
}


static inline u64 SOUTHWEST_BLOCKER_CANDIDATES_MASK(u32 square) {
  u64 ray;
  u32 shamt = (square>>3)-(square&7);
  if (shamt) {
    if (shamt&0x80000000UL) {
      shamt = -shamt;
      ray = 0x8040201008040201ULL>>(shamt<<3);
      ray &= 0xFFFFFFFFFFFFFF00ULL;
    } else {
      ray = 0x8040201008040200ULL<<(shamt<<3);
    }
  } else {
    ray = 0x8040201008040200ULL;
  }
  return ((1ULL<<square)-1)&ray;
}


static inline u64 SOUTHEAST_BLOCKER_CANDIDATES_MASK(u32 square) {
  u64 ray;
  u32 shamt = (square>>3)-7+(square&7);
  if (shamt) {
    if (shamt&0x80000000UL) {
      shamt = -shamt;
      ray = 0x0102040810204080ULL>>(shamt<<3);
      ray &= 0xFFFFFFFFFFFFFF00ULL; 
    } else {
      ray = 0x0102040810204000ULL<<(shamt<<3);
    }
  } else {
    ray = 0x0102040810204000ULL;
  }
  return ((1ULL<<square)-1)&ray;
}


typedef enum e_bitboard_rank_shamt {
  R1 = 0x00, R2 = 0x08, R3 = 0x10, R4 = 0x18, 
  R5 = 0x20, R6 = 0x28, R7 = 0x30, R8 = 0x38
} Chess_BitBoard_Rank_Shamt_e;


typedef enum e_bitboard_file_shamt {
  FA=0, FB, FC, FD, FE, FF, FG, FH
} Chess_BitBoard_File_Shamt_e;


#define Chess_BoardSquare_GetRank(square) ((square>>3)&7)
#define Chess_BoardSquare_GetFile(square) (square&7)

#define Chess_BoardSquare_IsolateFile(square) (square&7)
#define Chess_BoardSquare_IsolateRank(square) (square&0x38)

#define Chess_BoardSquare_RankMask 0x38
#define Chess_BoardSquare_FileMask 0x07

static_assert((Chess_BoardSquare_RankMask|Chess_BoardSquare_FileMask)==((1<<6)-1));





#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _CHESS_ENGINE_PREDEFS_H_ */
