#pragma once
#include <vector>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"

class Plane
{
public:
	Mesh mesh;

	void init(Core* core, PSOManager* psos, ShaderManager* shaders)
	{
		std::vector<STATIC_VERTEX> vertices;
		vertices.push_back(addVertex(Vec3(-1, 0, -1), Vec3(0, 1, 0), 0, 0));
		vertices.push_back(addVertex(Vec3(1, 0, -1), Vec3(0, 1, 0), 1, 0));
		vertices.push_back(addVertex(Vec3(-1, 0, 1), Vec3(0, 1, 0), 0, 1));
		vertices.push_back(addVertex(Vec3(1, 0, 1), Vec3(0, 1, 0), 1, 1));
		std::vector<unsigned int> indices;
		indices.push_back(2); indices.push_back(1); indices.push_back(0);
		indices.push_back(1); indices.push_back(2); indices.push_back(3);
		mesh.init(core, vertices, indices);

		// New shaders and layout -> new Pipeline State Object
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
