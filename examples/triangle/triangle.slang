struct VSInput {
    float3 Position : POSITION0;
    float3 Color;
};

struct VSOutput
{
    float4 Position : SV_Position;
    float3 Color;
}

[shader("vertex")]
VSOutput VertMain(VSInput Input) {
    VSOutput Output;
    Output.Position = float4(Input.Position, 1.0);
    Output.Color = Input.Color;
    return Output;
}

[shader("fragment")]
float4 FragMain(VSOutput Input) {
    return float4(Input.Color, 1.0);
}
