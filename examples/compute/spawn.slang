#include "compute_shared.h"

[[vk::push_constant]] ConstantBuffer<particle_root> Root;

u32 Hash(u32 X) {
    u32 State = X * 747796405u + 2891336453u;
    u32 Word = ((State >> ((State >> 28u) + 4u)) ^ State) * 277803737u;
    return (Word >> 22u) ^ Word;
}

f32 Random01(inout u32 Seed) {
    Seed = Hash(Seed);
    return f32(Seed) / 4294967295.0;
}

[shader("compute")]
[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CompMain(uint3 ThreadId : SV_DispatchThreadID) {
    u32 I = ThreadId.x;
    if (I == 0) Root.DrawArgs.InstanceCount = 0;
    if (I >= Root.SpawnCount) return;
    u32 Slot = (Root.SpawnHead + I) % MAX_PARTICLES;
    u32 Seed = Slot ^ asuint(Root.Time);

    // Range = Min + (Max - Min) * T
    const f32 Angle = 0.0 + (2.0 * 3.14159265 - 0.0) * Random01(Seed);
    const f32 Speed = 0.2 + (0.6 - 0.2) * Random01(Seed);

    particle P;
    P.Position = float2(0, 0);
    P.Velocity = float2(cos(Angle) * Speed, sin(Angle) * Speed);
    P.Age = 0;
    P.Lifespan = 2.0 + (3.0 - 2.0) * Random01(Seed);
    Root.ParticlePtr[Slot] = P;
}
