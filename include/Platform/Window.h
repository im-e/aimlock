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

	bool keys[256] = {};
	int mousex = 0;
	int mousey = 0;
	bool mouseButtons[3] = {};

	// The letters typed since the Game last emptied it (from WM_CHAR, so shift and caps lock are already applied).
	// Enter comes through as '\r' and backspace as '\b'. Used for typing a name for the leaderboard.
	std::string typedCharacters;

	// Raw mouse movement in counts, added up as WM_INPUT messages arrive. getMouseDelta reads and clears it.
	int rawMouseX = 0;
	int rawMouseY = 0;

	// With fullscreen = true the window has no border and covers the whole screen,
	// and window_width/window_height are ignored (the screen size is used instead).
	void create(int window_width, int window_height, std::string window_name, int window_x = 0, int window_y = 0, bool fullscreen = false);
	void processMessages();

	// True while the cursor is hidden for mouse look (in game). False in the menus, where the cursor is shown.
	bool mouseLocked = false;

	// Hides the cursor and moves it to the middle of the window
	void lockMouse();

	// Shows the cursor again so the player can click on menu buttons
	void unlockMouse();

	// How far the mouse moved since the last call, in raw mouse counts (not pixels).
	// Moves the hidden cursor back to the middle of the window each time so it never hits the screen edge.
	void getMouseDelta(int& deltaX, int& deltaY);

	void updateMouse(int x, int y)
	{
		mousex = x;
		mousey = y;
	}
};
