// Vertex shader for the HUD (panels and text).
// Every panel and letter is the same 0-1 quad drawn many times with instancing. Each copy has its own
// matrix that scales and moves the quad straight into screen space (-1 to 1), so there is no camera.
// The HUD is flat, so the matrix's third row isn't needed for that. Letters use it to say which part
// of the font picture to show: (left, top, width, height) from 0 to 1. Panels use it for their colour (r, g, b, a).
struct VS_INPUT
{
	// Per vertex (slot 0)
	float4 Pos : POSITION;
	float3 Normal : NORMAL;
	float4 Tangent : TANGENT;
	float2 TexCoords : TEXCOORD;

	// Per instance (slot 1): the 4 rows of this copy's matrix
	float4 World0 : INSTANCEWORLD0;
	float4 World1 : INSTANCEWORLD1;
	float4 World2 : INSTANCEWORLD2;
	float4 World3 : INSTANCEWORLD3;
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
	float4x4 W = float4x4(input.World0, input.World1, input.World2, input.World3);
	float4 screenPos = mul(W, float4(input.Pos.xy, 0.0, 1.0));
	output.Pos = float4(screenPos.xy, 0.0, 1.0);

	// Pick out this letter's part of the font picture (panels ignore this)
	output.TexCoords = input.World2.xy + input.TexCoords * input.World2.zw;

	// Panels read their colour from the same row (text ignores this)
	output.Colour = input.World2;
	return output;
}
