// Vertex shader for the skybox.
// The sphere is centred on the camera, so a vertex's position on the sphere (before it is moved)
// is also the direction from the camera to that bit of sky. Pass it on so the pixel shader can use it.
cbuffer skyVSBuffer
{
	float4x4 W;
	float4x4 VP;
};

struct VS_INPUT
{
	float4 Pos : POSITION;
	float3 Normal : NORMAL;
	float4 Tangent : TANGENT;
	float2 TexCoords : TEXCOORD;
};

struct PS_INPUT
{
	float4 Pos : SV_POSITION;
	float3 Direction : DIRECTION;
};

PS_INPUT VS(VS_INPUT input)
{
	PS_INPUT output;
	float4 worldPos = mul(input.Pos, W);
	output.Pos = mul(worldPos, VP);
	output.Direction = input.Pos.xyz;
	return output;
}
