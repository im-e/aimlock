#pragma once
#include <vector>
#include <cstring>
#include "Core/Core.h"
#include "Graphics/Mesh.h"
#include "Maths/Matrix.h"

// Instancing: draws the same mesh many times in one draw call.
//
// The mesh's vertices go in vertex buffer slot 0 as normal. This class owns a second vertex buffer,
// in slot 1, that holds one world matrix for each copy (instance). The input layout marks the slot 1
// data as PER_INSTANCE, so the GPU moves on to the next matrix for each copy instead of for each vertex.
//
// The buffer is in an upload heap so the CPU can write new matrices every frame (targets move and spin).
// It is split in two halves, one for each frame in flight, so we never write over matrices
// the GPU is still reading from the previous frame.
//
// By default each instance is one world matrix. Something else can be stored per instance by passing its
// size to init and using the update that takes a pointer (the particles store a position, size and colour).
class InstanceBuffer
{
public:
	ID3D12Resource* buffer = nullptr;
	unsigned char* mappedData = nullptr; // CPU pointer to the buffer, stays mapped
	D3D12_VERTEX_BUFFER_VIEW view = {};
	int maxInstances = 0;
	int instanceCount = 0; // How many instances the last update() wrote
	int stride = sizeof(Matrix); // Size of one instance's data in bytes

	void init(Core* core, int maximumInstances, int instanceSize = sizeof(Matrix))
	{
		maxInstances = maximumInstances;
		stride = instanceSize;

		D3D12_HEAP_PROPERTIES heapprops = {};
		heapprops.Type = D3D12_HEAP_TYPE_UPLOAD;
		heapprops.CreationNodeMask = 1;
		heapprops.VisibleNodeMask = 1;

		D3D12_RESOURCE_DESC desc = {};
		desc.Width = stride * maxInstances * 2; // Two halves, one per frame in flight
		desc.Height = 1;
		desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
		desc.DepthOrArraySize = 1;
		desc.MipLevels = 1;
		desc.SampleDesc.Count = 1;
		desc.SampleDesc.Quality = 0;
		desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

		core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &desc,
			D3D12_RESOURCE_STATE_GENERIC_READ, NULL, IID_PPV_ARGS(&buffer));
		buffer->Map(0, NULL, (void**)&mappedData);
	}

	// Copies this frame's world matrices into the buffer. Call once per frame, before draw().
	void update(Core* core, std::vector<Matrix>& worldMatrices)
	{
		if (worldMatrices.size() == 0)
		{
			update(core, NULL, 0);
			return;
		}
		update(core, &worldMatrices[0], (int)worldMatrices.size());
	}

	// Copies count instances, each stride bytes, into this frame's half of the buffer
	void update(Core* core, const void* data, int count)
	{
		instanceCount = count;
		if (instanceCount > maxInstances)
		{
			instanceCount = maxInstances; // Too many, only draw as many as fit
		}

		// Use the half of the buffer that belongs to this frame
		unsigned int offset = core->frameIndex() * maxInstances * stride;
		if (instanceCount > 0)
		{
			memcpy(mappedData + offset, data, instanceCount * stride);
		}

		view.BufferLocation = buffer->GetGPUVirtualAddress() + offset;
		view.StrideInBytes = stride;
		view.SizeInBytes = maxInstances * stride;
	}

	// Draws instanceCount copies of the mesh. The shader and PSO must already be set.
	void draw(Core* core, Mesh* mesh)
	{
		if (instanceCount == 0)
		{
			return;
		}

		D3D12_VERTEX_BUFFER_VIEW views[2] = { mesh->vbView, view };
		core->getCommandList()->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
		core->getCommandList()->IASetVertexBuffers(0, 2, views);
		core->getCommandList()->IASetIndexBuffer(&mesh->ibView);
		core->getCommandList()->DrawIndexedInstanced(mesh->numMeshIndices, instanceCount, 0, 0, 0);
	}

	// Input layout: the normal static vertex (slot 0) plus 4 rows of the world matrix (slot 1, per instance).
	// Must match VS_INPUT in LitInstancedVS.hlsl.
	static const D3D12_INPUT_LAYOUT_DESC& getLayout()
	{
		static const D3D12_INPUT_ELEMENT_DESC inputLayout[] = {
			{ "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
				D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
				D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
				D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			{ "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, D3D12_APPEND_ALIGNED_ELEMENT,
				D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
			// The last number (1) means "move to the next one after every 1 instance"
			{ "INSTANCEWORLD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
				D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
			{ "INSTANCEWORLD", 1, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
				D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
			{ "INSTANCEWORLD", 2, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
				D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
			{ "INSTANCEWORLD", 3, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, D3D12_APPEND_ALIGNED_ELEMENT,
				D3D12_INPUT_CLASSIFICATION_PER_INSTANCE_DATA, 1 },
		};
		static const D3D12_INPUT_LAYOUT_DESC desc = { inputLayout, 8 };
		return desc;
	}
};
