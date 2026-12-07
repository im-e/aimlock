// Vertex shader for lit static meshes.
// Same as StaticModelVS, but it also passes the world position on to the pixel shader,
// because Blinn-Phong needs to know where the pixel is to work out the view direction.
cbuffer staticMeshBuffer
{
	float4x4 W;
	float4x4 VP;
};

struct VS_INPUT
{
	float4 Pos : POSITION;
	float3 Normal : NORMAL;
	float4 Tangent : TANGENT;
	float2 TexCoords : TEXCOORD;
};

struct PS_INPUT
{
	float4 Pos : SV_POSITION;
	float3 Normal : NORMAL;
	float4 Tangent : TANGENT;
	float2 TexCoords : TEXCOORD;
	float3 WorldPos : WORLDPOS;
};

PS_INPUT VS(VS_INPUT input)
{
	PS_INPUT output;
	float4 worldPos = mul(input.Pos, W);
	output.WorldPos = worldPos.xyz;
	output.Pos = mul(worldPos, VP);
	output.Normal = mul(input.Normal, (float3x3)W);
	output.Tangent.xyz = mul(input.Tangent.xyz, (float3x3)W);
	output.Tangent.w = input.Tangent.w;
	output.TexCoords = input.TexCoords;
	return output;
}
