#pragma once

#include <vector>

#include <leis/types.h>

constexpr s32 LANE_STRAIGHT = 256;
constexpr s32 ITEM_SPACING = 64;

struct lane
{
    s32 Length = LANE_STRAIGHT;
    s32 Used = 0;
    std::vector<s32> Gaps;
    std::vector<u16> Items;
};

bool LaneInsert(lane &Lane, u16 Item);
void LaneUpdate(lane &Lane, s32 Speed);
