#pragma once
#include <string>
#include <map>
#include "Core/Core.h"
// stb_image's implementation is compiled once, in src/External/stb_image.cpp
#include "External/stb_image.h"

class Texture
{
public:
	ID3D12Resource* tex;
	int heapOffset;
	int width = 0;  // Size in pixels
	int height = 0;

	void load(Core* core, std::string filename)
	{
		int width = 0;
		int height = 0;
		int channels = 0;
		unsigned char* texels = stbi_load(filename.c_str(), &width, &height, &channels, 0);
		if (channels == 3) {
			channels = 4;
			unsigned char* texelsWithAlpha = new unsigned char[width * height * channels];
			for (int i = 0; i < (width * height); i++) {
				texelsWithAlpha[i * 4] = texels[i * 3];
				texelsWithAlpha[(i * 4) + 1] = texels[(i * 3) + 1];
				texelsWithAlpha[(i * 4) + 2] = texels[(i * 3) + 2];
				texelsWithAlpha[(i * 4) + 3] = 255;
			}
			init(core, width, height, channels, texelsWithAlpha);
			delete[] texelsWithAlpha;
		} else {
			init(core, width, height, channels, texels);
		}
		stbi_image_free(texels);
	}

	void init(Core* core, int textureWidth, int textureHeight, int channels, void* data)
	{
		width = textureWidth;
		height = textureHeight;
		DXGI_FORMAT format = DXGI_FORMAT_R8G8B8A8_UNORM;

		D3D12_HEAP_PROPERTIES heapDesc;
		memset(&heapDesc, 0, sizeof(D3D12_HEAP_PROPERTIES));
		heapDesc.Type = D3D12_HEAP_TYPE_DEFAULT;

		D3D12_RESOURCE_DESC textureDesc;
		memset(&textureDesc, 0, sizeof(D3D12_RESOURCE_DESC));
		textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		textureDesc.Width = width;
		textureDesc.Height = height;
		textureDesc.DepthOrArraySize = 1;
		textureDesc.MipLevels = 1;
		textureDesc.Format = format;
		textureDesc.SampleDesc.Count = 1;
		textureDesc.SampleDesc.Quality = 0;
		textureDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		textureDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

		core->device->CreateCommittedResource(&heapDesc, D3D12_HEAP_FLAG_NONE, &textureDesc,
			D3D12_RESOURCE_STATE_COPY_DEST, NULL, IID_PPV_ARGS(&tex));

		D3D12_RESOURCE_DESC desc = tex->GetDesc();
		unsigned long long size;
		D3D12_PLACED_SUBRESOURCE_FOOTPRINT footprint;
		core->device->GetCopyableFootprints(&desc, 0, 1, 0, &footprint, NULL, NULL, &size);

		// The GPU wants every row of the upload to start on a 256 byte boundary. The image rows are packed
		// together with no gaps, so copy them into a buffer where each row is padded out to that size.
		// (Without this, images whose rows aren't a multiple of 256 bytes, e.g. 50 pixels wide, come out skewed.)
		unsigned int rowSize = width * channels;
		unsigned int alignedWidth = (rowSize + 255) & ~255;
		unsigned char* paddedData = new unsigned char[alignedWidth * height];
		memset(paddedData, 0, alignedWidth * height);
		for (int y = 0; y < height; y++)
		{
			memcpy(paddedData + y * alignedWidth, (unsigned char*)data + y * rowSize, rowSize);
		}
		core->uploadResource(tex, paddedData, alignedWidth * height,
			D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, &footprint);
		delete[] paddedData;

		D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();

		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Format = format;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = 1;
		core->device->CreateShaderResourceView(tex, &srvDesc, srvHandle);

		heapOffset = core->srvHeap.used - 1;
	}
};

// Links a filename to a texture so each texture is only loaded once
class TextureManager
{
public:
	std::map<std::string, Texture*> textures;

	void load(Core* core, std::string filename)
	{
		if (textures.find(filename) != textures.end())
		{
			return;
		}
		Texture* texture = new Texture();
		texture->load(core, filename);
		textures.insert({ filename, texture });
	}

	// Index of the texture in the descriptor heap
	int find(std::string filename)
	{
		return textures[filename]->heapOffset;
	}

	// The texture itself, e.g. to read its size. Load it first.
	Texture* get(std::string filename)
	{
		return textures[filename];
	}
};
