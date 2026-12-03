#define PI 3.14159265f

struct VOXEL
{
  uint colorMask; // encoded color 
  uint4 normalMasks; // encoded normals
  uint occlusion; // voxel only contains geometry info if occlusion is greater 0
};

StructuredBuffer<VOXEL> gridBuffer: register(t9);

cbuffer POINT_LIGHT_UB : register(b1)
{
    float3 pointLightPosition;
    float  radius;
    float4 color;
    matrix worldMatrix;
    float  multiplier;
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

// get index into a 32x32x32 grid for the specified position
int GetGridIndex(in int3 position)
{
  return ((position.z*1024)+(position.y*32)+position.x);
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


	// early out, if voxel is outside of point-light radius
  float3 lightVec = pointLightPosition-position;
  float lightVecLen = length(lightVec);
  if(lightVecLen > radius)
    discard;

	float3 lightVecN = lightVec/lightVecLen;

	// decode color of voxel
	float3 albedo = DecodeColor(voxel.colorMask);

	// get normal of voxel that is closest to the light-direction
	float nDotL;
	float3 normal = GetClosestNormal(voxel.normalMasks,lightVecN,nDotL);

	// compute diffuse illumination
	float att = saturate(1.0f-(1.0f/radius)*lightVecLen); 
	float4 vDiffuse = color*max(nDotL,0.0f)*float4(albedo,1.0f)*att*multiplier;

	// turn illuminated voxel into virtual point light, represented by the second order spherical harmonics coeffs
  float4 coeffs         = ClampedCosineCoeffs(normal);
	float3 flux           = vDiffuse.rgb;
	float4 redSHCoeffs    = coeffs*flux.r;
	float4 greenSHCoeffs  = coeffs*flux.g;
	float4 blueSHCoeffs   = coeffs*flux.b;

	// output red/ green/ blue SH-coeffs 
	output.fragColor0 = redSHCoeffs;
	output.fragColor1 = greenSHCoeffs;
	output.fragColor2 = blueSHCoeffs;

  return output;
}
