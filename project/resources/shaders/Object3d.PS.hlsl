#include "Objec3d.hlsli"
#include "Lihting.hlsli"
struct Material {
    float4 color;
    int enableLighting;
    float shininess;
    float specularStrength;
    float padding;
    float4x4 uvTransform;
};

ConstantBuffer<Material> gMaterial : register(b0);
ConstantBuffer<LightGroupData> gLights : register(b1);
Texture2D<float4> gTexture : register(t0);
SamplerState gSampler : register(s0);

struct PixelShaderInput {
    float4 position : SV_POSITION;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
	float3 worldPosition : TEXCOORD1;
};

struct PixelShaderOutput {
    float4 color : SV_TARGET0;
};

PixelShaderOutput main(PixelShaderInput input) {
    PixelShaderOutput output;
    float4 transformedTexcoord = mul(float4(input.texcoord, 0.0f, 1.0f), gMaterial.uvTransform);
    float4 textureColor = gTexture.Sample(gSampler, transformedTexcoord.xy);

    output.color = gMaterial.color * textureColor;

    if (gMaterial.enableLighting != 0) {
        float3 normalizedNormal = normalize(input.normal);
        float3 specularAmount;
        const float3 diffuseAmount = ComputeLighting(
            gLights, input.worldPosition, normalizedNormal, 2, 1.0f,
            gMaterial.shininess, specularAmount);
        output.color.rgb = output.color.rgb * diffuseAmount +
            specularAmount * gMaterial.specularStrength;
    }

    if (textureColor.a < 0.5f) {
        discard;
    }

    return output;
}

