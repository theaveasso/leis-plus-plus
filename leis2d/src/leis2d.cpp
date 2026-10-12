#include "leis/leis2d.h"
#include "leis/leis.h"
#include "leis/leis2d_shared.h"
#include "leis/platform/file.h"

#include <cassert>
#include <cstdio>
#include <cstring>
#include <vector>

#include <stb_image.h>

namespace leis2d
{

constexpr u32 MAX_FRAMES_IN_FLIGHT = 3;
constexpr u32 MAX_TEXTURES = 16;
constexpr u32 MAX_SAMPLERS = 2;

struct renderer
{
    leis::device *Device = nullptr;
    leis::pso *QuadPSO = nullptr;
    leis::gpu_heap Heap = {};
    leis::command_pool *UploadPool = nullptr;
    leis::timeline_point UploadCompletion = {};
    leis::gpu_cpu_range<quad_instance> Quads[MAX_FRAMES_IN_FLIGHT] = {};
    leis::texture_descriptor_heap *TextureHeap = nullptr;
    leis::sampler_descriptor_heap *SamplerHeap = nullptr;
    std::vector<leis::texture *> Textures;
    std::vector<float2> TextureSizes;
    float2 ScreenSize;
    u32 FramesInFlight = 0;
    u32 MaxQuads = 0;
    u32 Slot = 0;
    u32 QuadCount = 0;
};

namespace
{
texture_handle UploadTexture(renderer *Renderer, u32 Width, u32 Height, const void *Pixels)
{
    if(Renderer->Textures.size() >= MAX_TEXTURES)
    {
        fprintf(stderr, "leis2d: exceed texture max size (%u)\n", MAX_TEXTURES);
        return {};
    }
    const u64 Size = u64(Width) * Height * 4;
    leis::gpu_heap Staging = leis::CreateGpuHeap(Renderer->Device, Size);
    if(!Staging.Owner) return {};
    memcpy(Staging.Range.Cpu, Pixels, Size);

    leis::ResetCommandPool(Renderer->UploadPool);
    leis::command_buffer *Command = leis::BeginCommands(Renderer->UploadPool);
    leis::texture_desc TextureDesc = {
        .Width = Width,
        .Height = Height,
        .Format = leis::format::FORMAT_RGBA8_UNORM,
        .Usage = leis::texture_usage::TEXTURE_USAGE_SAMPLED | leis::texture_usage::TEXTURE_USAGE_TRANSFER_DST,
    };
    leis::texture *Texture = leis::CreateTexture(Command, &TextureDesc);
    if(Texture)
    {
        leis::CopyMemoryToTexture(Command, &Staging, Staging.Range.Gpu, Texture);
        leis::Barrier(Command);
    }
    leis::EndCommands(Command);

    Renderer->UploadCompletion.Value++;
    leis::submit_desc SubmitDesc = {.Commands = Command, .Completion = Renderer->UploadCompletion};
    leis::Submit(&SubmitDesc);
    leis::WaitTimeline(Renderer->UploadCompletion);
    leis::DestroyGpuHeap(&Staging);

    if(!Texture) return {};
    u32 Index = Renderer->Textures.size();
    Renderer->Textures.push_back(Texture);
    Renderer->TextureSizes.push_back(float2(Width, Height));
    leis::WriteTextureDescriptor(Renderer->TextureHeap, Index, Texture);
    return {.Index = Index};
}
} // namespace

[[nodiscard]] renderer *CreateRenderer(const renderer_desc *Desc)
{
    if(!Desc->Device || Desc->FramesInFlight == 0 || Desc->FramesInFlight > MAX_FRAMES_IN_FLIGHT || Desc->MaxQuads == 0) return nullptr;
    if(Desc->ColorFormat == leis::format::FORMAT_UNDEFINED) return nullptr;

    renderer *Renderer = new renderer{.Device = Desc->Device, .FramesInFlight = Desc->FramesInFlight, .MaxQuads = Desc->MaxQuads};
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

    if(Renderer->UploadPool = leis::CreateCommandPool(Desc->Device); !Renderer->UploadPool)
    {
        DestroyRenderer(Renderer);
        return nullptr;
    }
    if(Renderer->UploadCompletion.Semaphore = leis::CreateTimelineSemaphore(Desc->Device); !Renderer->UploadCompletion.Semaphore)
    {
        DestroyRenderer(Renderer);
        return nullptr;
    }
    if(Renderer->TextureHeap = leis::CreateTextureDescriptorHeap(Desc->Device, MAX_TEXTURES); !Renderer->TextureHeap)
    {
        DestroyRenderer(Renderer);
        return nullptr;
    }
    if(Renderer->SamplerHeap = leis::CreateSamplerDescriptorHeap(Desc->Device, MAX_SAMPLERS); !Renderer->SamplerHeap)
    {
        DestroyRenderer(Renderer);
        return nullptr;
    }
    const leis::sampler_desc SamplerDesc = {};
    leis::WriteSamplerDescriptor(Renderer->SamplerHeap, 0, &SamplerDesc);

    const u32 White = 0xFFFFFFFF;
    if(const texture_handle H = UploadTexture(Renderer, 1, 1, &White); H.Index != 0 || Renderer->Textures.size() != 1)
    {
        DestroyRenderer(Renderer);
        return nullptr;
    }
    return Renderer;
}

void DestroyRenderer(renderer *Renderer)
{
    if(!Renderer) return;
    for(leis::texture *Texture : Renderer->Textures) leis::DestroyTexture(Texture);
    if(Renderer->SamplerHeap) leis::DestroySamplerDescriptorHeap(Renderer->SamplerHeap);
    if(Renderer->TextureHeap) leis::DestroyTextureDescriptorHeap(Renderer->TextureHeap);
    if(Renderer->UploadCompletion.Semaphore) leis::DestroyTimelineSemaphore(Renderer->UploadCompletion.Semaphore);
    if(Renderer->UploadPool) leis::DestroyCommandPool(Renderer->UploadPool);
    if(Renderer->Heap.Owner) leis::DestroyGpuHeap(&Renderer->Heap);
    if(Renderer->QuadPSO) leis::DestroyPSO(Renderer->QuadPSO);
    delete Renderer;
}

texture_handle LoadTexture(renderer *Renderer, const char *Path)
{
    int Width, Height, Channels;
    void *Pixels = stbi_load(Path, &Width, &Height, &Channels, 4);
    if(!Pixels)
    {
        fprintf(stderr, "leis2d: LoadTexture stbi_load faild: '%s' %s\n", Path, stbi_failure_reason());
        return {};
    }
    const texture_handle Handle = UploadTexture(Renderer, (u32)Width, (u32)Height, Pixels);
    stbi_image_free(Pixels);
    return Handle;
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
    leis::SetTextureDescriptorHeap(Command, Renderer->TextureHeap);
    leis::SetSamplerDescriptorHeap(Command, Renderer->SamplerHeap);
    const quad_root Root = {.Quads = Renderer->Quads[Renderer->Slot].Gpu, .ScreenSize = Renderer->ScreenSize};
    leis::BindPSO(Command, Renderer->QuadPSO);
    leis::Draw(Command, Root, 6, Renderer->QuadCount);
}

void DrawRect(renderer *Renderer, float2 Position, float2 Size, float4 Tint) { DrawSprite(Renderer, {}, Position, Size, Tint); }

void DrawSprite(renderer *Renderer, texture_handle Texture, float2 Position, float2 Size, float4 Tint)
{
    const rect Whole = {.Position = {0.0f, 0.0f}, .Size = Renderer->TextureSizes[Texture.Index]};
    DrawSprite(Renderer, Texture, Whole, Position, Size, Tint);
}

void DrawSprite(renderer *Renderer, texture_handle Texture, rect Src, float2 Position, float2 Size, float4 Tint)
{
    assert(Texture.Index < Renderer->TextureSizes.size());
    assert(Texture.Index < Renderer->Textures.size());
    if(Renderer->QuadCount >= Renderer->MaxQuads) return;
    const float2 TexSize = Renderer->TextureSizes[Texture.Index];
    const float2 TopLeft = Src.Position / TexSize;
    const float2 BottomRight = (Src.Position + Src.Size) / TexSize;
    Renderer->Quads[Renderer->Slot].Cpu[Renderer->QuadCount++] = {
        .Position = Position,
        .Size = Size,
        .UVRect = {TopLeft.x, TopLeft.y, BottomRight.x, BottomRight.y},
        .Tint = Tint,
        .TextureIndex = Texture.Index,
    };
}

} // namespace leis2d
