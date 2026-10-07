#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <ios>
#include <vector>

#include <leis/leis.h>
#include <leis/platform/window.h>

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

constexpr int WINDOW_WIDTH = 1280;
constexpr int WINDOW_HEIGHT = 720;

int main()
{
    leis::window *Window = leis::OpenWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Leis Triangle");
    if(!Window) return EXIT_FAILURE;

    const leis::device_desc DeviceDesc = {.Window = leis::GetNativeWindow(Window), .ApplicationName = "Leis Triangle"};
    leis::device *Device = leis::InitDevice(&DeviceDesc);
    if(!Device)
    {
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    const leis::graphics_pso_desc PipelineDesc = {.VertexSpv = ReadFile("triangle.vert.spv"), .FragmentSpv = ReadFile("triangle.frag.spv")};
    leis::pso *Pipeline = leis::CreateGraphicsPSO(Device, &PipelineDesc);
    if(!Pipeline)
    {
        leis::DestroyDevice(Device);
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    while(!leis::WindowShouldClose(Window))
    {
        if(!leis::Acquire(Device)) continue;
        leis::command_buffer *Cmd = leis::BeginCommands(Device);
        leis::BeginRendering(Cmd);
        leis::BindPSO(Cmd, Pipeline);
        leis::Draw(Cmd, nullptr, 3);
        leis::EndRendering(Cmd);
        leis::SubmitAndPresent(Cmd);
        leis::PumpEvents();
    }

    leis::WaitIdle(Device);
    leis::DestroyPSO(Pipeline);
    leis::DestroyDevice(Device);
    leis::CloseWindow(Window);
    return EXIT_SUCCESS;
}
