// Pixel shader for HUD panels: flat see-through rectangles behind menu buttons and text.
// Each panel's colour comes from its instance matrix, so every panel can be a different colour
// and they can all still be drawn in one instanced draw call.
struct PS_INPUT
{
	float4 Pos : SV_POSITION;
	float2 TexCoords : TEXCOORD;
	float4 Colour : COLOUR;
};

float4 PS(PS_INPUT input) : SV_Target0
{
	return input.Colour;
}
