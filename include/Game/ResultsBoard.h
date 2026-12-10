#pragma once
#include <string>
#include <vector>
#include "Game/Leaderboard.h"
#include "Game/Hud.h"

// The online part of the results screen: the player types their name, presses Enter to upload
// their score, and the scenario's online top 10 is shown next to their results.
//
// How the Game uses it:
//   - init once at start up
//   - roundFinished when the clock runs out
//   - update every frame while the results are showing, with the letters typed that frame
//   - addText when drawing the results
class ResultsBoard
{
public:
	// Talks to the website. Public so other screens (e.g. a menu) can download scores too.
	Leaderboard leaderboard;

	// The name the player typed last time, so after the first round they only need to press Enter
	std::string playerName;

	// Reads the board codes from the file (leaderboard.txt)
	void init(std::string codesFile);

	// Call once when a round ends. Gets the current top 10 and lets the player type their name.
	void roundFinished(std::string scenarioName, int score, float accuracy);

	// Call every frame while the results are showing. typed is the letters typed since last frame
	// (Enter comes through as '\r' and backspace as '\b').
	void update(std::string typed);

	// True while the player is typing their name. The Game should ignore its own hotkeys (R, 1, 2, 3)
	// while this is true, so typing a name doesn't restart the round.
	bool isTyping();

	// Stops the name box without uploading (when a new round starts, or the player leaves to the menu)
	void stopTyping();

	// Puts the name box at (centreX, nameY) and the top 10 list with its top left at (listX, listY)
	void addText(Hud& hud, float centreX, float nameY, float listX, float listY);

private:
	std::string scenario;
	int score = 0;
	float accuracy = 0.0f;

	bool typing = false;
	std::string message; // e.g. "Score uploaded!" or what went wrong
	std::vector<LeaderboardEntry> topScores;

	void upload();
};
