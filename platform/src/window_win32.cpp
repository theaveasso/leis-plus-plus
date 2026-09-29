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
        constexpr const wchar_t* WINDOW_CLASS_NAME = L"LeisWindow";
        constexpr DWORD WINDOWED_STYLE = WS_OVERLAPPEDWINDOW;

        b32 IsFullscreen = false;
        WINDOWPLACEMENT WindowedPlacement{
            .length = sizeof(WINDOWPLACEMENT),
            .flags = 0,
            .showCmd = 0,
            .ptMinPosition = {},
            .ptMaxPosition = {},
            .rcNormalPosition = {},
        };
        events* CurrentEvents = nullptr;
        u32 PendingHighSurrogate = 0;
        b32 KeepRestored = false;

        void PushEvent(const event& Event)
        {
            if (!CurrentEvents)
                return;

            events& Events = *CurrentEvents;
            if (Event.Type == EventType_MouseMove && Events.Count > 0 && Events.Items[Events.Count - 1].Type == EventType_MouseMove)
            {
                Events.Items[Events.Count - 1] = Event;
                return;
            }
            if (Events.Count < MAX_EVENTS)
                Events.Items[Events.Count++] = Event;
        }

        constexpr key KeyFromLPARAM(LPARAM Lparam)
        {
            const u32 ScanCode = ((Lparam >> 16) & 0xFF) | (((Lparam >> 24) & 1) << 8);

            switch (ScanCode)
            {
            case 0x01E: return Key_A;
            case 0x030: return Key_B;
            case 0x02E: return Key_C;
            case 0x020: return Key_D;
            case 0x012: return Key_E;
            case 0x021: return Key_F;
            case 0x022: return Key_G;
            case 0x023: return Key_H;
            case 0x017: return Key_I;
            case 0x024: return Key_J;
            case 0x025: return Key_K;
            case 0x026: return Key_L;
            case 0x032: return Key_M;
            case 0x031: return Key_N;
            case 0x018: return Key_O;
            case 0x019: return Key_P;
            case 0x010: return Key_Q;
            case 0x013: return Key_R;
            case 0x01F: return Key_S;
            case 0x014: return Key_T;
            case 0x016: return Key_U;
            case 0x02F: return Key_V;
            case 0x011: return Key_W;
            case 0x02D: return Key_X;
            case 0x015: return Key_Y;
            case 0x02C: return Key_Z;
            case 0x00B: return Key_Num0;
            case 0x002: return Key_Num1;
            case 0x003: return Key_Num2;
            case 0x004: return Key_Num3;
            case 0x005: return Key_Num4;
            case 0x006: return Key_Num5;
            case 0x007: return Key_Num6;
            case 0x008: return Key_Num7;
            case 0x009: return Key_Num8;
            case 0x00A: return Key_Num9;
            case 0x03B: return Key_F1;
            case 0x03C: return Key_F2;
            case 0x03D: return Key_F3;
            case 0x03E: return Key_F4;
            case 0x03F: return Key_F5;
            case 0x040: return Key_F6;
            case 0x041: return Key_F7;
            case 0x042: return Key_F8;
            case 0x043: return Key_F9;
            case 0x044: return Key_F10;
            case 0x057: return Key_F11;
            case 0x058: return Key_F12;
            case 0x039: return Key_Space;
            case 0x01C:
            case 0x11C: return Key_Enter;
            case 0x001: return Key_Escape;
            case 0x00F: return Key_Tab;
            case 0x00E: return Key_Backspace;
            case 0x148: return Key_Up;
            case 0x150: return Key_Down;
            case 0x14B: return Key_Left;
            case 0x14D: return Key_Right;
            case 0x02A: return Key_LeftShift;
            case 0x036: return Key_RightShift;
            case 0x01D: return Key_LeftControl;
            case 0x11D: return Key_RightControl;
            case 0x038: return Key_LeftAlt;
            case 0x138: return Key_RightAlt;
            case 0x00C: return Key_Minus;
            case 0x00D: return Key_Equals;
            case 0x01A: return Key_LeftBracket;
            case 0x01B: return Key_RightBracket;
            case 0x027: return Key_Semicolon;
            case 0x028: return Key_Apostrophe;
            case 0x029: return Key_Grave;
            case 0x02B: return Key_Backslash;
            case 0x033: return Key_Comma;
            case 0x034: return Key_Period;
            case 0x035: return Key_Slash;
            default: return Key_None;
            }
        }

        mouse_button MouseButtonFromMessage(UINT Message, WPARAM Wparam)
        {
            switch (Message)
            {
            case WM_LBUTTONDOWN:
            case WM_LBUTTONUP: return MouseButton_Left;
            case WM_RBUTTONDOWN:
            case WM_RBUTTONUP: return MouseButton_Right;
            case WM_MBUTTONDOWN:
            case WM_MBUTTONUP: return MouseButton_Middle;
            case WM_XBUTTONDOWN:
            case WM_XBUTTONUP: return GET_XBUTTON_WPARAM(Wparam) == XBUTTON1 ? MouseButton_X1 : MouseButton_X2;
            default: return MouseButton_None;
            }
        }

        LRESULT HandleSize(HWND Hwnd, WPARAM Wparam, LPARAM)
        {
            if (KeepRestored && Wparam == SIZE_MINIMIZED)
                ShowWindowAsync(Hwnd, SW_RESTORE);
            return 0;
        }

        LRESULT HandleKeyDown(HWND Hwnd, UINT Message, WPARAM Wparam, LPARAM Lparam)
        {
            // Alt+Enter → toggle fullscreen.
            if (Wparam == VK_RETURN && (Lparam & (1 << 29)))
            {
                ToggleFullscreen(Hwnd, !IsFullscreen);
                return 0;
            }

            const key Key = KeyFromLPARAM(Lparam);
            if (Key == Key_None)
                return 0;

            // Bit 30 is the previous key state.
            // 0 = first press
            // 1 = auto-repeat.
            const b32 Repeat = (Lparam & (1 << 30)) != 0;
            if (!Repeat)
                PushEvent({ .Type = EventType_KeyDown, .Key = Key });

            // WM_SYSKEYDOWN is generated for Alt combinations.
            // Let Windows handle Alt+F4 and other system keys.
            if (Message == WM_SYSKEYDOWN)
                return DefWindowProcW(Hwnd, Message, Wparam, Lparam);
            return 0;
        }

        LRESULT HandleKeyUp(HWND Hwnd, UINT Message, WPARAM Wparam, LPARAM Lparam)
        {
            const key Key = KeyFromLPARAM(Lparam);
            if (Key != Key_None)
                PushEvent({ .Type = EventType_KeyUp, .Key = Key });
            return DefWindowProcW(Hwnd, Message, Wparam, Lparam);
        }

        LRESULT HandleFocusLost()
        {
            PushEvent({ .Type = EventType_FocusLost });
            return 0;
        }

        LRESULT HandleMouseMove(LPARAM Lparam)
        {
            PushEvent({ .Type = EventType_MouseMove, .X = static_cast<r32>(GET_X_LPARAM(Lparam)), .Y = static_cast<r32>(GET_Y_LPARAM(Lparam)) });
            return 0;
        }

        LRESULT HandleMouseButtonDown(HWND Hwnd, UINT Message, WPARAM Wparam)
        {
            PushEvent({ .Type = EventType_MouseButtonDown, .Button = MouseButtonFromMessage(Message, Wparam) });
            SetCapture(Hwnd);
            return Message == WM_XBUTTONDOWN ? TRUE : 0;
        }

        LRESULT HandleMouseButtonUp(HWND, UINT Message, WPARAM Wparam)
        {
            PushEvent({ .Type = EventType_MouseButtonUp, .Button = MouseButtonFromMessage(Message, Wparam) });
            constexpr UINT MOUSE_BUTTONS = MK_LBUTTON | MK_RBUTTON | MK_MBUTTON | MK_XBUTTON1 | MK_XBUTTON2;
            if ((GET_KEYSTATE_WPARAM(Wparam) & MOUSE_BUTTONS) == 0)
                ReleaseCapture();
            return Message == WM_XBUTTONUP ? TRUE : 0;
        }

        LRESULT HandleMouseWheel(WPARAM Wparam)
        {
            const r32 Delta = static_cast<r32>(GET_WHEEL_DELTA_WPARAM(Wparam)) / static_cast<r32>(WHEEL_DELTA);
            PushEvent({ .Type = EventType_MouseWheel, .X = 0.0f, .Y = Delta });
            return 0;
        }

        LRESULT HandleMouseHWheel(WPARAM Wparam)
        {
            const r32 Delta = static_cast<r32>(GET_WHEEL_DELTA_WPARAM(Wparam)) / static_cast<r32>(WHEEL_DELTA);
            PushEvent({ .Type = EventType_MouseWheel, .X = Delta, .Y = 0.0f });
            return 0;
        }

        LRESULT HandleChar(WPARAM Wparam)
        {
            const u32 Unit = static_cast<u32>(Wparam);
            if (Unit >= 0xD800 && Unit <= 0xDBFF)
            {
                PendingHighSurrogate = Unit;
                return 0;
            }

            u32 Codepoint = Unit;
            if (Unit >= 0xDC00 && Unit <= 0xDFFF)
            {
                if (PendingHighSurrogate == 0)
                    return 0;

                Codepoint = 0x10000 + ((PendingHighSurrogate - 0xD800) << 10) + (Unit - 0xDC00);
                PendingHighSurrogate = 0;
            }
            else
            {
                PendingHighSurrogate = 0;
            }

            if (Codepoint < 32 || Codepoint == 127)
                return 0;

            PushEvent({ .Type = EventType_Text, .Codepoint = Codepoint });
            return 0;
        }

        LRESULT HandleClose(HWND Hwnd)
        {
            ShowWindow(Hwnd, SW_HIDE);
            PostQuitMessage(0);
            return 0;
        }

        LRESULT CALLBACK WindowProc(HWND Hwnd, UINT Message, WPARAM Wparam, LPARAM Lparam)
        {
            switch (Message)
            {
            case WM_ERASEBKGND: return 1;
            case WM_SIZE: return HandleSize(Hwnd, Wparam, Lparam);
            case WM_KEYDOWN:
            case WM_SYSKEYDOWN: return HandleKeyDown(Hwnd, Message, Wparam, Lparam);
            case WM_KEYUP:
            case WM_SYSKEYUP: return HandleKeyUp(Hwnd, Message, Wparam, Lparam);
            case WM_SYSCHAR: return 0;
            case WM_KILLFOCUS: return HandleFocusLost();
            case WM_MOUSEMOVE: return HandleMouseMove(Lparam);
            case WM_LBUTTONDOWN:
            case WM_RBUTTONDOWN:
            case WM_MBUTTONDOWN:
            case WM_XBUTTONDOWN: return HandleMouseButtonDown(Hwnd, Message, Wparam);
            case WM_LBUTTONUP:
            case WM_RBUTTONUP:
            case WM_MBUTTONUP:
            case WM_XBUTTONUP: return HandleMouseButtonUp(Hwnd, Message, Wparam);
            case WM_MOUSEWHEEL: return HandleMouseWheel(Wparam);
            case WM_MOUSEHWHEEL: return HandleMouseHWheel(Wparam);
            case WM_CHAR: return HandleChar(Wparam);
            case WM_CLOSE: return HandleClose(Hwnd);
            default: return DefWindowProcW(Hwnd, Message, Wparam, Lparam);
            }
        }
    } // namespace

    void* OpenWindow(const char* Title, u32 Width, u32 Height)
    {
        assert(Title && Width && Height);
        SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);

        wchar_t WideTitle[256] = {};
        MultiByteToWideChar(CP_UTF8, 0, Title, -1, WideTitle, 256);

        const HINSTANCE Instance = GetModuleHandleW(nullptr);
        const WNDCLASSEXW WindowClass = {
            .cbSize = sizeof(WNDCLASSEXW),
            .style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC,
            .lpfnWndProc = WindowProc,
            .hInstance = Instance,
            .hCursor = LoadCursorA(nullptr, IDC_ARROW),
            .lpszClassName = WINDOW_CLASS_NAME,
        };
        if (!RegisterClassExW(&WindowClass) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS)
            return nullptr;

        RECT Rect = { .right = LONG(Width), .bottom = LONG(Height) };
        AdjustWindowRectExForDpi(&Rect, WINDOWED_STYLE, FALSE, 0, GetDpiForSystem());
        const HWND Hwnd = CreateWindowExW(0, WINDOW_CLASS_NAME, WideTitle, WINDOWED_STYLE, CW_USEDEFAULT, CW_USEDEFAULT, Rect.right - Rect.left, Rect.bottom - Rect.top, nullptr, nullptr, Instance, nullptr);
        if (!Hwnd)
            return nullptr;

        ShowWindow(Hwnd, SW_SHOWDEFAULT);
        return Hwnd;
    }

    b32 PumpWindow(void* Window, events& Events)
    {
        Events.Count = 0;
        CurrentEvents = &Events;
        for (;;)
        {
            MSG Message = {};
            while (PeekMessageW(&Message, nullptr, 0, 0, PM_REMOVE))
            {
                if (Message.message == WM_QUIT)
                {
                    CurrentEvents = nullptr;
                    return false;
                }
                TranslateMessage(&Message);
                DispatchMessageW(&Message);
            }

            if (!IsIconic(static_cast<HWND>(Window)))
            {
                CurrentEvents = nullptr;
                return true;
            }
            WaitMessage();
        }
    }

    void ToggleFullscreen(void* Window, b32 Fullscreen)
    {
        if (Fullscreen == IsFullscreen)
            return;

        const HWND Hwnd = static_cast<HWND>(Window);
        if (Fullscreen)
        {
            MONITORINFO Monitor = { .cbSize = sizeof(MONITORINFO) };
            GetWindowPlacement(Hwnd, &WindowedPlacement);
            GetMonitorInfoW(MonitorFromWindow(Hwnd, MONITOR_DEFAULTTONEAREST), &Monitor);
            SetWindowLongPtrW(Hwnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
            SetWindowPos(Hwnd, HWND_TOP, Monitor.rcMonitor.left, Monitor.rcMonitor.top, Monitor.rcMonitor.right - Monitor.rcMonitor.left, Monitor.rcMonitor.bottom - Monitor.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
        }
        else
        {
            SetWindowLongPtrW(Hwnd, GWL_STYLE, WINDOWED_STYLE | WS_VISIBLE);
            SetWindowPlacement(Hwnd, &WindowedPlacement);
            SetWindowPos(Hwnd, nullptr, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
        IsFullscreen = Fullscreen;
    }

    void CloseWindow(void* Window)
    {
        DestroyWindow(static_cast<HWND>(Window));
    }

    r64 TimeSeconds()
    {
        LARGE_INTEGER Frequency = {};
        LARGE_INTEGER Counter = {};
        QueryPerformanceFrequency(&Frequency);
        QueryPerformanceCounter(&Counter);
        return r64(Counter.QuadPart) / r64(Frequency.QuadPart);
    }

    const char* BasePath()
    {
        static char Path[MAX_PATH];
        if (!Path[0])
        {
            GetModuleFileNameA(nullptr, Path, MAX_PATH);
            strrchr(Path, '\\')[1] = 0;
        }
        return Path;
    }

    span<byte> ReadFile(const char* RelativePath)
    {
        char Path[MAX_PATH];
        snprintf(Path, sizeof(Path), "%s%s", BasePath(), RelativePath);
        FILE* File = fopen(Path, "rb");
        if (!File)
        {
            fprintf(stderr, "fopen failed: %s\n", Path);
            return {};
        }

        fseek(File, 0, SEEK_END);
        const s64 Size = ftell(File);
        fseek(File, 0, SEEK_SET);
        byte* Data = static_cast<byte*>(malloc(size_t(Size)));
        const size_t ReadSize = fread(Data, 1, size_t(Size), File);
        fclose(File);
        if (ReadSize != static_cast<size_t>(Size))
        {
            fprintf(stderr, "Failed reading %s\n", Path);
            free(Data);
            return {};
        }
        return { Data, size_t(Size) };
    }
} // namespace leis::window
