#pragma once

#include <vector>

#include <leis/types.h>

constexpr s32 LANE_STRAIGHT = 256;
constexpr s32 ITEM_SPACING = 64;

enum land_side : u8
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
    lane Lanes[LANE_SIDE_COUNT];
};

void BeltLineInit(belt_line &Line, s32 Tiles);
void BeltLineUpdate(belt_line &Line, s32 Speed);

bool LaneInsert(lane &Lane, u16 Item);
void LaneUpdate(lane &Lane, s32 Speed);
bool LaneFrontReady(const lane &Lane);
u16 LanePopFront(lane &Lane);
