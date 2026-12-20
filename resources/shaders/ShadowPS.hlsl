// Pixel shader for the shadow pass (see ShadowMap.h).
// The shadow map only needs depth, which the GPU writes by itself, so there is no colour to return.
struct PS_INPUT
{
	float4 Pos : SV_POSITION;
};

void PS(PS_INPUT input)
{
}
