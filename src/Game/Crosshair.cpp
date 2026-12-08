#include "Game/Crosshair.h"
#include <vector>
#include <fstream>

void Crosshair::init(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
	std::string filename, int screenWidth, int screenHeight)
{
	// Check the image is there, otherwise there is nothing to draw
	std::ifstream file(filename);
	if (!file.is_open())
	{
		OutputDebugStringA(("Crosshair image not found: " + filename + "\n").c_str());
		return;
	}
	file.close();

	textureFilename = filename;
	textures->load(core, textureFilename);
	Texture* texture = textures->get(textureFilename);

	// Work out where the image goes in pixels. Integer maths keeps the corners on whole pixels,
	// so each image pixel lands exactly on one screen pixel and it stays sharp.
	int left = screenWidth / 2 - texture->width / 2;
	int top = screenHeight / 2 - texture->height / 2;
	int right = left + texture->width;
	int bottom = top + texture->height;

	// Turn pixels into screen space: x goes from -1 (left) to 1 (right), y from 1 (top) to -1 (bottom)
	float x0 = (float)left / (float)screenWidth * 2.0f - 1.0f;
	float x1 = (float)right / (float)screenWidth * 2.0f - 1.0f;
	float y0 = 1.0f - (float)top / (float)screenHeight * 2.0f;
	float y1 = 1.0f - (float)bottom / (float)screenHeight * 2.0f;

	// Two triangles make the square. The normal isn't used by the crosshair shader.
	Vec3 normal(0.0f, 0.0f, -1.0f);
	std::vector<STATIC_VERTEX> vertices;
	vertices.push_back(addVertex(Vec3(x0, y0, 0.0f), normal, 0.0f, 0.0f)); // Top left
	vertices.push_back(addVertex(Vec3(x1, y0, 0.0f), normal, 1.0f, 0.0f)); // Top right
	vertices.push_back(addVertex(Vec3(x0, y1, 0.0f), normal, 0.0f, 1.0f)); // Bottom left
	vertices.push_back(addVertex(Vec3(x1, y1, 0.0f), normal, 1.0f, 1.0f)); // Bottom right
	std::vector<unsigned int> indices;
	indices.push_back(0); indices.push_back(1); indices.push_back(2);
	indices.push_back(1); indices.push_back(3); indices.push_back(2);
	mesh.init(core, vertices, indices);

	// Its own shaders, and a PSO with alpha blending on and the depth test off so it is always on top
	shaders->load(core, "Crosshair", "resources/shaders/CrosshairVS.hlsl", "resources/shaders/CrosshairPS.hlsl");
	psos->createPSO(core, "Crosshair", shaders->find("Crosshair")->vertexShader,
		shaders->find("Crosshair")->pixelShader, mesh.inputLayoutDesc, true, false);

	loaded = true;
}

void Crosshair::draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures)
{
	if (!loaded)
	{
		return;
	}

	shaders->apply(core, "Crosshair");
	psos->bind(core, "Crosshair");
	shaders->updateTexturePS(core, "Crosshair", "tex", textures->find(textureFilename));
	mesh.draw(core);
}
