/** (C) 3 of February, 2026 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _CHESS_FRONTEND_FUNCTIONS_H_
#define _CHESS_FRONTEND_FUNCTIONS_H_

#include <GBAdev_types.h>
#include "chess_engine_types.h"
#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */

u64 Chess_Board_Get_Attack_Mask(const Chess_BoardState_t*, u32);

Chess_Move_t Chess_Engine_PromptUserForMove(const Chess_BoardState_t*);


const char *Chess_Piece_ToStr(Chess_Piece_e);

const char *Chess_MoveFlags_ToStr(u32 flags, char *buf, u32 max_len);

const char *Chess_Square_ToStr(u32 square, char *buf, u32 maxlen);

#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _CHESS_FRONTEND_FUNCTIONS_H_ */
