#include <cstdlib>

#include <glm/gtc/matrix_transform.hpp>

#include <leis/leis.h>
#include <leis/platform/file.h>
#include <leis/platform/window.h>

#include "cube_shared.h"

constexpr int WINDOW_WIDTH = 640;
constexpr int WINDOW_HEIGHT = 480;

// clang-format off
constexpr vertex CUBE_VERTICES[8] = {
    {{-1.0f, -1.0f, -1.0f}, {1.0f, 0.0f, 0.0f}},
    {{1.0f, -1.0f, -1.0f}, {0.0f, 1.0f, 0.0f}},
    {{1.0f, 1.0f, -1.0f}, {0.0f, 0.0f, 1.0f}},
    {{-1.0f, 1.0f, -1.0f}, {1.0f, 1.0f, 0.0f}},
    {{-1.0f, -1.0f, 1.0f}, {1.0f, 0.0f, 1.0f}},
    {{1.0f, -1.0f, 1.0f}, {0.0f, 1.0f, 1.0f}},
    {{1.0f, 1.0f, 1.0f}, {1.0f, 1.0f, 1.0f}},
    {{-1.0f, 1.0f, 1.0f}, {0.2f, 0.2f, 0.2f}},
};
constexpr u32 CUBE_INDICES[36] =
{
    4, 5, 6,
    4, 6, 7,
    0, 2, 1,
    0, 3, 2,
    0, 4, 7,
    0, 7, 3,
    1, 2, 6,
    1, 6, 5,
    3, 7, 6,
    3, 6, 2,
    0, 1, 5,
    0, 5, 4,
};
// clang-format on

int main()
{
    leis::window *Window = leis::OpenWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Leis Cube");
    if(!Window) return EXIT_FAILURE;

    leis::device_desc DeviceDesc = {.Window = leis::GetNativeWindow(Window), .ApplicationName = "Leis Cube"};
    leis::device *Device = leis::InitDevice(&DeviceDesc);
    if(!Device)
    {
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    leis::graphics_pso_desc PipelineDesc = {
        .VertexSpv = leis::ReadSpv("cube.vert.spv"),
        .FragmentSpv = leis::ReadSpv("cube.frag.spv"),
        .DepthFormat = leis::format::FORMAT_D32_FLOAT,
        .EnableDepthTest = true,
    };
    leis::pso *Pipeline = leis::CreateGraphicsPSO(Device, &PipelineDesc);
    if(!Pipeline)
    {
        leis::DestroyDevice(Device);
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    leis::gpu_heap Heap = leis::CreateGpuHeap(Device, 64 * 1024);
    u64 Offset = 0;
    leis::gpu_cpu_range<vertex> Vertices = leis::Allocate<vertex>(&Heap, &Offset, 8);
    memcpy(Vertices.Cpu, CUBE_VERTICES, sizeof(CUBE_VERTICES));
    leis::gpu_cpu_range<u32> Indices = leis::Allocate<u32>(&Heap, &Offset, 36);
    memcpy(Indices.Cpu, CUBE_INDICES, sizeof(CUBE_INDICES));

    leis::texture_descriptor_heap *TextureHeap = leis::CreateTextureDescriptorHeap(Device, 1);
    leis::sampler_descriptor_heap *SamplerHeap = leis::CreateSamplerDescriptorHeap(Device, 1);
    if(!TextureHeap || !SamplerHeap)
    {
        leis::DestroyGpuHeap(&Heap);
        leis::DestroyDevice(Device);
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    cube_root NearCube = {.MVP = glm::mat4x4(1.0f), .VerticesPtr = Vertices.Gpu, .IndicesPtr = Indices.Gpu};
    cube_root FarCube = {.MVP = glm::mat4x4(1.0f), .VerticesPtr = Vertices.Gpu, .IndicesPtr = Indices.Gpu};

    float3 Axis = {0, 1, 0};

    leis::texture *Depth = nullptr;
    int DepthWidth = 0, DepthHeight = 0;

    while(!leis::WindowShouldClose(Window))
    {
        leis::PumpEvents();
        if(!leis::Acquire(Device)) continue;

        int Width = 0, Height = 0;
        leis::GetSwapchainExtent(Device, &Width, &Height);

        leis::command_buffer *Commands = leis::BeginCommands(Device);
        if(!Depth || DepthWidth != Width || DepthHeight != Height)
        {
            leis::WaitIdle(Device);
            leis::DestroyTexture(Depth);
            leis::texture_desc DepthDesc = {
                .Width = (u32)Width,
                .Height = (u32)Height,
                .Format = leis::format::FORMAT_D32_FLOAT,
                .Usage = leis::texture_usage::TEXTURE_USAGE_DEPTH_TARGET,
            };
            Depth = leis::CreateTexture(Commands, &DepthDesc);
            DepthWidth = Width;
            DepthHeight = Height;
        }

        f32 Aspect = (f32)Width / (float)Height;

        const f64 Time = leis::GetTime();
        mat4 NearModel = glm::rotate(mat4(1.0f), (f32)Time, -Axis);
        mat4 FarModel = glm::translate(mat4(1.0f), float3(0.0f, -0.5f, -2.0f)) * glm::rotate(mat4(1.0f), (f32)Time, Axis);
        mat4 View = glm::lookAt(float3(0, 0, 5), float3(0, 0, 0), float3(0, 1, 0));
        mat4 Proj = glm::perspective(glm::radians(60.0f), Aspect, 0.1f, 100.0f);

        NearCube.MVP = Proj * View * NearModel;
        FarCube.MVP = Proj * View * FarModel;

        const leis::rendering_desc RenderingDesc = {
            .Color = {.Clear = {0.1f, 0.1f, 0.12f, 1.0f}},
            .Depth = {.Target = Depth},
        };
        leis::BeginRendering(Commands, &RenderingDesc);
        leis::BindPSO(Commands, Pipeline);
        leis::Draw(Commands, NearCube, 36);
        leis::Draw(Commands, FarCube, 36);
        leis::EndRendering(Commands);
        leis::SubmitAndPresent(Commands);
    }

    leis::WaitIdle(Device);
    leis::DestroyTexture(Depth);
    leis::DestroyTextureDescriptorHeap(TextureHeap);
    leis::DestroySamplerDescriptorHeap(SamplerHeap);
    leis::DestroyGpuHeap(&Heap);
    leis::DestroyPSO(Pipeline);
    leis::DestroyDevice(Device);
    leis::CloseWindow(Window);
    return EXIT_SUCCESS;
}
