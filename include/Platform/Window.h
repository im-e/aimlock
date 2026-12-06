#pragma once
#include <Windows.h>
#include <string>

#define WINDOW_GET_X_LPARAM(lp) ((int)(short)LOWORD(lp))
#define WINDOW_GET_Y_LPARAM(lp) ((int)(short)HIWORD(lp))

class Window
{
public:
	HWND hwnd;
	HINSTANCE hinstance;
	std::string name;
	int width;
	int height;

	bool keys[256];
	int mousex;
	int mousey;
	bool mouseButtons[3];

	void create(int window_width, int window_height, std::string window_name, int window_x = 0, int window_y = 0);
	void processMessages();

	void updateMouse(int x, int y)
	{
		mousex = x;
		mousey = y;
	}
};
