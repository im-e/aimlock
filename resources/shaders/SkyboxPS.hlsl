// Pixel shader for the skybox.
// Turns the direction from the camera into a spot on the panorama sky image:
//   u (across) comes from the angle around the arena,
//   v (down) comes from how far up or down the direction points.
Texture2D tex : register(t0);
SamplerState samplerLinear : register(s0);

cbuffer skyPSBuffer
{
	float rotation; // Turns the sky around, as a fraction of a full turn
};

struct PS_INPUT
{
	float4 Pos : SV_POSITION;
	float3 Direction : DIRECTION;
};

static const float PI = 3.14159265;

float4 PS(PS_INPUT input) : SV_Target0
{
	float3 dir = normalize(input.Direction);

	// Angle around the arena, from +Z towards +X, between -PI and PI. Turn it into 0 to 1 across the image.
	float u = atan2(dir.x, dir.z) / (2.0 * PI) + 0.5 + rotation;

	// Straight up (y = 1) is the top of the image (v = 0), straight down is the bottom (v = 1)
	float v = acos(dir.y) / PI;

	float3 colour = tex.Sample(samplerLinear, float2(u, v)).rgb;

	// Same as the crosshair: the image is sRGB and the screen buffer turns linear colours into sRGB,
	// so make it linear first to show the sky with its real colours
	colour = pow(colour, 2.2);
	return float4(colour, 1.0);
}
