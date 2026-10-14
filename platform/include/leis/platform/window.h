#pragma once

#include "leis/native_window.h"
#include "leis/platform/input.h"
#include "leis/types.h"

namespace leis
{
struct window;

[[nodiscard]] window *OpenWindow(int Width, int Height, const char *Title);
void CloseWindow(window *Window);
native_window GetNativeWindow(window *Window);

[[nodiscard]] bool WindowShouldClose(window *Window);
f64 GetTime();

void WaitEvents(window *Window, input *Input = nullptr);
void PumpEvents(window *Window, input *Input = nullptr);
} // namespace leis
