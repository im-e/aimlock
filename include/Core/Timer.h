#pragma once
#include <Windows.h>

// Frame timer: dt() returns seconds since the last call (same idea as GamesEngineeringBase's Timer)
class Timer
{
public:
	LARGE_INTEGER freq;
	LARGE_INTEGER start;

	Timer()
	{
		QueryPerformanceFrequency(&freq);
		QueryPerformanceCounter(&start);
	}

	float dt()
	{
		LARGE_INTEGER now;
		QueryPerformanceCounter(&now);
		float time = (float)(now.QuadPart - start.QuadPart) / (float)freq.QuadPart;
		start = now;
		return time;
	}
};
