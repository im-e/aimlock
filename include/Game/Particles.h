#pragma once
#include <vector>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/InstanceBuffer.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Maths/Vec3.h"
#include "Maths/Matrix.h"

// What the GPU gets for each particle (one instance). Must match the PARTICLE inputs in ParticleVS.hlsl.
struct ParticleInstance
{
	Vec3 position;    // Middle of the particle, in the world
	float size;       // Width in metres
	float colour[4];  // RGB, and A is how bright it still is (fades from 1 to 0 over its life)
};

// One spark, as the CPU moves it
class Particle
{
public:
	Vec3 position;
	Vec3 velocity;
	Vec3 colour;
	float life = 0.0f;    // Seconds left before it disappears
	float maxLife = 1.0f; // Seconds it lived for in total
	float size = 0.1f;    // Width in metres when it was made (it shrinks as it dies)
};

// A burst of glowing sparks when a target is destroyed.
//
// INSTANCED BILLBOARDS: every spark is the same small square (quad) mesh. Each spark's position, size and
// colour go into an InstanceBuffer, and they are all drawn in one DrawIndexedInstanced call.
// ParticleVS.hlsl turns each square to face the camera (a billboard), so a flat square always looks
// like a round spark from any direction. ParticlePS.hlsl makes it a soft glowing dot.
// They are drawn with ADDITIVE blending, so they light up whatever is behind them and don't need
// to be sorted back to front.
//
// The CPU moves the sparks (gravity, air drag, a little bounce off the floor) each frame.
class ParticleSystem
{
public:
	// Makes the quad mesh, the instance buffer, the shaders and the PSO
	void init(Core* core, PSOManager* psos, ShaderManager* shaders);

	// Throws count sparks out in every direction from position. colour is the target's colour.
	void burst(Vec3 position, Vec3 colour, int count = 28);

	// Moves the sparks and removes the ones whose life has run out
	void update(float dt);

	// Removes every spark (when a new round starts)
	void clear();

	// Draws every spark in one instanced draw call. view is the camera's view matrix,
	// used to find the camera's right and up directions for the billboards.
	void draw(Core* core, PSOManager* psos, ShaderManager* shaders, Matrix& viewProjection, Matrix& view);

private:
	std::vector<Particle> particles;
	Mesh quad;
	InstanceBuffer instances;
	bool loaded = false;
};
