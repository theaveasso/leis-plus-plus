#include <stdio.h>
#include <stdlib.h>

#include <leis/leis.h>
#include <leis/platform/window.h>

int main()
{
    printf("Hello, triangle");
    leis::window *Window = leis::OpenWindow(1280, 720, "Triangle");
    if(!Window) return EXIT_FAILURE;

    const leis::device_desc DeviceDesc = {.Window = leis::GetNativeWindow(Window), .ApplicationName = "Leis Triangle"};
    leis::device *Device = leis::InitDevice(&DeviceDesc);
    if(!Window)
    {
        leis::CloseWindow(Window);
        return EXIT_FAILURE;
    }

    while(!leis::WindowShouldClose(Window))
    {
        leis::PumpEvents();
    }

    leis::DestroyDevice(Device);
    leis::CloseWindow(Window);
    return EXIT_SUCCESS;
}
