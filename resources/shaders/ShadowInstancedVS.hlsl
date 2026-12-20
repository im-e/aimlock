// Vertex shader for the shadow pass of instanced meshes (the targets), see ShadowMap.h.
// Same as ShadowVS, but each copy's world matrix comes from the instance buffer, like LitInstancedVS.
cbuffer shadowBuffer
{
	float4x4 VP; // The sun's view-projection (ShadowMap::viewProjection)
};

struct VS_INPUT
{
	// Per vertex (slot 0)
	float4 Pos : POSITION;
	float3 Normal : NORMAL;
	float4 Tangent : TANGENT;
	float2 TexCoords : TEXCOORD;

	// Per instance (slot 1): the 4 rows of this copy's world matrix
	float4 World0 : INSTANCEWORLD0;
	float4 World1 : INSTANCEWORLD1;
	float4 World2 : INSTANCEWORLD2;
	float4 World3 : INSTANCEWORLD3;
};

struct PS_INPUT
{
	float4 Pos : SV_POSITION;
};

PS_INPUT VS(VS_INPUT input)
{
	PS_INPUT output;
	float4x4 W = float4x4(input.World0, input.World1, input.World2, input.World3);
	float4 worldPos = mul(W, input.Pos);
	output.Pos = mul(worldPos, VP);
	return output;
}
