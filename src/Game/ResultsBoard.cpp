#include "Game/ResultsBoard.h"

// The longest name we let the player type (the leaderboard cuts names to 16 letters anyway)
static const int MAX_NAME_LENGTH = 16;

// How many scores to show
static const int TOP_SCORE_COUNT = 10;

// Writes a number with one decimal place, e.g. 87.5
static std::string oneDecimalPlace(float value)
{
	int tenths = (int)(value * 10.0f + 0.5f);
	return std::to_string(tenths / 10) + "." + std::to_string(tenths % 10);
}

void ResultsBoard::init(std::string codesFile)
{
	leaderboard.load(codesFile);
}

void ResultsBoard::roundFinished(std::string scenarioName, int newScore, float newAccuracy)
{
	scenario = scenarioName;
	score = newScore;
	accuracy = newAccuracy;
	topScores.clear();
	message = "";

	// No codes for this scenario: nothing to upload to, so just show the normal results
	if (!leaderboard.hasBoard(scenario))
	{
		typing = false;
		message = "Online scores are off (add board codes to leaderboard.txt)";
		return;
	}

	// Show the board as it is now, then let the player type their name
	if (!leaderboard.downloadScores(scenario, topScores, TOP_SCORE_COUNT))
	{
		message = leaderboard.lastError;
	}
	typing = true;
}

void ResultsBoard::update(std::string typed)
{
	if (!typing)
	{
		return;
	}

	for (int i = 0; i < typed.size(); i++)
	{
		char letter = typed[i];

		if (letter == '\r')
		{
			// Enter: upload, or skip if no name was typed
			typing = false;
			if (playerName.empty())
			{
				message = "Score not uploaded";
			}
			else
			{
				upload();
			}
			return;
		}
		else if (letter == '\b')
		{
			// Backspace: remove the last letter
			if (!playerName.empty())
			{
				playerName.pop_back();
			}
		}
		else if (letter >= 32 && letter <= 126 && playerName.size() < MAX_NAME_LENGTH)
		{
			// A normal letter, number or symbol. cleanName makes it safe before it is sent.
			playerName += letter;
		}
	}
}

void ResultsBoard::upload()
{
	if (!leaderboard.uploadScore(scenario, playerName, score, accuracy))
	{
		message = leaderboard.lastError;
		return;
	}
	message = "Score uploaded as " + Leaderboard::cleanName(playerName) + "!";

	// Download the board again so the new score shows up in the list
	if (!leaderboard.downloadScores(scenario, topScores, TOP_SCORE_COUNT))
	{
		message = leaderboard.lastError;
	}
}

void ResultsBoard::stopTyping()
{
	typing = false;
}

bool ResultsBoard::isTyping()
{
	return typing;
}

void ResultsBoard::addText(Hud& hud, float centreX, float nameY, float listX, float listY)
{
	// Name box, or the message about the upload once it is done
	if (typing)
	{
		hud.addTextCentred("Name: " + playerName + "_", centreX, nameY, 48.0f);
		hud.addTextCentred("Enter to upload, empty name skips", centreX, nameY + 60.0f, 32.0f);
	}
	else if (!message.empty())
	{
		hud.addTextCentred(message, centreX, nameY, 32.0f);
	}

	// The online top 10, if there is a board for this scenario
	if (!leaderboard.hasBoard(scenario))
	{
		return;
	}
	// A see-through dark panel behind the list so it is easy to read over the arena
	hud.addPanel(listX - 25.0f, listY - 20.0f, 550.0f, 90.0f + TOP_SCORE_COUNT * 40.0f, 0.0f, 0.0f, 0.0f, 0.55f);

	hud.addText("ONLINE TOP " + std::to_string(TOP_SCORE_COUNT), listX, listY, 40.0f);
	if (topScores.empty())
	{
		hud.addText("No scores yet", listX, listY + 60.0f, 32.0f);
		return;
	}
	for (int i = 0; i < topScores.size(); i++)
	{
		// Rank, name, score and accuracy in columns
		float y = listY + 60.0f + i * 40.0f;
		hud.addText(std::to_string(i + 1) + ".", listX, y, 32.0f);
		hud.addText(topScores[i].name, listX + 50.0f, y, 32.0f);
		hud.addText(std::to_string(topScores[i].score), listX + 320.0f, y, 32.0f);
		hud.addText(oneDecimalPlace(topScores[i].accuracy) + "%", listX + 420.0f, y, 32.0f);
	}
}
