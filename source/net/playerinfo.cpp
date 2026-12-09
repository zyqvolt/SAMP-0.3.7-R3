#include "net/playerinfo.h"

#include "net/remoteplayer.h"

#include <string.h>
// R5 address to verify
int CPlayerInfo::GetScore()
{
    return score;
}

// R5 address to verify
DWORD CPlayerInfo::GetPing()
{
    return ping;
}

// R3 0x10002e40: a second, unreferenced npc getter (R5 has GetNameLength in this slot)
DWORD CPlayerInfo::IsNpc()
{
    return npc;
}

// R5 address to verify
const char* CPlayerInfo::GetName()
{
    return name.c_str();
}

// R5 address to verify
void CPlayerInfo::SetName(const char* text)
{
    name.assign(text, strlen(text));
}

// R5 address to verify
DWORD CPlayerInfo::GetNpcFlag()
{
    return npc;
}

// R5 address to verify
void CPlayerInfo::SetScore(int value)
{
    score = value;
}

// R5 address to verify
void CPlayerInfo::SetPing(DWORD value)
{
    ping = value;
}
