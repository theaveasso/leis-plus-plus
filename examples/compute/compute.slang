#include "compute_shared.h"

[[vk::push_constant]] ConstantBuffer<particle_root> Root;

static const float2 CORNERS[6] = {
  float2(-1, -1), float2(1, -1), float2(1, 1),
  float2(1,  1), float2(-1, 1), float2(-1, -1),
};

struct VSOutput {
    float4 Position : SV_Position;
    float3 Color;
};

[shader("compute")]
[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CompMain(uint3 ThreadId : SV_DispatchThreadID) {
    u32 I = ThreadId.x;
    if (I >= Root.Count) return;

    particle P = Root.ParticlePtr[I];
    if (P.Age >= P.Lifespan) return;
    P.Position += P.Velocity * Root.Dt;
    P.Age += Root.Dt;
    if (P.Position.x > 1) { P.Position.x = 1; P.Velocity.x = -abs(P.Velocity.x);}
    if (P.Position.x < -1) { P.Position.x = -1; P.Velocity.x = abs(P.Velocity.x);}
    if (P.Position.y > 1) { P.Position.y = 1; P.Velocity.y = -abs(P.Velocity.y);}
    if (P.Position.y < -1) { P.Position.y = -1; P.Velocity.y = abs(P.Velocity.y);}
    Root.ParticlePtr[I] = P;

    if (P.Age < P.Lifespan) {
        u32 Slot;
        InterlockedAdd(Root.ArgsPtr.InstanceCount, 1, Slot);
        Root.AliveListPtr[Slot] = I;
    }
}

[shader("vertex")]
VSOutput VertMain(uint VertexId : SV_VertexID, uint InstanceId : SV_InstanceID) {
    particle P = Root.ParticlePtr[Root.AliveListPtr[InstanceId]];
    float2 Corner = CORNERS[VertexId] * Root.Size;
    Corner.x /= Root.Aspect;
    VSOutput Output;
    Output.Position = float4(P.Position + Corner, 0, 1);
    Output.Color = float3(0.5 + 0.5 * normalize(P.Velocity), 1.0);
    return Output;
}

[shader("fragment")]
float4 FragMain(VSOutput Input) : SV_Target {
  return float4(Input.Color, 1.0);
}
