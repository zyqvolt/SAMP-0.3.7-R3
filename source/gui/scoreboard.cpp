#include "gui/scoreboard.h"

#include "game/game.h"
#include "game/util.h"
#include "gui/gui.h"
#include "main.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "render/fontrender.h"

#include <BitStream.h>
#include <RakClientInterface.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern "C" __int64 __cdecl _ftol2();
// R5 address to verify
int g_scoreboardNotificationRpc = 23;
// 0x000ea6ac
const char g_scoreboardSignedFormat[] = "%d";
// 0x000e9344
const char g_scoreboardUnsignedFormat[] = "%u";
// 0x000ea6b0
const char g_scoreboardPingTitle[] = "ping";
// 0x000ea6b8
const char g_scoreboardScoreTitle[] = "score";
// 0x000ea6c0
const char g_scoreboardNameTitle[] = "name";
// R5 address to verify
const char g_scoreboardIdTitle[] = "id";
// R5 address to verify
const float g_scoreboardIdRight = 56.0f;
// 0x000ea6d0
const char g_scoreboardCountProbe[] = "Players: 10000";
// 0x000ea6e0
const char g_scoreboardCountFormat[] = "Players: %d";
// 0x000ea16c
const float g_scoreboardHeaderInset = 5.0f;

// R5 address to verify
void ScoreboardSwapRows(ScoreboardRow* first, ScoreboardRow* second)
{
    ScoreboardRow temporary;
    memcpy(&temporary, first, 45);
    memcpy(first, second, 45);
    memcpy(second, &temporary, 45);
}

// 0x0006eab0
void CScoreboard::ResetDialogControls(CDXUTDialog* parent)
{
    dialog = parent;
    if (!parent)
        return;
    parent->SetSize((int)width, (int)height);
    list = new CDXUTListBoxDL(dialog);
    dialog->AddControl(list);
    list->SetLocation(0, (int)headerHeight);
    list->SetSize((int)width, (int)(height - headerHeight));
    list->OnInit();
    list->GetElement(0)->TextureColor.Init(0xc8ffffff, 0xc8808080, 0);
    list->columnCount = 3;
    list->columnWidths[0] = (int)(idWidthRatio * width);
    list->columnWidths[2] = (int)(scoreWidthRatio * width);
    list->columnWidths[1] = (int)(nameWidthRatio * width);
    list->SetEnabled(false);
    list->SetVisible(false);
    Recalc();
}

// 0x0006ec10
void CScoreboard::SendNotification()
{
    if (!enabled || !dialog)
        return;
    CDXUTListBoxDL* selectedList = list;
    DXUTListBoxItemDL* item = selectedList->GetItem(selectedList->GetSelectedIndex(-1));
    if (item)
    {
        WORD player = (WORD)atoi(item->text);
        RakNet::BitStream stream;
        stream.Write(player);
        stream.Write((BYTE)0);
        (*(RakClientInterface**)g_pNetGame)->RPC(&g_scoreboardNotificationRpc, &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
    }
    Close(true);
}

// 0x0006ed30
void CScoreboard::UpdateList()
{
    if (!g_pNetGame)
        return;
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    if (!players || !enabled || !dialog)
        return;
    int selected = list->GetSelectedIndex(-1);
    CDXUTScrollBar* scroll = &list->scrollBar;
    int position = list->scrollBar.GetTrackPos();
    list->RemoveAllItems();
    players = ((CNetGame*)g_pNetGame)->pools->players;
    int count = players->GetCount(FALSE) + 1;
    DWORD localId = players->localId;
    ScoreboardRow* rows = (ScoreboardRow*)calloc(count, sizeof(ScoreboardRow));
    // Native has no allocation failure branch and copies names without a bound.
    const char* name = players->localName.c_str();
    char* out = rows[0].name;
    do
    {
        *out++ = *name;
    }
    while (*name++);
    rows[0].color = players->local->GetColorAsARGB();
    rows[0].score = players->GetLocalScore();
    rows[0].ping = players->GetLocalPing();
    rows[0].id = players->localId;
    ScoreboardRow* row = rows + 1;
    for (int id = 0; id < 1004; id++)
    {
        if (players->connected[id] != 1 || (DWORD)id == localId || players->GetPlayerInfoFlag((WORD)id))
            continue;
        row->ping = players->GetPing((WORD)id);
        name = players->GetName((WORD)id);
        out = row->name;
        do
        {
            *out++ = *name;
        }
        while (*name++);
        row->score = players->GetScore((WORD)id);
        row->color = players->GetPlayer((WORD)id)->GetColorAsARGB();
        row->id = id;
        row++;
    }
    if (sortMode == 1)
    {
        for (int last = count - 1; last > 0; last--)
            for (int i = 1; i <= last; i++)
                if (strcmp(rows[i].name, rows[i - 1].name) < 0)
                    ScoreboardSwapRows(rows + i - 1, rows + i);
    }
    else if (sortMode == 2)
    {
        for (int last = count - 1; last > 0; last--)
            for (int i = 1; i <= last; i++)
                if (rows[i].score > rows[i - 1].score)
                    ScoreboardSwapRows(rows + i - 1, rows + i);
    }
    char text[256];
    for (int i = 0; i < count; i++)
    {
        row = rows + i;
        sprintf(text, g_scoreboardUnsignedFormat, row->id);
        list->AddItem(text, (void*)row->id, row->color);
        if (list->GetItem(i) && *row->name)
        {
            list->SetSubItemText(i, 0, row->name);
            sprintf(text, g_scoreboardSignedFormat, row->score);
            list->SetSubItemText(i, 1, text);
            sprintf(text, g_scoreboardUnsignedFormat, row->ping);
            list->SetSubItemText(i, 2, text);
        }
    }
    list->SelectItem(selected >= 0 ? selected : -1);
    free(rows);
    scroll->SetTrackPos(position);
}

// 0x0006f0b0
void CScoreboard::Draw()
{
    if (!enabled)
        return;
    if (g_pNetGame)
    {
        CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 4);
        int count = players->GetCount(FALSE) + 1;
        if (count != playerCount)
        {
            playerCount = count;
            UpdateList();
        }
        ((CNetGame*)g_pNetGame)->UpdatePlayersInfo();
    }
    if (dialog)
    {
        // GTA SA virtual addresses: screen width 0x00c17044, height 0x00c17048.
        int screenWidth = *(int*)0xc17044;
        if (screenWidth > 0)
        {
            int screenHeight = *(int*)0xc17048;
            if (screenHeight > 0)
                dialog->SetLocation(screenWidth / 2 - (int)width / 2, screenHeight / 2 - (int)height / 2);
        }
        dialog->OnRender(10.0f);
    }
    int count = 0;
    if (g_pNetGame)
    {
        CPlayerPool* players = *(CPlayerPool**)(*(BYTE**)((BYTE*)g_pNetGame + 0x3de) + 4);
        if (players)
            count = players->GetCount(FALSE) + 1;
    }
    char counter[64];
    sprintf(counter, g_scoreboardCountFormat, count);
    RECT host = {(int)(x + g_scoreboardHeaderInset), (int)(y + g_scoreboardHeaderInset),
                 (int)(x + width), (int)(headerHeight + y)};
    // Native reaches this dereference even after the nullable earlier net gates.
    g_deviceFonts->DrawLittleText(0, ((CNetGame*)g_pNetGame)->hostName, host, 0x120, 0xffbebebe, TRUE);

    FontSize size = g_deviceFonts->GetLittleTextScreenSize(g_scoreboardCountProbe, 0);
    RECT players = {(int)(width - size.cx + x), host.top, (int)(x + width), host.bottom};
    g_deviceFonts->DrawLittleText(0, counter, players, 0x120, 0xffbebebe, TRUE);

    RECT column;
    column.left = (int)(scale * g_objectRotationFactor + x);
    column.right = (int)(scale * g_scoreboardIdRight + x);
    int header = (int)headerHeight;
    int lineTop = header - g_deviceFonts->m_nLittleFontHeight - 3;
    column.top = (int)(lineTop + y);
    column.bottom = (int)(header + y);
    g_deviceFonts->DrawLittleText(0, g_scoreboardIdTitle, column, 0x120, 0xff95b0d0, TRUE);

    int advance = (int)(idWidthRatio * width);
    column.left += advance;
    column.right += advance;
    g_deviceFonts->DrawLittleText(0, g_scoreboardNameTitle, column, 0x120, 0xff95b0d0, TRUE);
    advance = (int)(nameWidthRatio * width);
    column.left += advance;
    column.right += advance;
    g_deviceFonts->DrawLittleText(0, g_scoreboardScoreTitle, column, 0x120, 0xff95b0d0, TRUE);
    advance = (int)(scoreWidthRatio * width);
    column.left += advance;
    column.right += advance;
    g_deviceFonts->DrawLittleText(0, g_scoreboardPingTitle, column, 0x120, 0xff95b0d0, TRUE);
}

// 0x0006ea30
CScoreboard::CScoreboard(IDirect3DDevice9* device)
{
    DWORD* state = (DWORD*)nativeState;
    state[12] = (DWORD)device;
    state[13] = 0;
    state[14] = 0;
    state[15] = 0;
    state[16] = 0;
    state[1] = 0;
    if (!g_pGame || (*(int*)0x00c17044) <= 800)
    {
        state[5] = 0x44200000;
        state[6] = 0x43f00000;
    }
    else
    {
        state[5] = 0x44480000;
        state[6] = 0x44160000;
    }
    state[7] = 0x42700000;
    state[8] = 0;
    state[9] = 0x3dae147b;
    state[10] = 0x3e880000;
    state[11] = 0x3ee00000;
    Recalc();
    state[0] = 0;
}

// 0x0006e930
void CScoreboard::Recalc()
{
    RECT rect;
    GetClientRect((*(HWND*)0x00c97c1c), &rect);
    *(float*)(nativeState + 0x10) = 1.0f;
    *(float*)(nativeState + 8) = (float)rect.right * 0.5f - *(float*)(nativeState + 0x14) * 0.5f;
    *(float*)(nativeState + 12) = (float)rect.bottom * 0.5f - *(float*)(nativeState + 0x18) * 0.5f;
}

// 0x0006e990
void CScoreboard::GetRect(RECT* rect)
{
    int left = (int)*(float*)(nativeState + 8);
    rect->left = left;
    rect->right = left + (int)*(float*)(nativeState + 0x14);
    int top = (int)*(float*)(nativeState + 12);
    rect->top = top;
    rect->bottom = top + (int)*(float*)(nativeState + 0x18);
}

// 0x0006e9e0
void CScoreboard::Close(bool restoreCursor)
{
    if (*(DWORD*)nativeState && *(CDXUTDialog**)(nativeState + 0x34))
    {
        (*(CDXUTDialog**)(nativeState + 0x34))->SetVisible(false);
        (*(CDXUTListBox**)(nativeState + 0x38))->SetEnabled(false);
        (*(CDXUTListBox**)(nativeState + 0x38))->SetVisible(false);
        if (restoreCursor)
            g_pGame->SetCursorMode(0, FALSE);
        *(DWORD*)nativeState = 0;
    }
}

// 0x0006f3d0
void CScoreboard::Enable()
{
    if (!*(DWORD*)nativeState && *(CDXUTDialog**)(nativeState + 0x34))
    {
        (*(CDXUTDialog**)(nativeState + 0x34))->SetVisible(true);
        (*(CDXUTListBox**)(nativeState + 0x38))->SetEnabled(true);
        (*(CDXUTListBox**)(nativeState + 0x38))->UpdateRects();
        (*(CDXUTListBox**)(nativeState + 0x38))->SetVisible(true);
        UpdateList();
        g_pGame->SetCursorMode(3, FALSE);
        *(DWORD*)nativeState = 1;
    }
}
