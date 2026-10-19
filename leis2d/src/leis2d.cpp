#include "leis/leis2d.h"
#include "leis/leis.h"
#include "leis/leis2d_shared.h"
#include "leis/math.h"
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
    leis::command_pool *Pools[MAX_FRAMES_IN_FLIGHT] = {};
    leis::command_buffer *Commands = nullptr;
    leis::timeline_point FrameCompletion = {};
    leis::command_pool *UploadPool = nullptr;
    leis::timeline_point UploadCompletion = {};
    leis::gpu_cpu_range<quad_instance> Quads[MAX_FRAMES_IN_FLIGHT] = {};
    leis::resource_descriptor_heap *ResourceHeap = nullptr;
    leis::sampler_descriptor_heap *SamplerHeap = nullptr;
    std::vector<leis::texture *> Textures;
    std::vector<float2> TextureSizes;
    camera Camera = {};
    float4 ClearColor = {};
    float2 ScreenSize;
    u32 FramesInFlight = 0;
    u32 MaxQuads = 0;
    u32 Slot = 0;
    u32 QuadCount = 0;
};

struct transform_tree
{
    u32 Capacity = 0;
    std::vector<u32> Parents;
    std::vector<local_transform> Locals;
    std::vector<transform2d> Worlds;
};

namespace
{
u32 GetMipCount(u32 Width, u32 Height)
{
    u32 Count = 1;
    while((Width | Height) >> Count) ++Count;
    return Count;
}

u64 GetMipByteCount(u32 Width, u32 Height, u32 Level) { return (u64)Max(Width >> Level, 1u) * Max(Height >> Level, 1u) * 4; }

void DownsampleMip(const u8 *Src, u32 SrcWidth, u32 SrcHeight, u8 *Dst)
{
    const u32 DstWidth = Max(SrcWidth / 2, 1u);
    const u32 DstHeight = Max(SrcHeight / 2, 1u);
    for(u32 Y = 0; Y < DstHeight; ++Y)
    {
        const u32 Y0 = Min(Y * 2, SrcHeight - 1);
        const u32 Y1 = Min(Y * 2 + 1, SrcHeight - 1);
        for(u32 X = 0; X < DstWidth; ++X)
        {
            const u32 X0 = Min(X * 2, SrcWidth - 1);
            const u32 X1 = Min(X * 2 + 1, SrcWidth - 1);
            for(u32 C = 0; C < 4; ++C)
            {
                const u32 Sum = Src[(Y0 * SrcWidth + X0) * 4 + C] + Src[(Y0 * SrcWidth + X1) * 4 + C] + Src[(Y1 * SrcWidth + X0) * 4 + C] +
                    Src[(Y1 * SrcWidth + X1) * 4 + C];
                Dst[(Y * DstWidth + X) * 4 + C] = (u8)((Sum + 2) / 4);
            }
        }
    }
}

texture_handle UploadTexture(renderer *Renderer, u32 Width, u32 Height, const void *Pixels)
{
    if(Renderer->Textures.size() >= MAX_TEXTURES)
    {
        fprintf(stderr, "leis2d: exceed texture max size (%u)\n", MAX_TEXTURES);
        return {};
    }
    const u32 MipLevels = GetMipCount(Width, Height);
    u64 Size = 0;
    for(u32 Level = 0; Level < MipLevels; ++Level) Size += GetMipByteCount(Width, Height, Level);

    std::vector<u8> Mips(Size);
    memcpy(Mips.data(), Pixels, GetMipByteCount(Width, Height, 0));
    u64 Offset = 0;
    for(u32 Level = 1; Level < MipLevels; ++Level)
    {
        const u64 Next = Offset + GetMipByteCount(Width, Height, Level - 1);
        DownsampleMip(Mips.data() + Offset, Max(Width >> (Level - 1), 1u), Max(Height >> (Level - 1), 1u), Mips.data() + Next);
        Offset = Next;
    }

    leis::gpu_heap Staging = leis::CreateGpuHeap(Renderer->Device, Size);
    if(!Staging.Owner) return {};
    memcpy(Staging.Range.Cpu, Mips.data(), Size);

    leis::ResetCommandPool(Renderer->UploadPool);
    leis::command_buffer *Command = leis::BeginCommands(Renderer->UploadPool);
    leis::texture_desc TextureDesc = {
        .Width = Width,
        .Height = Height,
        .Format = leis::format::FORMAT_RGBA8_UNORM,
        .Usage = leis::texture_usage::TEXTURE_USAGE_SAMPLED | leis::texture_usage::TEXTURE_USAGE_TRANSFER_DST,
        .MipLevels = MipLevels,
    };
    leis::texture *Texture = leis::CreateTexture(Command, &TextureDesc);
    if(Texture)
    {
        Offset = 0;
        for(u32 Level = 0; Level < MipLevels; ++Level)
        {
            leis::CopyMemoryToTexture(Command, &Staging, Staging.Range.Gpu + Offset, Texture, Level);
            Offset += GetMipByteCount(Width, Height, Level);
        }
        leis::Barrier(Command);
    }
    leis::EndCommands(Command);

    Renderer->UploadCompletion.Value++;
    leis::submit_desc SubmitDesc = {.Commands = Command, .Completion = Renderer->UploadCompletion};
    leis::Submit(&SubmitDesc);
    leis::WaitTimeline(Renderer->UploadCompletion);
    leis::DestroyGpuHeap(&Staging);

    if(!Texture) return {};
    u32 Index = (u32)Renderer->Textures.size();
    Renderer->Textures.push_back(Texture);
    Renderer->TextureSizes.push_back(float2(Width, Height));
    leis::WriteResourceDescriptor(Renderer->ResourceHeap, Index, Texture);
    return {.Index = Index};
}

void Flush(renderer *Renderer, leis::command_buffer *Command)
{
    if(Renderer->QuadCount == 0) return;
    leis::BindResourceDescriptorHeap(Command, Renderer->ResourceHeap);
    leis::BindSamplerDescriptorHeap(Command, Renderer->SamplerHeap);
    const quad_root Root = {
        .Quads = Renderer->Quads[Renderer->Slot].Gpu,
        .ScreenSize = Renderer->ScreenSize,
        .CameraPosition = Renderer->Camera.Position,
        .CameraZoom = Renderer->Camera.Zoom,
    };
    leis::BindPSO(Command, Renderer->QuadPSO);
    leis::Draw(Command, Root, 6, Renderer->QuadCount);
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
    for(u32 I = 0; I < Desc->FramesInFlight; ++I)
    {
        if(Renderer->Pools[I] = leis::CreateCommandPool(Desc->Device); !Renderer->Pools[I])
        {
            DestroyRenderer(Renderer);
            return nullptr;
        }
    }
    if(Renderer->FrameCompletion.Semaphore = leis::CreateTimelineSemaphore(Desc->Device); !Renderer->FrameCompletion.Semaphore)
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
    if(Renderer->ResourceHeap = leis::CreateResourceDescriptorHeap(Desc->Device, MAX_TEXTURES); !Renderer->ResourceHeap)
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
    if(Renderer->Device) leis::WaitIdle(Renderer->Device);
    for(leis::texture *Texture : Renderer->Textures) leis::DestroyTexture(Texture);
    if(Renderer->SamplerHeap) leis::DestroySamplerDescriptorHeap(Renderer->SamplerHeap);
    if(Renderer->ResourceHeap) leis::DestroyResourceDescriptorHeap(Renderer->ResourceHeap);
    if(Renderer->UploadCompletion.Semaphore) leis::DestroyTimelineSemaphore(Renderer->UploadCompletion.Semaphore);
    if(Renderer->UploadPool) leis::DestroyCommandPool(Renderer->UploadPool);
    if(Renderer->FrameCompletion.Semaphore) leis::DestroyTimelineSemaphore(Renderer->FrameCompletion.Semaphore);
    for(u32 I = 0; I < Renderer->FramesInFlight; ++I)
    {
        if(Renderer->Pools[I]) leis::DestroyCommandPool(Renderer->Pools[I]);
    }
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
        return {INVALID_INDEX};
    }
    const texture_handle Handle = UploadTexture(Renderer, (u32)Width, (u32)Height, Pixels);
    stbi_image_free(Pixels);
    return Handle;
}

bool BeginFrame(renderer *Renderer, const camera &Camera, float4 ClearColor)
{
    assert(!Renderer->Commands && "leis2d: EndFrame not called");
    Renderer->ClearColor = ClearColor;
    const u64 Value = Renderer->FrameCompletion.Value;
    Renderer->Slot = Value % Renderer->FramesInFlight;
    if(Value >= Renderer->FramesInFlight)
    {
        leis::WaitTimeline({.Semaphore = Renderer->FrameCompletion.Semaphore, .Value = Value - Renderer->FramesInFlight + 1});
    }
    leis::command_pool *Pool = Renderer->Pools[Renderer->Slot];
    leis::ResetCommandPool(Pool);

    leis::command_buffer *Command = leis::BeginCommands(Pool);
    if(!leis::Acquire(Command)) return false;

    int Width = 0, Height = 0;
    leis::GetSwapchainExtent(Renderer->Device, &Width, &Height);

    Renderer->Camera = Camera;
    Renderer->ScreenSize = float2(Width, Height);
    Renderer->Commands = Command;
    Renderer->QuadCount = 0;
    return true;
}

void EndFrame(renderer *Renderer)
{
    assert(Renderer->Commands && "leis2d: BeginFrame not called");

    const float4 ClearColor = Renderer->ClearColor;
    const leis::rendering_desc RenderingDesc = {
        .Colors = {{.Clear = {ClearColor.x, ClearColor.y, ClearColor.z, ClearColor.w}}},
        .ColorCount = 1,
    };
    leis::BeginRendering(Renderer->Commands, &RenderingDesc);
    Flush(Renderer, Renderer->Commands);
    leis::EndRendering(Renderer->Commands);
    leis::EndCommands(Renderer->Commands);
    Renderer->FrameCompletion.Value++;
    const leis::submit_desc SubmitDesc = {.Commands = Renderer->Commands, .Completion = Renderer->FrameCompletion};
    leis::SubmitAndPresent(&SubmitDesc);
    Renderer->Commands = nullptr;
}

leis::command_buffer *GetFrameCommands(renderer *Renderer)
{
    assert(Renderer->Commands && "leis2d: BeginFrame not called");
    return Renderer->Commands;
}

transform_tree *CreateTransformTree(u32 Capacity)
{
    transform_tree *Tree = new transform_tree{.Capacity = Capacity};
    Tree->Parents.reserve(Capacity);
    Tree->Locals.reserve(Capacity);
    Tree->Worlds.reserve(Capacity);
    return Tree;
}

void DestroyTransformTree(transform_tree *Tree)
{
    if(!Tree) return;
    delete Tree;
}

node AddNode(transform_tree *Tree, node Parent, local_transform Local)
{
    const u32 Index = (u32)Tree->Locals.size();
    assert(Index < Tree->Capacity && "leis2d: transform tree full");
    const u32 ParentIndex = Parent.Index;
    assert(ParentIndex == ~0u || ParentIndex < Index);
    if(Parent.Index == ~0u)
    {
        Tree->Worlds.push_back(MakeTransform(Local));
    }
    else
    {
        Tree->Worlds.push_back(Combine(Tree->Worlds[Parent.Index], MakeTransform(Local)));
    }

    Tree->Parents.push_back(Parent.Index);
    Tree->Locals.push_back(Local);
    return {.Index = Index};
}

local_transform *GetLocal(transform_tree *Tree, node Node)
{
    assert(Node.Index < Tree->Locals.size());
    return &Tree->Locals[Node.Index];
}

transform2d GetWorld(const transform_tree *Tree, node Node)
{
    assert(Node.Index < Tree->Worlds.size());
    return Tree->Worlds[Node.Index];
}

void UpdateWorld(transform_tree *Tree)
{
    for(u32 I = 0; I < (u32)Tree->Locals.size(); ++I)
    {
        const transform2d Local = MakeTransform(Tree->Locals[I]);
        const u32 Parent = Tree->Parents[I];
        if(Parent == ~0u)
        {
            Tree->Worlds[I] = Local;
        }
        else
        {
            Tree->Worlds[I] = Combine(Tree->Worlds[Parent], Local);
        }
    }
}

transform2d MakeTransform(local_transform Local)
{
    f32 Cos = cosf(Local.Rotation);
    f32 Sin = sinf(Local.Rotation);
    return {
        .X = float2(Cos, Sin) * Local.Scale.x,
        .Y = float2(-Sin, Cos) * Local.Scale.y,
        .Origin = Local.Position,
    };
}

float2 TransformPoint(const transform2d &Transform, float2 Point) { return Transform.Origin + Transform.X * Point.x + Transform.Y * Point.y; }

float2 TransformVector(const transform2d &Transform, float2 Vector) { return Transform.X * Vector.x + Transform.Y * Vector.y; }

transform2d Combine(const transform2d &Parent, const transform2d &Child)
{
    return {
        .X = TransformVector(Parent, Child.X),
        .Y = TransformVector(Parent, Child.Y),
        .Origin = TransformPoint(Parent, Child.Origin),
    };
}

void DrawRect(renderer *Renderer, float2 Position, float2 Size, float4 Tint)
{
    DrawSprite(Renderer, {.Transform = MakeTransform({.Position = Position}), .Size = Size, .Tint = Tint});
}

void DrawSprite(renderer *Renderer, float2 Position, float2 Size, texture_handle Texture, float4 Tint)
{
    DrawSprite(Renderer, {.Transform = MakeTransform({.Position = Position}), .Size = Size, .Texture = Texture, .Tint = Tint});
}

void DrawSprite(renderer *Renderer, float2 Position, float2 Size, rect Src, texture_handle Texture, float4 Tint)
{
    DrawSprite(Renderer, {.Transform = MakeTransform({.Position = Position}), .Size = Size, .Source = Src, .Texture = Texture, .Tint = Tint});
}

void DrawSprite(renderer *Renderer, const sprite &Sprite)
{
    assert(Sprite.Texture.Index < Renderer->TextureSizes.size());
    assert(Sprite.Texture.Index < Renderer->Textures.size());
    if(Renderer->QuadCount >= Renderer->MaxQuads) return;

    const float2 TexSize = Renderer->TextureSizes[Sprite.Texture.Index];

    rect Source = Sprite.Source;
    if(Source.Size.x == 0.f && Source.Size.y == 0.f) Source = {.Position = {0.f, 0.f}, .Size = TexSize};

    float2 Size = Sprite.Size;
    if(Size.x == 0 && Size.y == 0) Size = Source.Size;

    const transform2d &T = Sprite.Transform;
    const transform2d Final = {.X = T.X * Size.x, .Y = T.Y * Size.y, .Origin = TransformPoint(T, -Sprite.Pivot * Size)};

    const float2 TopLeft = Source.Position / TexSize;
    const float2 BottomRight = (Source.Position + Source.Size) / TexSize;

    Renderer->Quads[Renderer->Slot].Cpu[Renderer->QuadCount++] = {
        .Transform = Final,
        .UVRect = {TopLeft.x, TopLeft.y, BottomRight.x, BottomRight.y},
        .Tint = Sprite.Tint,
        .TextureIndex = Sprite.Texture.Index,
    };
}

} // namespace leis2d
