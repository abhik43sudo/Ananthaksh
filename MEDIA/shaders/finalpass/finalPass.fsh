
Texture2D colorMap: register(t0);
SamplerState colorMapSampler: register(s0);

struct GS_OUTPUT
{
  float4 position: SV_POSITION;
  float2 texCoords: TEXCOORD;
};

struct FS_OUTPUT
{
  float4 fragColor: SV_TARGET;
};

FS_OUTPUT main(GS_OUTPUT input) 
{
  FS_OUTPUT output;
	float4 color = colorMap.Sample(colorMapSampler,input.texCoords);
	output.fragColor = color;
	return output;
}