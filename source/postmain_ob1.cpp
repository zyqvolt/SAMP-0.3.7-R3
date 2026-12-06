#include "config.h"
#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/custommodels.h"
#include "game/util.h"
#include "main.h"

#include <Alloc.h>
#include <LzmaDec.h>

#include <stdio.h>
#include <string.h>

// 0x000c3a00
int __stdcall CustomModelLzmaDecode(BYTE* destination, DWORD* destinationLength, const BYTE* source, DWORD* sourceLength, const BYTE* properties, DWORD propertySize)
{
    ELzmaStatus status;
    return LzmaDecode(destination, (SizeT*)destinationLength, source, (SizeT*)sourceLength, properties, propertySize, LZMA_FINISH_ANY, &status, &g_Alloc);
}

// 0x000c3a40
IDirect3DDevice9* GameGetCurrentD3DDevice()
{
    return *(IDirect3DDevice9**)0xc97c28;
}

// 0x000c3ad0
const char* ClientGetCacheDirectory()
{
    return g_clientCacheDirectory;
}

// 0x000c3af0
void ClientInitializeCacheDirectory()
{
    memset(g_clientCacheDirectory, 0, 261);
    BYTE configured[261];
    DWORD length = 260, type;
    memset(configured, 0, sizeof(configured));
    HKEY key;
    sprintf(g_clientCacheDirectory, "%s\\cache", g_clientDataDirectory);
    if (RegOpenKeyExA(HKEY_CURRENT_USER, "Software\\SAMP", 0, KEY_READ, &key) == ERROR_SUCCESS)
    {
        if (RegQueryValueExA(key, "model_cache", 0, &type, configured, &length) == ERROR_SUCCESS)
            strncpy(g_clientCacheDirectory, (const char*)configured, 261);
    }
    // Native does not close key and does not validate value type or copied termination.
    if (!ClientPathExists(g_clientCacheDirectory))
        CreateDirectoryA(g_clientCacheDirectory, 0);
    char local[264];
    sprintf(local, "%s\\local", g_clientCacheDirectory);
    if (!ClientPathExists(local))
        CreateDirectoryA(local, 0);
}

// 0x000c3c00
const char* CustomModelGetProxy()
{
    memset(g_customProxy, 0, 261);
    HKEY key;
    DWORD length = 260, type;
    LONG status = RegOpenKeyExA(HKEY_CURRENT_USER, g_customRegistryKey, 0, 0x20019, &key);
    if (!status)
    {
        // Native intentionally does not close the opened key.
        return RegQueryValueExA(key, g_customProxyValue, (LPDWORD)status, &type, (BYTE*)g_customProxy, &length) == 0 ? g_customProxy : 0;
    }
    return 0;
}

// 0x000c3c70
void ClientInitializePaths()
{
    memset(g_clientDataDirectory, 0, 261);
    const char* documents = (const char*)0xc92368; // GTA SA virtual address.
    if (!strlen(documents))
    {
        GetCurrentDirectoryA(261, g_clientDataDirectory);
        return;
    }
    sprintf(g_clientDataDirectory, "%s\\SAMP", documents);
    if (!ClientPathExists(g_clientDataDirectory))
        CreateDirectoryA(g_clientDataDirectory, 0);
    char screens[264];
    sprintf(screens, "%s\\screens", g_clientDataDirectory);
    BOOL screensExist = ClientPathExists(screens);
    if (!screensExist)
        CreateDirectoryA(screens, (LPSECURITY_ATTRIBUTES)screensExist);
    ClientInitializeCacheDirectory();
}

// 0x000c3e20
void ClientSetRenderState(DWORD state, DWORD value)
{
    // Call the RenderWare engine's render-state callback in GTA.
    _asm push value
    _asm push state
    _asm mov ebx, 0xc97b24
    _asm mov eax, [ebx]
    _asm call dword ptr [eax+0x20]
    _asm add esp, 8
}

// 0x000c3e40
__declspec(naked) DWORD GameRwInvokeEngineSlot24(DWORD first, DWORD second)
{
    // clang-format off
    __asm {
        push ebp
        mov ebp,esp
        push ebx
        push dword ptr [ebp+0xc]
        push dword ptr [ebp+8]
        mov ebx,0xc97b24
        mov eax,dword ptr [ebx]
        call dword ptr [eax+0x24]
        add esp,8
        pop ebx
        pop ebp
        ret
    }
    // clang-format on
}

// 0x000c3ec0
void Settings::GetFromCommandLine(const char* line, char* output)
{
    while (*line == ' ')
        ++line;
    while (*line && *line != ' ' && *line != '-' && *line != '/')
        *output++ = *line++;
    *output = 0;
}

// 0x000c3f10
void Settings::GetFromQuotes(const char* line, char* output)
{
    while (*line != '"')
        ++line;
    ++line;
    while (*line && *line != '"')
        *output++ = *line++;
    *output = 0;
}

// 0x000c45b0
void Settings::Initialize()
{
    const char* line = GetCommandLineA();
    memset(&g_clientSettings, 0, sizeof(g_clientSettings));
    while (*line)
    {
        if (*line == '-' || *line == '/')
        {
            ++line;
            switch (*line)
            {
                case 'd':
                    g_clientSettings.debug = TRUE;
                    g_clientSettings.online = FALSE;
                    break;
                case 'c':
                    g_clientSettings.online = TRUE;
                    g_clientSettings.debug = FALSE;
                    break;
                case 'z':
                    GetFromCommandLine(++line, g_clientSettings.password);
                    break;
                case 'h':
                    GetFromCommandLine(++line, g_clientSettings.host);
                    break;
                case 'p':
                    GetFromCommandLine(++line, g_clientSettings.port);
                    break;
                case 'n':
                    GetFromCommandLine(++line, g_clientSettings.nickname);
                    break;
                case 'l':
                    GetFromQuotes(++line, g_clientSettings.debugScript);
                    break;
            }
        }
        ++line;
    }
}
