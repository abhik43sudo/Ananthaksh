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

struct VS_INPUT
{
    float3 position : POSITION;
    float2 texCoords : TEXCOORD0;
    float opacity : TEXCOORD1;
};

struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float2 texCoords : TEXCOORD0;
    float opacity : TEXCOORD1;
};

VS_OUTPUT main(VS_INPUT input)
{
    VS_OUTPUT output;

    output.position = mul(
        viewProjMatrix,
        float4(input.position, 1.0f)
    );

    output.texCoords = input.texCoords;
    output.opacity = input.opacity;

    return output;
}