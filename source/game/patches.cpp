#include "game/patches.h"

#include "game/game.h"
#include "game/hooks.h"

#include <stdlib.h>
#include <string.h>
// R5 address to verify
DWORD g_gameVehicleControlPatched = 0;
// R5 address to verify
DWORD g_gameManualVehicleControl = 0;
// 0x001166e8
BYTE g_gamePatchStreamBytes[7] = {0xb8, 0x89, 0x8f, 0x6f, 0x0, 0xff, 0xe0};
// 0x001166f0
DWORD g_gamePatchValue1546c8 = 0x469c4000;
// 0x001166f4
DWORD g_gamePatchValue1546cc = 0xc69c4000;
// 0x00116718
float g_gamePatchValue1546f0 = 2.0f;
// 0x0011671c
DWORD g_gamePatchValue1546f4 = 0x461c4000;
// R5 address to verify
DWORD g_gameVersionAddressA;
// R5 address to verify
DWORD g_gameVersionAddressB;
// R5 address to verify
DWORD g_gameScanList[40000];

// 0x001c9718
GamePedModelRecord g_gamePedModels[319];
// 0x001cebd8
GameModelRecord32 g_gameModelRecords[20000];
// R5 address to verify
BYTE g_gameModelFlags[1024];

// R5 address to verify
DWORD g_gameCount44OperandSites[7] = {0x410dbb, 0x410de5, 0x410f68, 0x410aa4, 0x410cc4, 0x410ead, 0x411505};

// 0x000a71c0
void GameInstallVehicleDamageFilter()
{
    BOOL(WINAPI * protect)(LPVOID, SIZE_T, DWORD, PDWORD) = VirtualProtect;
    DWORD oldProtection, ignoredProtection;
    BYTE* site = (BYTE*)0x6d7c90;
    protect(site, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    DWORD restoreProtection = oldProtection;
    site[0] = 0xe9;
    *(DWORD*)(site + 1) = (DWORD)GameHookFilterVehicleDamage - 0x6d7c95;
    protect(site, 5, restoreProtection, &ignoredProtection);
}

static void InstallCallHook(DWORD dwInstallAddress, DWORD dwHookFunction)
{
    DWORD dwOldProtect, dwIgnoredProtect;
    VirtualProtect((LPVOID)dwInstallAddress, 5, PAGE_EXECUTE_READWRITE, &dwOldProtect);
    *(BYTE*)dwInstallAddress = 0xE8;
    *(DWORD*)(dwInstallAddress + 1) = dwHookFunction - (dwInstallAddress + 5);
    VirtualProtect((LPVOID)dwInstallAddress, 5, dwOldProtect, &dwIgnoredProtect);
}

// 0x000a7010
void GameInstallShotHooks()
{
    InstallCallHook(0x742495, (DWORD)GameHookProcessShotLineOfSight);
    InstallCallHook(0x7424ec, (DWORD)GameHookProcessShotLineOfSight);
    InstallCallHook(0x742548, (DWORD)GameHookProcessShotLineOfSight);
    InstallCallHook(0x740721, (DWORD)GameProcessShotLineOfSight);
    InstallCallHook(0x740b69, (DWORD)GameProcessShotLineOfSight);
    InstallCallHook(0x736247, (DWORD)GameProcessShotLineOfSight);
    InstallCallHook(0x7424cb, (DWORD)GameHookProcessShotLineOfSightSimple);
    InstallCallHook(0x73ac4b, (DWORD)GameHookAdjustShotRayPoint);
}

// 0x000aabe0
void GameApplyManualVehicleControlPatches()
{
    if (g_gameVehicleControlPatched)
        return;
    BOOL(WINAPI * protect)(LPVOID, SIZE_T, DWORD, PDWORD) = VirtualProtect;
    DWORD oldProtection;
    // GTA SA virtual addresses. Native leaves these pages writable.
    protect((void*)0x6e1be3, 37, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x6e1be3, 0x90, 37);
    protect((void*)0x6e1c38, 8, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x6e1c38, 0x90, 8);
    protect((void*)0x6e1d98, 15, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x6e1d98, 0x90, 15);
    protect((void*)0x6e1dbc, 8, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x6e1dbc, 0x90, 8);
    protect((void*)0x6e1ba0, 6, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x6e1ba0, 0x90, 6);
    protect((void*)0x6e1bb1, 6, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x6e1bb1, 0x90, 6);
    protect((void*)0x6e1bd2, 7, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x6e1bd2, 0x90, 7);
    const BYTE branch[] = {0x8a, 0x86, 0x28, 0x04, 0, 0, 0xa8, 0x40, 0x74, 0x28};
    memcpy((void*)0x6e1be5, branch, sizeof(branch));
    g_gameVehicleControlPatched = 1;
    g_gameManualVehicleControl = 1;
}

// 0x000aaeb0
void GameApplyInGamePatches()
{
    DWORD oldProtection;
    DWORD* patch;

    if (g_gameVersion == 1)
    {
        g_gameVersionAddressA = 0x7ee2a0;
        g_gameVersionAddressB = 0x7ee2a9;
    }
    else
    {
        g_gameVersionAddressA = 0x7ee2e0;
        g_gameVersionAddressB = 0x7ee2e9;
    }
    GameRelocateScanList();
    GameRelocatePedModels();
    GameRelocateModelFlags();
    GameRelocateModelRecords();
    GameIncreasePoolLimits();
    VirtualProtect((void*)0x004df7e2, 2, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x004df7e2 = 0x90909090;
    *(BYTE*)0x004df7e6 = 0x90;
    VirtualProtect((void*)0x005b8fe4, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x005b8fe4 = 0x7f;
    VirtualProtect((void*)0x005720a5, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x005720a5, 0x90, 5);
    VirtualProtect((void*)0x0053c159, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0053c159, 0x90, 5);
    VirtualProtect((void*)0x0053c136, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0053c136, 0x90, 5);
    if (g_gameVersion == 1)
    {
        VirtualProtect((void*)0x00748063, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
        patch = (DWORD*)(void*)0x00748063;
    }
    else
    {
        VirtualProtect((void*)0x007480b3, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
        patch = (DWORD*)(void*)0x007480b3;
    }
    memset(patch, 0x90, 5);
    VirtualProtect((void*)0x0058fbe9, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0058fbe9, 0x90, 5);
    VirtualProtect((void*)0x0086d1ec, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x0086d1ec = 0;
    VirtualProtect((void*)0x0053c090, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0053c090, 0x90, 5);
    VirtualProtect((void*)0x00440833, 8, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00440833, 0x90, 8);
    VirtualProtect((void*)0x0053ea08, 10, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0053ea08, 0x90, 10);
    VirtualProtect((void*)0x0071162c, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x0071162c = 0x50;
    VirtualProtect((void*)0x00609c08, 0x27, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00609c08, 0x90, 0x27);
    VirtualProtect((void*)0x0056e0fa, 0x12, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0056e0fa, 0x90, 0x12);
    VirtualProtect((void*)0x006bc9eb, 2, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(WORD*)0x006bc9eb = 0x9090;
    VirtualProtect((void*)0x004bc6c1, 3, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x004bc6c1 = 0xb0;
    *(BYTE*)0x004bc6c2 = 0;
    *(BYTE*)0x004bc6c3 = 0x90;
    VirtualProtect((void*)0x0044ac75, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x0044ac79 = 0x90;
    *(DWORD*)0x0044ac75 = 0x909001b0;
    VirtualProtect((void*)0x005b47b0, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x005b47b0 = 0xc3;
    VirtualProtect((void*)0x005e63a6, 0x13, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x005e63a6, 0x90, 0x13);
    VirtualProtect((void*)0x00621aea, 0xc, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00621aea, 0x90, 0xc);
    VirtualProtect((void*)0x0062d331, 0xb, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0062d331, 0x90, 0xb);
    VirtualProtect((void*)0x00741fff, 0x1b, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00741fff, 0x90, 0x1b);
    VirtualProtect((void*)0x00704e8a, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00704e8a, 0x90, 5);
    VirtualProtect((void*)0x004090a0, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x004090a0 = 0xc3;
    VirtualProtect((void*)0x00441482, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00441482, 0x90, 5);
    VirtualProtect((void*)0x00588be0, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x00588be0 = 0xc3;
    VirtualProtect((void*)0x0053c06a, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0053c06a, 0x90, 5);
    VirtualProtect((void*)0x00434272, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00434272, 0x90, 5);
    VirtualProtect((void*)0x60d64d, 2, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x0060d64e = 0x84;
    VirtualProtect((void*)0x00542485, 0xb, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00542485, 0x90, 0xb);
    VirtualProtect((void*)0x00612710, 3, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x00612710 = 0x33;
    *(BYTE*)0x00612711 = 0xc0;
    *(BYTE*)0x00612712 = 0xc3;
    VirtualProtect((void*)0x00613ba7, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00613ba7, 0x90, 5);
    VirtualProtect((void*)0x00609a4e, 6, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00609a4e, 0x90, 6);
    VirtualProtect((void*)0x006f8cf8, 0xc, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x006f8cf8 = 0x90909090;
    *(BYTE*)0x006f8cfc = 0x90;
    memcpy((void*)0x6f8cfd, g_gamePatchStreamBytes, 7);
    VirtualProtect((void*)0x0053c1c1, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0053c1c1, 0x90, 5);
    VirtualProtect((void*)0x00540040, 10, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x00540040 = 0x90909090;
    *(WORD*)0x00540044 = 0x9090;
    *(BYTE*)0x00540046 = 0x85;
    *(BYTE*)0x00540047 = 0xc9;
    *(BYTE*)0x00540048 = 0x74;
    VirtualProtect((void*)0x0056e5ad, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0056e5ad, 0x90, 5);
    VirtualProtect((void*)0x00541df5, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    VirtualProtect((void*)0x00609cb4, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00609cb4, 0x90, 5);
    VirtualProtect((void*)0x0060f2c4, 0x19, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0060f2c4, 0x90, 0x19);
    VirtualProtect((void*)0x006b18f1, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x006b18f1, 0x90, 5);
    VirtualProtect((void*)0x006b9298, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x006b9298, 0x90, 5);
    VirtualProtect((void*)0x006f1793, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x006f1793, 0x90, 5);
    VirtualProtect((void*)0x006f86b6, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x006f86b6, 0x90, 5);
    VirtualProtect((void*)0x0047c477, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x0047c477 = 0xeb;
    VirtualProtect((void*)0x0053a984, 2, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x0053a984 = 0xeb;
    *(BYTE*)0x0053a985 = 0x77;
    VirtualProtect((void*)0x0060f289, 8, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0060f289, 0x90, 8);
    VirtualProtect((void*)0x0060f29d, 0x13, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0060f29d, 0x90, 0x13);
    VirtualProtect((void*)0x0058db5f, 9, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x0058db5f = 0xbd;
    *(BYTE*)0x0058db60 = 0;
    *(BYTE*)0x0058db61 = 0;
    *(BYTE*)0x0058db62 = 0;
    *(BYTE*)0x0058db63 = 0;
    *(BYTE*)0x0058db64 = 0x90;
    *(BYTE*)0x0058db65 = 0x90;
    *(BYTE*)0x0058db66 = 0x90;
    *(BYTE*)0x0058db67 = 0x90;
    VirtualProtect((void*)0x00575b0e, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00575b0e, 0x90, 5);
    VirtualProtect((void*)0x0063adc8, 6, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0063adc8, 0x90, 6);
    VirtualProtect((void*)0x0058fc2e, 0x1e, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0058fc2e, 0x90, 0x1e);
    VirtualProtect((void*)0x005e1e70, 2, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x005e1e70 = 0x33;
    *(BYTE*)0x005e1e71 = 0xc0;
    VirtualProtect((void*)0x006a8500, 0x77, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x006a8500, 0xc3, 0x77);
    VirtualProtect((void*)0x00593d7c, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00593d7c, 0x90, 5);
    if (g_gameVersion == 1)
    {
        VirtualProtect((void*)0x007469af, 2, PAGE_EXECUTE_READWRITE, &oldProtection);
        *(BYTE*)0x007469af = 0x33;
        *(BYTE*)0x007469b0 = 0xc0;
    }
    else
    {
        VirtualProtect((void*)0x007469ff, 2, PAGE_EXECUTE_READWRITE, &oldProtection);
        *(BYTE*)0x007469ff = 0x33;
        *(BYTE*)0x00746a00 = 0xc0;
    }
    VirtualProtect((void*)0x0061e0c2, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x0061e0c2 = (DWORD)&g_gamePatchValue1546f0;
    VirtualProtect((void*)0x00454cc9, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x00454cc9 = (DWORD)&g_gamePatchValue1546f4;
    VirtualProtect((void*)0x005952a6, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x005952a6, 0x90, 5);
    VirtualProtect((void*)0x006884c4, 6, PAGE_EXECUTE_READWRITE, &oldProtection);
    VirtualProtect((void*)0x00688200, 6, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x006884c4 = 0x90909090;
    *(WORD*)0x006884c8 = 0x9090;
    *(DWORD*)0x00688200 = 0x90909090;
    *(WORD*)0x00688204 = 0x9090;
    VirtualProtect((void*)0x00570535, 0xf, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00570535, 0x90, 0xf);
    VirtualProtect((void*)0x005e7847, 0x11, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x005e7847, 0x90, 0x11);
    VirtualProtect((void*)0x00570546, 0xaf, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00570546, 0x90, 0xaf);
    VirtualProtect((void*)0x006d1874, 0x18, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x006d1874 = 0x6d17d5;
    *(DWORD*)0x006d1878 = 0x6d17d5;
    *(DWORD*)0x006d187c = 0x6d17d5;
    *(DWORD*)0x006d1880 = 0x6d17d5;
    *(DWORD*)0x006d1884 = 0x6d17d5;
    *(DWORD*)0x006d1888 = 0x6d17d5;
    VirtualProtect((void*)0x0064db49, 9, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0064db49, 0x90, 9);
    VirtualProtect((void*)0x0064bc9f, 9, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0064bc9f, 0x90, 9);
    VirtualProtect((void*)0x0064b872, 9, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0064b872, 0x90, 9);
    VirtualProtect((void*)0x005e7d62, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x005e7d62 = 0x5e;
    *(BYTE*)0x005e7d63 = 0x5d;
    *(BYTE*)0x005e7d64 = 0xc2;
    *(BYTE*)0x005e7d65 = 0x1c;
    *(BYTE*)0x005e7d66 = 0;
    VirtualProtect((void*)0x006348f6, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x006348f6 = 0xffffffff;
    VirtualProtect((void*)0x00634de2, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x00634de2 = 0xffffffff;
    VirtualProtect((void*)0x71a220, 0x400, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x0071a223 = 3;
    *(BYTE*)0x0071a5d5 = 3;
    *(BYTE*)0x0071a247 = 3;
    *(BYTE*)0x0071a282 = 3;
    *(BYTE*)0x0071a26a = 3;
    *(BYTE*)0x0071a2e5 = 3;
    *(BYTE*)0x0071a3ac = 3;
    *(BYTE*)0x0071a4b9 = 3;
    *(BYTE*)0x0071a53c = 3;
    *(BYTE*)0x0071a37f = 3;
    *(BYTE*)0x0071a518 = 3;
    *(BYTE*)0x0071a525 = 3;
    *(BYTE*)0x0071a54b = 3;
    *(BYTE*)0x0071a5b6 = 3;
    *(BYTE*)0x0071a3bb = 3;
    VirtualProtect((void*)0x007361b2, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x007361b2 = (DWORD)&g_gamePatchValue1546cc;
    VirtualProtect((void*)0x007361cb, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x007361cb = (DWORD)&g_gamePatchValue1546c8;
    VirtualProtect((void*)0x007361e0, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x007361e0 = (DWORD)&g_gamePatchValue1546cc;
    VirtualProtect((void*)0x007361f5, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x007361f5 = (DWORD)&g_gamePatchValue1546c8;
    VirtualProtect((void*)0x00524582, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x00524582, 0x90, 5);
    VirtualProtect((void*)0x00712025, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x00712025 = 1;
    VirtualProtect((void*)0x858b90, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    VirtualProtect((void*)0x0053bf28, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x0053bf28, 0x90, 5);
    VirtualProtect((void*)0x00859520, 8, PAGE_EXECUTE_READWRITE, &oldProtection);
    VirtualProtect((void*)0x00c17044, 8, PAGE_EXECUTE_READWRITE, &oldProtection);
    VirtualProtect((void*)0x004c3a5b, 10, PAGE_EXECUTE_READWRITE, &oldProtection);
    memset((void*)0x004c3a5b, 0x90, 10);
    VirtualProtect((void*)0x0047bf54, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    GameInstallEventOpcodes();
    return;
}

// 0x00002100
__declspec(noinline) void GameInstallEventOpcodes()
{
    *(DWORD*)0x47bf54 = (DWORD)GameSetEventOpcode;
    *(DWORD*)0x47bf88 = (DWORD)GamePlayerDriverOpcode;
}

#include "game/limit_values.inc"
// 0x000aaa80
void GameRelocateScanList()
{
    DWORD oldProtection;
    memset(g_gameScanList, 0, sizeof(g_gameScanList));
    for (int i = 0; i != 14; i++)
    {
        if (g_gameVersion == 1)
        {
            VirtualProtect((void*)g_gameScanDirectUSA[i], 4, PAGE_EXECUTE_READWRITE, &oldProtection);
            *(DWORD*)g_gameScanDirectUSA[i] = (DWORD)g_gameScanList;
        }
        else if (g_gameVersion == 2)
        {
            VirtualProtect((void*)g_gameScanDirectEU[i], 4, PAGE_EXECUTE_READWRITE, &oldProtection);
            *(DWORD*)g_gameScanDirectEU[i] = (DWORD)g_gameScanList;
        }
    }
    for (int j = 0; j != 56; j++)
    {
        if (g_gameVersion == 1)
        {
            VirtualProtect((void*)g_gameScanOperandUSA[j], 8, PAGE_EXECUTE_READWRITE, &oldProtection);
            *(DWORD*)(g_gameScanOperandUSA[j] + 3) = (DWORD)g_gameScanList;
        }
        else if (g_gameVersion == 2)
        {
            VirtualProtect((void*)g_gameScanOperandEU[j], 8, PAGE_EXECUTE_READWRITE, &oldProtection);
            *(DWORD*)(g_gameScanOperandEU[j] + 3) = (DWORD)g_gameScanList;
        }
    }
    for (int k = 0; k != 11; k++)
    {
        VirtualProtect((void*)g_gameScanSecondSites[k], 8, PAGE_EXECUTE_READWRITE, &oldProtection);
        *(DWORD*)(g_gameScanSecondSites[k] + 3) = (DWORD)(g_gameScanList + 1);
    }
    // In the native DLL the ped store begins exactly one-past the 40000-DWORD scan list.
    // These four operands terminate scan traversal; they do not reference ped records.
    for (int p = 0; p != 4; p++)
    {
        VirtualProtect((void*)g_gamePedReferenceSites[p], 4, PAGE_EXECUTE_READWRITE, &oldProtection);
        *(DWORD*)g_gamePedReferenceSites[p] = (DWORD)(g_gameScanList + 40000);
    }
    VirtualProtect((void*)0x564dc7, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x564dc7 = (DWORD)((BYTE*)g_gameScanList + 0x1c200);
    VirtualProtect((void*)0x40936a, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x40936a = (DWORD)(g_gameScanList + 1);
    memset((void*)0xb7d0b8, 0, 0x1c200);
}

// 0x000aa9c0
void GameRelocatePedModels()
{
    for (int i = 0; i != 319; i++)
    {
        g_gamePedModels[i].vtable = 0x85bdc0;
        memset(g_gamePedModels[i].data, 0, 64);
    }
    DWORD oldProtection;
    VirtualProtect((void*)0x4c67ad, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x4c67ad = (DWORD)g_gamePedModels;
}

// 0x000aaa10
void GameRelocateModelRecords()
{
    for (int i = 0; i != 20000; i++)
    {
        g_gameModelRecords[i].vtable = 0x85bbf0;
        memset(g_gameModelRecords[i].data, 0, 28);
    }
    DWORD oldProtection;
    BOOL(WINAPI * protect)(LPVOID, SIZE_T, DWORD, PDWORD) = VirtualProtect;
    for (int j = 0; j != 14; j++)
    {
        protect((void*)g_gameModelReferenceSites[j], 4, PAGE_EXECUTE_READWRITE, &oldProtection);
        *(DWORD*)g_gameModelReferenceSites[j] = (DWORD)g_gameModelRecords;
    }
}

// 0x000aad60
void GameRelocateModelFlags()
{
    DWORD oldProtection;
    BOOL(WINAPI * protect)(LPVOID, SIZE_T, DWORD, PDWORD) = VirtualProtect;
    memcpy(g_gameModelFlags, g_gameDefaultModelFlags, 1024);
    protect((void*)0x44b1c1, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x44b1c1 = (DWORD)g_gameModelFlags;
    protect((void*)0x4c8390, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x4c8390 = (DWORD)g_gameModelFlags;
    protect((void*)0x4c8399, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x4c8399 = (DWORD)(g_gameModelFlags + 1);
    protect((void*)0x4c83a3, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x4c83a3 = (DWORD)(g_gameModelFlags + 2);
    protect((void*)0x5817cc, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x5817cc = (DWORD)g_gameModelFlags;
    protect((void*)0x582176, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x582176 = (DWORD)g_gameModelFlags;
    protect((void*)0x6a6ffa, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x6a6ffa = (DWORD)g_gameModelFlags;
}

// 0x000aa590
void GameIncreasePoolLimits()
{
    DWORD oldProtection;
    GameWaitUnprotect((BYTE*)0x551024, 7, 0x68);
    memcpy((void*)0x551024, g_gamePoolPatchOne, 7);
    VirtualProtect((void*)0x55105f, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x55105f = 20000;
    VirtualProtect((void*)0x5510cf, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x5510cf = 4000;
    VirtualProtect((void*)0x550f46, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x550f46 = 100000;
    VirtualProtect((void*)0x550f82, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x550f82 = 8000;
    VirtualProtect((void*)0x550fba, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x550fba = 5000;
    VirtualProtect((void*)0x551097, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x551097 = 3000;
    VirtualProtect((void*)0x550ff2, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x550ff2 = 0xf0;
    VirtualProtect((void*)0x551283, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x551283 = 0xf0;
    VirtualProtect((void*)0x551140, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x551140 = 5;
    VirtualProtect((void*)0x551178, 1, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(BYTE*)0x551178 = 1;
    VirtualProtect((void*)0x54f3a1, 4, PAGE_EXECUTE_READWRITE, &oldProtection);
    *(DWORD*)0x54f3a1 = 6000;
    VirtualProtect((void*)0x551106, 5, PAGE_EXECUTE_READWRITE, &oldProtection);
    memcpy((void*)0x551106, g_gamePoolPatchTwo, 5);
}

// Legacy helper name retained from the 0.2x source; API failures are ignored.
// 0x000aa120
void _patch(DWORD address, BYTE* data, int byteCount)
{
    DWORD oldProtection, ignoredProtection;
    VirtualProtect((void*)address, byteCount, PAGE_EXECUTE_READWRITE, &oldProtection);
    memcpy((void*)address, data, byteCount);
    VirtualProtect((void*)address, byteCount, oldProtection, &ignoredProtection);
}

// Legacy allocation patches; native retains these allocations indefinitely.
#define patch(a, b) _patch(a, b, sizeof(b))
#define memadd(num, arr)                                                                                                                                                           \
    dwAlloc += num;                                                                                                                                                                \
    cBytes = (char*)&dwAlloc;                                                                                                                                                      \
    for (int i = 0; i < 4; i++)                                                                                                                                                    \
    arr[i] = cBytes[i]
// 0x000aa170
void SetIPLs(int iIPLs, int iGtaVersion)
{
    DWORD dwAlloc = (DWORD)malloc((DWORD)iIPLs + 4);
    if (dwAlloc)
    {
        memset((void*)dwAlloc, 0x0, (DWORD)iIPLs + 4);
        char* cBytes = (char*)&dwAlloc;

        BYTE bIPLs[] = {cBytes[0], cBytes[1], cBytes[2], cBytes[3]};

        if (iGtaVersion == 1)
        {
            patch(0x1569777, bIPLs);
            patch(0x15649FA, bIPLs);
            patch(0x1561160, bIPLs);
        }
        else
        {
            patch(0x1569717, bIPLs);
            patch(0x156495A, bIPLs);
            patch(0x156115C, bIPLs);
        }
        patch(0x40619B, bIPLs);
        patch(0x405C3D, bIPLs);
    }
}

// 0x000aa280
void SetTimedObjects(int iTimedObjects)
{
    DWORD dwAlloc = (DWORD)malloc((0x24 * (DWORD)iTimedObjects) + 4);
    if (dwAlloc)
    {
        memset((LPVOID)dwAlloc, 0x00, (0x24 * (DWORD)iTimedObjects) + 4);
        for (DWORD i = dwAlloc + 4; i < (dwAlloc + 4 + (0x24 * (DWORD)iTimedObjects)); i += 0x24)
        {
            *(BYTE*)i = 0xB0;
            *(BYTE*)(i + 1) = 0xBC;
            *(BYTE*)(i + 2) = 0x85;
            *(BYTE*)(i + 10) = 0xFF;
            *(BYTE*)(i + 11) = 0xFF;
            *(BYTE*)(i + 34) = 0xFF;
            *(BYTE*)(i + 35) = 0xFF;
        }
        char* cBytes = (char*)&dwAlloc;
        BYTE bTimedObjects[] = {cBytes[0], cBytes[1], cBytes[2], cBytes[3]};
        patch(0x4C66B1, bTimedObjects);
        patch(0x4C66C2, bTimedObjects);
        patch(0x84BC51, bTimedObjects);
        patch(0x856261, bTimedObjects);
        patch(0x4C683B, bTimedObjects);
        memadd(4, bTimedObjects);
        patch(0x4C6464, bTimedObjects);
        patch(0x4C66BD, bTimedObjects);
        cBytes = (char*)&iTimedObjects;
        BYTE pushTimedObjects[] = {0x68, cBytes[0], cBytes[1], cBytes[2], cBytes[3]};
        patch(0x4C58A5, pushTimedObjects);
    }
}

#undef patch
#undef memadd

// 0x000aa4e0
void GamePatchCount44(DWORD count)
{
    DWORD oldProtect;
    VirtualProtect((void*)0x411458, 4, PAGE_EXECUTE_READWRITE, &oldProtect);
    *(DWORD*)0x411458 = count;
    for (int index = 0; index != 7; ++index)
    {
        DWORD oldOperandProtect;
        VirtualProtect((void*)(g_gameCount44OperandSites[index] + 2), 4, PAGE_EXECUTE_READWRITE, &oldOperandProtect);
        *(DWORD*)(g_gameCount44OperandSites[index] + 2) = count * 44;
    }
}

// R5 address to verify
void GameSetFontPatchBytes3()
{
    // GTA SA virtual addresses; native does not call VirtualProtect here.
    *(BYTE*)0x71a223 = 3;
    *(BYTE*)0x71a5d5 = 3;
    *(BYTE*)0x71a247 = 3;
    *(BYTE*)0x71a282 = 3;
    *(BYTE*)0x71a26a = 3;
    *(BYTE*)0x71a2e5 = 3;
    *(BYTE*)0x71a3ac = 3;
    *(BYTE*)0x71a4b9 = 3;
    *(BYTE*)0x71a53c = 3;
    *(BYTE*)0x71a37f = 3;
    *(BYTE*)0x71a518 = 3;
    *(BYTE*)0x71a525 = 3;
    *(BYTE*)0x71a54b = 3;
    *(BYTE*)0x71a5b6 = 3;
    *(BYTE*)0x71a3bb = 3;
}

// R5 address to verify
void GameApplyDebugInitializationPatches()
{
    BOOL(WINAPI * protect)(LPVOID, SIZE_T, DWORD, PDWORD) = VirtualProtect;
    DWORD ignoredProtection;
    protect((void*)0x704e8a, 5, PAGE_EXECUTE_READWRITE, &ignoredProtection);
    memset((void*)0x704e8a, 0x90, 5);
    protect((void*)0x609a4e, 6, PAGE_EXECUTE_READWRITE, &ignoredProtection);
    memset((void*)0x609a4e, 0x90, 6);
    GamePrepareHooks();
    GameRelocateScanList();
    GameRelocatePedModels();
    GameRelocateModelFlags();
    GameRelocateModelRecords();
    GameIncreasePoolLimits();
    protect((void*)0x47bf54, 4, PAGE_EXECUTE_READWRITE, &ignoredProtection);
    GameInstallEventOpcodes();
}
