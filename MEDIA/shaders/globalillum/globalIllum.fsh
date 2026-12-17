#define PI 3.14159265f


Texture2D colorMap: register(t0); // albedoGloss
SamplerState colorMapSampler: register(s0);

Texture2D normalMap: register(t1); // normalDepth
SamplerState normalMapSampler: register(s1);

// FINE_GRID
Texture2DArray customMap0: register(t3); 			// redSHCoeffs 
SamplerState customMap0Sampler: register(s3);
Texture2DArray customMap1: register(t4); 			// greenSHCoeffs 
SamplerState customMap1Sampler: register(s4);
Texture2DArray customMap2: register(t5); 			// blueSHCoeffs
SamplerState customMap2Sampler: register(s5);

// COARSE_GRID
Texture2DArray customMap3: register(t6); 			// redSHCoeffs 
SamplerState customMap3Sampler: register(s6);
Texture2DArray customMap4: register(t7); 			// greenSHCoeffs 
SamplerState customMap4Sampler: register(s7);
Texture2DArray customMap5: register(t8); 			// blueSHCoeffs
SamplerState customMap5Sampler: register(s8);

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

cbuffer GLOBAL_ILLUMINATION_UB : register(b1)
{
    int indirectOnly;
    float3 padding;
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
  	float2 texCoords: TEXCOORD;
	float3 frustumRay: FRUSTUM_RAY;
};

struct FS_OUTPUT
{
  	float4 fragColor: SV_TARGET;
};

// reconstruct world-space position from depth
float4 DecodePosition(in float depth,in float3 frustumRay)
{
  	float4 position;
	float3 frustumRayN 	= normalize(frustumRay);
	position.xyz 		= cameraPosition+(frustumRayN*depth);
	position.w 			= 1.0f;
	return position;
}

// After calculating the texCoords into the 2D texture arrays, the SH-coeffs are trilinearly sampled and
// finally a SH-lighting is done to generate the diffuse global illumination.
float3 GetDiffuseIllum(in float3 offset,in float4 surfaceNormalLobe,in Texture2DArray redSHCoeffsMap,
											 in Texture2DArray greenSHCoeffsMap,in Texture2DArray blueSHCoeffsMap)
{
	// get texCoords into 2D texture arrays
  	float3 texCoords = float3(16.5f,16.5f,16.0f)+offset;
	texCoords.xy /= 32.0f;

	// Since hardware already does the filtering in each 2D texture slice, manually only the filtering into
	// the third dimension has to be done.
  	int lowZ = floor(texCoords.z);
  	int highZ = min(lowZ+1,32-1);
  	float highZWeight = texCoords.z-lowZ;
  	float lowZWeight = 1.0f-highZWeight;
  	float3 texCoordsLow = float3(texCoords.x,texCoords.y,lowZ);
  	float3 texCoordsHigh = float3(texCoords.x,texCoords.y,highZ);

	// sample red/ green/ blue SH-coeffs trilinearly from the 2D texture arrays
  	float4 redSHCoeffs = lowZWeight*redSHCoeffsMap.Sample(customMap0Sampler,texCoordsLow) + highZWeight*redSHCoeffsMap.Sample(customMap0Sampler,texCoordsHigh);
  	float4 greenSHCoeffs = lowZWeight*greenSHCoeffsMap.Sample(customMap0Sampler,texCoordsLow) + highZWeight*greenSHCoeffsMap.Sample(customMap0Sampler,texCoordsHigh);
  	float4 blueSHCoeffs = lowZWeight*blueSHCoeffsMap.Sample(customMap0Sampler,texCoordsLow) + highZWeight*blueSHCoeffsMap.Sample(customMap0Sampler,texCoordsHigh);

	// Do diffuse SH-lighting by simply calculating the dot-product between the SH-coeffs from the virtual 
	// point lights and the surface SH-coeffs.
	float3 vDiffuse;
	vDiffuse.r = dot(redSHCoeffs,surfaceNormalLobe);
	vDiffuse.g = dot(greenSHCoeffs,surfaceNormalLobe);
	vDiffuse.b = dot(blueSHCoeffs,surfaceNormalLobe);

  	return vDiffuse;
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
	float4 bumpDepth = normalMap.Sample(normalMapSampler,input.texCoords); 
	float4 position = DecodePosition(bumpDepth.w,input.frustumRay);


	float3 albedo = colorMap.Sample(colorMapSampler,input.texCoords).rgb;

	 
	// get surface SH-coeffs
	float3 normal = normalize(bumpDepth.xyz); 
  	float4 surfaceNormalLobe = ClampedCosineCoeffs(normal);

	// get offset into fine resolution grid
	float3 offset = (position.xyz-snappedGridPositions[0].xyz)*gridCellSizes.y;

	// The distance for lerping between fine and coarse resolution grid has to be calculated with
	// the unsnapped grid-center, in order to avoid artefacts in the lerp area.
	float3 lerpOffset = (position.xyz-gridPositions[0].xyz)*gridCellSizes.y;
	float lerpDist = length(lerpOffset);

	// get diffuse global illumination from fine resolution grid
	float3 fineDiffuseIllum = GetDiffuseIllum(offset,surfaceNormalLobe,customMap0,customMap1,customMap2);
	
	// get offset into coarse resolution grid
	offset = (position.xyz-snappedGridPositions[1].xyz)*gridCellSizes.w;	

	// get diffuse global illumination from coarse resolution grid
	float3 coarseDiffuseIllum = GetDiffuseIllum(offset,surfaceNormalLobe,customMap3,customMap4,customMap5);
	
	// lerp between results from both grids
	float factor = saturate((lerpDist-12.0f)*0.25f);
	float3 diffuseIllum = lerp(fineDiffuseIllum,coarseDiffuseIllum,factor);

	diffuseIllum = max(diffuseIllum,float3(0.0f,0.0f,0.0f));
	diffuseIllum /= PI;


	float3 outputColor;

	if (indirectOnly != 0)
	{
		outputColor = diffuseIllum;
	}
	else
	{
		outputColor = diffuseIllum * albedo;
	}

	
	output.fragColor = float4(outputColor,1.0f);

	return output;
}