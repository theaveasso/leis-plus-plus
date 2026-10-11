#include "compute_shared.h"

[[vk::push_constant]] ConstantBuffer<particle_root> Root;

[shader("compute")]
[numthreads(1, 1, 1)]
void CompMain(uint3 ThreadId : SV_DispatchThreadID) {
    u32 Alive = Root.DrawArgs.InstanceCount;
    Root.DispatchArgs.X = (Alive + COMPUTE_GROUP_SIZE_X - 1) / COMPUTE_GROUP_SIZE_X;
    Root.DispatchArgs.Y = 1;
    Root.DispatchArgs.Z = 1;
}
