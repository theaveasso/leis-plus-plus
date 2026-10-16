#pragma once

#include <vector>

#include "shared.h"

constexpr s32 LANE_STRAIGHT = 256;
constexpr s32 LANE_CURVE_INNER = 101;
constexpr s32 LANE_CURVE_OUTER = 302;
constexpr s32 ITEM_SPACING = 64;
constexpr s32 SIDELOAD_REACH = LANE_STRAIGHT / 4;

enum lane_side : u8
{
    LANE_SIDE_LEFT,
    LANE_SIDE_RIGHT,
    LANE_SIDE_COUNT,
};

struct lane
{
    s32 Length = LANE_STRAIGHT;
    s32 Used = 0;
    std::vector<s32> Gaps;
    std::vector<u16> Items;
};

struct belt_piece
{
    int2 Tile;
    dir In;
    dir Out;
};

enum class output_kind : u8
{
    BLOCKED,
    SINK,
    ENTRY,
    SIDELOAD,
    SPLITTER,
};

struct belt_output
{
    output_kind Kind = output_kind::BLOCKED;
    s32 Line = -1;
    s32 Side = LANE_SIDE_LEFT;
    s32 Pos[LANE_SIDE_COUNT] = {};
};

struct belt_line
{
    std::vector<belt_piece> Pieces;
    lane Lanes[LANE_SIDE_COUNT];
    belt_output Output;
    s32 Extend = 0;
};

s32 GetPieceLaneLength(const belt_piece &Piece, s32 Side);
s32 FindPieceAt(const belt_line &Line, s32 Side, s32 *Along);
void InitBeltLine(std::vector<belt_piece> Pieces, belt_line *Belt);
void UpdateBeltLine(belt_line &Belt, s32 Speed);

bool InsertLaneItem(lane &Lane, u16 Item);
bool InsertLaneItemAt(lane &Lane, s32 Pos, u16 Item);
void UpdateLane(lane &Lane, s32 Speed);
bool IsLaneFrontReady(const lane &Lane);
u16 PopLaneFront(lane &Lane);
