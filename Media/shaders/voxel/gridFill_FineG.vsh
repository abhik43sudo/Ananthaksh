

cbuffer PHYSICS_UB: register(b3)
{
    matrix physicsWorldMatrix;
};


struct VS_INPUT 
{ 
  float3 position:  POSITION; 
  float2 texCoords: TEXCOORD; 
  float3 normal:    NORMAL; 
  float4 tangent:   TANGENT;
};  

struct VS_OUTPUT
{
	float4 position:  SV_POSITION;
  float2 texCoords: TEXCOORD;
	float3 normal:    NORMAL;
};

VS_OUTPUT main(VS_INPUT input)
{
  VS_OUTPUT output;

  float4 positionWS = mul(physicsWorldMatrix, float4(input.position, 1.0f));

	output.position   = positionWS;
	output.texCoords  = input.texCoords.xy;
	output.normal     = input.normal;
  return output;
}
