#include "compute_shared.h"

[[vk::push_constant]] ConstantBuffer<particle_root> Root;

[shader("compute")]
[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CompMain(uint3 ThreadId : SV_DispatchThreadID) {
    u32 I = ThreadId.x;
    if (I >= Root.Count) return;

    particle P = Root.ParticlePtr[I];
    if (P.Age >= P.Lifespan) return;

    u32 Slot;
    InterlockedAdd(Root.DrawArgs.InstanceCount, 1, Slot);
    Root.AliveListPtr[Slot] = I;
}
