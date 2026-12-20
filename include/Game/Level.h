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
#include "Maths/Collision.h"
#include "Game/GameObject.h"
#include "Game/GrassField.h"

// An axis aligned box that blocks things (walls, the floor, the ceiling).
// Shots stop at the first collider they hit.
class BoxCollider
{
public:
	std::string name;
	AABB box;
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
//   "name", "scenario", "sunDirection", "sunColour", "ambientColour", "playerSpawn", "playerYaw",
//   "targetCount", "targetCountMax", "targetSize", "targetHealth",
//   "spawnAngle", "spawnDistance" ("min max"), "spawnHeight" ("min max"),
//   "grassCount", "grassAreaX" ("min max"), "grassAreaZ" ("min max"), "grassHeight" ("min max"),
//   "grassTexture", "windStrength",
//   "fogColour" (linear RGB), "fogStart", "fogEnd" (metres from the camera),
//   "shadowCentre", "shadowSize" (the square the sun's shadow map covers: centre, and half its width in metres)
// Every list in the file is a list of instances. Each instance has a "type":
//   "mesh"      - something to draw. "filename" is "cube" or a path to a .gem model.
//                 Optional: "name", "position", "rotation" (degrees), "scale", "colour", "texture",
//                 "uvScale", "shininess", "specular", "collider" ("box" or "none"),
//                 "normalMap" (a _NormalDX image, needs "texture" too; turns on normal mapping)
//   "collider"  - an invisible box that blocks things. "position" is the centre, "scale" is the half size.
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

	// Targets. A random number between targetCount and targetCountMax are alive at once.
	int targetCount = 3;
	int targetCountMax = 3;
	float targetSize = 0.35f;   // Radius of a target sphere, in metres
	float targetHealth = 1.0f;  // Seconds of tracking to kill a target (tracking scenarios only)

	// The spawn field: the area in front of the player that targets appear and move in.
	// It is a slice of a circle around the player, spawnAngle degrees wide, centred on the way the player faces.
	float spawnAngle = 90.0f;
	float spawnDistanceMin = 6.0f;  // Metres from the player
	float spawnDistanceMax = 12.0f;
	float spawnHeightMin = 1.0f;    // Metres above the floor
	float spawnHeightMax = 4.0f;

	// Shadow mapping: the shadow map covers a square shadowSize metres each way from shadowCentre.
	// Smaller is sharper (each shadow map texel covers less ground) but shadows stop at its edge.
	Vec3 shadowCentre = Vec3(0.0f, 0.0f, 8.0f);
	float shadowSize = 34.0f;

	// Swaying, alpha tested, instanced grass. Planted over the grassArea rectangle when the level loads.
	GrassField grass;

	std::vector<GameObject> objects;
	std::vector<BoxCollider> colliders;

	// Loads the level. cubeMesh is the shared cube used for "filename": "cube".
	// Returns false if the file could not be opened.
	bool load(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
		Mesh* cubeMesh, std::string filename);

	// A point in the spawn field. angle is in degrees left (-) or right (+) of where the player faces.
	Vec3 getFieldPoint(float angle, float distance, float height);

	// A random point anywhere in the spawn field
	Vec3 randomFieldPoint();

	// Works out where a point is in the field: its angle from the player's facing direction (degrees)
	// and its flat distance from the player
	void getFieldAngleAndDistance(Vec3 point, float& angle, float& distance);

private:
	// .gem models already loaded by this level, so each file is only loaded once
	std::map<std::string, LoadedModel> models;

	void addMesh(Core* core, TextureManager* textures, Mesh* cubeMesh, GEMLoader::GEMInstance& instance);
	void addCollider(GEMLoader::GEMInstance& instance);

	LoadedModel* loadModel(Core* core, TextureManager* textures, std::string filename);
};
