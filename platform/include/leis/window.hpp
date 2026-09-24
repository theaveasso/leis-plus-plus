#pragma once

#include "leis/events.hpp"
#include "leis/span.hpp"
#include "leis/types.hpp"

namespace leis::window {
    void* openWindow(const char* title, uint32 width, uint32 height);
    bool pumpWindow(void* window, Events& events);
    void toggleFullscreen(void* window, bool fullscreen);
    void closeWindow(void* window);

    double timeSeconds();
    const char* basePath();

    Span<byte> readFile(const char* relativePath);
} // namespace leis::window
