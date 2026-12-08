// Pixel shader for the crosshair: just the image, with its alpha used for blending.
Texture2D tex : register(t0);
SamplerState samplerLinear : register(s0);

struct PS_INPUT
{
	float4 Pos : SV_POSITION;
	float2 TexCoords : TEXCOORD;
};

float4 PS(PS_INPUT input) : SV_Target0
{
	float4 colour = tex.Sample(samplerLinear, input.TexCoords);

	// The PNG colours are sRGB, and the screen buffer turns linear colours into sRGB when it stores them.
	// Turn the colour into linear first so the crosshair shows up as the exact colour in the image.
	colour.rgb = pow(colour.rgb, 2.2);
	return colour;
}
