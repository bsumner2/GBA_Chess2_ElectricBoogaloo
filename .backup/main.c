#include <GBAdev_text_engine.h>
#include <GBAdev_memdef.h>
#include <GBAdev_memmap.h>
#include <GBAdev_IRQ.h>
#include <GBAdev_functions.h>
#include <GBAdev_default_fonts_Verdana_Monochrome.h>
#include <stdlib.h>
#include <assert.h>
#include "GBAdev_types.h"
#include "chess_engine_bitboard.h"

#define NUM_BITOP_FUNCS 3
#define TEST_OP_COUNT 32

static u64 rand64(void) {
  u64 r = (u64)(rand())<<32;
  r |= ((u64)rand())<<1;
  r |= (rand()&1)?1ULL:0ULL;
  return r;
}

static u32 (*const callbacks[NUM_BITOP_FUNCS])(u64) = {
  Chess_BitOps_Popcount64,
  Chess_BitOps_CLZ64,
  Chess_BitOps_CTZ64
};

static u32 expected_popcountll(u64 val) { return __builtin_popcountll(val); }
static u32 expected_clzll(u64 val) { return __builtin_clzll(val); }
static u32 expected_ctzll(u64 val) { return __builtin_ctzll(val); }

static u32 (*const expected_value_cbs[NUM_BITOP_FUNCS])(u64) = {
  expected_popcountll,
  expected_clzll,
  expected_ctzll
};

static bool test_op(u64 value, u32 which, u32 **io) {
  u32 output = *io[0] = callbacks[which](value), 
      expected_output = *io[1] = expected_value_cbs[which](value);
  return output==expected_output;
}

static bool Test_Ops(u32 test_no, void *const *return_buffers) {
  u64 input = rand64();
  u32 *io[2];
  bool r = true;
  ((u64*)(return_buffers[1]))[test_no] = input;
  for (u32 i=0; 3>i; ++i) {
    io[0] = &((u32**)(return_buffers[2]))[i][test_no];
    io[1] = &((u32**)(return_buffers[3]))[i][test_no];
    if (test_op(input, i, io)) { ++((u32*)(return_buffers[0]))[i]; }
    else { r = false; }
  }
  return r;
}

/**
 * @param num_passed:u32[NUM_BITOP_FUNCS] output array of number of tests passed for:
 * num_passed[0] = number of Popcount ops successful
 * num_passed[1] = number of Clz ops successful
 * num_passed[2] = number of Ctz ops successful
 * @param inputs:u64*[NUM_BITOP_FUNCS]: inputs of ops
 * @param outputs:u32*[NUM_BITOP_FUNCS]: returned values from ops
 * @param expected_outputs:u32*[NUM_BITOP_FUNCS]: expected values of outputs
 * @param NUM_TESTS:const u32 Number of tests to run with randomly-gen'd inputs
 * */
static void Test_BitOps_Functions(u32 num_passed[NUM_BITOP_FUNCS], 
                                  u64 *inputs,
                                  u32 *outputs[NUM_BITOP_FUNCS],
                                  u32 *expected_outputs[NUM_BITOP_FUNCS],
                                  const u32 NUM_TESTS) {
  void *const bufs[4] = {
    num_passed, inputs, outputs, expected_outputs
  };
  num_passed[0] = 0, num_passed[1] = 0, num_passed[2] = 0;
  for (u32 i=0; NUM_TESTS>i; ++i) {
    Test_Ops(i, bufs);
  }

}

static const char *Cbnames[NUM_BITOP_FUNCS] = {
  "Popcount64",
  "CLZ64",
  "CTZ64"
};

static const u16 pal[16] = {
  0x10A5, 0x10FF, 0x3350, 0x273E, 0x7B4F, 0x665E, 0x6743, 0x6739,
  0x39CE, 0x217F, 0x4F97, 0x4B9B, 0x728C, 0x66BC, 0x7FB3, 0x7FFF,
};
#if 0
int main(void) {
  TextEngine_Ctx_t tctx = {0};
  tctx.predef_string_table = Cbnames;
  tctx.predef_string_table_size = NUM_BITOP_FUNCS;
  tctx.current_font = &GBADev_Verdana_Monochrome_Font;
  TextEngine_RenderCallbacks_UseDefault_Tilemap(&tctx,
                                                2,
                                                REG_VALUES(BG_CNT,
                                                  TILE_BLOCK_BASE, 2,
                                                  SCR_BLOCK_BASE, 28));
  REG_DPY_CNT &= REG_FLAG_RESET_MASK(DPY_CNT, BLANK);
  REG_IME=0;
  REG_IE|=IRQ_FLAG(VBLANK);
  REG_DPY_STAT |= REG_FLAG(DPY_STAT, VBL_IRQ);
  REG_ISR_MAIN = ISR_Handler_Basic;
  REG_IME = 1;
  u8 imap[2] = {0, 15};
  tctx.surface.idx_map = imap;
  Fast_Memcpy32(PAL16_MEM_BG[0], pal, sizeof(pal)/(sizeof(WORD)));
  imap[1]=15;
  u64 cur_test=rand64();
  u32 cur_op=0, expect, outcome;
  u16 kinputs=0;
  do {

    if (kinputs&(KEY_FLAGS(DPAD_HORIZONTAL)))
      cur_test = rand64();
    switch (kinputs&(KEY_FLAGS(DPAD_VERTICAL))) {
    case KEY_FLAG(UP):
      --cur_op;
      if (cur_op&0x80000000UL)
        cur_op = NUM_BITOP_FUNCS-1;
      break;
    case KEY_FLAG(DOWN):
      ++cur_op;
      cur_op %= NUM_BITOP_FUNCS;
      break;
    default:
      break;
    }
    tctx.surface.cursor = (Coord_t){0,0};
    imap[1] = 4;
    TextEngine_Printf(&tctx, "\x1c[$CLR$PSTR#%ld$IMAP.1=15](\x1c[$IMAP.1=6]0x%016llXULL", cur_op, cur_test);
    imap[1]=15;
    switch (cur_op) {
    case 0:
      outcome = Chess_BitOps_Popcount64(cur_test);
      expect = __builtin_popcountll(cur_test);
      break;
    case 1:
      outcome = Chess_BitOps_CLZ64(cur_test);
      expect = __builtin_clzll(cur_test);
      break;
    case 2:
      outcome = Chess_BitOps_CTZ64(cur_test);
      expect = __builtin_ctzll(cur_test);
      break;
    default:
      assert(0);
    }
    TextEngine_Printf(&tctx, "):\n\tExpected: \x1c[$IMAP.1=6]%ld", expect);
    imap[1]=15;
    TextEngine_Printf(&tctx, "\n\tReceived: \x1c[$IMAP.1=6]%ld", outcome);
    do SUPERVISOR_CALL(0x05); while (kinputs = KEY_FLAGS(DPAD)&~REG_KEY_STAT, !kinputs);
    do SUPERVISOR_CALL(0x05); while (!(kinputs&REG_KEY_STAT));
  } while (1);
}
#elif 1
int main(void) {
  TextEngine_Ctx_t tctx = {0};
  tctx.predef_string_table = Cbnames;
  tctx.predef_string_table_size = NUM_BITOP_FUNCS;
  tctx.current_font = &GBADev_Verdana_Monochrome_Font;
  TextEngine_RenderCallbacks_UseDefault_Tilemap(&tctx,
                                                2,
                                                REG_VALUES(BG_CNT,
                                                  TILE_BLOCK_BASE, 2,
                                                  SCR_BLOCK_BASE, 28));
  REG_DPY_CNT &= REG_FLAG_RESET_MASK(DPY_CNT, BLANK);
  u32 *passed = malloc(sizeof(u32)*NUM_BITOP_FUNCS),
      **outputs = malloc(sizeof(u32*)*NUM_BITOP_FUNCS),
      **expecteds = malloc(sizeof(u32*)*NUM_BITOP_FUNCS);
  assert(NULL!=passed && NULL!=outputs && NULL!=expecteds);
  u64 *inputs = malloc(sizeof(u64)*TEST_OP_COUNT);
  {
    void *cur_buf;
    for (u32 i=0; NUM_BITOP_FUNCS>i; ++i) {
      cur_buf = outputs[i] = malloc(sizeof(u32)*TEST_OP_COUNT);
      assert(NULL!=cur_buf);
      cur_buf = expecteds[i] = malloc(sizeof(u32)*TEST_OP_COUNT);
      assert(NULL!=cur_buf);
    }
    cur_buf = NULL;
  }
  Test_BitOps_Functions(passed, inputs, outputs, expecteds, TEST_OP_COUNT);
  REG_IME=0;
  REG_IE|=IRQ_FLAG(VBLANK);
  REG_DPY_STAT |= REG_FLAG(DPY_STAT, VBL_IRQ);
  REG_ISR_MAIN = ISR_Handler_Basic;
  REG_IME = 1;
  u16 kinputs;
  u8 imap[2] = {0, 15};
  tctx.surface.idx_map = imap;
  Fast_Memcpy32(PAL16_MEM_BG[0], pal, sizeof(pal)/(sizeof(WORD)));
  TextEngine_Printf(&tctx, "Tests Passed: \x1c[$IMAP.1=6]%ld \x1c[$IMAP.1=15]/ \x1c[$IMAP.1=6]%d", passed[0]+passed[1]+passed[2], TEST_OP_COUNT*3);
  imap[1]=15;
  tctx.surface.margins[TEXT_ENGINE_TEXT_SURFACE_MARGIN_TOP] = 32;
  tctx.surface.margins[TEXT_ENGINE_TEXT_SURFACE_MARGIN_LEFT] = 8;
  u32 cur_op = 0, cur_test = 0;
  tctx.surface.cursor = (Coord_t){0,0};
  TextEngine_Puts("Press DPad Key to scroll test results!", &tctx);
  do {
    do SUPERVISOR_CALL(0x05); while (kinputs = KEY_FLAGS(DPAD)&~REG_KEY_STAT, !kinputs);
    do SUPERVISOR_CALL(0x05); while (!(kinputs&REG_KEY_STAT));
    switch (kinputs&(KEY_FLAGS(DPAD_HORIZONTAL))) {
    case KEY_FLAG(LEFT):
      --cur_test;
      break;
    case KEY_FLAG(RIGHT):
      ++cur_test;
      break;
    default:
      break;
    }
    cur_test %= TEST_OP_COUNT;
    switch (kinputs&(KEY_FLAGS(DPAD_VERTICAL))) {
    case KEY_FLAG(UP):
      --cur_op;
      if (cur_op&0x80000000UL)
        cur_op = NUM_BITOP_FUNCS-1;
      break;
    case KEY_FLAG(DOWN):
      ++cur_op;
      cur_op %= NUM_BITOP_FUNCS;
      break;
    default:
      break;
    }
    tctx.surface.cursor = (Coord_t){0,0};
    imap[1] = 4;
    TextEngine_Printf(&tctx, "\x1c[$CLR$PSTR#%ld$IMAP.1=15](\x1c[$IMAP.1=6]0x%016llXULL", cur_op, inputs[cur_test]);
    imap[1]=15;
    TextEngine_Printf(&tctx, "):\n\tExpected: \x1c[$IMAP.1=6]%ld", expecteds[cur_op][cur_test]);
    imap[1]=15;
    TextEngine_Printf(&tctx, "\n\tReceived: \x1c[$IMAP.1=6]%ld", outputs[cur_op][cur_test]);
  } while (1);

}

#elif 0
#include <assert.h>
#include <stddef.h>
#include <GBAdev_types.h>
#include <GBAdev_memmap.h>
#include <GBAdev_memdef.h>
#include <GBAdev_text_engine.h>
#include <GBAdev_functions.h>
#include <GBAdev_IRQ.h>
#include <stdlib.h>
#include <sys/cdefs.h>
#include "chess_engine_predefs.h"
#include "chess_engine_magic_bitboard_slidetables.h"

typedef struct s_chess_coord {
  u8 rank:4,file:4;
} Chess_Coordinate_t;
#define DARK_BOARD_TILE_COLOR   0x4655
#define LIGHT_BOARD_TILE_COLOR  0x5B3D




/*
void Chess_BoardRender_Update(u64 cur_state, u64 prev_state) {
  u64 diff = prev_state^cur_state;
  for (u32 file, rank, i=63; 0xFFFFFFFF!=i; --i) {
    if (!(diff&(1ULL<<i)))
      continue;
    file = i&7;
    rank = i>>3;
    ctx.surface.cur_palbank = (rank^file)&1;
    ctx.surface.cursor = (Coord_t) {
      .x = file*ChessSprites_Glyph_Width,
      .y = 112-rank*ChessSprites_Glyph_Height
    };
    assert(0==(ctx.surface.cursor.x&15));
    assert(0==(ctx.surface.cursor.y&15));
    if (cur_state&(1ULL<<i)) {
      TextEngine_Putchar(cur_sprite, &ctx);
    } else {
      TextEngine_Putchar(EMPTY, &ctx);
    }
  }
}
*/


u64 OccupancyMask_Construct_Rook(u32 square, u32 blocker_bits) {
  u64 occupancy_mask =
    NORTH_BLOCKER_CANDIDATES_MASK(square) |
    SOUTH_BLOCKER_CANDIDATES_MASK(square) |
    EAST_BLOCKER_CANDIDATES_MASK(square)  |
    WEST_BLOCKER_CANDIDATES_MASK(square), cur = 1;
  blocker_bits&=(1UL<<__builtin_popcountll(occupancy_mask))-1;
  while (!(cur&occupancy_mask)) cur<<=1;
  for (u32 b = blocker_bits&1; blocker_bits; blocker_bits>>=1, b=1&blocker_bits) {
    if (b) {
      do cur<<=1; while (!(cur&occupancy_mask) && cur <= occupancy_mask);
      continue;
    }
    assert(cur&occupancy_mask);
    occupancy_mask^=cur;
    do cur<<=1; while (!(cur&occupancy_mask) && cur <= occupancy_mask);
  }
  occupancy_mask&=cur-1;
  return occupancy_mask;
}

u64 SlideMask_Construct_Rook(u32 square, u32 blocker_bits) {
  u64 occupancy_mask = OccupancyMask_Construct_Rook(square, blocker_bits),
      factor = Magic_Rook_SlideTable_HashFactors[square], idx, ret;
  u32 shamt = Magic_Rook_SlideTable_HashShamts[square];
  idx = (u64)(occupancy_mask*factor)>>shamt;
  ret = Magic_Rook_SlideTables[square][idx];
  return ret;
}

u64 OccupancyMask_Construct_Bishop(u32 square, u32 blocker_bits) {
  u64 occupancy_mask =
    NORTHWEST_BLOCKER_CANDIDATES_MASK(square) |
    SOUTHEAST_BLOCKER_CANDIDATES_MASK(square) |
    NORTHEAST_BLOCKER_CANDIDATES_MASK(square)  |
    SOUTHWEST_BLOCKER_CANDIDATES_MASK(square), cur = 1;
  blocker_bits&=(1ULL<<__builtin_popcountll(occupancy_mask))-1;
  while (!(cur&occupancy_mask)) cur<<=1;
  for (u32 b = blocker_bits&1; blocker_bits; blocker_bits>>=1, b=1&blocker_bits) {
    if (b) {
      do cur<<=1; while (!(cur&occupancy_mask) && cur <= occupancy_mask);
      continue;
    }
    assert(cur&occupancy_mask);
    occupancy_mask^=cur;
    do cur<<=1; while (!(cur&occupancy_mask) && cur <= occupancy_mask);
  }
  occupancy_mask&=cur-1;
  return occupancy_mask;
}

u64 SlideMask_Construct_Bishop(u32 square, u32 blocker_bits) {
  u64 occupancy_mask = OccupancyMask_Construct_Bishop(square, blocker_bits),
      factor = Magic_Bishop_SlideTable_HashFactors[square], ret,
      idx;
  u32 shamt = Magic_Bishop_SlideTable_HashShamts[square];
  idx = (u64)(occupancy_mask*factor)>>shamt;
  ret = Magic_Bishop_SlideTables[square][idx];
  return ret;
}


u64 SlideMask_Construct(u32 square, u32 blocker_bit_comp) {
  return SlideMask_Construct_Bishop(square, blocker_bit_comp);
}
u64 OccupancyMask_Construct(u32 square, u32 blocker_bit_comp) {
  return OccupancyMask_Construct_Bishop(square, blocker_bit_comp);
}

#if 0
u64 Rook_Blocker_Masks(u32 square, u32 occupancy_bits) {
  return NORTH_BLOCKER_CANDIDATES_MASK(square)
    |SOUTH_BLOCKER_CANDIDATES_MASK(square)
    |EAST_BLOCKER_CANDIDATES_MASK(square)
    |WEST_BLOCKER_CANDIDATES_MASK(square);

}
u64 Bishop_Blocker_Masks(u32 square) {
  return NORTHEAST_BLOCKER_CANDIDATES_MASK(square)
    |NORTHWEST_BLOCKER_CANDIDATES_MASK(square)
    |SOUTHEAST_BLOCKER_CANDIDATES_MASK(square)
    |SOUTHWEST_BLOCKER_CANDIDATES_MASK(square);
}

u64 Queen_Blocker_Masks(u32 square) {
  return NORTH_BLOCKER_CANDIDATES_MASK(square)
    |SOUTH_BLOCKER_CANDIDATES_MASK(square)
    |EAST_BLOCKER_CANDIDATES_MASK(square)
    |WEST_BLOCKER_CANDIDATES_MASK(square)
    |NORTHEAST_BLOCKER_CANDIDATES_MASK(square)
    |NORTHWEST_BLOCKER_CANDIDATES_MASK(square)
    |SOUTHEAST_BLOCKER_CANDIDATES_MASK(square)
    |SOUTHWEST_BLOCKER_CANDIDATES_MASK(square);
}

typedef u64 (*MaskGen_cb)(u32 square, u32 occupancy_bits);

static const MaskGen_cb CBS[] = {
  Rook_Slide_Masks, Bishop_Blocker_Masks, Queen_Blocker_Masks
};

static const char *CBNAMES[] = {
  "Rook_Blocker_Masks", "Bishop_Blocker_Masks", "Queen_Blocker_Masks"
};

static const Chess_Piece_GlyphCodePoint_t CB_GLYPHS[] = {
  ROOK, BISHOP, QUEEN
};

static const size_t CB_COUNT = (sizeof(CBS) / sizeof(MaskGen_cb)),
                    CBNAMES_COUNT = (sizeof(CBNAMES) / sizeof(char*));
#endif


int main(void) {

#if 0
  assert(CB_COUNT==CBNAMES_COUNT);
#endif
  REG_DPY_CNT = 0;



  REG_IME=0;
  REG_IE|=IRQ_FLAG(VBLANK);
  REG_DPY_STAT |= REG_FLAG(DPY_STAT, VBL_IRQ);
  REG_ISR_MAIN = ISR_Handler_Basic;
  REG_IME = 1;
#if 0
#define NEWSTATE(idx) CBS[idx>>6](idx&63)
#define CBFUNC_NAME(idx) CBNAMES[cur_idx>>6]
#define SQUARE_IDX(idx) (idx&63)
#define SQUARE_FILE(idx) (idx&7)
#define SQUARE_RANK(idx) (7&(idx>>3))
  u64 state, newstate;
  u32 cur_idx = 0;
  state = NEWSTATE(0);
  cur_sprite = CB_GLYPHS[0];
  Chess_BoardRender_Init(state);
  TextEngine_Printf(&textctx,
                    "Displaying: %s(%c%c)",
                    CBFUNC_NAME(cur_idx),
                    'A'+(char)SQUARE_FILE(cur_idx),
                    '1'+(char)SQUARE_RANK(cur_idx));
  textctx.surface.cursor = (Coord_t){0,0};
  do {
    do SUPERVISOR_CALL(0x05); while (KEY_FLAGS(START)&REG_KEY_STAT);
    while (!(REG_KEY_STAT&KEY_START)) SUPERVISOR_CALL(0x05);
    ++cur_idx;
    cur_idx%=64*CB_COUNT;
    newstate = NEWSTATE(cur_idx);
    if ((cur_idx&63)==0)
      TextEngine_Puts("\x1c[$CLR]", &textctx);
    TextEngine_Printf(&textctx,
                      "Displaying: %s(%c%c)",
                      CBFUNC_NAME(cur_idx),
                      'A'+(char)SQUARE_FILE(cur_idx),
                      '1'+(char)SQUARE_RANK(cur_idx));
    textctx.surface.cursor = (Coord_t){0,0};
    newstate = cur_cb(square, occ_mask);
    Chess_BoardRender_Update(newstate, state);
    state = newstate;
  } while (1);
#elif 0
  cur_sprite = BISHOP;
  u64 state, newstate;
  u32 square=0, occ_mask = 0; 
  u16 pressed;
  u64 (*cur_cb)(u32,u32) = OccupancyMask_Construct;

  TextEngine_Printf(&textctx, "Displaying: Occupancy Mask Bishop(%c%c)", 'A'+(int)(square&7), '1'+(int)(square>>3));

  textctx.surface.cursor = (Coord_t){0,0};
  state = cur_cb(square, occ_mask);
  Chess_BoardRender_Init(state);
  do {
    do SUPERVISOR_CALL(0x05); while (pressed = KEY_FLAGS(START,SEL,A)&~REG_KEY_STAT, KEY_A!=pressed && KEY_START!=pressed && KEY_SEL!=pressed);
    while (!(REG_KEY_STAT&pressed)) SUPERVISOR_CALL(0x05);
    switch (pressed) {
      case KEY_A:
        if (OccupancyMask_Construct==cur_cb) {
          cur_cb = SlideMask_Construct;
          TextEngine_Printf(&textctx, "Displaying:\t\t\t   Slide Mask Bishop(%c%c)", 'A'+(int)(square&7), '1'+(int)(square>>3));
        } else {
          cur_cb = OccupancyMask_Construct;
          TextEngine_Printf(&textctx, "Displaying: Occupancy Mask Bishop(%c%c)", 'A'+(int)(square&7), '1'+(int)(square>>3));
        }

        textctx.surface.cursor = (Coord_t){0,0};
        break;
      case KEY_START:
        ++square;
        square&=63;
        break;
      case KEY_SEL:
        occ_mask = rand();
        break;
    }
    newstate = cur_cb(square, occ_mask);
    Chess_BoardRender_Update(newstate, state);
    state = newstate;
  } while (1);
#else
  cur_sprite = BISHOP;
  u64 state, newstate;
  u32 square=A1;
  u16 pressed;
  state = Chess_Bitboard_Masks_King_Attacks[square];
  Chess_BoardRender_Init(state);
  
  do {
    do SUPERVISOR_CALL(0x05); while (pressed=KEY_FLAGS(DPAD)&~REG_KEY_STAT, 1!=__builtin_popcount(pressed));
    while (pressed&REG_KEY_STAT) SUPERVISOR_CALL(0x05);
    switch (pressed) {
    case KEY_UP:
      square+=8;
      break;
    case KEY_DOWN:
      square-=8;
      break;
    case KEY_LEFT:
      square-=1;
      break;
    case KEY_RIGHT:
      square+=1;
      break;
    default:
      assert(0);
    }
    square&=63;
    newstate = Chess_Bitboard_Masks_King_Attacks[square];
    Chess_BoardRender_Update(newstate, state);
    state = newstate;
  } while (1);

#endif

  return 0;
}
#endif
