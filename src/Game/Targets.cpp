#include "Game/Targets.h"
#include <string>
#include <cstdlib>

// Most targets alive at once. The instance buffer is made this big.
static const int MAX_TARGETS = 256;

static const float GRAVITY = 9.8f;            // Metres per second per second, for Bounce180
static const float TURN_ACCELERATION = 4.0f;  // Bounce180: how quickly a target can change its sideways velocity (m/s per second)
static const float TURN_MARGIN = 1.5f;        // Bounce180: start turning this many metres before the near/far edge of the field
static const float TURN_MARGIN_DEGREES = 10.0f; // Bounce180: start turning this many degrees before the left/right edge
static const float CIRCLE_RADIUS = 1.2f;      // Controlsphere: size of the circle it moves round
static const float CIRCLE_SPEED = 1.3f;       // Controlsphere: radians per second round the circle
static const float GLIDE_SPEED = 0.9f;        // Controlsphere: metres per second the circle drifts
static const float DRIFT_RANGE = 1.0f;        // VoxTargetSwitch: how far a target drifts from where it spawned

// A random number between min and max
static float randomRange(float min, float max)
{
	return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

// ---------------------------------------------------------------
// Target
// ---------------------------------------------------------------

Matrix Target::getWorldMatrix()
{
	// The sphere mesh has radius 1, so scaling by the radius makes it the right size
	return Matrix::translation(position).mul(Matrix::scaling(Vec3(radius, radius, radius)));
}

BoundingSphere Target::getSphere()
{
	return BoundingSphere(position, radius);
}

// ---------------------------------------------------------------
// TargetManager: setup
// ---------------------------------------------------------------

void TargetManager::init(Core* core, PSOManager* psos, ShaderManager* shaders, Mesh* sphereMesh)
{
	mesh = sphereMesh;
	instances.init(core, MAX_TARGETS);

	// Instanced vertex shader with the normal lit pixel shader
	shaders->load(core, "LitInstanced", "resources/shaders/LitInstancedVS.hlsl", "resources/shaders/LitPS.hlsl");
	psos->createPSO(core, "LitInstanced", shaders->find("LitInstanced")->vertexShader,
		shaders->find("LitInstanced")->pixelShader, InstanceBuffer::getLayout());
}

void TargetManager::reset(Level& newLevel)
{
	level = &newLevel;

	if (level->scenario == "Controlsphere")
	{
		scenario = SCENARIO_CONTROLSPHERE;
	}
	else if (level->scenario == "VoxTargetSwitch")
	{
		scenario = SCENARIO_VOXTARGETSWITCH;
	}
	else
	{
		scenario = SCENARIO_BOUNCE180;
	}

	targets.clear();
	shots = 0;
	hits = 0;
	timeHeld = 0.0f;
	timeOnTarget = 0.0f;
	kills = 0;
	wasHeld = false;

	// Pick how many targets this round has, between targetCount and targetCountMax
	int count = level->targetCount;
	if (level->targetCountMax > level->targetCount)
	{
		count += rand() % (level->targetCountMax - level->targetCount + 1);
	}

	for (int i = 0; i < count && i < MAX_TARGETS; i++)
	{
		spawnTarget();
	}
}

Vec3 TargetManager::getPlayerRight()
{
	// Forward is (sin(yaw), 0, cos(yaw)), so right is (cos(yaw), 0, -sin(yaw))
	float yaw = level->playerYaw * (float)M_PI / 180.0f;
	return Vec3(cosf(yaw), 0.0f, -sinf(yaw));
}

void TargetManager::spawnTarget()
{
	if (level == nullptr)
	{
		return;
	}

	Target target;
	target.radius = level->targetSize;
	target.health = level->targetHealth;

	// Try a few random spots in the field. If they all overlap another target, use the last one anyway.
	for (int attempt = 0; attempt < 20; attempt++)
	{
		target.position = level->randomFieldPoint();

		bool overlapping = false;
		AABB newBox = AABB::fromCentre(target.position, Vec3(target.radius * 2.0f, target.radius * 2.0f, target.radius * 2.0f));
		for (int i = 0; i < targets.size(); i++)
		{
			AABB otherBox = targets[i].getSphere().getAABB();
			if (newBox.overlaps(otherBox))
			{
				overlapping = true;
				break;
			}
		}

		if (!overlapping)
		{
			break;
		}
	}

	target.home = target.position;

	if (scenario == SCENARIO_BOUNCE180)
	{
		// Each target jumps a slightly different height (2 to 3.5 metres). From v*v = 2*g*h.
		float jumpHeight = randomRange(2.0f, 3.5f);
		target.jumpSpeed = sqrtf(2.0f * GRAVITY * jumpHeight);

		// Move sideways across the field, left or right, plus a little towards or away from the player
		Vec3 right = getPlayerRight();
		Vec3 forward = Vec3(-right.z, 0.0f, right.x);
		float sideSpeed = randomRange(1.5f, 3.5f);
		if (rand() % 2 == 0)
		{
			sideSpeed = -sideSpeed;
		}
		target.velocity = right * sideSpeed + forward * randomRange(-0.8f, 0.8f);
		target.moveSpeed = target.velocity.length();
		target.desiredVelocity = target.velocity; // Happy going this way until it reaches the edge of the field

		// Start part way through a jump, so they don't all bounce at the same time
		target.velocity.y = randomRange(-target.jumpSpeed, target.jumpSpeed);
	}
	else if (scenario == SCENARIO_CONTROLSPHERE)
	{
		target.circleCentre = target.position;
		target.circleGoal = level->randomFieldPoint();
		target.circleAngle = randomRange(0.0f, 2.0f * (float)M_PI);
		if (rand() % 2 == 0)
		{
			target.circleDirection = -1.0f; // Go round the other way
		}
	}
	else if (scenario == SCENARIO_VOXTARGETSWITCH)
	{
		// Very slow sideways drift, left or right
		float driftSpeed = randomRange(0.15f, 0.4f);
		if (rand() % 2 == 0)
		{
			driftSpeed = -driftSpeed;
		}
		target.velocity = getPlayerRight() * driftSpeed;
	}

	targets.push_back(target);
}

// ---------------------------------------------------------------
// TargetManager: movement
// ---------------------------------------------------------------

void TargetManager::update(float dt)
{
	if (level == nullptr)
	{
		return;
	}

	for (int i = 0; i < targets.size(); i++)
	{
		if (scenario == SCENARIO_BOUNCE180)
		{
			updateBounce(targets[i], dt);
		}
		else if (scenario == SCENARIO_CONTROLSPHERE)
		{
			updateControlsphere(targets[i], dt);
		}
		else
		{
			updateDrift(targets[i], dt);
		}
	}
}

void TargetManager::updateBounce(Target& target, float dt)
{
	// Gravity pulls it down, then move it
	target.velocity.y -= GRAVITY * dt;
	target.position += target.velocity * dt;

	// Hit the floor (its top is at y = 0): put it back on the floor and jump up again
	if (target.position.y - target.radius < 0.0f)
	{
		target.position.y = target.radius;
		target.velocity.y = target.jumpSpeed;
	}

	// Never let it come closer to the player than the near edge of the field. Turning is gradual, so a fast
	// target could otherwise cut inside the edge before it has turned round. If it is too close, put it back
	// on the edge and take away the part of its velocity that was heading towards the player.
	float flatDistance = 0.0f;
	float flatAngle = 0.0f;
	level->getFieldAngleAndDistance(target.position, flatAngle, flatDistance);
	if (flatDistance < level->spawnDistanceMin && flatDistance > 0.0f)
	{
		Vec3 away = target.position - level->playerSpawn;
		away.y = 0.0f;
		away = away.normalize();
		target.position.x = level->playerSpawn.x + away.x * level->spawnDistanceMin;
		target.position.z = level->playerSpawn.z + away.z * level->spawnDistanceMin;

		float towardsPlayer = -(target.velocity.x * away.x + target.velocity.z * away.z);
		if (towardsPlayer > 0.0f)
		{
			target.velocity.x += away.x * towardsPlayer;
			target.velocity.z += away.z * towardsPlayer;
		}
	}

	// Check if it is near the edge of the field. Turning is gradual, so it starts turning a little
	// before the real edge (TURN_MARGIN) to stop it drifting too far out before it comes back.
	float angle = 0.0f;
	float distance = 0.0f;
	level->getFieldAngleAndDistance(target.position, angle, distance);
	float maxAngle = level->spawnAngle / 2.0f - TURN_MARGIN_DEGREES;
	bool outsideAngle = angle < -maxAngle || angle > maxAngle;
	bool outsideDistance = distance < level->spawnDistanceMin + TURN_MARGIN ||
		distance > level->spawnDistanceMax - TURN_MARGIN;
	bool outside = outsideAngle || outsideDistance;

	// Just left the field: pick a new direction that heads back to a random point inside it.
	// Only the direction it wants to go changes here, the real velocity turns towards it slowly below.
	if (outside && !target.wasOutsideField)
	{
		Vec3 goal = level->randomFieldPoint();
		Vec3 toGoal = goal - target.position;
		toGoal.y = 0.0f; // Only steer sideways, gravity looks after up and down
		target.desiredVelocity = toGoal.normalize() * target.moveSpeed;
	}
	target.wasOutsideField = outside;

	// Turn the sideways velocity towards the wanted velocity, but only by TURN_ACCELERATION each second,
	// so the target curves round smoothly instead of snapping to the new direction
	Vec3 change = target.desiredVelocity - Vec3(target.velocity.x, 0.0f, target.velocity.z);
	change.y = 0.0f;
	float changeLength = change.length();
	float maxChange = TURN_ACCELERATION * dt;
	if (changeLength > maxChange)
	{
		change = change * (maxChange / changeLength);
	}
	target.velocity.x += change.x;
	target.velocity.z += change.z;
}

void TargetManager::updateControlsphere(Target& target, float dt)
{
	// Move the middle of the circle towards the goal
	Vec3 toGoal = target.circleGoal - target.circleCentre;
	float distanceToGoal = toGoal.length();
	float step = GLIDE_SPEED * dt;
	if (distanceToGoal <= step)
	{
		// Got there: pick the next goal
		target.circleCentre = target.circleGoal;
		target.circleGoal = level->randomFieldPoint();
	}
	else
	{
		target.circleCentre += toGoal * (step / distanceToGoal);
	}

	// Go round the circle. The circle stands up facing the player, so it moves left/right and up/down.
	target.circleAngle += CIRCLE_SPEED * target.circleDirection * dt;
	Vec3 right = getPlayerRight();
	Vec3 up = Vec3(0.0f, 1.0f, 0.0f);
	target.position = target.circleCentre
		+ right * (cosf(target.circleAngle) * CIRCLE_RADIUS)
		+ up * (sinf(target.circleAngle) * CIRCLE_RADIUS);
}

void TargetManager::updateDrift(Target& target, float dt)
{
	target.position += target.velocity * dt;

	// Drifted too far from where it spawned: turn round
	Vec3 fromHome = target.position - target.home;
	if (fromHome.length() > DRIFT_RANGE)
	{
		target.position -= target.velocity * dt;
		target.velocity = -target.velocity;
	}
}

// ---------------------------------------------------------------
// TargetManager: aiming
// ---------------------------------------------------------------

bool TargetManager::isClickingScenario()
{
	return scenario == SCENARIO_BOUNCE180;
}

int TargetManager::findTargetHit(Ray& ray)
{
	// How far the ray gets before it hits a wall, the floor or the ceiling (AABB test)
	float wallDistance = 1000000.0f;
	for (int i = 0; i < level->colliders.size(); i++)
	{
		float t = 0.0f;
		if (level->colliders[i].box.rayIntersect(ray, t) && t < wallDistance)
		{
			wallDistance = t;
		}
	}

	// The closest target the ray hits, if it is closer than the wall.
	// Test the AABB around the sphere first because it is cheaper, and only do the exact sphere test
	// if the ray goes through the box.
	int hitIndex = -1;
	float hitDistance = wallDistance;
	for (int i = 0; i < targets.size(); i++)
	{
		BoundingSphere sphere = targets[i].getSphere();
		AABB box = sphere.getAABB();
		float t = 0.0f;
		if (!box.rayIntersect(ray, t))
		{
			continue;
		}
		if (sphere.rayIntersect(ray, t) && t < hitDistance)
		{
			hitDistance = t;
			hitIndex = i;
		}
	}
	return hitIndex;
}

void TargetManager::shoot(Ray ray)
{
	if (level == nullptr)
	{
		return;
	}

	shots++;
	int hitIndex = findTargetHit(ray);
	if (hitIndex == -1)
	{
		OutputDebugStringA(("Miss. Hits " + std::to_string(hits) + " / shots " + std::to_string(shots) + "\n").c_str());
		return;
	}

	// Hit: remove the target and spawn a new one somewhere else
	hits++;
	targets.erase(targets.begin() + hitIndex);
	spawnTarget();

	OutputDebugStringA(("Hit! Hits " + std::to_string(hits) + " / shots " + std::to_string(shots) + "\n").c_str());
}

void TargetManager::track(Ray ray, bool mouseHeld, float dt)
{
	if (level == nullptr)
	{
		return;
	}

	if (mouseHeld)
	{
		timeHeld += dt;
		int hitIndex = findTargetHit(ray);
		if (hitIndex != -1)
		{
			timeOnTarget += dt;

			// VoxTargetSwitch targets lose health while they are tracked. Controlsphere can't be destroyed.
			if (scenario == SCENARIO_VOXTARGETSWITCH)
			{
				targets[hitIndex].health -= dt;
				if (targets[hitIndex].health <= 0.0f)
				{
					kills++;
					targets.erase(targets.begin() + hitIndex);
					spawnTarget();
					OutputDebugStringA(("Kill! Kills " + std::to_string(kills) + "\n").c_str());
				}
			}
		}
	}

	// When the mouse is let go, print how accurate the tracking has been so far
	if (wasHeld && !mouseHeld && timeHeld > 0.0f)
	{
		int accuracy = (int)(timeOnTarget / timeHeld * 100.0f);
		OutputDebugStringA(("Tracking accuracy " + std::to_string(accuracy) + "% (" +
			std::to_string(timeOnTarget) + "s on target of " + std::to_string(timeHeld) + "s)\n").c_str());
	}
	wasHeld = mouseHeld;
}

// ---------------------------------------------------------------
// TargetManager: drawing
// ---------------------------------------------------------------

void TargetManager::draw(Core* core, PSOManager* psos, ShaderManager* shaders,
	Matrix& viewProjection, DirectionalLight& sun, Vec3& cameraPosition)
{
	if (targets.size() == 0)
	{
		return;
	}

	// One world matrix per target, copied into the instance buffer
	std::vector<Matrix> worldMatrices;
	for (int i = 0; i < targets.size(); i++)
	{
		worldMatrices.push_back(targets[i].getWorldMatrix());
	}
	instances.update(core, worldMatrices);

	// Constants are shared by every instance: only the world matrix changes per copy
	float shininess = 48.0f;
	float specularStrength = 0.5f;
	float uvScale[2] = { 1.0f, 1.0f };
	shaders->updateConstantVS("LitInstanced", "staticMeshBuffer", "VP", &viewProjection);
	sun.upload(shaders, "LitInstanced", cameraPosition);
	shaders->updateConstantPS("LitInstanced", "lightBuffer", "objectColour", &colour);
	shaders->updateConstantPS("LitInstanced", "lightBuffer", "uvScale", uvScale);
	shaders->updateConstantPS("LitInstanced", "lightBuffer", "shininess", &shininess);
	shaders->updateConstantPS("LitInstanced", "lightBuffer", "specularStrength", &specularStrength);

	shaders->apply(core, "LitInstanced");
	psos->bind(core, "LitInstanced");
	instances.draw(core, mesh);
}
