#include "compute_shared.h"

[[vk::push_constant]] ConstantBuffer<compute_root> Root;

[shader("compute")]
[numthreads(COMPUTE_GROUP_SIZE_X, 1, 1)]
void CompMain(uint3 ThreadId : SV_DispatchThreadID) {
  u32 I = ThreadId.x;
  if (I >= Root.Count) return;

  Root.NumbersPtr[I] *= 2;
}
