#pragma once

#include "model_viewer_shared.h"

struct mouse_state
{
    float2 Position = {};
    bool Initialized = false;
};

inline float2 UpdateMouse(mouse_state &Mouse, float2 Current)
{
    if(!Mouse.Initialized)
    {
        Mouse.Position = Current;
        Mouse.Initialized = true;
        return float2(0.0f);
    }
    const float2 Delta = Current - Mouse.Position;
    Mouse.Position = Current;
    return Delta;
}
