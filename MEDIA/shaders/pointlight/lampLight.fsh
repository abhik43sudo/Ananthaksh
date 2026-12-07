
Texture2D colorMap : register(t0);
SamplerState colorMapSampler : register(s0);

Texture2D normalMap : register(t1);
SamplerState normalMapSampler : register(s1);

Texture2D specularMap : register(t2);
SamplerState specularMapSampler : register(s2);


struct LAMP_LIGHT_DATA
{
    float3 ambientLight;
    float constantAtt;

    float3 diffuseLight;
    float linearAtt;

    float3 specularLight;
    float quadraticAtt;

    float3 lightPosition;
    float padding;
};


cbuffer LAMP_LIGHT_UB : register(b1)
{
    int lampLightCount;
    float3 lampPadding;

    LAMP_LIGHT_DATA lampLight;
};


struct VS_OUTPUT
{
    float2 texCoords : TEXCOORD0;
    float3 normal : NORMAL;
    float3 tangent : TANGENT;
    float3 bitangent : BINORMAL;
    float4 position : SV_POSITION;
    float4 positionWS : WORLD_POS;
    float3 eye : TEXCOORD1;
};


float4 main(VS_OUTPUT input) : SV_TARGET
{
    if (lampLightCount <= 0)
    {
        return float4(0.0f, 0.0f, 0.0f, 0.0f);
    }


    // Material textures.

    float4 albedoColor = colorMap.Sample(colorMapSampler, input.texCoords);

    float gloss = specularMap.Sample(specularMapSampler, input.texCoords).r;


    // Tangent space normal.

    float3x3 tangentMatrix;

    tangentMatrix[0] = normalize(input.tangent);

    tangentMatrix[1] = normalize(input.bitangent);

    tangentMatrix[2] = normalize(input.normal);


    float3 bump = normalMap.Sample(normalMapSampler, input.texCoords).xyz * 2.0f - 1.0f;

    bump = normalize(mul(bump, tangentMatrix));


    // View direction.

    float3 viewDirection = normalize(input.eye);


    // Direction from surface to LampLight.

    float3 lightVector = lampLight.lightPosition - input.positionWS.xyz;

    float distanceToLight = length(lightVector);

    float3 lightDirection = float3(0.0f, 0.0f, 0.0f);

    if (distanceToLight > 0.0001f)
    {
        lightDirection = lightVector / distanceToLight;
    }


    // Polynomial attenuation.

    float attenuationDenominator =
        lampLight.constantAtt +
        lampLight.linearAtt * distanceToLight +
        lampLight.quadraticAtt *
        distanceToLight * distanceToLight;

    float attenuation = 0.0f;

    if (attenuationDenominator > 0.0001f)
    {
        attenuation = 1.0f / attenuationDenominator;
    }


    // Blinn-Phong lighting.

    float ndl = saturate(dot(bump, lightDirection));

    float3 halfVector = normalize(lightDirection + viewDirection);

    float specularFactor = 0.0f;

    if (ndl > 0.0f)
    {
        specularFactor = pow(saturate(dot(bump, halfVector)), 32.0f);
    }


    // Ambient.

    float3 ambient = albedoColor.rgb * lampLight.ambientLight;


    // Diffuse.

    float3 diffuse = albedoColor.rgb * lampLight.diffuseLight * ndl;


    // Specular.

    float3 specular = lampLight.specularLight * gloss * specularFactor;


    // Final LampLight contribution.

    float3 lighting = (ambient + diffuse + specular) * attenuation;

    return float4(lighting, 1.0f);
}
