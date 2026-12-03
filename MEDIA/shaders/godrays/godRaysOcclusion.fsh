
Texture2D normalMap : register(t1);
SamplerState normalMapSampler : register(s1);

Texture2D shadowMap : register(t2);
SamplerComparisonState shadowMapSampler : register(s2);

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

cbuffer DIRECTIONAL_LIGHT_UB : register(b1)
{
    float3 direction;
    float multiplier;
    float4 color;
    matrix shadowViewProjMatrix;
    matrix shadowViewProjTexMatrix;
    float invShadowMapSize;
};

struct GS_OUTPUT
{
    float4 position : SV_POSITION;
    float2 texCoords : TEXCOORD;
    float3 frustumRay : FRUSTUM_RAY;
};

struct FS_OUTPUT
{
    float4 fragColor : SV_TARGET;
};

#define PCF_NUM_SAMPLES 16
#define SHADOW_FILTER_RADIUS 2.0f
#define SHADOW_BIAS 0.0006f

static float2 filterKernel[PCF_NUM_SAMPLES] =
{
    float2(-0.94201624f, -0.39906216f),
    float2( 0.94558609f, -0.76890725f),
    float2(-0.09418410f, -0.92938870f),
    float2( 0.34495938f,  0.29387760f),
    float2(-0.91588581f,  0.45771432f),
    float2(-0.81544232f, -0.87912464f),
    float2(-0.38277543f,  0.27676845f),
    float2( 0.97484398f,  0.75648379f),
    float2( 0.44323325f, -0.97511554f),
    float2( 0.53742981f, -0.47373420f),
    float2(-0.26496911f, -0.41893023f),
    float2( 0.79197514f,  0.19090188f),
    float2(-0.24188840f,  0.99706507f),
    float2(-0.81409955f,  0.91437590f),
    float2( 0.19984126f,  0.78641367f),
    float2( 0.14383161f, -0.14100790f)
};

float4 DecodePosition(float depth, float3 frustumRay)
{
    float3 ray = normalize(frustumRay);

    float4 position;
    position.xyz = cameraPosition + ray * depth;
    position.w = 1.0f;

    return position;
}

float ComputeShadowTerm(float4 positionWS)
{
    float4 result = mul(shadowViewProjTexMatrix, positionWS);
    result.xyz /= result.w;

    float filterRadius = SHADOW_FILTER_RADIUS * invShadowMapSize;
    float shadowTerm = 0.0f;

    [unroll]
    for (int i = 0; i < PCF_NUM_SAMPLES; i++)
    {
        float2 offset = filterKernel[i] * filterRadius;
        float2 texCoords = result.xy + offset;

        texCoords.y = 1.0f - texCoords.y;

        shadowTerm += shadowMap.SampleCmp(
            shadowMapSampler,
            texCoords,
            result.z - SHADOW_BIAS
        );
    }

    return shadowTerm / PCF_NUM_SAMPLES;
}

FS_OUTPUT main(GS_OUTPUT input)
{
    FS_OUTPUT output;

    float4 normalDepth = normalMap.Sample(
        normalMapSampler,
        input.texCoords
    );

    float depth = normalDepth.w;

    float4 positionWS = DecodePosition(
        depth,
        input.frustumRay
    );

    float shadowTerm = ComputeShadowTerm(positionWS);

    // White = illuminated by directional light.
    // Black = occluded from directional light.
    output.fragColor = float4(
        shadowTerm,
        shadowTerm,
        shadowTerm,
        1.0f
    );

    return output;
}
