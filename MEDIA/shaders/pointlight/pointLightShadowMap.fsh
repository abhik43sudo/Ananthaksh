cbuffer POINT_LIGHT_UB: register(b1)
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
	float3 worldPos : TEXCOORD0;
};

float main(VS_OUTPUT input) : SV_Depth
{
	// distance from light
	float distanceToLight = length(input.worldPos - pointLightPosition);

	// linear depth normalized [0,1]
	float linearDepth = distanceToLight/radius;

	return linearDepth;

}
 
