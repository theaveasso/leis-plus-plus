#include "deferred_shared.h"

struct VSOutput {
    float4 Position : SV_Position;
    float3 Color;
    float3 Normal;
    float2 UV;
}

struct GBufferOutput {
    float4 Albedo : SV_Target0;
    float4 Normal : SV_Target1;
};

[[vk::push_constant]] ConstantBuffer<cube_root> Root;

[[vk::binding(0, 0)]] Texture2D<float4> Textures[];
[[vk::binding(0, 1)]] SamplerState Samplers[];

[shader("vertex")]
VSOutput VertMain(uint VertexId : SV_VertexID, uint InstanceId : SV_InstanceID) {
    object_data Object = Root.ObjectDatasPtr[InstanceId];

    u32 Index = Root.IndicesPtr[VertexId];
    vertex Vertex = Root.VerticesPtr[Index];
    float4 LocalPos = float4(Vertex.Position * 0.5, 1.0f);

    VSOutput Output;
    Output.Position = mul(Object.MVP, LocalPos);
    Output.Color = Vertex.Color;
    Output.Normal = mul((float3x3)Object.Model, Vertex.Normal);
    Output.UV = Vertex.UV;
    return Output;
}

[shader("fragment")]
GBufferOutput FragMain(VSOutput Input) {
    GBufferOutput Output;

    float4 Texel = Textures[Root.TextureIndex].Sample(Samplers[Root.SamplerIndex], Input.UV);
    Output.Albedo = Texel * float4(Input.Color, 1.0);
    Output.Normal = float4(normalize(Input.Normal), 0.0);
    return Output;
}
