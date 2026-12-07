#pragma once
#include <string>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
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

	Mesh* mesh = nullptr;     // The shape to draw (not owned, the Game keeps the meshes)
	std::string shaderName;   // Shader and PSO to draw it with

	void init(std::string objectName, Mesh* objectMesh, std::string objectShaderName);

	// Builds the world matrix from position, rotation and scale: World = T * R * S
	Matrix getWorldMatrix();

	void draw(Core* core, PSOManager* psos, ShaderManager* shaders, Matrix& viewProjection);
};
