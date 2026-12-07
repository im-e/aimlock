#include "Game/Game.h"
#include "Maths/Vec3.h"
#include <cstdlib>
#include <ctime>

void Game::init()
{
	window.create(WIDTH, HEIGHT, "aimlock", 0, 0, true);
	core.init(window.hwnd, WIDTH, HEIGHT);

	// Load the meshes once
	cube.init(&core, &psos, &shaders);
	trex.init(&core, &psos, &shaders, "resources/models/TRex.gem");
	trexInstance.init(&trex.animation);

	projection = Matrix::perspective(0.1f, 1000.0f, (float)WIDTH / (float)HEIGHT, 60.0f);

	// Seed the random numbers used to pick points in spawn zones
	srand((unsigned int)time(nullptr));

	// Load every arena now. One level per scenario.
	std::string levelFiles[3] = {
		"resources/levels/controlsphere.aimlvl",
		"resources/levels/voxtargetswitch.aimlvl",
		"resources/levels/bounce180.aimlvl"
	};
	for (int i = 0; i < 3; i++)
	{
		Level level;
		if (level.load(&core, &psos, &shaders, &textures, &cube.mesh, levelFiles[i]))
		{
			levels.push_back(level);
		}
	}
	startLevel(0);

	// Hide the cursor and put it in the middle of the screen so mouse look starts cleanly
	window.lockMouse();

	timer.dt(); // Discard the time spent loading so the first frame's dt is small
}

void Game::run()
{
	while (running)
	{
		core.beginFrame();
		window.processMessages();

		update(timer.dt());
		if (!running)
		{
			break;
		}

		render();
		core.finishFrame();
	}
}

void Game::shutdown()
{
	core.flushGraphicsQueue();
}

void Game::update(float dt)
{
	if (window.keys[VK_ESCAPE])
	{
		running = false;
		return;
	}

	// Mouse look
	int mouseDeltaX = 0;
	int mouseDeltaY = 0;
	window.getMouseDelta(mouseDeltaX, mouseDeltaY);
	camera.update(mouseDeltaX, mouseDeltaY);

	// Number keys switch arena
	for (int i = 0; i < levels.size() && i < 9; i++)
	{
		if (window.keys['1' + i] && currentLevel != i)
		{
			startLevel(i);
		}
	}

	// F1 toggles the spawn zone boxes. Only toggle when the key goes down, not every frame it is held.
	if (window.keys[VK_F1] && !f1WasDown)
	{
		showSpawnZones = !showSpawnZones;
	}
	f1WasDown = window.keys[VK_F1];

	viewProjection = projection.mul(camera.getViewMatrix());

	// Update bones for animation. Names are case sensitive: TRex.gem has
	// attack, death, Idle, idle2, roar, Run and walk
	trexInstance.update("Run", dt);
}

void Game::render()
{
	core.beginRenderPass();

	if (levels.size() == 0)
	{
		return; // No level loaded, nothing to draw
	}
	Level& level = levels[currentLevel];

	for (int i = 0; i < level.objects.size(); i++)
	{
		level.objects[i].draw(&core, &psos, &shaders, &textures, viewProjection, level.sun, camera.position);
	}

	// Debug view of the spawn zones: a pink box filling each zone
	if (showSpawnZones)
	{
		for (int i = 0; i < level.spawnZones.size(); i++)
		{
			GameObject box;
			box.init("Spawn zone", &cube.mesh, "Lit");
			box.position = level.spawnZones[i].centre;
			box.scale = level.spawnZones[i].halfSize;
			box.colour = Vec3(1.0f, 0.2f, 0.8f);
			box.draw(&core, &psos, &shaders, &textures, viewProjection, level.sun, camera.position);
		}
	}

	// Upload bones and draw. The model is in centimetres so scale it down, then place it in front of the camera.
	Matrix w = Matrix::translation(Vec3(0.0f, 0.0f, 10.0f)) * Matrix::scaling(Vec3(0.01f, 0.01f, 0.01f));
	trex.draw(&core, &psos, &shaders, &trexInstance, viewProjection, w, level.sun, camera.position);
}

void Game::startLevel(int index)
{
	if (index < 0 || index >= levels.size())
	{
		return;
	}
	currentLevel = index;

	// Put the player at the level's spawn point, looking the way the level says
	camera.position = levels[index].playerSpawn;
	camera.yaw = levels[index].playerYaw * (float)M_PI / 180.0f;
	camera.pitch = 0.0f;
}
