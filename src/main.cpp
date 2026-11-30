#include <Windows.h>
#include "Engine/Platform/Window.h"
#include "Engine/Graphics/Core.h"
#include "Engine/Graphics/Mesh.h"
#include "Engine/Graphics/Shader.h"
#include "Engine/Graphics/ShaderManager.h"
#include "Engine/Graphics/PSOManager.h"
#include "Engine/Graphics/Texture.h"
#include "Engine/Graphics/Material.h"
#include "Game/Game.h"
#include <vector>
#include <string>
#include <chrono>

//ask laptops with two gpus to use the dedicated one instead of the integrated one
extern "C" {
	__declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
	__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;
}

//the sun. one directional light shared by everything in the scene
struct Lighting
{
	Vec3 direction = Vec3(0.4f, -1.0f, 0.6f).normalize(); //pointing down and away from the player
	Vec3 colour = Vec3(1.0f, 0.95f, 0.85f);               //slightly warm
	float ambient = 0.25f;
	float specularStrength = 0.5f;
	float shininess = 32.0f;
};

//draws every object in the list with the default shader
static void drawScene(Core& core, PSOManager& psos, Shader& shader, const Lighting& light,
	const Camera& camera, const Matrix& projection, const std::vector<const GameObject*>& objects,
	const Material& defaultMaterial)
{
	psos.bind(&core, "Default"); //only swaps the pso, the root signature was set once in beginFrame

	//per frame values, the same for every object
	shader.updateConstantPS("lightDirection", &light.direction);
	shader.updateConstantPS("ambient", &light.ambient);
	shader.updateConstantPS("lightColour", &light.colour);
	shader.updateConstantPS("cameraPosition", &camera.position);
	shader.updateConstantPS("specularStrength", &light.specularStrength);
	shader.updateConstantPS("shininess", &light.shininess);

	Matrix viewProjection = projection * camera.getView();

	for (const GameObject* object : objects)
	{
		if (!object->mesh)
			continue;

		Matrix world = object->getWorld();
		Matrix wvp = viewProjection * world;
		Matrix normalMatrix = Matrix::normalMatrix(world); //done once per object here instead of per vertex in the shader
		shader.updateConstantVS("WVP", wvp.m);
		shader.updateConstantVS("World", world.m);
		shader.updateConstantVS("NormalMatrix", normalMatrix.m);
		shader.updateConstantVS("objectColour", &object->colour);
		shader.updateConstantVS("uvScale", object->uvScale);
		shader.apply(&core); //uploads into the next ring buffer slot, so each draw keeps its own copy

		//after the pso, before the draw. objects without one get plain white so their colour shows as it is
		const Material* material = object->material ? object->material : &defaultMaterial;
		material->bind(&core);

		object->mesh->draw(&core);
	}
}

int WINAPI WinMain(_In_ HINSTANCE hInstance, _In_opt_ HINSTANCE hPrevInstance, _In_ LPSTR lpCmdLine, _In_ int nCmdShow)
{
	Window win;
	win.create("Aimlock", 1920, 1080);

	Core core;
	core.init(win.hwnd, win.width, win.height);

	//compiled once (or loaded from the .cso cache), constant buffers come from reflection
	ShaderManager shaders;
	Shader* defaultShader = shaders.load(&core, "Default", L"resources/shaders/shader.hlsl");
	if (!defaultShader)
		return 1;

	PSOManager psos;
	//solid lit objects, the PSODesc defaults (back face culling, depth test + write, opaque) are what we want
	PSODesc defaultState;
	defaultState.setShader(*defaultShader);
	defaultState.inputLayout = Mesh::inputLayout();
	psos.createPSO(&core, "Default", defaultState);

	//Cube.gem has no uvs (all 0,0) and garbage tangents, so the box is built in code with the same size and origin
	Mesh cubeMesh, sphereMesh;
	cubeMesh.createBox(&core);
	sphereMesh.createSphere(&core, 16, 32);

	//1x1 defaults, so every material always has both slots filled:
	//white albedo (tint shows as it is) and a flat normal ((0,0,1) in tangent space, stored as 0.5,0.5,1)
	const unsigned char white[4] = { 255, 255, 255, 255 };
	const unsigned char flatNormal[4] = { 128, 128, 255, 255 };
	Texture whiteTexture, flatNormalTexture;
	whiteTexture.create(&core, white, 1, 1, TextureUsage::Colour);
	flatNormalTexture.create(&core, flatNormal, 1, 1, TextureUsage::Data);

	//floor tiles (ambientCG Tiles107). colour is sRGB, the normal map is data, and it's the DX one:
	//d3d's v runs down the image, so its green channel points the right way for our tangent space (the GL one is flipped)
	//if either fails to load it falls back to the defaults, so the floor still draws
	Texture tileAlbedo, tileNormal;
	if (!tileAlbedo.load(&core, "resources/textures/tiles/Tiles107_1K-PNG_Color.png", TextureUsage::Colour))
		tileAlbedo.create(&core, white, 1, 1, TextureUsage::Colour);
	if (!tileNormal.load(&core, "resources/textures/tiles/Tiles107_1K-PNG_NormalDX.png", TextureUsage::Data))
		tileNormal.create(&core, flatNormal, 1, 1, TextureUsage::Data);

	Material defaultMaterial, floorMaterial;
	defaultMaterial.init(&core, "Default", &whiteTexture, &flatNormalTexture);
	floorMaterial.init(&core, "Tiles", &tileAlbedo, &tileNormal);

	Game game;
	game.init(win, &cubeMesh, &sphereMesh, &floorMaterial);

	Lighting light;
	Color clearColour = { 0.1f, 0.1f, 0.12f, 1.0f };
	float aspect = (float)win.width / (float)win.height;

	std::vector<const GameObject*> drawList;
	std::string windowTitle;
	auto lastFrame = std::chrono::steady_clock::now();

	while (!win.shouldClose && !game.wantsToQuit())
	{
		win.processMessages();

		//delta time so timers and movement don't depend on the frame rate
		auto now = std::chrono::steady_clock::now();
		float dt = std::chrono::duration<float>(now - lastFrame).count();
		lastFrame = now;

		game.update(win, dt);

		//no ui yet, so the window title shows what's going on. only set it when it changes
		std::string status = game.getStatusText();
		if (status != windowTitle)
		{
			windowTitle = status;
			win.setTitle(windowTitle);
		}

		drawList.clear();
		game.getDrawList(drawList);

		core.beginFrame(clearColour);
		drawScene(core, psos, *defaultShader, light, game.getCamera(), game.getCamera().getProjection(aspect), drawList,
			defaultMaterial);
		core.finishFrame();
	}

	core.flushGraphicsQueue(); //wait for the gpu before freeing anything it could still be reading

	cubeMesh.release();
	sphereMesh.release();
	whiteTexture.release();
	flatNormalTexture.release();
	tileAlbedo.release();
	tileNormal.release();
	psos.release();
	shaders.release();
	core.release(); //last, since everything else was made from the device

	return 0;
}
