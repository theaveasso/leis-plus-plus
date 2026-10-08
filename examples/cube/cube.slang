#include "cube_shared.h"

struct VSOutput {
    float4 Position : SV_Position;
    float3 Color;
}

[[vk::push_constant]] ConstantBuffer<cube_root> Root;

[shader("vertex")]
VSOutput VertMain(uint VertexId : SV_VertexID) {
    VSOutput Output;
    u32 Index = Root.IndicesPtr[VertexId];
    vertex Vertex = Root.VerticesPtr[Index];
    float4 LocalPos = float4(Vertex.Position * 0.5, 1.0f);
    Output.Position = mul(Root.MVP, LocalPos);
    Output.Color = Vertex.Color;
    return Output;
}

[shader("fragment")]
float4 FragMain(VSOutput Input) : SV_Target {
    return float4(Input.Color, 1.0);
}
