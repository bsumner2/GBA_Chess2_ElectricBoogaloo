/** (C) 21 of January, 2026 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _CHESS_ENGINE_TRANSPOSITION_TABLE_H_
#define _CHESS_ENGINE_TRANSPOSITION_TABLE_H_

#include <GBAdev_types.h>
#include "chess_util_macros.h"
#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */

#define TTENT_TIME_TO_LIVE (MAX_DEPTH/2 + 2)

#define CHESS_TTABLE_CLUSTER_SIZE 2 
#define CHESS_TTABLE_IDX_MASK (CHESS_TTABLE_SIZE-1)

static_assert(1==__builtin_popcountll(CHESS_TTABLE_SIZE));

typedef struct s_chess_transposition_table_ent {
  u64 key : 64-__builtin_ctzll(CHESS_TTABLE_SIZE);
  u8 flags;
  i32 score;
  u16 move;
  u8 depth, gen;
} ALIGN(8) Chess_TTableEnt_t, Chess_TranspositionTable_Entry_t;

static_assert(sizeof(Chess_TTableEnt_t)==16);
#define CHESS_TTABLE_MOVE_DATA_ORIGIN_MASK 0x003F
#define CHESS_TTABLE_MOVE_DATA_DEST_MASK   0x0FC0
#define CHESS_TTABLE_MOVE_DATA_PROMO_MASK  0x3000
#define CHESS_TTABLE_MOVE_DATA_FLAGS_MASK 0xC000

#define CHESS_TTABLE_MOVE_DATA_ORIGIN_SHAMT       0
#define CHESS_TTABLE_MOVE_DATA_DEST_SHAMT         6
#define CHESS_TTABLE_MOVE_DATA_PROMO_SHAMT        12
#define CHESS_TTABLE_MOVE_DATA_FLAGS_SHAMT        14

#define Chess_TTable_Move_Data_Construct(field0, value0, ...)  \
    ((((value0) << CHESS_TTABLE_MOVE_DATA_##field0##_SHAMT) &  \
      CHESS_TTABLE_MOVE_DATA_##field0##_MASK) __VA_OPT__ ( |  \
          Chess_VA_Helper_Exp (Chess_VA_Helper_TTable_Move_Data__VA_FOLD(  \
                  __VA_ARGS__))))



typedef struct s_chess_transposition_table_slot {
  Chess_TranspositionTable_Entry_t buckets[CHESS_TTABLE_CLUSTER_SIZE];
} Chess_TTableSlot_t, Chess_TranspositionTable_Slot_t;

typedef struct s_chess_transposition_table {
  Chess_TTableSlot_t slots[CHESS_TTABLE_SIZE];
  u8 generation;
} Chess_TTable_t, Chess_TranspositionTable_t;

#ifdef __TTABLE_DECL_FILE__
EWRAM_BSS Chess_TranspositionTable_t chess_engine_transposition_table = {0};
#else
extern EWRAM_BSS Chess_TranspositionTable_t chess_engine_transposition_table;
#endif  /* Either src file this was included in is designated as the base
           declarative src file for ttable, or ttable is declared as extern. */

#define Chess_VA_Helper_TTable_Move_Data__VA_FOLD(field_n, value_n, ...)  \
  (((value_n)<<CHESS_TTABLE_MOVE_DATA_##field_n##_SHAMT) &  \
   CHESS_TTABLE_MOVE_DATA_##field_n##_MASK)  \
  __VA_OPT__(|Chess_VA_Helper_TTable_Move_Data_VAF_Helper  \
      Chess_VA_Helper_Prnthsis (__VA_ARGS__))
#define Chess_VA_Helper_TTable_Move_Data_VAF_Helper()  \
  Chess_VA_Helper_TTable_Move_Data__VA_FOLD

#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _CHESS_ENGINE_TRANSPOSITION_TABLE_H_ */
