
cbuffer CAMERA_UB: register(b0)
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
	float2 texCoords: TEXCOORD;
	float3 posVS: POS_VS;
	float3 normal: NORMAL;
	float3 tangent: TANGENT;
	float3 binormal: BINORMAL;
};

VS_OUTPUT main(VS_INPUT input)
{
	VS_OUTPUT output;
	float4 positionWS = mul(physicsWorldMatrix, float4(input.position, 1.0f));
  	float4 positionVS 	= mul(viewMatrix,positionWS);
	output.position 	= mul(projMatrix,positionVS); 
	output.texCoords 	= input.texCoords;
	output.posVS 		= positionVS.xyz;
        
  	output.normal 		= input.normal;
	output.tangent 		= input.tangent.xyz;
	output.binormal 	= cross(input.normal,input.tangent.xyz)*input.tangent.w; 
		
  return output;
}
