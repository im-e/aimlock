#pragma once
#include "Vec3.h"
#include "Matrix.h"

class Quaternion
{
public:
	union {
		struct {
			float a;
			float b;
			float c;
			float d;
		};
		float q[4];
	};

	Quaternion()
	{
		a = 0;
		b = 0;
		c = 0;
		d = 1.0f;
	}

	Quaternion(float _a, float _b, float _c, float _d)
	{
		a = _a;
		b = _b;
		c = _c;
		d = _d;
	}

	float magnitude() const
	{
		return sqrtf(SQ(a) + SQ(b) + SQ(c) + SQ(d));
	}

	Quaternion normalize() const
	{
		float len = magnitude();
		return Quaternion(a / len, b / len, c / len, d / len);
	}

	Quaternion conjugate() const
	{
		return Quaternion(-a, -b, -c, d);
	}

	Quaternion inverse() const
	{
		float len = magnitude();
		Quaternion qc = conjugate();
		return Quaternion(qc.a / len, qc.b / len, qc.c / len, qc.d / len);
	}

	Quaternion operator*(const Quaternion& q2) const
	{
		return Quaternion(
			(d * q2.a) + (a * q2.d) + (b * q2.c) - (c * q2.b),
			(d * q2.b) - (a * q2.c) + (b * q2.d) + (c * q2.a),
			(d * q2.c) + (a * q2.b) - (b * q2.a) + (c * q2.d),
			(d * q2.d) - (a * q2.a) - (b * q2.b) - (c * q2.c));
	}

	Quaternion operator-() const
	{
		return Quaternion(-a, -b, -c, -d);
	}

	static Quaternion fromAxisAngle(Vec3 v, float theta)
	{
		float c = cosf(theta / 2.0f);
		float s = sinf(theta / 2.0f);
		return Quaternion(v.x * s, v.y * s, v.z * s, c);
	}

	static float Dot(const Quaternion& q1, const Quaternion& q2)
	{
		return (q1.d * q2.d) + (q1.a * q2.a) + (q1.b * q2.b) + (q1.c * q2.c);
	}

	static Quaternion slerp(Quaternion q1, Quaternion q2, float t)
	{
		float dp = Dot(q1, q2);
		if (dp < 0)
		{
			q2 = -q2;
			dp = -dp;
		}
		// If the rotations are (almost) the same, theta is ~0 and sin(theta) would divide by zero,
		// so just lerp between them and normalize
		if (dp > 0.9995f)
		{
			return Quaternion(
				q1.a + ((q2.a - q1.a) * t),
				q1.b + ((q2.b - q1.b) * t),
				q1.c + ((q2.c - q1.c) * t),
				q1.d + ((q2.d - q1.d) * t)).normalize();
		}
		float theta = acosf(dp);
		float w1 = sinf(theta * (1.0f - t)) / sinf(theta);
		float w2 = sinf(theta * t) / sinf(theta);
		return Quaternion(
			(q1.a * w1) + (q2.a * w2),
			(q1.b * w1) + (q2.b * w2),
			(q1.c * w1) + (q2.c * w2),
			(q1.d * w1) + (q2.d * w2));
	}

	Vec3 rotate(const Vec3& p) const
	{
		Quaternion pq(p.x, p.y, p.z, 0);
		Quaternion result = (*this) * pq * conjugate();
		return Vec3(result.a, result.b, result.c);
	}

	Matrix toMatrix() {
		float aa = a * a, ab = a * b, ac = a * c;
		float bb = b * b, bc = b * c, cc = c * c;
		float da = d * a, db = d * b, dc = d * c;
		Matrix m;
		m[0] = 1 - 2 * (bb + cc); m[1] = 2 * (ab - dc); m[2] = 2 * (ac + db); m[3] = 0;
		m[4] = 2 * (ab + dc); m[5] = 1 - 2 * (aa + cc); m[6] = 2 * (bc - da); m[7] = 0;
		m[8] = 2 * (ac - db); m[9] = 2 * (bc + da); m[10] = 1 - 2 * (aa + bb); m[11] = 0;
		m[12] = m[13] = m[14] = 0; m[15] = 1;
		return m;
	}
};
