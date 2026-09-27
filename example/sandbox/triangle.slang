#include "triangle_shared.h"

struct VertexOutput
{
    float4 position : SV_Position;
    float3 color : COLOR;
};

static const float3 kColors[3] = { float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0) };

[[vk::push_constant]] ConstantBuffer<TriangleConstants> constants;

[shader("vertex")]
VertexOutput vertexMain(uint vertexId : SV_VertexID)
{
    VertexOutput output;
    output.position = float4(constants.positions[vertexId], 0.0, 1.0);
    output.color = kColors[vertexId];
    return output;
}

[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target
{
    return float4(input.color, 1.0);
}
