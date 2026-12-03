Texture2D colorMap                         : register(t0);
SamplerState colorMapSampler               : register(s0);
Texture2D normalMap                        : register(t1);
SamplerState normalMapSampler              : register(s1);
Texture2D specularMap                      : register(t2);
SamplerState specularMapSampler            : register(s2);
TextureCube shadowMap                      : register(t3);
SamplerComparisonState shadowSampler       : register(s3);


#define MAX_LIGHTS 1

cbuffer CAMERA_UB : register(b0)
{
    matrix viewMatrix;
    matrix invTransposeViewMatrix;
    matrix projMatrix;
    matrix viewProjMatrix;
    float4 frustumRays[4];
    float3 cameraPosition;
    float nearClipDistance;
    float farClipDistance;
    float nearFarClipDistance;
};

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
    float2 texCoords  : TEXCOORD;
    float3 normal     : NORMAL;
    float3 tangent    : TANGENT;
    float3 bitangent  : BINORMAL;
    float4 position   : SV_POSITION;
    float4 positionWS : WORLD_POS;
};

float ShadowFactor(float3 fragPos)
{
    float3 L    = fragPos - pointLightPosition;   // WORLD → WORLD
    float dist  = length(L);
    float depth = dist / radius;

    return shadowMap.SampleCmpLevelZero(
        shadowSampler,
        normalize(L),
        depth - 0.005
    );
}

float4 main(VS_OUTPUT input) : SV_TARGET
{
    float4 albedoColor = colorMap.Sample(colorMapSampler, input.texCoords);

    float3x3 tangentMatrix;

    tangentMatrix[0] = normalize(input.tangent);

    tangentMatrix[1] = normalize(input.bitangent);

    tangentMatrix[2] = normalize(input.normal);


    float3 bump = normalMap.Sample(normalMapSampler, input.texCoords).xyz * 2.0f - 1.0f;

    bump        = mul(bump, tangentMatrix);

    bump        = normalize(bump);


    float gloss         = specularMap.Sample(specularMapSampler, input.texCoords).r;

    float4 albedoGloss  = float4(albedoColor.rgb, gloss);

    float3 viewVecN     = normalize(cameraPosition - input.positionWS.xyz);

    float3 outputColor  = albedoGloss.rgb * 0.1f;

    [unroll]
    for (uint i = 0; i < MAX_LIGHTS; i++)
    {
        float3 lightVec     = input.positionWS.xyz - pointLightPosition;

        float  lightDist    = length(lightVec);

        float3 lightDir     = normalize(lightVec);

        float att           = saturate(1.0f - (lightDist / radius));

        float ndl           = saturate(dot(-lightDir, bump));

        float3 halfVec      = normalize(-lightDir + viewVecN);

        float spec          = pow(saturate(dot(halfVec, bump)), 100.0f);

        float shadow        = ShadowFactor(input.positionWS.xyz);

        float3 diffuse      = albedoGloss.rgb * ndl;
        
        float3 specular     = gloss * spec;

        float3 lighting     = shadow * (diffuse + specular) * color.rgb * att;
        

        outputColor += lighting;
    }

    return float4(outputColor, 1.0f);
    
}

