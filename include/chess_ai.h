/** (C) 5 of February, 2026 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _CHESS_AI_H_
#define _CHESS_AI_H_

#include <GBAdev_types.h>
#include "chess_engine_types.h"
#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */

Chess_Move_t Chess_AI_Search(const Chess_BoardState_t *state, u32 prev_mv);


#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _CHESS_AI_H_ */
