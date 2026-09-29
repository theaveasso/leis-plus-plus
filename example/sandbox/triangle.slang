#include "triangle_shared.h"

struct vertex_output
{
    float4 Position : SV_Position;
    float3 Color : COLOR;
};

static const float3 COLORS[3] = { float3(1.0, 0.0, 0.0), float3(0.0, 1.0, 0.0), float3(0.0, 0.0, 1.0) };

[[vk::push_constant]] ConstantBuffer<triangle_constants> Constants;

[shader("vertex")]
vertex_output VertexMain(uint VertexId : SV_VertexID)
{
    vertex_output Output;
    Output.Position = float4(Constants.Positions[VertexId], 0.0, 1.0);
    Output.Color = COLORS[VertexId];
    return Output;
}

[shader("fragment")]
float4 FragmentMain(vertex_output Input) : SV_Target
{
    return float4(Input.Color, 1.0);
}
