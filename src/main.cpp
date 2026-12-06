#include <Windows.h>
#include "Game/Game.h"

// Ask laptops with NVIDIA Optimus to run us on the discrete GPU
extern "C" {
	_declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow)
{
	Game game;
	game.init();
	game.run();
	game.shutdown();
	return 0;
}
