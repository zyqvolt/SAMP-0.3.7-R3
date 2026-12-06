#include "config.h"
#include "d3dhook/IDirect3DDevice9Hook.h"
#include "game/custommodels.h"
#include "game/util.h"
#include "main.h"

#include <Alloc.h>
#include <LzmaDec.h>
#include <LzmaEnc.h>

#include <stdio.h>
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
