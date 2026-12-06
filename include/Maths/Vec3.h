#pragma once
#include "MathsCommon.h"

class Vec3
{
public:
	union
	{
		float v[3];
		struct { float x, y, z; };
	};

	Vec3()
	{
		v[0] = 0;
		v[1] = 0;
		v[2] = 0;
	}

	Vec3(float _x, float _y, float _z)
	{
		v[0] = _x;
		v[1] = _y;
		v[2] = _z;
	}

	Vec3 operator+(const Vec3& pVec) const
	{
		return Vec3(v[0] + pVec.v[0], v[1] + pVec.v[1], v[2] + pVec.v[2]);
	}

	Vec3& operator+=(const Vec3& pVec)
	{
		v[0] += pVec.v[0];
		v[1] += pVec.v[1];
		v[2] += pVec.v[2];
		return *this;
	}

	Vec3 operator-(const Vec3& pVec) const
	{
		return Vec3(v[0] - pVec.v[0], v[1] - pVec.v[1], v[2] - pVec.v[2]);
	}

	Vec3& operator-=(const Vec3& pVec)
	{
		v[0] -= pVec.v[0];
		v[1] -= pVec.v[1];
		v[2] -= pVec.v[2];
		return *this;
	}

	Vec3 operator*(const Vec3& pVec) const
	{
		return Vec3(v[0] * pVec.v[0], v[1] * pVec.v[1], v[2] * pVec.v[2]);
	}

	Vec3& operator*=(const Vec3& pVec)
	{
		v[0] *= pVec.v[0];
		v[1] *= pVec.v[1];
		v[2] *= pVec.v[2];
		return *this;
	}

	Vec3 operator/(const Vec3& pVec) const
	{
		return Vec3(v[0] / pVec.v[0], v[1] / pVec.v[1], v[2] / pVec.v[2]);
	}

	Vec3& operator/=(const Vec3& pVec)
	{
		v[0] /= pVec.v[0];
		v[1] /= pVec.v[1];
		v[2] /= pVec.v[2];
		return *this;
	}

	Vec3 operator+(const float val) const
	{
		return Vec3(v[0] + val, v[1] + val, v[2] + val);
	}

	Vec3& operator+=(const float val)
	{
		v[0] += val;
		v[1] += val;
		v[2] += val;
		return *this;
	}

	Vec3 operator-(const float val) const
	{
		return Vec3(v[0] - val, v[1] - val, v[2] - val);
	}

	Vec3& operator-=(const float val)
	{
		v[0] -= val;
		v[1] -= val;
		v[2] -= val;
		return *this;
	}

	Vec3 operator*(const float val) const
	{
		return Vec3(v[0] * val, v[1] * val, v[2] * val);
	}

	Vec3& operator*=(const float val)
	{
		v[0] *= val;
		v[1] *= val;
		v[2] *= val;
		return *this;
	}

	Vec3 operator/(const float val) const
	{
		return Vec3(v[0] / val, v[1] / val, v[2] / val);
	}

	Vec3& operator/=(const float val)
	{
		v[0] /= val;
		v[1] /= val;
		v[2] /= val;
		return *this;
	}

	Vec3 operator-() const
	{
		return Vec3(-v[0], -v[1], -v[2]);
	}

	float length() const
	{
		return sqrtf(SQ(v[0]) + SQ(v[1]) + SQ(v[2]));
	}

	float lengthSq() const
	{
		return SQ(v[0]) + SQ(v[1]) + SQ(v[2]);
	}

	Vec3 normalize()
	{
		float len = 1.0f / sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
		return Vec3(x * len, y * len, z * len);
	}

	float normalize_GetLength()
	{
		float length = sqrtf(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
		float len = 1.0f / length;
		v[0] *= len; v[1] *= len; v[2] *= len;
		return length;
	}

	float Dot(const Vec3& pVec) const
	{
		return v[0] * pVec.v[0] + v[1] * pVec.v[1] + v[2] * pVec.v[2];
	}

	Vec3 Cross(const Vec3& v1)
	{
		return Vec3(v1.v[1] * v[2] - v1.v[2] * v[1],
			v1.v[2] * v[0] - v1.v[0] * v[2],
			v1.v[0] * v[1] - v1.v[1] * v[0]);
	}

	float Max() const
	{
		return max(x, max(y, z));
	}

	float Min() const
	{
		return min(x, min(y, z));
	}

	std::string toString() const
	{
		return "(" + std::to_string(x) + ", " + std::to_string(y) + ", " + std::to_string(z) + ")";
	}

	void print() const
	{
		std::cout << toString() << std::endl;
	}
};

static float Dot(const Vec3& v1, const Vec3& v2)
{
	return v1.x * v2.x + v1.y * v2.y + v1.z * v2.z;
}

static Vec3 Max(const Vec3& v1, const Vec3& v2)
{
	return Vec3(max(v1.v[0], v2.v[0]),
		max(v1.v[1], v2.v[1]),
		max(v1.v[2], v2.v[2]));
}

static Vec3 Min(const Vec3& v1, const Vec3& v2)
{
	return Vec3(min(v1.v[0], v2.v[0]),
		min(v1.v[1], v2.v[1]),
		min(v1.v[2], v2.v[2]));
}
