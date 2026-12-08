#include "Game/Game.h"
#include "Maths/Vec3.h"
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>

// Writes a number with one decimal place, e.g. 87.5
static std::string oneDecimal(float value)
{
	int tenths = (int)(value * 10.0f + 0.5f);
	return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
}

// Writes seconds as minutes:seconds, e.g. 0:45. Rounds up, so the clock shows 0:01 until it really ends.
static std::string clockTime(float seconds)
{
	int wholeSeconds = (int)ceilf(seconds);
	int minutes = wholeSeconds / 60;
	int secondsLeft = wholeSeconds % 60;
	std::string text = std::to_string(minutes) + ":";
	if (secondsLeft < 10)
	{
		text += "0";
	}
	text += std::to_string(secondsLeft);
	return text;
}

void Game::init()
{
	window.create(WIDTH, HEIGHT, "aimlock", 0, 0, true);
	core.init(window.hwnd, WIDTH, HEIGHT);

	// Load the meshes once
	cube.init(&core, &psos, &shaders);
	sphere.init(&core, &psos, &shaders, 16, 24, 1.0f); // Radius 1, targets scale it to their own size
	targets.init(&core, &psos, &shaders, &sphere.mesh);

	// Sensitivity and field of view come from the settings file
	loadSettings();

	// The crosshair image, drawn in the middle of the screen
	crosshair.init(&core, &psos, &shaders, &textures, settings.crosshair, WIDTH, HEIGHT);

	// Timer and results text
	hud.init(&core, &psos, &shaders, WIDTH, HEIGHT, "resources/fonts/static/SpaceGrotesk-Bold.ttf", "Space Grotesk");

	// The sky, a panorama image wrapped around the camera
	skybox.init(&core, &psos, &shaders, &textures, &sphere.mesh, "resources/skybox/sky_06_2k.png");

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

	// F5 reloads settings.txt, so sensitivity and FOV can be tweaked without restarting
	if (window.keys[VK_F5] && !f5WasDown)
	{
		loadSettings();
	}
	f5WasDown = window.keys[VK_F5];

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

	// R restarts the round in the same arena
	if (window.keys['R'] && !rWasDown)
	{
		startLevel(currentLevel);
	}
	rWasDown = window.keys['R'];

	// The player aims from the middle of the screen
	Ray aim(camera.position, camera.getForward());
	bool mouseDown = window.mouseButtons[0];

	// Round over: the targets stay still and nothing can be shot until the player restarts
	if (roundOver)
	{
		mouseWasDown = mouseDown;
		return;
	}

	// 3 second countdown before the round: the targets wait and nothing can be shot yet
	if (!roundStarted)
	{
		countdownLeft -= dt;
		if (countdownLeft <= 0.0f)
		{
			countdownLeft = 0.0f;
			roundStarted = true;
			timeLeft = ROUND_LENGTH;
		}
		mouseWasDown = mouseDown;
		return;
	}

	targets.update(dt);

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

	// Count down. When it reaches zero the round is over and the results are shown.
	timeLeft -= dt;
	if (timeLeft <= 0.0f)
	{
		timeLeft = 0.0f;
		roundOver = true;

		std::string results = targets.getScenarioName() + " finished. Accuracy " + oneDecimal(targets.getAccuracy()) + "%";
		if (targets.isClickingScenario())
		{
			results += " (" + std::to_string(targets.hits) + " hits / " + std::to_string(targets.shots) + " shots)";
		}
		else
		{
			results += " (" + oneDecimal(targets.timeOnTarget) + "s on target / " + oneDecimal(targets.timeHeld) + "s held, " +
				std::to_string(targets.kills) + " kills)";
		}
		OutputDebugStringA((results + "\n").c_str());
	}
}

void Game::render()
{
	core.beginRenderPass();

	if (levels.size() == 0)
	{
		return; // No level loaded, nothing to draw
	}
	Level& level = levels[currentLevel];

	// Sky first. It doesn't write to the depth buffer, so the level is drawn over it.
	skybox.draw(&core, &psos, &shaders, &textures, viewProjection, camera.position);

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

	// Crosshair last, so it is drawn on top of everything
	crosshair.draw(&core, &psos, &shaders, &textures);

	// Timer and results go over the top of everything
	addHudText();
	hud.draw(&core, &psos, &shaders);
}

void Game::addHudText()
{
	float centreX = WIDTH / 2.0f;

	if (!roundOver)
	{
		// Timer at the top middle of the screen
		hud.addTextCentred(clockTime(timeLeft), centreX, 28.0f, 72.0f);

		// Scenario name at the bottom middle
		hud.addTextCentred(targets.getScenarioName(), centreX, HEIGHT - 90.0f, 40.0f);

		// Big 3, 2, 1 in the middle before the round starts
		if (!roundStarted)
		{
			int number = (int)ceilf(countdownLeft);
			hud.addTextCentred(std::to_string(number), centreX, 300.0f, 240.0f);
		}
		return;
	}

	// Round over: the results in the middle of the screen
	float top = 200.0f;
	hud.addTextCentred(targets.getScenarioName() + " Results", centreX, top + 30.0f, 72.0f);

	hud.addTextCentred("SCORE", centreX, top + 150.0f, 40.0f);
	hud.addTextCentred(std::to_string(targets.getScore()), centreX, top + 195.0f, 120.0f);

	hud.addTextCentred("Accuracy " + oneDecimal(targets.getAccuracy()) + "%", centreX, top + 360.0f, 72.0f);

	// The numbers behind the score and accuracy
	std::string details;
	if (targets.scenario == SCENARIO_BOUNCE180)
	{
		// Clicking: accuracy is hits out of shots
		details = std::to_string(targets.hits) + " kills from " + std::to_string(targets.shots) + " shots";
	}
	else if (targets.scenario == SCENARIO_VOXTARGETSWITCH)
	{
		// Switching: accuracy is time on target out of the time fire was held
		details = std::to_string(targets.kills) + " kills, " + oneDecimal(targets.timeOnTarget) + "s on target of " +
			oneDecimal(targets.timeHeld) + "s held";
	}
	else
	{
		// Tracking: 100 points for every second on target
		details = oneDecimal(targets.timeOnTarget) + "s on target of " + oneDecimal(targets.timeHeld) + "s held";
	}
	hud.addTextCentred(details, centreX, top + 470.0f, 40.0f);

	hud.addTextCentred("R to play again     1 2 3 to change scenario", centreX, top + 580.0f, 40.0f);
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

	// Turn the sky so its sun is on the same side as this level's sun
	skybox.lineUpWithSun(levels[index].sun);

	// New set of targets and a fresh score
	targets.reset(levels[index]);

	// Fresh 60 second round, after a 3 second countdown
	timeLeft = ROUND_LENGTH;
	countdownLeft = COUNTDOWN_LENGTH;
	roundStarted = false;
	roundOver = false;
}

void Game::loadSettings()
{
	settings.load("settings.txt");

	// Sensitivity: how far to turn for each count the mouse sends
	camera.sensitivity = settings.getRadiansPerCount();

	// VSync on or off, used the next time a frame is shown
	core.vsync = settings.vsync;

	// The projection matrix wants the vertical FOV, so work it out from the horizontal one for a 16:9 screen
	float aspect = (float)WIDTH / (float)HEIGHT;
	float verticalFov = settings.getVerticalFov(aspect);
	projection = Matrix::perspective(0.1f, 1000.0f, aspect, verticalFov);

	OutputDebugStringA(("Settings: " + std::to_string(settings.cm360) + " cm/360 at " + std::to_string((int)settings.dpi) +
		" DPI, " + std::to_string(settings.horizontalFov) + " horizontal FOV (" + std::to_string(verticalFov) + " vertical)\n").c_str());
}
