#include "Engine/Graphics/Mesh.h"
#include "Engine/Maths/MathUtils.h" //PI
#include <cstring>  //memcpy, memset (GEMLoader uses them but doesn't include it)
#include <cstddef>  //offsetof
#include <map>      //same again, GEMLoader needs std::map
#include <vector>
#include "Engine/External/GEMLoader.h"

D3D12_INPUT_LAYOUT_DESC Mesh::inputLayout()
{
    static D3D12_INPUT_ELEMENT_DESC elements[] =
    {
        //semantic  index  format                       slot  byte offset
        { "POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, position), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "NORMAL",   0, DXGI_FORMAT_R32G32B32_FLOAT, 0, offsetof(Vertex, normal),   D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TANGENT",  0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, offsetof(Vertex, tangent), D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 },
        { "TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT,    0, offsetof(Vertex, tu),       D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA, 0 }, //tu and tv sit next to each other, so one float2
    };
    return { elements, _countof(elements) };
}

void Mesh::init(Core* core, const Vertex* vertices, unsigned int numVertices,
    const unsigned int* indices, unsigned int numIndices)
{
    vertexCount = numVertices;
    indexCount = numIndices;

    UINT vbSize = sizeof(Vertex) * numVertices;
    vertexBuffer = createGPUBuffer(core, vertices, vbSize, D3D12_RESOURCE_STATE_VERTEX_AND_CONSTANT_BUFFER);
    vbView.BufferLocation = vertexBuffer->GetGPUVirtualAddress();
    vbView.StrideInBytes = sizeof(Vertex);
    vbView.SizeInBytes = vbSize;

    UINT ibSize = sizeof(unsigned int) * numIndices;
    indexBuffer = createGPUBuffer(core, indices, ibSize, D3D12_RESOURCE_STATE_INDEX_BUFFER);
    ibView.BufferLocation = indexBuffer->GetGPUVirtualAddress();
    ibView.Format = DXGI_FORMAT_R32_UINT; //32 bit indices to match unsigned int
    ibView.SizeInBytes = ibSize;

    //if nothing set up parts (i.e. it didn't come from a .gem) just treat the whole mesh as one part
    if (subMeshes.empty())
    {
        SubMesh whole;
        whole.indexCount = numIndices;
        subMeshes.push_back(whole);
    }
}

ID3D12Resource* Mesh::createGPUBuffer(Core* core, const void* data, UINT size, D3D12_RESOURCE_STATES finalState)
{
    D3D12_HEAP_PROPERTIES heapprops = {};
    heapprops.Type = D3D12_HEAP_TYPE_DEFAULT; //vram
    heapprops.CreationNodeMask = 1;
    heapprops.VisibleNodeMask = 1;

    D3D12_RESOURCE_DESC desc = {};
    desc.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    desc.Width = size;
    desc.Height = 1;
    desc.DepthOrArraySize = 1;
    desc.MipLevels = 1;
    desc.Format = DXGI_FORMAT_UNKNOWN;
    desc.SampleDesc.Count = 1;
    desc.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;

    ID3D12Resource* buffer = nullptr;
    CHECK(core->device->CreateCommittedResource(&heapprops, D3D12_HEAP_FLAG_NONE, &desc,
        D3D12_RESOURCE_STATE_COMMON, nullptr, IID_PPV_ARGS(&buffer)));
    core->uploadResource(buffer, data, size, finalState); //goes via a temporary upload buffer
    return buffer;
}

bool Mesh::loadGEM(Core* core, const std::string& filename)
{
    std::vector<GEMLoader::GEMMesh> gemMeshes;
    GEMLoader::GEMModelLoader loader;
    loader.load(filename, gemMeshes);

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    subMeshes.clear();

    for (GEMLoader::GEMMesh& gm : gemMeshes)
    {
        //remember where this part starts in the shared buffers
        //its indices stay as they are in the file (starting at 0) and baseVertex offsets them when drawing
        SubMesh part;
        part.startIndex = (unsigned int)indices.size();
        part.indexCount = (unsigned int)gm.indices.size();
        part.baseVertex = (int)vertices.size();
        subMeshes.push_back(part);

        for (GEMLoader::GEMStaticVertex& sv : gm.verticesStatic)
        {
            //copied field by field rather than memcpy'd, so nothing breaks quietly if either struct changes
            vertices.push_back(makeVertex(
                Vec3(sv.position.x, sv.position.y, sv.position.z),
                Vec3(sv.normal.x, sv.normal.y, sv.normal.z),
                Vec4(sv.tangent.x, sv.tangent.y, sv.tangent.z, sv.tangent.w),
                sv.u, sv.v));
        }

        for (unsigned int index : gm.indices)
            indices.push_back(index);
    }

    if (vertices.empty() || indices.empty())
        return false;

    init(core, vertices.data(), (unsigned int)vertices.size(),
        indices.data(), (unsigned int)indices.size());
    return true;
}

void Mesh::createSphere(Core* core, unsigned int rings, unsigned int segments)
{
    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;

    //rings go top to bottom (theta 0 -> PI), segments go round the middle (phi 0 -> 2PI)
    //the first and last column of each ring sit in the same place so the seam gets u = 1 on one side and u = 0 on the other
    for (unsigned int r = 0; r <= rings; r++)
    {
        float theta = PI * (float)r / (float)rings;
        for (unsigned int s = 0; s <= segments; s++)
        {
            float phi = 2.0f * PI * (float)s / (float)segments;
            Vec3 p(sinf(theta) * cosf(phi), cosf(theta), sinf(theta) * sinf(phi));

            //uvs wrap the texture round the sphere like a map: u goes round the middle, v from top (0) to bottom (1)
            //d3d puts v = 0 at the top row of the image, so this way up the texture isn't upside down
            float tu = 1.0f - (float)s / (float)segments;
            float tv = (float)r / (float)rings;

            //the tangent points the way u increases. u goes down as phi goes up,
            //so it's minus the derivative of the position with respect to phi (dropping sin(theta), it gets normalised anyway)
            //this stays well defined at the poles, unlike the actual derivative which is zero there
            //cross(normal, tangent) points up the sphere but v increases downwards, so w = -1 flips the bitangent
            Vec4 tangent(sinf(phi), 0.0f, -cosf(phi), -1.0f);

            //on a unit sphere the normal is just the position
            vertices.push_back(makeVertex(p, p, tangent, tu, tv));
        }
    }

    //two triangles per quad, wound clockwise from the outside so back face culling keeps the outside
    unsigned int stride = segments + 1;
    for (unsigned int r = 0; r < rings; r++)
    {
        for (unsigned int s = 0; s < segments; s++)
        {
            unsigned int topLeft = r * stride + s;
            unsigned int bottomLeft = topLeft + stride;

            indices.push_back(topLeft);
            indices.push_back(topLeft + 1);
            indices.push_back(bottomLeft);

            indices.push_back(topLeft + 1);
            indices.push_back(bottomLeft + 1);
            indices.push_back(bottomLeft);
        }
    }

    subMeshes.clear();
    init(core, vertices.data(), (unsigned int)vertices.size(),
        indices.data(), (unsigned int)indices.size());
}

void Mesh::createBox(Core* core)
{
    //each face has its own 4 vertices, corners can't be shared because every face needs its own normal, tangent and uvs
    //per face: the outward normal, the way u increases (tangent) and the way v increases (down the image)
    //they're picked so tangent x down = normal, which makes the corners below go clockwise seen from outside
    //(d3d's front face), and cross(normal, tangent) = down, so w is +1 on every face
    struct Face { Vec3 normal, tangent, down; };
    const Face faces[6] =
    {
        { Vec3(0, 0, -1), Vec3(1, 0, 0),  Vec3(0, -1, 0) }, //-z (front, the side facing the player at the start)
        { Vec3(0, 0, 1),  Vec3(-1, 0, 0), Vec3(0, -1, 0) }, //+z
        { Vec3(1, 0, 0),  Vec3(0, 0, 1),  Vec3(0, -1, 0) }, //+x
        { Vec3(-1, 0, 0), Vec3(0, 0, -1), Vec3(0, -1, 0) }, //-x
        { Vec3(0, 1, 0),  Vec3(1, 0, 0),  Vec3(0, 0, -1) }, //+y, top of the image is the far (+z) edge
        { Vec3(0, -1, 0), Vec3(1, 0, 0),  Vec3(0, 0, 1) },  //-y
    };
    const Vec3 boxCentre(0.0f, 0.5f, 0.0f); //sits on y = 0 like Cube.gem, so existing positions and scales don't move
    const float corners[4][2] = { {0, 0}, {1, 0}, {1, 1}, {0, 1} }; //top left, top right, bottom right, bottom left

    std::vector<Vertex> vertices;
    std::vector<unsigned int> indices;
    for (const Face& f : faces)
    {
        unsigned int first = (unsigned int)vertices.size();
        Vec3 faceCentre = boxCentre + f.normal * 0.5f;
        for (const auto& c : corners)
        {
            float tu = c[0], tv = c[1];
            Vec3 p = faceCentre + f.tangent * (tu - 0.5f) + f.down * (tv - 0.5f);
            vertices.push_back(makeVertex(p, f.normal, Vec4(f.tangent, 1.0f), tu, tv));
        }
        //two clockwise triangles: TL TR BR, TL BR BL
        indices.push_back(first + 0); indices.push_back(first + 1); indices.push_back(first + 2);
        indices.push_back(first + 0); indices.push_back(first + 2); indices.push_back(first + 3);
    }

    subMeshes.clear();
    init(core, vertices.data(), (unsigned int)vertices.size(),
        indices.data(), (unsigned int)indices.size());
}

void Mesh::bindBuffers(Core* core)
{
    ID3D12GraphicsCommandList4* cmd = core->getCommandList();
    cmd->IASetPrimitiveTopology(D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    cmd->IASetVertexBuffers(0, 1, &vbView);
    cmd->IASetIndexBuffer(&ibView);
}

void Mesh::draw(Core* core)
{
    bindBuffers(core);
    for (const SubMesh& part : subMeshes)
    {
        //index count, instance count, first index, base vertex, first instance
        core->getCommandList()->DrawIndexedInstanced(part.indexCount, 1, part.startIndex, part.baseVertex, 0);
    }
}

void Mesh::drawSubMesh(Core* core, unsigned int index)
{
    if (index >= subMeshes.size())
        return;
    bindBuffers(core);
    const SubMesh& part = subMeshes[index];
    core->getCommandList()->DrawIndexedInstanced(part.indexCount, 1, part.startIndex, part.baseVertex, 0);
}

void Mesh::release()
{
    safeRelease(vertexBuffer);
    safeRelease(indexBuffer);
    vertexCount = 0;
    indexCount = 0;
    subMeshes.clear();
}
