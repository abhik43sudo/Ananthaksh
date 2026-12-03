Texture2D colorMap : register(t0);
SamplerState colorMapSampler : register(s0);

Texture2D godRaysMap : register(t1);
SamplerState godRaysSampler : register(s1);

struct GS_OUTPUT
{
    float4 position : SV_POSITION;
    float2 texCoords : TEXCOORD;
};

struct FS_OUTPUT
{
    float4 fragColor : SV_TARGET;
};

FS_OUTPUT main(GS_OUTPUT input)
{
    FS_OUTPUT output;

    float4 sceneColor =
        colorMap.Sample(colorMapSampler, input.texCoords);

    float3 godRaysColor =
        godRaysMap.Sample(godRaysSampler, input.texCoords).rgb;

    output.fragColor = float4(
        sceneColor.rgb + godRaysColor,
        sceneColor.a
    );

    return output;
}