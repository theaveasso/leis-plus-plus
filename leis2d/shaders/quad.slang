#include "leis2d_shared.h"

[[vk::push_constant]] ConstantBuffer<quad_root> Root;
[[vk::binding(0, 0)]] Texture2D<float4> Textures[];
[[vk::binding(0, 1)]] SamplerState Samplers[];

struct VSOutput {
    float4 Position : SV_Position;
    float4 Color;
    float2 UV;
    nointerpolation uint TextureIndex;
};

static const float2 CORNERS[6] = {
    float2(-0.5, -0.5), float2(0.5, -0.5), float2(0.5, 0.5),
    float2(-0.5, -0.5), float2(0.5, 0.5), float2(-0.5, 0.5)
};

[shader("vertex")]
VSOutput VertMain(uint VertexId : SV_VertexID, uint InstanceId : SV_InstanceID) {
    const quad_instance Quad = Root.Quads[InstanceId];
    const float2 Local = CORNERS[VertexId] * Quad.Size;
    const float2 Pixel = Quad.Position + Local;
    const float2 Screen = (Pixel - Root.CameraPosition) * Root.CameraZoom + Root.ScreenSize / 2;
    const float2 Ndc = Screen / Root.ScreenSize * 2.0 - 1.0;

    const float2 T = CORNERS[VertexId] + 0.5;
    VSOutput Output;
    Output.Position = float4(Ndc, 0.0, 1.0);
    Output.Color = Quad.Tint;
    Output.UV = lerp(Quad.UVRect.xy, Quad.UVRect.zw, T);
    Output.TextureIndex = Quad.TextureIndex;
    return Output;
}

[shader("fragment")]
float4 FragMain(VSOutput Input) : SV_Target {
    float4 Texel = Textures[NonUniformResourceIndex(Input.TextureIndex)].Sample(Samplers[0], Input.UV);
    return Texel * Input.Color;
}
