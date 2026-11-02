#include "deferred_shared.h"

#include <cstdlib>
#include <glm/gtc/matrix_transform.hpp>
#include <leis/leis.h>
#include <leis/platform/file.h>
#include <leis/platform/window.h>

constexpr int WINDOW_WIDTH = 640;
constexpr int WINDOW_HEIGHT = 480;

struct pipelines {
    leis::pso* GBufferPipeline = nullptr;
    leis::pso* LightingPipeline = nullptr;
};

static bool CreatePipelines(leis::device* Device, pipelines* OutPipeline);
static void DestroyPipelines(pipelines* Pipeline);

// clang-format off
constexpr vertex CUBE_VERTICES[24] = {
    // +Z face
    {{-1.0f, -1.0f,  1.0f}, {1.0f, 0.0f, 1.0f}, { 0.0f,  0.0f, 1.0f}, {0.0f, 0.0f}},
    {{ 1.0f, -1.0f,  1.0f}, {0.0f, 1.0f, 1.0f}, { 0.0f,  0.0f, 1.0f}, {1.0f, 0.0f}},
    {{ 1.0f,  1.0f,  1.0f}, {1.0f, 1.0f, 1.0f}, { 0.0f,  0.0f, 1.0f}, {1.0f, 1.0f}},
    {{-1.0f,  1.0f,  1.0f}, {0.2f, 0.2f, 0.2f}, { 0.0f,  0.0f, 1.0f}, {0.0f, 1.0f}},
    // -Z face
    {{ 1.0f, -1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, { 0.0f,  0.0f,-1.0f}, {0.0f, 0.0f}},
    {{-1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, { 0.0f,  0.0f,-1.0f}, {1.0f, 0.0f}},
    {{-1.0f,  1.0f, -1.0f}, {1.0f, 1.0f, 0.0f}, { 0.0f,  0.0f,-1.0f}, {1.0f, 1.0f}},
    {{ 1.0f,  1.0f, -1.0f}, {0.0f, 0.0f, 1.0f}, { 0.0f,  0.0f,-1.0f}, {0.0f, 1.0f}},
    // -X face
    {{-1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, {-1.0f,  0.0f,  0.0f}, {0.0f, 0.0f}},
    {{-1.0f, -1.0f,  1.0f}, {1.0f, 0.0f, 1.0f}, {-1.0f,  0.0f,  0.0f}, {1.0f, 0.0f}},
    {{-1.0f,  1.0f,  1.0f}, {0.2f, 0.2f, 0.2f}, {-1.0f,  0.0f,  0.0f}, {1.0f, 1.0f}},
    {{-1.0f,  1.0f, -1.0f}, {1.0f, 1.0f, 0.0f}, {-1.0f,  0.0f,  0.0f}, {0.0f, 1.0f}},
    // +X face
    {{ 1.0f, -1.0f,  1.0f}, {0.0f, 1.0f, 1.0f}, { 1.0f,  0.0f,  0.0f}, {0.0f, 0.0f}},
    {{ 1.0f, -1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, { 1.0f,  0.0f, 0.0f}, {1.0f, 0.0f}},
    {{ 1.0f,  1.0f, -1.0f}, {0.0f, 0.0f, 1.0f}, { 1.0f,  0.0f, 0.0f}, {1.0f, 1.0f}},
    {{ 1.0f,  1.0f,  1.0f}, {1.0f, 1.0f, 1.0f}, { 1.0f,  0.0f, 0.0f}, {0.0f, 1.0f}},
    // +Y face
    {{-1.0f,  1.0f,  1.0f}, {0.2f, 0.2f, 0.2f}, { 0.0f,  1.0f,  0.0f}, {0.0f, 0.0f}},
    {{ 1.0f,  1.0f,  1.0f}, {1.0f, 1.0f, 1.0f}, { 0.0f,  1.0f,  0.0f}, {1.0f, 0.0f}},
    {{ 1.0f,  1.0f, -1.0f}, {0.0f, 0.0f, 1.0f}, { 0.0f,  1.0f,  0.0f}, {1.0f, 1.0f}},
    {{-1.0f,  1.0f, -1.0f}, {1.0f, 1.0f, 0.0f}, { 0.0f,  1.0f,  0.0f}, {0.0f, 1.0f}},
    // -Y face
    {{-1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, { 0.0f,-1.0f, 0.0f}, {0.0f, 0.0f}},
    {{ 1.0f, -1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, { 0.0f,-1.0f, 0.0f}, {1.0f, 0.0f}},
    {{ 1.0f, -1.0f,  1.0f}, {0.0f, 1.0f, 1.0f}, { 0.0f,-1.0f, 0.0f}, {1.0f, 1.0f}},
    {{-1.0f, -1.0f,  1.0f}, {1.0f, 0.0f, 1.0f}, { 0.0f,-1.0f, 0.0f}, {0.0f, 1.0f}},
};

constexpr u32 CUBE_INDICES[36] = {
     0,  1,  2,   0,  2,  3,  // +Z
     4,  5,  6,   4,  6,  7,  // -Z
     8,  9, 10,   8, 10, 11,  // -X
    12, 13, 14,  12, 14, 15,  // +X
    16, 17, 18,  16, 18, 19,  // +Y
    20, 21, 22,  20, 22, 23,  // -Y
};
// clang-format on

constexpr u32 TEX_SIZE = 64;

int main() {
    const leis::window_desc WindowDesc = {.Width = WINDOW_WIDTH, .Height = WINDOW_HEIGHT, .Title = "Leis Cube"};
    leis::window* Window = leis::OpenWindow(&WindowDesc);
    if (!Window) {
        return EXIT_FAILURE;
    }

    leis::device_desc DeviceDesc = {.Window = leis::GetNativeWindow(Window), .ApplicationName = "Leis Cube"};
    leis::device* Device = leis::InitDevice(&DeviceDesc);
    if (!Device) {
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    pipelines DeferredPipelines = {};
    if (!CreatePipelines(Device, &DeferredPipelines)) {
        DestroyPipelines(&DeferredPipelines);
        leis::DestroyDevice(Device);
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    leis::gpu_heap Heap = leis::CreateGpuHeap(Device, 64 * 1024 * 1024);
    u64 Offset = 0;

    leis::gpu_cpu_range<vertex> Vertices = leis::Allocate<vertex>(&Heap, &Offset, std::size(CUBE_VERTICES));
    memcpy(Vertices.Cpu, CUBE_VERTICES, sizeof(CUBE_VERTICES));

    leis::gpu_cpu_range<u32> Indices = leis::Allocate<u32>(&Heap, &Offset, std::size(CUBE_INDICES));
    memcpy(Indices.Cpu, CUBE_INDICES, sizeof(CUBE_INDICES));

    leis::gpu_cpu_range<object_data> Objects = leis::Allocate<object_data>(&Heap, &Offset, 2);

    leis::resource_descriptor_heap* ResourceHeap = leis::CreateResourceDescriptorHeap(Device, 8);
    leis::sampler_descriptor_heap* SamplerHeap = leis::CreateSamplerDescriptorHeap(Device, 1);
    if (!ResourceHeap || !SamplerHeap) {
        leis::DestroyGpuHeap(&Heap);
        leis::DestroyDevice(Device);
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    leis::gpu_cpu_range<u32> Pixels = leis::Allocate<u32>(&Heap, &Offset, TEX_SIZE * TEX_SIZE);
    for (u32 Y = 0; Y < TEX_SIZE; ++Y) {
        for (u32 X = 0; X < TEX_SIZE; ++X) {
            const u32 Checker = ((X / 8) ^ (Y / 8)) & 1;
            Pixels.Cpu[Y * TEX_SIZE + X] = Checker ? 0xFF00FFFF : 0xFFFF00FF;
        }
    }

    leis::timeline_point Completion = {.Semaphore = leis::CreateTimelineSemaphore(Device)};
    leis::command_pool* Pools[2] = {leis::CreateCommandPool(Device), leis::CreateCommandPool(Device)};

    const leis::texture_desc TextureDesc = {
        .Width = TEX_SIZE,
        .Height = TEX_SIZE,
        .Format = leis::format::FORMAT_BGRA8_UNORM,
        .Usage = leis::texture_usage::TEXTURE_USAGE_SAMPLED | leis::texture_usage::TEXTURE_USAGE_TRANSFER_DST,
    };
    leis::command_buffer* Upload = leis::BeginCommands(Pools[0]);
    leis::texture* Texture = leis::CreateTexture(Upload, &TextureDesc);
    leis::CopyMemoryToTexture(Upload, &Heap, Pixels.Gpu, Texture);
    leis::Barrier(Upload);

    Completion.Value++;
    leis::EndCommands(Upload);
    const leis::submit_desc UploadDesc = {.Commands = Upload, .Completion = Completion};
    leis::Submit(&UploadDesc);

    leis::WriteResourceDescriptor(ResourceHeap, 0, Texture);

    const leis::sampler_desc SamplerDesc = {};
    leis::WriteSamplerDescriptor(SamplerHeap, 0, &SamplerDesc);

    float3 Axis = {0, 1, 0};

    leis::texture* Albedo = nullptr;
    leis::texture* Normal = nullptr;
    leis::texture* Depth = nullptr;
    int RTWidth = 0, RTHeight = 0;

    cube_root CubeRoot = {
        .ObjectDatasPtr = Objects.Gpu,
        .VerticesPtr = Vertices.Gpu,
        .IndicesPtr = Indices.Gpu,
    };

    lighting_root LightRoot = {.AlbedoIndex = 1, .NormalIndex = 2, .DepthIndex = 3};

    while (!leis::WindowShouldClose(Window)) {
        leis::PumpEvents(Window);
        if (Completion.Value >= 2) {
            leis::WaitTimeline({.Semaphore = Completion.Semaphore, .Value = Completion.Value - 1});
        }
        leis::command_pool* Pool = Pools[Completion.Value % 2];
        leis::ResetCommandPool(Pool);
        leis::command_buffer* Cmd = leis::BeginCommands(Pool);
        leis::BindResourceDescriptorHeap(Cmd, ResourceHeap);
        leis::BindSamplerDescriptorHeap(Cmd, SamplerHeap);

        if (!leis::Acquire(Cmd)) {
            continue;
        }

        int Width = 0, Height = 0;
        leis::GetSwapchainExtent(Device, &Width, &Height);

        if (!Albedo || !Normal || !Depth || RTWidth != Width || RTHeight != Height) {
            leis::WaitIdle(Device);
            leis::DestroyTexture(Albedo);
            leis::DestroyTexture(Normal);
            leis::DestroyTexture(Depth);
            leis::texture_desc AlbedoDesc = {
                .Width = (u32)Width,
                .Height = (u32)Height,
                .Format = leis::format::FORMAT_BGRA8_UNORM,
                .Usage = leis::texture_usage::TEXTURE_USAGE_COLOR_TARGET | leis::texture_usage::TEXTURE_USAGE_SAMPLED,
            };
            Albedo = leis::CreateTexture(Cmd, &AlbedoDesc);
            leis::texture_desc NormalDesc = {
                .Width = (u32)Width,
                .Height = (u32)Height,
                .Format = leis::format::FORMAT_RGBA16_FLOAT,
                .Usage = leis::texture_usage::TEXTURE_USAGE_COLOR_TARGET | leis::texture_usage::TEXTURE_USAGE_SAMPLED,
            };
            Normal = leis::CreateTexture(Cmd, &NormalDesc);
            leis::texture_desc DepthDesc = {
                .Width = (u32)Width,
                .Height = (u32)Height,
                .Format = leis::format::FORMAT_D32_FLOAT,
                .Usage = leis::texture_usage::TEXTURE_USAGE_DEPTH_TARGET | leis::texture_usage::TEXTURE_USAGE_SAMPLED,
            };
            Depth = leis::CreateTexture(Cmd, &DepthDesc);

            leis::WriteResourceDescriptor(ResourceHeap, 1, Albedo);
            leis::WriteResourceDescriptor(ResourceHeap, 2, Normal);
            leis::WriteResourceDescriptor(ResourceHeap, 3, Depth);

            RTWidth = Width;
            RTHeight = Height;
        }

        f32 Aspect = (f32)Width / (float)Height;

        const f64 Time = leis::GetTime();
        float4x4 NearModel = glm::rotate(float4x4(1.0f), (f32)Time, -Axis);
        float4x4 FarModel = glm::translate(float4x4(1.0f), float3(0.0f, -0.5f, -2.0f)) * glm::rotate(float4x4(1.0f), (f32)Time, Axis);
        float4x4 View = glm::lookAt(float3(0, 0, 5), float3(0, 0, 0), float3(0, 1, 0));
        float4x4 Proj = glm::perspective(glm::radians(60.0f), Aspect, 0.1f, 100.0f);
        Proj[1][1] *= -1;

        Objects.Cpu[0] = {.MVP = Proj * View * NearModel, .Model = NearModel};
        Objects.Cpu[1] = {.MVP = Proj * View * FarModel, .Model = FarModel};

        LightRoot.ToLight = float3(cos(Time), 1.0f, sin(Time));

        const leis::rendering_desc GBufferPass = {.Colors = {{.Target = Albedo}, {.Target = Normal}}, .ColorCount = 2, .Depth = {.Target = Depth}};
        leis::BeginRendering(Cmd, &GBufferPass);
        leis::BindPSO(Cmd, DeferredPipelines.GBufferPipeline);
        leis::Draw(Cmd, CubeRoot, std::size(CUBE_INDICES), 2);
        leis::EndRendering(Cmd);

        const leis::rendering_desc LightningPass = {};
        leis::BeginRendering(Cmd, &LightningPass);
        leis::BindPSO(Cmd, DeferredPipelines.LightingPipeline);
        leis::SetCullMode(Cmd, leis::cull_mode::CULL_MODE_NONE);
        leis::Draw(Cmd, LightRoot, 3);
        leis::EndRendering(Cmd);
        leis::EndCommands(Cmd);

        Completion.Value++;
        const leis::submit_desc SubmitDesc = {.Commands = Cmd, .Completion = Completion};
        leis::SubmitAndPresent(&SubmitDesc);
    }

    leis::WaitIdle(Device);
    leis::DestroyTexture(Albedo);
    leis::DestroyTexture(Normal);
    leis::DestroyTexture(Depth);
    leis::DestroyTexture(Texture);
    leis::DestroyCommandPool(Pools[0]);
    leis::DestroyCommandPool(Pools[1]);
    leis::DestroyTimelineSemaphore(Completion.Semaphore);
    leis::DestroyResourceDescriptorHeap(ResourceHeap);
    leis::DestroySamplerDescriptorHeap(SamplerHeap);
    leis::DestroyGpuHeap(&Heap);
    DestroyPipelines(&DeferredPipelines);
    leis::DestroyDevice(Device);
    leis::CloseWindow(Window);
    return EXIT_SUCCESS;
}

static bool CreatePipelines(leis::device* Device, pipelines* OutPipeline) {
    const leis::graphics_pso_desc GBufferDesc = {
        .VertexSpv = leis::ReadSpv("gbuffer.vert.spv"),
        .FragmentSpv = leis::ReadSpv("gbuffer.frag.spv"),
        .ColorFormats = {leis::format::FORMAT_BGRA8_UNORM, leis::format::FORMAT_RGBA16_FLOAT},
        .ColorCount = 2,
        .EnableDepthTest = true,
        .DepthFormat = leis::format::FORMAT_D32_FLOAT
    };
    OutPipeline->GBufferPipeline = leis::CreateGraphicsPSO(Device, &GBufferDesc);
    if (!OutPipeline->GBufferPipeline) {
        fprintf(stderr, "main: CreatePipelines gbuffer pipeline failed\n");
        return false;
    }

    const leis::graphics_pso_desc LightingDesc = {
        .VertexSpv = leis::ReadSpv("lighting.vert.spv"),
        .FragmentSpv = leis::ReadSpv("lighting.frag.spv"),
        .ColorFormats = {leis::GetSwapchainFormat(Device)},
        .ColorCount = 1
    };
    OutPipeline->LightingPipeline = leis::CreateGraphicsPSO(Device, &LightingDesc);
    if (!OutPipeline->LightingPipeline) {
        fprintf(stderr, "main: CreatePipelines lighting pipeline failed\n");
        return false;
    }

    return true;
}

static void DestroyPipelines(pipelines* Pipeline) {
    if (!Pipeline) {
        return;
    }
    leis::DestroyPSO(Pipeline->GBufferPipeline);
    leis::DestroyPSO(Pipeline->LightingPipeline);
    *Pipeline = {};
}
