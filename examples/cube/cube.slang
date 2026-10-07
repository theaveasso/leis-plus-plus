struct VSInput {
    float3 Position : POSITION0;
    float3 Color;
};

struct VSOutput {
    float4 Position : SV_Position;
    float3 Color;
}

static const float2 POSITIONS[3] = { float2(0.0, -0.5), float2(0.5, 0.5), float2(-0.5, 0.5) };
static const float3 COLORS[3] = { float3(1, 0, 0), float3(0, 1, 0), float3(0, 0, 1) };

[shader("vertex")]
VSOutput VertMain(uint VertexId : SV_VertexID) {
    VSOutput Output;
    Output.Position = float4(POSITIONS[VertexId], 0.0, 1.0);
    Output.Color = COLORS[VertexId];
    return Output;
}

[shader("fragment")]
float4 FragMain(VSOutput Input) : SV_Target {
    return float4(Input.Color, 1.0);
}
