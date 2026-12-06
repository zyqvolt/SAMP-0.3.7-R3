#include "anticheat.h"

#include "game/util.h"
#include "main.h"
#include "runutil.h" // CheckDuplicateD3D9Dlls (legacy)

#include <stdlib.h>
#include <tlhelp32.h> // CheckDuplicateD3D9Dlls (legacy)

// R5 address to verify
DWORD g_integrityVehicleChecksum;
// R5 address to verify
DWORD g_integrityPedChecksum;
// 0x0014fd98
DWORD g_integrityComparisons;
// R5 address to verify
DWORD g_integrityPending;
// R5 address to verify
BYTE g_integritySuppressCount;
// 0x00117478
DWORD g_clientIntegrityFrameMarker = 69;
// R5 address to verify
DWORD g_clientIntegrityFramePrevious;
// R5 address to verify
DWORD g_clientIntegrityFrameFirst;
// R5 address to verify
DWORD g_clientIntegrityFrameCounter;
// R5 address to verify
double g_clientTimerPreviousSeconds;

// R5 address to verify
__int64 g_clientTimerPreviousCounter;
// R5 address to verify
DWORD g_clientTimerFlags;
// R5 address to verify
__int64 g_clientTimerFrequency;
// R5 address to verify
DWORD g_clientTimerUsePerformanceCounter;
// R5 address to verify
DWORD g_clientTimerFrequencyAttempted;
// 0x000e8890
const double g_clientTimerUnsignedBias = 4294967296.0;
// 0x000e88a0
const double g_clientTimerMillisecondScale = 0.001;

// R5 address to verify
unsigned long g_clientD3D9BaseEncoded; // CheckDuplicateD3D9Dlls (legacy)
// R5 address to verify
unsigned long g_clientD3D9ImageSize; // CheckDuplicateD3D9Dlls (legacy)

// 0x0009d850
__declspec(noinline) DWORD* GameIntegrityVehicleArray()
{
    DWORD* array;
    // clang-format off
    _asm mov eax, 0xb74494
    _asm mov edx, [eax]
    _asm mov eax, [edx]
    _asm mov array, eax
    // clang-format on
    return array;
}

// 0x0009d870
__declspec(noinline) DWORD* GameIntegrityPedArray()
{
    DWORD* array;
    // clang-format off
    _asm mov eax, 0xb74490
    _asm mov edx, [eax]
    _asm mov eax, [edx]
    _asm mov array, eax
    // clang-format on
    return array;
}

// 0x0009d890
__declspec(noinline) DWORD GameIntegrityXor(const DWORD* data, DWORD count)
{
    DWORD value = 0;
    for (DWORD i = 0; i != count; ++i)
        value ^= data[i];
    return value;
}

// 0x0009d8b0
void GameDeviceIntegrityCycle()
{
    DWORD vehicles = 0, peds = 0;
    DWORD* data;
    if (!g_integrityPending)
    {
        data = GameIntegrityVehicleArray();
        if (data)
            g_integrityVehicleChecksum = GameIntegrityXor(data, 2000);
        else
            g_integrityVehicleChecksum = 0;
        data = GameIntegrityPedArray();
        if (data)
            g_integrityPedChecksum = GameIntegrityXor(data, 500);
        else
            g_integrityPedChecksum = 0;
        g_integrityPending = 1;
        return;
    }
    data = GameIntegrityVehicleArray();
    if (data)
        vehicles = GameIntegrityXor(data, 2000);
    data = GameIntegrityPedArray();
    if (data)
        peds = GameIntegrityXor(data, 500);
    if (g_integrityVehicleChecksum)
    {
        if (g_integrityVehicleChecksum != vehicles)
        {
            ++g_clientIntegrityFailures;
            if (GameIntegrityMismatch(12, 1, 6, 12, 17, 2, 50) != 69)
                exit(0);
        }
        if (!g_integritySuppressCount)
            ++g_integrityComparisons;
    }
    if (g_integrityPedChecksum)
    {
        if (g_integrityPedChecksum != peds)
        {
            ++g_clientIntegrityFailures;
            if (GameIntegrityMismatch(11, 1, 6, 12, 17, 2, 50) != 69)
                exit(0);
        }
        if (!g_integritySuppressCount)
            ++g_integrityComparisons;
    }
    g_integrityPending = 0;
}

// R5 address to verify
unsigned long CheckDuplicateD3D9Dlls() // legacy
{
    unsigned long matches = 0;
    char moduleName[MAX_PATH + 1];
    unsigned char d3d9[] = {0x8c, 0x66, 0x8c, 0x27, 0xc5, 0x8c, 0x8d, 0x8d, 0x0};
    char* d3d9Name = K_DecodeString(d3d9);
    unsigned char kernel[] = {0x6d, 0xac, 0x4e, 0xcd, 0xac, 0x8d, 0x66, 0x46, 0xc5, 0x8c, 0x8d, 0x8d, 0x0};
    char* kernelName = K_DecodeString(kernel);
    unsigned char snapshot[] = {0x68, 0x4e, 0xac, 0x2c, 0x8e, 0xac, 0x8a, 0xed, 0xed, 0x8d, 0xd, 0xac, 0x8d, 0xe, 0x66, 0x46, 0x6a, 0xcd, 0x2c, 0xe, 0x6e, 0xd, 0xed, 0x8e, 0x0};
    unsigned char first[] = {0xa9, 0xed, 0x8c, 0xae, 0x8d, 0xac, 0x66, 0x46, 0xc8, 0x2d, 0x4e, 0x6e, 0x8e, 0x0};
    unsigned char next[] = {0xa9, 0xed, 0x8c, 0xae, 0x8d, 0xac, 0x66, 0x46, 0xc9, 0xac, 0xf, 0x8e, 0x0};
    HMODULE kernelModule = GetModuleHandleA(kernelName);
    char* snapshotName = K_DecodeString(snapshot);
    FARPROC(WINAPI * resolve)(HMODULE, LPCSTR) = GetProcAddress;
    typedef HANDLE(WINAPI * SnapshotFunction)(DWORD, DWORD);
    typedef BOOL(WINAPI * ModuleFunction)(HANDLE, LPMODULEENTRY32);
    SnapshotFunction createSnapshot = (SnapshotFunction)resolve(kernelModule, snapshotName);
    ModuleFunction firstModule = (ModuleFunction)resolve(kernelModule, K_DecodeString(first));
    ModuleFunction nextModule = (ModuleFunction)resolve(kernelModule, K_DecodeString(next));
    HANDLE handle = createSnapshot(8, GetCurrentProcessId());
    if (handle == INVALID_HANDLE_VALUE)
        return 0;
    MODULEENTRY32 entry;
    entry.dwSize = sizeof(MODULEENTRY32);
    if (!firstModule(handle, &entry))
    {
        CloseHandle(handle);
        return 0;
    }
    do
    {
        // Native keeps this unbounded intermediate copy before its exact strcmp.
        strcpy(moduleName, entry.szModule);
        if (!strcmp(d3d9Name, moduleName))
        {
            g_clientD3D9BaseEncoded = (unsigned long)entry.modBaseAddr ^ 0xacacacac;
            g_clientD3D9ImageSize = entry.modBaseSize;
            ++matches;
        }
    }
    while (nextModule(handle, &entry));
    CloseHandle(handle);
    return matches;
}
