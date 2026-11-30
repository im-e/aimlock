#pragma once
#include "Engine/Graphics/Core.h"
#include "Engine/Graphics/Shader.h" //MATERIAL_TABLE_ROOT_INDEX, MATERIAL_TABLE_SIZE
#include "Engine/Graphics/Texture.h"
#include <string>

//the textures a surface is drawn with
//its views sit side by side in the shared heap (slot 0 = albedo -> t0, slot 1 = normal map -> t1),
//so binding a material is just pointing the material table at the first slot
//textures aren't owned, lots of materials can share one
struct Material
{
    std::string name;
    Texture* albedo = nullptr;
    Texture* normal = nullptr;
    DescriptorBlock table;

    //both textures are required. use the default white / flat textures when a surface doesn't have one
    bool init(Core* core, const std::string& _name, Texture* _albedo, Texture* _normal)
    {
        name = _name;
        albedo = _albedo;
        normal = _normal;
        table = core->srvHeap.allocate(MATERIAL_TABLE_SIZE);
        if (!table.valid() || !albedo || !normal)
            return false;

        albedo->createSRV(core, table.cpu(MATERIAL_ALBEDO_REGISTER));
        normal->createSRV(core, table.cpu(MATERIAL_NORMAL_REGISTER));
        return true;
    }

    //set after the pso (Day 1 rule), before the draw
    void bind(Core* core) const
    {
        core->getCommandList()->SetGraphicsRootDescriptorTable(MATERIAL_TABLE_ROOT_INDEX, table.gpu());
    }
};
