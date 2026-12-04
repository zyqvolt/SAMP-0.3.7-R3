#include "game/building_removal.h"

#include "game/hooks.h"
#include "game/util.h"

#include <math.h>
#include <string.h>
// 0x000ec310
const float g_buildingRemovalDrop = 2000.0f;
// 0x000ec314
const float g_buildingLodCoordinateScale = 0.25f;
// 0x0014af68
BuildingRemovalRecord g_buildingRemovalRecords[1000];
// 0x0014fd88
int g_buildingRemovalCount;

// 0x0009cff0
void GameHideObjectEntity(void* entity)
{
    BYTE* object = static_cast<BYTE*>(entity);
    const float z = *reinterpret_cast<float*>(object + 0x0c);
    object[0x2f] = 1;
    *reinterpret_cast<float*>(object + 0x0c) = z - g_buildingRemovalDrop;

    BYTE* matrix = *reinterpret_cast<BYTE**>(object + 0x14);
    if (matrix)
        *reinterpret_cast<float*>(matrix + 0x38) -= g_buildingRemovalDrop;
}

// 0x0009d020
void GameHideBuildingEntity(void* entity)
{
    if (entity)
    {
        BYTE* object = static_cast<BYTE*>(entity);
        const float z = *reinterpret_cast<float*>(object + 0x0c);
        object[0x2f] = 1;
        *reinterpret_cast<float*>(object + 0x0c) = z - g_buildingRemovalDrop;
        BYTE* matrix = *reinterpret_cast<BYTE**>(object + 0x14);
        if (matrix)
            *reinterpret_cast<float*>(matrix + 0x38) -= g_buildingRemovalDrop;
    }
}

// 0x0009d0c0
void GameRemoveLodBuildings(float x, float y, float z, float radius)
{
    // GTA SA virtual addresses: count0x00c73f98, inline18-byte records0x00c73fa0.
    const int initialCount = *(int*)0xc73f98;
    volatile short* record = (volatile short*)0xc73fa4;
    if (initialCount > 0)
    {
        volatile int count = initialCount;
        do
        {
            int pz = record[0], py = record[-1], px = record[-2];
            if (GameDistanceBetweenPoints(px * g_buildingLodCoordinateScale, py * g_buildingLodCoordinateScale,
                                          pz * g_buildingLodCoordinateScale, x, y, z) < radius)
            {
                record[-2] = 0;
                record[-1] = 0;
                record[0] = 0;
                record[1] = 0;
                record[2] = 0;
                record[3] = 0;
            }
            record += 9;
        } while (--count);
    }
}

// 0x0009d180
void GameRemoveBuildingsInRange(int model, float x, float y, float z, float radius)
{
    BYTE* pool = (BYTE*)GamePoolBuildingGetArray();
    GameRemoveLodBuildings(x, y, z, 500.0f);
    for (int count = 20000; count; --count, pool += 0x38)
    {
        DWORD vtable = *(DWORD*)pool;
        // GTA SA virtual address0x00863c40 identifies the skipped backend type.
        if (!vtable || vtable == 0x863c40)
            continue;
        if ((int)*(WORD*)(pool + 0x22) != model && model != -1)
            continue;
        BYTE* matrix = *(BYTE**)(pool + 0x14);
        float* point = (float*)(matrix ? matrix + 0x30 : pool + 4);
        if (GameDistanceBetweenPoints(point[0], point[1], point[2], x, y, z) <= radius)
        {
            GameHideBuildingEntity(pool);
        }
    }
    pool = (BYTE*)GamePoolDummyGetArray();
    for (int count = 4000; count; --count, pool += 0x38)
    {
        DWORD vtable = *(DWORD*)pool;
        // GTA SA virtual address0x00863c40 identifies the skipped backend type.
        if (!vtable || vtable == 0x863c40)
            continue;
        if ((int)*(WORD*)(pool + 0x22) != model && model != -1)
            continue;
        BYTE* matrix = *(BYTE**)(pool + 0x14);
        float* point = (float*)(matrix ? matrix + 0x30 : pool + 4);
        if (GameDistanceBetweenPoints(point[0], point[1], point[2], x, y, z) <= radius)
        {
            GameHideBuildingEntity(pool);
        }
    }
    pool = (BYTE*)GamePoolObjectGetArray();
    for (int count = 3000; count; --count, pool += 0x19c)
    {
        DWORD vtable = *(DWORD*)pool;
        // GTA SA virtual address0x00863c40 identifies the skipped backend type.
        if (!vtable || vtable == 0x863c40)
            continue;
        if ((int)*(WORD*)(pool + 0x22) != model && model != -1)
            continue;
        BYTE* matrix = *(BYTE**)(pool + 0x14);
        float* point = (float*)(matrix ? matrix + 0x30 : pool + 4);
        if (GameDistanceBetweenPoints(point[0], point[1], point[2], x, y, z) <= radius)
        {
            GameHideObjectEntity(pool);
        }
    }
}

// 0x0009d3d0
void GameRemoveBuilding(int model, float x, float y, float z, float radius)
{
    GameRemoveBuildingsInRange(model, x, y, z, radius);
    const int count = static_cast<volatile int&>(g_buildingRemovalCount);
    // Keep the X coordinate as raw bits across the model store.
    const DWORD firstCoordinate = reinterpret_cast<volatile DWORD&>(x);
    static_cast<volatile int&>(g_buildingRemovalRecords[count].model) = model;
    reinterpret_cast<volatile DWORD&>(g_buildingRemovalRecords[count].x) = firstCoordinate;
    g_buildingRemovalRecords[count].y = static_cast<volatile float&>(y);
    g_buildingRemovalRecords[count].z = static_cast<volatile float&>(z);
    g_buildingRemovalRecords[count].radius = static_cast<volatile float&>(radius);
    g_buildingRemovalCount = static_cast<int>(static_cast<DWORD>(count) + 1);
}
// Native ST0 returns an unspilled x87 result. Order is dz^2 + dy^2 + dx^2;
// reassociation or a float temporary changes radius-boundary comparisons.
// 0x000b4970
float __stdcall GameDistanceBetweenPoints(float x, float y, float z, float otherX, float otherY, float otherZ)
{
    const float dx = x - otherX;
    const float dy = y - otherY;
    const float dz = z - otherZ;
    return (float)sqrt(dz * dz + dy * dy + dx * dx);
}

// 0x0009d050
BOOL GameShouldSuppressMarker(int model, float x, float y, float z)
{
    int index = 0;
    volatile int& count = g_buildingRemovalCount;
    if (count)
    {
        const BuildingRemovalRecord* entry = g_buildingRemovalRecords;
        do
        {
            if (entry->model == -1 || model == entry->model)
            {
                if (GameDistanceBetweenPoints(x, y, z, entry->x, entry->y, entry->z) <= entry->radius)
                    return TRUE;
            }
            ++index;
            ++entry;
        }
        while (index != count);
    }
    return FALSE;
}

// R5 address to verify
void GameHideAllWorldEntities()
{
    BYTE* cursor = (BYTE*)GamePoolBuildingGetArray();
    for (int count = 20000; count; --count, cursor += 56)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideBuildingEntity(cursor);
    cursor = (BYTE*)GamePoolDummyGetArray();
    for (int count = 4000; count; --count, cursor += 56)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideBuildingEntity(cursor);
    cursor = (BYTE*)GamePoolObjectGetArray();
    for (int count = 3000; count; --count, cursor += 412)
        if (*(DWORD*)cursor && *(DWORD*)cursor != 0x863c40)
            GameHideObjectEntity(cursor);
    g_hookSuppressAllMarkers = 1;
}
