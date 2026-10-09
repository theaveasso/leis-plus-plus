#include "cube_shared.h"

struct VSOutput {
    float4 Position : SV_Position;
    float3 Color;
    float2 UV;
}

[[vk::push_constant]] ConstantBuffer<cube_root> Root;

[[vk::binding(0, 0)]] Texture2D<float4> Textures[];
[[vk::binding(0, 1)]] SamplerState Samplers[];

[shader("vertex")]
VSOutput VertMain(uint VertexId : SV_VertexID) {
    VSOutput Output;
    u32 Index = Root.IndicesPtr[VertexId];
    vertex Vertex = Root.VerticesPtr[Index];
    float4 LocalPos = float4(Vertex.Position * 0.5, 1.0f);
    Output.Position = mul(Root.MVP, LocalPos);
    Output.Color = Vertex.Color;
    Output.UV = Vertex.UV;
    return Output;
}

[shader("fragment")]
float4 FragMain(VSOutput Input) : SV_Target {
    float4 Texel = Textures[Root.TextureIndex].Sample(Samplers[Root.SamplerIndex], Input.UV);
    return Texel * float4(Input.Color, 1.0);
}
