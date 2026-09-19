#include <leis/leis.hpp>
#include <leis_window/window.hpp>

#include <stdlib.h>

namespace wnd = leis::window;

int main()
{
    wnd::Window* window = wnd::create();
    if (!window)
        return EXIT_FAILURE;

    while (wnd::pump(window))
    {
    }

    wnd::destroy(window);
    return EXIT_SUCCESS;
}
