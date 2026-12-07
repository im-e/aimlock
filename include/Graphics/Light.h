#pragma once
#include <string>
#include "Graphics/ShaderManager.h"
#include "Maths/Vec3.h"

// A directional light (the sun). It lights everything from the same direction,
// as if it is very far away, so it has no position.
// The values are sent to the "lightBuffer" constant buffer in LitPS.hlsl / LitTexturedPS.hlsl.
class DirectionalLight
{
public:
	Vec3 direction = Vec3(-0.4f, -1.0f, 0.3f).normalize(); // Direction the light travels in
	Vec3 colour = Vec3(1.0f, 0.95f, 0.85f);                  // Slightly warm sunlight
	Vec3 ambient = Vec3(0.25f, 0.27f, 0.32f);                // Slightly blue sky light for the shadowed sides

	// Writes the sun into the light constant buffer of the given shader.
	// This has to be done before every draw, because each draw gets a fresh slot in the constant buffer.
	void upload(ShaderManager* shaders, std::string shaderName, Vec3& cameraPosition)
	{
		shaders->updateConstantPS(shaderName, "lightBuffer", "sunDirection", &direction);
		shaders->updateConstantPS(shaderName, "lightBuffer", "sunColour", &colour);
		shaders->updateConstantPS(shaderName, "lightBuffer", "ambientColour", &ambient);
		shaders->updateConstantPS(shaderName, "lightBuffer", "cameraPosition", &cameraPosition);
	}
};
