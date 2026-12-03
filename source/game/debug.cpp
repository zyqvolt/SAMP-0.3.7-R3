#include "game/debug.h"

#include "game/game.h"
#include "game/hooks.h"
#include "game/keystuff.h"
#include "game/playerped.h"
#include "game/quaternion.h"
#include "game/util.h"
#include "game/vehicle.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "main.h"

#include <stdio.h>
#include <string.h>
// 0x0009cd50
void GameMarkStartupStage()
{
    g_clientStartupMarker = 1;
}

// R5 address to verify
const char g_taskNoneName[5] = "None";
// 0x001138ec
DWORD g_debugSelectedVehicleModel = 400;
// R5 address to verify
KeyPad* g_debugVehicleKeys;
// R5 address to verify
CCamera* g_debugVehicleCamera;
// R5 address to verify
DWORD g_debugVehicleSelectionActive;
// 0x0014ff9c
CVehicle* g_debugSelectedVehicle;
// 0x0014ff54
DWORD g_debugSelectionFlagA;
// 0x0014ff58
DWORD g_debugSelectionFlagB;
// 0x000ec438
const char g_debugVehicleSelectText[15] = "Vehicle Select";
// 0x000ea170
const char g_debugVehicleTypeFormat[8] = "TYPE_%d";
// R5 address to verify
BYTE g_nativeDebugFlag18DC20 = 0;
// R5 address to verify
float g_debugHeightmapStartX = 0;
// R5 address to verify
float g_debugHeightmapStartY = 0;
// R5 address to verify
DWORD g_debugHeightmapStage = 0;
// R5 address to verify
DWORD g_debugHeightmapFlagCopy = 0;
// R5 address to verify
FILE* g_debugHeightmapFile = 0;
// 0x000ec414
const char g_debugHeightmapFilename[] = "c:\\blocks\\SA2_bos.hmap";
// 0x000eb798
const double g_debugEulerNegativeOne = -1.0;
// R5 address to verify
DWORD g_debugHeightmapTileEnd = 900;
// R5 address to verify
DWORD g_debugHeightmapFinished = 0;
// R5 address to verify
DWORD g_debugHeightmapTilePrepared = 0;
// R5 address to verify
DWORD g_debugHeightmapWaitFrames = 0;
// 0x000ec3e0
const char g_debugHeightmapBlockFormat[] = "HM Setup Block: %d Row/Col: %d,%d XY: %.2f,%.2f";
// 0x000ec42c
const char g_debugHeightmapFinishedText[] = "Finished HM";

// 0x000ed484
const char g_debugRasterMissingText[] = "No texture!";
// 0x000ed4bc
const char g_debugRasterFirstFilename[] = "Raster1.bmp";
// 0x000ed490
const char g_debugRasterSecondFilename[] = "Raster2.bmp";
// 0x000ed49c
const char g_debugRasterDimensionsFormat[] = "Width %u Height: %u Depth: %u";

// Native returns this constant even for a null task; no task dereference.
#pragma bss_seg(".pstate$g")
// R5 address to verify
void* g_rwImageScratch;
#pragma bss_seg()

// R5 address to verify
const char* GameGetTaskName(void* task)
{
    (void)task;
    return g_taskNoneName;
}

// 0x000b40a0
DWORD GameGetTaskType(void* task)
{
    DWORD result = 0;
    if (task)
    {
        DWORD table = *(DWORD*)task;
        if (table >= 0x800000 && table <= 0x900000)
        {
            // clang-format off
            __asm {
                pushad
                mov edx,task
                mov ebx,[edx]
                mov edx,[ebx+0x10]
                mov ecx,task
                call edx
                mov result,eax
                popad
            }
            // clang-format on
            return result;
        }
    }
    return 0;
}

// 0x000b4050
void* GameGetTaskChild(void* task)
{
    void* result = 0;
    if (task)
    {
        DWORD table = *(DWORD*)task;
        if (table >= 0x800000 && table <= 0x900000)
        {
            // clang-format off
            // GTA SA virtual interface: preserve caller registers across the call.
            __asm {
                pushad
                mov edx,task
                mov ebx,[edx]
                mov edx,[ebx+8]
                mov ecx,task
                call edx
                mov result,eax
                popad
            }
            // clang-format on
            return result;
        }
    }
    return 0;
}

// 0x0009e0a0
void GameSetDebugState(DWORD first, DWORD second, DWORD stage)
{
    g_gameDebugStage = stage;
    g_debugSelectionFlagA = first;
    g_debugSelectionFlagB = second;
}

// R5 address to verify
void GameClearDebugState()
{
    g_gameDebugStage = 0;
}

// 0x0009e0d0
void GameRebuildDebugVehicle()
{
    if (g_debugSelectedVehicle)
        delete g_debugSelectedVehicle;
    g_debugSelectedVehicle = g_pGame->CreateVehicle(g_debugSelectedVehicleModel, 5, 5, 500, 0, FALSE);
}

// 0x0009e110
void GameDrawDebugEntities()
{
    if (!g_debugVehicleSelectionActive)
    {
        g_debugVehicleKeys = KeyStuff::GetInternalKeys();
        g_debugVehicleCamera = g_pGame->m_pCamera;
        g_debugVehicleCamera->Set(-4.0f, -4.0f, 502.0f, 0.0f, 0.0f, 0.0f);
        g_debugVehicleCamera->PointAt(5.0f, 5.0f, 500.0f, 1);
        g_pGame->GetPlayerPed()->SetControllable(FALSE);
        g_pGame->DisplayGameText(g_debugVehicleSelectText, 4000, 6);
        GameRebuildDebugVehicle();
        g_debugVehicleSelectionActive = 1;
    }
    g_pGame->EnableHUD(FALSE);
    CVehicle* preview = g_debugSelectedVehicle;
    if (preview && preview->m_pGameEntity)
    {
        CVector turn = {0, 0, 0.03f}, speed = {0, 0, 0};
        preview->SetTurnSpeed(turn);
        g_debugSelectedVehicle->SetSpeed(speed);
        CMatrix matrix;
        g_debugSelectedVehicle->GetMatrix(&matrix);
        matrix.position.x = 5.0f;
        matrix.position.y = 5.0f;
        matrix.position.z = 500.0f;
        g_debugSelectedVehicle->SetMatrix(matrix);
        preview = g_debugSelectedVehicle;
    }
    WORD* keys = (WORD*)g_debugVehicleKeys;
    if (keys[0x1c / 2] && !keys[0x4c / 2])
    {
        --g_debugSelectedVehicleModel;
        if (g_debugSelectedVehicleModel == 538)
            g_debugSelectedVehicleModel = 536;
        else if (g_debugSelectedVehicleModel == 399)
            g_debugSelectedVehicleModel = 611;
        GameRebuildDebugVehicle();
        return;
    }
    if (keys[0x20 / 2] && !keys[0x50 / 2])
    {
        ++g_debugSelectedVehicleModel;
        if (g_debugSelectedVehicleModel == 537)
            g_debugSelectedVehicleModel = 539;
        else if (g_debugSelectedVehicleModel == 612)
            g_debugSelectedVehicleModel = 400;
        GameRebuildDebugVehicle();
        return;
    }
    if (keys[0x1e / 2] && !keys[0x4e / 2])
    {
        if (preview)
            delete preview;
        g_debugSelectedVehicle = 0;
        g_debugVehicleCamera->Restore();
        g_gameDebugStage = 0;
        g_debugSelectionFlagA = 0;
        g_debugSelectionFlagB = 0;
        CPed* ped = g_pGame->GetPlayerPed();
        if (ped)
        {
            CMatrix matrix;
            ped->GetMatrix(&matrix);
            // Native still formats this unused temporary model label.
            char type[9] = {0};
            sprintf(type, g_debugVehicleTypeFormat, g_debugSelectedVehicleModel);
            CVehicle* created = g_pGame->CreateVehicle(g_debugSelectedVehicleModel, matrix.position.x - 5.0f, matrix.position.y - 5.0f, matrix.position.z + 1.0f, 0, FALSE);
            if (created)
                ped->PutIntoVehicle(created->m_nHandle, 0);
        }
        g_debugVehicleCamera->Detach();
        g_debugVehicleCamera->Restore();
        g_pGame->GetPlayerPed()->SetControllable(TRUE);
        g_pGame->EnableHUD(TRUE);
        g_debugVehicleSelectionActive = 0;
    }
}

// 0x000b3e00
DWORD __stdcall GameCountUnusedModelSlots()
{
    DWORD count = 0;
    // GTA SA virtual addresses: native model slots1000..19999.
    for (DWORD address = 0xa9c068; address != 0xaae948; address += 4)
        if (!*(DWORD*)address)
            ++count;
    return count;
}

// R5 address to verify
void __stdcall GameSetNativeDebugFlag18DC20(BYTE value)
{
    g_nativeDebugFlag18DC20 = value;
}

// Ignores GTA result and returns raw collision-position Z, even on failure.
// 0x0009de40
float GameDebugGroundHeight(const CVector* position)
{
    const volatile DWORD* source = (const volatile DWORD*)position;
    DWORD x = source[0];
    DWORD y = source[1];
    CVector end;
    *(DWORD*)&end.x = x;
    *(DWORD*)&end.y = y;
    end.z = -100.0f;
    BYTE collision[52];
    GameProcessLineOfSightRaw(position, &end, collision, (void**)&position, 1, 0, 0, 1, 1, 1, 0, 0);
    return *(float*)(collision + 8);
}

// R5 address to verify
void GameDebugOpenHeightmap()
{
    g_debugHeightmapFile = fopen(g_debugHeightmapFilename, g_customDownloadWriteMode);
    g_debugHeightmapFlagCopy = g_debugSelectionFlagA;
    g_debugHeightmapStage = 1;
}

// 0x0009de90
void GameDebugWriteHeightmap()
{
    float firstX;
    memcpy(&firstX, &g_debugHeightmapStartX, 4);
    if (!g_debugHeightmapFile)
        return;
    CVector start;
    memcpy(&start.y, &g_debugHeightmapStartY, 4);
    start.z = 530.0f;
    for (int row = 0; row < 200; ++row)
    {
        start.x = firstX;
        for (int column = 0; column < 200; ++column)
        {
            CVector end;
            end.x = start.x;
            memcpy(&end.y, &start.y, 4);
            end.z = -100.0f;
            BYTE collision[52];
            void* entity;
            GameProcessLineOfSightRaw(&start, &end, collision, &entity, 1, 0, 0, 1, 1, 1, 0, 0);
            DWORD height;
            memcpy(&height, collision + 8, 4);
            fwrite(&height, 1, 4, g_debugHeightmapFile);
            start.x += 1.0f;
        }
        start.y -= 1.0f;
    }
}

// R5 address to verify
void GameDebugSelectHeightmapBlock(int index)
{
    int row = 0;
    if (index > 29)
        row = index / 30;
    int column = (int)((DWORD)index - (DWORD)row * 30);
    int rawX = (int)((DWORD)column * 200), rawY = (int)((DWORD)row * 200);
    g_debugHeightmapStartX = (float)rawX - 3000.0f;
    double displayY = 3000.0f - (float)rawY;
    g_debugHeightmapStartY = (float)displayY;
    g_pChat->AddDebugMessage(g_debugHeightmapBlockFormat, index, row, column, (double)g_debugHeightmapStartX, displayY);
}

// R5 address to verify
void GameDebugMoveToHeightmapBlock()
{
    GameDebugSelectHeightmapBlock((int)g_debugHeightmapFlagCopy);
    CPed* ped = g_pGame->GetPlayerPed();
    ped->Teleport(g_debugHeightmapStartX + g_vehicleTrainSpeedMaximum, g_debugHeightmapStartY - g_vehicleTrainSpeedMaximum, 540.0f);
}

// R5 address to verify
void GameDebugProcessHeightmap()
{
    if (!g_debugHeightmapStage)
    {
        GameDebugOpenHeightmap();
        return;
    }
    if (g_debugHeightmapFinished)
    {
        // Native leaves stage, completion flag and the closed FILE pointer intact.
        g_pChat->AddDebugMessage(g_debugHeightmapFinishedText);
        fclose(g_debugHeightmapFile);
        CPed* ped = g_pGame->GetPlayerPed();
        ped->SetCollisionProcessed(TRUE);
        ped->SetCollisionFlag(TRUE);
        return;
    }
    CPed* ped = g_pGame->GetPlayerPed();
    ped->SetCollisionProcessed(FALSE);
    ped->SetCollisionFlag(FALSE);
    if (!g_debugHeightmapTilePrepared)
    {
        GameDebugMoveToHeightmapBlock();
        g_debugHeightmapTilePrepared = 1;
        g_debugHeightmapWaitFrames = 110;
        return;
    }
    if (!g_debugHeightmapWaitFrames)
    {
        GameDebugWriteHeightmap();
        DWORD next = g_debugHeightmapFlagCopy + 1;
        g_debugHeightmapTilePrepared = 0;
        g_debugHeightmapFlagCopy = next;
        if (next == g_debugHeightmapTileEnd)
            g_debugHeightmapFinished = 1;
        return;
    }
    --g_debugHeightmapWaitFrames;
}

// R5 address to verify
#define g_debugRasterSource (*(void**)(g_entityCollisionScratch + 0x1028))
// R5 address to verify
#define g_debugRasterResult (*(void**)(g_entityCollisionScratch + 0x102c))
// 0x0026dfb0
#define g_debugRasterAlternate (*(void**)(g_entityCollisionScratch + 0x1030))
// R5 address to verify
void GameDebugBindRasterResult()
{
    void* volatile& result = g_debugRasterResult;
    // clang-format off
    __asm {
        mov eax,0xc402d8
        mov ebx,[eax]
        mov dword ptr [g_entityCollisionScratch+0x1028],ebx
        push dword ptr [g_entityCollisionScratch+0x1028]
        mov edx,0x7f37c0
        call edx
        pop edx
        mov dword ptr [g_entityCollisionScratch+0x102c],eax
    }
    // clang-format on
    if (!result)
        g_pChat->AddDebugMessage(g_debugRasterMissingText);
    // Native live result reloads: raw GTA globals, including publication of NULL.
    *(void**)0xb4e690 = result;
    *(void**)0xb4e68c = result;
    *(void**)0xb4e47c = result;
    *(void**)0xb4e3ec = result;
    *(DWORD*)0x8a7780 = 0x40000000;
}

// 0x000b5b50
void GameDebugWriteRasterImage(void* raster, const char* filename)
{
    // RenderWare cdecl calls reload the shared image pointer at each stage.
    // clang-format off
    _asm push g_sceneRasterDepthAndWidth
    _asm push g_rwImageHeight
    _asm push g_sceneRasterDepthAndWidth[4]
    _asm mov edx, 0x8026e0
    _asm call edx
    _asm mov g_rwImageScratch, eax
    _asm pop edx
    _asm pop edx
    _asm pop edx

    _asm push g_rwImageScratch
    _asm mov edx, 0x8027a0
    _asm call edx
    _asm pop edx

    _asm push raster
    _asm push g_rwImageScratch
    _asm mov edx, 0x804250
    _asm call edx
    _asm pop edx
    _asm pop edx

    _asm push filename
    _asm push g_rwImageScratch
    _asm mov edx, 0x7ce990
    _asm call edx
    _asm pop edx
    _asm pop edx

    _asm push g_rwImageScratch
    _asm mov edx, 0x802740
    _asm call edx
    _asm pop edx
    // clang-format on
}

// R5 address to verify
void GameDebugDumpRasterImages()
{
    void* volatile& source = g_debugRasterSource;
    void* volatile& alternate = g_debugRasterAlternate;
    // GTA publishes the active raster in its RenderWare state.
    _asm mov eax, 0xc402d8
    _asm mov ebx, [eax]
    _asm mov dword ptr [g_entityCollisionScratch+0x1028], ebx
    BYTE* raster = (BYTE*)source;
    // Native dereferences the first pointer BEFORE checking it for null.
    g_sceneRasterDepthAndWidth[0] = *(DWORD*)(raster + 0x14);
    g_rwImageHeight = *(DWORD*)(raster + 0x10);
    g_sceneRasterDepthAndWidth[1] = *(DWORD*)(raster + 0xc);
    void* current = source;
    if (current)
    {
        GameDebugWriteRasterImage(current, g_debugRasterFirstFilename);
        g_pChat->AddDebugMessage(g_debugRasterDimensionsFormat, g_sceneRasterDepthAndWidth[1], g_rwImageHeight, g_sceneRasterDepthAndWidth[0]);
    }
    if (alternate)
    {
        raster = (BYTE*)alternate;
        g_sceneRasterDepthAndWidth[0] = *(DWORD*)(raster + 0x14);
        g_rwImageHeight = *(DWORD*)(raster + 0x10);
        g_sceneRasterDepthAndWidth[1] = *(DWORD*)(raster + 0xc);
        current = alternate;
        if (current)
        {
            GameDebugWriteRasterImage(current, g_debugRasterSecondFilename);
            g_pChat->AddDebugMessage(g_debugRasterDimensionsFormat, g_sceneRasterDepthAndWidth[1], g_rwImageHeight, g_sceneRasterDepthAndWidth[0]);
        }
    }
}
