// Shared lighting code for the lit pixel shaders (LitPS, LitTexturedPS, LitNormalMapPS and GrassPS).
// Each of them starts with #include "Lighting.hlsli", so the buffer layout, the shadow lookup and the
// fog are written once here instead of being copied into every shader.

// Light constant buffer. The C++ side fills it in by variable name (DirectionalLight::upload in Light.h
// and GameObject::draw), so the names here must match the ones used there.
cbuffer lightBuffer
{
	float3 sunDirection;     // Direction the sunlight travels in (from the sun towards the ground)
	float specularStrength;  // How strong the shiny highlight is (0 = matte)
	float3 sunColour;
	float shininess;         // Higher = smaller, sharper highlight
	float3 ambientColour;    // Light that reaches everything, so shadowed sides are not black
	float3 cameraPosition;
	float3 objectColour;
	float2 uvScale;          // How many times the texture repeats across a face (not used by LitPS)

	// SHADOW MAPPING: turns a world position into a position in the sun's shadow map (see ShadowMap.h)
	float4x4 shadowViewProjection;

	// DISTANCE FOG: colour of the haze, and the distances (metres from the camera) where it starts and is full
	float3 fogColour;
	float fogStart;
	float fogEnd;
};

// The shadow map: how far the sun can see in each direction (depth from the sun). It has its own
// descriptor table (root parameter 3, register t8, see Core.cpp) so it doesn't have to sit next to
// the object's own textures in the heap.
Texture2D shadowMap : register(t8);

// Comparison sampler (s1 in Core.cpp): instead of returning the depth, it compares the depth we pass in
// with the depth stored in the map and returns 1 (lit) or 0 (in shadow). With linear filtering it does this
// for the 4 nearest texels and blends the answers, which softens the jagged edges a little.
SamplerComparisonState shadowSampler : register(s1);

// SHADOW MAPPING: how much sunlight reaches this point, from 0 (fully in shadow) to 1 (fully lit).
// normal is the surface's normal (the vertex normal, not a normal map's).
float getSunlight(float3 worldPos, float3 normal)
{
	// Move the point a few centimetres off the surface before looking it up. Without this, a surface can
	// shadow itself in a stripy pattern ("shadow acne"), because the shadow map's texels are bigger than
	// a screen pixel and the depth stored for a texel is a bit nearer or further than this exact point.
	float3 offsetPosition = worldPos + normalize(normal) * 0.04;

	// Where the point is as the sun sees it. The sun's projection is orthographic, so w is 1.
	float4 lightPosition = mul(float4(offsetPosition, 1.0), shadowViewProjection);
	float3 ndc = lightPosition.xyz / lightPosition.w;

	// Screen space (-1 to 1, y up) to texture space (0 to 1, v down)
	float2 uv = float2(ndc.x * 0.5 + 0.5, -ndc.y * 0.5 + 0.5);

	// A tiny bias as well, for the same reason as the offset above
	float depth = ndc.z - 0.0002;

	// Outside the area the shadow map covers: nothing there casts a shadow
	if (uv.x < 0.0 || uv.x > 1.0 || uv.y < 0.0 || uv.y > 1.0 || depth > 1.0)
	{
		return 1.0;
	}

	// PCF (percentage closer filtering): test a 3 x 3 block of texels around the point and average them,
	// so the edge of a shadow fades over a few texels instead of being a hard staircase
	uint mapWidth;
	uint mapHeight;
	shadowMap.GetDimensions(mapWidth, mapHeight);
	float2 texel = float2(1.0 / mapWidth, 1.0 / mapHeight);

	float lit = 0.0;
	for (int y = -1; y <= 1; y++)
	{
		for (int x = -1; x <= 1; x++)
		{
			lit += shadowMap.SampleCmpLevelZero(shadowSampler, uv + float2(x, y) * texel, depth);
		}
	}
	return lit / 9.0;
}

// DISTANCE FOG: blends a colour towards the fog colour the further the point is from the camera.
// Linear fog: nothing before fogStart, all fog after fogEnd, and a straight line in between.
// This hides the far edge of the meadow and makes the distance feel hazy, like real air.
float3 applyFog(float3 colour, float3 worldPos)
{
	float distance = length(worldPos - cameraPosition);
	float fog = saturate((distance - fogStart) / max(fogEnd - fogStart, 0.001));
	return lerp(colour, fogColour, fog);
}
