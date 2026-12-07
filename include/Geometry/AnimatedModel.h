#pragma once
#include <vector>
#include <string>
#include <map>     // GEMLoader.h uses std::map and memset without including these itself
#include <cstring>
#include <iostream>
#include "External/GEMLoader.h"
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Animation.h"
#include "Graphics/Light.h"

// A skinned model loaded from a .gem file: its meshes, skeleton and animations
class AnimatedModel
{
public:
	std::vector<Mesh> meshes;
	Animation animation;

	// Material for the lit pixel shader
	Vec3 colour = Vec3(0.45f, 0.55f, 0.35f);
	float shininess = 16.0f;
	float specularStrength = 0.1f;

	void init(Core* core, PSOManager* psos, ShaderManager* shaders, std::string filename)
	{
		GEMLoader::GEMModelLoader loader;
		std::vector<GEMLoader::GEMMesh> gemmeshes;
		GEMLoader::GEMAnimation gemanimation;
		loader.load(filename, gemmeshes, gemanimation);

		// Vertices
		for (int i = 0; i < gemmeshes.size(); i++) {
			Mesh mesh;
			std::vector<ANIMATED_VERTEX> vertices;
			for (int j = 0; j < gemmeshes[i].verticesAnimated.size(); j++) {
				ANIMATED_VERTEX v;
				memcpy(&v, &gemmeshes[i].verticesAnimated[j], sizeof(ANIMATED_VERTEX));
				vertices.push_back(v);
			}
			mesh.init(core, vertices, gemmeshes[i].indices);
			meshes.push_back(mesh);
		}

		// Bones
		for (int i = 0; i < gemanimation.bones.size(); i++)
		{
			Bone bone;
			bone.name = gemanimation.bones[i].name;
			memcpy(&bone.offset, &gemanimation.bones[i].offset, 16 * sizeof(float));
			bone.parentIndex = gemanimation.bones[i].parentIndex;
			animation.skeleton.bones.push_back(bone);
		}
		memcpy(&animation.skeleton.globalInverse, &gemanimation.globalInverse, 16 * sizeof(float));

		// Animations
		for (int i = 0; i < gemanimation.animations.size(); i++)
		{
			std::string name = gemanimation.animations[i].name;
			AnimationSequence aseq;
			aseq.ticksPerSecond = gemanimation.animations[i].ticksPerSecond;
			for (int n = 0; n < gemanimation.animations[i].frames.size(); n++)
			{
				AnimationFrame frame;
				for (int index = 0; index < gemanimation.animations[i].frames[n].positions.size(); index++)
				{
					Vec3 p;
					Quaternion q;
					Vec3 s;
					memcpy(&p, &gemanimation.animations[i].frames[n].positions[index], sizeof(Vec3));
					frame.positions.push_back(p);
					memcpy(&q, &gemanimation.animations[i].frames[n].rotations[index], sizeof(Quaternion));
					frame.rotations.push_back(q);
					memcpy(&s, &gemanimation.animations[i].frames[n].scales[index], sizeof(Vec3));
					frame.scales.push_back(s);
				}
				aseq.frames.push_back(frame);
			}
			animation.animations.insert({ name, aseq });
		}

		listAnimationNames(gemanimation);

		// Shaders and PSO for animations. Uses the same lit pixel shader as the level, so the sun lights it too.
		shaders->load(core, "Animated", "resources/shaders/AnimatedVS.hlsl", "resources/shaders/LitPS.hlsl");
		psos->createPSO(core, "Animated", shaders->find("Animated")->vertexShader,
			shaders->find("Animated")->pixelShader, meshes[0].inputLayoutDesc);
	}

	// A GEM file can hold several animations. Print their names so we know what we can play.
	void listAnimationNames(const GEMLoader::GEMAnimation& gemanimation)
	{
		for (int i = 0; i < gemanimation.animations.size(); i++)
		{
			std::cout << gemanimation.animations[i].name << std::endl;
		}
	}

	// Upload the world matrix, view projection, bones and lighting, then draw every mesh
	void draw(Core* core, PSOManager* psos, ShaderManager* shaders, AnimationInstance* instance, Matrix& vp, Matrix& w,
		DirectionalLight& sun, Vec3& cameraPosition)
	{
		shaders->updateConstantVS("Animated", "staticMeshBuffer", "W", &w);
		shaders->updateConstantVS("Animated", "staticMeshBuffer", "VP", &vp);
		shaders->updateConstantVS("Animated", "staticMeshBuffer", "bones", instance->matrices);
		sun.upload(shaders, "Animated", cameraPosition);
		shaders->updateConstantPS("Animated", "lightBuffer", "objectColour", &colour);
		shaders->updateConstantPS("Animated", "lightBuffer", "shininess", &shininess);
		shaders->updateConstantPS("Animated", "lightBuffer", "specularStrength", &specularStrength);
		shaders->apply(core, "Animated");
		psos->bind(core, "Animated");
		for (int i = 0; i < meshes.size(); i++)
		{
			meshes[i].draw(core);
		}
	}
};
