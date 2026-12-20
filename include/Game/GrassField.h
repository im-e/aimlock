#pragma once
#include <string>
#include <vector>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/InstanceBuffer.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Texture.h"
#include "Graphics/Light.h"
#include "Maths/Vec3.h"
#include "Maths/Matrix.h"

// A field of grass that sways in the wind.
//
// Three graphics techniques meet here:
//   - Alpha testing: each clump is a few flat quads with a picture of grass blades on them.
//     GrassPS.hlsl throws away the see-through pixels, so only the blades show.
//   - Instancing: every clump is the same mesh. One world matrix per clump goes into an
//     InstanceBuffer, and the whole field is drawn with one DrawIndexedInstanced call.
//   - Vertex shader animation: GrassVS.hlsl bends the tops of the blades with a sine wave over time (wind).
//
// The clumps are scattered at random over a rectangle of the level when the level loads.
class GrassField
{
public:
	// How far the tips of the blades move in the wind, in metres, and which way it blows (x, z)
	float windStrength = 0.12f;
	float windDirection[2] = { 0.8f, 0.6f };

	// Builds the clump mesh, scatters count clumps over the rectangle minX..maxX, minZ..maxZ (on the ground, y = 0)
	// and makes each one between minHeight and maxHeight metres tall.
	void init(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
		std::string textureFilename, int count, float minX, float maxX, float minZ, float maxZ,
		float minHeight, float maxHeight);

	// Draws every clump in one instanced draw call. time is seconds since the game started (drives the wind).
	void draw(Core* core, PSOManager* psos, ShaderManager* shaders, TextureManager* textures,
		Matrix& viewProjection, DirectionalLight& sun, Vec3& cameraPosition, float time);

private:
	// One clump: three quads standing up and crossing in the middle, like a star seen from above,
	// so it looks full from any direction. 1 metre wide and 1 metre tall, with its root at y = 0.
	void buildClumpMesh(Core* core);

	Mesh clumpMesh;
	InstanceBuffer instances;
	std::vector<Matrix> worldMatrices; // One per clump. Worked out once, the clumps don't move (only bend).
	std::string texture;
	bool loaded = false;
};
