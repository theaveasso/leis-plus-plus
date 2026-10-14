#pragma once

#include "leis/leis.h"

#include "leis2d_shared.h"

namespace leis2d
{
struct renderer;

struct camera
{
    float2 Position = {0.0f, 0.0f};
    f32 Zoom = 1.0f;
};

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

[[nodiscard]] bool BeginFrame(renderer *Renderer, const camera &Camera, float4 ClearColor = {1.0f, 0.9f, 0.2f, 1.0f});
void EndFrame(renderer *Renderer);
[[nodiscard]] leis::command_buffer *GetFrameCommands(renderer *Renderer);

void DrawRect(renderer *Renderer, float2 Position, float2 Size, float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f});
void DrawSprite(renderer *Renderer, texture_handle Texture, float2 Position, float2 Size, float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f});
void DrawSprite(renderer *Renderer, texture_handle Texture, rect Src, float2 Position, float2 Size, float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f});
} // namespace leis2d
