#pragma once
#include "MathsCommon.h"

class Colour
{
public:
	float r;
	float g;
	float b;
	float a;

	Colour()
	{
		r = 0;
		g = 0;
		b = 0;
		a = 1.0f;
	}

	Colour(float _r, float _g, float _b, float _a = 1.0f)
	{
		r = _r;
		g = _g;
		b = _b;
		a = _a;
	}

	Colour(unsigned char _r, unsigned char _g, unsigned char _b, unsigned char _a = 255)
	{
		r = _r / 255.0f;
		g = _g / 255.0f;
		b = _b / 255.0f;
		a = _a / 255.0f;
	}

	Colour operator+(const Colour& colour) const
	{
		return Colour(r + colour.r, g + colour.g, b + colour.b, a + colour.a);
	}

	Colour operator*(const Colour& colour) const
	{
		return Colour(r * colour.r, g * colour.g, b * colour.b, a * colour.a);
	}

	Colour operator*(const float a) const
	{
		return Colour(r * a, g * a, b * a, this->a * a);
	}

	Colour operator/(const float a) const
	{
		return Colour(r / a, g / a, b / a, this->a / a);
	}
};
