#include "Platform/Window.h"

Window* window;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
	switch (msg)
	{
	case WM_DESTROY:
	{
		PostQuitMessage(0);
		exit(0);
		return 0;
	}
	case WM_CLOSE:
	{
		PostQuitMessage(0);
		exit(0);
		return 0;
	}
	case WM_KEYDOWN:
	{
		window->keys[(unsigned int)wParam] = true;
		return 0;
	}
	case WM_KEYUP:
	{
		window->keys[(unsigned int)wParam] = false;
		return 0;
	}
	case WM_CHAR:
	{
		// A letter was typed (TranslateMessage makes these from the key presses)
		window->typedCharacters += (char)wParam;
		return 0;
	}
	case WM_LBUTTONDOWN:
	{
		window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
		window->mouseButtons[0] = true;
		return 0;
	}
	case WM_LBUTTONUP:
	{
		window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
		window->mouseButtons[0] = false;
		return 0;
	}
	case WM_MOUSEMOVE:
	{
		window->updateMouse(WINDOW_GET_X_LPARAM(lParam), WINDOW_GET_Y_LPARAM(lParam));
		return 0;
	}
	case WM_INPUT:
	{
		// Raw mouse movement, straight from the mouse in counts. Unlike the cursor position it isn't changed by
		// the Windows pointer speed or "enhance pointer precision", so cm/360 sensitivity is exact.
		RAWINPUT raw;
		UINT size = sizeof(RAWINPUT);
		GetRawInputData((HRAWINPUT)lParam, RID_INPUT, &raw, &size, sizeof(RAWINPUTHEADER));
		if (raw.header.dwType == RIM_TYPEMOUSE && (raw.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) == 0)
		{
			window->rawMouseX += raw.data.mouse.lLastX;
			window->rawMouseY += raw.data.mouse.lLastY;
		}
		return DefWindowProc(hwnd, msg, wParam, lParam); // Windows wants this called for WM_INPUT
	}
	default:
	{
		return DefWindowProc(hwnd, msg, wParam, lParam);
	}
	}
}

void Window::create(int window_width, int window_height, std::string window_name, int window_x, int window_y, bool fullscreen)
{
	WNDCLASSEX wc;
	hinstance = GetModuleHandle(NULL);
	name = window_name;
	wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
	wc.lpfnWndProc = WndProc;
	wc.cbClsExtra = 0;
	wc.cbWndExtra = 0;
	wc.hInstance = hinstance;
	wc.hIcon = LoadIcon(NULL, IDI_WINLOGO);
	wc.hIconSm = wc.hIcon;
	wc.hCursor = LoadCursor(NULL, IDC_ARROW);
	wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
	wc.lpszMenuName = NULL;
	std::wstring wname = std::wstring(name.begin(), name.end());
	wc.lpszClassName = wname.c_str();
	wc.cbSize = sizeof(WNDCLASSEX);
	RegisterClassEx(&wc);

	width = window_width;
	height = window_height;
	DWORD style = WS_OVERLAPPEDWINDOW | WS_VISIBLE;

	if (fullscreen)
	{
		// Borderless window the size of the whole screen
		style = WS_POPUP | WS_VISIBLE;
		window_x = 0;
		window_y = 0;
		width = GetSystemMetrics(SM_CXSCREEN);
		height = GetSystemMetrics(SM_CYSCREEN);
	}

	window = this; // Set before creating the window so WndProc can use it straight away
	hwnd = CreateWindowEx(WS_EX_APPWINDOW, wname.c_str(), wname.c_str(), style,
		window_x, window_y, width, height, NULL, NULL, hinstance, this);

	// Ask Windows to send raw mouse movement (WM_INPUT) to this window
	RAWINPUTDEVICE mouse;
	mouse.usUsagePage = 0x01; // Generic desktop controls
	mouse.usUsage = 0x02;     // Mouse
	mouse.dwFlags = 0;
	mouse.hwndTarget = hwnd;
	RegisterRawInputDevices(&mouse, 1, sizeof(RAWINPUTDEVICE));
}

void Window::processMessages()
{
	MSG msg;
	ZeroMemory(&msg, sizeof(MSG));
	while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE))
	{
		TranslateMessage(&msg);
		DispatchMessage(&msg);
	}
}

void Window::lockMouse()
{
	// ShowCursor keeps a count of how many times it was called, so only call it when the cursor is actually changing
	if (!mouseLocked)
	{
		ShowCursor(FALSE);
		mouseLocked = true;
	}

	RECT rect;
	GetWindowRect(hwnd, &rect);
	SetCursorPos((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
}

void Window::unlockMouse()
{
	if (mouseLocked)
	{
		ShowCursor(TRUE);
		mouseLocked = false;
	}

	// Throw away any mouse movement saved up so far, so the camera doesn't jump when the game starts again
	rawMouseX = 0;
	rawMouseY = 0;
}

void Window::getMouseDelta(int& deltaX, int& deltaY)
{
	// Use the raw counts added up since last frame, then start counting again
	deltaX = rawMouseX;
	deltaY = rawMouseY;
	rawMouseX = 0;
	rawMouseY = 0;

	// Only take over the mouse while our window is the active one, so alt-tab still works
	if (GetForegroundWindow() != hwnd)
	{
		deltaX = 0;
		deltaY = 0;
		return;
	}

	// Keep the hidden cursor in the middle so clicks always land on our window
	RECT rect;
	GetWindowRect(hwnd, &rect);
	SetCursorPos((rect.left + rect.right) / 2, (rect.top + rect.bottom) / 2);
}
