#include "chess_engine_init_state_predef.h"
#include "chess_frontend_functions.h"
#include "chess_graphics.h"
#include "chess_engine_types.h"
#include "chess_game_key_input.h"
#include "chess_engine_EWRAM_stack.h"
#include "chess_engine_testing.h"
#include "chess_ai.h"
#include <GBAdev.h>
#include <GBAdev_IRQ.h>

#define DARK_BOARD_TILE_COLOR       0x4655
#define LIGHT_BOARD_TILE_COLOR      0x5B3D

#define LIGHT_BOARD_PIECE_COLOR     0x737C
#define DARK_BOARD_PIECE_COLOR      0x050B

#define HIGHLIGHTED_BOARD_TILE_COLOR 0x7EE7

#define TEXT_ENGINE_COLOR_PALETTE_CANDIDATE0  \
  {  \
    /* Background Colours */  \
    [0]=0x10A5, [1]=0x0842,  \
    /* Foreground Colours */  \
    [8]=0x77BD, [9]=0x7BDE, [10]=0x7FFE, [11]=0x62F7, [12]=0x737B,  \
    [13]=0x5ED6  \
  }

#define TEXT_ENGINE_COLOR_PALETTE_CANDIDATE1  \
  {  \
    0x10A5, 0x10FF, 0x3350, 0x273E, 0x7B4F, 0x665E, 0x6743, 0x6739,  \
    0x39CE, 0x217F, 0x4F97, 0x4B9B, 0x728C, 0x66BC, 0x7FB3, 0x7FFF,  \
  }

static const Chess_Gfx_Colorscheme_t CHESS_GAME_COLORSCHEME= {
  .light_square = LIGHT_BOARD_TILE_COLOR,
  .dark_square = DARK_BOARD_TILE_COLOR,
  .light_piece = LIGHT_BOARD_PIECE_COLOR,
  .dark_piece = DARK_BOARD_PIECE_COLOR,
  .highlight_color = 0x7F51,
  .user_cursor_color = 0xFDA5,
  .text_engine_colors = TEXT_ENGINE_COLOR_PALETTE_CANDIDATE1
};

/*  PAL_MEM_BG[0x00] = 0;
  PAL_MEM_BG[0x01] = colorscheme->light_square;  // = LIGHT_BOARD_TILE_COLOR;
  PAL_MEM_BG[0x02] = colorscheme->light_piece;  // = 0x737C;
  PAL_MEM_BG[0x03] = text_bg;  // = 0x107F;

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

static IWRAM_BSS Chess_BoardState_t chess_game_ctx;
int main(void) {
  Chess_Engine_Assert(
      Chess_Engine_Initialize_EWRAM_StackRegion(EWRAM_STACK_BUFFER_SIZE));
  REG_IME = 0;
  REG_IE |= IRQ_FLAG(VBLANK);
  REG_DPY_STAT |= REG_FLAG(DPY_STAT, VBL_IRQ);
  REG_ISR_MAIN = ISR_Handler_Switchboard;
  REG_IME = 1;
  Chess_Engine_SetupKeySync(KEY_FLAGS(DPAD, AB, STARTSEL));
  chess_game_ctx = Chess_Board_Init_State;

  Chess_Gfx_MasterSetup(&chess_game_ctx, &CHESS_GAME_COLORSCHEME);
  Chess_Move_t move = Chess_Engine_PromptUserForMove(&chess_game_ctx);
  //Chess_Move_t move  = Chess_AI_Search(&chess_game_ctx, 0);
  Chess_Engine_Ensuref(0, "Move: %s\x1b[34m->\x1b[0m%s\n"
      "Moving Piece: \x1b[35m%s\x1b[0m\t"
      "Captured Piece: \x1b[36m%s\x1b[0m\n"
      "Flags: 0x%02lX : %s\n",
      Chess_Square_ToStr(Chess_Move_Get_Field(ORIGIN, move), NULL, 0),
      Chess_Square_ToStr(Chess_Move_Get_Field(DEST, move), NULL, 0),
      Chess_Piece_ToStr(Chess_Move_Get_Field(ATTACKER, move)),
      Chess_Piece_ToStr(Chess_Move_Get_Field(CAPTURE, move)),
      Chess_Move_Get_Field(FLAGS, move),
      Chess_MoveFlags_ToStr(Chess_Move_Get_Field(FLAGS, move), NULL, 0));

}
