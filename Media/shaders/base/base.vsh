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

cbuffer PHYSICS_UB : register(b3)
{
    matrix physicsWorldMatrix;
};


struct VS_INPUT
{
    float3 position  : POSITION;
    float2 texCoords : TEXCOORD;
    float3 normal    : NORMAL;
    float4 tangent   : TANGENT;
};


struct VS_OUTPUT
{
    float4 position      : SV_POSITION;
    float2 texCoords     : TEXCOORD0;
    float3 worldPosition : TEXCOORD1;
    float3 worldNormal   : TEXCOORD2;
    float3 worldTangent  : TEXCOORD3;
    float3 worldBinormal : TEXCOORD4;
};


VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    // Object to world space.

    float4 positionWS = mul(physicsWorldMatrix, float4(input.position, 1.0f));

    // World to clip space.
    
	output.position = mul(viewProjMatrix, positionWS);

    // Pass vertex attributes to the pixel shader.
    
	output.texCoords = input.texCoords;

    output.worldPosition = positionWS.xyz;

    output.worldNormal = normalize(mul((float3x3)physicsWorldMatrix, input.normal));

    output.worldTangent = normalize(mul((float3x3)physicsWorldMatrix, input.tangent.xyz));

    output.worldBinormal = normalize(cross(output.worldNormal, output.worldTangent) * input.tangent.w);

    return output;
}