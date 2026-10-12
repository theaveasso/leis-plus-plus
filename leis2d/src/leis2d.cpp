#include "leis/leis2d.h"
#include "leis/leis.h"
#include "leis/leis2d_shared.h"
#include "leis/platform/file.h"

#include <cassert>

namespace leis2d
{

constexpr u32 MAX_FRAMES_IN_FLIGHT = 3;

struct renderer
{
    leis::pso *QuadPSO = nullptr;
    leis::gpu_heap Heap = {};
    leis::gpu_cpu_range<quad_instance> Quads[MAX_FRAMES_IN_FLIGHT] = {};
    float2 ScreenSize;
    u32 FramesInFlight = 0;
    u32 MaxQuads = 0;
    u32 Slot = 0;
    u32 QuadCount = 0;
};

[[nodiscard]] renderer *CreateRenderer(const renderer_desc *Desc)
{
    if(!Desc->Device || Desc->FramesInFlight == 0 || Desc->FramesInFlight > MAX_FRAMES_IN_FLIGHT || Desc->MaxQuads == 0) return nullptr;
    if(Desc->ColorFormat == leis::format::FORMAT_UNDEFINED) return nullptr;

    renderer *Renderer = new renderer{.FramesInFlight = Desc->FramesInFlight, .MaxQuads = Desc->MaxQuads};
    const leis::graphics_pso_desc QuadDesc = {
        .VertexSpv = leis::ReadSpv("quad.vert.spv"),
        .FragmentSpv = leis::ReadSpv("quad.frag.spv"),
        .ColorFormats = {Desc->ColorFormat},
        .ColorCount = 1,
        .BlendMode = leis::blend_mode::BLEND_MODE_ALPHA,
    };
    if(Renderer->QuadPSO = leis::CreateGraphicsPSO(Desc->Device, &QuadDesc); !Renderer->QuadPSO)
    {
        DestroyRenderer(Renderer);
        return nullptr;
    }
    const u64 HeapSize = u64(Desc->FramesInFlight) * Desc->MaxQuads * sizeof(quad_instance);
    if(Renderer->Heap = leis::CreateGpuHeap(Desc->Device, HeapSize); !Renderer->Heap.Owner)
    {
        DestroyRenderer(Renderer);
        return nullptr;
    }
    u64 Offset = 0;
    for(u32 I = 0; I < Desc->FramesInFlight; ++I)
    {
        Renderer->Quads[I] = leis::Allocate<quad_instance>(&Renderer->Heap, &Offset, Desc->MaxQuads);
    }
    return Renderer;
}

void DestroyRenderer(renderer *Renderer)
{
    if(!Renderer) return;
    if(Renderer->Heap.Owner) leis::DestroyGpuHeap(&Renderer->Heap);
    if(Renderer->QuadPSO) leis::DestroyPSO(Renderer->QuadPSO);
    delete Renderer;
}

void BeginFrame(renderer *Renderer, u32 Slot, float2 ScreenSize)
{
    assert(Slot < Renderer->FramesInFlight);
    Renderer->ScreenSize = ScreenSize;
    Renderer->Slot = Slot;
    Renderer->QuadCount = 0;
}

void Flush(renderer *Renderer, leis::command_buffer *Command)
{
    if(Renderer->QuadCount == 0) return;
    const quad_root Root = {.Quads = Renderer->Quads[Renderer->Slot].Gpu, .ScreenSize = Renderer->ScreenSize};
    leis::BindPSO(Command, Renderer->QuadPSO);
    leis::Draw(Command, Root, 6, Renderer->QuadCount);
}

void DrawRect(renderer *Renderer, float2 Position, float2 Size, float4 Tint)
{
    if(Renderer->QuadCount >= Renderer->MaxQuads) return;
    Renderer->Quads[Renderer->Slot].Cpu[Renderer->QuadCount++] = {.Position = Position, .Size = Size, .Tint = Tint};
}

} // namespace leis2d
