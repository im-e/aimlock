#pragma once
#include <vector>
#include "Platform/Window.h"
#include "Core/Core.h"
#include "Core/Timer.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Texture.h"
#include "Geometry/Cube.h"
#include "Geometry/AnimatedModel.h"
#include "Graphics/Animation.h"
#include "Maths/Matrix.h"
#include "Game/GameObject.h"
#include "Game/FPSCamera.h"
#include "Game/Level.h"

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

	// Switches to one of the loaded levels and puts the player at its spawn point
	void startLevel(int index);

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

	// Animated T-Rex from the Animation lecture: the model holds the shared animation data,
	// the instance holds this T-Rex's own playback time and bone matrices
	AnimatedModel trex;
	AnimationInstance trexInstance;

	// The arenas, all loaded at start up (loading uploads to the GPU, which can't happen in the middle of a frame).
	// Keys 1, 2 and 3 switch between them.
	std::vector<Level> levels;
	int currentLevel = 0;

	// F1 shows the spawn zones as coloured boxes, to check where targets will appear
	bool showSpawnZones = false;
	bool f1WasDown = false;

	bool running = true;
};
