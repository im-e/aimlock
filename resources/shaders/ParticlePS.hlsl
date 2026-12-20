// Pixel shader for the hit sparks (used with ParticleVS.hlsl).
// No texture: the glow is worked out from how far the pixel is from the middle of the square,
// so each square becomes a soft round dot that is brightest in the middle.
// The PSO uses additive blending, so the colour returned here is added to what is already on screen.
struct PS_INPUT
{
	float4 Pos : SV_POSITION;
	float2 TexCoords : TEXCOORD;
	float4 Colour : COLOUR;
};

float4 PS(PS_INPUT input) : SV_Target0
{
	// 0 in the middle of the square, 1 at the middle of each edge
	float distanceFromMiddle = length(input.TexCoords - float2(0.5, 0.5)) * 2.0;

	// 1 in the middle fading to 0 at the edge. Squared so the glow falls off softly.
	float glow = saturate(1.0 - distanceFromMiddle);
	glow = glow * glow;

	// Colour.a fades the spark out as it dies. 2.0 makes the middle bright enough to look hot.
	float3 colour = input.Colour.rgb * glow * input.Colour.a * 2.0;
	return float4(colour, 1.0);
}
