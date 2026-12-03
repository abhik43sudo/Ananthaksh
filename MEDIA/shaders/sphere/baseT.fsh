
struct VS_OUTPUT
{
	float4 position: 	SV_POSITION;
};


FS_OUTPUT main(VS_OUTPUT input) 
{
	return(float4(1.0f, 1.0f, 0.0f, 1.0f));

}


