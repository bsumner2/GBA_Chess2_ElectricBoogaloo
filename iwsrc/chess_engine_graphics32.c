#include <GBAdev_memdef.h>
#include <GBAdev_memmap.h>
#include <GBAdev_types.h>
#include <GBAdev_util_macros.h>
#include <GBAdev_text_engine.h>
#include <GBAdev_functions.h>
#include <assert.h>
#include <sys/cdefs.h>
#include "ChessSprites.h"
#include "chess_graphics_board_and_pieces.h"

IWRAM_CODE BOOL Chess_Gfx_Board_RenderCallback(
                                    __unused const TextEngine_Font_Glyph_t *uu,
                                    TextEngine_TextSurface_t *surface, 
                                    void *userdata) {
  const u64 MASK = Chess_RenderUdata_DerefHandle(userdata)->mask;
  const u32
    SQUARE = Chess_RenderUdata_DerefHandle(userdata)->square++;
  if (64<=SQUARE) {
    Chess_RenderUdata_DerefHandle(userdata)->square = 0UL;
    return TRUE;
  }
  const u16 PB = REG_VALUE(SCREEN_ENTRY, 
                           PALBANK_IDX, 
                           ((1&(SQUARE>>3))^(1&SQUARE))|((MASK&(1ULL<<SQUARE))?2:0));
  assert((REG_VALUE(SCREEN_ENTRY, PALBANK_IDX, 3) & PB)==PB);

  const u32 
    start_x = Chess_Board_Square_GetX(SQUARE), 
    start_y = Chess_Board_Square_GetY(SQUARE);
  u16 (*tmap_scanline_base)[32] 
    = ((u16(*)[32])
      &((
          (u16(*)[32])surface->screen_ent_data)[start_y>>3][start_x>>3]
      )
    ), *tmap_base, tmap_ent;

  for (u32 x, y = 0; 2 > y; ++y) {
    tmap_base = tmap_scanline_base[y];
    for (x = 0; 2 > x; ++x) {
      tmap_ent = *tmap_base;
      tmap_ent &= REG_FIELD_RESET_MASK(SCREEN_ENTRY, PALBANK_IDX);
      tmap_ent |= PB;
      *tmap_base++ = tmap_ent;
    }
  }
  return TRUE;
}

static IWRAM_CODE void Chess_Gfx_Pieces_WriteObjTile(
                                  Tile4_t *const dst,
                                  const TextEngine_Font_Glyph_t *glyph_data);

IWRAM_CODE void Chess_Gfx_Pieces_WriteObjTile(
                                  Tile4_t *const dst,
                                  const TextEngine_Font_Glyph_t *glyph_data) {
  Tile4_t *dst_tile_row = dst;
  const u32
            HEIGHT=glyph_data->height,
            WIDTH=glyph_data->width,
            SRC_PITCH = glyph_data->cell_pitch,
            DST_SCANLINE_TILESPAN = WIDTH>>3;
  const u8 *SRC_SCANLINE,
           *SRC_SCANLINE_BASE = (const u8*)glyph_data->data;
  u32 *dst_scanline, dst_scanline_wbuf, dst_curbit;
  u8 src_curbit, src_scanline_rbuf;
  
  for (u32 nxt_tile_y, x, y=0; HEIGHT>y; ++y, SRC_SCANLINE_BASE += SRC_PITCH) {
    SRC_SCANLINE = SRC_SCANLINE_BASE;
    nxt_tile_y = y&7;
    dst_scanline = &(dst_tile_row->data[nxt_tile_y++]);
    if (0==(nxt_tile_y&7)) {
      dst_tile_row += DST_SCANLINE_TILESPAN;
    }
    src_scanline_rbuf = *SRC_SCANLINE++;
    dst_scanline_wbuf = 0;
    for (src_curbit = 1, dst_curbit = 1, x=0; WIDTH>x; ++x) {
      if (src_curbit&src_scanline_rbuf)
        dst_scanline_wbuf |= dst_curbit;
      src_curbit<<=1;
      if (!src_curbit) {
        *dst_scanline = dst_scanline_wbuf;
        dst_scanline += 8;
        src_scanline_rbuf = *SRC_SCANLINE++;
        dst_scanline_wbuf = 0;
        src_curbit = 1, dst_curbit = 1;
        continue;
      }
      dst_curbit<<=4;
    }
    if (1!=dst_curbit)
      *dst_scanline = dst_scanline_wbuf;
  }
}

IWRAM_CODE void Chess_Gfx_Pieces_SetupObjPieceTiles(
                                         const TextEngine_Font_t *piece_glyphs,
                                         u32 starting_glyph,
                                         u32 count) {
  const u32 
    TILES_PER_PIECE 
              = (piece_glyphs->glyph_width>>3)*(piece_glyphs->glyph_height>>3);
  Tile4_t *vram_writep = TILE4_MEM[4];
  Tile4_t sprite_tile_buf[TILES_PER_PIECE];
  assert(NULL==piece_glyphs->glyph_widths && NULL==piece_glyphs->glyph_heights);
  assert(1==piece_glyphs->bitdepth && !piece_glyphs->bitpack_big_endian);
  TextEngine_Font_Glyph_t cur = {
    .width = piece_glyphs->glyph_width,
    .height = piece_glyphs->glyph_height,
    .cell_pitch = piece_glyphs->cell_pitch
  };


  for (const u32
          GCELL_SIZE = piece_glyphs->cell_size,
          GLYPH0_VAL = piece_glyphs->glyph0_char_code,
          CT=starting_glyph+count; CT>starting_glyph; ++starting_glyph) {
    cur.data = (const void*)((UIPTR_T)piece_glyphs->glyph_data
      + GCELL_SIZE*(starting_glyph-GLYPH0_VAL));
    Chess_Gfx_Pieces_WriteObjTile(sprite_tile_buf, &cur);
    Fast_Memcpy32(vram_writep,
                  sprite_tile_buf,
                  TILES_PER_PIECE*sizeof(Tile4_t)/sizeof(WORD));
    vram_writep+=TILES_PER_PIECE;
  }

  Fast_Memset32(vram_writep,
                0x11111111UL,
                TILES_PER_PIECE*sizeof(Tile4_t)/sizeof(WORD)); 
}
