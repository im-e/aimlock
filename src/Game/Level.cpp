#include "Game/Level.h"
#include <fstream>
#include <sstream>
#include <cstdlib>

// ---------------------------------------------------------------
// Small helpers for reading values out of GEMLoader properties
// ---------------------------------------------------------------

// Reads "x y z" into a Vec3. Uses the default if the property is missing or is not three numbers.
static Vec3 readVec3(GEMLoader::GEMProperty property, Vec3 defaultValue)
{
	if (property.value == "")
	{
		return defaultValue;
	}

	std::stringstream ss(property.value);
	Vec3 result;
	ss >> result.x >> result.y >> result.z;
	if (ss.fail())
	{
		OutputDebugStringA(("Level: could not read \"" + property.name + "\" as 3 numbers\n").c_str());
		return defaultValue;
	}
	return result;
}

static float readFloat(GEMLoader::GEMProperty property, float defaultValue)
{
	if (property.value == "")
	{
		return defaultValue;
	}
	return property.getValue(defaultValue);
}

static std::string readString(GEMLoader::GEMProperty property, std::string defaultValue)
{
	if (property.value == "")
	{
		return defaultValue;
	}
	return property.value;
}

// True if the file can be opened. stb_image crashes the texture loader on a missing file, so check first.
static bool fileExists(std::string filename)
{
	std::ifstream file(filename);
	return file.is_open();
}

// Reads "min max" into two floats. Leaves them alone if the property is missing.
static void readMinMax(GEMLoader::GEMProperty property, float& min, float& max)
{
	if (property.value == "")
	{
		return;
	}
	std::stringstream ss(property.value);
	float a = 0.0f;
	float b = 0.0f;
	ss >> a >> b;
	if (ss.fail())
	{
		OutputDebugStringA(("Level: could not read \"" + property.name + "\" as 2 numbers\n").c_str());
		return;
	}
	min = a;
	max = b;
}

// A random number between min and max
static float randomRange(float min, float max)
{
	return min + ((float)rand() / (float)RAND_MAX) * (max - min);
}

// ---------------------------------------------------------------
// Spawn field
// ---------------------------------------------------------------

Vec3 Level::getFieldPoint(float angle, float distance, float height)
{
	// Add the angle to the way the player faces. Forward is +Z when yaw is 0, the same as FPSCamera.
	float radians = (playerYaw + angle) * (float)M_PI / 180.0f;
	Vec3 point;
	point.x = playerSpawn.x + sinf(radians) * distance;
	point.y = height;
	point.z = playerSpawn.z + cosf(radians) * distance;
	return point;
}

Vec3 Level::randomFieldPoint()
{
	float angle = randomRange(-spawnAngle / 2.0f, spawnAngle / 2.0f);
	float distance = randomRange(spawnDistanceMin, spawnDistanceMax);
	float height = randomRange(spawnHeightMin, spawnHeightMax);
	return getFieldPoint(angle, distance, height);
}

void Level::getFieldAngleAndDistance(Vec3 point, float& angle, float& distance)
{
	float dx = point.x - playerSpawn.x;
	float dz = point.z - playerSpawn.z;
	distance = sqrtf(dx * dx + dz * dz);

	// atan2 gives the angle from +Z, then take away the way the player faces
	angle = atan2f(dx, dz) * 180.0f / (float)M_PI - playerYaw;

	// Keep the angle between -180 and 180
	if (angle > 180.0f)
	{
		angle -= 360.0f;
	}
	if (angle < -180.0f)
	{
		angle += 360.0f;
	}
}

// ---------------------------------------------------------------
// Level
// ---------------------------------------------------------------

bool Level::load(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
	Mesh* cubeMesh, std::string filename)
{
	// GEMScene does not tell us if the file is missing, so check first
	std::ifstream file(filename);
	if (!file.is_open())
	{
		OutputDebugStringA(("Level: could not open " + filename + "\n").c_str());
		return false;
	}
	file.close();

	// The lit shaders every level object is drawn with. load and createPSO do nothing if they already exist.
	shaders->load(core, "Lit", "resources/shaders/LitVS.hlsl", "resources/shaders/LitPS.hlsl");
	psos->createPSO(core, "Lit", shaders->find("Lit")->vertexShader,
		shaders->find("Lit")->pixelShader, cubeMesh->inputLayoutDesc);
	shaders->load(core, "LitTextured", "resources/shaders/LitVS.hlsl", "resources/shaders/LitTexturedPS.hlsl");
	psos->createPSO(core, "LitTextured", shaders->find("LitTextured")->vertexShader,
		shaders->find("LitTextured")->pixelShader, cubeMesh->inputLayoutDesc);
	shaders->load(core, "LitNormalMap", "resources/shaders/LitVS.hlsl", "resources/shaders/LitNormalMapPS.hlsl");
	psos->createPSO(core, "LitNormalMap", shaders->find("LitNormalMap")->vertexShader,
		shaders->find("LitNormalMap")->pixelShader, cubeMesh->inputLayoutDesc);

	GEMLoader::GEMScene scene;
	scene.load(filename);

	// Level settings
	name = readString(scene.findProperty("name"), filename);
	scenario = readString(scene.findProperty("scenario"), "");
	sun.direction = readVec3(scene.findProperty("sunDirection"), sun.direction).normalize();
	sun.colour = readVec3(scene.findProperty("sunColour"), sun.colour);
	sun.ambient = readVec3(scene.findProperty("ambientColour"), sun.ambient);
	playerSpawn = readVec3(scene.findProperty("playerSpawn"), playerSpawn);
	playerYaw = readFloat(scene.findProperty("playerYaw"), playerYaw);
	targetCount = (int)readFloat(scene.findProperty("targetCount"), (float)targetCount);
	targetCountMax = (int)readFloat(scene.findProperty("targetCountMax"), (float)targetCount);
	targetSize = readFloat(scene.findProperty("targetSize"), targetSize);
	targetHealth = readFloat(scene.findProperty("targetHealth"), targetHealth);
	spawnAngle = readFloat(scene.findProperty("spawnAngle"), spawnAngle);
	readMinMax(scene.findProperty("spawnDistance"), spawnDistanceMin, spawnDistanceMax);
	readMinMax(scene.findProperty("spawnHeight"), spawnHeightMin, spawnHeightMax);

	// Distance fog (see applyFog in Lighting.hlsli). The defaults are in Light.h.
	sun.fogColour = readVec3(scene.findProperty("fogColour"), sun.fogColour);
	sun.fogStart = readFloat(scene.findProperty("fogStart"), sun.fogStart);
	sun.fogEnd = readFloat(scene.findProperty("fogEnd"), sun.fogEnd);

	// The area the sun's shadow map covers (see ShadowMap.h)
	shadowCentre = readVec3(scene.findProperty("shadowCentre"), shadowCentre);
	shadowSize = readFloat(scene.findProperty("shadowSize"), shadowSize);

	// Grass. None unless the level asks for it with grassCount.
	int grassCount = (int)readFloat(scene.findProperty("grassCount"), 0.0f);
	float grassMinX = -10.0f;
	float grassMaxX = 10.0f;
	float grassMinZ = -10.0f;
	float grassMaxZ = 10.0f;
	float grassMinHeight = 0.3f;
	float grassMaxHeight = 0.6f;
	readMinMax(scene.findProperty("grassAreaX"), grassMinX, grassMaxX);
	readMinMax(scene.findProperty("grassAreaZ"), grassMinZ, grassMaxZ);
	readMinMax(scene.findProperty("grassHeight"), grassMinHeight, grassMaxHeight);
	grass.windStrength = readFloat(scene.findProperty("windStrength"), grass.windStrength);
	std::string grassTexture = readString(scene.findProperty("grassTexture"), "resources/textures/grass/grass_blades.png");
	grass.init(core, psos, shaders, textures, grassTexture, grassCount,
		grassMinX, grassMaxX, grassMinZ, grassMaxZ, grassMinHeight, grassMaxHeight);

	// Instances
	for (int i = 0; i < scene.instances.size(); i++)
	{
		GEMLoader::GEMInstance& instance = scene.instances[i];
		std::string type = readString(instance.material.find("type"), "mesh");

		if (type == "mesh")
		{
			addMesh(core, textures, cubeMesh, instance);
		}
		else if (type == "collider")
		{
			addCollider(instance);
		}
		else
		{
			OutputDebugStringA(("Level: unknown instance type \"" + type + "\"\n").c_str());
		}
	}

	std::string summary = "Level: loaded " + name + " (" + scenario + ") with " +
		std::to_string(objects.size()) + " objects, " +
		std::to_string(colliders.size()) + " colliders\n";
	OutputDebugStringA(summary.c_str());
	return true;
}

void Level::addMesh(Core* core, TextureManager* textures, Mesh* cubeMesh, GEMLoader::GEMInstance& instance)
{
	GameObject object;
	object.name = readString(instance.material.find("name"), "Object");
	object.position = readVec3(instance.material.find("position"), object.position);
	object.rotation = readVec3(instance.material.find("rotation"), object.rotation);
	object.scale = readVec3(instance.material.find("scale"), object.scale);
	object.colour = readVec3(instance.material.find("colour"), object.colour);
	object.shininess = readFloat(instance.material.find("shininess"), object.shininess);
	object.specularStrength = readFloat(instance.material.find("specular"), object.specularStrength);

	// uvScale is two numbers, "u v"
	std::string uvText = readString(instance.material.find("uvScale"), "1 1");
	std::stringstream ss(uvText);
	ss >> object.uvScale[0] >> object.uvScale[1];

	std::string texture = readString(instance.material.find("texture"), "");
	if (texture != "" && !fileExists(texture))
	{
		OutputDebugStringA(("Level: could not find texture " + texture + "\n").c_str());
		texture = "";
	}

	// Normal map, only used along with a texture
	std::string normalMap = readString(instance.material.find("normalMap"), "");
	if (normalMap != "" && (texture == "" || !fileExists(normalMap)))
	{
		OutputDebugStringA(("Level: can't use normal map " + normalMap + " (missing file, or no texture)\n").c_str());
		normalMap = "";
	}

	if (instance.meshFilename == "cube")
	{
		object.mesh = cubeMesh;
		object.textureFilename = texture;
		if (normalMap != "")
		{
			// Colour and normal map side by side in the heap, drawn with the normal mapping shader
			textures->loadPair(core, texture, normalMap);
			object.normalMapFilename = normalMap;
			object.shaderName = "LitNormalMap";
		}
		else if (texture != "")
		{
			textures->load(core, texture);
			object.shaderName = "LitTextured";
		}
		else
		{
			object.shaderName = "Lit";
		}
		objects.push_back(object);
	}
	else
	{
		// A .gem model can have several parts, each with its own texture.
		// Each part becomes its own GameObject, all with the same transform.
		LoadedModel* model = loadModel(core, textures, instance.meshFilename);
		if (model == nullptr)
		{
			return;
		}
		for (int i = 0; i < model->meshes.size(); i++)
		{
			GameObject part = object;
			part.name = object.name + " part " + std::to_string(i);
			part.mesh = model->meshes[i];
			part.textureFilename = model->textureFilenames[i];
			if (texture != "")
			{
				// A texture in the level file replaces the one stored in the model
				textures->load(core, texture);
				part.textureFilename = texture;
			}
			part.shaderName = "LitTextured";
			objects.push_back(part);
		}
	}

	// Box collider around the object. The cube goes from -1 to 1, so its half size is its scale.
	// Rotation is not taken into account, so make walls longer with scale rather than turning them.
	std::string colliderType = readString(instance.material.find("collider"), "none");
	if (colliderType == "box")
	{
		BoxCollider collider;
		collider.name = object.name;
		collider.box = AABB::fromCentre(object.position, object.scale);
		colliders.push_back(collider);
	}
}

void Level::addCollider(GEMLoader::GEMInstance& instance)
{
	Vec3 position = readVec3(instance.material.find("position"), Vec3(0.0f, 0.0f, 0.0f));
	Vec3 halfSize = readVec3(instance.material.find("scale"), Vec3(1.0f, 1.0f, 1.0f));

	BoxCollider collider;
	collider.name = readString(instance.material.find("name"), "Collider");
	collider.box = AABB::fromCentre(position, halfSize);
	colliders.push_back(collider);
}

LoadedModel* Level::loadModel(Core* core, TextureManager* textures, std::string filename)
{
	// Already loaded?
	if (models.find(filename) != models.end())
	{
		return &models[filename];
	}

	std::ifstream file(filename);
	if (!file.is_open())
	{
		OutputDebugStringA(("Level: could not open model " + filename + "\n").c_str());
		return nullptr;
	}
	file.close();

	GEMLoader::GEMModelLoader loader;
	std::vector<GEMLoader::GEMMesh> gemmeshes;
	loader.load(filename, gemmeshes);

	LoadedModel model;
	for (int i = 0; i < gemmeshes.size(); i++)
	{
		// Animated models have no static vertices, and can't be placed in a level this way
		if (gemmeshes[i].verticesStatic.size() == 0)
		{
			OutputDebugStringA(("Level: " + filename + " has no static vertices, skipping part\n").c_str());
			continue;
		}

		std::vector<STATIC_VERTEX> vertices;
		for (int j = 0; j < gemmeshes[i].verticesStatic.size(); j++)
		{
			STATIC_VERTEX v;
			memcpy(&v, &gemmeshes[i].verticesStatic[j], sizeof(STATIC_VERTEX));
			vertices.push_back(v);
		}

		Mesh* mesh = new Mesh();
		mesh->init(core, vertices, gemmeshes[i].indices);
		model.meshes.push_back(mesh);

		// Same texture path rule as StaticMesh: the albedo path in the .gem is relative to resources/
		std::string textureFilename = "resources/" + gemmeshes[i].material.find("albedo").getValue();
		if (!fileExists(textureFilename))
		{
			OutputDebugStringA(("Level: could not find texture " + textureFilename + ", using the tile texture instead\n").c_str());
			textureFilename = "resources/textures/tiles/Tiles107_1K-PNG_Color.png";
		}
		textures->load(core, textureFilename);
		model.textureFilenames.push_back(textureFilename);
	}

	models[filename] = model;
	return &models[filename];
}
