#pragma once
#include <string>
#include <vector>
#include "Game/Hud.h"
#include "Game/Settings.h"

// The pages of the menu
enum MenuScreen
{
	MENU_TITLE,    // The game's title with Play, Settings and Quit
	MENU_PLAY,     // The list of scenarios to pick from
	MENU_SETTINGS  // Sensitivity, DPI, field of view, vsync and crosshair
};

// What the Game needs to do after the menu has been updated this frame
enum MenuAction
{
	MENU_ACTION_NONE,
	MENU_ACTION_PLAY,              // Start the scenario in chosenScenario
	MENU_ACTION_QUIT,              // Close the game
	MENU_ACTION_SETTINGS_CHANGED,  // A setting changed: apply it and save settings.txt
	MENU_ACTION_CROSSHAIR_CHANGED  // The crosshair changed: as above, and load the new image
};

// One scenario the player can pick on the Play page
struct MenuScenario
{
	std::string name;        // e.g. "Bounce180"
	std::string description; // What kind of aiming it trains, e.g. "Clicking"
};

// The main menu. It is drawn with the Hud (panels for the buttons, text on top) over the arena.
//
// Each frame the Game calls update(), which works out which button the mouse is over and whether
// it was clicked, and adds the current page to the Hud to be drawn.
class Menu
{
public:
	MenuScreen screen = MENU_TITLE;

	// Every scenario that can be played, in the same order as the Game's levels.
	// The Game fills this in after loading the levels.
	std::vector<MenuScenario> scenarios;

	// The scenario the player clicked on (an index into scenarios), read by the Game on MENU_ACTION_PLAY
	int chosenScenario = 0;

	// screenWidth and screenHeight are the render resolution. Also finds every crosshair image.
	void init(int screenWidth, int screenHeight);

	// mouseX and mouseY: where the cursor is, in render pixels.
	// clicked: the left mouse button went down this frame. back: Escape went down this frame.
	MenuAction update(Hud& hud, Settings& settings, float mouseX, float mouseY, bool clicked, bool back);

private:
	int width = 1920;
	int height = 1080;

	// Every PNG in resources/crosshairs, so the settings page can step through them
	std::vector<std::string> crosshairFiles;

	// The mouse this frame, saved by update() so the buttons can check it
	float mouseX = 0.0f;
	float mouseY = 0.0f;
	bool clicked = false;

	// One page each
	MenuAction updateTitle(Hud& hud);
	MenuAction updatePlay(Hud& hud, bool back);
	MenuAction updateSettings(Hud& hud, Settings& settings, bool back);

	// The dark see-through background and the page heading, shared by every page
	void addBackground(Hud& hud);
	void addHeading(Hud& hud, std::string text);

	// Draws a button and returns true if it was clicked this frame.
	// The button lights up in the accent colour while the mouse is over it.
	bool button(Hud& hud, std::string text, float x, float y, float buttonWidth, float buttonHeight);

	// One row of the settings page: the name on the left, then < value > buttons.
	// Returns -1 if < was clicked, 1 if > was clicked, or 0 if neither.
	int settingRow(Hud& hud, std::string label, std::string value, float y);

	// True if the mouse is inside the rectangle
	bool mouseOver(float x, float y, float boxWidth, float boxHeight);

	// The y to give the Hud so text of this size sits in the middle of a box, top to bottom
	float centreTextY(float boxY, float boxHeight, float size);

	// The crosshair's file name without the folder or ".png", to show on the settings page
	std::string crosshairName(std::string filename);
};
