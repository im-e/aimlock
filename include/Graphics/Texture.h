#pragma once
#include <string>
#include <map>
#include <vector>
#include "Core/Core.h"
// stb_image's implementation is compiled once, in src/External/stb_image.cpp
#include "External/stb_image.h"

// ---------------------------------------------------------------
// Mipmaps
// ---------------------------------------------------------------
// A mipmap is a chain of smaller copies of a texture: full size, half size, quarter size... down to 1 x 1.
// When a texture is far away, one screen pixel covers lots of texels. Sampling only the full size
// image then picks a different texel each frame as the camera moves, which makes distant grass and
// ground shimmer. The GPU instead picks the mip level whose texels are about the size of a screen pixel,
// and the trilinear sampler (D3D12_FILTER_ANISOTROPIC / MIN_MAG_MIP_LINEAR in Core.cpp) blends between levels.
// D3D12 has no GenerateMips function, so the levels are made here on the CPU when the texture is loaded.

// How many mip levels a texture of this size has, e.g. 1024 x 1024 has 11 (1024, 512, ... 2, 1)
static int countMipLevels(int width, int height)
{
	int levels = 1;
	while (width > 1 || height > 1)
	{
		width = width / 2;
		height = height / 2;
		if (width < 1) width = 1;
		if (height < 1) height = 1;
		levels++;
	}
	return levels;
}

// Makes the next mip level: each new pixel is the average of a 2 x 2 block of the bigger image (a box filter).
// Pixels are RGBA, 4 bytes each.
static void makeSmallerMip(const unsigned char* source, int sourceWidth, int sourceHeight,
	unsigned char* destination, int width, int height)
{
	for (int y = 0; y < height; y++)
	{
		for (int x = 0; x < width; x++)
		{
			float red = 0.0f;
			float green = 0.0f;
			float blue = 0.0f;
			float alpha = 0.0f;
			for (int dy = 0; dy < 2; dy++)
			{
				for (int dx = 0; dx < 2; dx++)
				{
					// Stay inside the image when the size is odd (e.g. 5 pixels wide makes 2)
					int sx = x * 2 + dx;
					int sy = y * 2 + dy;
					if (sx >= sourceWidth) sx = sourceWidth - 1;
					if (sy >= sourceHeight) sy = sourceHeight - 1;
					const unsigned char* pixel = source + (sy * sourceWidth + sx) * 4;

					// Colours are weighted by alpha, so the (often black) colour of see-through pixels
					// doesn't bleed into the edges of grass blades and leaves as a dark outline
					float a = pixel[3] / 255.0f;
					red += pixel[0] * a;
					green += pixel[1] * a;
					blue += pixel[2] * a;
					alpha += a;
				}
			}

			unsigned char* out = destination + (y * width + x) * 4;
			if (alpha > 0.0f)
			{
				out[0] = (unsigned char)(red / alpha + 0.5f);
				out[1] = (unsigned char)(green / alpha + 0.5f);
				out[2] = (unsigned char)(blue / alpha + 0.5f);
			}
			else
			{
				out[0] = 0;
				out[1] = 0;
				out[2] = 0;
			}
			out[3] = (unsigned char)(alpha / 4.0f * 255.0f + 0.5f);
		}
	}
}

// Fraction of pixels (0 to 1) that pass the alpha test (alpha >= 0.5, the same test as the shaders)
// if their alpha is multiplied by scale
static float alphaCoverage(const unsigned char* pixels, int pixelCount, float scale)
{
	int passed = 0;
	for (int i = 0; i < pixelCount; i++)
	{
		if (pixels[i * 4 + 3] * scale >= 127.5f)
		{
			passed++;
		}
	}
	return (float)passed / (float)pixelCount;
}

// Alpha tested textures (grass, leaves) have a problem with mipmaps: averaging blurs the alpha, so in the
// small levels fewer pixels are above 0.5 and the grass gets thinner and thinner in the distance.
// This scales up the alpha of a mip level until the same fraction of pixels pass the test as in the
// full size image. Opaque textures are all alpha 255, so nothing changes for them.
static void keepAlphaCoverage(unsigned char* pixels, int pixelCount, float wantedCoverage)
{
	float scale = 1.0f;
	while (alphaCoverage(pixels, pixelCount, scale) < wantedCoverage && scale < 4.0f)
	{
		scale += 0.05f;
	}
	for (int i = 0; i < pixelCount; i++)
	{
		float alpha = pixels[i * 4 + 3] * scale;
		if (alpha > 255.0f)
		{
			alpha = 255.0f;
		}
		pixels[i * 4 + 3] = (unsigned char)alpha;
	}
}

class Texture
{
public:
	ID3D12Resource* tex;
	int heapOffset;
	int width = 0;  // Size in pixels
	int height = 0;

	// Make mipmaps when the texture is loaded. Turn off before init for textures that are always drawn
	// at their real size and read texel by texel (the HUD font does its own outline from neighbouring texels).
	bool useMipmaps = true;
	int mipLevels = 1;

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

		// Mipmaps are made from 4 channel (RGBA) pixels only
		mipLevels = 1;
		if (useMipmaps && channels == 4)
		{
			mipLevels = countMipLevels(width, height);
		}

		// Make every mip level. Level 0 is the image itself, each level after is half the size of the one before.
		std::vector<unsigned char*> levelPixels;
		std::vector<int> levelWidths;
		std::vector<int> levelHeights;
		levelPixels.push_back((unsigned char*)data);
		levelWidths.push_back(width);
		levelHeights.push_back(height);
		float fullSizeCoverage = 1.0f;
		if (mipLevels > 1)
		{
			fullSizeCoverage = alphaCoverage((unsigned char*)data, width * height, 1.0f);
		}
		for (int level = 1; level < mipLevels; level++)
		{
			int levelWidth = levelWidths[level - 1] / 2;
			int levelHeight = levelHeights[level - 1] / 2;
			if (levelWidth < 1) levelWidth = 1;
			if (levelHeight < 1) levelHeight = 1;

			unsigned char* pixels = new unsigned char[levelWidth * levelHeight * 4];
			makeSmallerMip(levelPixels[level - 1], levelWidths[level - 1], levelHeights[level - 1],
				pixels, levelWidth, levelHeight);
			if (fullSizeCoverage < 1.0f)
			{
				keepAlphaCoverage(pixels, levelWidth * levelHeight, fullSizeCoverage);
			}

			levelPixels.push_back(pixels);
			levelWidths.push_back(levelWidth);
			levelHeights.push_back(levelHeight);
		}

		D3D12_HEAP_PROPERTIES heapDesc;
		memset(&heapDesc, 0, sizeof(D3D12_HEAP_PROPERTIES));
		heapDesc.Type = D3D12_HEAP_TYPE_DEFAULT;

		D3D12_RESOURCE_DESC textureDesc;
		memset(&textureDesc, 0, sizeof(D3D12_RESOURCE_DESC));
		textureDesc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
		textureDesc.Width = width;
		textureDesc.Height = height;
		textureDesc.DepthOrArraySize = 1;
		textureDesc.MipLevels = mipLevels;
		textureDesc.Format = format;
		textureDesc.SampleDesc.Count = 1;
		textureDesc.SampleDesc.Quality = 0;
		textureDesc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN;
		textureDesc.Flags = D3D12_RESOURCE_FLAG_NONE;

		core->device->CreateCommittedResource(&heapDesc, D3D12_HEAP_FLAG_NONE, &textureDesc,
			D3D12_RESOURCE_STATE_COPY_DEST, NULL, IID_PPV_ARGS(&tex));

		// Ask D3D12 where each mip level goes in the upload buffer. The GPU wants every row to start
		// on a 256 byte boundary (RowPitch), so the rows can't just be packed together.
		// (Without this, images whose rows aren't a multiple of 256 bytes, e.g. 50 pixels wide, come out skewed.)
		D3D12_RESOURCE_DESC desc = tex->GetDesc();
		unsigned long long totalSize = 0;
		std::vector<D3D12_PLACED_SUBRESOURCE_FOOTPRINT> footprints(mipLevels);
		core->device->GetCopyableFootprints(&desc, 0, mipLevels, 0, &footprints[0], NULL, NULL, &totalSize);

		// Copy each level's rows into the upload buffer at the place D3D12 asked for
		unsigned char* uploadData = new unsigned char[totalSize];
		memset(uploadData, 0, totalSize);
		for (int level = 0; level < mipLevels; level++)
		{
			unsigned int rowSize = levelWidths[level] * channels;
			unsigned int rowPitch = footprints[level].Footprint.RowPitch;
			unsigned char* levelStart = uploadData + footprints[level].Offset;
			for (int y = 0; y < levelHeights[level]; y++)
			{
				memcpy(levelStart + y * rowPitch, levelPixels[level] + y * rowSize, rowSize);
			}
		}
		core->uploadResource(tex, uploadData, (unsigned int)totalSize,
			D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE, &footprints[0], mipLevels);
		delete[] uploadData;

		// Free the levels made here (level 0 belongs to whoever called init)
		for (int level = 1; level < mipLevels; level++)
		{
			delete[] levelPixels[level];
		}

		heapOffset = createView(core);
	}

	// Makes a shader resource view (SRV) of this texture in the next free slot of the descriptor heap,
	// and returns which slot it went in. A texture can have more than one view (see TextureManager::loadPair).
	int createView(Core* core)
	{
		D3D12_CPU_DESCRIPTOR_HANDLE srvHandle = core->srvHeap.getNextCPUHandle();

		D3D12_SHADER_RESOURCE_VIEW_DESC srvDesc = {};
		srvDesc.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
		srvDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		srvDesc.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
		srvDesc.Texture2D.MipLevels = mipLevels; // The view can see every mip level
		core->device->CreateShaderResourceView(tex, &srvDesc, srvHandle);

		return core->srvHeap.used - 1;
	}
};

// Links a filename to a texture so each texture is only loaded once
class TextureManager
{
public:
	std::map<std::string, Texture*> textures;

	// Where each colour + normal map pair starts in the descriptor heap (see loadPair)
	std::map<std::string, int> pairs;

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

	// Normal mapping needs two textures at once: the colour texture in t0 and the normal map in t1.
	// The shader reads its textures through one descriptor table, which is a run of views that sit
	// next to each other in the heap. The two textures were not always loaded one after the other,
	// so make a fresh view of each here, side by side, and remember where the pair starts.
	void loadPair(Core* core, std::string colourFilename, std::string normalFilename)
	{
		std::string key = colourFilename + "|" + normalFilename;
		if (pairs.find(key) != pairs.end())
		{
			return;
		}
		load(core, colourFilename);
		load(core, normalFilename);
		int first = textures[colourFilename]->createView(core); // t0
		textures[normalFilename]->createView(core);             // t1, the very next slot
		pairs.insert({ key, first });
	}

	// Heap slot of a pair made by loadPair. Pass it to updateTexturePS for "tex" and the normal map comes with it.
	int findPair(std::string colourFilename, std::string normalFilename)
	{
		return pairs[colourFilename + "|" + normalFilename];
	}

	// The texture itself, e.g. to read its size. Load it first.
	Texture* get(std::string filename)
	{
		return textures[filename];
	}
};
