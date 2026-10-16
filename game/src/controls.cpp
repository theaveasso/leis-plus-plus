#include "controls.h"

void MapControls(const leis::input &Input, controls *Controls)
{
    using namespace leis;

    Controls->Cursor = float2(Input.MouseX, Input.MouseY);

    Controls->PanUp = Input.Keys[KEY_W];
    Controls->PanDown = Input.Keys[KEY_S];
    Controls->PanLeft = Input.Keys[KEY_A];
    Controls->PanRight = Input.Keys[KEY_D];
    Controls->DragCamera = Input.Mouse[MOUSE_BUTTON_MIDDLE];
    Controls->Zoom = Input.WheelY;

    Controls->Place = Input.Mouse[MOUSE_BUTTON_LEFT];
    Controls->Remove = Input.Mouse[MOUSE_BUTTON_RIGHT];
    Controls->Rotate = Input.Keys[KEY_R];
    Controls->Cancel = Input.Keys[KEY_ESCAPE];
    for(u32 I = 0; I < SELECT_SLOTS; ++I) Controls->Select[I] = Input.Keys[KEY_1 + I];

    Controls->ToggleLines = Input.Keys[KEY_F1];
}
