#include "Engine/Graphics/PSOManager.h"

//turns a BlendMode into the settings for one render target
static D3D12_RENDER_TARGET_BLEND_DESC makeBlend(BlendMode mode)
{
    //opaque: src * 1 + dest * 0, i.e. blending off
    D3D12_RENDER_TARGET_BLEND_DESC rt =
    {
        FALSE, FALSE,
        D3D12_BLEND_ONE, D3D12_BLEND_ZERO, D3D12_BLEND_OP_ADD,
        D3D12_BLEND_ONE, D3D12_BLEND_ZERO, D3D12_BLEND_OP_ADD,
        D3D12_LOGIC_OP_NOOP,
        D3D12_COLOR_WRITE_ENABLE_ALL
    };

    switch (mode)
    {
    case BlendMode::Alpha:
        //colour = src * srcAlpha + dest * (1 - srcAlpha)
        rt.BlendEnable = TRUE;
        rt.SrcBlend = D3D12_BLEND_SRC_ALPHA;
        rt.DestBlend = D3D12_BLEND_INV_SRC_ALPHA;
        rt.SrcBlendAlpha = D3D12_BLEND_ONE;
        rt.DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
        break;
    case BlendMode::Additive:
        //colour = src * srcAlpha + dest, only ever brightens. alpha channel left as it was
        rt.BlendEnable = TRUE;
        rt.SrcBlend = D3D12_BLEND_SRC_ALPHA;
        rt.DestBlend = D3D12_BLEND_ONE;
        rt.SrcBlendAlpha = D3D12_BLEND_ZERO;
        rt.DestBlendAlpha = D3D12_BLEND_ONE;
        break;
    case BlendMode::Opaque:
    default:
        break;
    }
    return rt;
}

void PSOManager::createPSO(Core* core, const std::string& name, const PSODesc& state)
{
    //avoid creating the same state twice
    if (psos.find(name) != psos.end())
        return;

    if (!state.vs || !state.ps)
    {
        OutputDebugStringA(("PSOManager: " + name + " is missing a shader\n").c_str());
        return;
    }

    //fills in the D3D12_GRAPHICS_PIPELINE_STATE_DESC
    //each part maps onto a stage of the pipeline
    //input assembler -> vertex shader -> rasteriser -> pixel shader -> depth test/blend -> render target
    D3D12_GRAPHICS_PIPELINE_STATE_DESC desc = {};

    //which inputs and which programs
    desc.pRootSignature = core->rootSignature;
    desc.InputLayout = state.inputLayout;
    desc.VS = { state.vs->GetBufferPointer(), state.vs->GetBufferSize() };
    desc.PS = { state.ps->GetBufferPointer(), state.ps->GetBufferSize() };

    //rasterizer settings
    D3D12_RASTERIZER_DESC rasterDesc = {};
    rasterDesc.FillMode = state.fill;
    rasterDesc.CullMode = state.cull;
    rasterDesc.FrontCounterClockwise = FALSE;
    rasterDesc.DepthBias = D3D12_DEFAULT_DEPTH_BIAS;
    rasterDesc.DepthBiasClamp = D3D12_DEFAULT_DEPTH_BIAS_CLAMP;
    rasterDesc.SlopeScaledDepthBias = D3D12_DEFAULT_SLOPE_SCALED_DEPTH_BIAS;
    rasterDesc.DepthClipEnable = TRUE;
    rasterDesc.MultisampleEnable = FALSE;
    rasterDesc.AntialiasedLineEnable = FALSE;
    rasterDesc.ForcedSampleCount = 0;
    rasterDesc.ConservativeRaster = D3D12_CONSERVATIVE_RASTERIZATION_MODE_OFF;
    desc.RasterizerState = rasterDesc;

    //depth test. with the test off nothing gets written either, so depthWrite only matters when it's on
    D3D12_DEPTH_STENCIL_DESC depthStencilDesc = {};
    depthStencilDesc.DepthEnable = state.depthTest ? TRUE : FALSE;
    depthStencilDesc.DepthWriteMask = state.depthWrite ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
    depthStencilDesc.DepthFunc = state.depthFunc;
    depthStencilDesc.StencilEnable = FALSE;
    //valid stencil values even though it's off, so turning it on later can't use garbage
    const D3D12_DEPTH_STENCILOP_DESC defaultStencilOp =
        { D3D12_STENCIL_OP_KEEP, D3D12_STENCIL_OP_KEEP, D3D12_STENCIL_OP_KEEP, D3D12_COMPARISON_FUNC_ALWAYS };
    depthStencilDesc.StencilReadMask = D3D12_DEFAULT_STENCIL_READ_MASK;
    depthStencilDesc.StencilWriteMask = D3D12_DEFAULT_STENCIL_WRITE_MASK;
    depthStencilDesc.FrontFace = defaultStencilOp;
    depthStencilDesc.BackFace = defaultStencilOp;
    desc.DepthStencilState = depthStencilDesc;

    //blending, every render target gets valid values even though we only draw to one
    D3D12_BLEND_DESC blendDesc = {};
    blendDesc.AlphaToCoverageEnable = FALSE;
    blendDesc.IndependentBlendEnable = FALSE;
    const D3D12_RENDER_TARGET_BLEND_DESC rtBlend = makeBlend(state.blend);
    for (int i = 0; i < D3D12_SIMULTANEOUS_RENDER_TARGET_COUNT; i++)
        blendDesc.RenderTarget[i] = rtBlend;
    desc.BlendState = blendDesc;

    //what we're drawing and what we're drawing into
    desc.SampleMask = UINT_MAX;
    desc.PrimitiveTopologyType = D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    desc.NumRenderTargets = 1;
    desc.RTVFormats[0] = state.rtFormat;
    desc.DSVFormat = state.dsvFormat;
    desc.SampleDesc.Count = 1;

    //create the state and store it under its name
    ID3D12PipelineState* pso = nullptr;
    CHECK(core->device->CreateGraphicsPipelineState(&desc, IID_PPV_ARGS(&pso)));
    psos.insert({ name, pso });
}

void PSOManager::bind(Core* core, const std::string& name)
{
    //find rather than psos[name], which would quietly insert a null pso for a typo
    auto it = psos.find(name);
    if (it == psos.end())
    {
        OutputDebugStringA(("PSOManager: no pso called " + name + "\n").c_str());
        return;
    }
    core->getCommandList()->SetPipelineState(it->second);
}

void PSOManager::release()
{
    for (auto& pair : psos)
        pair.second->Release();
    psos.clear();
}
