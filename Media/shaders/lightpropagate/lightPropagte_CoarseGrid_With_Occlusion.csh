
Texture2DArray customMap0: register(t3); // redSHCoeffs
Texture2DArray customMap1: register(t4); // greenSHCoeffs
Texture2DArray customMap2: register(t5); // blueSHCoeffs


#define PI 3.14159265f

struct VOXEL
{
  uint colorMask; // encoded color 
  uint4 normalMasks; // encoded normals
  uint occlusion; // voxel only contains geometry info if occlusion is greater 0
};


StructuredBuffer<VOXEL> gridBuffer: register(t10);


RWTexture2DArray<float4> redOutputTexture: register(u0); // redSHCoeffs
RWTexture2DArray<float4> greenOutputTexture: register(u1); // greenSHCoeffs
RWTexture2DArray<float4> blueOutputTexture: register(u2); // blueSHCoeffs

#define FLUX_AMPLIFIER 1.75f
#define OCCLUSION_AMPLIFIER 1.0f

// solid angles (normalized), subtended by the face onto the neighbor cell center
#define SOLID_ANGLE_A 0.0318842778f // (22.95668f/(4*180.0f)) 
#define SOLID_ANGLE_B 0.0336955972f // (24.26083f/(4*180.0f))

// directions to 6 neighbor cell centers
static float3 directions[6] = { float3(0.0f,0.0f,1.0f),
                                float3(1.0f,0.0f,0.0f),
	                              float3(0.0f,0.0f,-1.0f),
                                float3(-1.0f,0.0f,0.0f),
																float3(0.0f,1.0f,0.0f),
																float3(0.0f,-1.0f,0.0f) };

// SH-coeffs for six faces
static float4 faceCoeffs[6] = { float4(0.8862269521f,0.0f,1.0233267546f,0.0f),  // ClampedCosineCoeffs(directions[0])
																float4(0.8862269521f,0.0f,0.0f,-1.0233267546f), // ClampedCosineCoeffs(directions[1])
																float4(0.8862269521f,0.0f,-1.0233267546f,0.0f), // ClampedCosineCoeffs(directions[2])
																float4(0.8862269521f,0.0f,0.0f,1.0233267546f),  // ClampedCosineCoeffs(directions[3])
																float4(0.8862269521f,-1.0233267546f,0.0f,0.0f), // ClampedCosineCoeffs(directions[4])
																float4(0.8862269521f,1.0233267546,0.0f,0.0f) }; // ClampedCosineCoeffs(directions[5])
  
// offsets to 6 neighbor cell centers  
static int3 offsets[6] = { int3(0,0,1),
                           int3(1,0,0),
                           int3(0,0,-1),
                           int3(-1,0,0),
						   int3(0,1,0),
						   int3(0,-1,0) };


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

// get index into a 32x32x32 grid for the specified position
int GetGridIndex(in int3 position)
{
  return ((position.z*1024)+(position.y*32)+position.x);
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

[numthreads(8, 8, 8)]
void main(uint3 GroupID : SV_GroupID, uint3 DispatchThreadID : SV_DispatchThreadID,
		      uint3 GroupThreadID : SV_GroupThreadID, uint GroupIndex : SV_GroupIndex)
{ 
	// get grid-position of current cell  
  	int3 elementPos = DispatchThreadID.xyz;
   
	// initialize SH-coeffs with values from current cell 
	float4 sumRedSHCoeffs = customMap0.Load(int4(elementPos,0));
  	float4 sumGreenSHCoeffs = customMap1.Load(int4(elementPos,0));
	float4 sumBlueSHCoeffs = customMap2.Load(int4(elementPos,0));

	[unroll]
  	for(int i=0;i<6;i++)
  	{
		// get grid-position of 6 neighbor cells
		int3 samplePos = elementPos+offsets[i];

		// continue, if cell out of bounds
    	if((samplePos.x<0)||(samplePos.x>31)||(samplePos.y<0)||(samplePos.y>31)||(samplePos.z<0)||(samplePos.z>31))
      	continue;

		// load SH-coeffs for neighbor cell
    	float4 redSHCoeffs = customMap0.Load(int4(samplePos,0));
    	float4 greenSHCoeffs = customMap1.Load(int4(samplePos,0));
	  	float4 blueSHCoeffs = customMap2.Load(int4(samplePos,0));


		float4 occlusionCoeffs = float4(0.0f,0.0f,0.0f,0.0f);

		// get index of corresponding voxel
		int gridIndex = GetGridIndex(samplePos);
		VOXEL voxel = gridBuffer[gridIndex];

		// If voxel contains geometry info, find closest normal to current direction. In this way the highest
		// occlusion can be generated. Then get SH-coeffs for retrieved normal.
		if(voxel.occlusion > 0)
		{	
			float dotProduct;
			float3 occlusionNormal = GetClosestNormal(voxel.normalMasks,-directions[i],dotProduct);
			occlusionCoeffs = ClampedCosineCoeffs(occlusionNormal);
		} 


		[unroll]
    for(int j=0;j<6;j++)
    {
			// get direction for face of current cell to current neighbor cell center
			float3 neighborCellCenter = directions[i];
			float3 facePosition = directions[j]*0.5f;
			float3 dir = facePosition-neighborCellCenter;
			float fLength = length(dir);
			dir /= fLength;

			// get corresponding solid angle
      float solidAngle = 0.0f;
			if(fLength>0.5f)
				solidAngle = (fLength>=1.5f) ? SOLID_ANGLE_A : SOLID_ANGLE_B;

			// get SH-coeffs for direction 
      float4 dirSH = SH(dir);  

			// calculate flux from neigbor cell to face of current cell 
			float3 flux;
      flux.r = dot(redSHCoeffs,dirSH);
      flux.g = dot(greenSHCoeffs,dirSH);
			flux.b = dot(blueSHCoeffs,dirSH);
			flux = max(0.0f,flux)*solidAngle*FLUX_AMPLIFIER;


			// apply occlusion
      float occlusion = 1.0f-saturate(OCCLUSION_AMPLIFIER*dot(occlusionCoeffs,dirSH));
			flux *= occlusion;


			// add contribution to SH-coeffs sums
      float4 coeffs = faceCoeffs[j];
      sumRedSHCoeffs += coeffs*flux.r;
		  sumGreenSHCoeffs += coeffs*flux.g;
      sumBlueSHCoeffs += coeffs*flux.b;
		}
	}

	// write out generated red/ green/ blue SH-coeffs
	redOutputTexture[elementPos] = sumRedSHCoeffs;
	greenOutputTexture[elementPos] = sumGreenSHCoeffs;
	blueOutputTexture[elementPos] = sumBlueSHCoeffs;
}
