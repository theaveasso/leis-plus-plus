#pragma once

namespace leis {

    struct Window;
    Window* createWindow(const char* title, int width, int height) noexcept;
    void destroyWindow(Window* window) noexcept;

    void windowPollEvents(Window* window) noexcept;
    bool windowShouldClose(Window* window) noexcept;
} // namespace leis
