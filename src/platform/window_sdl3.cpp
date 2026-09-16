#include "leis/platform/window.hpp"

#include <SDL3/SDL.h>

namespace leis {

    struct Window
    {
        SDL_Window* handle = nullptr;
        bool shouldClose = false;
    };

    Window* createWindow(const char* title, int width, int height) noexcept
    {
        Window* window = new Window{};
        SDL_WindowFlags windowFlags = SDL_WINDOW_VULKAN | SDL_WINDOW_RESIZABLE | SDL_WINDOW_HIGH_PIXEL_DENSITY;

        window->handle = SDL_CreateWindow(title, width, height, windowFlags);
        return window;
    }

    void destroyWindow(Window* window) noexcept
    {
        if (!window)
            return;
        SDL_DestroyWindow(window->handle);
    }

    bool windowShouldClose(Window* window) noexcept
    {
        return window == nullptr || window->shouldClose;
    }

    void windowPollEvents(Window* window) noexcept
    {
        if (!window)
            return;

        SDL_Event event{};
        while (SDL_PollEvent(&event))
        {
            if (event.type == SDL_EVENT_QUIT)
            {
                window->shouldClose = true;
            }
            else if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE)
            {
                window->shouldClose = true;
            }
        }
    }
} // namespace leis
