#include "chess_engine_predefs.h"
#include "chess_engine_types.h"
const Chess_BoardState_t Chess_Board_Init_State = {
  .board = 0xFFFF00000000FFFFULL,
  .game_state = {
    .castle_rights = 0x0F,
    .ep_file = 0xFF,
    .fullmove_number = 1,
    .halfmove_clock = 0,
    .side_to_move = 0,
  },  
  .board_map.by_square = {
    [A1] = 0x01,[B1] = 0x02,[C1] = 0x03,[D1] = 0x04,[E1] = 0x05,[F1] = 0x03,[G1] = 0x02,[H1] = 0x01,
    [A2] = 0x00,[B2] = 0x00,[C2] = 0x00,[D2] = 0x00,[E2] = 0x00,[F2] = 0x00,[G2] = 0x00,[H2] = 0x00,
    [A3] = 0xFF,[B3] = 0xFF,[C3] = 0xFF,[D3] = 0xFF,[E3] = 0xFF,[F3] = 0xFF,[G3] = 0xFF,[H3] = 0xFF,
    [A4] = 0xFF,[B4] = 0xFF,[C4] = 0xFF,[D4] = 0xFF,[E4] = 0xFF,[F4] = 0xFF,[G4] = 0xFF,[H4] = 0xFF,
    [A5] = 0xFF,[B5] = 0xFF,[C5] = 0xFF,[D5] = 0xFF,[E5] = 0xFF,[F5] = 0xFF,[G5] = 0xFF,[H5] = 0xFF,
    [A6] = 0xFF,[B6] = 0xFF,[C6] = 0xFF,[D6] = 0xFF,[E6] = 0xFF,[F6] = 0xFF,[G6] = 0xFF,[H6] = 0xFF,
    [A7] = 0x08,[B7] = 0x08,[C7] = 0x08,[D7] = 0x08,[E7] = 0x08,[F7] = 0x08,[G7] = 0x08,[H7] = 0x08,
    [A8] = 0x09,[B8] = 0x0A,[C8] = 0x0B,[D8] = 0x0C,[E8] = 0x0D,[F8] = 0x0B,[G8] = 0x0A,[H8] = 0x09
  },
  .occupancies.by_struct = {
    .white_pawns = 0x000000000000FF00ULL,
    .white_rooks = 0x0000000000000081ULL,
    .white_knights = 0x0000000000000042ULL,
    .white_bishops = 0x0000000000000024ULL,
    .white_queens = 0x0000000000000008ULL,
    .white_king = 0x0000000000000010ULL,
    .white_occupancy = 0xFFFF00000000FFFFULL,
    .black_occupancy = 0xFFFF00000000FFFFULL,
    .black_pawns = 0x00FF000000000000ULL,
    .black_rooks = 0x8100000000000000ULL,
    .black_knights = 0x4200000000000000ULL,
    .black_bishops = 0x2400000000000000ULL,
    .black_queens = 0x0800000000000000ULL,
    .black_king = 0x1000000000000000ULL
  }
};
