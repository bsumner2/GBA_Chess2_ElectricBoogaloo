#include <GBAdev_OAM.h>
#include <GBAdev_memdef.h>
#include <GBAdev_memmap.h>
#include <GBAdev_types.h>
#include <stdlib.h>
#include <GBAdev_functions.h>
#include "chess_graphics.h"
#include "chess_engine_predefs.h"
#include "chess_engine_testing.h"
#include "chess_engine_types.h"
#include "chess_graphics_board_and_pieces.h"

typedef struct s_chess_graphics_piecerender_sprite {
  u8 oam_idx;
  i8 piece_data;
} Chess_Gfx_PieceRender_Sprite_t;

extern IWRAM_BSS Obj_Attr_u objs[36];
extern EWRAM_BSS Obj_Attr_u *captureds[2][16];
extern u32 IWRAM_BSS captured_count_white, captured_count_black;

extern EWRAM_BSS Chess_Gfx_PieceRender_Sprite_t sprite_map[64];
extern EWRAM_BSS Chess_Gfx_BoardRender_Handle_t boardrender_cb_handle;

extern const u32 TEXT_PREDEFS_COUNT;
extern IWRAM_BSS TextEngine_Ctx_t ctx, textctx;
extern IWRAM_BSS u8 text_ctx_idx_map[2];

INLINE u32 AbsI(i32 x) {
  return x&0x80000000UL ? -x : x;
}

static IWRAM_CODE void Chess_Gfx_AnimateKnightMove(u32 move) {
  
  static const Fixed24_8_t LONG_DELTACOORD_KONST=4<<8;

  Fixed24_8_t long_off = Chess_Move_Get_Field(ORIGIN, move), short_off;
  const u32 spr_idx = sprite_map[long_off].oam_idx;
  Obj_Attr_u *const knight = 
    &objs[spr_idx];
  short_off = (long_off<<1)&0x70;
  long_off = (long_off<<4)&0x70;
  long_off += BOARD_HMARGINS;
  short_off += BOARD_VMARGINS;
  const u32 XORIGIN = long_off, YORIGIN=short_off;
  long_off = Chess_Move_Get_Field(DEST, move);
  short_off = (long_off<<1)&0x70;
  long_off = (long_off<<4)&0x70;
  const u32 XDEST=long_off, YDEST=short_off;
  i32 xoff, yoff;

  const BOOL move_wide = AbsI(XDEST-XORIGIN) > AbsI(YDEST-YORIGIN),
        horizontal_mvmt_positive = XDEST>XORIGIN,
        vertical_mvmt_positive = YDEST>YORIGIN;
  for (long_off=short_off=0; 4096>short_off; short_off+=256) {
    // knight follows parabola long_off = (32*short_off - short_off^2)/8, so
    // d/d(short_off)[long_off] = 32/8 - 2*short_off/8 = 4-short_off/4
    // long_off += 4-short_off/4, and since short_off is fixed24_8, short_off/4
    // is basically (short_off*(1<<8>>2))>>8 = short_off<<8>>2>>8 = short_off>>2
    //
    long_off 
      +=  (Fixed24_8_t)(LONG_DELTACOORD_KONST-(short_off>>2));
    if (move_wide) {
      xoff = long_off>>8;
      yoff = short_off>>8;
    } else {
      xoff = short_off>>8;
      yoff = long_off>>8;
    }
    if (!vertical_mvmt_positive)
      yoff = -yoff;
    if (!horizontal_mvmt_positive)
      xoff = -xoff;
    knight->attrs.attr0.regular.y =YORIGIN+yoff;
    knight->attrs.attr1.regular.x = XORIGIN+xoff;
    OAM_Copy(&OAM_ATTR[spr_idx], (Obj_Attr_t*)knight, 1UL);
    SUPERVISOR_CALL(0x05);
  }
  // Due to iffiness of non-whole number maths, snap knight position to expected
  // placement, jic. Since konstant and koefficient values of delta(long_coord)
  // are all powers of 2, the loop's math ops should theoretically yield a
  // perfect landing of knight sprite's position on (XDEST, YDEST), but just in 
  // case let's force it
  knight->attrs.attr0.regular.y = YDEST;
  knight->attrs.attr1.regular.x = XDEST;
  OAM_Copy(&OAM_ATTR[spr_idx], (Obj_Attr_t*)knight, 1UL);
  sprite_map[Chess_Move_Get_Field(ORIGIN, move)] =
    ((Chess_Gfx_PieceRender_Sprite_t) {CHESS_PIECE_TYPE_EMPTY_U, CHESS_PIECE_TYPE_EMPTY_U});
  sprite_map[Chess_Move_Get_Field(DEST, move)] =
    ((Chess_Gfx_PieceRender_Sprite_t) {
      .piece_data = Chess_Move_Get_Field(ATTACKER, move),
      .oam_idx = spr_idx
     });
}

static IWRAM_CODE void Chess_Gfx_AnimateQueenSideCastleMove(u32 rank) {
  Chess_Gfx_PieceRender_Sprite_t (*spr_table)[8] =
    (Chess_Gfx_PieceRender_Sprite_t(*)[8])sprite_map;
  u32 rook_oam_idx = spr_table[rank][A1].oam_idx, 
      king_oam_idx = spr_table[rank][E1].oam_idx;
  Chess_Engine_Assert(CHESS_PIECE_TYPE_ROOK==(spr_table[rank][A1].piece_data&CHESS_PIECE_TYPE_MASK));
  Chess_Engine_Assert(CHESS_PIECE_TYPE_KING==(spr_table[rank][E1].piece_data&CHESS_PIECE_TYPE_MASK));
  Obj_Attr_t *rook=&objs[rook_oam_idx].attrs, *king = &objs[king_oam_idx].attrs;
  for (u32 i=0; ChessSprites_Glyph_Dims>i; ++i) {
    rook->attr1.regular.x += 3;
    king->attr1.regular.x -= 2;
    OAM_Copy(&OAM_ATTR[rook_oam_idx], (Obj_Attr_t*)rook, 1);
    OAM_Copy(&OAM_ATTR[king_oam_idx], (Obj_Attr_t*)king, 1);
    SUPERVISOR_CALL(0x05);
  }

  spr_table[rank][C1] = spr_table[rank][E1];
  spr_table[rank][E1] =
    (Chess_Gfx_PieceRender_Sprite_t) { CHESS_PIECE_TYPE_EMPTY_U, CHESS_PIECE_TYPE_EMPTY_U };

  spr_table[rank][D1] = spr_table[rank][A1];
  spr_table[rank][A1] =
    (Chess_Gfx_PieceRender_Sprite_t) { CHESS_PIECE_TYPE_EMPTY_U, CHESS_PIECE_TYPE_EMPTY_U };


}

static IWRAM_CODE void Chess_Gfx_AnimateKingSideCastleMove(u32 rank) {
  Chess_Gfx_PieceRender_Sprite_t (*spr_table)[8] =
    (Chess_Gfx_PieceRender_Sprite_t(*)[8])sprite_map;
  u32 rook_oam_idx = spr_table[rank][H1].oam_idx, 
      king_oam_idx = spr_table[rank][E1].oam_idx;
  Chess_Engine_Assert(CHESS_PIECE_TYPE_ROOK==(spr_table[rank][H1].piece_data&CHESS_PIECE_TYPE_MASK));
  Chess_Engine_Assert(CHESS_PIECE_TYPE_KING==(spr_table[rank][E1].piece_data&CHESS_PIECE_TYPE_MASK));
  Obj_Attr_t *rook=&objs[rook_oam_idx].attrs, *king = &objs[king_oam_idx].attrs;
  for (u32 i=0; ChessSprites_Glyph_Dims>i; ++i) {
    rook->attr1.regular.x -= 2;
    king->attr1.regular.x += 2;
    OAM_Copy(&OAM_ATTR[rook_oam_idx], (Obj_Attr_t*)rook, 1);
    OAM_Copy(&OAM_ATTR[king_oam_idx], (Obj_Attr_t*)king, 1);
    SUPERVISOR_CALL(0x05);
  }

  spr_table[rank][G1] = spr_table[rank][E1];
  spr_table[rank][E1] =
    (Chess_Gfx_PieceRender_Sprite_t) { CHESS_PIECE_TYPE_EMPTY_U, CHESS_PIECE_TYPE_EMPTY_U };

  spr_table[rank][F1] = spr_table[rank][H1];
  spr_table[rank][H1] =
    (Chess_Gfx_PieceRender_Sprite_t) { CHESS_PIECE_TYPE_EMPTY_U, CHESS_PIECE_TYPE_EMPTY_U };
}

static IWRAM_CODE void Chess_Gfx_AnimateLinearMove(Chess_Move_t move) {
  const u32 ORIGIN = Chess_Move_Get_Field(ORIGIN, move), 
      DEST = Chess_Move_Get_Field(DEST, move);
  Chess_Gfx_PieceRender_Sprite_t piece = sprite_map[ORIGIN];
  Chess_Engine_Assert(piece.piece_data==Chess_Move_Get_Field(ATTACKER, move));
  u32 piece_oidx = piece.oam_idx;
  Obj_Attr_t *piece_attr = &objs[piece_oidx].attrs;
  i32 delta_x = (DEST&7) - (ORIGIN&7),
      delta_y = (DEST>>3) - (ORIGIN>>3);
  delta_x/=ChessSprites_Glyph_Dims;
  delta_y/=ChessSprites_Glyph_Dims;
  for (u32 i=0; ChessSprites_Glyph_Dims > i; ++i) {
    piece_attr->attr0.regular.y+=delta_y;
    piece_attr->attr1.regular.x+=delta_x;
    OAM_Copy(&OAM_ATTR[piece_oidx], piece_attr, 1);
  }
  sprite_map[DEST] = piece;
  sprite_map[ORIGIN] = (Chess_Gfx_PieceRender_Sprite_t){CHESS_PIECE_TYPE_EMPTY_U, CHESS_PIECE_TYPE_EMPTY_U};
}

static IWRAM_CODE int Chess_Gfx_CapturedSpritesSort(const void *a,
                                                    const void *b) {

  extern u32 Chess_Piece_Importance_Map[16];
  u32 a_prio = Chess_Piece_Importance_Map[(*(const Obj_Attr_t**)a)->attr2.sprite_idx>>2],
      b_prio = Chess_Piece_Importance_Map[(*(const Obj_Attr_t**)b)->attr2.sprite_idx>>2];
  return (i32)a_prio-b_prio;

}

static IWRAM_CODE void Chess_Gfx_UpdateCaptures(u32 cap_piece) {
  Chess_Gfx_PieceRender_Sprite_t spr = sprite_map[cap_piece];
  Chess_Engine_Assert(spr.piece_data!=CHESS_PIECE_TYPE_EMPTY);
  Obj_Attr_t **caps;
  u32 team = spr.piece_data&CHESS_PIECE_TYPE_BLACK_FLAGBIT?1:0,
      capcount = team?captured_count_black++:captured_count_white++;
  caps = (Obj_Attr_t**)captureds[team];
  caps[capcount++] = &objs[spr.oam_idx].attrs;
  qsort(caps, capcount, sizeof(void*), Chess_Gfx_CapturedSpritesSort);
  sprite_map[cap_piece] = (Chess_Gfx_PieceRender_Sprite_t){CHESS_PIECE_TYPE_EMPTY_U, CHESS_PIECE_TYPE_EMPTY_U};
  if (capcount < (SCREEN_HEIGHT/ChessSprites_Glyph_Dims)) {
    u32 x_ofs = (BOARD_HMARGINS-ChessSprites_Glyph_Dims)/2,
        y_ofs = team ? SCREEN_HEIGHT-ChessSprites_Glyph_Dims : 0;
    i32 dy = team ? -ChessSprites_Glyph_Dims:ChessSprites_Glyph_Dims;
    if (team) {
      x_ofs += ChessSprites_Glyph_Dims*RANK_COUNT;
    }
    for (u32 i=0; capcount>i; ++i, y_ofs+=dy) {
      caps[i]->attr1.regular.x = x_ofs;
      caps[i]->attr0.regular.y = y_ofs;
      OAM_Copy(&OAM_ATTR[((UIPTR_T)caps[i] - (UIPTR_T)&objs[0])/sizeof(Obj_Attr_u)], (Obj_Attr_t*)caps[i], 1);
    }
    return;
  }
  const u32 Y_OFS_ORIGIN = team ? SCREEN_HEIGHT-ChessSprites_Glyph_Dims : 0;
  u32 x_ofs = (BOARD_HMARGINS/2)-ChessSprites_Glyph_Dims,
      y_ofs = Y_OFS_ORIGIN;
  i32 dy = team ? -ChessSprites_Glyph_Dims:ChessSprites_Glyph_Dims,
      dx = team ? -ChessSprites_Glyph_Dims:ChessSprites_Glyph_Dims;
  if (team) {
    x_ofs += ChessSprites_Glyph_Dims*RANK_COUNT + (ChessSprites_Glyph_Dims<<1);
  }
  for (u32 i=0; capcount>i; ++i) {
    caps[i]->attr1.regular.x = x_ofs;
    caps[i]->attr0.regular.y = y_ofs;
    OAM_Copy(&OAM_ATTR[((UIPTR_T)caps[i] - (UIPTR_T)&objs[0])/sizeof(Obj_Attr_u)], (Obj_Attr_t*)caps[i], 1);
    if (9==i) {
      y_ofs = Y_OFS_ORIGIN;
      x_ofs += dx;
    } else {
      y_ofs += dy;
    }
  }
}

IWRAM_CODE void Chess_Gfx_AnimateMove(Chess_Move_t move) {
  u32 flags = Chess_Move_Get_Field(FLAGS, move);
  if (flags&MOVE_FLAG_CASTLING) {
    // This is weird, and -pedantic cflag will yield a warning for this, but
    // maybe making function return another void function will force a tail call
    // optimization
    switch ((enum e_bitboard_square_shamt)(Chess_Move_Get_Field(DEST, move)&7)) {
    case C1:
      Chess_Gfx_AnimateQueenSideCastleMove(0);
      return;
    case G1:
      Chess_Gfx_AnimateKingSideCastleMove(0);
      return;
    case C8:
      Chess_Gfx_AnimateQueenSideCastleMove(7);
      return;
    case G8:
      Chess_Gfx_AnimateKingSideCastleMove(7);
      return;
    default:
      Chess_Engine_Ensuref(0, "Invalid state");
    }
  } else if ((Chess_Move_Get_Field(ATTACKER, move)&CHESS_PIECE_TYPE_MASK)
      ==CHESS_PIECE_TYPE_KNIGHT) {
    Chess_Gfx_AnimateKnightMove(move);
  } else {
    Chess_Gfx_AnimateLinearMove(move);
  }

  if (flags&MOVE_FLAG_CAPTURE) {
    if (flags&MOVE_FLAG_EN_PASSENT) {
      Chess_Gfx_UpdateCaptures((Chess_Move_Get_Field(ORIGIN, move)&0x38)
                                |(7&Chess_Move_Get_Field(DEST, move)));
    } else {
      Chess_Gfx_UpdateCaptures(Chess_Move_Get_Field(DEST, move));
    }
  }


  if (0==(flags&MOVE_FLAG_PROMO_MASK)) return;

  Chess_Piece_Type_e pt = Chess_Move_Get_Field(ATTACKER, move);
  Chess_Engine_Assert((CHESS_PIECE_TYPE_MASK&pt)==CHESS_PIECE_TYPE_PAWN);
  switch ((Chess_Move_Flag_e)(flags&MOVE_FLAG_PROMO_MASK)) {
  case MOVE_FLAG_PROMO_QUEEN:
    pt|=CHESS_PIECE_TYPE_QUEEN;
    break; 
  case MOVE_FLAG_PROMO_ROOK:
    pt|=CHESS_PIECE_TYPE_ROOK;
    break;
  case MOVE_FLAG_PROMO_BISHOP:
    pt|=CHESS_PIECE_TYPE_BISHOP;
    break;
  case MOVE_FLAG_PROMO_KNIGHT:
    pt|=CHESS_PIECE_TYPE_KNIGHT;
    break; 
  default:
    Chess_Engine_Ensuref(0, "Default switch case is a failure case.");
    break;
  }
  u32 dest = Chess_Move_Get_Field(DEST, move),
      oam_idx;
  sprite_map[dest].piece_data = pt;
  oam_idx = sprite_map[dest].oam_idx;
  objs[oam_idx].attrs.attr2.sprite_idx = (pt<<2)&0x1C;
  OAM_Copy(&OAM_ATTR[oam_idx], (Obj_Attr_t*)&objs[oam_idx], 1);
}
