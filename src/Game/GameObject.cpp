#include "Game/GameObject.h"

void GameObject::init(std::string objectName, Mesh* objectMesh, std::string objectShaderName)
{
	name = objectName;
	mesh = objectMesh;
	shaderName = objectShaderName;
}

Matrix GameObject::getWorldMatrix()
{
	// Rotation is stored in degrees because it is easier to type in, but the matrix functions want radians
	float degToRad = (float)M_PI / 180.0f;

	Matrix translate = Matrix::translation(position);
	Matrix rotate = Matrix::rotateY(rotation.y * degToRad)
		.mul(Matrix::rotateX(rotation.x * degToRad))
		.mul(Matrix::rotateZ(rotation.z * degToRad));
	Matrix scaling = Matrix::scaling(scale);

	// Scale first, then rotate, then move it into place
	return translate.mul(rotate).mul(scaling);
}

void GameObject::draw(Core* core, PSOManager* psos, ShaderManager* shaders, Matrix& viewProjection)
{
	if (mesh == nullptr)
	{
		return;
	}

	Matrix world = getWorldMatrix();
	shaders->updateConstantVS(shaderName, "staticMeshBuffer", "W", &world);
	shaders->updateConstantVS(shaderName, "staticMeshBuffer", "VP", &viewProjection);

	shaders->apply(core, shaderName);
	psos->bind(core, shaderName);
	mesh->draw(core);
}
