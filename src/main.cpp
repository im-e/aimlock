#define _USE_MATH_DEFINES
#include <Windows.h>
#include "Platform/Window.h"
#include "Core/Core.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Graphics/Mesh.h"
#include "Geometry/Plane.h"
#include "Geometry/Cube.h"
#include "Geometry/Sphere.h"
#include "Geometry/StaticMesh.h"
#include "Core/Timer.h"
#include "Maths/Vec3.h"
#include "Maths/Vec4.h"
#include "Maths/Colour.h"
#include "Maths/Matrix.h"

#define WIDTH 1024
#define HEIGHT 1024

extern "C" {
	_declspec(dllexport) DWORD NvOptimusEnablement = 0x00000001;
}

struct alignas(16) ConstantBuffer1
{
	float time;
};

struct alignas(16) ConstantBuffer2
{
	float time;
	float padding[3];
	Vec4 lights[4];
};

struct PRIM_VERTEX
{
	Vec3 position;
	Colour colour;
};

class ScreenSpaceTriangle
{
public:
	PRIM_VERTEX vertices[3];

	ID3D12Resource* vertexBuffer;
	D3D12_VERTEX_BUFFER_VIEW vbView;

	D3D12_INPUT_ELEMENT_DESC inputLayout[2];
	D3D12_INPUT_LAYOUT_DESC inputLayoutDesc;

	void init(Core* core)
	{
		vertices[0].position = Vec3(0, 1.0f, 0);
		vertices[0].colour = Colour(0, 1.0f, 0);
		vertices[1].position = Vec3(-1.0f, -1.0f, 0);
		vertices[1].colour = Colour(1.0f, 0, 0);
		vertices[2].position = Vec3(1.0f, -1.0f, 0);
		vertices[2].colour = Colour(0, 0, 1.0f);

		init(core, &vertices[0], sizeof(PRIM_VERTEX), 3);

		inputLayout[0] = { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };
		inputLayout[1] = { "COLOUR", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
			D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 };

		inputLayoutDesc.NumElements = 2;
		inputLayoutDesc.pInputElementDescs = inputLayout;
	}

	void init(Core* core, void* vertices, int vertexSizeInBytes, int numVertices)
	{
		D3D12_HEAP_PROPERTIES heapprops = {};
		heapprops.Type = D3D12_HEAP_TYPE_DEFAULT;
		heapprops.CreationNodeMask = 1;
		heapprops.VisibleNodeMask = 1;

		D3D12_RESOURCE_DESC vbDesc = {};
		vbDesc.Width = numVertices * vertexSizeInBytes;
		vbDesc.Height = 1;
		vbDesc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		vbDesc.DepthOrArraySize = 1;
		vbDesc.MipLevels = 1;
		vbDesc.SampleDesc.Count = 1;
		vbDesc.SampleDesc.Quality = 0;
		vbDesc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

		core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &vbDesc,
			D3D12_RESOURCE_STATE_COMMON, NULL, IID_PPV_ARGS(&vertexBuffer));

		core->uploadResource(vertexBuffer, vertices, numVertices * vertexSizeInBytes,
			D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);

		vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
		vbView.StrideInBytes = vertexSizeInBytes;
		vbView.SizeInBytes = numVertices * vertexSizeInBytes;
	}

	void draw(Core* core)
	{
		core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		core->getCommandList()->IASetVertexBuffers(0, 1, &vbView);
		core->getCommandList()->DrawInstanced(3, 1, 0, 0);
	}
};

// Holds the primitive, its shaders and its state
class Triangle
{
public:
	ScreenSpaceTriangle prim;

	ShaderManager shaders;

	PSOManager psos;

	void init(Core* core)
	{
		prim.init(core);

		// TrianglePS.hlsl = pulse with time, TriangleLightsPS.hlsl = spinning lights
		shaders.load(core, "Triangle", "resources/shaders/TriangleVS.hlsl", "resources/shaders/TriangleLightsPS.hlsl");

		psos.createPSO(core, "Triangle", shaders.find("Triangle")->vertexShader, shaders.find("Triangle")->pixelShader, prim.inputLayoutDesc);
	}

	void draw(Core* core, ConstantBuffer2* cb)
	{
		core->beginRenderPass();
		shaders.updateConstantPS("Triangle", "bufferName", "time", &cb->time);
		shaders.updateConstantPS("Triangle", "bufferName", "lights", cb->lights);
		shaders.apply(core, "Triangle");
		psos.bind(core, "Triangle");
		prim.draw(core);
	}
};

int WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PSTR lpCmdLine, int nCmdShow)
{
	Window window;
	window.create(WIDTH, HEIGHT, "My Window");

	Core core;
	core.init(window.hwnd, WIDTH, HEIGHT);

	PSOManager psos;
	ShaderManager shaders;

	Plane plane;
	plane.init(&core, &psos, &shaders);

	Cube cube;
	cube.init(&core, &psos, &shaders);

	Sphere sphere;
	sphere.init(&core, &psos, &shaders, 16, 24, 1.0f);

	TextureManager textures;

	StaticMesh tree;
	tree.init(&core, &psos, &shaders, &textures, "resources/models/acacia_003.gem");

	Matrix projection = Matrix::perspective(0.1f, 100.0f, (float)WIDTH / (float)HEIGHT, 45.0f);
	Matrix planeWorld = Matrix::translation(Vec3(0, 0, -5.0f));
	Matrix cubeWorld;
	Matrix sphereWorld = Matrix::translation(Vec3(0, 0, 5.0f));
	Matrix treeWorld = Matrix::translation(Vec3(-6.0f, 0, 0)).mul(Matrix::scaling(Vec3(0.01f, 0.01f, 0.01f)));

	Timer timer;
	float t = 0;

	while (1)
	{
		core.beginFrame();
		window.processMessages();
		if (window.keys[VK_ESCAPE] == 1)
		{
			break;
		}

		t += timer.dt();
		Vec3 from = Vec3(11 * cos(t), 5, 11 * sinf(t));
		Matrix v = Matrix::lookAt(from, Vec3(0, 1, 0), Vec3(0, 1, 0));
		Matrix vp = projection.mul(v);

		core.beginRenderPass();
		shaders.updateConstantVS("StaticModelUntextured", "staticMeshBuffer", "W", &planeWorld);
		shaders.updateConstantVS("StaticModelUntextured", "staticMeshBuffer", "VP", &vp);
		plane.draw(&core, &psos, &shaders);

		cubeWorld = Matrix();
		shaders.updateConstantVS("StaticModelUntextured", "staticMeshBuffer", "W", &cubeWorld);
		shaders.updateConstantVS("StaticModelUntextured", "staticMeshBuffer", "VP", &vp);
		cube.draw(&core, &psos, &shaders);
		cubeWorld = Matrix::translation(Vec3(5.0f, 0, 0));
		shaders.updateConstantVS("StaticModelUntextured", "staticMeshBuffer", "W", &cubeWorld);
		shaders.updateConstantVS("StaticModelUntextured", "staticMeshBuffer", "VP", &vp);
		cube.draw(&core, &psos, &shaders);

		shaders.updateConstantVS("StaticModelUntextured", "staticMeshBuffer", "W", &sphereWorld);
		shaders.updateConstantVS("StaticModelUntextured", "staticMeshBuffer", "VP", &vp);
		sphere.draw(&core, &psos, &shaders);

		shaders.updateConstantVS("StaticModel", "staticMeshBuffer", "W", &treeWorld);
		shaders.updateConstantVS("StaticModel", "staticMeshBuffer", "VP", &vp);
		tree.draw(&core, &psos, &shaders, &textures);

		core.finishFrame();
	}
	core.flushGraphicsQueue();
}
