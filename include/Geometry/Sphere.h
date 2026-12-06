#pragma once
#include <vector>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"

class Sphere
{
public:
	Mesh mesh;

	void init(Core* core, PSOManager* psos, ShaderManager* shaders, int rings, int segments, float radius)
	{
		std::vector<STATIC_VERTEX> vertices;
		for (int lat = 0; lat <= rings; lat++) {
			float theta = lat * M_PI / rings;
			float sinTheta = sinf(theta);
			float cosTheta = cosf(theta);
			for (int lon = 0; lon <= segments; lon++) {
				float phi = lon * 2.0f * M_PI / segments;
				float sinPhi = sinf(phi);
				float cosPhi = cosf(phi);
				Vec3 position(radius * sinTheta * cosPhi, radius * cosTheta,
					radius * sinTheta * sinPhi);
				Vec3 normal = position.normalize();
				float tu = 1.0f - (float)lon / segments;
				float tv = 1.0f - (float)lat / rings;
				vertices.push_back(addVertex(position, normal, tu, tv));
			}
		}

		std::vector<unsigned int> indices;
		for (int lat = 0; lat < rings; lat++)
		{
			for (int lon = 0; lon < segments; lon++)
			{
				int current = lat * (segments + 1) + lon;
				int next = current + segments + 1;
				indices.push_back(current);
				indices.push_back(next);
				indices.push_back(current + 1);
				indices.push_back(current + 1);
				indices.push_back(next);
				indices.push_back(next + 1);
			}
		}

		mesh.init(core, vertices, indices);

		shaders->load(core, "StaticModelUntextured", "resources/shaders/StaticModelVS.hlsl", "resources/shaders/StaticModelPS.hlsl");
		psos->createPSO(core, "StaticModelUntextured", shaders->find("StaticModelUntextured")->vertexShader,
			shaders->find("StaticModelUntextured")->pixelShader, mesh.inputLayoutDesc);
	}

	void draw(Core* core, PSOManager* psos, ShaderManager* shaders)
	{
		shaders->apply(core, "StaticModelUntextured");
		psos->bind(core, "StaticModelUntextured");
		mesh.draw(core);
	}
};
