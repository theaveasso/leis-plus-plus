#pragma once

#include <leis/platform/input.h>

#include "shared.h"

constexpr u32 SELECT_SLOTS = 9;

struct controls
{
    float2 Cursor;

    leis::button PanUp, PanDown, PanLeft, PanRight;
    leis::button DragCamera;
    f32 Zoom;

    leis::button Place, Remove, Rotate, Cancel;
    leis::button Select[SELECT_SLOTS];

    leis::button ToggleLines;
};

void MapControls(const leis::input &Input, controls *Controls);
