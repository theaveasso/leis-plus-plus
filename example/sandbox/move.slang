#include "move_shared.h"

[[vk::push_constant]] ConstantBuffer<move_constants> Constants;

[shader("compute")]
[numthreads(64, 1, 1)]
void ComputeMain(uint3 ThreadId : SV_DispatchThreadID) {
    if (ThreadId.x >= Constants.Count) return;

    unit U = Constants.Units[ThreadId.x];
    U.Position += U.Velocity * Constants.Dt;

    if (U.Position.x < 0.0)
        U.Velocity.x = abs(U.Velocity.x);
    if (U.Position.x >= Constants.PassSize.x)
        U.Velocity.x = -abs(U.Velocity.x);
    if (U.Position.y < 0.0)
        U.Velocity.y = abs(U.Velocity.y);
    if (U.Position.y >= Constants.PassSize.y)
        U.Velocity.y = -abs(U.Velocity.y);

    quad Q = {};
    Q.Min = U.Position - 3.0;
    Q.Max = U.Position + 3.0;
    Q.Color = U.Color;

    Constants.Units[ThreadId.x] = U;
    Constants.Quads[ThreadId.x] = Q;
}
