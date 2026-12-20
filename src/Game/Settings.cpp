#include "Game/Settings.h"
#include <fstream>
#include <sstream>
#include <cmath>
#include <Windows.h>

bool Settings::load(std::string filename)
{
	std::ifstream file(filename);
	if (!file.is_open())
	{
		OutputDebugStringA(("Settings file not found, using the defaults: " + filename + "\n").c_str());
		return false;
	}

	std::string line;
	while (std::getline(file, line))
	{
		// Skip empty lines and comments
		if (line.empty() || line[0] == '#')
		{
			continue;
		}

		// The first word is the name, the rest of the line is the value
		std::stringstream lineStream(line);
		std::string name;
		lineStream >> name;
		std::string value;
		std::getline(lineStream >> std::ws, value);
		if (value.empty())
		{
			continue;
		}

		if (name == "cm360")
		{
			cm360 = std::stof(value);
		}
		else if (name == "dpi")
		{
			dpi = std::stof(value);
		}
		else if (name == "hfov")
		{
			horizontalFov = std::stof(value);
		}
		else if (name == "vsync")
		{
			// "on", "true" or "1" turn it on, anything else turns it off
			vsync = (value == "on" || value == "true" || value == "1");
		}
		else if (name == "crosshair")
		{
			crosshair = value;
		}
		else if (name == "shadowMapSize")
		{
			shadowMapSize = std::stoi(value);
		}
		else
		{
			OutputDebugStringA(("Unknown setting: " + name + "\n").c_str());
		}
	}

	// Keep the numbers sensible so a typo can't break the game
	if (cm360 < 1.0f)
	{
		cm360 = 1.0f;
	}
	if (dpi < 50.0f)
	{
		dpi = 50.0f;
	}
	if (horizontalFov < 30.0f)
	{
		horizontalFov = 30.0f;
	}
	if (horizontalFov > 150.0f)
	{
		horizontalFov = 150.0f;
	}
	if (shadowMapSize < 256)
	{
		shadowMapSize = 256;
	}
	if (shadowMapSize > 8192)
	{
		shadowMapSize = 8192;
	}
	return true;
}

bool Settings::save(std::string filename)
{
	std::ofstream file(filename);
	if (!file.is_open())
	{
		OutputDebugStringA(("Could not save the settings file: " + filename + "\n").c_str());
		return false;
	}

	// The same layout as the file that comes with the game, so it is still easy to edit by hand
	file << "# aimlock settings\n";
	file << "# Change these in the Settings menu, or here and press F5 in game to reload them.\n\n";
	file << "# Mouse sensitivity: centimetres of mouse movement for one full 360 degree turn\n";
	file << "cm360 " << cm360 << "\n\n";
	file << "# Your mouse's DPI, from its own software. Needed for cm360 to be right.\n";
	file << "dpi " << dpi << "\n\n";
	file << "# Horizontal field of view in degrees (103 is a common choice)\n";
	file << "hfov " << horizontalFov << "\n\n";
	file << "# VSync: on or off. Off shows each frame as soon as it is ready (less input lag, may tear)\n";
	if (vsync)
	{
		file << "vsync on\n\n";
	}
	else
	{
		file << "vsync off\n\n";
	}
	file << "# Crosshair image, any PNG from resources/crosshairs\n";
	file << "crosshair " << crosshair << "\n\n";
	file << "# Shadow map size in texels, e.g. 1024, 2048 or 4096. Restart the game after changing it.\n";
	file << "shadowMapSize " << shadowMapSize << "\n";
	return true;
}

float Settings::getRadiansPerCount()
{
	// One full turn needs this many counts: cm360 is in centimetres, DPI is counts per inch, and 1 inch = 2.54 cm
	float countsPer360 = (cm360 / 2.54f) * dpi;
	float fullTurn = 2.0f * 3.14159265f;
	return fullTurn / countsPer360;
}

float Settings::getVerticalFov(float aspect)
{
	// The screen is aspect times wider than it is tall, so at the same distance:
	// tan(vertical / 2) = tan(horizontal / 2) / aspect
	float degToRad = 3.14159265f / 180.0f;
	float halfHorizontal = horizontalFov / 2.0f * degToRad;
	float halfVertical = atanf(tanf(halfHorizontal) / aspect);
	return halfVertical * 2.0f / degToRad;
}
