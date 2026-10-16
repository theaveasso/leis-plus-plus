#pragma once

#include <leis/types.h>
#include <vector>

#include "shared.h"

constexpr s32 LANE_STRAIGHT = 256;
constexpr s32 ITEM_SPACING = 64;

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

struct belt_line
{
    int2 Start = {0, 0};
    int2 Direction = {1, 0};
    s32 Tiles = 0;
    lane Lanes[LANE_SIDE_COUNT];
};

void InitBeltLine(int2 Start, int2 Direction, s32 Tiles, belt_line *Belt);
void UpdateBeltLine(belt_line &Belt, s32 Speed);

bool InsertLaneItem(lane &Lane, u16 Item);
void UpdateLane(lane &Lane, s32 Speed);
bool IsLaneFrontReady(const lane &Lane);
u16 PopLaneFront(lane &Lane);
