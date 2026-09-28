#include "quad_shared.h"

struct VertexOutput
{
    float4 position : SV_Position;
    float4 color : COLOR;
};

static const uint kCorners[6] = {0, 1, 2, 0, 2, 3};

[[vk::push_constant]] ConstantBuffer<QuadConstants> constants;

[shader("vertex")]
VertexOutput vertexMain(uint vertexId : SV_VertexID)
{
    VertexOutput output;
    Quad quad = constants.quads[vertexId / 6];
    uint corner = kCorners[vertexId % 6];

    float2 uv = float2(corner & 1, corner >> 1);
    float2 pixel = float2((corner == 1 || corner == 2) ? quad.max.x : quad.min.x, (corner >= 2) ? quad.max.y : quad.min.y);
    output.position = float4(pixel / constants.passSize * 2.0 - 1.0, 0.0, 1.0);

    uint c = quad.color;
    output.color = float4(float(c & 0xff), float((c >> 8) & 0xff), float((c >> 16) & 0xff), float(c >> 24)) / 255.0;
    return output;
}

[shader("fragment")]
float4 fragmentMain(VertexOutput input) : SV_Target
{
    return input.color;
}
