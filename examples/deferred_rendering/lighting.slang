#include "deferred_shared.h"

[[vk::push_constant]] ConstantBuffer<lighting_root> Root;

[[vk::binding(0, 0)]] Texture2D<float4> Textures[];

[shader("vertex")]
float4 VertMain(uint VertexId : SV_VertexID) : SV_Position {
  const float2 Positions[3] = {float2(-1, -1), float2(3, -1), float2(-1, 3)};
  return float4(Positions[VertexId], 0.0, 1.0);
}

[shader("fragment")]
float4 FragMain(float4 Pixel : SV_Position) : SV_Target {
  int2 Coord = int2(Pixel.xy);
  float3 Albedo = Textures[Root.AlbedoIndex].Load(int3(Coord, 0)).rgb;
  float3 N = Textures[Root.NormalIndex].Load(int3(Coord, 0)).xyz;
  float Diffuse = max(dot(N, Root.ToLight), 0.0);
  float Ambient = 0.1;
  return float4(Albedo * (Diffuse + Ambient), 1.0);
}
