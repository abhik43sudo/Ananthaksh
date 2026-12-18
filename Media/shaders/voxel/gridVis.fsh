
Texture2D normalMap: register(t1); // normalDepth
SamplerState normalMapSampler: register(s1);

struct VOXEL
{
  uint colorMask; // encoded color 
  uint4 normalMasks; // encoded normals
  uint occlusion; // voxel only contains geometry info if occlusion is greater 0
};

StructuredBuffer<VOXEL> fineGridBuffer: register(t9);
StructuredBuffer<VOXEL> coarseGridBuffer: register(t10);

cbuffer ConstantBuffer : register(b0)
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



cbuffer ConstantBuffer: register(b1)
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
	float3 frustumRayN = normalize(frustumRay);
	position.xyz = cameraPosition+(frustumRayN*depth);
	position.w = 1.0f;
	return position;
}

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

FS_OUTPUT main(GS_OUTPUT input) 
{
  	FS_OUTPUT output;
	float4 bumpDepth 	= normalMap.Sample(normalMapSampler,input.texCoords); 
	float4 position 	= DecodePosition(bumpDepth.w,input.frustumRay);

	// find for the current pixel best voxel representation
	int gridRes = 0;	
	float3 offset = (position.xyz-snappedGridPositions[0].xyz)*gridCellSizes.y;
	float dist = length(offset);
	if(dist>15.0f)
	{
    offset = (position.xyz-snappedGridPositions[1].xyz)*gridCellSizes.w;
    dist = length(offset);
		gridRes = (dist < 15.0f) ? 1 : 2;
	}
 
	float3 color = float3(0.5f,0.5f,0.5f);

	// if voxel could be retrieved, get color
	if(gridRes < 2)
	{
		// get index of current voxel
		offset = round(offset);
		int3 voxelPos = int3(16,16,16)+int3(offset.x,offset.y,offset.z);
		if((voxelPos.x<0)||(voxelPos.x>31)||(voxelPos.y<0)||(voxelPos.y>31)||(voxelPos.z<0)||(voxelPos.z>31))
			discard;
		int gridIndex = GetGridIndex(voxelPos);

		// get voxel
		VOXEL voxel;
		if(gridRes==0)
			voxel = fineGridBuffer[gridIndex];
		else
			voxel = coarseGridBuffer[gridIndex];

		// decode color
	  color = DecodeColor(voxel.colorMask);
	}

	output.fragColor = float4(color,1.0f);

	return output;
}