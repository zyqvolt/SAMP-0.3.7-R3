#include "main.h"

#include "anticheat.h"
#include "cmdprocs.h"
#include "config.h"
#include "d3dhook/ID3DXFontHook.h"
#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/game.h"
#include "game/hooks.h"
#include "game/model_preview.h"
#include "gui/chatwindow.h"
#include "gui/cmdwindow.h"
#include "gui/gui.h"

#include <RakClientInterface.h>

#include <mmsystem.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <static_assert.h>

// Client runtime globals, initialization and frame coordination.
// 0x00117470
BYTE g_hookHudAspectFix = 1;
// 0x00117474
BYTE g_mainUnusedFlag[4] = {0x00, 0xff, 0x00, 0xff};
// 0x00117478
DWORD g_clientIntegrityFrameMarker = 69;

// Forward declarations for pointer globals moved to main.cpp (R5 0x1026dfe0..0x1026ec50)
class CArchiveFS;
class CCustomModels;
class CFonts;
class CPlayerTags;
class CScoreboard;
class CDialog;
class CRenderPanel;
class CDownloadWindow;
class CLabel;
class CObjectSelection;
class CTextDrawSelection;
class CNetStats;
class CSrvNetStats;
class CHelpDialog;
class CChatBubble;
class CAudioStream;
class CSpawnScreen;
class CObjectMaterialText;
class CDXUTDialogResourceManager;
class CDXUTDialog;

// R5 0x1026dfe0 .. 0x1026ec50 (.bss in exact R5 declaration order via explicit zero-init)
IDirect3DDevice9* g_clientSavedGameDevice = 0;       // 0x1026dfe0
ClientSettings g_clientSettings = {0};               // 0x1026dfe8
char g_customProxy[261] = {0};                       // 0x1026e500
char g_clientConfigFilename[520] = {0};              // 0x1026e608
char g_clientChatFilename[264] = {0};                // 0x1026e810
char g_clientDataDirectory[261] = {0};               // 0x1026e918
char g_clientCacheDirectory[261] = {0};              // 0x1026ea20
int g_gameVersion = 0;                               // 0x1026eb28
static DWORD g_mainUnused1026eb2c = 0;               // 0x1026eb2c
DWORD g_clientQuitRequested = 0;                     // 0x1026eb30
DWORD g_clientQuitStarted = 0;                       // 0x1026eb34
HMODULE g_clientModule = 0;                          // 0x1026eb38
DWORD g_gameLoopAddress = 0;                         // 0x1026eb3c
IDirect3DDevice9* g_gameD3DDevice = 0;               // 0x1026eb40
CArchiveFS* g_pArchive = 0;                          // 0x1026eb44
CPlayerTags* g_devicePlayerTags = 0;                 // 0x1026eb48
CScoreboard* g_deviceScoreboard = 0;                 // 0x1026eb4c
CDialog* g_renderDialog = 0;                         // 0x1026eb50
CRenderPanel* g_renderPanel = 0;                     // 0x1026eb54
CDownloadWindow* g_renderDownloadWindow = 0;         // 0x1026eb58
CLabel* g_deviceLabel = 0;                           // 0x1026eb5c
BYTE* g_deviceObjectEdit = 0;                        // 0x1026eb60
CObjectSelection* g_renderObjectSelection = 0;       // 0x1026eb64
CTextDrawSelection* g_renderTextDrawSelection = 0;   // 0x1026eb68
CNetStats* g_renderNetStats = 0;                     // 0x1026eb6c
CSrvNetStats* g_renderServerNetStats = 0;            // 0x1026eb70
CHelpDialog* g_renderHelp = 0;                       // 0x1026eb74
CChatBubble* g_renderChatBubble = 0;                 // 0x1026eb78
CConfig* g_pConfig = 0;                              // 0x1026eb7c
CChat* g_pChat = 0;                                  // 0x1026eb80
CInput* g_pInput = 0;                                // 0x1026eb84
BYTE* g_deviceDeathWindow = 0;                       // 0x1026eb88
CAudioStream* g_renderAudioStream = 0;               // 0x1026eb8c
CSpawnScreen* g_deviceSpawnScreen = 0;               // 0x1026eb90
void* g_pNetGame = 0;                                // 0x1026eb94
CCustomModels* g_customModels = 0;                   // 0x1026eb98
CFonts* g_deviceFonts = 0;                           // 0x1026eb9c
BYTE* g_devicePlateManager = 0;                      // 0x1026eba0
CObjectMaterialText* g_deviceMaterialText = 0;       // 0x1026eba4
CModelPreview* g_modelPreview = 0;                   // 0x1026eba8
CGame* g_pGame = 0;                                  // 0x1026ebac
DWORD g_clientDeviceInitialized = 0;                 // 0x1026ebb0
DWORD g_clientNetworkInitialized = 0;                // 0x1026ebb4
BYTE g_renderShowVehicleInfo = 0;                    // 0x1026ebb8
static DWORD g_mainUnused1026ebbc = 0;               // 0x1026ebbc
DWORD g_clientPreviousRenderState = 0;               // 0x1026ebc0
DWORD g_clientRenderCaller = 0;                      // 0x1026ebc4
DWORD g_clientRenderState = 0;                       // 0x1026ebc8
DWORD g_clientRenderValue = 0;                       // 0x1026ebcc
DWORD g_clientIntegrityFailures = 0;                 // 0x1026ebd0
DWORD g_clientIntegrityFailed = 0;                   // 0x1026ebd4
DWORD g_clientSkipGameFrame = 0;                     // 0x1026ebd8
DWORD g_hookFogEnabled = 0;                          // 0x1026ebdc
DWORD g_hookDisableFog = 0;                          // 0x1026ebe0
static DWORD g_mainUnused1026ebe4 = 0;               // 0x1026ebe4
DWORD g_clientIntegrityFramePrevious = 0;            // 0x1026ebe8
DWORD g_clientIntegrityFrameFirst = 0;               // 0x1026ebec
DWORD g_clientIntegrityFrameCounter = 0;             // 0x1026ebf0
double g_clientTimerPreviousSeconds = 0.0;           // 0x1026ebf8
__int64 g_clientTimerPreviousCounter = 0;            // 0x1026ec00
DWORD g_clientTimerFlags = 0;                        // 0x1026ec08
__int64 g_clientTimerFrequency = 0;                  // 0x1026ec10
DWORD g_clientTimerUsePerformanceCounter = 0;        // 0x1026ec18
DWORD g_clientTimerFrequencyAttempted = 0;           // 0x1026ec1c
CDXUTDialogResourceManager* g_deviceDialogResources = 0; // 0x1026ec20
CDXUTDialog* g_renderFirstDialog = 0;                // 0x1026ec24
CDXUTDialog* g_guiScoreboardDialog = 0;              // 0x1026ec28
CDXUTDialog* g_renderSecondDialog = 0;               // 0x1026ec2c
CDXUTDialog* g_guiServerDialog = 0;                  // 0x1026ec30
CDXUTDialog* g_guiPanelDialog = 0;                   // 0x1026ec34
CDXUTDialog* g_guiDownloadDialog = 0;                // 0x1026ec38
IDirect3DSurface9* g_deviceCursorSurface = 0;        // 0x1026ec3c

// 0x0026ebac
// 0x0026eb84
// 0x0026eb80
// 0x0026eb94

// R5 address to verify
// R5 address to verify
// R5 address to verify
STATIC_ASSERT(sizeof(CNetGame) == 0x3e2);
STATIC_ASSERT(sizeof(CTextDrawSelection) == 10);
// 0x0026ebd0
// R5 address to verify
// R5 address to verify
// R5 address to verify
// R5 address to verify

// 0x000c4790
void ClientInitializeDeviceAndGui()
{
    if (!g_clientDeviceInitialized)
    {
        ClientInitializePaths();
        sprintf(g_clientConfigFilename, "%s\\sa-mp.cfg", g_clientDataDirectory);
        sprintf(g_clientChatFilename, "%s\\chatlog.txt", g_clientDataDirectory);
        g_pConfig = new CConfig(g_clientConfigFilename);
        timeBeginPeriod(1);
        GameMarkStartupStage();
        ClientInstallWindowProcedure();
        g_clientSavedGameDevice = *(IDirect3DDevice9**)0xc97c28;
        g_gameD3DDevice = g_pGame->GetDevice();
        *(IDirect3DDevice9**)0xc97c28 = new IDirect3DDevice9Hook;
        g_gameD3DDevice->ShowCursor(FALSE);
        g_deviceFonts = new CFonts(g_gameD3DDevice);
        g_pChat = new CChat(g_gameD3DDevice, g_deviceFonts, g_clientChatFilename);
        g_pInput = new CInput(g_gameD3DDevice);
        g_fontOriginalText = (char*)calloc(1, 100001);
        g_fontStrippedText = (char*)calloc(1, 100001);
        if (g_pConfig->GetIntValue("timestamp"))
        {
            CChat* chat = g_pChat;
            chat->m_bTimestamps = true;
            chat->m_bRedraw = TRUE;
        }
        if (g_pConfig->GetIntValue("pagesize"))
            g_pChat->SetPageSize(g_pConfig->GetIntValue("pagesize"));
        if (g_pConfig->GetIntValue("nohudscalefix") == 1)
            g_hookHudAspectFix = 0;
        ClientInitializeDialogResources();
        if (g_clientSettings.online)
        {
            g_deviceDeathWindow = (BYTE*)new CDeathWindow(g_gameD3DDevice);
            g_deviceSpawnScreen = new CSpawnScreen(g_gameD3DDevice);
            g_devicePlayerTags = new CPlayerTags(g_gameD3DDevice);
            g_deviceScoreboard = new CScoreboard(g_gameD3DDevice);
            g_renderDialog = new CDialog(g_gameD3DDevice);
            g_renderPanel = new CRenderPanel(g_gameD3DDevice);
            g_renderDownloadWindow = new CDownloadWindow(g_gameD3DDevice);
            g_renderNetStats = new CNetStats(g_gameD3DDevice);
            g_renderServerNetStats = new CSrvNetStats(g_gameD3DDevice);
            g_renderHelp = new CHelpDialog(g_gameD3DDevice);
            g_renderChatBubble = new CChatBubble;
        }
        g_deviceLabel = new CLabel(g_gameD3DDevice);
        g_deviceObjectEdit = (BYTE*)new CObjectEdit(g_gameD3DDevice);
        g_renderObjectSelection = new CObjectSelection;
        g_renderTextDrawSelection = new CTextDrawSelection;
        g_devicePlateManager = (BYTE*)new CLicensePlate(g_gameD3DDevice);
        g_deviceMaterialText = new CObjectMaterialText(g_gameD3DDevice);
        g_modelPreview = new CModelPreview;
        ClientInitializeGui();
        Commands::Setup();
        {
            // GTA SA VA: 0x00c97b24; native uses an inline asm hook install.
            DWORD hook = (DWORD)ClientRenderStateHook;
            // clang-format off
            __asm {
                mov ebx, 0xc97b24
                mov eax, [ebx]
                mov edx, [eax+0x20]
                mov g_clientPreviousRenderState, edx
                mov edx, hook
                mov [eax+0x20], edx
            }
            // clang-format on
        }
        g_pGame->SetMaxStats();
        g_pGame->LetTimeGo(0);
        if (g_clientSettings.debug)
        {
            CCamera* camera = g_pGame->m_pCamera;
            camera->Detach();
            camera->Restore();
            g_pGame->EnableHUD(TRUE);
            g_pGame->EnableClock(false);
            if (strlen(g_clientSettings.debugScript))
                DebugScript::Initialize(g_clientSettings.debugScript);
        }
        int limit = g_pConfig->GetIntValue("fpslimit");
        if (!limit)
        {
            g_pConfig->WriteIntValue("fpslimit", 48, FALSE);
            limit = 48;
        }
        if (limit >= 20 && limit <= 90)
            g_pGame->SetFrameLimiter(limit);
        if (!g_pConfig->DoesExist("multicore"))
            g_pConfig->WriteIntValue("multicore", 1, FALSE);
        if (!g_pConfig->GetIntValue("multicore"))
            SetProcessAffinityMask(GetCurrentProcess(), 1);
        g_renderAudioStream = new CAudioStream;
        g_renderAudioStream->Reset();
        g_pGame->m_bHeadMove = g_pConfig->GetIntValue("disableheadmove") == 0;
        g_clientDeviceInitialized = 1;
    }
    else if (!g_clientNetworkInitialized && g_clientSettings.online)
    {
        g_pNetGame = new CNetGame(g_clientSettings.host, atol(g_clientSettings.port), g_clientSettings.nickname, g_clientSettings.password);
        g_clientNetworkInitialized = 1;
    }
}

// 0x000c4f70
void ClientProcessFrame()
{
    ClientInitializeDeviceAndGui();
    DWORD fogEnabled = TRUE;
    if (g_hookDisableFog)
        fogEnabled = FALSE;
    if (g_gameD3DDevice)
    {
        g_gameD3DDevice->SetRenderState(D3DRS_FOGENABLE, fogEnabled);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    }
    if (g_pNetGame)
        ((CNetGame*)g_pNetGame)->Process();
    if (g_renderAudioStream)
        g_renderAudioStream->ControlGameRadio();
    if (g_pGame)
        g_pGame->m_pAudio->Process();
}

// 0x000c4ff0
void ClientGameLoop()
{
    __asm pushad
    ClientProcessFrame();
    __asm popad

    if (!g_clientSkipGameFrame)
    {
        __asm mov edx, 0x53e230
        __asm call edx
    }
    if (g_clientSkipGameFrame)
        g_clientSkipGameFrame = 0;

    __asm pushad
    if (g_pGame && !g_pGame->IsMenuVisible() && g_pNetGame)
    {
        CTextDrawPool* pool = ((CNetGame*)g_pNetGame)->pools->textDraws;
        if (pool)
            pool->Draw();
    }
    if (g_clientQuitRequested)
    {
        if (GetTickCount() - g_clientQuitStarted > 1000)
        {
            if (g_pNetGame)
            {
                delete (CNetGame*)g_pNetGame;
                g_pNetGame = 0;
            }
            ExitProcess(0);
        }
        __asm popad
        return;
    }
    if (g_pGame)
        g_pGame->ProcessInputEnabling();
    if (g_clientIntegrityFailures > 10)
        g_clientIntegrityFailed = 1;
    __asm popad
}

// 0x000c3e80
void ClientRequestQuit()
{
    if (g_pNetGame && *(DWORD*)((BYTE*)g_pNetGame + 0x3cd) == 5)
        (*(RakClientInterface**)g_pNetGame)->Disconnect(500, 0);
    g_clientQuitRequested = 1;
    g_clientQuitStarted = GetTickCount();
}

// 0x000c5290
int FontGetHeight()
{
    int height;
    if ((*(int*)0x00c17044) < 1024)
        height = 14;
    else if ((*(int*)0x00c17044) < 1400)
        height = 16;
    else if ((*(int*)0x00c17044) < 1600)
        height = 18;
    else
        height = 20;
    return height + g_pConfig->GetIntValue("fontsize") * 2;
}

// 0x000c52e0
int FontGetDeathWindowHeight()
{
    int base = 14;
    if ((*(int*)0x00c17044) < 1024)
        base = 12;
    int adjusted = (int)((DWORD)base + (DWORD)g_pConfig->GetIntValue("fontsize") * 2);
    return adjusted < base ? base : adjusted;
}

// 0x000c5340
int FontGetWeight()
{
    int weight = g_pConfig->GetIntValue("fontweight");
    if (weight == 0)
        return 700;
    return weight == 1 ? 400 : 700;
}

// 0x000c5370
const char* FontGetFace()
{
    static char szDefaultFace[] = "Arial";
    if (g_pConfig && g_pConfig->GetStringValue("fontface"))
        return g_pConfig->GetStringValue("fontface");
    return szDefaultFace;
}

// R5 address to verify
int FontGetDialogHeight()
{
    return g_pConfig->GetIntValue("fontsize") * 2 + 20;
}
