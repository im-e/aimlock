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

void GameObject::draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
	Matrix& viewProjection, DirectionalLight& sun, Vec3& cameraPosition)
{
	if (mesh == nullptr)
	{
		return;
	}

	// Vertex shader constants
	Matrix world = getWorldMatrix();
	shaders->updateConstantVS(shaderName, "staticMeshBuffer", "W", &world);
	shaders->updateConstantVS(shaderName, "staticMeshBuffer", "VP", &viewProjection);

	// Pixel shader constants: the sun, then this object's material
	sun.upload(shaders, shaderName, cameraPosition);
	shaders->updateConstantPS(shaderName, "lightBuffer", "objectColour", &colour);
	shaders->updateConstantPS(shaderName, "lightBuffer", "uvScale", uvScale);
	shaders->updateConstantPS(shaderName, "lightBuffer", "shininess", &shininess);
	shaders->updateConstantPS(shaderName, "lightBuffer", "specularStrength", &specularStrength);

	shaders->apply(core, shaderName);
	psos->bind(core, shaderName);

	if (textureFilename != "" && normalMapFilename != "")
	{
		// Normal mapped: the colour texture and normal map sit side by side in the heap (t0 and t1),
		// so pointing the table at the colour texture binds both
		shaders->updateTexturePS(core, shaderName, "tex", textures->findPair(textureFilename, normalMapFilename));
	}
	else if (textureFilename != "")
	{
		shaders->updateTexturePS(core, shaderName, "tex", textures->find(textureFilename));
	}

	mesh->draw(core);
}

void GameObject::drawShadow(Core* core, PSOManager* psos, ShaderManager* shaders, Matrix& sunViewProjection)
{
	if (mesh == nullptr)
	{
		return;
	}

	// Same world matrix as the normal draw, but seen from the sun. No textures or lighting, only depth.
	Matrix world = getWorldMatrix();
	shaders->updateConstantVS("Shadow", "shadowBuffer", "W", &world);
	shaders->updateConstantVS("Shadow", "shadowBuffer", "VP", &sunViewProjection);
	shaders->apply(core, "Shadow");
	psos->bind(core, "Shadow");
	mesh->draw(core);
}
