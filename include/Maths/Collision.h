#pragma once
#include <cmath>
#include "Maths/Vec3.h"
#include "Maths/Matrix.h"

// A ray is a start point and a direction. A shot is a ray from the camera in the direction it is looking.
// Any point on the ray is origin + direction * t, where t is how far along the ray it is.
class Ray
{
public:
	Vec3 origin;
	Vec3 direction; // Kept at length 1, so t is a distance in metres

	Ray()
	{
	}

	Ray(Vec3 rayOrigin, Vec3 rayDirection)
	{
		origin = rayOrigin;
		direction = rayDirection.normalize();
	}

	Vec3 at(float t)
	{
		return origin + direction * t;
	}
};

// Axis aligned bounding box: a box that is not rotated, stored as its lowest corner (min) and highest corner (max).
class AABB
{
public:
	Vec3 min;
	Vec3 max;

	AABB()
	{
	}

	AABB(Vec3 boxMin, Vec3 boxMax)
	{
		min = boxMin;
		max = boxMax;
	}

	// Makes a box from its centre and half its width, height and depth
	static AABB fromCentre(Vec3 centre, Vec3 halfSize)
	{
		return AABB(centre - halfSize, centre + halfSize);
	}

	// True if the point is inside the box
	bool contains(Vec3 point)
	{
		return point.x >= min.x && point.x <= max.x &&
			point.y >= min.y && point.y <= max.y &&
			point.z >= min.z && point.z <= max.z;
	}

	// True if the two boxes overlap. They overlap only if they overlap on all three axes.
	bool overlaps(AABB& other)
	{
		return min.x <= other.max.x && max.x >= other.min.x &&
			min.y <= other.max.y && max.y >= other.min.y &&
			min.z <= other.max.z && max.z >= other.min.z;
	}

	// Ray vs box using the slab method.
	// The box is the space between two flat "slabs" on each axis (min.x to max.x, and so on).
	// For each axis work out where the ray enters and leaves that slab. The ray hits the box
	// if the latest entry is before the earliest exit.
	// If it hits, t is set to how far along the ray the hit is (0 if the ray starts inside the box).
	bool rayIntersect(Ray& ray, float& t)
	{
		float tEnter = -1000000.0f;
		float tExit = 1000000.0f;

		for (int axis = 0; axis < 3; axis++)
		{
			float origin = ray.origin.v[axis];
			float direction = ray.direction.v[axis];

			if (fabsf(direction) < 0.000001f)
			{
				// The ray runs parallel to this slab, so it misses unless it starts between the two sides
				if (origin < min.v[axis] || origin > max.v[axis])
				{
					return false;
				}
				continue;
			}

			float t1 = (min.v[axis] - origin) / direction;
			float t2 = (max.v[axis] - origin) / direction;
			if (t1 > t2)
			{
				// Make t1 the entry and t2 the exit, whichever way the ray is going
				float temp = t1;
				t1 = t2;
				t2 = temp;
			}

			if (t1 > tEnter)
			{
				tEnter = t1;
			}
			if (t2 < tExit)
			{
				tExit = t2;
			}
			if (tEnter > tExit)
			{
				return false; // Left one slab before entering another, so it missed
			}
		}

		if (tExit < 0.0f)
		{
			return false; // The box is behind the ray
		}

		if (tEnter < 0.0f)
		{
			t = 0.0f; // Started inside the box
		}
		else
		{
			t = tEnter;
		}
		return true;
	}
};

// Oriented bounding box: a box that can be rotated.
// Stored as its centre, half size, and the three directions its sides face (its own X, Y and Z axes).
class OBB
{
public:
	Vec3 centre;
	Vec3 halfSize;
	Vec3 axes[3];

	OBB()
	{
		axes[0] = Vec3(1.0f, 0.0f, 0.0f);
		axes[1] = Vec3(0.0f, 1.0f, 0.0f);
		axes[2] = Vec3(0.0f, 0.0f, 1.0f);
	}

	// rotation is a rotation matrix (no translation or scale), e.g. Matrix::rotateY(angle)
	OBB(Vec3 boxCentre, Vec3 boxHalfSize, Matrix rotation)
	{
		centre = boxCentre;
		halfSize = boxHalfSize;
		// Rotating the world X, Y and Z directions gives the box's own axes
		axes[0] = rotation.mulVec(Vec3(1.0f, 0.0f, 0.0f));
		axes[1] = rotation.mulVec(Vec3(0.0f, 1.0f, 0.0f));
		axes[2] = rotation.mulVec(Vec3(0.0f, 0.0f, 1.0f));
	}

	// Ray vs rotated box. Move the ray into the box's own space, where the box is just an AABB
	// around (0, 0, 0), then use the AABB test. Dotting with each axis gives the position along that axis.
	// The axes are length 1 and at right angles, so t comes out the same as in world space.
	bool rayIntersect(Ray& ray, float& t)
	{
		Vec3 offset = ray.origin - centre;

		Ray localRay;
		localRay.origin = Vec3(Dot(offset, axes[0]), Dot(offset, axes[1]), Dot(offset, axes[2]));
		localRay.direction = Vec3(Dot(ray.direction, axes[0]), Dot(ray.direction, axes[1]), Dot(ray.direction, axes[2]));

		AABB localBox(-halfSize, halfSize);
		return localBox.rayIntersect(localRay, t);
	}
};

// Bounding sphere: a centre and a radius. Used for the round targets.
class BoundingSphere
{
public:
	Vec3 centre;
	float radius = 1.0f;

	BoundingSphere()
	{
	}

	BoundingSphere(Vec3 sphereCentre, float sphereRadius)
	{
		centre = sphereCentre;
		radius = sphereRadius;
	}

	// The smallest AABB that fits around the sphere
	AABB getAABB()
	{
		return AABB::fromCentre(centre, Vec3(radius, radius, radius));
	}

	// Ray vs sphere. A point on the ray is origin + direction * t. It is on the sphere when its
	// distance from the centre is the radius. Writing that out gives t*t + 2*b*t + c = 0
	// (direction has length 1), which is solved with the quadratic formula.
	bool rayIntersect(Ray& ray, float& t)
	{
		Vec3 offset = ray.origin - centre;
		float b = Dot(offset, ray.direction);
		float c = Dot(offset, offset) - radius * radius;

		float discriminant = b * b - c;
		if (discriminant < 0.0f)
		{
			return false; // No real answer, so the ray misses
		}

		float root = sqrtf(discriminant);
		float tEnter = -b - root;
		float tExit = -b + root;

		if (tExit < 0.0f)
		{
			return false; // The sphere is behind the ray
		}

		if (tEnter < 0.0f)
		{
			t = 0.0f; // Started inside the sphere
		}
		else
		{
			t = tEnter;
		}
		return true;
	}
};
