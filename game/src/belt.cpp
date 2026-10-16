#include "belt.h"

#include <cassert>

#include <leis/math.h>

void BeltLineInit(belt_line &Line, s32 Tiles)
{
    for(lane &Lane : Line.Lanes)
    {
        Lane = {};
        Lane.Length = Tiles * LANE_STRAIGHT;
    }
}

void BeltLineUpdate(belt_line &Line, s32 Speed)
{
    for(lane &Lane : Line.Lanes)
    {
        LaneUpdate(Lane, Speed);
    }
}

bool LaneInsert(lane &Lane, u16 Item)
{
    s32 Free = Lane.Length - ITEM_SPACING - Lane.Used;
    if(!Lane.Gaps.empty() && Free < ITEM_SPACING) return false;

    Lane.Used += Free;
    Lane.Gaps.push_back(Free);
    Lane.Items.push_back(Item);
    return true;
}

void LaneUpdate(lane &Lane, s32 Speed)
{
    for(size_t I = 0; I < Lane.Gaps.size(); ++I)
    {
        s32 MinV = (I == 0) ? 0 : ITEM_SPACING;
        if(Lane.Gaps[I] > MinV)
        {
            const s32 Step = Min(Speed, Lane.Gaps[I] - MinV);
            Lane.Gaps[I] -= Step;
            Lane.Used -= Step;
            return;
        }
    }
}

bool LaneFrontReady(const lane &Lane) { return !Lane.Gaps.empty() && Lane.Gaps[0] == 0; }

u16 LanePopFront(lane &Lane)
{
    assert(LaneFrontReady(Lane));
    u16 Item = Lane.Items[0];
    Lane.Gaps.erase(Lane.Gaps.begin());
    Lane.Items.erase(Lane.Items.begin());
    return Item;
}
