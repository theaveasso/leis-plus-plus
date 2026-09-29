#pragma once

#include "leis/events.hpp"
#include "leis/span.hpp"
#include "leis/types.hpp"

namespace leis::window {
    void* OpenWindow(const char* Title, u32 Width, u32 Height);
    b32 PumpWindow(void* Window, events& Events);
    void ToggleFullscreen(void* Window, b32 Fullscreen);
    void CloseWindow(void* Window);

    r64 TimeSeconds();
    const char* BasePath();

    span<byte> ReadFile(const char* RelativePath);
} // namespace leis::window
