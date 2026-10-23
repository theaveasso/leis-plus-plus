#include "leis/platform/window.h"

#include "leis/platform/input.h"

#include <GLFW/glfw3.h>
#include <cassert>
#include <stdio.h>

#if defined(_WIN32)
#if !defined(NOMINMAX)
#define NOMINMAX
#endif
#if !defined(WIN32_LEAN_AND_MEAN)
#define WIN32_LEAN_AND_MEAN
#endif
#endif

#if defined(_WIN32)
#define GLFW_EXPOSE_NATIVE_WIN32
#endif
#include <GLFW/glfw3native.h>

namespace leis {
namespace {
static_assert(KEY_Z - KEY_A == GLFW_KEY_Z - GLFW_KEY_A);
static_assert(KEY_9 - KEY_0 == GLFW_KEY_9 - GLFW_KEY_0);
static_assert(KEY_F12 - KEY_F1 == GLFW_KEY_F12 - GLFW_KEY_F1);

void ProcessButton(button* Button, bool IsDown) {
    if (Button->EndedDown != IsDown) {
        Button->EndedDown = IsDown;
        ++Button->HalfTransitionCount;
    }
}

[[nodiscard]] static bool MapKey(int Key, key* Mapped) {
    switch (Key) {
        case GLFW_KEY_A:
            *Mapped = KEY_A;
            return true;
        case GLFW_KEY_B:
            *Mapped = KEY_B;
            return true;
        case GLFW_KEY_C:
            *Mapped = KEY_C;
            return true;
        case GLFW_KEY_D:
            *Mapped = KEY_D;
            return true;
        case GLFW_KEY_E:
            *Mapped = KEY_E;
            return true;
        case GLFW_KEY_F:
            *Mapped = KEY_F;
            return true;
        case GLFW_KEY_G:
            *Mapped = KEY_G;
            return true;
        case GLFW_KEY_H:
            *Mapped = KEY_H;
            return true;
        case GLFW_KEY_I:
            *Mapped = KEY_I;
            return true;
        case GLFW_KEY_J:
            *Mapped = KEY_J;
            return true;
        case GLFW_KEY_K:
            *Mapped = KEY_K;
            return true;
        case GLFW_KEY_L:
            *Mapped = KEY_L;
            return true;
        case GLFW_KEY_M:
            *Mapped = KEY_M;
            return true;
        case GLFW_KEY_N:
            *Mapped = KEY_N;
            return true;
        case GLFW_KEY_O:
            *Mapped = KEY_O;
            return true;
        case GLFW_KEY_P:
            *Mapped = KEY_P;
            return true;
        case GLFW_KEY_Q:
            *Mapped = KEY_Q;
            return true;
        case GLFW_KEY_R:
            *Mapped = KEY_R;
            return true;
        case GLFW_KEY_S:
            *Mapped = KEY_S;
            return true;
        case GLFW_KEY_T:
            *Mapped = KEY_T;
            return true;
        case GLFW_KEY_U:
            *Mapped = KEY_U;
            return true;
        case GLFW_KEY_V:
            *Mapped = KEY_V;
            return true;
        case GLFW_KEY_W:
            *Mapped = KEY_W;
            return true;
        case GLFW_KEY_X:
            *Mapped = KEY_X;
            return true;
        case GLFW_KEY_Y:
            *Mapped = KEY_Y;
            return true;
        case GLFW_KEY_Z:
            *Mapped = KEY_Z;
            return true;

        case GLFW_KEY_0:
            *Mapped = KEY_0;
            return true;
        case GLFW_KEY_1:
            *Mapped = KEY_1;
            return true;
        case GLFW_KEY_2:
            *Mapped = KEY_2;
            return true;
        case GLFW_KEY_3:
            *Mapped = KEY_3;
            return true;
        case GLFW_KEY_4:
            *Mapped = KEY_4;
            return true;
        case GLFW_KEY_5:
            *Mapped = KEY_5;
            return true;
        case GLFW_KEY_6:
            *Mapped = KEY_6;
            return true;
        case GLFW_KEY_7:
            *Mapped = KEY_7;
            return true;
        case GLFW_KEY_8:
            *Mapped = KEY_8;
            return true;
        case GLFW_KEY_9:
            *Mapped = KEY_9;
            return true;

        case GLFW_KEY_F1:
            *Mapped = KEY_F1;
            return true;
        case GLFW_KEY_F2:
            *Mapped = KEY_F2;
            return true;
        case GLFW_KEY_F3:
            *Mapped = KEY_F3;
            return true;
        case GLFW_KEY_F4:
            *Mapped = KEY_F4;
            return true;
        case GLFW_KEY_F5:
            *Mapped = KEY_F5;
            return true;
        case GLFW_KEY_F6:
            *Mapped = KEY_F6;
            return true;
        case GLFW_KEY_F7:
            *Mapped = KEY_F7;
            return true;
        case GLFW_KEY_F8:
            *Mapped = KEY_F8;
            return true;
        case GLFW_KEY_F9:
            *Mapped = KEY_F9;
            return true;
        case GLFW_KEY_F10:
            *Mapped = KEY_F10;
            return true;
        case GLFW_KEY_F11:
            *Mapped = KEY_F11;
            return true;
        case GLFW_KEY_F12:
            *Mapped = KEY_F12;
            return true;
        case GLFW_KEY_F13:
            *Mapped = KEY_F13;
            return true;
        case GLFW_KEY_F14:
            *Mapped = KEY_F14;
            return true;
        case GLFW_KEY_F15:
            *Mapped = KEY_F15;
            return true;
        case GLFW_KEY_F16:
            *Mapped = KEY_F16;
            return true;
        case GLFW_KEY_F17:
            *Mapped = KEY_F17;
            return true;
        case GLFW_KEY_F18:
            *Mapped = KEY_F18;
            return true;
        case GLFW_KEY_F19:
            *Mapped = KEY_F19;
            return true;
        case GLFW_KEY_F20:
            *Mapped = KEY_F20;
            return true;
        case GLFW_KEY_F21:
            *Mapped = KEY_F21;
            return true;
        case GLFW_KEY_F22:
            *Mapped = KEY_F22;
            return true;
        case GLFW_KEY_F23:
            *Mapped = KEY_F23;
            return true;
        case GLFW_KEY_F24:
            *Mapped = KEY_F24;
            return true;
        case GLFW_KEY_F25:
            *Mapped = KEY_F25;
            return true;

        case GLFW_KEY_UP:
            *Mapped = KEY_UP;
            return true;
        case GLFW_KEY_DOWN:
            *Mapped = KEY_DOWN;
            return true;
        case GLFW_KEY_LEFT:
            *Mapped = KEY_LEFT;
            return true;
        case GLFW_KEY_RIGHT:
            *Mapped = KEY_RIGHT;
            return true;

        case GLFW_KEY_SPACE:
            *Mapped = KEY_SPACE;
            return true;
        case GLFW_KEY_ENTER:
            *Mapped = KEY_ENTER;
            return true;
        case GLFW_KEY_ESCAPE:
            *Mapped = KEY_ESCAPE;
            return true;
        case GLFW_KEY_TAB:
            *Mapped = KEY_TAB;
            return true;
        case GLFW_KEY_BACKSPACE:
            *Mapped = KEY_BACKSPACE;
            return true;
        case GLFW_KEY_INSERT:
            *Mapped = KEY_INSERT;
            return true;
        case GLFW_KEY_DELETE:
            *Mapped = KEY_DELETE;
            return true;
        case GLFW_KEY_HOME:
            *Mapped = KEY_HOME;
            return true;
        case GLFW_KEY_END:
            *Mapped = KEY_END;
            return true;
        case GLFW_KEY_PAGE_UP:
            *Mapped = KEY_PAGE_UP;
            return true;
        case GLFW_KEY_PAGE_DOWN:
            *Mapped = KEY_PAGE_DOWN;
            return true;
        case GLFW_KEY_CAPS_LOCK:
            *Mapped = KEY_CAPS_LOCK;
            return true;
        case GLFW_KEY_SCROLL_LOCK:
            *Mapped = KEY_SCROLL_LOCK;
            return true;
        case GLFW_KEY_NUM_LOCK:
            *Mapped = KEY_NUM_LOCK;
            return true;
        case GLFW_KEY_PRINT_SCREEN:
            *Mapped = KEY_PRINT_SCREEN;
            return true;
        case GLFW_KEY_PAUSE:
            *Mapped = KEY_PAUSE;
            return true;
        case GLFW_KEY_MENU:
            *Mapped = KEY_MENU;
            return true;

        case GLFW_KEY_LEFT_SHIFT:
            *Mapped = KEY_LEFT_SHIFT;
            return true;
        case GLFW_KEY_RIGHT_SHIFT:
            *Mapped = KEY_RIGHT_SHIFT;
            return true;
        case GLFW_KEY_LEFT_CONTROL:
            *Mapped = KEY_LEFT_CONTROL;
            return true;
        case GLFW_KEY_RIGHT_CONTROL:
            *Mapped = KEY_RIGHT_CONTROL;
            return true;
        case GLFW_KEY_LEFT_ALT:
            *Mapped = KEY_LEFT_ALT;
            return true;
        case GLFW_KEY_RIGHT_ALT:
            *Mapped = KEY_RIGHT_ALT;
            return true;
        case GLFW_KEY_LEFT_SUPER:
            *Mapped = KEY_LEFT_SUPER;
            return true;
        case GLFW_KEY_RIGHT_SUPER:
            *Mapped = KEY_RIGHT_SUPER;
            return true;

        case GLFW_KEY_APOSTROPHE:
            *Mapped = KEY_APOSTROPHE;
            return true;
        case GLFW_KEY_COMMA:
            *Mapped = KEY_COMMA;
            return true;
        case GLFW_KEY_MINUS:
            *Mapped = KEY_MINUS;
            return true;
        case GLFW_KEY_PERIOD:
            *Mapped = KEY_PERIOD;
            return true;
        case GLFW_KEY_SLASH:
            *Mapped = KEY_SLASH;
            return true;
        case GLFW_KEY_SEMICOLON:
            *Mapped = KEY_SEMICOLON;
            return true;
        case GLFW_KEY_EQUAL:
            *Mapped = KEY_EQUAL;
            return true;
        case GLFW_KEY_LEFT_BRACKET:
            *Mapped = KEY_LEFT_BRACKET;
            return true;
        case GLFW_KEY_BACKSLASH:
            *Mapped = KEY_BACKSLASH;
            return true;
        case GLFW_KEY_RIGHT_BRACKET:
            *Mapped = KEY_RIGHT_BRACKET;
            return true;
        case GLFW_KEY_GRAVE_ACCENT:
            *Mapped = KEY_GRAVE;
            return true;
        case GLFW_KEY_WORLD_1:
            *Mapped = KEY_WORLD_1;
            return true;
        case GLFW_KEY_WORLD_2:
            *Mapped = KEY_WORLD_2;
            return true;

        case GLFW_KEY_KP_0:
            *Mapped = KEY_KP_0;
            return true;
        case GLFW_KEY_KP_1:
            *Mapped = KEY_KP_1;
            return true;
        case GLFW_KEY_KP_2:
            *Mapped = KEY_KP_2;
            return true;
        case GLFW_KEY_KP_3:
            *Mapped = KEY_KP_3;
            return true;
        case GLFW_KEY_KP_4:
            *Mapped = KEY_KP_4;
            return true;
        case GLFW_KEY_KP_5:
            *Mapped = KEY_KP_5;
            return true;
        case GLFW_KEY_KP_6:
            *Mapped = KEY_KP_6;
            return true;
        case GLFW_KEY_KP_7:
            *Mapped = KEY_KP_7;
            return true;
        case GLFW_KEY_KP_8:
            *Mapped = KEY_KP_8;
            return true;
        case GLFW_KEY_KP_9:
            *Mapped = KEY_KP_9;
            return true;
        case GLFW_KEY_KP_DECIMAL:
            *Mapped = KEY_KP_DECIMAL;
            return true;
        case GLFW_KEY_KP_DIVIDE:
            *Mapped = KEY_KP_DIVIDE;
            return true;
        case GLFW_KEY_KP_MULTIPLY:
            *Mapped = KEY_KP_MULTIPLY;
            return true;
        case GLFW_KEY_KP_SUBTRACT:
            *Mapped = KEY_KP_SUBTRACT;
            return true;
        case GLFW_KEY_KP_ADD:
            *Mapped = KEY_KP_ADD;
            return true;
        case GLFW_KEY_KP_ENTER:
            *Mapped = KEY_KP_ENTER;
            return true;
        case GLFW_KEY_KP_EQUAL:
            *Mapped = KEY_KP_EQUAL;
            return true;

        default:
            return false;
    }
}

void KeyCallback(GLFWwindow* Handle, int Key, int /*Scancode */, int Action, int /*Mods */) {
    if (Action == GLFW_REPEAT) {
        return;
    }

    key Mapped;
    if (!MapKey(Key, &Mapped)) {
        return;
    }

    input* Input = (input*)glfwGetWindowUserPointer(Handle);
    if (!Input) {
        return;
    }
    ProcessButton(&Input->Keys[Mapped], (Action == GLFW_PRESS) ? 1 : 0);
}

void MouseButtonCallback(GLFWwindow* Handle, int Button, int Action, int /*Mods*/) {
    mouse_button Mapped;
    switch (Button) {
        case GLFW_MOUSE_BUTTON_LEFT:
            Mapped = MOUSE_BUTTON_LEFT;
            break;
        case GLFW_MOUSE_BUTTON_RIGHT:
            Mapped = MOUSE_BUTTON_RIGHT;
            break;
        case GLFW_MOUSE_BUTTON_MIDDLE:
            Mapped = MOUSE_BUTTON_MIDDLE;
            break;
        default:
            return;
    }

    input* Input = (input*)glfwGetWindowUserPointer(Handle);
    if (!Input) {
        return;
    }
    ProcessButton(&Input->Mouse[Mapped], (Action == GLFW_PRESS) ? true : false);
}

void CursorPosCallback(GLFWwindow* Handle, double X, double Y) {
    input* Input = (input*)glfwGetWindowUserPointer(Handle);
    if (!Input) {
        return;
    }

    int WindowW = 0;
    int WindowH = 0;
    int FramebufferW = 0;
    int FramebufferH = 0;
    glfwGetWindowSize(Handle, &WindowW, &WindowH);
    glfwGetFramebufferSize(Handle, &FramebufferW, &FramebufferH);
    f64 ScaleX = (WindowW > 0) ? (f64)FramebufferW / (f64)WindowW : 1.0;
    f64 ScaleY = (WindowH > 0) ? (f64)FramebufferH / (f64)WindowH : 1.0;

    Input->MouseX = (f32)(X * ScaleX);
    Input->MouseY = (f32)(Y * ScaleY);
}

void ScrollCallback(GLFWwindow* Handle, double /*OffsetX*/, double OffsetY) {
    input* Input = (input*)glfwGetWindowUserPointer(Handle);
    if (!Input) {
        return;
    }
    Input->WheelY += (f32)OffsetY;
}

} // namespace

struct window {
    GLFWwindow* Handle;
};

namespace {
void BeginEvents(window* Window, input* Input) {
    if (!Input) {
        return;
    }
    for (u32 Index = 0; Index < KEY_COUNT; ++Index) {
        Input->Keys[Index].HalfTransitionCount = 0;
    }
    for (u32 Index = 0; Index < MOUSE_BUTTON_COUNT; ++Index) {
        Input->Mouse[Index].HalfTransitionCount = 0;
    }
    Input->WheelY = 0.0f;
    glfwSetWindowUserPointer(Window->Handle, Input);
}
} // namespace

[[nodiscard]] window* OpenWindow(const window_desc* Desc) {
    if (!glfwInit()) {
        fprintf(stderr, "window: glfwInit failed");
        return nullptr;
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, Desc->Resizable ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_TRANSPARENT_FRAMEBUFFER, Desc->Transparent ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_DECORATED, Desc->Decorated ? GLFW_TRUE : GLFW_FALSE);
    glfwWindowHint(GLFW_FLOATING, Desc->Floating ? GLFW_TRUE : GLFW_FALSE);
    GLFWwindow* Handle = glfwCreateWindow(Desc->Width, Desc->Height, Desc->Title, nullptr, nullptr);
    if (!Handle) {
        fprintf(stderr, "window: glfwCreateWindow failed");
        glfwTerminate();
        return nullptr;
    }

    glfwSetKeyCallback(Handle, KeyCallback);
    glfwSetMouseButtonCallback(Handle, MouseButtonCallback);
    glfwSetCursorPosCallback(Handle, CursorPosCallback);
    glfwSetScrollCallback(Handle, ScrollCallback);
    return new window{.Handle = Handle};
}

void CloseWindow(window* Window) {
    if (!Window->Handle) {
        return;
    }
    glfwDestroyWindow(Window->Handle);
    delete Window;
    glfwTerminate();
}

bool IsFocused(window* Window) {
    return glfwGetWindowAttrib(Window->Handle, GLFW_FOCUSED);
}

native_window GetNativeWindow(window* Window) {
#if defined(_WIN32)
    return {.Instance = GetModuleHandleW(nullptr), .Handle = glfwGetWin32Window(Window->Handle)};
#else
    return {};
#endif
}

void* GetGlfwWindow(window* Window) {
    assert(Window);
    return Window->Handle;
}

void GetWindowPosition(window* Window, int* XPos, int* YPos) {
    glfwGetWindowPos(Window->Handle, XPos, YPos);
}

void SetWindowPosition(window* Window, int XPos, int YPos) {
    glfwSetWindowPos(Window->Handle, XPos, YPos);
}

bool WindowShouldClose(window* Window) {
    return !Window->Handle || glfwWindowShouldClose(Window->Handle);
}

f64 GetTime() {
    return glfwGetTime();
}

void WaitEvents(window* Window, input* Input) {
    BeginEvents(Window, Input);
    glfwWaitEvents();
}

void PumpEvents(window* Window, input* Input) {
    BeginEvents(Window, Input);
    glfwPollEvents();
}

void WaitEventsTimeout(window* Window, input* Input, f64 Seconds) {
    BeginEvents(Window, Input);
    glfwWaitEventsTimeout(Seconds);
}

void SetMousePassthrough(window* Window, bool On) {
    glfwSetWindowAttrib(Window->Handle, GLFW_MOUSE_PASSTHROUGH, On ? GLFW_TRUE : GLFW_FALSE);
}

void PollCursorPosition(window* Window, f32* X, f32* Y) {
    f64 PX = 0, PY = 0;
    glfwGetCursorPos(Window->Handle, &PX, &PY);
    *X = (f32)PX;
    *Y = (f32)PY;
}

void SetWindowShouldClose(window* Window, bool Value) {
    glfwSetWindowShouldClose(Window->Handle, Value);
}

} // namespace leis
