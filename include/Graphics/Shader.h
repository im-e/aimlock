#pragma once
#include <string>
#include <vector>
#include <map>
#include <fstream>
#include <sstream>
#include <d3d12shader.h>
#include "Core/Core.h"
#include "Graphics/ConstantBuffer.h"

#pragma comment(lib, "dxguid.lib") // IID for ID3D12ShaderReflection used by D3DReflect

class Shader
{
public:
	ID3DBlob* vertexShader;
	ID3DBlob* pixelShader;

	std::vector<ConstantBuffer> vsConstantBuffers;
	std::vector<ConstantBuffer> psConstantBuffers;

	std::map<std::string, int> textureBindPoints;

	std::string readFile(std::string filename)
	{
		std::ifstream file(filename);
		std::stringstream buffer;
		buffer << file.rdbuf();
		return buffer.str();
	}

	void init(Core* core, std::string vsFilename, std::string psFilename)
	{
		std::string vertexShaderStr = readFile(vsFilename);
		std::string pixelShaderStr = readFile(psFilename);

		// The file name and D3D_COMPILE_STANDARD_FILE_INCLUDE let a shader #include another file
		// from its own folder (the lit shaders all include Lighting.hlsli)
		ID3DBlob* status;
		HRESULT hr = D3DCompile(vertexShaderStr.c_str(), strlen(vertexShaderStr.c_str()), vsFilename.c_str(),
			NULL, D3D_COMPILE_STANDARD_FILE_INCLUDE, "VS", "vs_5_0", 0, 0, &vertexShader, &status);
		if (FAILED(hr))
		{
			OutputDebugStringA((char*)status->GetBufferPointer());
		}

		hr = D3DCompile(pixelShaderStr.c_str(), strlen(pixelShaderStr.c_str()), psFilename.c_str(), NULL,
			D3D_COMPILE_STANDARD_FILE_INCLUDE, "PS", "ps_5_0", 0, 0, &pixelShader, &status);
		if (FAILED(hr))
		{
			OutputDebugStringA((char*)status->GetBufferPointer());
		}

		reflect(core, vertexShader, vsConstantBuffers);
		reflect(core, pixelShader, psConstantBuffers);
	}

	// Build constant buffers from the compiled shader
	void reflect(Core* core, ID3DBlob* shader, std::vector<ConstantBuffer>& buffers)
	{
		ID3D12ShaderReflection* reflection;
		D3DReflect(shader->GetBufferPointer(), shader->GetBufferSize(), IID_PPV_ARGS(&reflection));
		D3D12_SHADER_DESC desc;
		reflection->GetDesc(&desc);

		for (int i = 0; i < desc.ConstantBuffers; i++)
		{
			ConstantBuffer buffer;
			ID3D12ShaderReflectionConstantBuffer* constantBuffer = reflection->GetConstantBufferByIndex(i);
			D3D12_SHADER_BUFFER_DESC cbDesc;
			constantBuffer->GetDesc(&cbDesc);
			buffer.name = cbDesc.Name;
			unsigned int totalSize = 0;

			for (int j = 0; j < cbDesc.Variables; j++)
			{
				ID3D12ShaderReflectionVariable* var = constantBuffer->GetVariableByIndex(j);
				D3D12_SHADER_VARIABLE_DESC vDesc;
				var->GetDesc(&vDesc);
				ConstantBufferVariable bufferVariable;
				bufferVariable.offset = vDesc.StartOffset;
				bufferVariable.size = vDesc.Size;
				buffer.constantBufferData.insert({ vDesc.Name, bufferVariable });
				totalSize += bufferVariable.size;
			}

			// cbDesc.Size is the real size of the buffer, including the gaps HLSL leaves so that
			// nothing crosses a 16 byte boundary. Adding up the variable sizes (totalSize) misses those gaps.
			buffer.init(core, cbDesc.Size);
			buffers.push_back(buffer);
		}

		for (int i = 0; i < desc.BoundResources; i++)
		{
			D3D12_SHADER_INPUT_BIND_DESC bindDesc;
			reflection->GetResourceBindingDesc(i, &bindDesc);
			if (bindDesc.Type == D3D_SIT_TEXTURE)
			{
				textureBindPoints.insert({ bindDesc.Name, bindDesc.BindPoint });
			}
		}
	}

	void updateTexturePS(Core* core, std::string name, int heapOffset) {
		UINT bindPoint = textureBindPoints[name];
		D3D12_GPU_DESCRIPTOR_HANDLE handle = core->srvHeap.gpuHandle;
		handle.ptr = handle.ptr + (UINT64)(heapOffset - bindPoint) * (UINT64)core->srvHeap.incrementSize;
		core->getCommandList()->SetGraphicsRootDescriptorTable(2, handle);
	}

	void updateConstant(std::vector<ConstantBuffer>& buffers, std::string bufferName, std::string variableName, void* data)
	{
		for (int i = 0; i < buffers.size(); i++)
		{
			if (buffers[i].name == bufferName)
			{
				buffers[i].update(variableName, data);
				return;
			}
		}
	}

	void updateConstantVS(std::string bufferName, std::string variableName, void* data)
	{
		updateConstant(vsConstantBuffers, bufferName, variableName, data);
	}

	void updateConstantPS(std::string bufferName, std::string variableName, void* data)
	{
		updateConstant(psConstantBuffers, bufferName, variableName, data);
	}

	void apply(Core* core)
	{
		for (int i = 0; i < vsConstantBuffers.size(); i++)
		{
			core->getCommandList()->SetGraphicsRootConstantBufferView(0, vsConstantBuffers[i].getGPUAddress());
			vsConstantBuffers[i].next();
		}
		for (int i = 0; i < psConstantBuffers.size(); i++)
		{
			core->getCommandList()->SetGraphicsRootConstantBufferView(1, psConstantBuffers[i].getGPUAddress());
			psConstantBuffers[i].next();
		}
	}
};
