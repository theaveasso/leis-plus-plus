#pragma once

#include "leis/leis.h"

#include "leis2d_shared.h"

namespace leis2d
{
struct renderer;
struct transform_tree;

inline constexpr u32 INVALID_INDEX = ~0u;

struct camera
{
    float2 Position = {0.0f, 0.0f};
    f32 Zoom = 1.0f;
};

struct node
{
    u32 Index = INVALID_INDEX;
};

struct texture_handle
{
    u32 Index = 0;
};

struct local_transform
{
    float2 Position = {0.0f, 0.0f};
    float2 Scale = {1.0f, 1.0f};
    f32 Rotation = 0;
};

struct rect
{
    float2 Position;
    float2 Size;
};

struct sprite
{
    transform2d Transform = {.X = {1.0f, 0.0f}, .Y = {0.0f, 1.0f}, .Origin = {0.0f, 0.0f}};
    float2 Size = {0, 0};
    float2 Pivot = {0.5f, 0.5f};
    rect Source = {};
    texture_handle Texture;
    float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f};
};

struct renderer_desc

{
    leis::device *Device = nullptr;
    leis::format ColorFormat = leis::format::FORMAT_UNDEFINED;
    u32 FramesInFlight = 2;
    u32 MaxQuads = 65536;
};

[[nodiscard]] renderer *CreateRenderer(const renderer_desc *Desc);
void DestroyRenderer(renderer *Renderer);

[[nodiscard]] inline bool IsValid(texture_handle H) { return H.Index != INVALID_INDEX; }

[[nodiscard]] inline bool IsValid(node N) { return N.Index != INVALID_INDEX; }

[[nodiscard]] texture_handle LoadTexture(renderer *Renderer, const char *Path);

[[nodiscard]] bool BeginFrame(renderer *Renderer, const camera &Camera, float4 ClearColor = {1.0f, 0.9f, 0.2f, 1.0f});
void EndFrame(renderer *Renderer);
[[nodiscard]] leis::command_buffer *GetFrameCommands(renderer *Renderer);

[[nodiscard]] transform_tree *CreateTransformTree(u32 Capacity);
void DestroyTransformTree(transform_tree *Tree);
[[nodiscard]] node AddNode(transform_tree *Tree, node Parent = {}, local_transform Local = {});
local_transform *GetLocal(transform_tree *Tree, node Node);
transform2d GetWorld(const transform_tree *Tree, node Node);
void UpdateWorld(transform_tree *Tree);

[[nodiscard]] transform2d MakeTransform(local_transform Local);
[[nodiscard]] float2 TransformPoint(const transform2d &Transform, float2 Point);
[[nodiscard]] float2 TransformVector(const transform2d &Transform, float2 Vector);
[[nodiscard]] transform2d Combine(const transform2d &Parent, const transform2d &Child);

void DrawRect(renderer *Renderer, float2 Position, float2 Size, float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f});
void DrawSprite(renderer *Renderer, float2 Position, float2 Size, texture_handle Texture, float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f});
void DrawSprite(renderer *Renderer, float2 Position, float2 Size, rect Src, texture_handle Texture, float4 Tint = {1.0f, 1.0f, 1.0f, 1.0f});
void DrawSprite(renderer *Renderer, const sprite &Sprite);
} // namespace leis2d
