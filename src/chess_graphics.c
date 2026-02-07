#include <assert.h>
#include <stddef.h>
#include <GBAdev_memmap.h>
#include <GBAdev_memdef.h>
#include <GBAdev_text_engine.h>
#include <GBAdev_stdio_portable.h>
#include <GBAdev_functions.h>
#include <GBAdev_default_fonts_Verdana_Monochrome.h>
#include <GBAdev_OAM.h>
#include <sys/unistd.h>
#include "ChessSprites.h"
#include "chess_graphics.h"
#include "GBAdev_types.h"
#include "chess_engine_bitboard.h"
#include "chess_graphics_board_and_pieces.h"
#include "chess_engine_types.h"
#include "chess_engine_predefs.h"


#define   ChessBoard_ControlSeq_CRLF      '\n'
#define ChessBoard_ControlSeq_UpdateRank  "\t\t"
#define ChessBoard_ControlSeq_UpdateSquare ' '
#define CHESS_GLYPH_COUNT 7


typedef struct s_chess_graphics_piecerender_sprite {
  u8 oam_idx;
  i8 piece_data;
} Chess_Gfx_PieceRender_Sprite_t;

TODO("Add param to set up Chess_Gfx_MasterSetup and "
    "Chess_Gfx_Pieces_SetupObjAttributes to allow captured piece states to be "
    "discerned for when init_state is a saved game state.")

static bool Chess_Gfx_Pieces_SetupObjAttributes(
                                        const Chess_BoardState_t *init_state);


static bool Chess_Gfx_Pieces_Init(const Chess_BoardState_t *init_state);
static void Chess_Gfx_Board_Init(void);


IWRAM_BSS Obj_Attr_u objs[36];
EWRAM_BSS Obj_Attr_u *captureds[2][16];
u32 IWRAM_BSS captured_count_white=0, captured_count_black=0;

EWRAM_BSS Chess_Gfx_PieceRender_Sprite_t sprite_map[64];
EWRAM_BSS Chess_Gfx_BoardRender_Handle_t boardrender_cb_handle;

static const char *TEXT_PREDEFS[] = {
  "Check",
  "Checkmate",
  "Stalemate"
};

const u32 TEXT_PREDEFS_COUNT = sizeof(TEXT_PREDEFS)/sizeof(char*);
IWRAM_BSS TextEngine_Ctx_t ctx={0}, textctx={0};
IWRAM_BSS u8 text_ctx_idx_map[2];

static const TextEngine_Font_t chess_sprites_font = {
  .glyph_data =  ChessSprites_Glyph_Data,
  .pal = (const u16[]){0, 0x7FFF},
  .glyph_widths = NULL,
  .glyph_heights = NULL,
  .glyph0_char_code = ' ',
  .errglyph_idx = 0,
  .glyph_count = ChessSprites_Glyph_Count,
  .pal_color_count = ChessSprites_Pal_Color_Count,
  .glyph_width = ChessSprites_Glyph_Width,
  .glyph_height = ChessSprites_Glyph_Height,
  .cell_width = ChessSprites_Glyph_Cell_Width,
  .cell_height = ChessSprites_Glyph_Cell_Height,
  .cell_size = ChessSprites_Glyph_Cell_Size,
  .cell_pitch = ChessSprites_Glyph_Cell_Pitch,
  .bitdepth = ChessSprites_Glyph_Bpp,
  .bitpack_big_endian = ChessSprites_BitPack_BigEndian
};


#define TEXT_ENGINE_PALBANK                 0xF

#define LIGHT_PIECE_PALBANK                 0x0
#define DARK_PIECE_PALBANK                  0x1

#define SEL_OBJ_PALBANK                     0x2

#define SetPalbank_Colors(type, palbank_idx, color_array, color_count)  \
  Fast_Memcpy32(PAL16_MEM_##type[palbank_idx],  \
                (color_array),  \
                color_count*sizeof(u16)/sizeof(WORD))





bool Chess_Gfx_Pieces_SetupObjAttributes(const Chess_BoardState_t *init_state) {
  Obj_Attr_u *next_avail = objs, obj_static;
  const u64 *occ_subs = init_state->occupancies.by_array;
  u64 cur_sub;
  u8 square, next_available_idx = 0;
  for (u32 i, type, team_flag=0; 2>team_flag; ++team_flag) {
    for (i=team_flag<<3, type=0; CHESS_PIECE_TYPE_COUNT>type; ++type, ++i) {
      cur_sub = occ_subs[i];
      obj_static.raw = OBJ_ATTR_VALUES(
                                REGULAR,
                                SIZE,
                                OBJ_SIZE_SQUARE_16x16,
                                SPRITE_IDX,
                                type<<2,
                                PAL16_BANK,
                                team_flag);

      while (cur_sub) {
        square = Chess_BitOps_CTZ64(cur_sub);
        cur_sub^=1ULL<<square;
        obj_static.raw &= OBJ_ATTR_FIELDS_RESET_MASK(REGULAR, X, Y);
        obj_static.raw |= OBJ_ATTR_VALUES(REGULAR,
                                          X,
                                          Chess_Board_Square_GetX(square),
                                          Y,
                                          Chess_Board_Square_GetY(square));
        *next_avail++ = obj_static;
        sprite_map[square] = (Chess_Gfx_PieceRender_Sprite_t){
          .piece_data = i,
          .oam_idx = next_available_idx++
        };
      }
    }
  }

  
  OAM_Copy(OAM_ATTR, (Obj_Attr_t*)objs, 32);
  return true;
}

void Chess_Gfx_SelObjs_Init(void) {
  static const Obj_Attr_u OBJ_STATIC = {
    .raw = 
      OBJ_ATTR_FLAG(REGULAR, DISABLE)
        | OBJ_ATTR_VALUES(REGULAR,
                          GRAPHICS_MODE,
                          OBJ_GFX_MODE_BLEND,
                          SIZE,
                          OBJ_SIZE_SQUARE_16x16,
                          SPRITE_IDX,
                          CHESS_PIECE_TYPE_COUNT<<2,
                          PAL16_BANK,
                          SEL_OBJ_PALBANK)
  };  /* (Obj_Attr_t) {
    .attr0.regular = {
      .shape = 0,
      .pal_8bpp = FALSE,
      .mode = OBJ_GFX_MODE_BLEND,
      .disable = TRUE,
      .affine_mode = FALSE,
      .y = 0,
      .mosaic = FALSE,
    },
    .attr1.raw = OBJ_SIZE_SQUARE_16x16<<14,
    .attr2 = {.sprite_idx= 
      4*CHESS_PIECE_TYPE_COUNT, 
      .pal16_bank=SEL_OBJ_PALBANK, 
      .priority=3
    }*/
  objs[32].raw = OBJ_STATIC.raw;
  objs[33].raw = OBJ_STATIC.raw;
  OAM_Copy(&OAM_ATTR[32], (Obj_Attr_t*)&objs[32], 2);
}


bool Chess_Gfx_Pieces_Init(const Chess_BoardState_t *init_state) {
  if (!OAM_Init((Obj_Attr_t*)objs, 36))
    return false;
  OAM_Copy(&OAM_ATTR[32], (Obj_Attr_t*)objs, 32);
  OAM_Copy(&OAM_ATTR[64], OAM_ATTR, 64);
  Chess_Gfx_Pieces_SetupObjPieceTiles(ctx.current_font,
                                      CHESS_GLYPH_PAWN,
                                      CHESS_GLYPH_COUNT-1);
  Fast_Memset32(sprite_map,0xFFFFFFFFUL, sizeof(sprite_map)/sizeof(WORD));
  if (!Chess_Gfx_Pieces_SetupObjAttributes(init_state))
    return false;
  const i8 *INI_BOARD_MAP = init_state->board_map.by_square;
  for (u32 i = 0; 64 > i; ++i) {
    if (INI_BOARD_MAP[i]!=sprite_map[i].piece_data)
      return false;
  }
  return true;
}

void Chess_Gfx_Board_Init(void) {
  ctx.current_font = &chess_sprites_font;
  TextEngine_RenderCallbacks_UseDefault_Tilemap(&ctx,
                                                1,
                                                REG_VALUES(BG_CNT,
                                                  TILE_BLOCK_BASE, 0,
                                                  SCR_BLOCK_BASE, 31));

  ctx.surface.margins[TEXT_ENGINE_TEXT_SURFACE_MARGIN_LEFT] = BOARD_HMARGINS;
  ctx.surface.margins[TEXT_ENGINE_TEXT_SURFACE_MARGIN_TOP] = BOARD_VMARGINS;
  ctx.surface.margins[TEXT_ENGINE_TEXT_SURFACE_MARGIN_RIGHT]
    = SCREEN_WIDTH-BOARD_HMARGINS;
  ctx.surface.margins[TEXT_ENGINE_TEXT_SURFACE_MARGIN_BOTTOM]
    = SCREEN_HEIGHT-BOARD_VMARGINS;
  u8 imap[2] = {1,2};
  ctx.surface.idx_map = imap;
  for (u32 x, y=0; RANK_COUNT>y;++y) {
    for (x=0; FILE_COUNT>x; ++x)
      TextEngine_Putchar(CHESS_GLYPH_EMPTY, &ctx);
    TextEngine_Putchar(ChessBoard_ControlSeq_CRLF, &ctx);
  }
  ctx.glyph_render_cb = Chess_Gfx_Board_RenderCallback;
  ctx.userdata = &boardrender_cb_handle;
  ctx.surface.idx_map = NULL;
  boardrender_cb_handle.mask = 0xFFFFFFFFFFFFFFFFULL;
  Chess_Gfx_Board_Squares_Update(0ULL);
}

void Chess_Gfx_Board_Squares_Update(u64 mask) {
  u64 mask_diff = mask^boardrender_cb_handle.mask;
  boardrender_cb_handle = (Chess_Gfx_BoardRender_Handle_t) {
    .mask = mask,
    .square = 0UL
  };
  while (mask_diff) {
    mask = mask_diff&-mask_diff;
    boardrender_cb_handle.square = __builtin_popcountll(mask-1ULL);
    TextEngine_Putchar(ChessBoard_ControlSeq_UpdateSquare, &ctx);
    mask_diff^=mask;
  }
}


void Chess_Gfx_MasterSetup(
                          const Chess_BoardState_t *init_state,
                          const Chess_Gfx_Colorscheme_t *colorscheme) {
  textctx.current_font = &GBADev_Verdana_Monochrome_Font;
  textctx.predef_string_table = TEXT_PREDEFS;
  textctx.predef_string_table_size = TEXT_PREDEFS_COUNT;

  TextEngine_RenderCallbacks_UseDefault_Tilemap(&textctx,
                                                0,
                                                REG_VALUES(BG_CNT,
                                                  TILE_BLOCK_BASE, 2,
                                                  SCR_BLOCK_BASE, 28));
  TextEngine_StdioPortable_PipeOutstreamToTextCtx(STDOUT_FILENO, &textctx);
  textctx.surface.cur_palbank = TEXT_ENGINE_PALBANK;
  textctx.surface.idx_map = text_ctx_idx_map;
  text_ctx_idx_map[0] = 0;
  text_ctx_idx_map[1] = 15;
  REG_BG1_CNT |= REG_VALUE(BG_CNT, PRIORITY, 1);
  REG_BG2_CNT |= REG_VALUE(BG_CNT, PRIORITY, 2);
  
  // Board colors setup
  PAL16_MEM_BG[LIGHT_SQUARE_PALBANK][1] = colorscheme->light_square;
  
  PAL16_MEM_BG[DARK_SQUARE_PALBANK][1] = colorscheme->dark_square;

  PAL16_MEM_BG[LIGHT_HL_SQUARE_PALBANK][1]
                      = colorscheme->light_square+colorscheme->highlight_color;
  PAL16_MEM_BG[DARK_HL_SQUARE_PALBANK][1]
                      = colorscheme->dark_square+colorscheme->highlight_color;
  
  // Piece colors setup
  PAL16_MEM_OBJ[LIGHT_PIECE_PALBANK][0] = 0;
  PAL16_MEM_OBJ[LIGHT_PIECE_PALBANK][1] = colorscheme->light_piece;

  PAL16_MEM_OBJ[DARK_PIECE_PALBANK][0] = 0;
  PAL16_MEM_OBJ[DARK_PIECE_PALBANK][1] = colorscheme->dark_piece;
  
  PAL16_MEM_OBJ[SEL_OBJ_PALBANK][1] = colorscheme->user_cursor_color;
  // Text Engine colorscheme:
  SetPalbank_Colors(BG,
                    TEXT_ENGINE_PALBANK,
                    colorscheme->text_engine_colors,
                    16);
  Chess_Gfx_Board_Init();
  Fast_Memset32(sprite_map, 0xFFFFFFFFUL, (sizeof(sprite_map))/(sizeof(WORD)));
  assert(Chess_Gfx_Pieces_Init(init_state));
  Chess_Gfx_SelObjs_Init();
  REG_DPY_CNT ^= REG_FLAGS(DPY_CNT, BLANK, OBJ, OBJ_1D);
  REG_BLEND_CNT = REG_FLAGS(BLEND_CNT, LAYER_A_BG0, LAYER_B_BG1)
                    | REG_VALUE(BLEND_CNT, BLEND_MODE, BLEND_MODE_ALPHA);
  REG_BLEND_ALPHA = REG_VALUE(BLEND_ALPHA, LAYER_B_WEIGHT, 4)|REG_VALUE(BLEND_ALPHA, LAYER_A_WEIGHT, 10);
}

void Chess_Gfx_SelObjs_Update(u32 square, BOOL is_dest) {
  u32 sel_idx = 32+(is_dest&1);
  if (!(~square)) {
    objs[32].raw |= OBJ_ATTR_FLAG(REGULAR, DISABLE);
    objs[33].raw |= OBJ_ATTR_FLAG(REGULAR, DISABLE);
    OAM_Copy(&OAM_ATTR[32], (Obj_Attr_t*)&objs[32], 2);
    return;
  }
  objs[sel_idx].raw &= OBJ_ATTR_FLAG_RESET_MASK(REGULAR, DISABLE)
            & OBJ_ATTR_FIELDS_RESET_MASK(REGULAR, X, Y);
  objs[sel_idx].raw |= OBJ_ATTR_VALUES(REGULAR, 
                                       X,
                                       Chess_Board_Square_GetX(square),
                                       Y,
                                       Chess_Board_Square_GetY(square));
  OAM_Copy(&OAM_ATTR[sel_idx], (Obj_Attr_t*)&objs[sel_idx], 1);
}

/*  PAL_MEM_BG[0x00] = 0;
  PAL_MEM_BG[0x01] = colorscheme->light_square;  // = LIGHT_BOARD_TILE_COLOR;
  PAL_MEM_BG[0x02] = colorscheme->light_piece;  // = 0x737C;
  PAL_MEM_BG[0x03] = text_bg;  // = 0x107F;
  // Good FGs: 0x77BD, 0x7BDE, 0x7FFE, 0x62F7, 0x737B, 0x5ED6
  // Good Bgs: 0x10A5, 0x0842
  PAL_MEM_BG[0x04] = text_fg;  // = 0x7FFE;
  PAL_MEM_BG[0x10] = 0;
  PAL_MEM_BG[0x11] = colorscheme->dark_square;  // = DARK_BOARD_TILE_COLOR;
  PAL_MEM_BG[0x12] = colorscheme->light_piece;  // = 0x737C;
  PAL_MEM_BG[0x20] = 0;
  PAL_MEM_BG[0x21] = colorscheme->light_square;  // LIGHT_BOARD_TILE_COLOR;
  PAL_MEM_BG[0x22] = colorscheme->dark_piece;  // = 0x050B;
  PAL_MEM_BG[0x30] = 0;
  PAL_MEM_BG[0x31] = colorscheme->dark_square;  // DARK_BOARD_TILE_COLOR;
  PAL_MEM_BG[0x32] = colorscheme->dark_piece;  // = 0x050B;
*/
