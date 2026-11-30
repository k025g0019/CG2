#include "Objec3d.hlsli"


struct TransformationMatrix
{
    float4x4 WVP;
    float4x4 World;
    float4x4 NormalMatrix;
};

ConstantBuffer<TransformationMatrix> gTransformationMatrix : register(b0);

struct VertexShaderInput
{
    float4 position : POSITION0;
    float2 texcoord : TEXCOORD0;
    float3 normal : NORMAL0;
};

VertexShaderOutput main(VertexShaderInput input)
{
    VertexShaderOutput output;

    float3 transformedNormal =
        mul(input.normal, (float3x3)gTransformationMatrix.NormalMatrix);

    output.position = mul(input.position, gTransformationMatrix.WVP);
    output.texcoord = input.texcoord;
    output.normal = transformedNormal;
	output.worldPosition = mul(input.position, gTransformationMatrix.World).xyz;

    return output;
}
