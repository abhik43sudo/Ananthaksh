struct VS_INPUT
{
	float3 position : POSITION;
};

struct VS_OUTPUT
{
	float4 position : SV_POSITION;
	float3 worldPos : TEXCOORD0;
};

cbuffer POINT_LIGHT_SHADOW_MAP_CB: register(b2)
{
    float4x4 shadowMapViewProjMatrix;
};

cbuffer PHYSICS_UB: register(b3)
{
    matrix physicsWorldMatrix;
};

VS_OUTPUT main(VS_INPUT input)
{
	VS_OUTPUT output;
	
	output.worldPos = input.position.xyz;
	
	float4 positionWS = mul(physicsWorldMatrix, float4(input.position, 1.0f));

	output.position = mul(positionWS, shadowMapViewProjMatrix);
	
	return output;
}