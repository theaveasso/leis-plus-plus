#pragma once

#include <glm/glm.hpp>
#include <leis/types.h>

using int2 = glm::ivec2;
using float2 = glm::vec2;
using float4 = glm::vec4;

constexpr f32 TILE_SIZE = 32.0f;
constexpr float2 TILE_DIM = {TILE_SIZE, TILE_SIZE};

enum class dir : u8
{
    NONE,
    RIGHT,
    DOWN,
    LEFT,
    UP,
};

inline int2 GetDirectionStep(dir Direction)
{
    switch(Direction)
    {
        case dir::RIGHT: return {1, 0};
        case dir::DOWN: return {0, 1};
        case dir::LEFT: return {-1, 0};
        case dir::UP: return {0, -1};
        default: return {0, 0};
    }
}

inline dir GetStepDirection(int2 Step)
{
    if(Step.x > 0) return dir::RIGHT;
    if(Step.x < 0) return dir::LEFT;
    if(Step.y > 0) return dir::DOWN;
    if(Step.y < 0) return dir::UP;
    return dir::NONE;
}

inline dir RotateDirection(dir Direction) { return (dir)((u8)Direction % 4 + 1); }
