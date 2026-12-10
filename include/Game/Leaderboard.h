#pragma once
#include <string>
#include <vector>

// One row of an online leaderboard
struct LeaderboardEntry
{
	std::string name;
	int score = 0;
	float accuracy = 0.0f; // Percentage, 0 to 100
};

// Online leaderboards, one for each scenario, kept on dreamlo.com (a free leaderboard website, no account needed).
//
// Each dreamlo board has two codes:
//   - a private code, which can add scores
//   - a public code, which can only read them
// The codes are read from leaderboard.txt, so they are kept out of the code.
//
// Talking to the website uses WinHTTP, which comes with Windows. Each call waits for the website to
// answer (normally well under a second), so only call these between rounds, never every frame.
class Leaderboard
{
public:
	// The message from the last thing that went wrong, to show on screen (e.g. "No internet connection")
	std::string lastError;

	// Reads the board codes from the file. Each line is: scenario name, private code, public code.
	// Returns false if the file could not be opened.
	bool load(std::string filename);

	// True if leaderboard.txt has codes for this scenario
	bool hasBoard(std::string scenarioName);

	// Sends a score to the scenario's board. If the name is already on the board, dreamlo keeps the higher score.
	bool uploadScore(std::string scenarioName, std::string playerName, int score, float accuracy);

	// Gets the best scores on the scenario's board, highest first. count is how many to get (e.g. 10).
	bool downloadScores(std::string scenarioName, std::vector<LeaderboardEntry>& entries, int count);

	// Makes a name safe to send: keeps letters, numbers, - and _, turns spaces into _, and cuts it to 16 letters
	static std::string cleanName(std::string name);

private:
	// The two codes for one scenario's board
	struct BoardCodes
	{
		std::string scenario;
		std::string privateCode;
		std::string publicCode;
	};
	std::vector<BoardCodes> boards;

	// The codes for a scenario, or nullptr if there are none
	BoardCodes* findBoard(std::string scenarioName);

	// Asks dreamlo.com for a page, e.g. "/lb/CODE/pipe/10", and puts what it sends back into response
	bool httpGet(std::string path, std::string& response);
};
