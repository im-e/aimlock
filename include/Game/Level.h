#pragma once
#include <string>
#include <vector>
#include <map>     // GEMLoader.h uses std::map and memset without including these itself
#include <cstring>
#include "External/GEMLoader.h"
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Texture.h"
#include "Graphics/Light.h"
#include "Maths/Vec3.h"
#include "Game/GameObject.h"

// An axis aligned box that blocks things (walls, crates, the floor).
// Stored as the lowest corner (min) and highest corner (max).
class BoxCollider
{
public:
	std::string name;
	Vec3 min;
	Vec3 max;

	// True if the point is inside the box
	bool contains(Vec3 point);
};

// A box shaped area that targets can appear in.
class SpawnZone
{
public:
	std::string name;
	Vec3 centre;
	Vec3 halfSize; // Half the width, height and depth of the zone

	// A random point somewhere inside the zone
	Vec3 randomPoint();
};

// The pieces of a .gem model: one mesh and one texture for each part
class LoadedModel
{
public:
	std::vector<Mesh*> meshes;
	std::vector<std::string> textureFilenames;
};

// One arena loaded from a .aimlvl file.
//
// A .aimlvl file is JSON, read with GEMLoader's GEMScene. Top level values (not lists) are level settings:
//   "name", "scenario", "sunDirection", "sunColour", "ambientColour", "playerSpawn", "playerYaw"
// Every list in the file is a list of instances. Each instance has a "type":
//   "mesh"      - something to draw. "filename" is "cube" or a path to a .gem model.
//                 Optional: "name", "position", "rotation" (degrees), "scale", "colour", "texture",
//                 "uvScale", "shininess", "specular", "collider" ("box" or "none")
//   "collider"  - an invisible box that blocks things. "position" is the centre, "scale" is the half size.
//   "spawnzone" - an area targets can appear in. "position" is the centre, "size" is the half size.
// Vectors are written as strings of numbers separated by spaces, e.g. "0 1.7 -10",
// because GEMScene only keeps single values for instance properties, not lists.
class Level
{
public:
	std::string name;
	std::string scenario;

	DirectionalLight sun;
	Vec3 playerSpawn = Vec3(0.0f, 1.7f, 0.0f);
	float playerYaw = 0.0f; // Degrees

	std::vector<GameObject> objects;
	std::vector<BoxCollider> colliders;
	std::vector<SpawnZone> spawnZones;

	// Loads the level. cubeMesh is the shared cube used for "filename": "cube".
	// Returns false if the file could not be opened.
	bool load(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
		Mesh* cubeMesh, std::string filename);

	// Finds a spawn zone by name, or returns nullptr if there is none with that name
	SpawnZone* findSpawnZone(std::string zoneName);

private:
	// .gem models already loaded by this level, so each file is only loaded once
	std::map<std::string, LoadedModel> models;

	void addMesh(Core* core, TextureManager* textures, Mesh* cubeMesh, GEMLoader::GEMInstance& instance);
	void addCollider(GEMLoader::GEMInstance& instance);
	void addSpawnZone(GEMLoader::GEMInstance& instance);

	LoadedModel* loadModel(Core* core, TextureManager* textures, std::string filename);
};
