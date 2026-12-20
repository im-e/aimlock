#pragma once
#include <string>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Texture.h"
#include "Graphics/Light.h"
#include "Maths/Vec3.h"
#include "Maths/Matrix.h"

// Something placed in the scene: a mesh plus where it is (position),
// which way it faces (rotation) and how big it is (scale).
// Several GameObjects can share the same mesh, e.g. lots of cubes.
class GameObject
{
public:
	std::string name;

	Vec3 position = Vec3(0.0f, 0.0f, 0.0f);
	Vec3 rotation = Vec3(0.0f, 0.0f, 0.0f); // In degrees, around the X, Y and Z axes
	Vec3 scale = Vec3(1.0f, 1.0f, 1.0f);

	Mesh* mesh = nullptr;     // The shape to draw (not owned, the Game or Level keeps the meshes)
	std::string shaderName;   // Shader and PSO to draw it with

	// Material, used by the lit shaders
	Vec3 colour = Vec3(1.0f, 1.0f, 1.0f); // Flat colour, or a tint if there is a texture
	std::string textureFilename;          // Empty means no texture
	std::string normalMapFilename;        // Empty means no normal map. Needs a texture too (drawn with LitNormalMapPS).
	float uvScale[2] = { 1.0f, 1.0f };    // How many times the texture repeats across each face (U, V)
	float shininess = 32.0f;
	float specularStrength = 0.2f;

	void init(std::string objectName, Mesh* objectMesh, std::string objectShaderName);

	// Builds the world matrix from position, rotation and scale: World = T * R * S
	Matrix getWorldMatrix();

	void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
		Matrix& viewProjection, DirectionalLight& sun, Vec3& cameraPosition);

	// Shadow pass: draws only the object's depth into the shadow map, as the sun sees it (see ShadowMap.h)
	void drawShadow(Core* core, PSOManager* psos, ShaderManager* shaders, Matrix& sunViewProjection);
};
