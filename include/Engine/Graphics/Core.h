#pragma once
#include <Windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <d3dcompiler.h>
#include <vector>
#include "Engine/Maths/Color.h"
#include "Engine/Graphics/Check.h"

#pragma comment(lib, "d3d12")
#pragma comment(lib, "dxgi")
#pragma comment(lib, "d3dcompiler.lib")

//release a directx object and null the pointer, safe to call twice
template<typename T>
void safeRelease(T*& p)
{
    if (p)
    {
        p->Release();
        p = nullptr;
    }
}

class GPUFence
{
public:
    ID3D12Fence* fence = nullptr;
    HANDLE eventHandle = nullptr;
    UINT64 value = 0;

    void create(ID3D12Device5* device)
    {
        CHECK(device->CreateFence(value, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&fence)));
        eventHandle = CreateEvent(NULL, FALSE, FALSE, NULL);
    }
    void signal(ID3D12CommandQueue* queue) { queue->Signal(fence, ++value); }
    void wait()
    {
        if (fence->GetCompletedValue() < value)
        {
            fence->SetEventOnCompletion(value, eventHandle);
            WaitForSingleObject(eventHandle, INFINITE);
        }
    }
    void release()
    {
        if (eventHandle)
        {
            CloseHandle(eventHandle);
            eventHandle = nullptr;
        }
        safeRelease(fence);
    }
    ~GPUFence() { release(); }
};

class Barrier //barriers ensure resources are in the right state
{
public:
    static void add(ID3D12Resource* res, D3D12_RESOURCE_STATES first,
        D3D12_RESOURCE_STATES second, ID3D12GraphicsCommandList4* commandList)
    {
        D3D12_RESOURCE_BARRIER rb = {};
        rb.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
        rb.Transition.pResource = res;
        rb.Transition.StateBefore = first;
        rb.Transition.StateAfter = second;
        rb.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
        commandList->ResourceBarrier(1, &rb);
    }
};

//a run of slots next to each other in the shader-visible heap
//a descriptor table points at the first one and the shader reads count slots from there
struct DescriptorBlock
{
    UINT index = 0; //first slot in the heap
    UINT count = 0; //0 means the allocation failed
    D3D12_CPU_DESCRIPTOR_HANDLE cpuStart = {}; //where views get written (CreateShaderResourceView etc)
    D3D12_GPU_DESCRIPTOR_HANDLE gpuStart = {}; //what gets passed to SetGraphicsRootDescriptorTable
    UINT increment = 0;

    bool valid() const { return count > 0; }
    D3D12_CPU_DESCRIPTOR_HANDLE cpu(UINT i = 0) const { return { cpuStart.ptr + (SIZE_T)i * increment }; }
    D3D12_GPU_DESCRIPTOR_HANDLE gpu(UINT i = 0) const { return { gpuStart.ptr + (UINT64)i * increment }; }
};

//the one shader-visible CBV/SRV/UAV heap. only one of these can be bound at a time and switching is slow,
//so everything (textures, cubemaps, font atlas) lives in here
//allocation just moves a counter along, nothing is freed until release. fine for a game that loads everything up front
class DescriptorHeap
{
public:
    ID3D12DescriptorHeap* heap = nullptr;
    UINT capacity = 0;
    UINT used = 0;
    UINT increment = 0; //size of one slot, different on every gpu

    void init(ID3D12Device5* device, UINT numDescriptors)
    {
        D3D12_DESCRIPTOR_HEAP_DESC desc = {};
        desc.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
        desc.NumDescriptors = numDescriptors;
        desc.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE; //so descriptor tables can point into it
        CHECK(device->CreateDescriptorHeap(&desc, IID_PPV_ARGS(&heap)));
        capacity = numDescriptors;
        used = 0;
        increment = device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    }

    //hands out count slots in a row, e.g. 2 for a material (albedo + normal)
    DescriptorBlock allocate(UINT count)
    {
        DescriptorBlock block;
        if (count == 0 || used + count > capacity)
        {
            OutputDebugStringA("DescriptorHeap: out of slots, make Core::SRV_HEAP_SIZE bigger\n");
            return block; //count 0 = invalid
        }
        block.index = used;
        block.count = count;
        block.increment = increment;
        block.cpuStart.ptr = heap->GetCPUDescriptorHandleForHeapStart().ptr + (SIZE_T)used * increment;
        block.gpuStart.ptr = heap->GetGPUDescriptorHandleForHeapStart().ptr + (UINT64)used * increment;
        used += count;
        return block;
    }

    void release()
    {
        safeRelease(heap);
        capacity = used = 0;
    }
};

class Core
{
public:
    static const int BUFFER_COUNT = 2;
    static const UINT SRV_HEAP_SIZE = 1024;

    //core interfaces
    IDXGIAdapter1* adapter = nullptr;
    ID3D12Device5* device = nullptr;
    ID3D12CommandQueue* graphicsQueue = nullptr;
    ID3D12CommandQueue* copyQueue = nullptr;
    ID3D12CommandQueue* computeQueue = nullptr;
    IDXGISwapChain3* swapchain = nullptr;
    ID3D12RootSignature* rootSignature = nullptr;

    //allocator and command list
    ID3D12CommandAllocator* graphicsCommandAllocator[BUFFER_COUNT] = {};
    ID3D12GraphicsCommandList4* graphicsCommandList[BUFFER_COUNT] = {};

    //back buffers
    ID3D12DescriptorHeap* backbufferHeap = nullptr;
    ID3D12Resource* backbuffers[BUFFER_COUNT] = {};

    //depth buffer
    ID3D12DescriptorHeap* dsvHeap = nullptr;
    ID3D12Resource* dsv = nullptr;
    D3D12_CPU_DESCRIPTOR_HANDLE dsvHandle = {};

    //shader-visible heap for textures, bound once at the start of every frame
    DescriptorHeap srvHeap;
    //null views the descriptor tables point at until something real is bound
    DescriptorBlock nullMaterialTable; //t0 albedo, t1 normal
    DescriptorBlock nullFrameTable;    //t2 sky cubemap

    GPUFence graphicsQueueFence[BUFFER_COUNT];

    D3D12_VIEWPORT viewport = {};
    D3D12_RECT scissorRect = {};
    int width = 0;
    int height = 0;

    void init(HWND hwnd, int _width, int _height);

    void resetCommandList();
    ID3D12GraphicsCommandList4* getCommandList();
    void runCommandList();

    void beginFrame(Color clearColor);
    void finishFrame();
    void flushGraphicsQueue();
    void release(); //waits for the gpu, then frees everything Core created

    //buffers (vertices, indices): one straight copy
    void uploadResource(ID3D12Resource* dstResource, const void* data, unsigned int size,
        D3D12_RESOURCE_STATES targetState);

    //textures: one pointer per subresource (mip 0, mip 1, ...), each tightly packed, top row first
    //the resource must have been created in COPY_DEST
    void uploadTexture(ID3D12Resource* dstResource, const std::vector<const void*>& subresources,
        D3D12_RESOURCE_STATES targetState);

private:
    void findAdapter(IDXGIFactory6* factory);
    void createQueues();
    void createSwapchain(IDXGIFactory6* factory, HWND hwnd);
    void createCommandLists();
    void createBackbufferViews();
    void createDepthBuffer();
    void createSRVHeap();
    void createRootSignature();
};