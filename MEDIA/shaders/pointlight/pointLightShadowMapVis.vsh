struct VS_OUTPUT
{
    float4 position : SV_POSITION;
    float2 texCoord : TEXCOORD0;
};

VS_OUTPUT main(uint vertexID : SV_VertexID)
{
    VS_OUTPUT output;

    // Fullscreen quad (triangle strip, 4 vertices)
    float2 pos[4] =
    {
        float2(-1.0f, -1.0f), // bottom-left
        float2( 1.0f, -1.0f), // bottom-right
        float2(-1.0f,  1.0f), // top-left
        float2( 1.0f,  1.0f)  // top-right
    };

    float2 uv[4] =
    {
        float2(0, 1),
        float2(1, 1),
        float2(0, 0),
        float2(1, 0)
    };

    output.position = float4(pos[vertexID], 0.0f, 1.0f);
    output.texCoord = uv[vertexID];

    return output;
}
