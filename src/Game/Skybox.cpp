#include "Game/Skybox.h"
#include <fstream>

// Where the sun is across sky_06_2k.png, as a fraction of the image width (it is at about pixel 1215 of 2048)
const float SUN_IN_IMAGE = 0.593f;

void Skybox::init(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
	Mesh* sphereMesh, std::string filename)
{
	// Check the image is there, the texture loader crashes on a missing file
	std::ifstream file(filename);
	if (!file.is_open())
	{
		OutputDebugStringA(("Skybox image not found: " + filename + "\n").c_str());
		return;
	}
	file.close();

	textureFilename = filename;
	textures->load(core, textureFilename);
	mesh = sphereMesh;

	// Its own shaders. The PSO has the depth test off so the sky is always behind everything drawn after it.
	shaders->load(core, "Skybox", "resources/shaders/SkyboxVS.hlsl", "resources/shaders/SkyboxPS.hlsl");
	psos->createPSO(core, "Skybox", shaders->find("Skybox")->vertexShader,
		shaders->find("Skybox")->pixelShader, mesh->inputLayoutDesc, false, false);

	loaded = true;
}

void Skybox::lineUpWithSun(DirectionalLight& sun)
{
	// sun.direction is the way the light travels, so the sun itself is the other way
	Vec3 toSun = Vec3(-sun.direction.x, -sun.direction.y, -sun.direction.z);

	// The sun's angle around the arena, measured from +Z towards +X (the same way the shader measures it)
	float sunAngle = atan2f(toSun.x, toSun.z);

	// The shader works out u = angle / 2pi + 0.5 + rotation.
	// We want u to be SUN_IN_IMAGE when the angle is sunAngle, so solve for rotation.
	rotation = SUN_IN_IMAGE - 0.5f - sunAngle / (2.0f * (float)M_PI);
}

void Skybox::draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
	Matrix& viewProjection, Vec3& cameraPosition, Vec3& fogColour)
{
	if (!loaded)
	{
		return;
	}

	// Keep the sphere centred on the camera, so the player can never get closer to the sky
	Matrix world = Matrix::translation(cameraPosition);
	shaders->updateConstantVS("Skybox", "skyVSBuffer", "W", &world);
	shaders->updateConstantVS("Skybox", "skyVSBuffer", "VP", &viewProjection);
	shaders->updateConstantPS("Skybox", "skyPSBuffer", "rotation", &rotation);
	shaders->updateConstantPS("Skybox", "skyPSBuffer", "fogColour", &fogColour);

	shaders->apply(core, "Skybox");
	psos->bind(core, "Skybox");
	shaders->updateTexturePS(core, "Skybox", "tex", textures->find(textureFilename));
	mesh->draw(core);
}
