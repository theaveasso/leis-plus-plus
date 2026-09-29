#pragma once

#include "leis/types.hpp"

namespace leis {
    static constexpr u32 MAX_EVENTS = 256;

    enum key : u8
    {
        Key_None,
        Key_A,
        Key_B,
        Key_C,
        Key_D,
        Key_E,
        Key_F,
        Key_G,
        Key_H,
        Key_I,
        Key_J,
        Key_K,
        Key_L,
        Key_M,
        Key_N,
        Key_O,
        Key_P,
        Key_Q,
        Key_R,
        Key_S,
        Key_T,
        Key_U,
        Key_V,
        Key_W,
        Key_X,
        Key_Y,
        Key_Z,

        Key_Num0,
        Key_Num1,
        Key_Num2,
        Key_Num3,
        Key_Num4,
        Key_Num5,
        Key_Num6,
        Key_Num7,
        Key_Num8,
        Key_Num9,

        Key_F1,
        Key_F2,
        Key_F3,
        Key_F4,
        Key_F5,
        Key_F6,
        Key_F7,
        Key_F8,
        Key_F9,
        Key_F10,
        Key_F11,
        Key_F12,

        Key_Space,
        Key_Enter,
        Key_Escape,
        Key_Tab,
        Key_Backspace,

        Key_Up,
        Key_Down,
        Key_Left,
        Key_Right,

        Key_LeftShift,
        Key_RightShift,
        Key_LeftControl,
        Key_RightControl,
        Key_LeftAlt,
        Key_RightAlt,

        Key_Minus,
        Key_Equals,
        Key_LeftBracket,
        Key_RightBracket,
        Key_Semicolon,
        Key_Apostrophe,
        Key_Grave,
        Key_Backslash,
        Key_Comma,
        Key_Period,
        Key_Slash,

        Key_Count
    };

    enum mouse_button : u8
    {
        MouseButton_None,
        MouseButton_Left,
        MouseButton_Right,
        MouseButton_Middle,
        MouseButton_X1,
        MouseButton_X2,

        MouseButton_Count,
    };

    enum event_type : u8
    {
        EventType_None,
        EventType_KeyDown,
        EventType_KeyUp,
        EventType_Text,
        EventType_MouseMove,
        EventType_MouseButtonDown,
        EventType_MouseButtonUp,
        EventType_MouseWheel,
        EventType_FocusLost,
    };

    struct event
    {
        event_type Type = EventType_None;
        key Key = Key_None;
        mouse_button Button = MouseButton_None;
        u32 Codepoint = 0;
        r32 X = 0.0f;
        r32 Y = 0.0f;
    };

    struct events
    {
        event Items[MAX_EVENTS] = {};
        u32 Count = 0;
    };
} // namespace leis
