// Pixel shader for lit textured meshes.
// Same Blinn-Phong lighting as LitPS, but the surface colour comes from a texture
// (tinted by objectColour, so a white tint leaves the texture as it is).
Texture2D tex : register(t0);
SamplerState samplerLinear : register(s0);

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
	float4 texColour = tex.Sample(samplerLinear, input.TexCoords * uvScale);
	if (texColour.a < 0.5)
	{
		discard; // Cut-out parts of the texture, e.g. gaps between leaves
	}
	float3 albedo = texColour.rgb * objectColour;

	float3 N = normalize(input.Normal);
	float3 L = normalize(-sunDirection);
	float3 V = normalize(cameraPosition - input.WorldPos);
	float3 H = normalize(L + V);

	float diffuse = max(dot(N, L), 0.0);

	float specular = 0.0;
	if (diffuse > 0.0)
	{
		specular = pow(max(dot(N, H), 0.0), shininess) * specularStrength;
	}

	// Shadow mapping, then fog (see Lighting.hlsli)
	float sunlight = getSunlight(input.WorldPos, input.Normal);
	float3 colour = albedo * (ambientColour + sunColour * diffuse * sunlight) + sunColour * specular * sunlight;
	colour = applyFog(colour, input.WorldPos);
	return float4(colour, 1.0);
}
