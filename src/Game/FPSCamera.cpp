#include "Game/FPSCamera.h"

void FPSCamera::update(int mouseDeltaX, int mouseDeltaY)
{
	// Mouse right turns right, mouse up looks up (screen Y goes down, so subtract)
	yaw += mouseDeltaX * sensitivity;
	pitch -= mouseDeltaY * sensitivity;

	// Stop the player looking past straight up or straight down, otherwise the view flips over
	float maxPitch = 89.0f * (float)M_PI / 180.0f;
	if (pitch > maxPitch)
	{
		pitch = maxPitch;
	}
	if (pitch < -maxPitch)
	{
		pitch = -maxPitch;
	}
}

Vec3 FPSCamera::getForward()
{
	// Turn the yaw and pitch angles into a direction vector
	Vec3 forward;
	forward.x = cosf(pitch) * sinf(yaw);
	forward.y = sinf(pitch);
	forward.z = cosf(pitch) * cosf(yaw);
	return forward;
}

Matrix FPSCamera::getViewMatrix()
{
	Vec3 target = position + getForward();
	return Matrix::lookAt(position, target, Vec3(0.0f, 1.0f, 0.0f));
}
