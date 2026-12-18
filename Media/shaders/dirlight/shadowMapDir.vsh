
cbuffer DIRECTIONAL_LIGHT_UB: register(b1)
{
    float3  direction;
    float   multiplier;
    float4  color;
    matrix  shadowViewProjMatrix;
    matrix  shadowViewProjTexMatrix;
    float   invShadowMapSize;
};

cbuffer PHYSICS_UB: register(b3)
{
    matrix physicsWorldMatrix;
};

struct VS_INPUT 
{ 
    float3 position: POSITION; 
    float2 texCoords: TEXCOORD; 
    float3 normal: NORMAL; 
    float4 tangent: TANGENT;
};  

struct VS_OUTPUT
{
	  float4 position: SV_POSITION;
};

VS_OUTPUT main(VS_INPUT input)
{
  VS_OUTPUT output;

  float4 positionWS = mul(physicsWorldMatrix, float4(input.position, 1.0f));  

	output.position = mul(shadowViewProjMatrix, positionWS);

	return output;
}