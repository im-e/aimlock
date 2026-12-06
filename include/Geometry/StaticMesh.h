#pragma once
#include <vector>
#include <string>
#include <map>     // GEMLoader.h uses std::map and memset without including these itself
#include <cstring>
#include "External/GEMLoader.h"
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Texture.h"

class StaticMesh
{
public:
	std::vector<Mesh*> meshes;
	std::vector<std::string> textureFilenames;

	void init(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures, std::string filename)
	{
		GEMLoader::GEMModelLoader loader;
		std::vector<GEMLoader::GEMMesh> gemmeshes;
		loader.load(filename, gemmeshes);
		for (int i = 0; i < gemmeshes.size(); i++) {
			Mesh* mesh = new Mesh();
			std::vector<STATIC_VERTEX> vertices;
			for (int j = 0; j < gemmeshes[i].verticesStatic.size(); j++)
			{
				STATIC_VERTEX v;
				memcpy(&v, &gemmeshes[i].verticesStatic[j], sizeof(STATIC_VERTEX));
				vertices.push_back(v);
			}
			textureFilenames.push_back("resources/" + gemmeshes[i].material.find("albedo").getValue());
			textures->load(core, textureFilenames[i]);
			mesh->init(core, vertices, gemmeshes[i].indices);
			meshes.push_back(mesh);
		}

		shaders->load(core, "StaticModel", "resources/shaders/StaticModelVS.hlsl", "resources/shaders/StaticModelTexturedPS.hlsl");
		psos->createPSO(core, "StaticModel", shaders->find("StaticModel")->vertexShader,
			shaders->find("StaticModel")->pixelShader, meshes[0]->inputLayoutDesc);
	}

	void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures)
	{
		shaders->apply(core, "StaticModel");
		psos->bind(core, "StaticModel");
		for (int i = 0; i < meshes.size(); i++)
		{
			shaders->updateTexturePS(core, "StaticModel", "tex", textures->find(textureFilenames[i]));
			meshes[i]->draw(core);
		}
	}
};
