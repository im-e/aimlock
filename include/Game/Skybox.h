#pragma once
#include <string>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Texture.h"
#include "Graphics/Light.h"
#include "Maths/Vec3.h"
#include "Maths/Matrix.h"

// The sky around the arena.
// A sphere is drawn around the camera, and each pixel looks up the sky image in the direction
// it is in from the camera. The image is a panorama (equirectangular): left to right goes all the way
// around (360 degrees) and top to bottom goes from straight up to straight down (180 degrees).
// The sky is drawn first with the depth test off, so everything else in the level is drawn over it,
// and because it moves with the camera it always looks infinitely far away.
class Skybox
{
public:
	std::string textureFilename;

	// sphereMesh is the shared sphere (radius 1). Any size works because the sky doesn't use the depth buffer.
	void init(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
		Mesh* sphereMesh, std::string filename);

	// Turns the sky so the sun in the image is on the same side as the level's sun
	void lineUpWithSun(DirectionalLight& sun);

	// fogColour is the level's fog colour: the sky fades into it at the horizon (distance haze)
	void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
		Matrix& viewProjection, Vec3& cameraPosition, Vec3& fogColour);

private:
	Mesh* mesh = nullptr;
	bool loaded = false;

	// How far to turn the image around, as a fraction of a full turn (0 to 1)
	float rotation = 0.0f;
};
