#pragma once

#include <glm/glm.hpp>
#include <leis/types.h>

using int2 = glm::ivec2;
using float2 = glm::vec2;
using float4 = glm::vec4;

constexpr f32 TILE_SIZE = 32.0f;
constexpr float2 TILE_DIM = {TILE_SIZE, TILE_SIZE};

constexpr float2 ITEM_DIM = float2(TILE_SIZE * 0.22f, TILE_SIZE * 0.22f);

enum item_type : u8
{
    ITEM_TYPE_NONE,
    ITEM_TYPE_A,
    ITEM_TYPE_B,
    ITEM_TYPE_C,
    ITEM_TYPE_COUNT,
};

constexpr float4 ITEM_COLORS[item_type::ITEM_TYPE_COUNT] = {
    float4(1.0f, 1.0f, 1.0f, 1.0f),
    float4(1.0f, 0.0f, 0.0f, 1.0f),
    float4(0.0f, 1.0f, 0.0f, 1.0f),
    float4(0.0f, 0.0f, 1.0f, 1.0f),
};
