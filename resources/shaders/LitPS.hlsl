// Pixel shader for lit meshes with a flat colour (no texture).
// Lighting is Blinn-Phong with one directional light (the sun), with shadows and distance fog.

// The light buffer, shadow lookup and fog are shared with the other lit shaders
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
	float3 N = normalize(input.Normal);
	float3 L = normalize(-sunDirection);                        // Towards the sun
	float3 V = normalize(cameraPosition - input.WorldPos);      // Towards the camera
	float3 H = normalize(L + V);                                // Halfway vector (the "Blinn" part)

	float diffuse = max(dot(N, L), 0.0);

	// Only add a highlight on the side facing the sun
	float specular = 0.0;
	if (diffuse > 0.0)
	{
		specular = pow(max(dot(N, H), 0.0), shininess) * specularStrength;
	}

	// Shadow mapping: the sun's light (diffuse and highlight) is blocked where something is between
	// this pixel and the sun. Ambient light still gets in, so shadows are darker, not black.
	float sunlight = getSunlight(input.WorldPos, input.Normal);

	float3 colour = objectColour * (ambientColour + sunColour * diffuse * sunlight) + sunColour * specular * sunlight;

	// Distance fog last, so it covers the lighting too
	colour = applyFog(colour, input.WorldPos);
	return float4(colour, 1.0);
}
