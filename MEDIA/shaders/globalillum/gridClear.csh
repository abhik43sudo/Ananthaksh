
struct VOXEL
{
  uint 	colorMask; // encoded color 
  uint4 normalMasks; // encoded normals
  uint 	occlusion; // voxel only contains geometry info if occlusion is greater 0
};


RWStructuredBuffer<VOXEL> fineGridBuffer: register(u0);
RWStructuredBuffer<VOXEL> coarseGridBuffer: register(u1);

// get index into a 32x32x32 grid for the specified position
int GetGridIndex(in int3 position)
{
  return ((position.z*1024)+(position.y*32)+position.x);
}

[numthreads(8, 8, 8)]
void main(uint3 GroupID : SV_GroupID, uint3 DispatchThreadID : SV_DispatchThreadID,
		      uint3 GroupThreadID : SV_GroupThreadID, uint GroupIndex : SV_GroupIndex)
{
	int3 voxelPos = DispatchThreadID.xyz;
	int gridIndex = GetGridIndex(voxelPos);

	VOXEL gridElement;
	gridElement.colorMask = 0;	
	gridElement.normalMasks = uint4(0,0,0,0);
	gridElement.occlusion = 0;

	// clear fine and coarse resolution voxel-grid
  fineGridBuffer[gridIndex] = gridElement;
	coarseGridBuffer[gridIndex] = gridElement;
}
