#include "Game/Particles.h"
#include <cstdlib>
#include <cmath>

// Most sparks alive at once. The instance buffer is made this big.
static const int MAX_PARTICLES = 2048;

static const float PARTICLE_GRAVITY = 6.0f; // Less than real gravity, so the sparks hang in the air a moment
static const float AIR_DRAG = 2.5f;         // How quickly the sparks slow down (per second)

// A random number between min and max
static float randomBetween(float min, float max)
{
	return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

// Input layout: the normal static vertex (slot 0) plus the per particle data (slot 1, one per instance).
// Must match VS_INPUT in ParticleVS.hlsl and the ParticleInstance struct.
static const D3D12_INPUT_LAYOUT_DESC& getParticleLayout()
{
	static const D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
		{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
		// Per instance (slot 1): position + size, then colour + brightness
		{ "PARTICLE", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
		{ "PARTICLE", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
	};
	static const D3D12_INPUT_LAYOUT_DESC desc = { inputLayout, 6 };
	return desc;
}

void ParticleSystem::init(Core* core, PSOManager* psos, ShaderManager* shaders)
{
	// One square, 1 x 1, centred on (0, 0). The vertex shader turns it to face the camera and sizes it.
	Vec3 normal = Vec3(0.0f, 0.0f, -1.0f); // Not used by the particle shaders
	std::vector<STATIC_VERTEX> vertices;
	vertices.push_back(addVertex(Vec3(-0.5f, 0.5f, 0.0f), normal, 0.0f, 0.0f));  // Top left
	vertices.push_back(addVertex(Vec3(0.5f, 0.5f, 0.0f), normal, 1.0f, 0.0f));   // Top right
	vertices.push_back(addVertex(Vec3(-0.5f, -0.5f, 0.0f), normal, 0.0f, 1.0f)); // Bottom left
	vertices.push_back(addVertex(Vec3(0.5f, -0.5f, 0.0f), normal, 1.0f, 1.0f));  // Bottom right
	std::vector<unsigned int> indices;
	indices.push_back(0); indices.push_back(1); indices.push_back(2);
	indices.push_back(1); indices.push_back(3); indices.push_back(2);
	quad.init(core, vertices, indices);

	instances.init(core, MAX_PARTICLES, sizeof(ParticleInstance));

	// Additive blending with the depth test on: hidden behind walls, but they don't hide each other
	shaders->load(core, "Particle", "resources/shaders/ParticleVS.hlsl", "resources/shaders/ParticlePS.hlsl");
	psos->createPSO(core, "Particle", shaders->find("Particle")->vertexShader,
		shaders->find("Particle")->pixelShader, getParticleLayout(), false, true, true);

	loaded = true;
}

void ParticleSystem::burst(Vec3 position, Vec3 colour, int count)
{
	for (int i = 0; i < count; i++)
	{
		if (particles.size() >= MAX_PARTICLES)
		{
			return;
		}

		// A random direction: pick points in a cube until one is inside the sphere, then make it length 1.
		// (Picking x, y and z at random in a cube on its own would send more sparks towards the corners.)
		Vec3 direction;
		do
		{
			direction = Vec3(randomBetween(-1.0f, 1.0f), randomBetween(-1.0f, 1.0f), randomBetween(-1.0f, 1.0f));
		} while (direction.lengthSq() > 1.0f || direction.lengthSq() < 0.01f);
		direction = direction.normalize();

		Particle particle;
		particle.position = position;
		particle.velocity = direction * randomBetween(2.5f, 7.0f);
		particle.velocity.y += 1.5f; // A little upwards, so the burst pops up before it falls
		particle.colour = colour;
		particle.maxLife = randomBetween(0.35f, 0.8f);
		particle.life = particle.maxLife;
		particle.size = randomBetween(0.06f, 0.14f);
		particles.push_back(particle);
	}
}

void ParticleSystem::update(float dt)
{
	for (int i = 0; i < particles.size(); i++)
	{
		Particle& particle = particles[i];

		// Gravity pulls down, drag slows it in every direction, then move it
		particle.velocity.y -= PARTICLE_GRAVITY * dt;
		float slowDown = 1.0f - AIR_DRAG * dt;
		if (slowDown < 0.0f)
		{
			slowDown = 0.0f;
		}
		particle.velocity = particle.velocity * slowDown;
		particle.position += particle.velocity * dt;

		// Bounce off the floor (y = 0), losing most of the speed
		if (particle.position.y < 0.0f)
		{
			particle.position.y = 0.0f;
			particle.velocity.y = -particle.velocity.y * 0.35f;
		}

		particle.life -= dt;
	}

	// Remove the dead ones. Go backwards so removing one doesn't skip the next.
	for (int i = (int)particles.size() - 1; i >= 0; i--)
	{
		if (particles[i].life <= 0.0f)
		{
			// Order doesn't matter, so copy the last one over it instead of shuffling everything down
			particles[i] = particles.back();
			particles.pop_back();
		}
	}
}

void ParticleSystem::clear()
{
	particles.clear();
}

void ParticleSystem::draw(Core* core, PSOManager* psos, ShaderManager* shaders, Matrix& viewProjection, Matrix& view)
{
	if (!loaded || particles.size() == 0)
	{
		return;
	}

	// Fill in the per instance data
	std::vector<ParticleInstance> data;
	for (int i = 0; i < particles.size(); i++)
	{
		Particle& particle = particles[i];
		float lifeLeft = particle.life / particle.maxLife; // 1 when it is made, 0 when it dies

		// Starts white hot and turns into the target's colour as it cools
		float whiteness = lifeLeft * 0.7f;

		ParticleInstance instance;
		instance.position = particle.position;
		instance.size = particle.size * (0.3f + 0.7f * lifeLeft); // Shrinks as it dies
		instance.colour[0] = particle.colour.x + (1.0f - particle.colour.x) * whiteness;
		instance.colour[1] = particle.colour.y + (1.0f - particle.colour.y) * whiteness;
		instance.colour[2] = particle.colour.z + (1.0f - particle.colour.z) * whiteness;
		instance.colour[3] = lifeLeft;
		data.push_back(instance);
	}
	instances.update(core, &data[0], (int)data.size());

	// The camera's right and up directions are the first two rows of the view matrix.
	// The vertex shader builds each square from them, so the squares always face the camera.
	Vec3 cameraRight = Vec3(view.a[0][0], view.a[0][1], view.a[0][2]);
	Vec3 cameraUp = Vec3(view.a[1][0], view.a[1][1], view.a[1][2]);
	shaders->updateConstantVS("Particle", "particleBuffer", "VP", &viewProjection);
	shaders->updateConstantVS("Particle", "particleBuffer", "cameraRight", &cameraRight);
	shaders->updateConstantVS("Particle", "particleBuffer", "cameraUp", &cameraUp);

	shaders->apply(core, "Particle");
	psos->bind(core, "Particle");
	instances.draw(core, &quad);
}
