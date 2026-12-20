#pragma once
#include <vector>
#include <string>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Light.h"
#include "Graphics/InstanceBuffer.h"
#include "Maths/Vec3.h"
#include "Maths/Matrix.h"
#include "Maths/Collision.h"
#include "Game/Level.h"
#include "Game/Particles.h"

// The three kinds of scenario. Each level's "scenario" setting picks one.
enum ScenarioType
{
	SCENARIO_BOUNCE180,       // Clicking: 6-7 spheres bounce around a 180 degree field, click to destroy them
	SCENARIO_CONTROLSPHERE,   // Tracking: one small sphere that can't be destroyed glides round in circles, hold on it
	SCENARIO_MIMITS           // Switching: 7-8 spheres drift slowly, hold on one until it dies, then switch to the next
};

// One target sphere
class Target
{
public:
	Vec3 position;
	Vec3 velocity;
	float radius = 0.35f;

	// mimiTS: how much tracking it can take, in seconds, and where it spawned (it drifts around here)
	float health = 1.0f;
	Vec3 home;

	// Bounce180: how fast it leaves the floor on each bounce, how fast it moves sideways,
	// and the sideways velocity it is turning towards (it turns gradually, not instantly)
	float jumpSpeed = 6.0f;
	float moveSpeed = 2.0f;
	Vec3 desiredVelocity;
	bool wasOutsideField = false;

	// Controlsphere: it goes round in a circle, and the middle of the circle slowly glides to a goal point
	Vec3 circleCentre;
	Vec3 circleGoal;
	float circleAngle = 0.0f;      // Radians
	float circleDirection = 1.0f;  // 1 or -1, which way round it goes

	Matrix getWorldMatrix();
	BoundingSphere getSphere();
};

// Spawns the targets for a level, moves them the way the level's scenario says,
// checks the player's aim against them, and draws them all with instancing.
class TargetManager
{
public:
	std::vector<Target> targets;
	ScenarioType scenario = SCENARIO_BOUNCE180;

	// Score for clicking scenarios
	int shots = 0;
	int hits = 0;

	// Score for tracking scenarios: how long the mouse was held, and how much of that was on a target
	float timeHeld = 0.0f;
	float timeOnTarget = 0.0f;
	int kills = 0;

	Vec3 colour = Vec3(1.0f, 0.25f, 0.2f); // Bright red so targets stand out

	// Where the hit sparks go. The Game owns the particle system and sets this after init.
	// When a target is destroyed it bursts into sparks here.
	ParticleSystem* particles = nullptr;

	// Loads the instanced shader and makes the instance buffer. sphereMesh is the shared sphere (radius 1).
	void init(Core* core, PSOManager* psos, ShaderManager* shaders, Mesh* sphereMesh);

	// Picks the scenario from the level, removes all targets, spawns new ones and resets the score.
	// The level must stay in memory while it is being played (the Game keeps all levels loaded).
	void reset(Level& level);

	// Moves every target
	void update(float dt);

	// True if this scenario is played by clicking, false if it is played by holding the mouse on targets
	bool isClickingScenario();

	// Accuracy so far, as a percentage from 0 to 100.
	// Clicking: hits out of shots. Tracking and switching: time on a target out of the time the mouse was held.
	float getAccuracy();

	// Score for the round. Bounce180 and mimiTS: kills. Controlsphere: 100 points for each second on target.
	int getScore();

	// The scenario's name to show on screen, e.g. "Bounce180"
	std::string getScenarioName();

	// Clicking: fires one shot. If it hits a target before a wall, the target is destroyed and a new one spawns.
	void shoot(Ray ray);

	// Tracking: call every frame. While mouseHeld is true, time on target is counted and, in
	// mimiTS, the target being aimed at loses health.
	void track(Ray ray, bool mouseHeld, float dt);

	// Draws every target in one instanced draw call
	void draw(Core* core, PSOManager* psos, ShaderManager* shaders,
		Matrix& viewProjection, DirectionalLight& sun, Vec3& cameraPosition);

	// Shadow pass: draws every target into the shadow map in one instanced draw call, so they cast
	// shadows on the floor (which also helps judge how high a bouncing target is)
	void drawShadow(Core* core, PSOManager* psos, ShaderManager* shaders, Matrix& sunViewProjection);

private:
	Mesh* mesh = nullptr;
	InstanceBuffer instances;
	Level* level = nullptr;
	bool wasHeld = false;

	void spawnTarget();

	// Sparks where a target was destroyed (does nothing if particles hasn't been set)
	void burstAt(Vec3 position);

	// Movement for each scenario
	void updateBounce(Target& target, float dt);
	void updateControlsphere(Target& target, float dt);
	void updateDrift(Target& target, float dt);

	// Bounce180: keeps a target inside the spawn field (its angle and distance from the player)
	void keepInsideField(Target& target);

	// Bounce180: bounces a target off any wall or ceiling it has gone into
	void bounceOffColliders(Target& target);

	// The closest target the ray hits before it hits a wall. Returns its index, or -1 for none.
	int findTargetHit(Ray& ray);

	// Sideways direction for the player (right when facing the way the level says)
	Vec3 getPlayerRight();
};
