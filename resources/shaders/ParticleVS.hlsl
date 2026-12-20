// Vertex shader for the hit sparks (see Particles.h). Uses ParticlePS.hlsl.
//
// INSTANCING: every spark is the same 1 x 1 square. Each spark's position, size and colour come from
// the per instance buffer (slot 1), so all the sparks are one draw call.
//
// BILLBOARDING: the square is built from the camera's right and up directions instead of the world's
// x and y, so it always faces the camera, wherever the player looks.
cbuffer particleBuffer
{
	float4x4 VP;
	float3 cameraRight;
	float3 cameraUp;
};

struct VS_INPUT
{
	// Per vertex (slot 0): a corner of the square, -0.5 to 0.5
	float4 Pos : POSITION;
	float3 Normal : NORMAL;
	float4 Tangent : TANGENT;
	float2 TexCoords : TEXCOORD;

	// Per instance (slot 1)
	float4 PositionAndSize : PARTICLE0; // xyz = middle of the spark, w = its width
	float4 Colour : PARTICLE1;          // rgb = colour, a = how bright it still is
};

struct PS_INPUT
{
	float4 Pos : SV_POSITION;
	float2 TexCoords : TEXCOORD;
	float4 Colour : COLOUR;
};

PS_INPUT VS(VS_INPUT input)
{
	PS_INPUT output;

	float3 centre = input.PositionAndSize.xyz;
	float size = input.PositionAndSize.w;
	float3 worldPos = centre + (cameraRight * input.Pos.x + cameraUp * input.Pos.y) * size;

	output.Pos = mul(float4(worldPos, 1.0), VP);
	output.TexCoords = input.TexCoords;
	output.Colour = input.Colour;
	return output;
}
