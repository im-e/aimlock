#pragma once
#include <string>
#include "Graphics/ShaderManager.h"
#include "Maths/Vec3.h"
#include "Maths/Matrix.h"

// A directional light (the sun). It lights everything from the same direction,
// as if it is very far away, so it has no position.
// The values are sent to the "lightBuffer" constant buffer in Lighting.hlsli (used by all the lit shaders).
class DirectionalLight
{
public:
	Vec3 direction = Vec3(-0.4f, -1.0f, 0.3f).normalize(); // Direction the light travels in
	Vec3 colour = Vec3(1.0f, 0.95f, 0.85f);                  // Slightly warm sunlight
	Vec3 ambient = Vec3(0.25f, 0.27f, 0.32f);                // Slightly blue sky light for the shadowed sides

	// Shadow mapping: turns a world position into the sun's view (shadow map) space.
	// The Game works this out each frame with ShadowMap::lookAtArena, before anything is drawn.
	Matrix shadowViewProjection;

	// The level's distance fog. It is kept with the sun because every lit shader gets the sun and the fog
	// in the same "lightBuffer" (see Lighting.hlsli). The colour is the hazy orange-pink of the sunset sky
	// at the horizon, so the far meadow fades into the sky. Distances are metres from the camera.
	Vec3 fogColour = Vec3(0.62f, 0.24f, 0.17f);
	float fogStart = 25.0f;
	float fogEnd = 170.0f;

	// Writes the sun into the light constant buffer of the given shader.
	// This has to be done before every draw, because each draw gets a fresh slot in the constant buffer.
	void upload(ShaderManager* shaders, std::string shaderName, Vec3& cameraPosition)
	{
		shaders->updateConstantPS(shaderName, "lightBuffer", "sunDirection", &direction);
		shaders->updateConstantPS(shaderName, "lightBuffer", "sunColour", &colour);
		shaders->updateConstantPS(shaderName, "lightBuffer", "ambientColour", &ambient);
		shaders->updateConstantPS(shaderName, "lightBuffer", "cameraPosition", &cameraPosition);
		shaders->updateConstantPS(shaderName, "lightBuffer", "shadowViewProjection", &shadowViewProjection);
		shaders->updateConstantPS(shaderName, "lightBuffer", "fogColour", &fogColour);
		shaders->updateConstantPS(shaderName, "lightBuffer", "fogStart", &fogStart);
		shaders->updateConstantPS(shaderName, "lightBuffer", "fogEnd", &fogEnd);
	}
};
