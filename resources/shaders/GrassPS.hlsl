// Pixel shader for the grass (used with GrassVS.hlsl).
//
// ALPHA TESTING: the grass texture is a picture of blades with see-through gaps between them.
// Pixels where the texture's alpha is below 0.5 are thrown away with discard, so only the blades
// are drawn. Nothing is blended, so the grass still writes to the depth buffer and can be drawn
// in any order, unlike alpha blending which needs see-through things sorted back to front.
Texture2D tex : register(t0);
SamplerState samplerLinear : register(s0);

// Same light buffer as the other lit shaders, so DirectionalLight::upload fills it in
#include "Lighting.hlsli"

struct PS_INPUT
{
	float4 Pos : SV_POSITION;
	float3 Normal : NORMAL;
	float4 Tangent : TANGENT;
	float2 TexCoords : TEXCOORD;
	float3 WorldPos : WORLDPOS;
};

float4 PS(PS_INPUT input) : SV_Target0
{
	float4 texColour = tex.Sample(samplerLinear, input.TexCoords);

	// The alpha test
	if (texColour.a < 0.5)
	{
		discard;
	}

	float3 albedo = texColour.rgb * objectColour;

	// The grass mesh's normals point straight up (see GrassField.cpp), so the blades are lit like the
	// ground they grow from and don't flash light and dark as the crossed quads face different ways
	float3 N = normalize(input.Normal);
	float3 L = normalize(-sunDirection);
	float diffuse = max(dot(N, L), 0.0);

	// Darker at the root, where the blades shade each other. TexCoords.y is 0 at the tip and 1 at the root.
	float rootShade = lerp(1.0, 0.55, input.TexCoords.y);

	// The walls, rocks, trees and targets cast shadows onto the grass (the grass itself doesn't cast any)
	float sunlight = getSunlight(input.WorldPos, input.Normal);

	float3 colour = albedo * (ambientColour + sunColour * diffuse * sunlight) * rootShade;
	colour = applyFog(colour, input.WorldPos);
	return float4(colour, 1.0);
}
