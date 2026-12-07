
struct VOXEL
{
    uint colorMask;
    uint4 normalMasks;
    uint occlusion;
};

StructuredBuffer<VOXEL> gridBuffer : register(t10);

struct LAMP_LIGHT_DATA
{
    float3 ambientLight;
    float constantAtt;

    float3 diffuseLight;
    float linearAtt;

    float3 specularLight;
    float quadraticAtt;

    float3 lightPosition;
    float padding;
};

cbuffer LAMP_LIGHT_UB : register(b1)
{
    int lampLightCount;
    float3 lampPadding;

    LAMP_LIGHT_DATA lampLight;
};

cbuffer CUSTOM_UB : register(b2)
{
    matrix gridViewProjMatrices[6];
    float4 gridCellSizes;
    float4 gridPositions[2];
    float4 snappedGridPositions[2];
};

struct GS_OUTPUT
{
    float4 position : SV_POSITION;
    uint rtIndex : SV_RenderTargetArrayIndex;
};

struct FS_OUTPUT
{
    float4 fragColor0 : SV_TARGET0;
    float4 fragColor1 : SV_TARGET1;
    float4 fragColor2 : SV_TARGET2;
};

int GetGridIndex(int3 position)
{
    return position.z * 1024 + position.y * 32 + position.x;
}

float3 DecodeColor(uint colorMask)
{
    float3 color;

    color.r = (colorMask >> 16) & 0x000000ff;
    color.g = (colorMask >> 8) & 0x000000ff;
    color.b = colorMask & 0x000000ff;

    return color / 255.0f;
}

float3 DecodeNormal(uint normalMask)
{
    int3 iNormal;

    iNormal.x = (normalMask >> 18) & 0x000000ff;
    iNormal.y = (normalMask >> 9) & 0x000000ff;
    iNormal.z = normalMask & 0x000000ff;

    int3 iNormalSigns;

    iNormalSigns.x = (normalMask >> 25) & 0x00000002;
    iNormalSigns.y = (normalMask >> 16) & 0x00000002;
    iNormalSigns.z = (normalMask >> 7) & 0x00000002;

    iNormalSigns = 1 - iNormalSigns;

    float3 normal = float3(iNormal) / 255.0f;
    normal *= iNormalSigns;

    return normal;
}

float3 GetClosestNormal(
    uint4 normalMasks,
    float3 direction,
    out float dotProduct)
{
    float4x3 normalMatrix;

    normalMatrix[0] = DecodeNormal(normalMasks.x);
    normalMatrix[1] = DecodeNormal(normalMasks.y);
    normalMatrix[2] = DecodeNormal(normalMasks.z);
    normalMatrix[3] = DecodeNormal(normalMasks.w);

    float4 dotProducts = mul(normalMatrix, direction);

    float maximum = max(
        max(dotProducts.x, dotProducts.y),
        max(dotProducts.z, dotProducts.w)
    );

    int index;

    if (maximum == dotProducts.x)
        index = 0;
    else if (maximum == dotProducts.y)
        index = 1;
    else if (maximum == dotProducts.z)
        index = 2;
    else
        index = 3;

    dotProduct = dotProducts[index];

    return normalMatrix[index];
}

float4 ClampedCosineCoeffs(float3 dir)
{
    float4 coeffs;

    coeffs.x = 0.8862269262f;
    coeffs.y = -1.0233267079f * dir.y;
    coeffs.z = 1.0233267079f * dir.z;
    coeffs.w = -1.0233267079f * dir.x;

    return coeffs;
}

FS_OUTPUT main(GS_OUTPUT input)
{
    FS_OUTPUT output;

    int3 voxelPos = int3(input.position.xy, input.rtIndex);
    int gridIndex = GetGridIndex(voxelPos);

    VOXEL voxel = gridBuffer[gridIndex];

    if (voxel.occlusion == 0 || lampLightCount <= 0)
        discard;

    int3 offset = voxelPos - int3(16, 16, 16);

    float3 position =
        float3(offset) * gridCellSizes.z +
        snappedGridPositions[1].xyz;

    float3 albedo = DecodeColor(voxel.colorMask);

    float4 redSHCoeffs = float4(0, 0, 0, 0);
    float4 greenSHCoeffs = float4(0, 0, 0, 0);
    float4 blueSHCoeffs = float4(0, 0, 0, 0);

    float3 lightVector = lampLight.lightPosition - position;
    float lightDistance = length(lightVector);

    float3 lightDirection = float3(0, 0, 0);

    if (lightDistance > 0.0001f)
        lightDirection = lightVector / lightDistance;

    float nDotL;

    float3 normal = GetClosestNormal(
        voxel.normalMasks,
        lightDirection,
        nDotL
    );

    float attenuationDenominator =
        lampLight.constantAtt +
        lampLight.linearAtt * lightDistance +
        lampLight.quadraticAtt * lightDistance * lightDistance;

    float attenuation = 0.0f;

    if (attenuationDenominator > 0.0001f)
        attenuation = 1.0f / attenuationDenominator;

    float3 flux =
        lampLight.diffuseLight *
        albedo *
        max(nDotL, 0.0f) *
        attenuation;

    float4 coeffs = ClampedCosineCoeffs(normal);

    redSHCoeffs += coeffs * flux.r;
    greenSHCoeffs += coeffs * flux.g;
    blueSHCoeffs += coeffs * flux.b;

    output.fragColor0 = redSHCoeffs;
    output.fragColor1 = greenSHCoeffs;
    output.fragColor2 = blueSHCoeffs;

    return output;
}
