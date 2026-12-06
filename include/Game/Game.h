#pragma once
#include <string>
#include "Platform/Window.h"
#include "Core/Core.h"
#include "Core/Timer.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Texture.h"
#include "Geometry/Plane.h"
#include "Geometry/Cube.h"
#include "Geometry/Sphere.h"
#include "Geometry/StaticMesh.h"
#include "Maths/Matrix.h"

// Owns the window, the renderer and the scene, and runs the frame loop:
// processMessages -> update(dt) -> render, until the player quits.
class Game
{
public:
	static constexpr int WIDTH = 1024;
	static constexpr int HEIGHT = 1024;

	void init();
	void run();
	void shutdown();

private:
	void update(float dt);
	void render();

	// Sets the per-object constants of the static model vertex shader before a draw.
	void setObjectConstants(const std::string& shaderName, const Matrix& world);

	// Platform and renderer. Members are destroyed in reverse order, so these come first.
	Window window;
	Core core;
	PSOManager psos;
	ShaderManager shaders;
	TextureManager textures;
	Timer timer;

	// Camera
	Matrix projection;
	Matrix viewProjection;
	float time = 0.0f;

	// Test scene
	Plane plane;
	Cube cube;
	Sphere sphere;
	StaticMesh tree;
	Matrix planeWorld;
	Matrix cubeWorlds[2];
	Matrix sphereWorld;
	Matrix treeWorld;

	bool running = true;
};
