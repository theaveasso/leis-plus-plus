#pragma once

#include "leis/leis.h"

#include "leis2d_shared.h"

namespace leis2d
{
struct renderer;

struct rect
{
    float2 Position;
    float2 Size;
};

struct texture_handle
{
    u32 Index = 0;
};

struct renderer_desc

{
    leis::device *Device = nullptr;
    leis::format ColorFormat = leis::format::FORMAT_UNDEFINED;
    u32 FramesInFlight = 2;
    u32 MaxQuads = 65536;
};

[[nodiscard]] renderer *CreateRenderer(const renderer_desc *Desc);
void DestroyRenderer(renderer *Renderer);

[[nodiscard]] texture_handle LoadTexture(renderer *Renderer, const char *Path);

void BeginFrame(renderer *Renderer, u32 Slot, float2 ScreenSize);
void Flush(renderer *Renderer, leis::command_buffer *Command);
void DrawRect(renderer *Renderer, float2 Position, float2 Size, float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f});
void DrawSprite(renderer *Renderer, texture_handle Texture, float2 Position, float2 Size, float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f});
void DrawSprite(renderer *Renderer, texture_handle Texture, rect Src, float2 Position, float2 Size, float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f});
} // namespace leis2d
