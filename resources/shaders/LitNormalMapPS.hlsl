// Pixel shader for lit, textured, NORMAL MAPPED meshes (used with LitVS.hlsl).
// Same Blinn-Phong lighting as LitTexturedPS, but the normal used for lighting comes from a normal map,
// so a flat wall or floor gets the small bumps and cracks of the stone, brick or ground in its texture.
//
// The normal map stores a direction in "tangent space": x along the texture's U, y along V, z straight out
// of the surface. The TBN matrix (tangent, bitangent, normal) turns it into a world space direction.
Texture2D tex : register(t0);       // Colour
Texture2D normalMap : register(t1); // Normals (DirectX style, the _NormalDX files). Must sit right after tex in the heap.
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
	float2 uv = input.TexCoords * uvScale;

	float4 texColour = tex.Sample(samplerLinear, uv);
	if (texColour.a < 0.5)
	{
		discard;
	}
	float3 albedo = texColour.rgb * objectColour;

	// Build the TBN matrix
	float3 N = normalize(input.Normal);
	float3 T = normalize(input.Tangent.xyz);
	T = normalize(T - dot(T, N) * N);          // Make sure the tangent is at right angles to the normal
	float3 B = cross(N, T) * input.Tangent.w;  // Bitangent: the way V goes across the surface

	// Read the normal map. Colours are 0 to 1, directions are -1 to 1.
	float3 mapNormal = normalMap.Sample(samplerLinear, uv).rgb * 2.0 - 1.0;

	// Tangent space -> world space
	N = normalize(mapNormal.x * T + mapNormal.y * B + mapNormal.z * N);

	// Blinn-Phong, as in LitTexturedPS, with the bumpy normal
	float3 L = normalize(-sunDirection);
	float3 V = normalize(cameraPosition - input.WorldPos);
	float3 H = normalize(L + V);

	float diffuse = max(dot(N, L), 0.0);

	float specular = 0.0;
	if (diffuse > 0.0)
	{
		specular = pow(max(dot(N, H), 0.0), shininess) * specularStrength;
	}

	// Shadow mapping, then fog (see Lighting.hlsli). The shadow lookup uses the flat vertex normal,
	// not the bumpy one: the bumps are too small to show up in the shadow map.
	float sunlight = getSunlight(input.WorldPos, input.Normal);
	float3 colour = albedo * (ambientColour + sunColour * diffuse * sunlight) + sunColour * specular * sunlight;
	colour = applyFog(colour, input.WorldPos);
	return float4(colour, 1.0);
}
