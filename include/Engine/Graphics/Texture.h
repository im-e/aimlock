#pragma once
#include "Engine/Graphics/Core.h"
#include <string>
#include <vector>

//what the texels mean decides the format, and that decides whether the gpu gamma-decodes them when sampling
enum class TextureUsage
{
    Colour, //albedo, ui images: stored in sRGB, so the sampler converts to linear for the lighting maths (R8G8B8A8_UNORM_SRGB)
    Data    //normal maps, roughness, masks: the numbers are the values, no conversion (R8G8B8A8_UNORM)
};

//a 2d RGBA8 texture with a full mip chain, living in the default heap
//the view goes wherever the caller says (usually a Material's block in Core::srvHeap)
class Texture
{
public:
    ID3D12Resource* resource = nullptr;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    UINT width = 0;
    UINT height = 0;
    UINT mipLevels = 0;

    //loads any format stb_image reads (png, jpg, tga, bmp...), always expanded to 4 channels
    bool load(Core* core, const std::string& filename, TextureUsage usage, bool generateMips = true);

    //from pixels already in memory, tightly packed RGBA8, top row first. used for the 1x1 default textures
    bool create(Core* core, const unsigned char* rgba, UINT _width, UINT _height, TextureUsage usage, bool generateMips = true);

    //writes a shader resource view of every mip into one heap slot
    void createSRV(Core* core, D3D12_CPU_DESCRIPTOR_HANDLE destination) const;

    void release();

    //number of levels from width x height down to 1x1, e.g. 1024 -> 11
    static UINT countMips(UINT w, UINT h);

private:
    //each level halves the one before with a 2x2 box filter
    //colour textures are averaged in linear space, otherwise every mip comes out a bit darker than it should
    static void buildMipChain(const unsigned char* rgba, UINT w, UINT h, bool srgb, UINT levels,
        std::vector<std::vector<unsigned char>>& mips);
};
