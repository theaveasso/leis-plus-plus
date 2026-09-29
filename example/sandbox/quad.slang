#include "quad_shared.h"

struct VertexOutput
{
    float4 position : SV_Position;
    float4 color : COLOR;
};

static const uint kCorners[6] = {0, 1, 2, 0, 2, 3};

[[vk::push_constant]] ConstantBuffer<quad_constants> constants;

[shader("vertex")]
VertexOutput vertexMain(uint vertexId : SV_VertexID)
{
    VertexOutput output;
    quad q = constants.Quads[vertexId / 6];
    uint corner = kCorners[vertexId % 6];

    float2 pixel = float2((corner == 1 || corner == 2) ? q.Max.x : q.Min.x, (corner >= 2) ? q.Max.y : q.Min.y);
    output.position = float4(pixel / constants.PassSize * 2.0 - 1.0, 0.0, 1.0);

    uint c = q.Color;
    output.color = float4(float(c & 0xff), float((c >> 8) & 0xff), float((c >> 16) & 0xff), float(c >> 24)) / 255.0;
    return output;
}

[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target
{
    return input.color;
}
