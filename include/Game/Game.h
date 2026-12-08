#pragma once
#include <vector>
#include "Platform/Window.h"
#include "Core/Core.h"
#include "Core/Timer.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Texture.h"
#include "Geometry/Cube.h"
#include "Geometry/Sphere.h"
#include "Maths/Matrix.h"
#include "Game/GameObject.h"
#include "Game/FPSCamera.h"
#include "Game/Level.h"
#include "Game/Targets.h"
#include "Game/Settings.h"
#include "Game/Crosshair.h"
#include "Game/Skybox.h"
#include "Game/Hud.h"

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

	// Switches to one of the loaded levels, puts the player at its spawn point and spawns its targets
	void startLevel(int index);

	// Reads settings.txt and applies the sensitivity and field of view
	void loadSettings();

	// Puts the timer, the live accuracy and (at the end of a round) the results on the HUD
	void addHudText();

	// Platform and renderer. Members are destroyed in reverse order, so these come first.
	Window window;
	Core core;
	PSOManager psos;
	ShaderManager shaders;
	TextureManager textures;
	Timer timer;

	// The player's settings (sensitivity, field of view, crosshair). F5 reloads them.
	Settings settings;
	bool f5WasDown = false;

	// Camera
	FPSCamera camera;
	Matrix projection;
	Matrix viewProjection;

	Crosshair crosshair;

	// The sky, drawn behind everything. The arenas have open roofs so it can be seen.
	Skybox skybox;

	// Meshes that game objects can use (loaded once, shared by many objects)
	Cube cube;
	Sphere sphere;

	// The arenas, all loaded at start up (loading uploads to the GPU, which can't happen in the middle of a frame).
	// Keys 1, 2 and 3 switch between them.
	std::vector<Level> levels;
	int currentLevel = 0;

	// The targets in the current level. Left click shoots.
	TargetManager targets;
	bool mouseWasDown = false;

	// Every scenario is a 60 second round, after a 3 second countdown.
	// When the clock runs out the targets stop and the results are shown. R plays again.
	static constexpr float ROUND_LENGTH = 60.0f;
	static constexpr float COUNTDOWN_LENGTH = 3.0f;
	float timeLeft = ROUND_LENGTH;
	float countdownLeft = COUNTDOWN_LENGTH;
	bool roundStarted = false; // False during the countdown
	bool roundOver = false;
	bool rWasDown = false;

	// Text and panels drawn on top of the game (timer, countdown and results)
	Hud hud;

	// F1 shows the corners of the spawn field as pink posts, to check where targets will appear
	bool showSpawnField = false;
	bool f1WasDown = false;

	bool running = true;
};
