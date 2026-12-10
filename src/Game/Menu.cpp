#include "Game/Menu.h"
#include <filesystem>
#include <algorithm>

// Colours used all over the menu (red, green, blue, alpha), so every page looks the same.
// The accent is the same red as the targets.
static const float BUTTON_COLOUR[4] = { 0.10f, 0.11f, 0.15f, 0.85f };
static const float HOVER_COLOUR[4] = { 0.90f, 0.22f, 0.18f, 0.95f };
static const float ACCENT_COLOUR[4] = { 0.90f, 0.22f, 0.18f, 1.0f };
static const float BACKGROUND_COLOUR[4] = { 0.02f, 0.03f, 0.06f, 0.55f };

// Text sizes. These are sizes the Hud draws its font at, so the text stays sharp.
static const float SMALL_TEXT = 40.0f;
static const float HEADING_TEXT = 72.0f;
static const float TITLE_TEXT = 240.0f;

// Writes a number with one decimal place, e.g. 34.5
static std::string oneDecimal(float value)
{
	int tenths = (int)(value * 10.0f + 0.5f);
	return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
}

void Menu::init(int screenWidth, int screenHeight)
{
	width = screenWidth;
	height = screenHeight;

	// Find every crosshair image so the settings page can step through them
	std::string folder = "resources/crosshairs";
	if (std::filesystem::exists(folder))
	{
		for (const std::filesystem::directory_entry& entry : std::filesystem::directory_iterator(folder))
		{
			if (entry.path().extension() == ".png")
			{
				// Written the same way as in settings.txt, e.g. "resources/crosshairs/dot.png"
				crosshairFiles.push_back(folder + "/" + entry.path().filename().string());
			}
		}
	}
	std::sort(crosshairFiles.begin(), crosshairFiles.end());
}

MenuAction Menu::update(Hud& hud, Settings& settings, float newMouseX, float newMouseY, bool newClicked, bool back)
{
	mouseX = newMouseX;
	mouseY = newMouseY;
	clicked = newClicked;

	addBackground(hud);

	if (screen == MENU_PLAY)
	{
		return updatePlay(hud, back);
	}
	if (screen == MENU_SETTINGS)
	{
		return updateSettings(hud, settings, back);
	}
	return updateTitle(hud);
}

MenuAction Menu::updateTitle(Hud& hud)
{
	float centreX = width / 2.0f;

	// The game's name, big, with a red line under it
	hud.addTextCentred("AIMLOCK", centreX, 150.0f, TITLE_TEXT);
	hud.addPanel(centreX - 300.0f, 470.0f, 600.0f, 6.0f, ACCENT_COLOUR[0], ACCENT_COLOUR[1], ACCENT_COLOUR[2], ACCENT_COLOUR[3]);
	hud.addTextCentred("aim trainer", centreX, 490.0f, SMALL_TEXT);

	// Three buttons, one under the other
	float buttonWidth = 480.0f;
	float buttonHeight = 90.0f;
	float x = centreX - buttonWidth / 2.0f;

	if (button(hud, "PLAY", x, 600.0f, buttonWidth, buttonHeight))
	{
		screen = MENU_PLAY;
	}
	if (button(hud, "SETTINGS", x, 710.0f, buttonWidth, buttonHeight))
	{
		screen = MENU_SETTINGS;
	}
	if (button(hud, "QUIT", x, 820.0f, buttonWidth, buttonHeight))
	{
		return MENU_ACTION_QUIT;
	}
	return MENU_ACTION_NONE;
}

MenuAction Menu::updatePlay(Hud& hud, bool back)
{
	float centreX = width / 2.0f;
	addHeading(hud, "SELECT SCENARIO");

	// One wide button for each scenario: its name on the left and what it trains on the right
	float cardWidth = 900.0f;
	float cardHeight = 100.0f;
	float x = centreX - cardWidth / 2.0f;
	float y = 300.0f;
	for (int i = 0; i < scenarios.size(); i++)
	{
		if (button(hud, "", x, y, cardWidth, cardHeight))
		{
			chosenScenario = i;
			screen = MENU_TITLE; // So the menu opens on the title page next time
			return MENU_ACTION_PLAY;
		}

		float textY = centreTextY(y, cardHeight, SMALL_TEXT);
		hud.addText(scenarios[i].name, x + 40.0f, textY, SMALL_TEXT);
		float descriptionWidth = hud.getTextWidth(scenarios[i].description, SMALL_TEXT);
		hud.addText(scenarios[i].description, x + cardWidth - 40.0f - descriptionWidth, textY, SMALL_TEXT);

		y += cardHeight + 20.0f;
	}

	if (scenarios.size() == 0)
	{
		hud.addTextCentred("No scenarios found in resources/levels", centreX, 320.0f, SMALL_TEXT);
	}

	// Back button at the bottom, or Escape
	float backWidth = 300.0f;
	if (button(hud, "BACK", centreX - backWidth / 2.0f, 900.0f, backWidth, 90.0f) || back)
	{
		screen = MENU_TITLE;
	}
	return MENU_ACTION_NONE;
}

MenuAction Menu::updateSettings(Hud& hud, Settings& settings, bool back)
{
	float centreX = width / 2.0f;
	addHeading(hud, "SETTINGS");

	MenuAction action = MENU_ACTION_NONE;
	float y = 280.0f;
	float rowGap = 105.0f;

	// Sensitivity, in steps of half a centimetre
	int change = settingRow(hud, "Sensitivity (cm/360)", oneDecimal(settings.cm360), y);
	if (change != 0)
	{
		settings.cm360 += change * 0.5f;
		if (settings.cm360 < 1.0f)
		{
			settings.cm360 = 1.0f;
		}
		action = MENU_ACTION_SETTINGS_CHANGED;
	}
	y += rowGap;

	// Mouse DPI, in steps of 100
	change = settingRow(hud, "Mouse DPI", std::to_string((int)settings.dpi), y);
	if (change != 0)
	{
		settings.dpi += change * 100.0f;
		if (settings.dpi < 100.0f)
		{
			settings.dpi = 100.0f;
		}
		action = MENU_ACTION_SETTINGS_CHANGED;
	}
	y += rowGap;

	// Horizontal field of view, one degree at a time, kept in the same range as Settings::load allows
	change = settingRow(hud, "Field of view", std::to_string((int)(settings.horizontalFov + 0.5f)), y);
	if (change != 0)
	{
		settings.horizontalFov += change * 1.0f;
		if (settings.horizontalFov < 30.0f)
		{
			settings.horizontalFov = 30.0f;
		}
		if (settings.horizontalFov > 150.0f)
		{
			settings.horizontalFov = 150.0f;
		}
		action = MENU_ACTION_SETTINGS_CHANGED;
	}
	y += rowGap;

	// VSync: either arrow switches it
	std::string vsyncText = "Off";
	if (settings.vsync)
	{
		vsyncText = "On";
	}
	change = settingRow(hud, "VSync", vsyncText, y);
	if (change != 0)
	{
		settings.vsync = !settings.vsync;
		action = MENU_ACTION_SETTINGS_CHANGED;
	}
	y += rowGap;

	// Crosshair: step through the images in resources/crosshairs, wrapping round at the ends
	change = settingRow(hud, "Crosshair", crosshairName(settings.crosshair), y);
	if (change != 0 && crosshairFiles.size() > 0)
	{
		// Find where the current crosshair is in the list (or start at the beginning if it isn't there)
		int current = 0;
		for (int i = 0; i < crosshairFiles.size(); i++)
		{
			if (crosshairFiles[i] == settings.crosshair)
			{
				current = i;
			}
		}
		int count = (int)crosshairFiles.size();
		int next = (current + change + count) % count;
		settings.crosshair = crosshairFiles[next];
		action = MENU_ACTION_CROSSHAIR_CHANGED;
	}

	hud.addTextCentred("Changes are saved to settings.txt", centreX, 820.0f, SMALL_TEXT);

	float backWidth = 300.0f;
	if (button(hud, "BACK", centreX - backWidth / 2.0f, 900.0f, backWidth, 90.0f) || back)
	{
		screen = MENU_TITLE;
	}
	return action;
}

void Menu::addBackground(Hud& hud)
{
	// Darken the arena behind the menu so the text is easy to read
	hud.addPanel(0.0f, 0.0f, (float)width, (float)height,
		BACKGROUND_COLOUR[0], BACKGROUND_COLOUR[1], BACKGROUND_COLOUR[2], BACKGROUND_COLOUR[3]);
}

void Menu::addHeading(Hud& hud, std::string text)
{
	float centreX = width / 2.0f;
	hud.addTextCentred(text, centreX, 120.0f, HEADING_TEXT);
	hud.addPanel(centreX - 200.0f, 225.0f, 400.0f, 5.0f, ACCENT_COLOUR[0], ACCENT_COLOUR[1], ACCENT_COLOUR[2], ACCENT_COLOUR[3]);
}

bool Menu::button(Hud& hud, std::string text, float x, float y, float buttonWidth, float buttonHeight)
{
	bool hovered = mouseOver(x, y, buttonWidth, buttonHeight);

	if (hovered)
	{
		hud.addPanel(x, y, buttonWidth, buttonHeight, HOVER_COLOUR[0], HOVER_COLOUR[1], HOVER_COLOUR[2], HOVER_COLOUR[3]);
	}
	else
	{
		hud.addPanel(x, y, buttonWidth, buttonHeight, BUTTON_COLOUR[0], BUTTON_COLOUR[1], BUTTON_COLOUR[2], BUTTON_COLOUR[3]);
	}

	if (text != "")
	{
		hud.addTextCentred(text, x + buttonWidth / 2.0f, centreTextY(y, buttonHeight, SMALL_TEXT), SMALL_TEXT);
	}

	if (hovered && clicked)
	{
		// Use the click up, so a page that opens because of it doesn't also see it
		clicked = false;
		return true;
	}
	return false;
}

int Menu::settingRow(Hud& hud, std::string label, std::string value, float y)
{
	// A dark strip right across, with the setting's name on the left
	float rowWidth = 1200.0f;
	float rowHeight = 85.0f;
	float x = width / 2.0f - rowWidth / 2.0f;
	hud.addPanel(x, y, rowWidth, rowHeight, BUTTON_COLOUR[0], BUTTON_COLOUR[1], BUTTON_COLOUR[2], BUTTON_COLOUR[3]);
	hud.addText(label, x + 40.0f, centreTextY(y, rowHeight, SMALL_TEXT), SMALL_TEXT);

	// < value > on the right
	float arrowWidth = 70.0f;
	float lessX = x + 600.0f;
	float moreX = x + rowWidth - 40.0f - arrowWidth;
	float valueCentre = (lessX + arrowWidth + moreX) / 2.0f;
	hud.addTextCentred(value, valueCentre, centreTextY(y, rowHeight, SMALL_TEXT), SMALL_TEXT);

	int change = 0;
	if (button(hud, "<", lessX, y + 8.0f, arrowWidth, rowHeight - 16.0f))
	{
		change = -1;
	}
	if (button(hud, ">", moreX, y + 8.0f, arrowWidth, rowHeight - 16.0f))
	{
		change = 1;
	}
	return change;
}

bool Menu::mouseOver(float x, float y, float boxWidth, float boxHeight)
{
	return mouseX >= x && mouseX <= x + boxWidth && mouseY >= y && mouseY <= y + boxHeight;
}

float Menu::centreTextY(float boxY, float boxHeight, float size)
{
	// The Hud puts the top of the text's line at y. The letters sit a bit below that,
	// so moving up by about two thirds of the size puts them in the middle.
	return boxY + boxHeight / 2.0f - size * 0.68f;
}

std::string Menu::crosshairName(std::string filename)
{
	// Cut off everything up to the last slash, then the ".png" on the end
	std::string name = filename;
	size_t slash = name.find_last_of("/\\");
	if (slash != std::string::npos)
	{
		name = name.substr(slash + 1);
	}
	if (name.size() > 4 && name.substr(name.size() - 4) == ".png")
	{
		name = name.substr(0, name.size() - 4);
	}
	return name;
}
