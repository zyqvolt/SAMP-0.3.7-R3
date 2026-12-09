#include "game/modelfile.h"

#include <math.h>
#include <new>
#include <stdlib.h>
#include <string.h>
#include <vector>

#pragma auto_inline(off)
// R3 0x100b8310
DWORD CModelCollisionFile::SetInitialHeaderSize()
{
    *(DWORD*)(nativeState + 4) = 0x74;
    return 1;
}
#pragma auto_inline(on)

// 0x000b8ba0
DWORD CModelCollisionFile::CalculateGeometryBounds(const CModelGeometry* geometry, float* minimum, float* maximum)
{
    minimum[0] = 100000.0f;
    minimum[1] = 100000.0f;
    minimum[2] = 100000.0f;
    maximum[0] = -100000.0f;
    maximum[1] = -100000.0f;
    maximum[2] = -100000.0f;
    if (!geometry->vertices)
        return 0;
    for (DWORD i = 0; i != (DWORD)geometry->vertexCount; ++i)
    {
        if (((float*)geometry->vertices)[i * 3] < minimum[0])
            minimum[0] = ((float*)geometry->vertices)[i * 3];
        if (((float*)geometry->vertices)[i * 3 + 1] < minimum[1])
            minimum[1] = ((float*)geometry->vertices)[i * 3 + 1];
        if (((float*)geometry->vertices)[i * 3 + 2] < minimum[2])
            minimum[2] = ((float*)geometry->vertices)[i * 3 + 2];
        if (((float*)geometry->vertices)[i * 3] > maximum[0])
            maximum[0] = ((float*)geometry->vertices)[i * 3];
        if (((float*)geometry->vertices)[i * 3 + 1] > maximum[1])
            maximum[1] = ((float*)geometry->vertices)[i * 3 + 1];
        if (((float*)geometry->vertices)[i * 3 + 2] > maximum[2])
            maximum[2] = ((float*)geometry->vertices)[i * 3 + 2];
    }
    return 1;
}

// 0x000b8ca0
DWORD CModelCollisionFile::SetGeometryBounds(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, (float*)(nativeState + 0x20), (float*)(nativeState + 0x2c));
    memcpy(nativeState + 0x44, geometry->sphere + 3, 4);
    return 1;
}

// R5 address to verify
DWORD CModelCollisionFile::AddSphere(ModelCollisionSphere* sphere)
{
    return ((CModelCollisionSphereArray*)(nativeState + 0x80))->Insert(sphere);
}

// R5 address to verify
__declspec(noinline) DWORD CModelCollisionFile::AddBox(ModelCollisionBox* box)
{
    return ((CModelCollisionBoxArray*)(nativeState + 0x78))->Insert(box);
}

// R5 address to verify
DWORD CModelCollisionFile::BuildBoxFromGeometry(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, (float*)(nativeState + 0x20), (float*)(nativeState + 0x2c));
    memcpy(nativeState + 0x44, geometry->sphere + 3, 4);
    ModelCollisionBox* box = (ModelCollisionBox*)calloc(1, 28);
    memcpy(box->bounds.minimum, nativeState + 0x20, 12);
    memcpy(box->bounds.maximum, nativeState + 0x2c, 12);
    box->data[3] = box->data[2] = 255;
    box->data[0] = 0;
    AddBox(box);
    return 1;
}

// 0x000b8cd0
DWORD CModelCollisionFile::BuildGeometry(const CModelGeometry* geometry)
{
    CalculateGeometryBounds(geometry, (float*)(nativeState + 0x20), (float*)(nativeState + 0x2c));
    memcpy(nativeState + 0x44, geometry->sphere + 3, 4);
    if (geometry->hasVertices)
    {
        if (*(void**)(nativeState + 0x88))
        {
            free(*(void**)(nativeState + 0x88));
            *(void**)(nativeState + 0x88) = 0;
        }
        *(void**)(nativeState + 0x88) = calloc(geometry->triangleCount, 8);
        *(DWORD*)(nativeState + 0x8c) = geometry->triangleCount;
        for (DWORD i = 0; i != (DWORD)geometry->triangleCount; ++i)
        {
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].vertices[0] = ((WORD*)geometry->triangles)[i * 4 + 3];
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].vertices[1] = ((WORD*)geometry->triangles)[i * 4];
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].vertices[2] = ((WORD*)geometry->triangles)[i * 4 + 1];
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].surface = 0;
            (*(ModelCollisionTriangle**)(nativeState + 0x88))[i].lighting = 255;
        }
        if (*(void**)(nativeState + 0x90))
        {
            free(*(void**)(nativeState + 0x90));
            *(void**)(nativeState + 0x90) = 0;
        }
        *(void**)(nativeState + 0x90) = calloc(geometry->vertexCount, 6);
        *(DWORD*)(nativeState + 0x94) = geometry->vertexCount;
        for (DWORD i = 0; i != (DWORD)geometry->vertexCount; ++i)
        {
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[0] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 0] * 128.0f);
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[1] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 1] * 128.0f);
            (*(ModelCollisionVertex**)(nativeState + 0x90))[i].values[2] = (SHORT)(((const float*)geometry->vertices)[i * 3 + 2] * 128.0f);
        }
        return 1;
    }
    return 0;
}

// 0x000b8e70
bool CModelCollisionFile::ContainsVertex(const ModelCollisionVertex* vertex, const ModelCollisionBounds* bounds)
{
    float point[3];
    point[0] = vertex->values[0] * 0.0078125f;
    point[1] = vertex->values[1] * 0.0078125f;
    point[2] = vertex->values[2] * 0.0078125f;
    if (point[0] >= bounds->minimum[0] && point[0] <= bounds->maximum[0] && point[1] >= bounds->minimum[1] && point[1] <= bounds->maximum[1] && point[2] >= bounds->minimum[2] &&
        point[2] <= bounds->maximum[2])
        return true;
    return false;
}

#pragma auto_inline(off)
// R3 0x100b8690
bool CModelCollisionFile::TriangleHasVertexInBounds(const ModelCollisionTriangle* triangle, const ModelCollisionBounds* bounds)
{
    ModelCollisionVertex* vertices = *(ModelCollisionVertex**)(nativeState + 0x90);
    if (ContainsVertex(vertices + triangle->vertices[0], bounds) || ContainsVertex(vertices + triangle->vertices[1], bounds) ||
        ContainsVertex(vertices + triangle->vertices[2], bounds))
        return true;
    return false;
}

// R3 0x100b8700
void CModelCollisionFile::MinVertex(ModelCollisionVertex* target, const ModelCollisionVertex* value)
{
    if (value->values[0] < target->values[0])
        target->values[0] = value->values[0];
    if (value->values[1] < target->values[1])
        target->values[1] = value->values[1];
    if (value->values[2] < target->values[2])
        target->values[2] = value->values[2];
}

// R3 0x100b8740
void CModelCollisionFile::MaxVertex(ModelCollisionVertex* target, const ModelCollisionVertex* value)
{
    if (value->values[0] > target->values[0])
        target->values[0] = value->values[0];
    if (value->values[1] > target->values[1])
        target->values[1] = value->values[1];
    if (value->values[2] > target->values[2])
        target->values[2] = value->values[2];
}
#pragma auto_inline(on)

// R5 address to verify
DWORD CModelCollisionBoxArray::GetCount()
{
    return count;
}

// R5 address to verify
bool CModelCollisionBoxArray::Resize(DWORD size)
{
    if (!size)
    {
        if (items)
        {
            free(items);
            items = 0;
        }
        count = 0;
        return true;
    }
    void** resized = (void**)realloc(items, size * 4);
    if (!resized)
        return false;
    items = resized;
    DWORD i = count;
    if (i < size)
    {
        do
        {
            items[i] = 0;
        }
        while (++i != size);
    }
    count = size;
    return true;
}

// R5 address to verify
DWORD CModelCollisionBoxArray::Insert(void* value)
{
    DWORD previous = count, index = 0;
    if (previous)
    {
        void** entries = items;
        void** slot = entries;
        do
        {
            if (!*slot)
            {
                if ((LONG)index >= 0)
                {
                    entries[index] = value;
                    return index;
                }
                break;
            }
            ++index;
            ++slot;
        }
        while (index != previous);
    }
    if (!Resize(previous + 1))
        return 0xffffffff;
    items[previous] = value;
    return previous;
}

// R5 address to verify
DWORD CModelCollisionSphereArray::GetCount()
{
    return count;
}

// R5 address to verify
bool CModelCollisionSphereArray::Resize(DWORD size)
{
    if (!size)
    {
        if (items)
        {
            free(items);
            items = 0;
        }
        count = 0;
        return true;
    }
    void** resized = (void**)realloc(items, size * 4);
    if (!resized)
        return false;
    items = resized;
    DWORD i = count;
    if (i < size)
    {
        do
        {
            items[i] = 0;
        }
        while (++i != size);
    }
    count = size;
    return true;
}

// R5 address to verify
DWORD CModelCollisionSphereArray::Insert(void* value)
{
    DWORD previous = count, index = 0;
    if (previous)
    {
        void** entries = items;
        void** slot = entries;
        do
        {
            if (!*slot)
            {
                if ((LONG)index >= 0)
                {
                    entries[index] = value;
                    return index;
                }
                break;
            }
            ++index;
            ++slot;
        }
        while (index != previous);
    }
    if (!Resize(previous + 1))
        return 0xffffffff;
    items[previous] = value;
    return previous;
}

// R3 0x100b8a90
DWORD CModelCollisionFile::SaveFile(const char* filename, const char* modelName)
{
    CModelFileStream output;
    BYTE* state = nativeState;
    strncpy((char*)state + 8, modelName, 20);
    SetInitialHeaderSize();
    output.Write(state, 0x78);
    DWORD total = *(DWORD*)(state + 0x84);
    if (total)
    {
        DWORD offset = output.position - 4;
        *(WORD*)(state + 0x48) = (WORD)total;
        for (DWORD i = 0; i != total; ++i)
            if (((CModelCollisionSphereArray*)(state + 0x80))->Get(i))
                output.Write(((CModelCollisionSphereArray*)(state + 0x80))->Get(i), 20);
        *(DWORD*)(state + 4) += output.position - offset - 4;
        *(DWORD*)(state + 0x54) = offset;
    }
    total = *(DWORD*)(state + 0x7c);
    if (total)
    {
        DWORD offset = output.position - 4;
        *(WORD*)(state + 0x4a) = (WORD)total;
        for (DWORD i = 0; i != total; ++i)
            if (((CModelCollisionBoxArray*)(state + 0x78))->Get(i))
                output.Write(((CModelCollisionBoxArray*)(state + 0x78))->Get(i), 28);
        *(DWORD*)(state + 4) += output.position - offset - 4;
        *(DWORD*)(state + 0x58) = offset;
    }
    if (*(DWORD*)(state + 0x9c))
    {
        DWORD offset = output.position;
        *(DWORD*)(state + 0x50) |= 8;
        output.Write(*(void**)(state + 0x98), *(DWORD*)(state + 0x9c) * 28);
        *(DWORD*)(state + 4) += output.position - offset;
        DWORD count = *(DWORD*)(state + 0x9c);
        output.Write(&count, 4);
        *(DWORD*)(state + 4) += 4;
    }
    if (*(DWORD*)(state + 0x8c))
    {
        DWORD offset = output.position - 4;
        *(WORD*)(state + 0x4c) = (WORD)*(DWORD*)(state + 0x8c);
        output.Write(*(void**)(state + 0x88), *(DWORD*)(state + 0x8c) * 8);
        *(DWORD*)(state + 4) += output.position - offset - 4;
        *(DWORD*)(state + 0x64) = offset;
    }
    if (*(DWORD*)(state + 0x94))
    {
        DWORD offset = output.position - 4;
        output.Write(*(void**)(state + 0x90), *(DWORD*)(state + 0x94) * 6);
        *(DWORD*)(state + 4) += output.position - offset - 4;
        *(DWORD*)(state + 0x60) = offset;
    }
    output.position = 0;
    output.ended = 0;
    output.Write(state, 0x78);
    output.SaveFile(filename);
    return 1;
}

class ModelCollisionNode
{
public:
    ModelCollisionNode()
    {
        right = 0;
        left = 0;
    }

    ~ModelCollisionNode()
    {
        if (left)
            delete left;
        if (right)
            delete right;
    }

    void CountGroups(DWORD* count);
    void Split(CModelCollisionFile* file);
    void WriteGroups(CModelCollisionFile* file);

    ModelVector minimum, maximum;
    DWORD reserved;
    ModelCollisionNode* left;
    ModelCollisionNode* right;
    std::vector<ModelCollisionTriangle> triangles;
};

STATIC_ASSERT(sizeof(ModelCollisionNode) == 0x34);

inline void ModelCollisionNode::CountGroups(DWORD* count)
{
    if (left)
    {
        left->CountGroups(count);
        right->CountGroups(count);
    }
    else if (triangles.size() > 0)
        ++*count;
}

void ModelCollisionNode::Split(CModelCollisionFile* file)
{
    left = new ModelCollisionNode;
    right = new ModelCollisionNode;
    left->minimum = minimum;
    left->maximum = maximum;
    right->minimum = minimum;
    right->maximum = maximum;

    ModelVector extent;
    extent.x = maximum.x - minimum.x;
    extent.y = maximum.y - minimum.y;
    extent.z = maximum.z - minimum.z;
    if (extent.x > extent.y && extent.x > extent.z)
    {
        left->maximum.x = minimum.x + extent.x * 0.5f;
        right->minimum.x = minimum.x + extent.x * 0.5f;
    }
    else if (extent.y > extent.z)
    {
        left->maximum.y = minimum.y + extent.y * 0.5f;
        right->minimum.y = minimum.y + extent.y * 0.5f;
    }
    else
    {
        left->maximum.z = minimum.z + extent.z * 0.5f;
        right->minimum.z = minimum.z + extent.z * 0.5f;
    }

    for (DWORD i = 0; i < triangles.size(); ++i)
    {
        const ModelCollisionTriangle& triangle = triangles[i];
        if (file->TriangleHasVertexInBounds(&triangle, (const ModelCollisionBounds*)left))
            left->triangles.push_back(triangle);
        else
            right->triangles.push_back(triangle);
    }

    triangles.clear();
    if (left->triangles.size() > 80)
        left->Split(file);
    if (right->triangles.size() > 80)
        right->Split(file);
}

void ModelCollisionNode::WriteGroups(CModelCollisionFile* file)
{
    if (left)
    {
        left->WriteGroups(file);
        right->WriteGroups(file);
    }
    else if (triangles.size() > 0)
    {
        BYTE* state = file->nativeState;
        ModelCollisionFaceGroup*& groups = *(ModelCollisionFaceGroup**)(state + 0x98);
        DWORD& groupCount = *(DWORD*)(state + 0x9c);
        ModelCollisionTriangle*& output = *(ModelCollisionTriangle**)(state + 0x88);
        DWORD& triangleCount = *(DWORD*)(state + 0x8c);

        groups[groupCount].first = (WORD)triangleCount;
        groups[groupCount].last = (WORD)(triangleCount + triangles.size() - 1);
        ModelCollisionVertex* vertices = *(ModelCollisionVertex**)(state + 0x90);
        ModelCollisionVertex low = vertices[triangles[0].vertices[0]];
        ModelCollisionVertex high = vertices[triangles[0].vertices[0]];

        for (DWORD i = 0; i < triangles.size(); ++i)
        {
            output[triangleCount + i] = triangles[i];
            vertices = *(ModelCollisionVertex**)(state + 0x90);
            file->MinVertex(&low, vertices + triangles[i].vertices[0]);
            file->MinVertex(&low, vertices + triangles[i].vertices[1]);
            file->MinVertex(&low, vertices + triangles[i].vertices[2]);
            file->MaxVertex(&high, vertices + triangles[i].vertices[0]);
            file->MaxVertex(&high, vertices + triangles[i].vertices[1]);
            file->MaxVertex(&high, vertices + triangles[i].vertices[2]);
        }

        groups[groupCount].bounds.minimum[0] = low.values[0] * 0.0078125f;
        groups[groupCount].bounds.minimum[1] = low.values[1] * 0.0078125f;
        groups[groupCount].bounds.minimum[2] = low.values[2] * 0.0078125f;
        groups[groupCount].bounds.maximum[0] = high.values[0] * 0.0078125f;
        groups[groupCount].bounds.maximum[1] = high.values[1] * 0.0078125f;
        groups[groupCount].bounds.maximum[2] = high.values[2] * 0.0078125f;
        ++groupCount;
        triangleCount += triangles.size();
    }
}

// R3 0x100b9c00
DWORD CModelCollisionFile::BuildFaceGroups()
{
    ModelCollisionNode root;
    DWORD& triangleCount = *(DWORD*)(nativeState + 0x8c);
    for (DWORD i = 0; i < triangleCount; ++i)
        root.triangles.push_back((*(ModelCollisionTriangle**)(nativeState + 0x88))[i]);

    root.maximum = *(const ModelVector*)(nativeState + 0x2c);
    root.minimum = *(const ModelVector*)(nativeState + 0x20);
    root.Split(this);
    DWORD count = 0;
    root.CountGroups(&count);
    *(ModelCollisionFaceGroup**)(nativeState + 0x98) = (ModelCollisionFaceGroup*)calloc(count, sizeof(ModelCollisionFaceGroup));
    *(DWORD*)(nativeState + 0x9c) = 0;
    *(volatile DWORD*)(nativeState + 0x8c) = 0;
    root.WriteGroups(this);
    return count;
}

