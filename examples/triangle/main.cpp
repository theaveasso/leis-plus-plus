#include <cstdlib>
#include <leis/leis.hpp>

int main()
{
    leis::log::init();

    leis::Window* window = leis::createWindow("triangle", 1280, 720);

    while (!leis::windowShouldClose(window))
    {
        leis::windowPollEvents(window);
    }

    leis::destroyWindow(window);
    leis::log::shutdown();
    return EXIT_SUCCESS;
}
