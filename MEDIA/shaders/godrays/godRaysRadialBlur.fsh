
Texture2D occlusionMap : register(t0);
SamplerState occlusionSampler : register(s0);

cbuffer RadialBlurBuffer : register(b0)
{
    float2 lightPosition;
    float exposure;
    float decay;
    float density;
    float weight;
    int numSamples;
    float padding;
};

struct GS_OUTPUT
{
  	float4 position: SV_POSITION;
  	float2 texCoords: TEXCOORD;
	float3 frustumRay: FRUSTUM_RAY;
};

float4 main(GS_OUTPUT input) : SV_TARGET
{
    float2 texCoord = input.texCoords;

    float2 deltaTexCoord = (texCoord - lightPosition) * density / numSamples;

    float illuminationDecay = 1.0f;

    float3 color = float3(0.0f, 0.0f, 0.0f);

    for (int i = 0; i < numSamples; i++)
    {
        texCoord -= deltaTexCoord;

        float3 sampleColor = occlusionMap.Sample(occlusionSampler, texCoord).rgb;

        sampleColor *= illuminationDecay * weight;

        color += sampleColor;

        illuminationDecay *= decay;
    }

    return float4(color * exposure, 1.0f);
}
