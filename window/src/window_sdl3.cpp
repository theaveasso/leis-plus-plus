#include "leis_window/window.hpp"

#include <assert.h>
#include <stdio.h>

#include <SDL3/SDL.h>

namespace leis::window {
    namespace {
        bool gWindowLive = false;
    }

    struct Window
    {
        SDL_Window* handle = nullptr;
        void* native = nullptr;
        bool shouldClose = false;
    };

    Window* create(const WindowCreateInfo& createinfo) noexcept
    {
        assert(!gWindowLive);
        if (!SDL_Init(SDL_INIT_VIDEO))
        {
            fprintf(stderr, "[leis.window] SDL_Init failed: %s\n", SDL_GetError());
            return nullptr;
        }

        SDL_Window* handle = SDL_CreateWindow(createinfo.title, static_cast<int>(createinfo.width), static_cast<int>(createinfo.height), SDL_WINDOW_RESIZABLE);
        if (!handle)
        {
            fprintf(stderr, "[leis.window] SDL_CreateWindow failed: %s\n", SDL_GetError());
            SDL_Quit();
            return nullptr;
        }

        void* native = SDL_GetPointerProperty(SDL_GetWindowProperties(handle), SDL_PROP_WINDOW_WIN32_HWND_POINTER, nullptr);
        if (!native)
        {
            fprintf(stderr, "[leis.window] SDL_CreateWindow fthe SDL window exposes no native handle\n");
            SDL_DestroyWindow(handle);
            SDL_Quit();
            return nullptr;
        }

        gWindowLive = true;
        return new Window{ .handle = handle, .native = native };
    }

    void destroy(Window* window) noexcept
    {
        if (!window)
            return;

        SDL_DestroyWindow(window->handle);
        delete window;
        SDL_Quit();
        gWindowLive = false;
    }

    void* nativeHandle(Window* window) noexcept
    {
        return window ? window->native : nullptr;
    }

    bool pump(Window* window) noexcept
    {
        if (!window)
            return false;

        SDL_Event event = {};
        while (SDL_PollEvent(&event))
        {
            switch (event.type)
            {
            case SDL_EVENT_QUIT:
            case SDL_EVENT_WINDOW_CLOSE_REQUESTED: {
                window->shouldClose = true;
                break;
            }
            case SDL_EVENT_KEY_DOWN:
                if (event.key.key == SDLK_ESCAPE)
                    window->shouldClose = true;
                break;
            default: break;
            }
        }
        return !window->shouldClose;
    }
} // namespace leis::window
