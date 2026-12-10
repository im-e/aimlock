// Pixel shader for HUD text: white letters with a black outline.
// The font picture is white, with the letter shapes in its alpha.
//
// Outline: look at points in a circle round this pixel. If any of them is inside a letter,
// this pixel is near the letter's edge, so it is drawn black (unless it is inside the letter itself).
Texture2D tex : register(t0);
SamplerState samplerLinear : register(s0);

cbuffer hudBuffer
{
	float4 colour;       // Colour of the letters
	float2 texelSize;    // Size of one pixel of the font picture, in texture coordinates
	float outlineWidth;  // Thickness of the outline, in font picture pixels
};

struct PS_INPUT
{
	float4 Pos : SV_POSITION;
	float2 TexCoords : TEXCOORD;
	float4 Colour : COLOUR; // Only used by panels, but must match the vertex shader's output
};

float4 PS(PS_INPUT input) : SV_Target0
{
	// How much this pixel is inside a letter (0 = not at all, 1 = fully)
	float letter = tex.Sample(samplerLinear, input.TexCoords).a;

	// How much any point nearby is inside a letter. Two circles of 16 points, one at the
	// full outline width and one at half of it, so thin parts of letters aren't missed.
	float nearLetter = letter;
	for (int i = 0; i < 16; i++)
	{
		float angle = i * 6.2831853 / 16.0;
		float2 direction = float2(cos(angle), sin(angle));

		float2 farOffset = direction * outlineWidth * texelSize;
		nearLetter = max(nearLetter, tex.Sample(samplerLinear, input.TexCoords + farOffset).a);

		float2 nearOffset = direction * outlineWidth * 0.5 * texelSize;
		nearLetter = max(nearLetter, tex.Sample(samplerLinear, input.TexCoords + nearOffset).a);
	}

	// Black at the outline, blending into the letter colour inside the letter
	float3 result = lerp(float3(0.0, 0.0, 0.0), colour.rgb, letter);
	return float4(result, nearLetter * colour.a);
}
