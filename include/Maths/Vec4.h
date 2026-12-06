#pragma once
#include "MathsCommon.h"

class Vec4
{
public:
	union
	{
		float v[4];
		struct { float x, y, z, w; };
	};

	Vec4()
	{
		v[0] = 0;
		v[1] = 0;
		v[2] = 0;
		v[3] = 0;
	}

	Vec4(float _x, float _y, float _z, float _w)
	{
		v[0] = _x;
		v[1] = _y;
		v[2] = _z;
		v[3] = _w;
	}

	Vec4 operator+(const Vec4& pVec) const
	{
		return Vec4(v[0] + pVec.v[0], v[1] + pVec.v[1], v[2] + pVec.v[2], v[3] + pVec.v[3]);
	}

	Vec4& operator+=(const Vec4& pVec)
	{
		v[0] += pVec.v[0];
		v[1] += pVec.v[1];
		v[2] += pVec.v[2];
		v[3] += pVec.v[3];
		return *this;
	}

	Vec4 operator-(const Vec4& pVec) const
	{
		return Vec4(v[0] - pVec.v[0], v[1] - pVec.v[1], v[2] - pVec.v[2], v[3] - pVec.v[3]);
	}

	Vec4& operator-=(const Vec4& pVec)
	{
		v[0] -= pVec.v[0];
		v[1] -= pVec.v[1];
		v[2] -= pVec.v[2];
		v[3] -= pVec.v[3];
		return *this;
	}

	Vec4 operator*(const Vec4& pVec) const
	{
		return Vec4(v[0] * pVec.v[0], v[1] * pVec.v[1], v[2] * pVec.v[2], v[3] * pVec.v[3]);
	}

	Vec4& operator*=(const Vec4& pVec)
	{
		v[0] *= pVec.v[0];
		v[1] *= pVec.v[1];
		v[2] *= pVec.v[2];
		v[3] *= pVec.v[3];
		return *this;
	}

	Vec4 operator/(const Vec4& pVec) const
	{
		return Vec4(v[0] / pVec.v[0], v[1] / pVec.v[1], v[2] / pVec.v[2], v[3] / pVec.v[3]);
	}

	Vec4& operator/=(const Vec4& pVec)
	{
		v[0] /= pVec.v[0];
		v[1] /= pVec.v[1];
		v[2] /= pVec.v[2];
		v[3] /= pVec.v[3];
		return *this;
	}

	Vec4 operator+(const float val) const
	{
		return Vec4(v[0] + val, v[1] + val, v[2] + val, v[3] + val);
	}

	Vec4& operator+=(const float val)
	{
		v[0] += val;
		v[1] += val;
		v[2] += val;
		v[3] += val;
		return *this;
	}

	Vec4 operator-(const float val) const
	{
		return Vec4(v[0] - val, v[1] - val, v[2] - val, v[3] - val);
	}

	Vec4& operator-=(const float val)
	{
		v[0] -= val;
		v[1] -= val;
		v[2] -= val;
		v[3] -= val;
		return *this;
	}

	Vec4 operator*(const float val) const
	{
		return Vec4(v[0] * val, v[1] * val, v[2] * val, v[3] * val);
	}

	Vec4& operator*=(const float val)
	{
		v[0] *= val;
		v[1] *= val;
		v[2] *= val;
		v[3] *= val;
		return *this;
	}

	Vec4 operator/(const float val) const
	{
		return Vec4(v[0] / val, v[1] / val, v[2] / val, v[3] / val);
	}

	Vec4& operator/=(const float val)
	{
		v[0] /= val;
		v[1] /= val;
		v[2] /= val;
		v[3] /= val;
		return *this;
	}

	Vec4 operator-() const
	{
		return Vec4(-v[0], -v[1], -v[2], -v[3]);
	}

	float length() const
	{
		return sqrtf(SQ(v[0]) + SQ(v[1]) + SQ(v[2]) + SQ(v[3]));
	}

	float lengthSq() const
	{
		return SQ(v[0]) + SQ(v[1]) + SQ(v[2]) + SQ(v[3]);
	}

	Vec4 normalize()
	{
		float len = 1.0f / sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
		return Vec4(x * len, y * len, z * len, w * len);
	}

	float normalize_GetLength()
	{
		float length = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2] + v[3] * v[3]);
		float len = 1.0f / length;
		v[0] *= len; v[1] *= len; v[2] *= len; v[3] *= len;
		return length;
	}

	float Dot(const Vec4& pVec) const
	{
		return v[0] * pVec.v[0] + v[1] * pVec.v[1] + v[2] * pVec.v[2] + v[3] * pVec.v[3];
	}

	// Perspective divide: p' = (x/w, y/w, z/w, 1/w)
	Vec4 divideW() const
	{
		return Vec4(x / w, y / w, z / w, 1.0f / w);
	}

	float Max() const
	{
		return max(max(x, y), max(z, w));
	}

	float Min() const
	{
		return min(min(x, y), min(z, w));
	}

	std::string toString() const
	{
		return "(" + std::to_string(x) + ", " + std::to_string(y) + ", " + std::to_string(z) + ", " + std::to_string(w) + ")";
	}

	void print() const
	{
		std::cout << toString() << std::endl;
	}
};

static float Dot(const Vec4& v1, const Vec4& v2)
{
	return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z + v1.w * v2.w;
}

static Vec4 Max(const Vec4& v1, const Vec4& v2)
{
	return Vec4(max(v1.v[0], v2.v[0]),
		max(v1.v[1], v2.v[1]),
		max(v1.v[2], v2.v[2]),
		max(v1.v[3], v2.v[3]));
}

static Vec4 Min(const Vec4& v1, const Vec4& v2)
{
	return Vec4(min(v1.v[0], v2.v[0]),
		min(v1.v[1], v2.v[1]),
		min(v1.v[2], v2.v[2]),
		min(v1.v[3], v2.v[3]));
}
