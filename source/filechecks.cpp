#include "filechecks.h"

#include "main.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// 0x00102354
DWORD g_archiveTrackedNameDigests[3][5] = {{0x11c714fd, 0x0a46694e, 0x7aec2920, 0x2100e2e4, 0x94f7372e},
                                           {0x0b85a2ad, 0x344bdae1, 0xa19471d5, 0x7d49d3e9, 0x7dde6cbe},
                                           {0x7c425b89, 0xf67763c0, 0xa2e49f0e, 0x93ebf8d2, 0x0e842901}};

// 0x00063b40
ArchiveNameSha1::ArchiveNameSha1()
{
    Reset();
}

// 0x00063ad0
ArchiveNameSha1::~ArchiveNameSha1() {}

// 0x00063ae0
void ArchiveNameSha1::Reset()
{
    lengthLow = 0;
    lengthHigh = 0;
    blockIndex = 0;
    state[0] = 0x67452301;
    state[1] = 0xefcdab89;
    state[2] = 0x98badcfe;
    state[3] = 0x10325476;
    state[4] = 0xc3d2e1f0;
    computed = false;
    corrupted = false;
}

// 0x00063b70
void ArchiveNameSha1::ProcessBlock()
{
    DWORD words[80];
    int i = 0;
    const BYTE* input = block + 1;
    for (; i < 16; ++i, input += 4)
    {
        words[i] = ((DWORD)input[-1] << 24) |
                   ((DWORD)input[0] << 16) |
                   ((DWORD)input[1] << 8) |
                   input[2];
    }
    for (int j = 16; j < 80; j++)
    {
        DWORD value = words[j - 16] ^ words[j - 3] ^ words[j - 14] ^ words[j - 8];
        words[j] = (value >> 31) | (value << 1);
    }
    DWORD a = state[0], b = state[1], c = state[2], d = state[3], e = state[4];
    for (int round = 0; round < 20; ++round)
    {
        DWORD next = ((a << 5) | (a >> 27)) + ((b & c) | (~b & d)) + e + words[round] + 0x5a827999;
        e = d;
        d = c;
        c = (b << 30) | (b >> 2);
        b = a;
        a = next;
    }
    for (int round = 20; round < 40; ++round)
    {
        DWORD next = ((a << 5) | (a >> 27)) + (b ^ c ^ d) + e + words[round] + 0x6ed9eba1;
        e = d;
        d = c;
        c = (b << 30) | (b >> 2);
        b = a;
        a = next;
    }
    for (int round = 40; round < 60; ++round)
    {
        DWORD next = ((a << 5) | (a >> 27)) + ((b & c) | (b & d) | (c & d)) + e + words[round] + 0x8f1bbcdc;
        e = d;
        d = c;
        c = (b << 30) | (b >> 2);
        b = a;
        a = next;
    }
    for (int round = 60; round < 80; ++round)
    {
        DWORD next = ((a << 5) | (a >> 27)) + (b ^ c ^ d) + e + words[round] + 0xca62c1d6;
        e = d;
        d = c;
        c = (b << 30) | (b >> 2);
        b = a;
        a = next;
    }
    state[0] += a;
    state[1] += b;
    state[2] += c;
    state[3] += d;
    state[4] += e;
    blockIndex = 0;
}

// 0x000642b0
void ArchiveNameSha1::Input(const BYTE* data, DWORD length)
{
    if (!length)
        return;
    if (computed || corrupted)
    {
        corrupted = true;
        return;
    }
    do
    {
        --length;
        if (corrupted)
            return;
        block[blockIndex++] = *data;
        lengthLow += 8;
        if (!lengthLow)
        {
            ++lengthHigh;
            if (!lengthHigh)
                corrupted = true;
        }
        if (blockIndex == 64)
            ProcessBlock();
        ++data;
    }
    while (length);
}

// 0x000641a0
void ArchiveNameSha1::Pad()
{
    if ((int)blockIndex > 55)
    {
        block[blockIndex++] = 0x80;
        const int blockSize = 64;
        while ((int)blockIndex < blockSize)
            block[blockIndex++] = 0;
        ProcessBlock();
        while ((int)blockIndex < 56)
            block[blockIndex++] = 0;
    }
    else
    {
        block[blockIndex++] = 0x80;
        while ((int)blockIndex < 56)
            block[blockIndex++] = 0;
    }
    block[56] = ((const BYTE*)&lengthHigh)[3];
    block[57] = ((const BYTE*)&lengthHigh)[2];
    block[58] = ((const BYTE*)&lengthHigh)[1];
    block[59] = ((const BYTE*)&lengthHigh)[0];
    block[60] = ((const BYTE*)&lengthLow)[3];
    block[61] = ((const BYTE*)&lengthLow)[2];
    block[62] = ((const BYTE*)&lengthLow)[1];
    block[63] = ((const BYTE*)&lengthLow)[0];
    ProcessBlock();
}

// 0x00064260
bool ArchiveNameSha1::Result(DWORD* digest)
{
    if (corrupted)
        return false;
    if (!computed)
    {
        Pad();
        computed = true;
    }
    for (int i = 0; i < 5; i++)
        digest[i] = state[i];
    return true;
}

// 0x00064320
void ArchiveNameSha1::Input(const char* data, DWORD length)
{
    Input((const BYTE*)data, length);
}

// R5 address to verify
__declspec(noinline) void ArchiveNameSha1::Input(BYTE value)
{
    Input(&value, 1);
}

// R5 address to verify
__declspec(noinline) void ArchiveNameSha1::Input(char value)
{
    Input((const BYTE*)&value, 1);
}

// R5 address to verify
ArchiveNameSha1& ArchiveNameSha1::operator<<(const char* text)
{
    while (*text)
    {
        Input(*text);
        ++text;
    }
    return *this;
}

// R5 address to verify
ArchiveNameSha1& ArchiveNameSha1::operator<<(const BYTE* text)
{
    while (*text)
    {
        Input(*text);
        ++text;
    }
    return *this;
}

// R5 address to verify
ArchiveNameSha1& ArchiveNameSha1::operator<<(char value)
{
    Input((const BYTE*)&value, 1);
    return *this;
}

// R5 address to verify
ArchiveNameSha1& ArchiveNameSha1::operator<<(BYTE value)
{
    Input(&value, 1);
    return *this;
}

// 0x00063b20
DWORD ArchiveNameSha1::CircularShift(int bits, DWORD word)
{
    // VC7 x86 masks each shift count to five bits.
    return (word >> (32 - bits)) | (word << bits);
}
