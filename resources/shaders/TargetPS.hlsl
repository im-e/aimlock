// Pixel shader for the targets (used with LitInstancedVS.hlsl).
// The outdoor arenas are busy (grass, trees, a sunset sky), so targets are drawn to stand out:
//   1. Mostly self-lit: the colour barely depends on the sun, so a target is just as bright
//      on its shadowed side and never blends into a dark background.
//   2. Rim highlight: the edges of the sphere (where it turns away from the camera) glow white,
//      which gives every target a bright outline against the grass and the sky.
//   3. A small Blinn-Phong highlight so it still looks round, not like a flat disc.

// Same layout as the other lit shaders, so DirectionalLight::upload fills it in
cbuffer lightBuffer
{
	float3 sunDirection;
	float specularStrength;
	float3 sunColour;
	float shininess;
	float3 ambientColour;
	float3 cameraPosition;
	float3 objectColour;
	float2 uvScale;          // Not used here
};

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
	float3 L = normalize(-sunDirection);
	float3 V = normalize(cameraPosition - input.WorldPos);
	float3 H = normalize(L + V);

	// 1. Self-lit: 75% of the colour always shows, the sun only adds the last 25%
	float diffuse = max(dot(N, L), 0.0);
	float3 colour = objectColour * (0.75 + 0.25 * diffuse);

	// 2. Rim: 0 where the surface faces the camera, 1 at the very edge. The power keeps it a thin band.
	float rim = 1.0 - max(dot(N, V), 0.0);
	rim = pow(rim, 3.0);
	colour += float3(1.0, 1.0, 1.0) * rim * 0.8;

	// 3. Highlight
	float specular = pow(max(dot(N, H), 0.0), shininess) * specularStrength;
	colour += sunColour * specular;

	return float4(colour, 1.0);
}
