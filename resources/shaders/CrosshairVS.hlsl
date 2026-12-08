// Vertex shader for the crosshair.
// The quad's corners are already in screen space (-1 to 1), so they are passed straight through
// with no world or camera matrices. This keeps the crosshair stuck to the middle of the screen.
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
	float2 TexCoords : TEXCOORD;
};

PS_INPUT VS(VS_INPUT input)
{
	PS_INPUT output;
	output.Pos = float4(input.Pos.xy, 0.0, 1.0);
	output.TexCoords = input.TexCoords;
	return output;
}
