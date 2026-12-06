#include "anticheat.h"
#include "game/hooks.h"
#include "game/modelfile.h"
#include "game/patches.h"
#include "game/util.h"
#include "main.h"

#include <Alloc.h>
#include <LzmaEnc.h>

#include <stdlib.h>
#include <string.h>

// 0x000c3970
int __stdcall ModelLzmaEncode(BYTE* destination, DWORD* destinationLength, const BYTE* source, DWORD sourceLength, BYTE* properties, DWORD* propertySize, int level,
                              DWORD dictionary, int lc, int lp, int pb, int fastBytes, int threads)
{
    CLzmaEncProps options;
    LzmaEncProps_Init(&options);
    options.level = level;
    options.dictSize = dictionary;
    options.lc = lc;
    options.lp = lp;
    options.pb = pb;
    options.fb = fastBytes;
    options.numThreads = threads;
    return LzmaEncode(destination, (SizeT*)destinationLength, source, sourceLength, &options, properties, (SizeT*)propertySize, 0, 0, &g_Alloc, &g_Alloc);
}

// 0x000c3ae0
__declspec(naked) void GameHookGetPreviewPedBuffer()
{
    // clang-format off
    __asm {
        mov eax,offset g_gamePreviewPed
        ret
    }
    // clang-format on
}

// 0x000c3d30
void GameSetupD3DFog(DWORD enabled)
{
    if (g_hookDisableFog)
        enabled = 0;
    if (g_gameD3DDevice)
    {
        g_gameD3DDevice->SetRenderState(D3DRS_FOGENABLE, enabled);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGTABLEMODE, D3DFOG_NONE);
        g_gameD3DDevice->SetRenderState(D3DRS_FOGVERTEXMODE, D3DFOG_LINEAR);
    }
}

// 0x000c3d80
__declspec(naked) void ClientRenderStateHook()
{
    // clang-format off
    __asm {
        mov eax,[esp]
        mov g_clientRenderCaller,eax
        mov eax,[esp+4]
        mov g_clientRenderState,eax
        mov eax,[esp+8]
        mov g_clientRenderValue,eax
        cmp g_clientRenderState,14
        jne forward
        cmp g_clientRenderValue,0
        je fog_off
        push 1
        call GameSetupD3DFog
        add esp,4
        mov g_hookFogEnabled,1
        jmp clear_fog
    fog_off:
        push 0
        call GameSetupD3DFog
        add esp,4
        mov g_hookFogEnabled,0
    clear_fog:
        mov byte ptr [esp+8],0
    forward:
        mov eax,g_clientPreviousRenderState
        jmp eax
    }
    // clang-format on
}

// 0x000c3df0
void ClientInstallRenderStateHook()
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

// Native clock initialization, QPC delta and multimedia fallback; preserve ST0.
// 0x000c4420
__declspec(naked) double __cdecl ClientGetFrameElapsed()
{
    // clang-format off
    __asm {
        mov eax, dword ptr [g_clientTimerFrequencyAttempted]
        sub esp, 8
        test eax, eax
        jne timer_c5b42
        lea eax, [esp]
        push eax
        mov dword ptr [g_clientTimerFrequencyAttempted], 1
        call dword ptr [QueryPerformanceFrequency]
        test eax, eax
        mov dword ptr [g_clientTimerUsePerformanceCounter], eax
        je timer_c5baf
        mov ecx, dword ptr [esp]
        mov edx, dword ptr [esp + 4]
        mov dword ptr [g_clientTimerFrequency], ecx
        mov dword ptr [g_clientTimerFrequency+4], edx
        jmp timer_c5b47
    timer_c5b42:
        mov eax, dword ptr [g_clientTimerUsePerformanceCounter]
    timer_c5b47:
        test eax, eax
        je timer_c5baf
        push esi
        push edi
        lea eax, [esp + 8]
        push eax
        call dword ptr [QueryPerformanceCounter]
        mov al, byte ptr [g_clientTimerFlags]
        mov ecx, dword ptr [esp + 8]
        test al, 1
        mov eax, dword ptr [esp + 0ch]
        jne timer_c5b76
        or dword ptr [g_clientTimerFlags], 1
        mov esi, ecx
        mov edx, eax
        jmp timer_c5b82
    timer_c5b76:
        mov edx, dword ptr [g_clientTimerPreviousCounter+4]
        mov esi, dword ptr [g_clientTimerPreviousCounter]
    timer_c5b82:
        mov edi, ecx
        sub edi, esi
        mov esi, eax
        sbb esi, edx
        mov dword ptr [esp + 8], edi
        mov dword ptr [esp + 0ch], esi
        fild qword ptr [esp + 8]
        fild qword ptr [g_clientTimerFrequency]
        pop edi
        mov dword ptr [g_clientTimerPreviousCounter], ecx
        mov dword ptr [g_clientTimerPreviousCounter+4], eax
        fdivp st(1),st(0)
        pop esi
        add esp, 8
        ret
    timer_c5baf:
        call dword ptr [timeGetTime]
        test eax, eax
        mov dword ptr [esp], eax
        fild dword ptr [esp]
        jge timer_c5bc5
        fadd qword ptr [g_clientTimerUnsignedBias]
    timer_c5bc5:
        mov cl, byte ptr [g_clientTimerFlags]
        fmul qword ptr [g_clientTimerMillisecondScale]
        mov eax, 2
        test cl, al
        jne timer_c5bfa
        mov ecx, dword ptr [g_clientTimerFlags]
        fld st(0)
        fld st(1)
        or ecx, eax
        fsubrp st(1),st(0)
        mov dword ptr [g_clientTimerFlags], ecx
        fxch st(1)
        fstp qword ptr [g_clientTimerPreviousSeconds]
        add esp, 8
        ret
    timer_c5bfa:
        fld qword ptr [g_clientTimerPreviousSeconds]
        fld st(1)
        fsubrp st(1),st(0)
        fxch st(1)
        fstp qword ptr [g_clientTimerPreviousSeconds]
        add esp, 8
        ret
    }
    // clang-format on
}

// 0x000c4530
DWORD __stdcall GameIntegrityMismatch(DWORD code, DWORD a, DWORD b, DWORD c, DWORD d, DWORD e, DWORD f)
{
    if (g_pNetGame && g_pGame)
    {
        UnFuck((void*)0x541df5, 5);
        memset((void*)0x541df5, 0x90, 5);
        GameDisableMouseCalls();
        GameClearMouseDelta();
        GameUpdateMouse();
        UnFuck((void*)0x6194a0, 1);
        *(BYTE*)0x6194a0 = 0xc3;
        ++g_clientIntegrityFailures;
    }
    return 69;
}

// 0x000c46b0
DWORD __cdecl ClientIntegrityFrame(BYTE check)
{
    if (g_clientIntegrityFrameMarker == 69)
    {
        g_clientIntegrityFrameFirst = g_integrityComparisons;
        g_clientIntegrityFramePrevious = g_integrityComparisons;
        g_clientIntegrityFrameMarker = 70;
        return ++g_clientIntegrityFrameCounter;
    }
    if (check)
    {
        if (g_integrityComparisons <= g_clientIntegrityFrameFirst && GameIntegrityMismatch(0x3b, 1, 6, 12, 17, 2, 50) != 69)
            exit(0);
        if (g_clientIntegrityFramePrevious >= g_integrityComparisons && GameIntegrityMismatch(0x3c, 1, 6, 12, 17, 2, 50) != 69)
            exit(0);
        g_clientIntegrityFramePrevious = g_integrityComparisons;
    }
    if (g_clientIntegrityFailures > 5 && GameIntegrityMismatch(0x41, 1, 6, 12, 17, 2, 50) != 69)
        exit(0);
    return ++g_clientIntegrityFrameCounter;
}
