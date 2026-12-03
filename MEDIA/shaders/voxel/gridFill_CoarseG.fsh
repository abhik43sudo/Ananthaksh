
struct VOXEL
{
  uint colorMask; // encoded color 
  uint4 normalMasks; // encoded normals
  uint occlusion; // voxel only contains geometry info if occlusion is greater 0
};

// Encode specified color (range 0.0f-1.0f), so that each channel is
// stored in 8 bits of an unsigned integer.
uint EncodeColor(in float3 color)
{	
  int3 iColor = int3(color*255.0f);
  uint colorMask = (iColor.r<<16) | (iColor.g<<8) | iColor.b;
  return colorMask;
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


// get index into a 32x32x32 grid for the specified position
int GetGridIndex(in int3 position)
{
  return ((position.z*1024)+(position.y*32)+position.x);
}

Texture2D colorMap: register(t0); 
SamplerState colorMapSampler: register(s0);

RWStructuredBuffer<VOXEL> gridBuffer: register(u1);


cbuffer ConstantBuffer : register(b0)
{
    matrix gridViewProjMatrices[6];
	float4 gridCellSizes; 
	float4 gridPositions[2];
	float4 snappedGridPositions[2];
};

struct GS_OUTPUT
{
	float4 position: SV_POSITION;
	float3 positionWS: POS_WS;
  	float2 texCoords: TEXCOORD;
	float3 normal: NORMAL;
};

// normalized directions of 4 faces of a tetrahedron
static float3 faceVectors[4] = { float3(0.0f,-0.57735026f,0.81649661f),
                                 float3(0.0f,-0.57735026f,-0.81649661f),
                                 float3(-0.81649661f,0.57735026f,0.0f),
													       float3(0.81649661f,0.57735026f,0.0f) };

int GetNormalIndex(in float3 normal,out float dotProduct)
{
	float4x3 faceMatrix;
	faceMatrix[0] = faceVectors[0];
	faceMatrix[1] = faceVectors[1];
	faceMatrix[2] = faceVectors[2];
	faceMatrix[3] = faceVectors[3];   
	float4 dotProducts = mul(faceMatrix,normal);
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
	return index;
}

// Instead of outputting the rasterized information into the bound render-target, it will be
// written into a 3D structured buffer. In this way dynamically a voxel-grid can be generated.
// Among the variety of DX11 buffers the RWStructuredBuffer has been chosen, because this is 
// the only possibility to write out atomically information into multiple variables without
// having to use for each variable a separate buffer.
void main(GS_OUTPUT input) 
{
	// get surface color 
	float4 base = colorMap.Sample(colorMapSampler,input.texCoords); 

	// encode color into unsigned integer
  uint colorMask = EncodeColor(base.rgb);

	// Since voxels are a simplified representation of the actual scene, high frequency information
	// get lost. In order to amplify color bleeding in the final global illumination output, colors
	// with high difference in their color channels (called here contrast) are preferred. By writing
	// the contrast value (0-255) in the highest 8 bit of the color-mask, automatically colors with 
	// high contrast will dominate, since we write the results with an InterlockedMax into the voxel-
	// grids.
  	float contrast = length(base.rrg-base.gbb)/(sqrt(2.0f)+base.r+base.g+base.b);
  	int iContrast = int(contrast*255.0f);
  	colorMask |= iContrast<<24;

	// encode normal into unsigned integer
	float3 normal = normalize(input.normal);
	uint normalMask = EncodeNormal(normal);

	// Normals values also have to be carefully written into the voxels, since for example thin geometry 
	// can have opposite normals in one single voxel. Therefore it is determined, to which face of a 
	// tetrahedron the current normal is closest to. By writing the corresponding dotProduct value in the
	// highest 5 bit of the normal-mask, automatically the closest normal to the determined tetrahedron 
	// face will be selected, since we write the results with an InterlockeMax into the voxel-grids. 
	// According to the retrieved tetrahedron face the normals are written into the corresponding normal 
	// channel of the voxel. Later on, when the voxels are illuminated, the closest normal to the light-
	// vector is chosen, so that the best illumination can be obtained.
	float dotProduct;
  	int normalIndex = GetNormalIndex(normal,dotProduct);
	int iDotProduct = int(saturate(dotProduct)*31.0f);
	normalMask |= iDotProduct<<27; 
	
	// get offset into the voxel-grid
	//COARSE_GRID
	float3 offset = (input.positionWS-snappedGridPositions[1].xyz)*gridCellSizes.w;

	offset = round(offset);

	// get position in the voxel-grid
	int3 voxelPos = int3(16,16,16)+int3(offset.x,offset.y,offset.z);
	
	// To avoid raise conditions between multiple threads, that write into the same location, atomic
	// functions have to be used. Only output voxels that are inside the boundaries of the grid.
	if((voxelPos.x>-1)&&(voxelPos.x<32)&&(voxelPos.y>-1)&&(voxelPos.y<32)&&(voxelPos.z>-1)&&(voxelPos.z<32))
	{
		// get index into the voxel-grid
		int gridIndex = GetGridIndex(voxelPos);

	  	// output color
		InterlockedMax(gridBuffer[gridIndex].colorMask,colorMask);

		// output normal according to normal index
    	InterlockedMax(gridBuffer[gridIndex].normalMasks[normalIndex],normalMask);

		// Mark voxel, so that later on it can easily be determined, whether a voxel contains
		// actually geometry information.
		InterlockedMax(gridBuffer[gridIndex].occlusion,1);
	}
}


