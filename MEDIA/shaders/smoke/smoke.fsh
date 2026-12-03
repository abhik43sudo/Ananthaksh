
Texture2D smokeTexture : register(t0);
SamplerState smokeSampler : register(s0);

struct PS_INPUT
{
    float4 position : SV_POSITION;
    float2 texCoords : TEXCOORD0;
    float opacity : TEXCOORD1;
};

float4 main(PS_INPUT input) : SV_TARGET
{
    // Sample smoke texture (R8_UNORM).
    float textureAlpha = smokeTexture.Sample(
        smokeSampler,
        input.texCoords
    ).r;

    // Apply particle opacity.
    float alpha = textureAlpha * input.opacity;

    // White smoke with transparency.
    return float4(1.0f, 1.0f, 1.0f, alpha);
}
