#pragma once

#include <glm/gtc/matrix_transform.hpp>
#include <leis/math.h>
#include <leis/platform/input.h>

#include "model_viewer_shared.h"

struct orbit_camera
{
    float3 Target = float3(0.0f);

    f32 Yaw = 0.0f;
    f32 Pitch = 0.3f;
    f32 Distance = 2.0f;

    f32 RotationSpeed = 0.005f;
    f32 ZoomSpeed = 0.5f;
    f32 PanSpeed = 1.0f;
};

inline float3 GetOrbitCameraPosition(const orbit_camera &Camera)
{
    const f32 CosPitch = cosf(Camera.Pitch);
    const float3 Offset = {Camera.Distance * CosPitch * sinf(Camera.Yaw), Camera.Distance * sinf(Camera.Pitch), Camera.Distance * CosPitch * cosf(Camera.Yaw)};
    return Camera.Target + Offset;
}

inline float4x4 GetOrbitCameraView(const orbit_camera &Camera)
{
    const float3 Position = GetOrbitCameraPosition(Camera);
    return glm::lookAt(Position, Camera.Target, float3(0.0f, -1.0f, 0.0f));
}

inline void UpdateCamera(orbit_camera &Camera, float2 MouseDelta, const leis::input &Input)
{
    if(leis::IsDown(Input.Mouse[leis::mouse_button::MOUSE_BUTTON_LEFT]))
    {
        Camera.Yaw += (f32)MouseDelta.x * Camera.RotationSpeed;
        Camera.Pitch -= (f32)MouseDelta.y * Camera.RotationSpeed;
    }
    Camera.Pitch = Clamp(-1.55f, 1.55f, Camera.Pitch);

    Camera.Distance *= expf(-Input.WheelY * 0.1f);
    Camera.Distance = Clamp(0.1f, 100.0f, Camera.Distance);

    if(leis::IsDown(Input.Mouse[leis::mouse_button::MOUSE_BUTTON_MIDDLE]))
    {
        const float3 Position = GetOrbitCameraPosition(Camera);
        const float3 Forward = glm::normalize(Camera.Target - Position);
        const float3 Right = glm::normalize(glm::cross(Forward, float3(0.0f, -1.0f, 0.0f)));
        const float3 Up = glm::normalize(glm::cross(Right, Forward));
        const f32 Scale = Camera.Distance * Camera.PanSpeed * 0.001f;
        Camera.Target -= Right * MouseDelta.x * Scale;
        Camera.Target += Up * MouseDelta.y * Scale;
    }
}
