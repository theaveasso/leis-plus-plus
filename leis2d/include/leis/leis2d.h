#pragma once

#include "leis/leis.h"

#include "leis2d_shared.h"

namespace leis2d
{
struct renderer;

struct renderer_desc
{
    leis::device *Device = nullptr;
    leis::format ColorFormat = leis::format::FORMAT_UNDEFINED;
    u32 FramesInFlight = 2;
    u32 MaxQuads = 65536;
};

[[nodiscard]] renderer *CreateRenderer(const renderer_desc *Desc);
void DestroyRenderer(renderer *Renderer);

void BeginFrame(renderer *Renderer, u32 Slot, float2 ScreenSize);
void Flush(renderer *Renderer, leis::command_buffer *Command);
void DrawRect(renderer *Renderer, float2 Position, float2 Size, float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f});
} // namespace leis2d
