#pragma once

#include "leis/native_window.h"
#include "leis/platform/input.h"
#include "leis/types.h"

namespace leis
{
struct window;

struct window_desc
{
    int Width = 1280;
    int Height = 720;
    const char *Title = "Leis";
    bool Transparent = false;
    bool Decorated = true;
    bool Floating = false;
    bool Resizable = true;
};

[[nodiscard]] window *OpenWindow(const window_desc *Desc);
void CloseWindow(window *Window);

[[nodiscard]] native_window GetNativeWindow(window *Window);
[[nodiscard]] void *GetGlfwWindow(window *Window);
void GetWindowPosition(window *Window, int *XPos, int *YPos);
void SetWindowPosition(window *Window, int XPos, int YPos);

[[nodiscard]] bool IsFocused(window *Window);
[[nodiscard]] bool WindowShouldClose(window *Window);
f64 GetTime();

void WaitEvents(window *Window, input *Input = nullptr);
void PumpEvents(window *Window, input *Input = nullptr);
void WaitEventsTimeout(window *Window, input *Input, f64 Seconds);

void SetMousePassthrough(window *Window, bool On);
void PollCursorPosition(window *Window, f32 *X, f32 *Y);

void SetWindowShouldClose(window *Window, bool Value = true);
} // namespace leis
