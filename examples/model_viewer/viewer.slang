#include "model_viewer_shared.h"

struct VSOutput {
    float4 Position : SV_Position;
    float3 Normal;
    float2 UV;
}

[[vk::push_constant]] ConstantBuffer<draw_args> Root;

// [[vk::binding(0, 0)]] Texture2D<float4> Textures[];
// [[vk::binding(0, 1)]] SamplerState Samplers[];

[shader("vertex")]
VSOutput VertMain(uint VertexId : SV_VertexID) {
    VSOutput Output;
    u32 Index = Root.IndicesPtr[VertexId];
    vertex Vertex = Root.VerticesPtr[Index];
    float4 LocalPos = float4(Vertex.Position * 0.5, 1.0f);
    Output.Position = mul(Root.MVP, LocalPos);
    Output.Normal = Vertex.Normal;
    Output.UV = Vertex.TexCoord;
    return Output;
}

[shader("fragment")]
float4 FragMain(VSOutput Input) : SV_Target {
    // float4 Texel = Textures[Root.TextureIndex].Sample(Samplers[Root.SamplerIndex], Input.UV);
    // return Texel * float4(Input.Color, 1.0);
    return float4(Input.Normal, 1.0);
}
