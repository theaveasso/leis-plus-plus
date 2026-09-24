#include <stdio.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>

#include <leis/window.hpp>

namespace lw = leis::window;

int main()
{
    void* window = lw::openWindow("Leis::Sandbox", 1280, 720);
    if (!window)
    {
        fprintf(stderr, "lw::openWindow failed\n");
        return -1;
    }

    leis::Events events;
    while (lw::pumpWindow(window, events))
    {
        Sleep(1);
    }

    lw::closeWindow(window);
    return 0;
}
