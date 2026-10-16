#include "belt.h"

#include <cassert>

#include <leis/math.h>

s32 GetPieceLaneLength(const belt_piece &Piece, s32 Side)
{
    if(Piece.In == Piece.Out) return LANE_STRAIGHT;
    const bool TurnsRight = RotateDirection(Piece.In) == Piece.Out;
    const bool Inner = TurnsRight == (Side == LANE_SIDE_RIGHT);
    return Inner ? LANE_CURVE_INNER : LANE_CURVE_OUTER;
}

void InitBeltLine(std::vector<belt_piece> Pieces, belt_line *Belt)
{
    Belt->Pieces = std::move(Pieces);
    for(s32 Side = 0; Side < LANE_SIDE_COUNT; ++Side)
    {
        lane &Lane = Belt->Lanes[Side];
        Lane = {};
        Lane.Length = 0;
        for(const belt_piece &Piece : Belt->Pieces) Lane.Length += GetPieceLaneLength(Piece, Side);
    }
}

void UpdateBeltLine(belt_line &Belt, s32 Speed)
{
    for(lane &Lane : Belt.Lanes) UpdateLane(Lane, Speed);
}

bool InsertLaneItem(lane &Lane, u16 Item)
{
    s32 Free = Lane.Length - ITEM_SPACING - Lane.Used;
    if(!Lane.Gaps.empty() && Free < ITEM_SPACING) return false;

    Lane.Used += Free;
    Lane.Gaps.push_back(Free);
    Lane.Items.push_back(Item);
    return true;
}

void UpdateLane(lane &Lane, s32 Speed)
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

bool IsLaneFrontReady(const lane &Lane) { return !Lane.Gaps.empty() && Lane.Gaps[0] == 0; }

u16 PopLaneFront(lane &Lane)
{
    assert(IsLaneFrontReady(Lane));
    u16 Item = Lane.Items[0];
    Lane.Gaps.erase(Lane.Gaps.begin());
    Lane.Items.erase(Lane.Items.begin());
    return Item;
}
