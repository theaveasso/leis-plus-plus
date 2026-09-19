#pragma once

#include <leis/types.hpp>

namespace leis::window {
    struct Window;

    struct WindowCreateInfo
    {
        const char* title = "leis";
        uint32 width = 1280;
        uint32 height = 720;
    };

    [[nodiscard]] Window* create(const WindowCreateInfo& createinfo = {}) noexcept;
    void destroy(Window* window) noexcept;

    [[nodiscard]] void* nativeHandle(Window* window) noexcept;

    [[nodiscard]] bool pump(Window* window) noexcept;
} // namespace leis::window
