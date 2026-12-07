#include "Game/Game.h"
#include "Maths/Vec3.h"

void Game::init()
{
	window.create(WIDTH, HEIGHT, "aimlock", 0, 0, true);
	core.init(window.hwnd, WIDTH, HEIGHT);

	// Load the meshes once
	cube.init(&core, &psos, &shaders);

	projection = Matrix::perspective(0.1f, 1000.0f, (float)WIDTH / (float)HEIGHT, 60.0f);

	// Floor: the cube mesh goes from -1 to 1, so a scale of 50 makes it 100 units wide.
	// It is moved down by its own thickness so the top of the floor sits at y = 0.
	GameObject floor;
	floor.init("Floor", &cube.mesh, "StaticModelUntextured");
	floor.position = Vec3(0.0f, -0.1f, 0.0f);
	floor.scale = Vec3(50.0f, 0.1f, 50.0f);
	gameObjects.push_back(floor);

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

	viewProjection = projection.mul(camera.getViewMatrix());
}

void Game::render()
{
	core.beginRenderPass();

	for (int i = 0; i < gameObjects.size(); i++)
	{
		gameObjects[i].draw(&core, &psos, &shaders, viewProjection);
	}
}
