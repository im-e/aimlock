#include "Game/Game.h"
#include <cmath>
#include "Maths/Vec3.h"

void Game::init()
{
	window.create(WIDTH, HEIGHT, "Aimlock");
	core.init(window.hwnd, WIDTH, HEIGHT);

	plane.init(&core, &psos, &shaders);
	cube.init(&core, &psos, &shaders);
	sphere.init(&core, &psos, &shaders, 16, 24, 1.0f);
	tree.init(&core, &psos, &shaders, &textures, "resources/models/acacia_003.gem");

	projection = Matrix::perspective(0.1f, 100.0f, (float)WIDTH / (float)HEIGHT, 45.0f);

	planeWorld = Matrix::translation(Vec3(0, 0, -5.0f));
	cubeWorlds[0] = Matrix();
	cubeWorlds[1] = Matrix::translation(Vec3(5.0f, 0, 0));
	sphereWorld = Matrix::translation(Vec3(0, 0, 5.0f));
	treeWorld = Matrix::translation(Vec3(-6.0f, 0, 0)).mul(Matrix::scaling(Vec3(0.01f, 0.01f, 0.01f)));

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

	// Temporary orbiting camera, to be replaced by the FPS camera
	time += dt;
	Vec3 from = Vec3(11.0f * cosf(time), 5.0f, 11.0f * sinf(time));
	Matrix view = Matrix::lookAt(from, Vec3(0, 1.0f, 0), Vec3(0, 1.0f, 0));
	viewProjection = projection.mul(view);
}

void Game::render()
{
	core.beginRenderPass();

	setObjectConstants("StaticModelUntextured", planeWorld);
	plane.draw(&core, &psos, &shaders);

	for (const Matrix& world : cubeWorlds)
	{
		setObjectConstants("StaticModelUntextured", world);
		cube.draw(&core, &psos, &shaders);
	}

	setObjectConstants("StaticModelUntextured", sphereWorld);
	sphere.draw(&core, &psos, &shaders);

	setObjectConstants("StaticModel", treeWorld);
	tree.draw(&core, &psos, &shaders, &textures);
}

void Game::setObjectConstants(const std::string& shaderName, const Matrix& world)
{
	shaders.updateConstantVS(shaderName, "staticMeshBuffer", "W", (void*)&world);
	shaders.updateConstantVS(shaderName, "staticMeshBuffer", "VP", &viewProjection);
}
