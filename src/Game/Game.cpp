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
	sphere.init(&core, &psos, &shaders, 16, 24, 1.0f); // Radius 1, targets scale it to their own size
	targets.init(&core, &psos, &shaders, &sphere.mesh);

	projection = Matrix::perspective(0.1f, 1000.0f, (float)WIDTH / (float)HEIGHT, 60.0f);

	// Seed the random numbers used to place and move targets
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

	// F1 toggles the spawn field markers. Only toggle when the key goes down, not every frame it is held.
	if (window.keys[VK_F1] && !f1WasDown)
	{
		showSpawnField = !showSpawnField;
	}
	f1WasDown = window.keys[VK_F1];

	viewProjection = projection.mul(camera.getViewMatrix());

	if (levels.size() == 0)
	{
		return;
	}

	targets.update(dt);

	// The player aims from the middle of the screen
	Ray aim(camera.position, camera.getForward());
	bool mouseDown = window.mouseButtons[0];

	if (targets.isClickingScenario())
	{
		// Clicking: one shot each time the button goes down, so holding it does not fire every frame
		if (mouseDown && !mouseWasDown)
		{
			targets.shoot(aim);
		}
	}
	else
	{
		// Tracking: hold the button and keep the crosshair on a target
		targets.track(aim, mouseDown, dt);
	}
	mouseWasDown = mouseDown;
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
	if (showSpawnField)
	{
		// A thin pink post at each corner of the spawn field (left/right edge, near/far distance)
		float edgeAngles[2] = { -level.spawnAngle / 2.0f, level.spawnAngle / 2.0f };
		float distances[2] = { level.spawnDistanceMin, level.spawnDistanceMax };
		float postHeight = level.spawnHeightMax / 2.0f;
		for (int a = 0; a < 2; a++)
		{
			for (int d = 0; d < 2; d++)
			{
				GameObject post;
				post.init("Spawn field post", &cube.mesh, "Lit");
				post.position = level.getFieldPoint(edgeAngles[a], distances[d], postHeight);
				post.scale = Vec3(0.05f, postHeight, 0.05f);
				post.colour = Vec3(1.0f, 0.2f, 0.8f);
				post.draw(&core, &psos, &shaders, &textures, viewProjection, level.sun, camera.position);
			}
		}
	}

	// All the targets in one instanced draw call
	targets.draw(&core, &psos, &shaders, viewProjection, level.sun, camera.position);

	// Crosshair: a tiny cube just in front of the camera, so the player can see where shots go
	GameObject crosshair;
	crosshair.init("Crosshair", &cube.mesh, "Lit");
	crosshair.position = camera.position + camera.getForward() * 0.5f;
	crosshair.scale = Vec3(0.0015f, 0.0015f, 0.0015f);
	crosshair.colour = Vec3(0.8f, 4.0f, 1.2f); // Over 1 so it stays bright green even on its shaded side
	crosshair.specularStrength = 0.0f;
	crosshair.draw(&core, &psos, &shaders, &textures, viewProjection, level.sun, camera.position);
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

	// New set of targets and a fresh score
	targets.reset(levels[index]);
}
