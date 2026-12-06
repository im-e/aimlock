#pragma once
#define _USE_MATH_DEFINES
#include <cmath>

// _USE_MATH_DEFINES only works if it comes before the first <cmath>/<math.h> in a file,
// so make sure M_PI exists whatever the include order was
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#include <algorithm>
#include <iostream>
#include <string>

using std::max;
using std::min;

#define SQ(x) ((x) * (x))

template <typename T>
static T lerp(const T a, const T b, float t)
{
	return a * (1.0f - t) + (b * t);
}
