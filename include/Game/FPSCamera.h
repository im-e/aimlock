#pragma once
#include "Maths/Vec3.h"
#include "Maths/Matrix.h"

// First person camera that only looks around with the mouse.
// It stays in one place (no WASD) because the player only aims in an aim trainer.
class FPSCamera
{
public:
	Vec3 position = Vec3(0.0f, 1.7f, 0.0f); // Roughly eye height above the floor
	float yaw = 0.0f;    // Left/right angle in radians (0 = looking down +Z)
	float pitch = 0.0f;  // Up/down angle in radians
	float sensitivity = 0.002f; // Radians turned per mouse count. The Game sets it from the cm/360 setting.

	// Turns the camera by how far the mouse moved this frame (in raw mouse counts)
	void update(int mouseDeltaX, int mouseDeltaY);

	// The direction the camera is looking in
	Vec3 getForward();

	Matrix getViewMatrix();
};
