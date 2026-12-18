
#define PI 3.14159265f

struct VOXEL
{
  uint colorMask; // encoded color 
  uint4 normalMasks; // encoded normals
  uint occlusion; // voxel only contains geometry info if occlusion is greater 0
};

Texture2D colorMap: register(t0); // shadowMap
SamplerComparisonState colorMapSampler: register(s0);

StructuredBuffer<VOXEL> gridBuffer: register(t9);


cbuffer DIRECTIONAL_LIGHT_UB: register(b1)
{
     float3 direction;
     float multiplier;
     float4 color;
     matrix shadowViewProjMatrix;
     matrix shadowViewProjTexMatrix;
     float invShadowMapSize;
};

cbuffer CUSTOM_UB: register(b2)
{
    matrix gridViewProjMatrices[6];
	  float4 gridCellSizes; 
	  float4 gridPositions[2];
	  float4 snappedGridPositions[2];
};

struct GS_OUTPUT
{
  float4 position: SV_POSITION;
  uint rtIndex : SV_RenderTargetArrayIndex; 
};

struct FS_OUTPUT
{
  float4 fragColor0: SV_TARGET0;
	float4 fragColor1: SV_TARGET1;
	float4 fragColor2: SV_TARGET2;
};

#define PCF_NUM_SAMPLES 16
#define SHADOW_FILTER_RADIUS 2.0f
#define SHADOW_BIAS 0.02f

// poisson disk samples
static float2 filterKernel[PCF_NUM_SAMPLES] = { float2(-0.94201624f,-0.39906216f),
																							  float2(0.94558609f,-0.76890725f),
																							  float2(-0.094184101f,-0.92938870f),
																							  float2(0.34495938f,0.29387760f),
																							  float2(-0.91588581f,0.45771432f),
																							  float2(-0.81544232f,-0.87912464f),
																							  float2(-0.38277543f,0.27676845f),
																							  float2(0.97484398f,0.75648379f),
																							  float2(0.44323325f,-0.97511554f),
																							  float2(0.53742981f,-0.47373420f),
																							  float2(-0.26496911f,-0.41893023f),
																							  float2(0.79197514f,0.19090188f),
																							  float2(-0.24188840f,0.99706507f),
																							  float2(-0.81409955f,0.91437590f),
																							  float2(0.19984126f,0.78641367f),
																							  float2(0.14383161f,-0.14100790f) };

// compute shadow-term using 16x PCF in combination with hardware shadow filtering
float ComputeShadowTerm(in float4 positionWS)
{
  float4 result = mul(shadowViewProjTexMatrix,positionWS);
	result.xyz /= result.w;
	float filterRadius = SHADOW_FILTER_RADIUS*invShadowMapSize;
  float shadowTerm = 0.0f;
	[unroll]
  for(int i=0;i<PCF_NUM_SAMPLES;i++)
  {
    float2 offset = filterKernel[i]*filterRadius;
		float2 texCoords = result.xy+offset;
		texCoords.y = 1.0f-texCoords.y;
	  shadowTerm += colorMap.SampleCmp(colorMapSampler,texCoords,result.z-SHADOW_BIAS);
  }
  shadowTerm /= PCF_NUM_SAMPLES;
	return shadowTerm;
}




// get index into a 32x32x32 grid for the specified position
int GetGridIndex(in int3 position)
{
  return ((position.z*1024)+(position.y*32)+position.x);
}

// get second order SH-coeffs for specified direction
float4 SH(in float3 dir)
{
  float4 result;
  result.x = 0.2820947918f;               // 1/(2*sqrt(PI))    
  result.y = -0.4886025119f*dir.y;        // -sqrt(3/(4*PI))*y
  result.z = 0.4886025119f*dir.z;         // sqrt(3/(4*PI))*z
  result.w = -0.4886025119f*dir.x;        // -sqrt(3/(4*PI))*x
  return result;
}
 
// A clamped cosine lobe function oriented in Z direction is used and expressed
// as spherical harmonics. Since the function has rotational symmetry around the
// Z axis, the SH projection results in zonal harmonics. The rotation of zonal 
// harmonics can be done simpler as for general spherical harmonics. The below 
// function returns zonal harmonics, rotated into the specified direction.
float4 ClampedCosineCoeffs(in float3 dir)
{
  float4 coeffs;  
  coeffs.x = 0.8862269262f;               // PI/(2*sqrt(PI))  
  coeffs.y = -1.0233267079f*dir.y;        // -((2.0f*PI)/3.0f)*sqrt(3/(4*PI))
  coeffs.z = 1.0233267079f*dir.z;         // ((2.0f*PI)/3.0f)*sqrt(3/(4*PI))
  coeffs.w = -1.0233267079f*dir.x;        // -((2.0f*PI)/3.0f)*sqrt(3/(4*PI))
  return coeffs;
}

// Encode specified color (range 0.0f-1.0f), so that each channel is
// stored in 8 bits of an unsigned integer.
uint EncodeColor(in float3 color)
{	
  int3 iColor = int3(color*255.0f);
  uint colorMask = (iColor.r<<16) | (iColor.g<<8) | iColor.b;
  return colorMask;
}

// Decode specified mask into a float3 color (range 0.0f-1.0f).
float3 DecodeColor(in uint colorMask)
{
  float3 color;
  color.r = (colorMask>>16) & 0x000000ff;
  color.g = (colorMask>>8) & 0x000000ff;
  color.b = colorMask & 0x000000ff;
  color /= 255.0f;
  return color;
}

// Encode specified normal (normalized) into an unsigend integer. Each axis of
// the normal is encoded into 9 bits (1 for the sign/ 8 for the value).
uint EncodeNormal(in float3 normal)
{
  int3 iNormal = int3(normal*255.0f); 
  uint3 iNormalSigns;  
  iNormalSigns.x = (iNormal.x>>5) & 0x04000000;
  iNormalSigns.y = (iNormal.y>>14) & 0x00020000; 
  iNormalSigns.z = (iNormal.z>>23) & 0x00000100;
  iNormal = abs(iNormal);
  uint normalMask = iNormalSigns.x | (iNormal.x<<18) | iNormalSigns.y | (iNormal.y<<9) | iNormalSigns.z | iNormal.z;
  return normalMask;
}

// Decode specified mask into a float3 normal (normalized).
float3 DecodeNormal(in uint normalMask)
{
  int3 iNormal;
  iNormal.x = (normalMask>>18) & 0x000000ff;   
  iNormal.y = (normalMask>>9) & 0x000000ff;
  iNormal.z = normalMask & 0x000000ff;
  int3 iNormalSigns;
  iNormalSigns.x = (normalMask>>25) & 0x00000002;
  iNormalSigns.y = (normalMask>>16) & 0x00000002;
  iNormalSigns.z = (normalMask>>7) & 0x00000002;
  iNormalSigns = 1-iNormalSigns;
  float3 normal = float3(iNormal)/255.0f;
  normal *= iNormalSigns; 
  return normal;
}

// Determine which of the 4 specified normals (encoded as normalMasks) is closest to 
// the specified direction. The function returns the closest normal and as output 
// parameter the corresponding dot-product.
float3 GetClosestNormal(in uint4 normalMasks,in float3 direction,out float dotProduct)
{  
  float4x3 normalMatrix;
  normalMatrix[0] = DecodeNormal(normalMasks.x);
  normalMatrix[1] = DecodeNormal(normalMasks.y);
  normalMatrix[2] = DecodeNormal(normalMasks.z);
  normalMatrix[3] = DecodeNormal(normalMasks.w);
  float4 dotProducts = mul(normalMatrix,direction);
  
  float maximum = max (max(dotProducts.x,dotProducts.y), max(dotProducts.z,dotProducts.w));
  int index;
  if(maximum==dotProducts.x)
    index = 0;
  else if(maximum==dotProducts.y)
    index = 1;
  else if(maximum==dotProducts.z)
	index = 2;
  else 
	index = 3;

  dotProduct = dotProducts[index];
  return normalMatrix[index];
}

FS_OUTPUT main(GS_OUTPUT input) 
{
	FS_OUTPUT output;

	// get index of current voxel
	int3 voxelPos = int3(input.position.xy,input.rtIndex);
	int gridIndex = GetGridIndex(voxelPos);

	// get voxel data and early out, if voxel has no geometry info 
	VOXEL voxel = gridBuffer[gridIndex];
  	if(voxel.occlusion==0) 
    discard;
      
  	// get world-space position of voxel
	int3 offset = voxelPos-int3(16,16,16);

	float3 position = (float3(offset.x,offset.y,offset.z)*gridCellSizes.x)+snappedGridPositions[0].xyz;

 
  	float3 lightVecN = -direction;

	// decode color of voxel
	float3 albedo = DecodeColor(voxel.colorMask);

	// get normal of voxel that is closest to the light-direction
	float nDotL;
	float3 normal = GetClosestNormal(voxel.normalMasks,lightVecN,nDotL);

	// compute shadowTerm by re-using shadowMap from direct illumination
	float shadowTerm = ComputeShadowTerm(float4(position,1.0f));

	// compute diffuse illumination
	float4 vDiffuse = color*max(nDotL,0.0f)*float4(albedo,1.0f)*multiplier*shadowTerm;

	// turn illuminated voxel into virtual point light, represented by the second order spherical harmonics coeffs
	float4 coeffs = ClampedCosineCoeffs(normal);
	float3 flux = vDiffuse.rgb;
	float4 redSHCoeffs = coeffs*flux.r;
	float4 greenSHCoeffs = coeffs*flux.g;
	float4 blueSHCoeffs = coeffs*flux.b;

	// output red/ green/ blue SH-coeffs 
	output.fragColor0 = redSHCoeffs;
	output.fragColor1 = greenSHCoeffs;
	output.fragColor2 = blueSHCoeffs;

  return output;
}
