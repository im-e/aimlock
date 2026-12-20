#include "Game/GrassField.h"
#include <fstream>
#include <cstdlib>
#include <cmath>

// A random number between min and max
static float randomBetween(float min, float max)
{
	return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

void GrassField::buildClumpMesh(Core* core)
{
	std::vector<STATIC_VERTEX> vertices;
	std::vector<unsigned int> indices;

	// Every vertex gets an upward normal, not the quad's real facing direction.
	// The blades are then lit like the ground, instead of each quad going light or dark as it turns.
	Vec3 up = Vec3(0.0f, 1.0f, 0.0f);

	// Three quads, turned 0, 60 and 120 degrees around the Y axis
	for (int i = 0; i < 3; i++)
	{
		float angle = i * 60.0f * (float)M_PI / 180.0f;
		float x = cosf(angle) * 0.5f; // Half the width along the quad's direction
		float z = sinf(angle) * 0.5f;

		// Texture V is 0 at the top of the picture (the tips) and 1 at the bottom (the roots)
		int first = (int)vertices.size();
		vertices.push_back(addVertex(Vec3(-x, 0.0f, -z), up, 0.0f, 1.0f)); // Bottom left
		vertices.push_back(addVertex(Vec3(x, 0.0f, z), up, 1.0f, 1.0f));   // Bottom right
		vertices.push_back(addVertex(Vec3(x, 1.0f, z), up, 1.0f, 0.0f));   // Top right
		vertices.push_back(addVertex(Vec3(-x, 1.0f, -z), up, 0.0f, 0.0f)); // Top left

		// Two triangles. The PSO doesn't cull back faces, so the quad is seen from both sides.
		indices.push_back(first + 0); indices.push_back(first + 1); indices.push_back(first + 2);
		indices.push_back(first + 0); indices.push_back(first + 2); indices.push_back(first + 3);
	}

	clumpMesh.init(core, vertices, indices);
}

void GrassField::init(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
	std::string textureFilename, int count, float minX, float maxX, float minZ, float maxZ,
	float minHeight, float maxHeight)
{
	if (count <= 0)
	{
		return;
	}

	// The texture loader crashes on a missing file, so check first
	std::ifstream file(textureFilename);
	if (!file.is_open())
	{
		OutputDebugStringA(("Grass: could not find texture " + textureFilename + "\n").c_str());
		return;
	}
	file.close();

	texture = textureFilename;
	textures->load(core, texture);

	buildClumpMesh(core);

	// The grass shaders use the instanced input layout (vertex + one world matrix per instance)
	shaders->load(core, "Grass", "resources/shaders/GrassVS.hlsl", "resources/shaders/GrassPS.hlsl");
	psos->createPSO(core, "Grass", shaders->find("Grass")->vertexShader,
		shaders->find("Grass")->pixelShader, InstanceBuffer::getLayout());

	// Scatter the clumps. Each one gets a random spot, a random turn and a random size,
	// so the copies don't look like the same mesh over and over.
	float degToRad = (float)M_PI / 180.0f;
	for (int i = 0; i < count; i++)
	{
		Vec3 position = Vec3(randomBetween(minX, maxX), 0.0f, randomBetween(minZ, maxZ));
		float turn = randomBetween(0.0f, 360.0f) * degToRad;
		float height = randomBetween(minHeight, maxHeight);
		float width = height * randomBetween(0.9f, 1.4f);

		Matrix world = Matrix::translation(position)
			.mul(Matrix::rotateY(turn))
			.mul(Matrix::scaling(Vec3(width, height, width)));
		worldMatrices.push_back(world);
	}

	instances.init(core, count);
	loaded = true;

	OutputDebugStringA(("Grass: planted " + std::to_string(count) + " clumps\n").c_str());
}

void GrassField::draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
	Matrix& viewProjection, DirectionalLight& sun, Vec3& cameraPosition, float time)
{
	if (!loaded)
	{
		return;
	}

	// Copy the world matrices into this frame's half of the instance buffer
	instances.update(core, worldMatrices);

	// Vertex shader: camera and wind
	shaders->updateConstantVS("Grass", "grassBuffer", "VP", &viewProjection);
	shaders->updateConstantVS("Grass", "grassBuffer", "time", &time);
	shaders->updateConstantVS("Grass", "grassBuffer", "windStrength", &windStrength);
	shaders->updateConstantVS("Grass", "grassBuffer", "windDirection", windDirection);

	// Pixel shader: the sun, and a white tint so the texture keeps its own colours
	Vec3 white = Vec3(1.0f, 1.0f, 1.0f);
	sun.upload(shaders, "Grass", cameraPosition);
	shaders->updateConstantPS("Grass", "lightBuffer", "objectColour", &white);

	shaders->apply(core, "Grass");
	psos->bind(core, "Grass");
	shaders->updateTexturePS(core, "Grass", "tex", textures->find(texture));

	// Every clump in one draw call
	instances.draw(core, &clumpMesh);
}
