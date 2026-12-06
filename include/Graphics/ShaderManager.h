#pragma once
#include <string>
#include <map>
#include "Core/Core.h"
#include "Graphics/Shader.h"

// Loads each shader from file once and looks it up by name
class ShaderManager
{
public:
	std::map<std::string, Shader> shaders;

	void load(Core* core, std::string name, std::string vsFilename, std::string psFilename)
	{
		if (shaders.find(name) != shaders.end())
		{
			return;
		}
		shaders[name].init(core, vsFilename, psFilename);
	}

	Shader* find(std::string name)
	{
		return &shaders[name];
	}

	void updateConstantVS(std::string name, std::string bufferName, std::string variableName, void* data)
	{
		shaders[name].updateConstantVS(bufferName, variableName, data);
	}

	void updateConstantPS(std::string name, std::string bufferName, std::string variableName, void* data)
	{
		shaders[name].updateConstantPS(bufferName, variableName, data);
	}

	void updateTexturePS(Core* core, std::string name, std::string textureName, int heapOffset)
	{
		shaders[name].updateTexturePS(core, textureName, heapOffset);
	}

	void apply(Core* core, std::string name)
	{
		shaders[name].apply(core);
	}
};
