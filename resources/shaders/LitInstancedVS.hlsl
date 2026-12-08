// Vertex shader for lit meshes drawn with instancing (lots of copies in one draw call).
// Same as LitVS, but the world matrix comes from the per-instance vertex buffer
// instead of the constant buffer, so every copy can be in a different place.
// Uses LitPS.hlsl as its pixel shader.
cbuffer staticMeshBuffer
{
	float4x4 VP;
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
	float3 Normal : NORMAL;
	float4 Tangent : TANGENT;
	float2 TexCoords : TEXCOORD;
	float3 WorldPos : WORLDPOS;
};

PS_INPUT VS(VS_INPUT input)
{
	PS_INPUT output;

	// Build the matrix from its rows. The rows are copied straight from the C++ Matrix,
	// which is written for column vectors (translation in the last column), so multiply W * position.
	float4x4 W = float4x4(input.World0, input.World1, input.World2, input.World3);

	float4 worldPos = mul(W, input.Pos);
	output.WorldPos = worldPos.xyz;
	output.Pos = mul(worldPos, VP);
	output.Normal = mul((float3x3)W, input.Normal);
	output.Tangent.xyz = mul((float3x3)W, input.Tangent.xyz);
	output.Tangent.w = input.Tangent.w;
	output.TexCoords = input.TexCoords;
	return output;
}
