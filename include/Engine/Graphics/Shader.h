#pragma once
#include "Engine/Graphics/Core.h"
#include "Engine/Graphics/ConstantBuffer.h"
#include <string> //std::wstring
#include <vector>
#include <set>

//root signature layout. Core::createRootSignature builds it from these, so this is the one place to change it
//
//  root index | type             | register(s) | stage | used for
//  -----------+------------------+-------------+-------+------------------------------------------
//      0      | root cbv         | b0          | VS    | per object (WVP, World, NormalMatrix, colour)
//      1      | root cbv         | b1          | PS    | per frame (light, camera)
//      2      | descriptor table | t0-t1       | PS    | material: t0 albedo, t1 normal map
//      3      | descriptor table | t2          | PS    | per frame: sky cubemap
//      4      | root cbv         | b2          | VS    | bone matrices (reserved for animation)
//      5      | root srv         | t3          | VS    | instance buffer, StructuredBuffer (reserved)
//
//  static samplers (pixel shader): s0 anisotropic wrap, s1 linear clamp, s2 point clamp (ui)
//
//root cbvs/srvs are a gpu address set straight on the command list, no heap needed
//descriptor tables point at a run of slots in Core::srvHeap, which is bound once per frame
//Core::beginFrame points both tables at null descriptors, so a shader that samples before anything
//is bound reads black instead of crashing the gpu
static const UINT VS_CBV_ROOT_INDEX = 0;
static const UINT VS_CBV_REGISTER = 0;
static const UINT PS_CBV_ROOT_INDEX = 1;
static const UINT PS_CBV_REGISTER = 1;

static const UINT MATERIAL_TABLE_ROOT_INDEX = 2;
static const UINT MATERIAL_ALBEDO_REGISTER = 0; //t0, first slot in the table
static const UINT MATERIAL_NORMAL_REGISTER = 1; //t1, second slot
static const UINT MATERIAL_TABLE_SIZE = 2;      //a material's block in the heap must be this many slots, in this order

static const UINT FRAME_TABLE_ROOT_INDEX = 3;
static const UINT SKY_CUBEMAP_REGISTER = 2;     //t2
static const UINT FRAME_TABLE_SIZE = 1;

static const UINT BONE_CBV_ROOT_INDEX = 4;
static const UINT BONE_CBV_REGISTER = 2;        //b2
static const UINT INSTANCE_SRV_ROOT_INDEX = 5;
static const UINT INSTANCE_SRV_REGISTER = 3;    //t3

static const UINT ROOT_PARAMETER_COUNT = 6;

static const UINT SAMPLER_ANISOTROPIC_WRAP = 0; //s0, models
static const UINT SAMPLER_LINEAR_CLAMP = 1;     //s1, sky, full screen passes
static const UINT SAMPLER_POINT_CLAMP = 2;      //s2, ui and font atlas, keeps pixel edges sharp

class Shader
{
public:
    ID3DBlob* vs = nullptr; //compiled vertex shader
    ID3DBlob* ps = nullptr; //compiled pixel shader

    //built automatically from the shader code by reflection
    //only the b0 (VS) and b1 (PS) cbuffers are picked up here, the bone cbuffer (b2) will be set by hand
    std::vector<ConstantBuffer> vsConstantBuffers;
    std::vector<ConstantBuffer> psConstantBuffers;

    bool load(Core* core, const std::wstring& filename);

    //set a variable by its hlsl name, e.g. updateConstantPS("time", &time)
    void updateConstantVS(const std::string& variableName, const void* data);
    void updateConstantPS(const std::string& variableName, const void* data);

    //copy constant buffers to the gpu and bind them - call after binding the pso, before drawing
    void apply(Core* core);

    void release();

private:
    std::set<std::string> warned; //so a typo is reported once, not every frame

    ID3DBlob* compile(const std::wstring& filename, const char* entryPoint, const char* target);
    ID3DBlob* loadOrCompile(const std::wstring& filename, const char* entryPoint, const char* target);
    void reflect(Core* core, ID3DBlob* shader, std::vector<ConstantBuffer>& buffers, UINT expectedRegister, const char* stage);
    void updateConstant(std::vector<ConstantBuffer>& buffers, const std::string& variableName, const void* data, const char* stage);
};
