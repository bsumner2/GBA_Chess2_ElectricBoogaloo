/** (C) 6 of January, 2026 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _CHESS_ENGINE_BITBOARD_H_
#define _CHESS_ENGINE_BITBOARD_H_

#include <GBAdev_types.h>
#include <GBAdev_util_macros.h>
#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */

IWRAM_CODE u32 Chess_BitOps_Popcount64(u64 val);
IWRAM_CODE u32 Chess_BitOps_CTZ64(u64 val);
IWRAM_CODE u32 Chess_BitOps_CLZ64(u64 val);
IWRAM_CODE i32 Chess_BitOps_GetSquare(u64 val);

#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _CHESS_ENGINE_BITBOARD_H_ */
