
cbuffer CAMERA_UB: register(b0)
{
    matrix viewMatrix;
	matrix invTransposeViewMatrix;
	matrix projMatrix;
	matrix viewProjMatrix;
	float4 frustumRays[4];
	float3 position;
	float nearClipDistance;
	float farClipDistance;
	float nearFarClipDistance;
};


struct VS_INPUT 
{ 
	float3 position: POSITION; 

};  

struct VS_OUTPUT
{
	float4 position: SV_POSITION;
};

VS_OUTPUT main(VS_INPUT input)
{
	VS_OUTPUT output;
  	float4 positionVS 	= mul(viewMatrix,float4(input.position,1.0f));
	output.position 	= mul(projMatrix,positionVS); 

  return output;
}
