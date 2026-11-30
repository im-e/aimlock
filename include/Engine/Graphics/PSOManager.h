#pragma once
#include "Engine/Graphics/Core.h"
#include "Engine/Graphics/Shader.h"
#include <string>
#include <unordered_map>

enum class BlendMode
{
    Opaque,   //no blending, the pixel replaces what's there
    Alpha,    //src * a + dest * (1 - a), for see-through things like ui panels
    Additive  //src * a + dest, adds light on top, good for glows, hit flashes and tracers
};

//everything that makes one pso different from another
//the defaults are a normal solid 3d object, so you only set what's different, e.g.
//  PSODesc ui; ui.setShader(uiShader); ui.inputLayout = ...; ui.depthTest = false; ui.blend = BlendMode::Alpha;
struct PSODesc
{
    ID3DBlob* vs = nullptr;
    ID3DBlob* ps = nullptr;
    D3D12_INPUT_LAYOUT_DESC inputLayout = {};

    //rasteriser
    D3D12_CULL_MODE cull = D3D12_CULL_MODE_BACK; //NONE for double sided things, FRONT to draw the inside of a skybox
    D3D12_FILL_MODE fill = D3D12_FILL_MODE_SOLID; //WIREFRAME is handy for debugging

    //depth
    bool depthTest = true;   //false = always drawn on top (ui)
    bool depthWrite = true;  //false for transparent things and the sky, so they don't hide what's drawn after them
    D3D12_COMPARISON_FUNC depthFunc = D3D12_COMPARISON_FUNC_LESS; //LESS_EQUAL for a sky drawn at depth 1

    BlendMode blend = BlendMode::Opaque;

    //what it draws into, has to match the render target and depth buffer it's used with
    DXGI_FORMAT rtFormat = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    DXGI_FORMAT dsvFormat = DXGI_FORMAT_D32_FLOAT;

    void setShader(const Shader& shader)
    {
        vs = shader.vs;
        ps = shader.ps;
    }
};

//pipeline state objects hold almost every setting the gpu needs to draw
//they're immutable, so we make each one once at startup and look it up by name
class PSOManager
{
public:
    std::unordered_map<std::string, ID3D12PipelineState*> psos;

    //does nothing if a pso with this name already exists
    void createPSO(Core* core, const std::string& name, const PSODesc& state);

    //the root signature is set once per frame in Core::beginFrame, so this only swaps the pso
    //and the root arguments (constant buffers, tables) you've already set stay put
    void bind(Core* core, const std::string& name);
    void release();
};
