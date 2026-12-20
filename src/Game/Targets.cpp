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
static const float DRIFT_RANGE = 1.0f;        // mimiTS: how far a target drifts from where it spawned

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

	// Instanced vertex shader with the target pixel shader, which makes targets glow and gives them
	// a bright rim so they stand out against the busy outdoor arenas
	shaders->load(core, "Target", "resources/shaders/LitInstancedVS.hlsl", "resources/shaders/TargetPS.hlsl");
	psos->createPSO(core, "Target", shaders->find("Target")->vertexShader,
		shaders->find("Target")->pixelShader, InstanceBuffer::getLayout());
}

void TargetManager::reset(Level& newLevel)
{
	level = &newLevel;

	if (level->scenario == "Controlsphere")
	{
		scenario = SCENARIO_CONTROLSPHERE;
	}
	else if (level->scenario == "mimiTS")
	{
		scenario = SCENARIO_MIMITS;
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

		// Start part way through a jump, so they don't all bounce at the same time.
		// Pick how high off the floor it starts, then the up/down speed that matches that point of the jump,
		// so it never goes higher than jumpHeight (otherwise it could fly out through the roof).
		float startHeight = randomRange(0.0f, jumpHeight);
		target.position.y = target.radius + startHeight;
		target.velocity.y = sqrtf(2.0f * GRAVITY * (jumpHeight - startHeight));
		if (rand() % 2 == 0)
		{
			target.velocity.y = -target.velocity.y; // On its way down
		}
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
	else if (scenario == SCENARIO_MIMITS)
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

void TargetManager::burstAt(Vec3 position)
{
	if (particles != nullptr)
	{
		particles->burst(position, colour);
	}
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

	// Hard limits: never outside the field, never through a wall or the ceiling
	keepInsideField(target);
	bounceOffColliders(target);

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

void TargetManager::keepInsideField(Target& target)
{
	// Turning is gradual, so a fast target can go past the edge of the field before it has turned round.
	// This stops it at the edge: put it back on the edge and take away the part of its velocity
	// that is still heading out.
	float angle = 0.0f;
	float distance = 0.0f;
	level->getFieldAngleAndDistance(target.position, angle, distance);
	if (distance <= 0.0f)
	{
		return;
	}

	bool hitEdge = false;

	// Too close to the player, or too far away
	if (distance < level->spawnDistanceMin || distance > level->spawnDistanceMax)
	{
		float newDistance = level->spawnDistanceMin;
		if (distance > level->spawnDistanceMax)
		{
			newDistance = level->spawnDistanceMax;
		}

		// "out" points from the player towards the target (flat), or the other way if it is too close
		Vec3 out = target.position - level->playerSpawn;
		out.y = 0.0f;
		out = out.normalize();
		target.position.x = level->playerSpawn.x + out.x * newDistance;
		target.position.z = level->playerSpawn.z + out.z * newDistance;
		if (distance < level->spawnDistanceMin)
		{
			out = -out;
		}

		float outSpeed = target.velocity.x * out.x + target.velocity.z * out.z;
		if (outSpeed > 0.0f)
		{
			target.velocity.x -= out.x * outSpeed;
			target.velocity.z -= out.z * outSpeed;
		}
		distance = newDistance;
		hitEdge = true;
	}

	// Past the left or right edge of the field (e.g. more than 90 degrees to the side in a 180 degree field)
	float halfAngle = level->spawnAngle / 2.0f;
	if (angle > halfAngle || angle < -halfAngle)
	{
		float edgeAngle = halfAngle;
		if (angle < 0.0f)
		{
			edgeAngle = -halfAngle;
		}
		Vec3 edgePoint = level->getFieldPoint(edgeAngle, distance, target.position.y);
		target.position.x = edgePoint.x;
		target.position.z = edgePoint.z;

		// The direction that goes round the circle past this edge. Points on the field are
		// (sin(a), cos(a)) * distance, so going round to a bigger angle a is the direction (cos(a), -sin(a)).
		float radians = (level->playerYaw + edgeAngle) * (float)M_PI / 180.0f;
		Vec3 out = Vec3(cosf(radians), 0.0f, -sinf(radians));
		if (edgeAngle < 0.0f)
		{
			out = -out;
		}

		float outSpeed = target.velocity.x * out.x + target.velocity.z * out.z;
		if (outSpeed > 0.0f)
		{
			target.velocity.x -= out.x * outSpeed;
			target.velocity.z -= out.z * outSpeed;
		}
		hitEdge = true;
	}

	// It reached the edge, so make sure it now wants to head back into the field
	if (hitEdge)
	{
		Vec3 goal = level->randomFieldPoint();
		Vec3 toGoal = goal - target.position;
		toGoal.y = 0.0f;
		target.desiredVelocity = toGoal.normalize() * target.moveSpeed;
		target.wasOutsideField = true;
	}
}

void TargetManager::bounceOffColliders(Target& target)
{
	for (int i = 0; i < level->colliders.size(); i++)
	{
		AABB& box = level->colliders[i].box;

		// The closest point in the box to the middle of the sphere
		Vec3 closest = target.position;
		for (int axis = 0; axis < 3; axis++)
		{
			if (closest.v[axis] < box.min.v[axis])
			{
				closest.v[axis] = box.min.v[axis];
			}
			if (closest.v[axis] > box.max.v[axis])
			{
				closest.v[axis] = box.max.v[axis];
			}
		}

		// If that point is closer than the radius, the sphere has gone into the box
		Vec3 fromBox = target.position - closest;
		float gap = fromBox.length();
		if (gap >= target.radius || gap <= 0.0f)
		{
			continue; // Not touching (or the middle is right inside the box, which the field limits stop happening)
		}

		// Push it back out so it is just touching, then bounce: flip the part of the velocity going into the box
		Vec3 normal = fromBox * (1.0f / gap);
		target.position += normal * (target.radius - gap);

		float intoBox = Dot(target.velocity, normal);
		if (intoBox < 0.0f)
		{
			target.velocity -= normal * (2.0f * intoBox);
		}

		// Also flip where it wants to go, so it doesn't steer straight back into the wall
		float wantIntoBox = Dot(target.desiredVelocity, normal);
		if (wantIntoBox < 0.0f)
		{
			target.desiredVelocity -= normal * (2.0f * wantIntoBox);
		}
	}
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

float TargetManager::getAccuracy()
{
	if (isClickingScenario())
	{
		if (shots == 0)
		{
			return 0.0f; // Nothing fired yet, and don't divide by zero
		}
		return (float)hits / (float)shots * 100.0f;
	}

	if (timeHeld <= 0.0f)
	{
		return 0.0f;
	}
	return timeOnTarget / timeHeld * 100.0f;
}

int TargetManager::getScore()
{
	if (scenario == SCENARIO_BOUNCE180)
	{
		return hits; // Every hit destroys a target, so hits are kills
	}
	if (scenario == SCENARIO_MIMITS)
	{
		return kills;
	}
	// Controlsphere can't be killed, so score the tracking: 100 points per second on target
	return (int)(timeOnTarget * 100.0f);
}

std::string TargetManager::getScenarioName()
{
	if (scenario == SCENARIO_CONTROLSPHERE)
	{
		return "Controlsphere";
	}
	if (scenario == SCENARIO_MIMITS)
	{
		return "mimiTS";
	}
	return "Bounce180";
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

	// Hit: sparks where it was, then remove the target and spawn a new one somewhere else
	hits++;
	burstAt(targets[hitIndex].position);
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

			// mimiTS targets lose health while they are tracked. Controlsphere can't be destroyed.
			if (scenario == SCENARIO_MIMITS)
			{
				targets[hitIndex].health -= dt;
				if (targets[hitIndex].health <= 0.0f)
				{
					kills++;
					burstAt(targets[hitIndex].position);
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
	shaders->updateConstantVS("Target", "staticMeshBuffer", "VP", &viewProjection);
	sun.upload(shaders, "Target", cameraPosition);
	shaders->updateConstantPS("Target", "lightBuffer", "objectColour", &colour);
	shaders->updateConstantPS("Target", "lightBuffer", "uvScale", uvScale);
	shaders->updateConstantPS("Target", "lightBuffer", "shininess", &shininess);
	shaders->updateConstantPS("Target", "lightBuffer", "specularStrength", &specularStrength);

	shaders->apply(core, "Target");
	psos->bind(core, "Target");
	instances.draw(core, mesh);
}

void TargetManager::drawShadow(Core* core, PSOManager* psos, ShaderManager* shaders, Matrix& sunViewProjection)
{
	if (targets.size() == 0)
	{
		return;
	}

	// Same instance data as draw(). The shadow pass comes first in the frame, and draw() writes the same
	// matrices again later, which is fine because the targets don't move in between.
	std::vector<Matrix> worldMatrices;
	for (int i = 0; i < targets.size(); i++)
	{
		worldMatrices.push_back(targets[i].getWorldMatrix());
	}
	instances.update(core, worldMatrices);

	shaders->updateConstantVS("ShadowInstanced", "shadowBuffer", "VP", &sunViewProjection);
	shaders->apply(core, "ShadowInstanced");
	psos->bind(core, "ShadowInstanced");
	instances.draw(core, mesh);
}
