#include "cube_shared.h"

#include <cstdlib>
#include <glm/gtc/matrix_transform.hpp>
#include <leis/leis.h>
#include <leis/platform/file.h>
#include <leis/platform/window.h>

constexpr int WINDOW_WIDTH = 640;
constexpr int WINDOW_HEIGHT = 480;

// clang-format off
constexpr vertex CUBE_VERTICES[24] = {
    // +Z face
    {{-1.0f, -1.0f,  1.0f}, {1.0f, 0.0f, 1.0f}, {0.0f, 0.0f}},
    {{ 1.0f, -1.0f,  1.0f}, {0.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
    {{ 1.0f,  1.0f,  1.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 1.0f}},
    {{-1.0f,  1.0f,  1.0f}, {0.2f, 0.2f, 0.2f}, {0.0f, 1.0f}},
    // -Z face
    {{ 1.0f, -1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, {0.0f, 0.0f}},
    {{-1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, {1.0f, 0.0f}},
    {{-1.0f,  1.0f, -1.0f}, {1.0f, 1.0f, 0.0f}, {1.0f, 1.0f}},
    {{ 1.0f,  1.0f, -1.0f}, {0.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},
    // -X face
    {{-1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
    {{-1.0f, -1.0f,  1.0f}, {1.0f, 0.0f, 1.0f}, {1.0f, 0.0f}},
    {{-1.0f,  1.0f,  1.0f}, {0.2f, 0.2f, 0.2f}, {1.0f, 1.0f}},
    {{-1.0f,  1.0f, -1.0f}, {1.0f, 1.0f, 0.0f}, {0.0f, 1.0f}},
    // +X face
    {{ 1.0f, -1.0f,  1.0f}, {0.0f, 1.0f, 1.0f}, {0.0f, 0.0f}},
    {{ 1.0f, -1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
    {{ 1.0f,  1.0f, -1.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
    {{ 1.0f,  1.0f,  1.0f}, {1.0f, 1.0f, 1.0f}, {0.0f, 1.0f}},
    // +Y face
    {{-1.0f,  1.0f,  1.0f}, {0.2f, 0.2f, 0.2f}, {0.0f, 0.0f}},
    {{ 1.0f,  1.0f,  1.0f}, {1.0f, 1.0f, 1.0f}, {1.0f, 0.0f}},
    {{ 1.0f,  1.0f, -1.0f}, {0.0f, 0.0f, 1.0f}, {1.0f, 1.0f}},
    {{-1.0f,  1.0f, -1.0f}, {1.0f, 1.0f, 0.0f}, {0.0f, 1.0f}},
    // -Y face
    {{-1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}, {0.0f, 0.0f}},
    {{ 1.0f, -1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}, {1.0f, 0.0f}},
    {{ 1.0f, -1.0f,  1.0f}, {0.0f, 1.0f, 1.0f}, {1.0f, 1.0f}},
    {{-1.0f, -1.0f,  1.0f}, {1.0f, 0.0f, 1.0f}, {0.0f, 1.0f}},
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

    leis::graphics_pso_desc PipelineDesc = {
        .VertexSpv = leis::ReadSpv("cube.vert.spv"),
        .FragmentSpv = leis::ReadSpv("cube.frag.spv"),
        .ColorFormats = {leis::GetSwapchainFormat(Device)},
        .EnableDepthTest = true,
        .DepthFormat = leis::format::FORMAT_D32_FLOAT,
    };
    leis::pso* Pipeline = leis::CreateGraphicsPSO(Device, &PipelineDesc);
    if (!Pipeline) {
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

    leis::resource_descriptor_heap* ResourceHeap = leis::CreateResourceDescriptorHeap(Device, 1);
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
    leis::EndCommands(Upload);

    Completion.Value++;
    const leis::submit_desc UploadDesc = {.Commands = Upload, .Completion = Completion};
    leis::Submit(&UploadDesc);

    leis::WriteResourceDescriptor(ResourceHeap, 0, Texture);

    const leis::sampler_desc SamplerDesc = {};
    leis::WriteSamplerDescriptor(SamplerHeap, 0, &SamplerDesc);

    cube_root NearCube = {.MVP = glm::mat4x4(1.0f), .VerticesPtr = Vertices.Gpu, .IndicesPtr = Indices.Gpu};
    cube_root FarCube = {.MVP = glm::mat4x4(1.0f), .VerticesPtr = Vertices.Gpu, .IndicesPtr = Indices.Gpu};

    float3 Axis = {0, 1, 0};

    leis::texture* Depth = nullptr;
    int DepthWidth = 0, DepthHeight = 0;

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

        if (!Depth || DepthWidth != Width || DepthHeight != Height) {
            leis::WaitIdle(Device);
            leis::DestroyTexture(Depth);
            leis::texture_desc DepthDesc = {
                .Width = (u32)Width,
                .Height = (u32)Height,
                .Format = leis::format::FORMAT_D32_FLOAT,
                .Usage = leis::texture_usage::TEXTURE_USAGE_DEPTH_TARGET,
            };
            Depth = leis::CreateTexture(Cmd, &DepthDesc);
            DepthWidth = Width;
            DepthHeight = Height;
        }
        f32 Aspect = (f32)Width / (float)Height;
        const f64 Time = leis::GetTime();
        float4x4 NearModel = glm::rotate(float4x4(1.0f), (f32)Time, -Axis);
        float4x4 FarModel = glm::translate(float4x4(1.0f), float3(0.0f, -0.5f, -2.0f)) * glm::rotate(float4x4(1.0f), (f32)Time, Axis);
        float4x4 View = glm::lookAt(float3(0, 0, 5), float3(0, 0, 0), float3(0, 1, 0));
        float4x4 Proj = glm::perspective(glm::radians(60.0f), Aspect, 0.1f, 100.0f);
        Proj[1][1] *= -1;

        NearCube.MVP = Proj * View * NearModel;
        FarCube.MVP = Proj * View * FarModel;

        const leis::rendering_desc RenderingDesc = {
            .Colors = {{.Clear = {0.5f, 0.5f, 0.12f, 1.0f}}},
            .Depth = {.Target = Depth},
        };
        leis::BeginRendering(Cmd, &RenderingDesc);
        leis::BindPSO(Cmd, Pipeline);
        leis::Draw(Cmd, NearCube, std::size(CUBE_INDICES));
        leis::Draw(Cmd, FarCube, std::size(CUBE_INDICES));
        leis::EndRendering(Cmd);
        leis::EndCommands(Cmd);

        Completion.Value++;
        const leis::submit_desc SubmitDesc = {.Commands = Cmd, .Completion = Completion};
        leis::SubmitAndPresent(&SubmitDesc);
    }

    leis::WaitIdle(Device);
    leis::DestroyTexture(Depth);
    leis::DestroyTexture(Texture);
    leis::DestroyResourceDescriptorHeap(ResourceHeap);
    leis::DestroySamplerDescriptorHeap(SamplerHeap);
    leis::DestroyCommandPool(Pools[0]);
    leis::DestroyCommandPool(Pools[1]);
    leis::DestroyTimelineSemaphore(Completion.Semaphore);
    leis::DestroyGpuHeap(&Heap);
    leis::DestroyPSO(Pipeline);
    leis::DestroyDevice(Device);
    leis::CloseWindow(Window);
    return EXIT_SUCCESS;
}
