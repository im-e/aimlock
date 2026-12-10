#include "Game/Leaderboard.h"
#include <fstream>
#include <sstream>
#include <Windows.h>
#include <winhttp.h>

// WinHTTP comes with Windows, this tells the linker to use it
#pragma comment(lib, "winhttp.lib")

// Lower case copy of some text, so "controlsphere" matches "Controlsphere"
static std::string toLower(std::string text)
{
	for (int i = 0; i < text.size(); i++)
	{
		text[i] = (char)tolower((unsigned char)text[i]);
	}
	return text;
}

bool Leaderboard::load(std::string filename)
{
	boards.clear();

	std::ifstream file(filename);
	if (!file.is_open())
	{
		lastError = "No " + filename + " file, online scores are off";
		OutputDebugStringA((lastError + "\n").c_str());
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

		std::stringstream lineStream(line);
		BoardCodes codes;
		lineStream >> codes.scenario >> codes.privateCode >> codes.publicCode;

		// Skip lines that are missing a code, or still have the example text in them
		if (codes.publicCode.empty() || codes.privateCode == "PRIVATE_CODE" || codes.publicCode == "PUBLIC_CODE")
		{
			continue;
		}
		boards.push_back(codes);
	}
	return true;
}

Leaderboard::BoardCodes* Leaderboard::findBoard(std::string scenarioName)
{
	for (int i = 0; i < boards.size(); i++)
	{
		if (toLower(boards[i].scenario) == toLower(scenarioName))
		{
			return &boards[i];
		}
	}
	return nullptr;
}

bool Leaderboard::hasBoard(std::string scenarioName)
{
	return findBoard(scenarioName) != nullptr;
}

std::string Leaderboard::cleanName(std::string name)
{
	std::string cleaned;
	for (int i = 0; i < name.size() && cleaned.size() < 16; i++)
	{
		char letter = name[i];
		if (isalnum((unsigned char)letter) || letter == '-' || letter == '_')
		{
			cleaned += letter;
		}
		else if (letter == ' ')
		{
			cleaned += '_';
		}
	}
	return cleaned;
}

bool Leaderboard::uploadScore(std::string scenarioName, std::string playerName, int score, float accuracy)
{
	BoardCodes* board = findBoard(scenarioName);
	if (board == nullptr)
	{
		lastError = "No online board set up for " + scenarioName;
		return false;
	}

	std::string name = cleanName(playerName);
	if (name.empty())
	{
		lastError = "Type a name first";
		return false;
	}

	// dreamlo's add URL is /lb/PRIVATE/add/name/score/seconds.
	// We don't need the "seconds" number for time, so it holds the accuracy in tenths of a percent (87.5% -> 875).
	int accuracyTenths = (int)(accuracy * 10.0f + 0.5f);
	std::string path = "/lb/" + board->privateCode + "/add/" + name + "/" + std::to_string(score) + "/" + std::to_string(accuracyTenths);

	std::string response;
	if (!httpGet(path, response))
	{
		return false;
	}

	// dreamlo answers "OK" when the score was added
	if (response.substr(0, 2) != "OK")
	{
		lastError = "The leaderboard said: " + response.substr(0, 60);
		return false;
	}
	return true;
}

bool Leaderboard::downloadScores(std::string scenarioName, std::vector<LeaderboardEntry>& entries, int count)
{
	entries.clear();

	BoardCodes* board = findBoard(scenarioName);
	if (board == nullptr)
	{
		lastError = "No online board set up for " + scenarioName;
		return false;
	}

	// "pipe" asks for one score per line with the parts split by | characters, best score first:
	// name|score|seconds|text|date|index
	std::string response;
	if (!httpGet("/lb/" + board->publicCode + "/pipe/" + std::to_string(count), response))
	{
		return false;
	}

	std::stringstream lines(response);
	std::string line;
	while (std::getline(lines, line) && entries.size() < count)
	{
		// Split the line at each |
		std::vector<std::string> parts;
		std::stringstream lineStream(line);
		std::string part;
		while (std::getline(lineStream, part, '|'))
		{
			parts.push_back(part);
		}
		if (parts.size() < 3)
		{
			continue; // Not a score line (an empty board sends nothing)
		}

		LeaderboardEntry entry;
		entry.name = parts[0];
		entry.score = atoi(parts[1].c_str());
		entry.accuracy = atoi(parts[2].c_str()) / 10.0f; // Stored in tenths, see uploadScore
		entries.push_back(entry);
	}
	return true;
}

bool Leaderboard::httpGet(std::string path, std::string& response)
{
	response = "";

	// Open WinHTTP, connect to the website, and make a GET request for the page
	HINTERNET session = WinHttpOpen(L"aimlock", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY, WINHTTP_NO_PROXY_NAME, WINHTTP_NO_PROXY_BYPASS, 0);
	if (session == nullptr)
	{
		lastError = "Could not start WinHTTP";
		return false;
	}

	// Give up after a few seconds rather than freeze the game if the internet is down
	WinHttpSetTimeouts(session, 3000, 3000, 3000, 5000);

	// The free dreamlo boards use plain http (port 80)
	HINTERNET connection = WinHttpConnect(session, L"dreamlo.com", INTERNET_DEFAULT_HTTP_PORT, 0);
	std::wstring widePath(path.begin(), path.end());
	HINTERNET request = nullptr;
	if (connection != nullptr)
	{
		request = WinHttpOpenRequest(connection, L"GET", widePath.c_str(), nullptr, WINHTTP_NO_REFERER, WINHTTP_DEFAULT_ACCEPT_TYPES, 0);
	}

	bool ok = false;
	if (request != nullptr &&
		WinHttpSendRequest(request, WINHTTP_NO_ADDITIONAL_HEADERS, 0, WINHTTP_NO_REQUEST_DATA, 0, 0, 0) &&
		WinHttpReceiveResponse(request, nullptr))
	{
		// 200 means the page was found and sent
		DWORD statusCode = 0;
		DWORD size = sizeof(statusCode);
		WinHttpQueryHeaders(request, WINHTTP_QUERY_STATUS_CODE | WINHTTP_QUERY_FLAG_NUMBER, WINHTTP_HEADER_NAME_BY_INDEX,
			&statusCode, &size, WINHTTP_NO_HEADER_INDEX);

		// Read the answer a piece at a time until there is none left
		DWORD available = 0;
		while (WinHttpQueryDataAvailable(request, &available) && available > 0)
		{
			std::string piece(available, '\0');
			DWORD read = 0;
			if (!WinHttpReadData(request, &piece[0], available, &read))
			{
				break;
			}
			response += piece.substr(0, read);
		}

		if (statusCode == 200)
		{
			ok = true;
		}
		else
		{
			lastError = "The leaderboard website sent back error " + std::to_string(statusCode);
		}
	}
	else
	{
		lastError = "Could not reach the leaderboard (no internet?)";
	}

	// Close everything we opened, last first
	if (request != nullptr)
	{
		WinHttpCloseHandle(request);
	}
	if (connection != nullptr)
	{
		WinHttpCloseHandle(connection);
	}
	WinHttpCloseHandle(session);

	if (!ok)
	{
		OutputDebugStringA(("Leaderboard: " + lastError + "\n").c_str());
	}
	return ok;
}
