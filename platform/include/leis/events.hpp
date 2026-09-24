#pragma once

#include "leis/types.hpp"

namespace leis {
    static constexpr uint32 MAX_EVENTS = 256;

    enum class Key : uint8
    {
        NONE,
        A,
        B,
        C,
        D,
        E,
        F,
        G,
        H,
        I,
        J,
        K,
        L,
        M,
        N,
        O,
        P,
        Q,
        R,
        S,
        T,
        U,
        V,
        W,
        X,
        Y,
        Z,

        NUM_0,
        NUM_1,
        NUM_2,
        NUM_3,
        NUM_4,
        NUM_5,
        NUM_6,
        NUM_7,
        NUM_8,
        NUM_9,

        F1,
        F2,
        F3,
        F4,
        F5,
        F6,
        F7,
        F8,
        F9,
        F10,
        F11,
        F12,

        SPACE,
        ENTER,
        ESCAPE,
        TAB,
        BACKSPACE,

        UP,
        DOWN,
        LEFT,
        RIGHT,

        LEFT_SHIFT,
        RIGHT_SHIFT,
        LEFT_CONTROL,
        RIGHT_CONTROL,
        LEFT_ALT,
        RIGHT_ALT,

        MINUS,
        EQUALS,
        LEFT_BRACKET,
        RIGHT_BRACKET,
        SEMICOLON,
        APOSTROPHE,
        GRAVE,
        BACKSLASH,
        COMMA,
        PERIOD,
        SLASH,

        COUNT
    };

    enum class MouseButton : uint8
    {
        NONE,
        LEFT,
        RIGHT,
        MIDDLE,
        X1,
        X2,

        COUNT,
    };

    enum class EventType : uint8
    {
        NONE,
        KEY_DOWN,
        KEY_UP,
        TEXT,
        MOUSE_MOVE,
        MOUSE_BUTTON_DOWN,
        MOUSE_BUTTON_UP,
        MOUSE_WHEEL,
        FOCUS_LOST,
    };

    struct Event
    {
        EventType type = EventType::NONE;
        Key key = Key::NONE;
        MouseButton button = MouseButton::NONE;
        uint32 codepoint = 0;
        float x = 0.0f;
        float y = 0.0f;
    };

    struct Events
    {
        Event items[MAX_EVENTS] = {};
        uint32 count = 0;
    };
} // namespace leis
