struct PS_INPUT
{
    float4 position      : SV_POSITION;
    float2 texCoords     : TEXCOORD0;
    float3 worldPosition : TEXCOORD1;
    float3 worldNormal   : TEXCOORD2;
    float3 worldTangent  : TEXCOORD3;
    float3 worldBinormal : TEXCOORD4;
};


float4 main(PS_INPUT input) : SV_TARGET
{
    float3 normal = normalize(input.worldNormal);

    // Convert normal direction from [-1, 1] to [0, 1].
	
    float3 color = normal * 0.5f + 0.5f;

    return float4(color, 1.0f);
}