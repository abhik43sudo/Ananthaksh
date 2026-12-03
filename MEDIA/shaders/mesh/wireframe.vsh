
cbuffer CAMERA_UB: register(b0)
{
    matrix viewMatrix;
	matrix invTransposeViewMatrix;
	matrix projMatrix;
	matrix viewProjMatrix;
	float4 frustumRays[4];
	float3 cameraPosition;
	float  nearClipDistance;
	float  farClipDistance;
	float  nearFarClipDistance;
};

cbuffer PHYSICS_UB: register(b3)
{
    matrix physicsWorldMatrix;
};


struct vertex_output
{
    float4 position : SV_POSITION;

};

vertex_output main(float3 pos : POSITION)
{
    vertex_output output;
    
	float4 positionWS = mul(physicsWorldMatrix, float4(pos, 1.0f));
	
    float4 positionVS = mul(viewMatrix, positionWS);
    
    output.position   = mul(projMatrix, positionVS);



    return(output);
}
