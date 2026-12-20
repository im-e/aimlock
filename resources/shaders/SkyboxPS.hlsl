// Pixel shader for the skybox.
// Turns the direction from the camera into a spot on the panorama sky image:
//   u (across) comes from the angle around the arena,
//   v (down) comes from how far up or down the direction points.
Texture2D tex : register(t0);
SamplerState samplerLinear : register(s0);

cbuffer skyPSBuffer
{
	float rotation;   // Turns the sky around, as a fraction of a full turn
	float3 fogColour; // The level's fog colour, so the bottom of the sky matches the fogged meadow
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

	// SampleLevel 0 always reads the full size image instead of letting the GPU pick a mip level.
	// Where u jumps from 1 back to 0 (the seam at the back of the panorama) the GPU would think the
	// texture is shrunk hugely, pick the tiniest mip level, and draw a thin line down the sky.
	float3 colour = tex.SampleLevel(samplerLinear, float2(u, v), 0).rgb;

	// Same as the crosshair: the image is sRGB and the screen buffer turns linear colours into sRGB,
	// so make it linear first to show the sky with its real colours
	colour = pow(colour, 2.2);

	// Distance haze: the far edge of the meadow is fully fogged, so fade the sky into the same fog colour
	// at the horizon. haze is 1 at and below the horizon (dir.y <= 0) and 0 from about 8 degrees up.
	float haze = 1.0 - saturate(dir.y / 0.14);
	haze = haze * haze; // Thins out quickly above the horizon, so the clouds stay clear
	colour = lerp(colour, fogColour, haze);
	return float4(colour, 1.0);
}
