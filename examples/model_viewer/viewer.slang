#include "model_viewer_shared.h"

struct VSOutput {
    float4 Position : SV_Position;
    float3 Normal;
    float2 UV;
    float4 Color;
    float4 WorldPos;
}

static const float PI = 3.14159265;

float D_GGX(float NdotH, float RoughnessFactor) {
    float NdotH2 = NdotH * NdotH;
    float a = RoughnessFactor * RoughnessFactor;
    float a2 = a * a;
    float Denominator = NdotH2 * (a2 - 1.0) + 1.0;
    return a2 / (PI * (Denominator * Denominator));
}

float3 F_Schlick(float VdotH, float3 F0) {
    return F0 + (1 - F0) * pow((1 - VdotH), 5);
}

float K(float RoughnessFactor) { return ((RoughnessFactor + 1) * (RoughnessFactor + 1)) / 8; }
float G_Smith1(float X, float RoughnessFactor) { return X / (X * (1 - K(RoughnessFactor)) + K(RoughnessFactor)); }

float G_Smith(float NdotV, float NdotL, float RoughnessFactor) {
    return G_Smith1(NdotV, RoughnessFactor) * G_Smith1(NdotL, RoughnessFactor);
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
    Output.WorldPos = WorldPos;
    return Output;
}

[shader("fragment")]
float4 FragMain(VSOutput Input, bool IsFrontFace : SV_IsFrontFace) : SV_Target {
    float3 N = normalize(Input.Normal);
    if (!IsFrontFace) N = -N;

    float3 V = normalize(Root.FrameData->CameraPosition - Input.WorldPos.xyz);
    float3 L = Root.FrameData->LightDir.xyz;
    float3 H = normalize(L + V);

    float NdotH = max(dot(N, H), 0.0);
    float VdotH = max(dot(V, H), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);

    float4 BaseColorFactor = Root.Materials->BaseColorFactor;
    float MetallicFactor = Root.Materials->MetallicFactor;
    float RoughnessFactor = Root.Materials->RoughnessFactor;
    u32 BaseColorTexture = Root.Materials->BaseColorTexture;
    float2 UV = Input.UV * Root.Materials->UVScale + Root.Materials->UVOffset;
    float4 BaseColor = Textures[BaseColorTexture].Sample(Samplers[0], UV) * BaseColorFactor * Input.Color;
    float AlphaCutoff = Root.Materials->AlphaCutoff;
    if (BaseColor.a < AlphaCutoff) discard;

    float3 F0 = lerp(float3(0.04, 0.04, 0.04), BaseColor.rgb, MetallicFactor);

    float Distribution = D_GGX(NdotH, RoughnessFactor);
    float3 Fresnel = F_Schlick(VdotH, F0);
    float Geometry = G_Smith(NdotV, NdotL, RoughnessFactor);
    float3 Specular = (Distribution * Fresnel * Geometry) / max((4 * NdotV * NdotL), 0.0001);

    float Ambient = 0.03;
    float3 Diffuse = ((1 - Fresnel) * (1 - MetallicFactor) * BaseColor.rgb) / PI;

    float3 Final = ((Diffuse + Specular) * NdotL) * Root.FrameData->LightDir.w;
    return float4(Final + BaseColor.rgb * Ambient, BaseColor.a);
}
