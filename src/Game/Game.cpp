#include "Game/Game.h"
#include "Maths/Vec3.h"
#include <cstdlib>
#include <ctime>
#include <cmath>
#include <string>
#include <filesystem>
#include <algorithm>

// Writes a number with one decimal place, e.g. 87.5
static std::string oneDecimal(float value)
{
	int tenths = (int)(value * 10.0f + 0.5f);
	return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
}

// Writes a number with two decimal places, e.g. 6.94
static std::string twoDecimals(float value)
{
	int hundredths = (int)(value * 100.0f + 0.5f);
	std::string afterPoint = std::to_string(hundredths % 100);
	if (hundredths % 100 < 10)
	{
		afterPoint = "0" + afterPoint;
	}
	return std::to_string(hundredths / 100) + "." + afterPoint;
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

	// Hit sparks. The targets burst into them when destroyed.
	particles.init(&core, &psos, &shaders);
	targets.particles = &particles;

	// Sensitivity, field of view and the shadow map size come from the settings file
	loadSettings();

	// The sun's shadow map, shadowMapSize x shadowMapSize texels (2048 unless settings.txt says otherwise)
	shadowMap.init(&core, &psos, &shaders, settings.shadowMapSize);

	// The crosshair image, drawn in the middle of the screen
	crosshair.init(&core, &psos, &shaders, &textures, settings.crosshair, WIDTH, HEIGHT);

	// Timer and results text
	hud.init(&core, &psos, &shaders, WIDTH, HEIGHT, "resources/fonts/static/SpaceGrotesk-Bold.ttf", "Space Grotesk");

	// The online leaderboard codes for each scenario
	resultsBoard.init("leaderboard.txt");

	// The sky, a panorama image wrapped around the camera
	skybox.init(&core, &psos, &shaders, &textures, &sphere.mesh, "resources/skybox/sky_06_2k.png");

	// Seed the random numbers used to place and move targets
	srand((unsigned int)time(nullptr));

	// Find every arena in the levels folder, so a new scenario only needs a new .aimlvl file.
	// Sorted by file name so they are always in the same order.
	std::vector<std::string> levelFiles;
	std::string levelFolder = "resources/levels";
	if (std::filesystem::exists(levelFolder))
	{
		for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(levelFolder))
		{
			if (entry.path().extension() == ".aimlvl")
			{
				levelFiles.push_back(levelFolder + "/" + entry.path().filename().string());
			}
		}
	}
	std::sort(levelFiles.begin(), levelFiles.end());

	// Load every arena now. One level per scenario.
	for (int i = 0; i < levelFiles.size(); i++)
	{
		Level level;
		if (level.load(&core, &psos, &shaders, &textures, &cube.mesh, levelFiles[i]))
		{
			levels.push_back(level);
		}
	}

	// The menu lists every loaded scenario, with what kind of aiming it trains
	menu.init(WIDTH, HEIGHT);
	for (int i = 0; i < levels.size(); i++)
	{
		MenuScenario scenario;
		scenario.name = levels[i].scenario;
		if (levels[i].scenario == "Bounce180")
		{
			scenario.description = "Clicking";
		}
		else if (levels[i].scenario == "Controlsphere")
		{
			scenario.description = "Tracking";
		}
		else if (levels[i].scenario == "mimiTS")
		{
			scenario.description = "Target switching";
		}
		menu.scenarios.push_back(scenario);
	}

	// The first arena is shown behind the menu
	startLevel(0);

	// Start in the main menu, with the cursor showing
	openMenu();

	timer.dt(); // Discard the time spent loading so the first frame's dt is small
}

void Game::run()
{
	while (running)
	{
		// A new crosshair was picked in the settings menu. Wait for the GPU to finish the last frames,
		// then load it here, between frames, because loading uploads the image to the GPU.
		if (crosshairNeedsLoading)
		{
			core.flushGraphicsQueue();
			crosshair.init(&core, &psos, &shaders, &textures, settings.crosshair, WIDTH, HEIGHT);
			crosshairNeedsLoading = false;
		}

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
	// The grass keeps swaying behind the menu too
	totalTime += dt;

	// Sparks keep flying (and finish) even when the round ends or the menu opens
	particles.update(dt);

	// F2 shows or hides the FPS counter (in the menu and in game). Only toggle when the key goes down.
	if (window.keys[VK_F2] && !f2WasDown)
	{
		showFps = !showFps;
	}
	f2WasDown = window.keys[VK_F2];
	updateFpsCounter(dt);

	// F3 turns the shadow pass on and off, F4 the grass, to measure how much each one costs
	if (window.keys[VK_F3] && !f3WasDown)
	{
		shadowsOn = !shadowsOn;
	}
	f3WasDown = window.keys[VK_F3];
	if (window.keys[VK_F4] && !f4WasDown)
	{
		grassOn = !grassOn;
	}
	f4WasDown = window.keys[VK_F4];

	// F5 reloads settings.txt, so sensitivity and FOV can be tweaked without restarting
	if (window.keys[VK_F5] && !f5WasDown)
	{
		loadSettings();
	}
	f5WasDown = window.keys[VK_F5];

	if (inMenu)
	{
		updateMenu(dt);
	}
	else
	{
		updatePlaying(dt);
	}

	// Letters typed this frame have been used (or aren't wanted), so start again for the next frame
	window.typedCharacters.clear();
}

void Game::updateMenu(float dt)
{
	// Escape and clicks only count on the frame the key or button goes down, not every frame it is held
	bool escapePressed = window.keys[VK_ESCAPE] && !escapeWasDown;
	escapeWasDown = window.keys[VK_ESCAPE];
	bool mouseDown = window.mouseButtons[0];
	bool clicked = mouseDown && !mouseWasDown;
	mouseWasDown = mouseDown;

	// The window covers the whole screen and the picture is stretched to fit it,
	// so turn the cursor's screen pixels into render pixels (the 1920 x 1080 the menu is laid out in)
	float mouseX = window.mousex * (float)WIDTH / (float)window.width;
	float mouseY = window.mousey * (float)HEIGHT / (float)window.height;

	// Slowly turn the camera round the arena behind the menu
	camera.yaw += 0.05f * dt;
	viewProjection = projection.mul(camera.getViewMatrix());

	MenuAction action = menu.update(hud, settings, mouseX, mouseY, clicked, escapePressed);

	if (action == MENU_ACTION_PLAY)
	{
		// Start the scenario: hide the cursor for mouse look, and start a fresh round
		inMenu = false;
		window.lockMouse();
		startLevel(menu.chosenScenario);
	}
	else if (action == MENU_ACTION_QUIT)
	{
		running = false;
	}
	else if (action == MENU_ACTION_SETTINGS_CHANGED)
	{
		applySettings();
		settings.save("settings.txt");
	}
	else if (action == MENU_ACTION_CROSSHAIR_CHANGED)
	{
		crosshairNeedsLoading = true;
		settings.save("settings.txt");
	}
}

void Game::openMenu()
{
	inMenu = true;
	menu.screen = MENU_TITLE;

	// Leaving the results screen for the menu skips uploading the score
	resultsBoard.stopTyping();
	window.unlockMouse();

	// Look straight ahead while the camera turns round behind the menu
	camera.pitch = 0.0f;
}

void Game::updatePlaying(float dt)
{
	// Escape goes back to the main menu
	if (window.keys[VK_ESCAPE] && !escapeWasDown)
	{
		escapeWasDown = true;
		openMenu();
		return;
	}
	escapeWasDown = window.keys[VK_ESCAPE];

	// Mouse look
	int mouseDeltaX = 0;
	int mouseDeltaY = 0;
	window.getMouseDelta(mouseDeltaX, mouseDeltaY);
	camera.update(mouseDeltaX, mouseDeltaY);

	// While the player types their name for the leaderboard, letters and numbers are part of the name,
	// so the R and number key shortcuts are turned off
	bool typingName = resultsBoard.isTyping();

	// Number keys switch arena
	for (int i = 0; i < levels.size() && i < 9; i++)
	{
		if (window.keys['1' + i] && currentLevel != i && !typingName)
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
	if (window.keys['R'] && !rWasDown && !typingName)
	{
		startLevel(currentLevel);
	}
	rWasDown = window.keys['R'];

	// The player aims from the middle of the screen
	Ray aim(camera.position, camera.getForward());
	bool mouseDown = window.mouseButtons[0];

	// Round over: the targets stay still and nothing can be shot until the player restarts.
	// The player can type their name and press Enter to upload the score.
	if (roundOver)
	{
		resultsBoard.update(window.typedCharacters);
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

		// Get the online top 10 and ask for the player's name
		resultsBoard.roundFinished(targets.getScenarioName(), targets.getScore(), targets.getAccuracy());
	}
}

void Game::render()
{
	core.beginRenderPass();

	if (levels.size() == 0)
	{
		// No level loaded, so there is no arena to draw. Still draw the menu so the player can quit.
		if (inMenu)
		{
			addFpsText();
			hud.draw(&core, &psos, &shaders);
		}
		return;
	}
	Level& level = levels[currentLevel];

	// SHADOW PASS: draw everything that casts a shadow into the shadow map, as the sun sees it.
	// The lit shaders then use the sun's matrix (in level.sun) to look each pixel up in the map.
	shadowMap.lookAtArena(level.sun.direction, level.shadowCentre, level.shadowSize);
	level.sun.shadowViewProjection = shadowMap.viewProjection;
	// begin() clears the map to "nothing in the way" and end() hands it to the lit shaders.
	// With the shadow pass turned off (F3) nothing is drawn in between, so nothing is in shadow.
	shadowMap.begin(&core);
	if (shadowsOn)
	{
		for (int i = 0; i < level.objects.size(); i++)
		{
			level.objects[i].drawShadow(&core, &psos, &shaders, shadowMap.viewProjection);
		}
		if (!inMenu)
		{
			targets.drawShadow(&core, &psos, &shaders, shadowMap.viewProjection);
		}
	}
	shadowMap.end(&core); // Back to drawing to the screen

	// Sky first. It doesn't write to the depth buffer, so the level is drawn over it.
	// It fades into the fog colour at the horizon, so the edge of the fogged meadow can't be seen.
	skybox.draw(&core, &psos, &shaders, &textures, viewProjection, camera.position, level.sun.fogColour);

	for (int i = 0; i < level.objects.size(); i++)
	{
		level.objects[i].draw(&core, &psos, &shaders, &textures, viewProjection, level.sun, camera.position);
	}

	// Grass: thousands of alpha tested clumps in one instanced draw, bent by the wind in the vertex shader
	// (F4 turns it off)
	if (grassOn)
	{
		level.grass.draw(&core, &psos, &shaders, &textures, viewProjection, level.sun, camera.position, totalTime);
	}

	// In the menu only the arena is drawn, with the menu on top (the menu added itself to the HUD in update)
	if (inMenu)
	{
		addFpsText();
		hud.draw(&core, &psos, &shaders);
		return;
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

	// Hit sparks after everything solid, because they are blended over what is behind them
	Matrix view = camera.getViewMatrix();
	particles.draw(&core, &psos, &shaders, viewProjection, view);

	// Crosshair last, so it is drawn on top of everything
	crosshair.draw(&core, &psos, &shaders, &textures);

	// Timer and results go over the top of everything
	addHudText();
	addFpsText();
	hud.draw(&core, &psos, &shaders);
}

void Game::updateFpsCounter(float dt)
{
	framesCounted++;
	timeCounted += dt;

	// Once a second has gone by, work out the averages and start counting again.
	// Averaging stops the numbers jumping about too fast to read.
	if (timeCounted >= 1.0f)
	{
		averageFps = framesCounted / timeCounted;
		averageMs = timeCounted * 1000.0f / framesCounted;
		framesCounted = 0;
		timeCounted = 0.0f;
	}
}

void Game::addFpsText()
{
	if (!showFps)
	{
		return;
	}

	// A dark box in the top left corner, with e.g. "144 FPS  6.94 ms" on it
	std::string text = std::to_string((int)(averageFps + 0.5f)) + " FPS  " + twoDecimals(averageMs) + " ms";
	float textWidth = hud.getTextWidth(text, 40.0f);
	hud.addPanel(16.0f, 16.0f, textWidth + 32.0f, 64.0f, 0.02f, 0.03f, 0.06f, 0.7f);
	hud.addText(text, 32.0f, 22.0f, 40.0f);

	// Underneath, anything turned off with F3 or F4, so it is clear which setup each reading was taken with
	std::string turnedOff = "";
	if (!shadowsOn)
	{
		turnedOff += "Shadows OFF  ";
	}
	if (!grassOn)
	{
		turnedOff += "Grass OFF  ";
	}
	if (turnedOff != "")
	{
		float offWidth = hud.getTextWidth(turnedOff, 40.0f);
		hud.addPanel(16.0f, 88.0f, offWidth + 16.0f, 64.0f, 0.02f, 0.03f, 0.06f, 0.7f);
		hud.addText(turnedOff, 32.0f, 94.0f, 40.0f);
	}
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
	else if (targets.scenario == SCENARIO_MIMITS)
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

	// Name box (or upload message) under the results, and the online top 10 on the right
	resultsBoard.addText(hud, centreX, top + 540.0f, 1370.0f, 380.0f);

	if (!resultsBoard.isTyping())
	{
		hud.addTextCentred("R to play again     Esc for menu", centreX, top + 640.0f, 40.0f);
	}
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
	particles.clear();
	resultsBoard.stopTyping();

	// Fresh 60 second round, after a 3 second countdown
	timeLeft = ROUND_LENGTH;
	countdownLeft = COUNTDOWN_LENGTH;
	roundStarted = false;
	roundOver = false;
}

void Game::loadSettings()
{
	settings.load("settings.txt");
	applySettings();
}

void Game::applySettings()
{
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
