#pragma once
#include <string>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Graphics/InstanceBuffer.h"
#include "Graphics/PSOManager.h"
#include "Graphics/ShaderManager.h"
#include "Maths/Vec3.h"
#include "Maths/Matrix.h"

// SHADOW MAPPING from the sun.
//
// Two passes each frame:
//   1. Shadow pass: draw everything that casts a shadow from the sun's point of view, into a depth-only
//      texture (the shadow map). Each texel ends up holding how far the sun can see in that direction,
//      i.e. the distance to the first thing the sunlight hits.
//   2. Normal pass: each lit pixel works out where it is in the shadow map (shadowViewProjection) and
//      compares its own distance from the sun with the stored one. If it is further away, something
//      is between it and the sun, so it is in shadow (getSunlight in Lighting.hlsli).
//
// The sun is a directional light (all its rays are parallel), so its projection is orthographic:
// a box shadowSize metres each way around the arena, looking along the sun's direction.
class ShadowMap
{
public:
	int size = 2048; // Width and height of the shadow map in texels

	ID3D12Resource* depthTexture = nullptr;
	ID3D12DescriptorHeap* dsvHeap = nullptr; // The shadow map's depth stencil view lives in its own small heap
	D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle;
	int heapOffset = 0; // Where its shader resource view is in the main descriptor heap

	D3D12_VIEWPORT viewport;
	D3D12_RECT scissorRect;

	// World space -> shadow map space. Copied into the sun so the lit shaders get it.
	Matrix viewProjection;

	void init(Core* core, PSOManager* psos, ShaderManager* shaders, int mapSize)
	{
		size = mapSize;

		// The texture. R32_TYPELESS because it is used in two ways: as a depth buffer (D32_FLOAT)
		// when it is drawn into, and as a normal texture (R32_FLOAT) when the lit shaders read it.
		D3D12_HEAP_PROPERTIES heapProps = {};
		heapProps.Type = D3D12_HEAP_TYPE_DEFAULT;
		heapProps.CreationNodeMask = 1;
		heapProps.VisibleNodeMask = 1;

		D3D12_RESOURCE_DESC desc = {};
		desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		desc.Width = size;
		desc.Height = size;
		desc.DepthOrArraySize = 1;
		desc.MipLevels = 1;
		desc.Format = DXGI_FORMAT_R32_TYPELESS;
		desc.SampleDesc.Count = 1;
		desc.SampleDesc.Quality = 0;
		desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		desc.Flags = D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL;

		D3D12_CLEAR_VALUE clearValue = {};
		clearValue.Format = DXGI_FORMAT_D32_FLOAT;
		clearValue.DepthStencil.Depth = 1.0f; // Cleared to "nothing in the way" (as far as the sun can see)

		// It starts in the state the lit shaders read it in. begin() and end() switch it back and forth.
		core->device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
			D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, &clearValue, IID_PPV_ARGS(&depthTexture));

		// Depth stencil view, for drawing into it
		D3D12_DESCRIPTOR_HEAP_DESC dsvHeapDesc = {};
		dsvHeapDesc.NumDescriptors = 1;
		dsvHeapDesc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_DSV;
		dsvHeapDesc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
		core->device->CreateDescriptorHeap(&dsvHeapDesc, IID_PPV_ARGS(&dsvHeap));
		dsvHandle = dsvHeap->GetCPUDescriptorHandleForHeapStart();

		D3D12_DEPTH_STENCIL_VIEW_DESC dsvDesc = {};
		dsvDesc.Format = DXGI_FORMAT_D32_FLOAT;
		dsvDesc.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
		dsvDesc.Flags = D3D12_DSV_FLAG_NONE;
		core->device->CreateDepthStencilView(depthTexture, &dsvDesc, dsvHandle);

		// Shader resource view, for reading it in the lit shaders (register t8)
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();
		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Format = DXGI_FORMAT_R32_FLOAT;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = 1;
		core->device->CreateShaderResourceView(depthTexture, &srvDesc, srvHandle);
		heapOffset = core->srvHeap.used - 1;

		viewport.TopLeftX = 0.0f;
		viewport.TopLeftY = 0.0f;
		viewport.Width = (float)size;
		viewport.Height = (float)size;
		viewport.MinDepth = 0.0f;
		viewport.MaxDepth = 1.0f;
		scissorRect.left = 0;
		scissorRect.top = 0;
		scissorRect.right = size;
		scissorRect.bottom = size;

		// Depth only shaders: one for normal meshes and one for instanced meshes (the targets)
		shaders->load(core, "Shadow", "resources/shaders/ShadowVS.hlsl", "resources/shaders/ShadowPS.hlsl");
		psos->createShadowPSO(core, "Shadow", shaders->find("Shadow")->vertexShader,
			shaders->find("Shadow")->pixelShader, VertexLayoutCache::getStaticLayout());
		shaders->load(core, "ShadowInstanced", "resources/shaders/ShadowInstancedVS.hlsl", "resources/shaders/ShadowPS.hlsl");
		psos->createShadowPSO(core, "ShadowInstanced", shaders->find("ShadowInstanced")->vertexShader,
			shaders->find("ShadowInstanced")->pixelShader, InstanceBuffer::getLayout());
	}

	// Points the sun's camera at the arena. sunDirection is the way the light travels,
	// centre is the middle of the area to cover and halfSize is how far it reaches each way, in metres.
	void lookAtArena(Vec3 sunDirection, Vec3 centre, float halfSize)
	{
		// Put the sun's camera back along the light direction, far enough that nothing is behind it
		float distanceBack = 100.0f;
		Vec3 sunPosition = centre - sunDirection * distanceBack;

		// lookAt needs an "up" that isn't the same as the way it looks. Straight up works unless the sun
		// is right overhead, then use +Z instead.
		Vec3 up = Vec3(0.0f, 1.0f, 0.0f);
		if (fabsf(sunDirection.y) > 0.99f)
		{
			up = Vec3(0.0f, 0.0f, 1.0f);
		}
		Matrix view = Matrix::lookAt(sunPosition, centre, up);

		// Orthographic: parallel rays, no perspective. Depth goes from 1 m to 200 m from the sun's camera.
		Matrix projection = Matrix::orthographic(halfSize * 2.0f, halfSize * 2.0f, 1.0f, distanceBack * 2.0f);

		viewProjection = projection.mul(view);
	}

	// Starts the shadow pass: draw shadow casters with the "Shadow" / "ShadowInstanced" shaders after this
	void begin(Core* core)
	{
		ID3D12GraphicsCommandList4* commandList = core->getCommandList();

		// Read by the shaders last frame, now it is going to be drawn into
		Barrier::add(depthTexture, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, D3D12_RESOURCE_STATE_DEPTH_WRITE, commandList);

		// No colour target, only depth
		commandList->OMSetRenderTargets(0, NULL, FALSE, &dsvHandle);
		commandList->ClearDepthStencilView(dsvHandle, D3D12_CLEAR_FLAG_DEPTH, 1.0f, 0, 0, NULL);
		commandList->RSSetViewports(1, &viewport);
		commandList->RSSetScissorRects(1, &scissorRect);
	}

	// Ends the shadow pass, goes back to drawing to the screen and gives the lit shaders the shadow map
	void end(Core* core)
	{
		ID3D12GraphicsCommandList4* commandList = core->getCommandList();
		Barrier::add(depthTexture, D3D12_RESOURCE_STATE_DEPTH_WRITE, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, commandList);

		core->setMainRenderTarget();

		// The shadow map has its own descriptor table (root parameter 3, register t8), so binding it here
		// lasts for every lit draw this frame, and doesn't get in the way of each object's own textures
		D3D12_GPU_DESCRIPTOR_HANDLE handle = core->srvHeap.gpuHandle;
		handle.ptr = handle.ptr + (UINT64)heapOffset * (UINT64)core->srvHeap.incrementSize;
		commandList->SetGraphicsRootDescriptorTable(3, handle);
	}
};
