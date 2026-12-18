TextureCube shadowMap                : register(t3);
SamplerState debugSampler            : register(s3); // NOTE: non-comparison sampler

cbuffer POINT_LIGHT_UB : register(b1)
{
    float3 pointLightPosition;
    float  radius;
    float4 color;
    matrix worldMatrix;
    float  multiplier;
    float2 invShadowMapSize;
};

struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float2 texCoord : TEXCOORD0;
};

struct PS_INPUT
{
    float4 position  : SV_POSITION;
    float2 texCoords : TEXCOORD;
};

float4 main(PS_INPUT input) : SV_TARGET
{
   float3 dir = input.position.xyz - pointLightPosition;

    float depth = shadowMap.Sample(
        debugSampler,
        normalize(dir)
    ).r;

    return float4(depth, depth, depth, 1.0f);
}
