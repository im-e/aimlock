// Vertex shader for the grass. Two techniques in one shader:
//
// 1. INSTANCING: every clump of grass is the same small mesh. Each clump's world matrix comes from a
//    per-instance vertex buffer (see InstanceBuffer.h), so thousands of clumps are one draw call.
//
// 2. VERTEX SHADER ANIMATION (wind): the top of each blade is pushed sideways by a sine wave that
//    changes over time. The bottom of the blade doesn't move, so the grass bends instead of sliding.
//    Each clump uses its position as a phase offset, so the wind rolls across the field in waves
//    rather than every clump moving together.
//
// Uses GrassPS.hlsl as its pixel shader.
cbuffer grassBuffer
{
	float4x4 VP;
	float time;           // Seconds since the game started
	float windStrength;   // How far the tip of a blade moves, in metres
	float2 windDirection; // Which way the wind blows across the ground (x, z)
};

struct VS_INPUT
{
	// Per vertex (slot 0)
	float4 Pos : POSITION;
	float3 Normal : NORMAL;
	float4 Tangent : TANGENT;
	float2 TexCoords : TEXCOORD;

	// Per instance (slot 1): the 4 rows of this clump's world matrix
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

	// Same as LitInstancedVS: build the world matrix from its rows and multiply W * position
	float4x4 W = float4x4(input.World0, input.World1, input.World2, input.World3);
	float4 worldPos = mul(W, input.Pos);

	// Where the clump is planted (the translation is in the last column of the matrix)
	float3 clumpPosition = float3(input.World0.w, input.World1.w, input.World2.w);

	// Wind. Two sine waves at different speeds so it looks gusty rather than a steady rock back and forth.
	float phase = clumpPosition.x * 0.35 + clumpPosition.z * 0.25;
	float sway = sin(time * 1.8 + phase) * 0.7 + sin(time * 3.1 + phase * 1.7) * 0.3;

	// How much this vertex bends: 0 at the root (Pos.y = 0), 1 at the tip (Pos.y = 1).
	// Squared, so the blade curves over instead of leaning like a stick.
	float bend = input.Pos.y * input.Pos.y;

	worldPos.x += windDirection.x * sway * windStrength * bend;
	worldPos.z += windDirection.y * sway * windStrength * bend;

	output.WorldPos = worldPos.xyz;
	output.Pos = mul(worldPos, VP);
	output.Normal = mul((float3x3)W, input.Normal);
	output.Tangent.xyz = mul((float3x3)W, input.Tangent.xyz);
	output.Tangent.w = input.Tangent.w;
	output.TexCoords = input.TexCoords;
	return output;
}
