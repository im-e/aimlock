// Pixel shader for lit meshes with a flat colour (no texture).
// Lighting is Blinn-Phong with one directional light (the sun).

// Light constant buffer. The C++ side fills it in by variable name,
// so the names here must match the ones used in Light.h and GameObject.cpp.
cbuffer lightBuffer
{
	float3 sunDirection;     // Direction the sunlight travels in (from the sun towards the ground)
	float specularStrength;  // How strong the shiny highlight is (0 = matte)
	float3 sunColour;
	float shininess;         // Higher = smaller, sharper highlight
	float3 ambientColour;    // Light that reaches everything, so shadowed sides are not black
	float3 cameraPosition;
	float3 objectColour;
	float2 uvScale;          // Not used here, kept so both lit pixel shaders share one buffer layout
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

	float3 colour = objectColour * (ambientColour + sunColour * diffuse) + sunColour * specular;
	return float4(colour, 1.0);
}
