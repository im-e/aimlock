#include "Engine/Graphics/Texture.h"
#include "Engine/External/stb_image.h" //the implementation is compiled once, in src/Engine/External/stb_image.cpp
#include <cmath>
#include <algorithm>

//---------------------------------------------------------------------------------------------
//sRGB <-> linear
//sRGB spends more of its 256 steps on dark values because eyes are better at telling dark shades apart.
//averaging the stored numbers directly treats them as if they were linear, which pulls every mip darker,
//so colour textures are decoded to linear, averaged, then encoded again
//---------------------------------------------------------------------------------------------

static float srgbToLinear(float c)
{
    return (c <= 0.04045f) ? c / 12.92f : powf((c + 0.055f) / 1.055f, 2.4f);
}

static float linearToSrgb(float c)
{
    return (c <= 0.0031308f) ? c * 12.92f : 1.055f * powf(c, 1.0f / 2.4f) - 0.055f;
}

//only 256 possible inputs, so decode them all once instead of calling powf for every texel
static const float* srgbDecodeTable()
{
    static float table[256];
    static bool built = false;
    if (!built)
    {
        for (int i = 0; i < 256; i++)
            table[i] = srgbToLinear(i / 255.0f);
        built = true;
    }
    return table;
}

static unsigned char toByte(float v)
{
    v = std::clamp(v, 0.0f, 1.0f);
    return (unsigned char)(v * 255.0f + 0.5f); //+0.5 rounds to nearest instead of always down
}

//---------------------------------------------------------------------------------------------

UINT Texture::countMips(UINT w, UINT h)
{
    UINT levels = 1;
    while (w > 1 || h > 1)
    {
        w = std::max(1u, w / 2);
        h = std::max(1u, h / 2);
        levels++;
    }
    return levels;
}

void Texture::buildMipChain(const unsigned char* rgba, UINT w, UINT h, bool srgb, UINT levels,
    std::vector<std::vector<unsigned char>>& mips)
{
    const float* decode = srgbDecodeTable();

    mips.resize(levels);
    mips[0].assign(rgba, rgba + (size_t)w * h * 4);

    UINT parentW = w, parentH = h;
    for (UINT level = 1; level < levels; level++)
    {
        //max(1, size / 2) so a 256x64 texture keeps going (128x32 ... 4x1, 2x1, 1x1) instead of hitting 0
        UINT childW = std::max(1u, parentW / 2);
        UINT childH = std::max(1u, parentH / 2);
        const std::vector<unsigned char>& parent = mips[level - 1];
        std::vector<unsigned char>& child = mips[level];
        child.resize((size_t)childW * childH * 4);

        for (UINT y = 0; y < childH; y++)
        {
            //clamped, so an odd edge (or a side that's already 1 wide) reuses its last row/column
            UINT y0 = std::min(y * 2, parentH - 1);
            UINT y1 = std::min(y * 2 + 1, parentH - 1);
            for (UINT x = 0; x < childW; x++)
            {
                UINT x0 = std::min(x * 2, parentW - 1);
                UINT x1 = std::min(x * 2 + 1, parentW - 1);
                const unsigned char* p[4] =
                {
                    &parent[((size_t)y0 * parentW + x0) * 4],
                    &parent[((size_t)y0 * parentW + x1) * 4],
                    &parent[((size_t)y1 * parentW + x0) * 4],
                    &parent[((size_t)y1 * parentW + x1) * 4],
                };
                unsigned char* out = &child[((size_t)y * childW + x) * 4];

                for (int c = 0; c < 3; c++)
                {
                    if (srgb)
                    {
                        float sum = decode[p[0][c]] + decode[p[1][c]] + decode[p[2][c]] + decode[p[3][c]];
                        out[c] = toByte(linearToSrgb(sum * 0.25f));
                    }
                    else
                    {
                        //+2 rounds the integer divide by 4 to nearest
                        out[c] = (unsigned char)((p[0][c] + p[1][c] + p[2][c] + p[3][c] + 2) / 4);
                    }
                }
                //alpha is coverage, not a colour, so it's always averaged as it is
                out[3] = (unsigned char)((p[0][3] + p[1][3] + p[2][3] + p[3][3] + 2) / 4);
            }
        }
        parentW = childW;
        parentH = childH;
    }
}

bool Texture::create(Core* core, const unsigned char* rgba, UINT _width, UINT _height, TextureUsage usage, bool generateMips)
{
    release();
    width = _width;
    height = _height;
    format = (usage == TextureUsage::Colour) ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM;
    mipLevels = generateMips ? countMips(width, height) : 1;

    std::vector<std::vector<unsigned char>> mips;
    buildMipChain(rgba, width, height, usage == TextureUsage::Colour, mipLevels, mips);

    D3D12_HEAP_PROPERTIES heapProps = {};
    heapProps.Type = D3D12_HEAP_TYPE_DEFAULT; //vram, the cpu can't touch it, so it gets there via an upload buffer

    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    desc.Width = width;
    desc.Height = height;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = (UINT16)mipLevels;
    desc.Format = format; //made in the format it'll be viewed as, so the SRV can't disagree with it
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_UNKNOWN; //let the driver swizzle it however its gpu likes
    desc.Flags = D3D12_RESOURCE_FLAG_NONE;

    //starts in COPY_DEST since the first thing that happens to it is the upload
    CHECK(core->device->CreateCommittedResource(&heapProps, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_COPY_DEST, nullptr, IID_PPV_ARGS(&resource)));

    std::vector<const void*> subresources;
    for (const std::vector<unsigned char>& level : mips)
        subresources.push_back(level.data());
    core->uploadTexture(resource, subresources, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    return true;
}

bool Texture::load(Core* core, const std::string& filename, TextureUsage usage, bool generateMips)
{
    int w = 0, h = 0, channelsInFile = 0;
    //last argument 4 = always give back RGBA, whatever the file has (a jpg has no alpha, so it gets 255)
    unsigned char* pixels = stbi_load(filename.c_str(), &w, &h, &channelsInFile, 4);
    if (!pixels)
    {
        std::string msg = "Texture: couldn't load " + filename + " (" + stbi_failure_reason() + ")\n";
        OutputDebugStringA(msg.c_str());
        return false;
    }

    bool ok = create(core, pixels, (UINT)w, (UINT)h, usage, generateMips);
    stbi_image_free(pixels);
    return ok;
}

void Texture::createSRV(Core* core, D3D12_CPU_DESCRIPTOR_HANDLE destination) const
{
    D3D12_SHADER_RESOURCE_VIEW_DESC srv = {};
    srv.Format = format;
    srv.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    srv.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    srv.Texture2D.MostDetailedMip = 0;
    srv.Texture2D.MipLevels = mipLevels; //all of them, with 1 here the sampler could only ever read the full size
    core->device->CreateShaderResourceView(resource, &srv, destination);
}

void Texture::release()
{
    safeRelease(resource);
    width = height = mipLevels = 0;
}
