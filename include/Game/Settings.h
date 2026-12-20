#pragma once
#include <string>

// The player's settings, read from settings.txt next to the resources folder.
//
// Each line is a name and a value with a space between them, e.g. "cm360 34.6".
// Lines starting with # are comments. Anything missing from the file keeps the default below.
class Settings
{
public:
	// Mouse sensitivity, written the way aim trainers usually give it: how many centimetres the mouse
	// has to move to turn all the way round once (cm/360). Bigger number = slower turning.
	float cm360 = 35.0f;

	// The mouse's DPI (counts per inch), from the mouse's own software. Needed to turn cm/360 into
	// how far to turn for each count the mouse sends.
	float dpi = 800.0f;

	// Horizontal field of view in degrees: how wide the view is from the left edge of the screen to the right
	float horizontalFov = 103.0f;

	// VSync: true waits for the monitor to refresh before showing a frame, false shows frames straight away
	bool vsync = false;

	// Width and height of the sun's shadow map in texels (e.g. 1024, 2048 or 4096). Bigger is sharper but slower.
	// Only read when the game starts, so restart the game after changing it.
	int shadowMapSize = 2048;

	// Crosshair image (a PNG)
	std::string crosshair = "resources/crosshairs/ZeeqPlus2.png";

	// Reads the settings file. Returns false if it could not be opened (the defaults are kept).
	bool load(std::string filename);

	// Writes the settings back to the file (used by the settings menu). Returns false if it could not be written.
	bool save(std::string filename);

	// Radians to turn for each count the mouse moves
	float getRadiansPerCount();

	// The vertical field of view (degrees) that gives horizontalFov on a screen with this aspect ratio (width / height)
	float getVerticalFov(float aspect);
};
