#pragma once
#include <string>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Texture.h"

// A crosshair image (a PNG with see-through parts) drawn flat in the middle of the screen, on top of everything.
// It is drawn at its real size, one image pixel to one screen pixel, like crosshairs in other aim trainers.
class Crosshair
{
public:
	std::string textureFilename;

	// Loads the image and builds a square the same size as it, in the middle of a screenWidth x screenHeight screen
	void init(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
		std::string filename, int screenWidth, int screenHeight);

	void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures);

private:
	Mesh mesh;
	bool loaded = false;
};
