#include <stdio.h>
#include <stdlib.h>

#include <leis/platform/window.h>

int main()
{
    printf("Hello, triangle");
    leis::window *Window = leis::OpenWindow(1280, 720, "Triangle");
    if(!Window) return EXIT_FAILURE;

    while(!leis::WindowShouldClose(Window))
    {
        leis::PumpEvents();
    }

    leis::CloseWindow(Window);
    return EXIT_SUCCESS;
}
