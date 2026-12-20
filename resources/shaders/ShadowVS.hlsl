// Vertex shader for the shadow pass (see ShadowMap.h).
// Moves a mesh into the sun's view. Only the depth is kept, so nothing else is passed on.
cbuffer shadowBuffer
{
	float4x4 W;  // The object's world matrix
	float4x4 VP; // The sun's view-projection (ShadowMap::viewProjection)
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
};

PS_INPUT VS(VS_INPUT input)
{
	PS_INPUT output;
	float4 worldPos = mul(input.Pos, W);
	output.Pos = mul(worldPos, VP);
	return output;
}
