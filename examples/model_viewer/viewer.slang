#include "model_viewer_shared.h"

struct VSOutput {
    float4 Position : SV_Position;
    float3 Normal;
    float2 UV;
    float4 Color;
}

[[vk::push_constant]] ConstantBuffer<draw_args> Root;

[[vk::binding(0, 0)]] Texture2D<float4> Textures[];
[[vk::binding(0, 1)]] SamplerState Samplers[];

[shader("vertex")]
VSOutput VertMain(uint VertexId : SV_VertexID) {
    VSOutput Output;
    u32 Index = Root.Indices[VertexId];
    vertex Vertex = Root.Vertices[Index];
    float4 WorldPos = mul(Root.World, float4(Vertex.Position, 1.0));
    Output.Position = mul(Root.FrameData->ViewProj, WorldPos);
    Output.Normal = mul((float3x3)Root.World, Vertex.Normal);
    Output.UV = Vertex.TexCoord;
    Output.Color = Vertex.Color;
    return Output;
}

[shader("fragment")]
float4 FragMain(VSOutput Input, bool IsFrontFace : SV_IsFrontFace) : SV_Target {
    float3 N = normalize(Input.Normal);
    if (!IsFrontFace) N = -N;

    float3 L = Root.FrameData->LightDir.xyz;
    float4 BaseColorFactor = Root.Materials->BaseColorFactor;
    u32 BaseColorTexture = Root.Materials->BaseColorTexture;
    float AlphaCutoff = Root.Materials->AlphaCutoff;
    float2 UV = Input.UV * Root.Materials->UVScale + Root.Materials->UVOffset;
    float4 BaseColor = Textures[BaseColorTexture].Sample(Samplers[0], UV) * BaseColorFactor * Input.Color;
    if (BaseColor.a < AlphaCutoff) discard;
    float NdotL = max(dot(N, L), 0.0);
    float Ambient = 0.1;
    return float4(BaseColor.rgb * (Ambient + NdotL), BaseColor.a);
}
