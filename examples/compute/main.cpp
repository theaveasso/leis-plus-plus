#include <cstdio>
#include <cstdlib>

#include <leis/leis.h>
#include <leis/platform/file.h>
#include <leis/platform/window.h>

#include "compute_shared.h"

constexpr int WINDOW_WIDTH = 640;
constexpr int WINDOW_HEIGHT = 480;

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

    leis::compute_pso_desc PipelineDesc = {
        .ComputeSpv = leis::ReadSpv("compute.comp.spv"),
    };
    leis::pso *Pipeline = leis::CreateComputePSO(Device, &PipelineDesc);
    if(!Pipeline)
    {
        leis::DestroyDevice(Device);
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    leis::gpu_heap Heap = leis::CreateGpuHeap(Device, 64 * 1024);
    u64 Offset = 0;
    leis::gpu_cpu_range<u32> Numbers = leis::Allocate<u32>(&Heap, &Offset, 36);
    for(u32 Index = 0; Index < 36; ++Index) Numbers.Cpu[Index] = Index;

    compute_root Root = {.Count = 36, .NumbersPtr = Numbers.Gpu};

    leis::command_buffer *Commands = leis::BeginCommands(Device);
    leis::BindPSO(Commands, Pipeline);
    u32 GroupCountX = (36 + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
    leis::Dispatch(Commands, Root, GroupCountX);
    leis::Barrier(Commands);
    leis::Submit(Commands);
    leis::WaitForCommands(Commands);

    for(u32 Index = 0; Index < 36; ++Index) printf("Number: %d\n", Numbers.Cpu[Index]);

    leis::timeline_semaphore *Check = leis::CreateTimelineSemaphore(Device, 5);
    printf("timeline completed: %llu (expect 5)\n", leis::TimelineCompletedValue(Check));
    leis::WaitTimeline({Check, 5}); // must return immediately
    leis::DestroyTimelineSemaphore(Check);

    leis::WaitIdle(Device);
    leis::DestroyGpuHeap(&Heap);
    leis::DestroyPSO(Pipeline);
    leis::DestroyDevice(Device);
    leis::CloseWindow(Window);
    return EXIT_SUCCESS;
}
