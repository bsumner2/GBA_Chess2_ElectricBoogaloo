/** (C) 17 of January, 2026 Burt Sumner */
/** Free to use, but this copyright message must remain here */

#ifndef _CHESS_GRAPHICS_BOARD_H_
#define _CHESS_GRAPHICS_BOARD_H_

#include <GBAdev_text_engine.h>
#include <GBAdev_types.h>
#include <sys/cdefs.h>
#ifdef __cplusplus
extern "C" {
#endif  /* C++ Name mangler guard */

#define BOARD_HMARGINS ((SCREEN_WIDTH-128) / 2)
#define BOARD_VMARGINS ((SCREEN_HEIGHT-128) / 2)

#define Chess_Board_Square_GetX(square)  \
  (BOARD_HMARGINS + ((square<<4) & 0x70))
#define Chess_Board_Square_GetY(square)  \
  (SCREEN_HEIGHT-16-(BOARD_VMARGINS + ((square<<1) & 0x70)))

#define LIGHT_SQUARE_PALBANK                0x0
#define DARK_SQUARE_PALBANK                 0x1
#define LIGHT_HL_SQUARE_PALBANK             0x2
#define DARK_HL_SQUARE_PALBANK              0x3
#define SQUARE_COLOR_PALBANK_FLAGBIT        0x1
#define SQUARE_HIGHLIGHT_PALBANK_FLAGBIT    0x2

typedef enum e_chess_graphics_boardrender_mode {
  CLEAR, RENDER_MOVESET
} Chess_Gfx_BoardRender_Mode_e;

typedef struct s_chess_graphics_boardrender_handle {
  u64 mask;
  u32 square;
} Chess_Gfx_BoardRender_Handle_t;

typedef enum e_chess_piece_glyph_codepoint {
  CHESS_GLYPH_EMPTY=' ',
  CHESS_GLYPH_PAWN,
  CHESS_GLYPH_ROOK,
  CHESS_GLYPH_KNIGHT,
  CHESS_GLYPH_BISHOP,
  CHESS_GLYPH_QUEEN,
  CHESS_GLYPH_KING,
  CHESS_GLYPH_UPPER_LIM,
} Chess_Piece_GlyphCodePoint_t;


IWRAM_CODE BOOL Chess_Gfx_Board_RenderCallback(
                                    __unused const TextEngine_Font_Glyph_t *uu,
                                    TextEngine_TextSurface_t *surface, 
                                    void *userdata);
#define Chess_RenderUdata_DerefHandle(udata)  \
  ((Chess_Gfx_BoardRender_Handle_t*)udata)

IWRAM_CODE void Chess_Gfx_Pieces_SetupObjPieceTiles(
                                         const TextEngine_Font_t *piece_glyphs,
                                         u32 starting_glyph,
                                         u32 count);


#ifdef __cplusplus
}
#endif  /* C++ Name mangler guard */

#endif  /* _CHESS_GRAPHICS_BOARD_H_ */
