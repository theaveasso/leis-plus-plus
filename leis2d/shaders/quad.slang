#include "leis2d_shared.h"

[[vk::push_constant]] ConstantBuffer<quad_root> Root;

struct VSOutput {
    float4 Position : SV_Position;
    float4 Color;
};

static const float2 CORNERS[6] = { float2(-0.5, -0.5), float2(0.5, -0.5), float2(0.5, 0.5), float2(-0.5, -0.5), float2(0.5, 0.5), float2(-0.5, 0.5) };

[shader("vertex")]
VSOutput VertMain(uint VertexId : SV_VertexID, uint InstanceId : SV_InstanceID) {
    const quad_instance Quad = Root.Quads[InstanceId];
    const float2 Local = CORNERS[VertexId] * Quad.Size;
    VSOutput Output;
    Output.Position = float4(Quad.Position + Local, 0.0, 1.0);
    Output.Color = Quad.Tint;
    return Output;
}

[shader("fragment")]
float4 FragMain(VSOutput Input) : SV_Target {
    return Input.Color;
}
