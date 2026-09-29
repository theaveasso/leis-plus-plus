#include "quad_shared.h"

struct vertex_output
{
    float4 Position : SV_Position;
    float4 Color : COLOR;
};

static const uint CORNERS[6] = {0, 1, 2, 0, 2, 3};

[[vk::push_constant]] ConstantBuffer<quad_constants> Constants;

[shader("vertex")]
vertex_output VertexMain(uint VertexId : SV_VertexID)
{
    vertex_output Output;
    quad Q = Constants.Quads[VertexId / 6];
    uint Corner = CORNERS[VertexId % 6];

    float2 Pixel = float2((Corner == 1 || Corner == 2) ? Q.Max.x : Q.Min.x, (Corner >= 2) ? Q.Max.y : Q.Min.y);
    Output.Position = float4(Pixel / Constants.PassSize * 2.0 - 1.0, 0.0, 1.0);

    uint C = Q.Color;
    Output.Color = float4(float(C & 0xff), float((C >> 8) & 0xff), float((C >> 16) & 0xff), float(C >> 24)) / 255.0;
    return Output;
}

[shader("fragment")]
float4 FragmentMain(vertex_output Input) : SV_Target
{
    return Input.Color;
}
