/** (C) 16 of January, 2026 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _CHESS_GRAPHICS_H_
#define _CHESS_GRAPHICS_H_

#include "chess_engine_types.h"
#include "chess_util_macros.h"
#include "ChessSprites.h"
#include <GBAdev_text_engine.h>
#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */

static_assert(ChessSprites_Glyph_Width==ChessSprites_Glyph_Height);
#define ChessSprites_Glyph_Dims ChessSprites_Glyph_Width

typedef struct s_chess_graphic_colorscheme {
  u16 text_engine_colors[16];
  u16 light_square, dark_square;
  u16 light_piece, dark_piece;
  u16 highlight_color,  /*= 0x7F51*/  user_cursor_color;  /*= 0xFDA4*/
} Chess_Gfx_Colorscheme_t;

TODO("Add param to set up Chess_Gfx_MasterSetup and "
    "Chess_Gfx_Pieces_SetupObjAttributes to allow captured piece states to be "
    "discerned for when init_state is a saved game state.")

void Chess_Gfx_MasterSetup(
                          const Chess_BoardState_t *init_state,
                          const Chess_Gfx_Colorscheme_t *colorscheme);

void Chess_Gfx_Board_Squares_Update(u64 highlighted_squares);
#define Chess_Gfx_SelObjs_Hide() Chess_Gfx_SelObjs_Update(0xFFFFFFFFUL, false)
void Chess_Gfx_SelObjs_Update(u32 square, BOOL is_dest);

#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _CHESS_GRAPHICS_H_ */
