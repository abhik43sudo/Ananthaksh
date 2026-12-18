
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
    float3 position : POSITION;
    float2 texCoords : TEXCOORD;
    float3 normal : NORMAL;
    float4 tangent : TANGENT;
};

struct VS_OUTPUT
{
    float2 texCoords : TEXCOORD0;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float3 bitangent : BINORMAL;
    float4 position : SV_POSITION;
    float4 positionWS : WORLD_POS;
    float3 eye : TEXCOORD1;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    float4 positionWS = mul(physicsWorldMatrix, float4(input.position, 1.0f));

    output.position   = mul(viewProjMatrix, positionWS);

    output.positionWS = positionWS;

    output.texCoords  = input.texCoords;

    output.normal = normalize(mul((float3x3)physicsWorldMatrix, input.normal));

    output.tangent = normalize(mul((float3x3)physicsWorldMatrix, input.tangent.xyz));

    output.bitangent = cross(output.normal, output.tangent) * input.tangent.w;

    output.eye = cameraPosition - positionWS.xyz;


    return output;
}
