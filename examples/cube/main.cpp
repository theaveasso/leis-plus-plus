#include <cstdlib>
#include <fstream>
#include <ios>

#include <glm/gtc/matrix_transform.hpp>

#include <leis/leis.h>
#include <leis/platform/window.h>

#include "cube_shared.h"

std::vector<u32> ReadFile(const char *Path)
{
    std::ifstream File(Path, std::ios::ate | std::ios::binary);
    if(!File.is_open())
    {
        fprintf(stderr, "cannot open %s\n", Path);
        return {};
    }

    size_t ByteSize = (size_t)File.tellg();
    if(ByteSize <= 0 || ByteSize % 4 != 0)
    {
        fprintf(stderr, "%s is not SPIRV-V (%lld bytes)\n", Path, (long long)ByteSize);
        return {};
    }
    std::vector<u32> Words((size_t)(ByteSize / 4));
    File.seekg(0);
    if(!File.read((char *)Words.data(), ByteSize))
    {
        fprintf(stderr, "failed reading %s\n", Path);
        return {};
    }
    return Words;
}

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
        .VertexSpv = ReadFile("cube.vert.spv"),
        .FragmentSpv = ReadFile("cube.frag.spv"),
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

    cube_root NearCube = {.MVP = glm::mat4x4(1.0f), .VerticesPtr = Vertices.Gpu, .IndicesPtr = Indices.Gpu};
    cube_root FarCube = {.MVP = glm::mat4x4(1.0f), .VerticesPtr = Vertices.Gpu, .IndicesPtr = Indices.Gpu};

    float3 Axis = {0, 1, 0};

    while(!leis::WindowShouldClose(Window))
    {
        int Width = 0, Height = 0;
        leis::GetSwapchainExtent(Device, &Width, &Height);
        f32 Aspect = (f32)Width / Height;

        const f64 Time = leis::GetTime();
        mat4 NearModel = glm::rotate(mat4(1.0f), (f32)Time, -Axis);
        mat4 FarModel = glm::translate(mat4(1.0f), float3(0.0f, -0.5f, -2.0f)) * glm::rotate(mat4(1.0f), (f32)Time, Axis);
        mat4 View = glm::lookAt(float3(0, 0, 5), float3(0, 0, 0), float3(0, 1, 0));
        mat4 Proj = glm::perspective(glm::radians(60.0f), Aspect, 0.1f, 100.0f);
        Proj[1][1] *= 1.0f;

        NearCube.MVP = Proj * View * NearModel;
        FarCube.MVP = Proj * View * FarModel;

        if(!leis::Acquire(Device)) continue;
        leis::command_buffer *Commands = leis::BeginCommands(Device);
        leis::BeginRendering(Commands);
        leis::BindPSO(Commands, Pipeline);
        leis::Draw(Commands, NearCube, 36);
        leis::Draw(Commands, FarCube, 36);
        leis::EndRendering(Commands);
        leis::SubmitAndPresent(Commands);
        leis::PumpEvents();
    }

    leis::WaitIdle(Device);
    leis::DestroyGpuHeap(&Heap);
    leis::DestroyPSO(Pipeline);
    leis::DestroyDevice(Device);
    leis::CloseWindow(Window);
    return EXIT_SUCCESS;
}
