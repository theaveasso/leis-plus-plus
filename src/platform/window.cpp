#include "leis/platform/window.h"

#include <stdio.h>

#include <GLFW/glfw3.h>

#if defined(_WIN32)
#define GLFW_EXPOSE_NATIVE_WIN32
#endif
#include <GLFW/glfw3native.h>

namespace leis
{
struct window
{
    GLFWwindow *Handle;
};

[[nodiscard]] window *OpenWindow(int Width, int Height, const char *Title)
{
    if(!glfwInit())
    {
        fprintf(stderr, "window: glfwInit failed");
        return nullptr;
    }
    glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);
    glfwWindowHint(GLFW_RESIZABLE, GLFW_TRUE);
    GLFWwindow *Handle = glfwCreateWindow(Width, Height, Title, nullptr, nullptr);
    if(!Handle)
    {
        fprintf(stderr, "window: glfwCreateWindow failed");
        glfwTerminate();
        return nullptr;
    }
    return new window{.Handle = Handle};
    ;
}

void CloseWindow(window *Window)
{
    if(!Window->Handle) return;
    glfwDestroyWindow(Window->Handle);
    delete Window;
    glfwTerminate();
}

native_window GetNativeWindow(window *Window)
{
#if defined(_WIN32)
    return {.Instance = GetModuleHandleW(nullptr), .Handle = glfwGetWin32Window(Window->Handle)};
#else
    return {};
#endif
}

bool WindowShouldClose(window *Window) { return !Window->Handle || glfwWindowShouldClose(Window->Handle); }

f64 GetTime() { return glfwGetTime(); }

void PumpEvents() { glfwPollEvents(); }
} // namespace leis
