#pragma once
#include <vector>
#include "Platform/Window.h"
#include "Core/Core.h"
#include "Core/Timer.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Texture.h"
#include "Geometry/Cube.h"
#include "Maths/Matrix.h"
#include "Game/GameObject.h"
#include "Game/FPSCamera.h"

// Owns the window, the renderer and the scene, and runs the frame loop:
// processMessages -> update(dt) -> render, until the player quits.
class Game
{
public:
	// 16:9 render resolution. The window covers the whole screen and the image is stretched to fit it.
	static constexpr int WIDTH = 1920;
	static constexpr int HEIGHT = 1080;

	void init();
	void run();
	void shutdown();

private:
	void update(float dt);
	void render();

	// Platform and renderer. Members are destroyed in reverse order, so these come first.
	Window window;
	Core core;
	PSOManager psos;
	ShaderManager shaders;
	TextureManager textures;
	Timer timer;

	// Camera
	FPSCamera camera;
	Matrix projection;
	Matrix viewProjection;

	// Meshes that game objects can use (loaded once, shared by many objects)
	Cube cube;

	// Everything in the scene
	std::vector<GameObject> gameObjects;

	bool running = true;
};
