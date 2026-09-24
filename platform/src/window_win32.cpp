#define _CRT_SECURE_NO_WARNINGS
#include "leis/window.hpp"

#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <windowsx.h>
#else
#endif

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

namespace leis::window {
    namespace {
        constexpr const wchar_t* windowClassName = L"LeisWindow";
        constexpr DWORD windowedStyle = WS_OVERLAPPEDWINDOW;

        bool isFullscreen = false;
        WINDOWPLACEMENT windowedPlacement{
            .length = sizeof(WINDOWPLACEMENT),
            .flags = 0,
            .showCmd = 0,
            .ptMinPosition = {},
            .ptMaxPosition = {},
            .rcNormalPosition = {},
        };
        Events* currentEvents = nullptr;
        uint32 pendingHighSurrogate = 0;
        bool keepRestored = false;

        void pushEvent(const Event& event)
        {
            if (!currentEvents)
                return;

            Events& events = *currentEvents;
            if (event.type == EventType::MOUSE_MOVE && events.count > 0 && events.items[events.count - 1].type == EventType::MOUSE_MOVE)
            {
                events.items[events.count - 1] = event;
                return;
            }
            if (events.count < MAX_EVENTS)
                events.items[events.count++] = event;
        }

        constexpr Key keyFromLPARAM(LPARAM lparam)
        {
            const uint32 scan_code = ((lparam >> 16) & 0xFF) | (((lparam >> 24) & 1) << 8);

            switch (scan_code)
            {
            case 0x01E: return Key::A;
            case 0x030: return Key::B;
            case 0x02E: return Key::C;
            case 0x020: return Key::D;
            case 0x012: return Key::E;
            case 0x021: return Key::F;
            case 0x022: return Key::G;
            case 0x023: return Key::H;
            case 0x017: return Key::I;
            case 0x024: return Key::J;
            case 0x025: return Key::K;
            case 0x026: return Key::L;
            case 0x032: return Key::M;
            case 0x031: return Key::N;
            case 0x018: return Key::O;
            case 0x019: return Key::P;
            case 0x010: return Key::Q;
            case 0x013: return Key::R;
            case 0x01F: return Key::S;
            case 0x014: return Key::T;
            case 0x016: return Key::U;
            case 0x02F: return Key::V;
            case 0x011: return Key::W;
            case 0x02D: return Key::X;
            case 0x015: return Key::Y;
            case 0x02C: return Key::Z;
            case 0x00B: return Key::NUM_0;
            case 0x002: return Key::NUM_1;
            case 0x003: return Key::NUM_2;
            case 0x004: return Key::NUM_3;
            case 0x005: return Key::NUM_4;
            case 0x006: return Key::NUM_5;
            case 0x007: return Key::NUM_6;
            case 0x008: return Key::NUM_7;
            case 0x009: return Key::NUM_8;
            case 0x00A: return Key::NUM_9;
            case 0x03B: return Key::F1;
            case 0x03C: return Key::F2;
            case 0x03D: return Key::F3;
            case 0x03E: return Key::F4;
            case 0x03F: return Key::F5;
            case 0x040: return Key::F6;
            case 0x041: return Key::F7;
            case 0x042: return Key::F8;
            case 0x043: return Key::F9;
            case 0x044: return Key::F10;
            case 0x057: return Key::F11;
            case 0x058: return Key::F12;
            case 0x039: return Key::SPACE;
            case 0x01C:
            case 0x11C: return Key::ENTER;
            case 0x001: return Key::ESCAPE;
            case 0x00F: return Key::TAB;
            case 0x00E: return Key::BACKSPACE;
            case 0x148: return Key::UP;
            case 0x150: return Key::DOWN;
            case 0x14B: return Key::LEFT;
            case 0x14D: return Key::RIGHT;
            case 0x02A: return Key::LEFT_SHIFT;
            case 0x036: return Key::RIGHT_SHIFT;
            case 0x01D: return Key::LEFT_CONTROL;
            case 0x11D: return Key::RIGHT_CONTROL;
            case 0x038: return Key::LEFT_ALT;
            case 0x138: return Key::RIGHT_ALT;
            case 0x00C: return Key::MINUS;
            case 0x00D: return Key::EQUALS;
            case 0x01A: return Key::LEFT_BRACKET;
            case 0x01B: return Key::RIGHT_BRACKET;
            case 0x027: return Key::SEMICOLON;
            case 0x028: return Key::APOSTROPHE;
            case 0x029: return Key::GRAVE;
            case 0x02B: return Key::BACKSLASH;
            case 0x033: return Key::COMMA;
            case 0x034: return Key::PERIOD;
            case 0x035: return Key::SLASH;
            default: return Key::NONE;
            }
        }

        MouseButton mouseButtonFromMessage(UINT message, WPARAM wparam)
        {
            switch (message)
            {
            case WM_LBUTTONDOWN:
            case WM_LBUTTONUP: return MouseButton::LEFT;
            case WM_RBUTTONDOWN:
            case WM_RBUTTONUP: return MouseButton::RIGHT;
            case WM_MBUTTONDOWN:
            case WM_MBUTTONUP: return MouseButton::MIDDLE;
            case WM_XBUTTONDOWN:
            case WM_XBUTTONUP: return GET_XBUTTON_WPARAM(wparam) == XBUTTON1 ? MouseButton::X1 : MouseButton::X2;
            default: return MouseButton::NONE;
            }
        }

        LRESULT handleSize(HWND hwnd, WPARAM wparam, LPARAM)
        {
            if (keepRestored && wparam == SIZE_MINIMIZED)
                ShowWindowAsync(hwnd, SW_RESTORE);
            return 0;
        }

        LRESULT handleKeyDown(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
        {
            // Alt+Enter → toggle fullscreen.
            if (wparam == VK_RETURN && (lparam & (1 << 29)))
            {
                toggleFullscreen(hwnd, !isFullscreen);
                return 0;
            }

            const Key key = keyFromLPARAM(lparam);
            if (key == Key::NONE)
                return 0;

            // Bit 30 is the previous key state.
            // 0 = first press
            // 1 = auto-repeat.
            const bool repeat = (lparam & (1 << 30)) != 0;
            if (!repeat)
                pushEvent({ .type = leis::EventType::KEY_DOWN, .key = key });

            // WM_SYSKEYDOWN is generated for Alt combinations.
            // Let Windows handle Alt+F4 and other system keys.
            if (message == WM_SYSKEYDOWN)
                return DefWindowProcW(hwnd, message, wparam, lparam);
            return 0;
        }

        LRESULT handleKeyUp(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
        {
            const Key key = keyFromLPARAM(lparam);
            if (key != Key::NONE)
                pushEvent({ .type = EventType::KEY_UP, .key = key });
            return DefWindowProcW(hwnd, message, wparam, lparam);
        }

        LRESULT handleFocusLost()
        {
            pushEvent({ .type = leis::EventType::FOCUS_LOST });
            return 0;
        }

        LRESULT handleMouseMove(LPARAM lparam)
        {
            pushEvent({ .type = leis::EventType::MOUSE_MOVE, .x = static_cast<float>(GET_X_LPARAM(lparam)), .y = static_cast<float>(GET_Y_LPARAM(lparam)) });
            return 0;
        }

        LRESULT handleMouseButtonDown(HWND hwnd, UINT message, WPARAM wparam)
        {
            pushEvent({ .type = leis::EventType::MOUSE_BUTTON_DOWN, .button = mouseButtonFromMessage(message, wparam) });
            SetCapture(hwnd);
            return message == WM_XBUTTONDOWN ? TRUE : 0;
        }

        LRESULT handleMouseButtonUp(HWND, UINT message, WPARAM wparam)
        {
            pushEvent({ .type = leis::EventType::MOUSE_BUTTON_UP, .button = mouseButtonFromMessage(message, wparam) });
            constexpr UINT mouseButtons = MK_LBUTTON | MK_RBUTTON | MK_MBUTTON | MK_XBUTTON1 | MK_XBUTTON2;
            if ((GET_KEYSTATE_WPARAM(wparam) & mouseButtons) == 0)
                ReleaseCapture();
            return message == WM_XBUTTONUP ? TRUE : 0;
        }

        LRESULT handleMouseWheel(WPARAM wparam)
        {
            const float delta = static_cast<float>(GET_WHEEL_DELTA_WPARAM(wparam)) / static_cast<float>(WHEEL_DELTA);
            pushEvent({ .type = leis::EventType::MOUSE_WHEEL, .x = 0.0f, .y = delta });
            return 0;
        }

        LRESULT handleMouseHWheel(WPARAM wparam)
        {
            const float delta = static_cast<float>(GET_WHEEL_DELTA_WPARAM(wparam)) / static_cast<float>(WHEEL_DELTA);
            pushEvent({ .type = leis::EventType::MOUSE_WHEEL, .x = delta, .y = 0.0f });
            return 0;
        }

        LRESULT handleChar(WPARAM wparam)
        {
            const uint32 unit = static_cast<uint32>(wparam);
            if (unit >= 0xD800 && unit <= 0xDBFF)
            {
                pendingHighSurrogate = unit;
                return 0;
            }

            uint32 codepoint = unit;
            if (unit >= 0xDC00 && unit <= 0xDFFF)
            {
                if (pendingHighSurrogate == 0)
                    return 0;

                codepoint = 0x10000 + ((pendingHighSurrogate - 0xD800) << 10) + (unit - 0xDC00);
                pendingHighSurrogate = 0;
            }
            else
            {
                pendingHighSurrogate = 0;
            }

            if (codepoint < 32 || codepoint == 127)
                return 0;

            pushEvent({ .type = EventType::TEXT, .codepoint = codepoint });
            return 0;
        }

        LRESULT handleClose(HWND hwnd)
        {
            ShowWindow(hwnd, SW_HIDE);
            PostQuitMessage(0);
            return 0;
        }

        LRESULT CALLBACK windowProc(HWND hwnd, UINT message, WPARAM wparam, LPARAM lparam)
        {
            switch (message)
            {
            case WM_ERASEBKGND: return 1;
            case WM_SIZE: return handleSize(hwnd, wparam, lparam);
            case WM_KEYDOWN:
            case WM_SYSKEYDOWN: return handleKeyDown(hwnd, message, wparam, lparam);
            case WM_KEYUP:
            case WM_SYSKEYUP: return handleKeyUp(hwnd, message, wparam, lparam);
            case WM_SYSCHAR: return 0;
            case WM_KILLFOCUS: return handleFocusLost();
            case WM_MOUSEMOVE: return handleMouseMove(lparam);
            case WM_LBUTTONDOWN:
            case WM_RBUTTONDOWN:
            case WM_MBUTTONDOWN:
            case WM_XBUTTONDOWN: return handleMouseButtonDown(hwnd, message, wparam);
            case WM_LBUTTONUP:
            case WM_RBUTTONUP:
            case WM_MBUTTONUP:
            case WM_XBUTTONUP: return handleMouseButtonUp(hwnd, message, wparam);
            case WM_MOUSEWHEEL: return handleMouseWheel(wparam);
            case WM_MOUSEHWHEEL: return handleMouseHWheel(wparam);
            case WM_CHAR: return handleChar(wparam);
            case WM_CLOSE: return handleClose(hwnd);
            default: return DefWindowProcW(hwnd, message, wparam, lparam);
            }
        }
    } // namespace

    void* openWindow(const char* title, uint32 width, uint32 height)
    {
        assert(title && width && height);
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        wchar_t wideTitle[256] = {};
        MultiByteToWideChar(CP_UTF8, 0, title, -1, wideTitle, 256);

        const HINSTANCE instance = GetModuleHandleW(nullptr);
        WNDCLASSEXW windowClass = {};
        windowClass.cbSize = sizeof(WNDCLASSEXW);
        windowClass.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
        windowClass.lpfnWndProc = windowProc;
        windowClass.hInstance = instance;
        windowClass.hCursor = LoadCursorA(nullptr, IDC_ARROW);
        windowClass.lpszClassName = windowClassName;
        if (!RegisterClassExW(&windowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return nullptr;

        RECT rect = {};
        rect.right = LONG(width);
        rect.bottom = LONG(height);
        AdjustWindowRectExForDpi(&rect, windowedStyle, FALSE, 0, GetDpiForSystem());
        const HWND hwnd = CreateWindowExW(0, windowClassName, wideTitle, windowedStyle, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top, nullptr, nullptr, instance, nullptr);
        if (!hwnd)
            return nullptr;

        ShowWindow(hwnd, SW_SHOWDEFAULT);
        return hwnd;
    }

    bool pumpWindow(void* window, Events& events)
    {
        events.count = 0;
        currentEvents = &events;
        for (;;)
        {
            MSG message = {};
            while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE))
            {
                if (message.message == WM_QUIT)
                {
                    currentEvents = nullptr;
                    return false;
                }
                TranslateMessage(&message);
                DispatchMessageW(&message);
            }

            if (!IsIconic(static_cast<HWND>(window)))
            {
                currentEvents = nullptr;
                return true;
            }
            WaitMessage();
        }
    }

    void toggleFullscreen(void* window, bool fullscreen)
    {
        if (fullscreen == isFullscreen)
            return;

        const HWND hwnd = static_cast<HWND>(window);
        if (fullscreen)
        {
            MONITORINFO monitor = {};
            monitor.cbSize = sizeof(monitor);
            GetWindowPlacement(hwnd, &windowedPlacement);
            GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &monitor);
            SetWindowLongPtrW(hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
            SetWindowPos(hwnd, HWND_TOP, monitor.rcMonitor.left, monitor.rcMonitor.top, monitor.rcMonitor.right - monitor.rcMonitor.left, monitor.rcMonitor.bottom - monitor.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
        }
        else
        {
            SetWindowLongPtrW(hwnd, GWL_STYLE, windowedStyle | WS_VISIBLE);
            SetWindowPlacement(hwnd, &windowedPlacement);
            SetWindowPos(hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
        isFullscreen = fullscreen;
    }

    void closeWindow(void* window)
    {
        DestroyWindow(static_cast<HWND>(window));
    }

    double timeSeconds()
    {
        LARGE_INTEGER frequency = {};
        LARGE_INTEGER counter = {};
        QueryPerformanceFrequency(&frequency);
        QueryPerformanceCounter(&counter);
        return double(counter.QuadPart) / double(frequency.QuadPart);
    }

    const char* basePath()
    {
        static char path[MAX_PATH];
        if (!path[0])
        {
            GetModuleFileNameA(nullptr, path, MAX_PATH);
            strrchr(path, '\\')[1] = 0;
        }
        return path;
    }

    Span<byte> readFile(const char* relativePath)
    {
        char path[MAX_PATH];
        snprintf(path, sizeof(path), "%s%s", basePath(), relativePath);
        FILE* file = fopen(path, "rb");
        if (!file)
        {
            fprintf(stderr, "fopen failed: %s\n", path);
            return {};
        }

        fseek(file, 0, SEEK_END);
        const int64 size = ftell(file);
        fseek(file, 0, SEEK_SET);
        byte* data = static_cast<byte*>(malloc(size_t(size)));
        const size_t read_size = fread(data, 1, size_t(size), file);
        fclose(file);
        if (read_size != static_cast<size_t>(size))
        {
            fprintf(stderr, "Failed reading %s\n", path);
            free(data);
            return {};
        }
        return { data, size_t(size) };
    }
} // namespace leis::window
