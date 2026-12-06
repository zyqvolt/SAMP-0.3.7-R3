#include "net/netrpc.h"

#include "events.h"
#include "game/custommodels.h"
#include "game/game.h"
#include "game/patches.h"
#include "game/playerped.h"
#include "game/vehicle.h"
#include "gui/chatwindow.h"
#include "gui/gui.h"
#include "gui/objectedit.h"
#include "gui/objectselection.h"
#include "gui/scoreboard.h"
#include "gui/svrnetstats.h"
#include "main.h"
#include "net/actorpool.h"
#include "net/localplayer.h"
#include "net/netgame.h"
#include "net/pickuppool.h"
#include "net/playerinfo.h"
#include "net/playerpool.h"
#include "net/remoteplayer.h"
#include "net/vehiclepool.h"

#include <BitStream.h>
#include <GetTime.h>
#include <RakClientInterface.h>
#include <StringCompressor.h>

#include <string.h>
// 0x000fe0b4
DWORD g_rpcInitValue13C0B4 = 2;
// 0x000e6060
const char g_rpcConnectedFormat[] = "Connected to {B9C9BF}%.64s";
// 0x000e607c
const char g_rpcCouldNotSpawnPlayer[] = "Warning: Couldn't spawn player(%u)";
// 0x000e6038
const char g_rpcRejectedVersion[] = "CONNECTION REJECTED: Incorrect Version.";
// 0x000e600c
const char g_rpcRejectedNickname[] = "CONNECTION REJECTED: Unacceptable NickName";
// 0x000e5fd4
const char g_rpcNicknameLength[] = "Please choose another nick between and 3-20 characters";
// 0x000e5fb4
const char g_rpcNicknameCharacters[] = "Please use only a-z, A-Z, 0-9";
// 0x000e5f80
const char g_rpcNicknameQuit[] = "Use /quit to exit or press ESC and select Quit Game";
// 0x000e5f58
const char g_rpcRejectedMod[] = "CONNECTION REJECTED: Bad mod version.";
// 0x000e5f20
const char g_rpcRejectedSlot[] = "CONNECTION REJECTED: Unable to allocate a player slot.";
// 0x000e5f1c
const int g_rpcScrSetIngameTimer = 60;
// 0x000e5f18
const int g_rpcScrWorldPlayerAdd = 32;
// 0x000e5f14
const int g_rpcScrWorldPlayerDeath = 166;
// 0x000e5f10
const int g_rpcScrWorldPlayerRemove = 163;
// 0x000e5f0c
const int g_rpcScrWorldVehicleAdd = 164;
// 0x000e5f08
const int g_rpcScrWorldVehicleRemove = 165;
// 0x000e5f04
const int g_rpcScrSetVehicleParamsEx = 24;
// 0x000e58f8
const int g_rpcDamageVehicle = 106;
// 0x000e5f00
const int g_rpcScrSetPlayerSkillLevel = 34;
// 0x000e5efc
const int g_rpcScrCreate3DTextLabel = 36;
// 0x000e5ef8
const int g_rpcScrDestroy3DTextLabel = 58;
// 0x000e5ef4
const int g_rpcScrChatBubble = 59;
// 0x000e5ef0
const int g_rpcScrShowDialog = 61;
// 0x000e5eec
const int g_rpcScrServerJoin = 137;
// 0x000e5ee8
const int g_rpcScrServerQuit = 138;
// 0x000e5ee4
const int g_rpcScrInitGame = 139;
// 0x000e5ee0
const int g_rpcScrSetCheckpoint = 107;
// 0x000e5edc
const int g_rpcScrDisableCheckpoint = 37;
// 0x000e5ed8
const int g_rpcScrSetRaceCheckpoint = 38;
// 0x000e5ed4
const int g_rpcScrDisableRaceCheckpoint = 39;
// 0x000e5ed0
const int g_rpcSrvNetStats = 102;
// 0x000e5ecc
const int g_rpcScrGamemodeRestart = 40;
// 0x000e5ec8
const int g_rpcConnectionRejected = 130;
// 0x000e5ec4
const int g_rpcScrClientMessage = 93;
// 0x000e5ec0
const int g_rpcScrSetWorldTime = 94;
// 0x000e5ebc
const int g_rpcScrCreatePickup = 95;
// 0x000e5eb8
const int g_rpcScrDestroyPickup = 63;
// 0x000e5eb4
const int g_rpcScrDestroyWeaponPickup = 151;
// 0x000e5eb0
const int g_rpcScrSetWeather = 152;
// 0x000e5eac
const int g_rpcScrSetPlayerTime = 29;
// 0x000e5ea8
const int g_rpcScrToggleClock = 30;
// 0x000e5e98
const int g_rpcScrCancelEdit = 28;
// 0x000e5e94
const int g_rpcScrUpdateCameraTarget = 170;
// 0x000e5e90
const int g_rpcClientCheck = 103;
// 0x000e5e8c
const int g_rpcScrCreateActor = 171;
// 0x000e5e88
const int g_rpcScrDestroyActor = 172;

// Not registered with any RPC id in R5 (unreferenced).
// 0x00011eb0
void ScrAddCustomModel(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE record[94];
    memset(record, 0, sizeof(record));
    DWORD index = 0, count = 0;
    if (!g_customModels)
    {
        g_customModels = new CCustomModels();
        g_customModels->Initialize();
    }
    if (g_customModels)
    {
        stream.ReadBits((BYTE*)&index, 32, true);
        stream.ReadBits((BYTE*)&count, 32, true);
        stream.ReadBits(record + 0x7, 8, true);
        stream.ReadBits(record + 0x8, 32, true);
        stream.ReadBits(record + 0xc, 32, true);
        stream.ReadBits(record + 0x10, 32, true);
        stream.ReadBits(record + 0x46, 32, true);
        stream.ReadBits(record + 0x4a, 32, true);
        stream.ReadBits(record + 0x4e, 32, true);
        stream.ReadBits(record + 0x52, 32, true);
        stream.ReadBits(record + 0x56, 8, true);
        stream.ReadBits(record + 0x57, 8, true);
        g_customModels->AddRecord(index, record);
        g_customModels->SetExpectedRecordCount(count);
    }
}

// 0x000120b0
void ScrCustomModelDownload(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    char url[257];
    memset(url, 0, sizeof(url));
    BYTE status, type, urlLength, stage;
    DWORD hash, unpackedLength;
    int length;
    BYTE chunk[4096];
    status = 0;
    stage = 0;
    length = 0;
    unpackedLength = 0;
    urlLength = 0;
    type = 0;
    hash = 0;
    stream.ReadBits(&status, 8, true);
    if (status == 0)
    {
        g_customModels->ResumeReadyWorker();
        g_customModels->AbortDownload(0, 6001, 0);
    }
    else if (status == 2)
        g_customModels->FinishDownload(0);
    else if (status == 6)
    {
        stream.ReadBits(&type, 8, true);
        stream.ReadBits((BYTE*)&hash, 32, true);
        stream.ReadBits(&urlLength, 8, true);
        stream.Read(url, (int)urlLength);
        g_customModels->ResumeReadyWorker();
        g_customModels->BeginUrlDownload(type, hash, url);
    }
    else if (status == 5)
    {
        stream.ReadBits(&type, 8, true);
        stream.ReadBits((BYTE*)&hash, 32, true);
        g_customModels->ResumeReadyWorker();
        g_customModels->BeginDirectDownload(type, hash);
    }
    else if (status == 1)
    {
        stream.ReadBits(&stage, 8, true);
        stream.ReadBits((BYTE*)&unpackedLength, 32, true);
        stream.ReadBits((BYTE*)&length, 32, true);
        if (length < 0 || length > 4096)
            return;
        stream.Read((char*)chunk, length);
        g_customModels->ProcessCompressedChunk(stage, unpackedLength, chunk, (DWORD)length);
    }
}


// 0x00010660
void ScrInitGame(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    DWORD mode = 0;
    WORD player;
    bool stunt, holdTime;
    BYTE length, models[212];
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->zoneNames);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->useCJWalk);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->allowWeapons);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->limitGlobalChatRadius);
    stream.Read(((CNetGame*)g_pNetGame)->settings->globalChatRadius);
    stream.Read(stunt);
    stream.Read(((CNetGame*)g_pNetGame)->settings->nameTagDrawDistance);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->disableEnterExits);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->nameTagLineOfSight);
    ((CNetGame*)g_pNetGame)->settings->nameTagLineOfSight = 1;
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->manualVehicleControl);
    stream.Read(((CNetGame*)g_pNetGame)->settings->spawnsAvailable);
    stream.Read(player);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->showNameTags);
    stream.Read(((CNetGame*)g_pNetGame)->settings->playerMarkersMode);
    stream.Read(((CNetGame*)g_pNetGame)->settings->worldHour);
    stream.Read(((CNetGame*)g_pNetGame)->settings->weather);
    stream.Read(((CNetGame*)g_pNetGame)->settings->gravity);
    stream.Read(holdTime);
    stream.Read(((CNetGame*)g_pNetGame)->settings->deathDropMoney);
    stream.Read(*(bool*)&((CNetGame*)g_pNetGame)->settings->instantKill);
    stream.Read(g_localOnFootSendRate);
    stream.Read(g_localInCarSendRate);
    stream.Read(g_localAimSendRate);
    stream.Read(g_rpcInitValue13C0B4);
    stream.Read(mode);
    if (mode == 1)
        g_netStatsShotCompMode = 0;
    else if (mode == 2)
        g_netStatsShotCompMode = 1;
    else
        g_netStatsShotCompMode = 2;
    if (mode == 1 || mode == 2)
    {
        GameInstallShotHooks();
        if (g_pGame)
            g_pGame->DisableAutoAiming();
    }
    stream.Read(length);
    if (length)
    {
        memset(((CNetGame*)g_pNetGame)->hostName, 0, 257);
        stream.Read(((CNetGame*)g_pNetGame)->hostName, length);
    }
    ((CNetGame*)g_pNetGame)->hostName[length] = 0;
    stream.Read((char*)models, 212);
    g_pGame->SetRequiredVehicleModels(models);
    stream.Read(((CNetGame*)g_pNetGame)->settings->vehicleDamageFilter);
    players->localId = player;
    g_pGame->EnableStuntBonus(stunt);
    if (holdTime)
        ((CNetGame*)g_pNetGame)->lanMode = 1;
    ((CNetGame*)g_pNetGame)->InitializeGameLogic();
    g_pGame->SetWorldGravity(((CNetGame*)g_pNetGame)->settings->gravity);
    if (((CNetGame*)g_pNetGame)->settings->disableEnterExits)
        g_pGame->DisableEnterExits();
    if (((CNetGame*)g_pNetGame)->settings->vehicleDamageFilter)
        GameInstallVehicleDamageFilter();
    g_pGame->SetWorldWeather(((CNetGame*)g_pNetGame)->settings->weather);
    g_pChat->AddDebugMessage(g_rpcConnectedFormat, ((CNetGame*)g_pNetGame)->hostName);
    ((CNetGame*)g_pNetGame)->gameState = CNetGame::StateConnected;
    players->local->PrepareForClassSelection();
}

// 0x0000e650
void ScrGamemodeRestart(RPCParameters* parameters)
{
    (void)parameters;
    ((CNetGame*)g_pNetGame)->ShutdownForRestart();
}

// 0x00010b00
void ScrWorldPlayerAdd(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    WORD id;
    BYTE style = 4;
    BYTE team = 0;
    int model = 0, customModel = 0;
    CVector position;
    float rotation = 0;
    DWORD color = 0;
    WORD skills[11];
    stream.Read(id);
    stream.Read(team);
    stream.Read(model);
    stream.Read(position.x);
    stream.Read(position.y);
    stream.Read(position.z);
    stream.Read(rotation);
    stream.Read(color);
    stream.Read(style);
    stream.Read((char*)skills, 22);
    if (!pool || id >= 1004 || !pool->connected[id] || !pool->players[id] || !pool->players[id]->remote)
        return;
    CRemotePlayer* remote = pool->players[id]->remote;
    BOOL spawned = remote->Spawn(team, model, customModel, &position, rotation, color, style);
    if (spawned == FALSE)
    {
        if (g_pChat)
            g_pChat->AddDebugMessage(g_rpcCouldNotSpawnPlayer, (unsigned)id);
        return;
    }
    CPed* ped = remote->m_state.ped;
    if (ped)
        for (int i = 0; i != 11; ++i)
            ped->SetWeaponSkill(i, skills[i]);
    if (team != 0xff)
        remote->m_state.team = team;
    if (pool->GetPlayerInfoFlag(id))
    {
        CPed* spawnedPed = remote->m_state.ped;
        if (spawnedPed)
            spawnedPed->SetImmunities(0, 1, 1, 0, 0);
    }
}

// 0x0000e670
void ScrWorldVehicleAdd(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (!pool)
        return;
    VehiclePoolQueueEntry entry;
    BYTE tuning[23];
    memset(&entry, 0, sizeof(entry));
    memset(tuning, 0, sizeof(tuning));
    stream.Read((char*)&entry, 40);
    stream.Read((char*)tuning, 23);
    RakNet::GetTimeNS();
    if (entry.model < 400 || entry.model > 611)
        return;
    pool->Create(&entry);
    CVehicle* vehicle = pool->DoesExist(entry.id) ? pool->m_pObjects[entry.id] : 0;
    if (!vehicle)
        return;
    if (entry.model == 537)
    {
        entry.model = 569;
        ++entry.id;
        pool->Create(&entry);
        ++entry.id;
        pool->Create(&entry);
        ++entry.id;
        pool->Create(&entry);
    }
    else if (entry.model == 538)
    {
        entry.model = 570;
        ++entry.id;
        pool->Create(&entry);
        ++entry.id;
        pool->Create(&entry);
        ++entry.id;
        pool->Create(&entry);
    }
    if (vehicle->GetSubtype() == 1)
    {
        for (int i = 0; i < 14; ++i)
            if (tuning[i])
                vehicle->AddComponent((WORD)(tuning[i] + 999));
        if (tuning[14])
            vehicle->SetPaintjob((BYTE)(tuning[14] - 1));
    }
    int first = *(int*)(tuning + 15), second = *(int*)(tuning + 19);
    if (first != -1 || second != -1)
        vehicle->SetColor(first, second);
    RakNet::GetTimeNS();
}

// 0x00010ee0
void ScrWorldVehicleRemove(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    CVehiclePool* vehicles = ((CNetGame*)g_pNetGame)->pools->vehicles;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    if (!vehicles)
        return;
    WORD id;
    stream.Read(id);
#define VPOOL_GET(pool, vid) ((pool)->DoesExist(vid) ? (pool)->m_pObjects[vid] : 0)
    CVehicle* vehicle = VPOOL_GET(vehicles, id);
    CPlayerPool* players = ((CNetGame*)g_pNetGame)->pools->players;
    if (!vehicle || !players)
        return;
    CLocalPlayer* local = players->local;
    if (g_pGame->GetPlayerPed()->IsInVehicle())
    {
        if (vehicles->Find(g_pGame->GetPlayerPed()->GetVehicle()) == id)
        {
            CMatrix matrix;
            g_pGame->GetPlayerPed()->GetMatrix(&matrix);
            g_pGame->GetPlayerPed()->WarpFromVehicle(matrix.position.x, matrix.position.y, matrix.position.z);
            g_clientSkipGameFrame = 1;
        }
    }
    if (local)
    {
        CEntity* surfing = local->m_state.surfingEntity;
        if (surfing == vehicles->Get(id))
            local->ClearSurfingState();
    }
    for (WORD player = 0; player != 1004; ++player)
    {
        if (player < 1004 && players->connected[player])
        {
            CRemotePlayer* remote = players->players[player] ? players->players[player]->remote : 0;
            if (remote->m_state.ped && remote->m_state.playerState && remote->m_state.vehicle == vehicle)
                remote->OnExitVehicle();
        }
    }
    for (WORD other = 1; other != 2000; ++other)
    {
        if (vehicles->DoesExist(other) && other != id)
        {
            if (VPOOL_GET(vehicles, other)->GetAttachedTrailer() == vehicle)
            {
                VPOOL_GET(vehicles, other)->DetachTrailer();
                VPOOL_GET(vehicles, other)->SetTrailer(0);
            }
        }
    }
    int model = VPOOL_GET(vehicles, id)->GetModelIndex();
    vehicles->Delete(id);
    if (model == 537 || model == 538)
    {
        vehicles->Delete((WORD)(id + 1));
        vehicles->Delete((WORD)(id + 2));
        vehicles->Delete((WORD)(id + 3));
    }
#undef VPOOL_GET
}

// 0x0000f280
void ScmEvent(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD player;
    DWORD eventType, vehicle, param2, param3;
    stream.Read(player);
    stream.Read(eventType);
    stream.Read(vehicle);
    stream.Read(param2);
    stream.Read(param3);
    GameProcessIncomingEvent(player, eventType, (WORD)vehicle, param2, param3);
}

// 0x0000ea80
BYTE ClientCheckChecksum(const void* data, WORD length)
{
    BYTE result = 0;
    const BYTE* bytes = (const BYTE*)data;
    for (unsigned i = 0; i != length; ++i)
        result ^= bytes[i] & 0xcc;
    return result;
}

// 0x00011990
void SendClientCheckResponse(BYTE type, DWORD argument, BYTE result)
{
    RakNet::BitStream stream;
    stream.Write(type);
    stream.Write(argument);
    stream.Write(result);
    ((CNetGame*)g_pNetGame)->rakClient->RPC(const_cast<int*>(&g_rpcClientCheck), &stream, HIGH_PRIORITY, RELIABLE_ORDERED, 0, false);
}

// 0x00011a60
void ClientCheck(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE type = 0;
    DWORD offset = 0;
    DWORD length = 0;
    BYTE result = 0;
    DWORD argument = 0;
    stream.Read(type);
    stream.Read(argument);
    stream.ReadBits((unsigned char*)&offset, 16, true);
    stream.ReadBits((unsigned char*)&length, 16, true);
    if ((WORD)offset > 256 || (WORD)length > 256 || (WORD)length < 2)
        return;
    if (type == 0x46)
    {
        if (GameHasModelInfo(argument))
        {
            void* info = GameGetModelInfo(argument);
            if (info)
                result = ClientCheckChecksum((void*)((DWORD)info + (WORD)offset), (WORD)length);
        }
        SendClientCheckResponse(0x46, argument, result);
        return;
    }
    if (type == 2)
    {
        if (g_pGame->GetPlayerPed())
        {
            if (g_pGame->GetPlayerPed()->IsInVehicle() && !g_pGame->GetPlayerPed()->IsPassenger())
            {
                BYTE* vehicle = *(BYTE**)(*(BYTE**)((BYTE*)g_pGame->GetPlayerPed() + 0x2a4) + 0x58c);
                if (vehicle)
                {
                    argument = *(DWORD*)(vehicle + 0x40);
                    result = 2;
                }
            }
            else
            {
                BYTE* backend = *(BYTE**)((BYTE*)g_pGame->GetPlayerPed() + 0x2a4);
                if (backend)
                {
                    argument = *(DWORD*)(backend + 0x40);
                    result = 1;
                }
            }
        }
        SendClientCheckResponse(2, argument, result);
        return;
    }
    if (type == 0x47)
    {
        if (GameHasModelInfo(argument))
        {
            int waits = 0;
            if (!g_pGame->IsModelAvailable(argument))
            {
                g_pGame->RequestModel(argument, 2);
                g_pGame->LoadRequestedModels();
                while (!g_pGame->IsModelAvailable(argument))
                {
                    if (++waits > 1000)
                        break;
                    Sleep(1);
                }
            }
            if (g_pGame->IsModelAvailable(argument))
            {
                void* collision = GameGetModelCollision(argument);
                if (collision)
                    result = ClientCheckChecksum((void*)((DWORD)collision + (WORD)offset), (WORD)length);
                if (!GameGetModelReferenceCount(argument))
                    g_pGame->ReleaseModel(argument, 0);
            }
        }
        SendClientCheckResponse(0x47, argument, result);
        return;
    }
    if (type == 5)
    {
        if (argument < 0x400000 || argument > 0x856e00)
            return;
        if (argument)
            result = ClientCheckChecksum((void*)(argument + (WORD)offset), (WORD)length);
        SendClientCheckResponse(5, argument, result);
    }
    else if (type == 0x45)
    {
        if (argument > 800000)
            return;
        DWORD address = (DWORD)g_clientModule + argument;
        if (address)
            result = ClientCheckChecksum((void*)(address + (WORD)offset), (WORD)length);
        SendClientCheckResponse(0x45, argument, result);
    }
    else if (type == 0x48)
    {
        SendClientCheckResponse(0x48, (RakNet::GetTime() & 0x0fffffff) | 0x30000000, 0);
    }
}

// 0x0000ffd0
void RequestClass(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE outcome = 0;
    BYTE info[LocalSpawnInfoWireSize];
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    CLocalPlayer* local = pool->local;
    stream.Read(outcome);
    stream.Read((char*)info, sizeof(info));
    if (outcome)
    {
        local->SetSpawnInfo(info);
        local->PrepareForClassSelection_Outcome(true);
    }
    else
        local->PrepareForClassSelection_Outcome(false);
}

// 0x000100a0
void RequestSpawn(RPCParameters* parameters)
{
    BYTE outcome = 0;
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    stream.Read(outcome);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    CLocalPlayer* local = pool->local;
    if (outcome == 2 || (outcome && local->m_state.waitingForSpawnReply))
        local->Spawn();
    else
        local->m_state.waitingForSpawnReply = 0;
}

// 0x00010540
void ConnectionRejected(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE reason;
    stream.Read(reason);
    if (reason == 1)
        g_pChat->AddInfoMessage(g_rpcRejectedVersion);
    else if (reason == 2)
    {
        g_pChat->AddInfoMessage(g_rpcRejectedNickname);
        g_pChat->AddInfoMessage(g_rpcNicknameLength);
        g_pChat->AddInfoMessage(g_rpcNicknameCharacters);
        g_pChat->AddInfoMessage(g_rpcNicknameQuit);
    }
    else if (reason == 3)
        g_pChat->AddInfoMessage(g_rpcRejectedMod);
    else if (reason == 4)
        g_pChat->AddInfoMessage(g_rpcRejectedSlot);
    ((CNetGame*)g_pNetGame)->rakClient->Disconnect(500, 0);
}

// 0x000115d0
void EnterVehicle(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD player;
    DWORD vehicle = 0;
    BYTE passenger = 0;
    int isPassenger = 0;
    stream.Read(player);
    stream.ReadBits((unsigned char*)&vehicle, 16, true);
    stream.Read(passenger);
    if (passenger)
        isPassenger = 1;
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (player <= 1004 && pool->players[player] && pool->players[player]->remote)
    {
        CRemotePlayer* remote = pool->players[player]->remote;
        if (remote->GetDistanceToLocalPlayer() < g_vehicleMarkerDistance)
            remote->EnterVehicle((WORD)vehicle, isPassenger);
    }
}

// 0x000116f0
void ExitVehicle(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD player;
    DWORD vehicle = 0;
    stream.Read(player);
    stream.ReadBits((unsigned char*)&vehicle, 16, true);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (player <= 1004 && pool->players[player] && pool->players[player]->remote)
    {
        CRemotePlayer* remote = pool->players[player]->remote;
        if (remote->GetDistanceToLocalPlayer() < g_vehicleMarkerDistance)
            remote->ExitVehicle();
    }
}

// 0x000122f0
void Chat(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD player;
    BYTE length;
    if (((CNetGame*)g_pNetGame)->gameState != CNetGame::StateConnected)
        return;
    char text[256];
    memset(text, 0, sizeof(text));
    stream.Read(player);
    stream.Read(length);
    stream.Read(text, length);
    text[length] = 0;
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    WORD localId = pool->localId;
    if (player == localId)
    {
        CLocalPlayer* local = pool->local;
        const BYTE* nameState = (const BYTE*)pool;
        const char* name = *(const DWORD*)(nameState + 0x1e) >= 16 ? *(const char* const*)(nameState + 0xa) : (const char*)(nameState + 0xa);
        g_pChat->AddChatMessage(name, local->GetColorAsARGB(), text);
    }
    else if (player <= 1004)
    {
        CPlayerInfo* info = *(CPlayerInfo**)((BYTE*)pool + offsetof(CPlayerPool, players) + player * sizeof(CPlayerInfo*));
        if (info)
        {
            CRemotePlayer* remote = info->remote;
            if (remote)
                remote->Chat(text);
        }
    }
}

// 0x00010d40
void ScrWorldPlayerDeath(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    WORD player;
    stream.Read(player);
    if (pool && player <= 1004 && pool->players[player] && pool->players[player]->remote)
        pool->players[player]->remote->Kill();
}

// 0x00010e00
void ScrWorldPlayerRemove(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    DWORD player = 0;
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    stream.ReadBits((unsigned char*)&player, 16, true);
    if (pool)
    {
        pool = ((CNetGame*)g_pNetGame)->pools->players;
        if ((WORD)player <= 1004 && pool->players[(WORD)player] && pool->players[(WORD)player]->remote)
            pool->players[(WORD)player]->remote->Remove();
    }
}

// 0x000103e0
void UpdateScoresPingsIps(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    unsigned bytes = rpcBits / 8;
    RakNet::BitStream stream((char*)rpcData, bytes + 1, false);
    if (bytes)
    {
        unsigned count = bytes / 10;
        CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
        WORD id;
        int score;
        DWORD ping;
        for (WORD i = 0; (unsigned)i < count; i++)
        {
            stream.Read(id);
            stream.Read(score);
            stream.Read(ping);
            if (id < 1004)
            {
                if (id == pool->localId)
                    pool->localScore = score;
                else
                {
                    CPlayerInfo* info = pool->players[id];
                    if (info)
                        info->score = score;
                }
                if (id == pool->localId)
                    pool->localPing = ping;
                else if (id <= 1004)
                {
                    CPlayerInfo* info = *(CPlayerInfo**)((BYTE*)pool + offsetof(CPlayerPool, players) + id * sizeof(CPlayerInfo*));
                    if (info)
                        info->ping = ping;
                }
            }
        }
        if (g_deviceScoreboard)
            g_deviceScoreboard->UpdateList();
    }
}

// 0x0000e8b0
void EnterEditObject(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    if (g_renderTextDrawSelection && g_renderTextDrawSelection->enabled)
        g_renderTextDrawSelection->Disable();
    CObjectEdit* edit = (CObjectEdit*)g_deviceObjectEdit;
    if (edit && edit->editing)
        edit->Disable(FALSE);
    if (g_renderObjectSelection)
        g_renderObjectSelection->Enable(TRUE);
}

// 0x0000e970
void ScrCancelEdit(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CObjectEdit* edit = (CObjectEdit*)g_deviceObjectEdit;
    if (edit && edit->editing)
        edit->Disable(FALSE);
    if (g_renderObjectSelection && g_renderObjectSelection->enabled)
        g_renderObjectSelection->Enable(FALSE);
}

// 0x0000ea20
void ScrUpdateCameraTarget(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    bool enabled = false;
    stream.Read(enabled);
    if (g_pNetGame)
        ((CNetGame*)g_pNetGame)->updateCameraTarget = (BYTE)enabled;
}

// 0x000117e0
void EditAttachedObject(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    int index = 0;
    stream.Read(index);
    if (g_renderObjectSelection && g_renderObjectSelection->enabled)
        g_renderObjectSelection->Enable(FALSE);
    ((CObjectEdit*)g_deviceObjectEdit)->EnterEditAttachedObject(index);
}

// 0x000118a0
void EditObject(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    bool playerObject = false;
    WORD id = 0xffff;
    stream.Read(playerObject);
    stream.Read(id);
    if (g_renderObjectSelection && g_renderObjectSelection->enabled)
        g_renderObjectSelection->Enable(FALSE);
    if (g_renderTextDrawSelection && g_renderTextDrawSelection->enabled)
        g_renderTextDrawSelection->Disable();
    CObjectEdit* editor = (CObjectEdit*)g_deviceObjectEdit;
    if (playerObject)
        editor->EnterEditObject(id, TRUE);
    else
        editor->EnterEditObject(id, FALSE);
}

// 0x0000eab0
void ScrCreateActor(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CActorPool* pool = ((CNetGame*)g_pNetGame)->pools->actors;
    if (!pool)
        return;
    ActorCreateInfo info;
    memset(&info, 0, sizeof(info));
    stream.Read((char*)&info, sizeof(info));
    if (GameIsPedModel(info.model))
    {
        pool->Create(&info);
        if (!pool->Get(info.id))
            return;
    }
}

// 0x00011e00
void ScrDestroyActor(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CActorPool* pool = ((CNetGame*)g_pNetGame)->pools->actors;
    if (!pool)
        return;
    WORD id;
    stream.Read(id);
    pool->Delete(id);
}

// 0x000111c0
void DamageVehicle(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    DWORD panels, doors;
    BYTE lights, tires;
    stream.Read(id);
    stream.Read(panels);
    stream.Read(doors);
    stream.Read(lights);
    stream.Read(tires);
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (id < 2000 && pool->m_bNotEmpty[id])
    {
        CVehicle* vehicle = pool->m_pObjects[id];
        if (vehicle)
        {
            vehicle->UpdateDamage(panels, doors, lights);
            vehicle->SetTires(tires);
        }
    }
}

// 0x000112f0
void ScrSetVehicleParamsEx(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD id;
    if (!((CNetGame*)g_pNetGame)->pools->vehicles)
        return;

    // The packet contains 16 byte flags. DWORD storage preserves the native wide loads for the window flags.
    DWORD paramsStorage[4];
    BYTE* params = (BYTE*)paramsStorage;
    stream.Read(id);
    stream.Read((char*)params, sizeof(paramsStorage));
    CVehiclePool* pool = ((CNetGame*)g_pNetGame)->pools->vehicles;
    if (id < 2000 && pool->m_bNotEmpty[id])
    {
        CVehicle* vehicle = pool->m_pObjects[id];
        if (vehicle)
        {
            if (params[0] == 0)
                vehicle->SetEngineState(0);
            else if (params[0] == 1)
                vehicle->SetEngineState(1);
            if (params[1] == 0)
                vehicle->SetLightsState(0);
            else if (params[1] == 1)
                vehicle->SetLightsState(1);
            if (params[3] == 0)
                vehicle->Lock(0);
            else if (params[3] == 1)
                vehicle->Lock(1);
            if (params[6] == 0)
                ((BYTE*)vehicle)[0x64] = 0;
            else if (params[6] == 1)
                ((BYTE*)vehicle)[0x64] = 1;
            if (params[5] == 0)
                vehicle->OpenAutomobileDoor(1, 0x11, 0);
            else if (params[5] == 1)
                vehicle->OpenAutomobileDoor(1, 0x11, 0x3f800000);
            if (params[4] == 0)
                vehicle->OpenAutomobileDoor(0, 0x10, 0);
            else if (params[4] == 1)
                vehicle->OpenAutomobileDoor(0, 0x10, 0x3f800000);
            if (params[2] == 0)
            {
                vehicle->EnableSiren(0);
                vehicle->SetAlarmState(0);
            }
            else if (params[2] == 1)
            {
                vehicle->EnableSiren(1);
                vehicle->SetAlarmState(20000);
            }
            if (params[7] == 0)
                vehicle->EnableSiren(0);
            else if (params[7] == 1)
                vehicle->EnableSiren(1);
            if (params[8] == 0)
                vehicle->OpenAutomobileDoor(2, 10, 0);
            else if (params[8] == 1)
                vehicle->OpenAutomobileDoor(2, 10, 0x3f800000);
            if (params[9] == 0)
                vehicle->OpenAutomobileDoor(3, 8, 0);
            else if (params[9] == 1)
                vehicle->OpenAutomobileDoor(3, 8, 0x3f800000);
            if (params[10] == 0)
                vehicle->OpenAutomobileDoor(4, 11, 0);
            else if (params[10] == 1)
                vehicle->OpenAutomobileDoor(4, 11, 0x3f800000);
            if (params[11] == 0)
                vehicle->OpenAutomobileDoor(5, 9, 0);
            else if (params[11] == 1)
                vehicle->OpenAutomobileDoor(5, 9, 0x3f800000);
            if (params[12] == 0)
                vehicle->SetWindowOpenFlag(10);
            else if (params[12] == 1)
                vehicle->ClearWindowOpenFlag(10);
            if (params[13] == 0)
                vehicle->SetWindowOpenFlag(8);
            else if (params[13] == 1)
                vehicle->ClearWindowOpenFlag(8);
            if (params[14] == 0)
                vehicle->SetWindowOpenFlag(11);
            else if (params[14] == 1)
                vehicle->ClearWindowOpenFlag(11);
            if (params[15] == 0)
                vehicle->SetWindowOpenFlag(9);
            else if (params[15] == 1)
                vehicle->ClearWindowOpenFlag(9);
        }
    }
}

// 0x0000f5e0
void ScrSetPlayerSkillLevel(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    WORD player, value;
    int skill;
    stream.Read(player);
    stream.Read(skill);
    stream.Read(value);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (pool)
    {
        WORD localId = *(volatile WORD*)&pool->localId;
        if (player == localId)
        {
            CPed* ped = g_pGame->GetPlayerPed();
            if (ped)
                ped->SetWeaponSkill(skill, value);
        }
        else if (player < 1004 && pool->connected[player])
        {
            CPlayerInfo* info = pool->players[player];
            if (info)
            {
                CRemotePlayer* remote = info->remote;
                if (remote && remote->IsActive() && remote->m_state.ped)
                    remote->m_state.ped->SetWeaponSkill(skill, value);
            }
        }
    }
}

// 0x0000f720
void ScrCreate3DTextLabel(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CLabelPool* pool = ((CNetGame*)g_pNetGame)->pools->labels;
    if (pool)
    {
        char text[2049];
        BYTE behindWalls = 0;
        memset(text, 0, sizeof(text));
        WORD id;
        DWORD color;
        float x, y, z;
        float distance;
        WORD player, vehicle;
        stream.Read(id);
        stream.Read(color);
        stream.Read(x);
        stream.Read(y);
        stream.Read(z);
        stream.Read(distance);
        stream.Read(behindWalls);
        stream.Read(player);
        stream.Read(vehicle);
        StringCompressor::Instance()->DecodeString(text, 2048, &stream, 0);
        if (id < 2048)
            pool->Create(id, text, color, x, y, z, distance, behindWalls, player, vehicle);
    }
}

// 0x0000f8d0
void ScrDestroy3DTextLabel(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CLabelPool* pool = ((CNetGame*)g_pNetGame)->pools->labels;
    if (!pool)
        return;
    WORD id;
    stream.Read(id);
    if (id < 2048 && pool->active[id])
        pool->Delete(id);
}

// 0x0000f990
void ScrChatBubble(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    if (!g_pNetGame)
        return;
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    if (!pool)
        return;
    char text[257];
    memset(text, 0, sizeof(text));
    WORD player;
    DWORD color;
    float distance;
    int lifespan;
    BYTE length;
    stream.Read(player);
    stream.Read(color);
    stream.Read(distance);
    stream.Read(lifespan);
    stream.Read(length);
    if (length > 144)
        return;
    stream.Read(text, length);
    text[length] = 0;
    if (player < 1004 && pool->connected[player])
        g_renderChatBubble->Add(player, text, color, distance, lifespan);
}

// 0x0000faf0
void ScrShowDialog(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    char title[257], button2[257], button1[257], text[4097];
    memset(title, 0, sizeof(title));
    memset(button1, 0, sizeof(button1));
    memset(button2, 0, sizeof(button2));
    memset(text, 0, sizeof(text));
    short id;
    BYTE type, length;
    stream.Read(id);
    stream.Read(type);
    stream.Read(length);
    stream.Read(title, length);
    stream.Read(length);
    stream.Read(button1, length);
    stream.Read(length);
    stream.Read(button2, length);
    StringCompressor::Instance()->DecodeString(text, 4096, &stream, 0);
    if (strlen(title) && strlen(text))
        g_renderDialog->Show(id, type, title, text, button1, button2, TRUE);
}

// 0x0000ef90
void ScrClientMessage(RPCParameters* parameters)
{
    char text[256];
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    memset(text, 0, sizeof(text));
    DWORD color, length;
    stream.Read(color);
    stream.Read(length);
    if (length > 255)
        return;
    stream.Read(text, length);
    text[length] = 0;
    g_pChat->AddMessage(color, text);
}

// 0x0000fce0
void ScrServerJoin(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    char name[256];
    memset(name, 0, sizeof(name));
    WORD player;
    DWORD color;
    BYTE length = 0;
    BYTE npc = 0;
    volatile DWORD npcFlag = 0;
    stream.Read(player);
    stream.Read(color);
    stream.Read(npc);
    stream.Read(length);
    stream.Read(name, length);
    name[length] = 0;
    if (strlen(name) > 24)
        return;
    pool->Create(player, name, npc ? 1 : npcFlag);
    if (color && player < 1004 && pool->connected[player])
    {
        CPlayerInfo* info = pool->players[player];
        CRemotePlayer* remote = info ? info->remote : 0;
        remote->SetColor(color);
    }
}

// 0x0000fe70
void ScrServerQuit(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    CPlayerPool* pool = ((CNetGame*)g_pNetGame)->pools->players;
    WORD player;
    BYTE reason;
    stream.Read(player);
    stream.Read(reason);
    pool->Delete(player, reason);
}

// 0x0000e5c0
void SrvNetStats(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    stream.Read((char*)g_srvNetStatsHistory, 0x128);
}

// 0x00010170
void ScrSetCheckpoint(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    float x, y, z, radius;
    stream.Read(x);
    stream.Read(y);
    stream.Read(z);
    stream.Read(radius);
    CVector position = {x, y, z};
    CVector size = {radius, radius, radius};
    g_pGame->SetCheckpoint(&position, &size);
    g_pGame->m_checkpoints.enabled = 1;
}

// 0x00010280
void ScrSetRaceCheckpoint(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE type;
    CVector point;
    CVector checkpoints[2];
    stream.Read(type);
    stream.Read(point.x);
    stream.Read(point.y);
    stream.Read(point.z);
    checkpoints[0] = point;
    stream.Read(point.x);
    stream.Read(point.y);
    stream.Read(point.z);
    checkpoints[1] = point;
    stream.Read(point.x);
    g_pGame->SetRacingCheckpoint(type, &checkpoints[0], &checkpoints[1], point.x);
    g_pGame->m_checkpoints.raceEnabled = 1;
}

// 0x0000f080
void ScrCreatePickup(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    int id;
    Pickup pickup;
    stream.Read(id);
    stream.Read((char*)&pickup, sizeof(pickup));
    CPickupPool* pool = ((CNetGame*)g_pNetGame)->pools->pickups;
    if (pool)
        pool->Create(&pickup, id);
}

// 0x0000f140
void ScrDestroyPickup(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    int id;
    stream.Read(id);
    CPickupPool* pool = ((CNetGame*)g_pNetGame)->pools->pickups;
    if (pool)
        pool->Delete(id);
}

// 0x0000f1e0
void ScrDestroyWeaponPickup(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE owner;
    stream.Read(owner);
    WORD player = owner;
    CPickupPool* pickups = ((CNetGame*)g_pNetGame)->pools->pickups;
    pickups->DeleteWeapon(player);
}

// The original handlers use signed bits/8+1, including an extra byte for aligned data.
// Read failures are deliberately ignored; uninitialized native output locals stay so.
// 0x0000eef0
void ScrSetWorldTime(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE hour;
    stream.Read(hour);
    ((CNetGame*)g_pNetGame)->settings->worldHour = hour;
}

// 0x0000f370
void ScrSetWeather(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE weather;
    stream.Read(weather);
    ((CNetGame*)g_pNetGame)->settings->weather = weather;
    g_pGame->SetWorldWeather(weather);
}

// 0x0000f420
void ScrSetPlayerTime(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    BYTE hour, minute;
    stream.Read(hour);
    stream.Read(minute);
    g_pGame->SetWorldTime(hour, minute);
    ((CNetGame*)g_pNetGame)->settings->worldHour = hour;
    ((CNetGame*)g_pNetGame)->settings->worldMinute = minute;
}

// 0x0000f500
void ScrToggleClock(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    bool enabled;
    stream.ReadBits((unsigned char*)&enabled, 8, true);
    g_pGame->EnableClock(enabled);
    if (enabled)
        ((CNetGame*)g_pNetGame)->settings->holdWorldTime = 0;
    else
    {
        ((CNetGame*)g_pNetGame)->settings->holdWorldTime = 1;
        CNetGameSettings* settings = ((CNetGame*)g_pNetGame)->settings;
        g_pGame->GetWorldTime(&settings->worldHour, &settings->worldMinute);
    }
}

// 0x0000ff30
void ScrSetIngameTimer(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    DWORD timer = 0;
    stream.Read(timer);
    g_pGame->SetTimer(timer);
}

// 0x0000e5a0
void ScrDisableCheckpoint(RPCParameters* parameters)
{
    (void)parameters;
    g_pGame->m_checkpoints.enabled = 0;
}

// 0x0000e5b0
void ScrDisableRaceCheckpoint(RPCParameters* parameters)
{
    (void)parameters;
    g_pGame->m_checkpoints.raceEnabled = 0;
}
// Unregistered in R5: reads nothing from the stream and resets custom models.
// 0x0000eba0
void ScrResetCustomModels(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    if (g_customModels)
    {
        g_customModels->Initialize();
        g_customModels->DeleteRecord(0);
    }
}

// Unregistered in R5: reads nothing from the stream and stops the custom-model workers.
// 0x0000ec30
void ScrStopCustomModels(RPCParameters* parameters)
{
    unsigned char* rpcData = parameters->input;
    int rpcBits = parameters->numberOfBitsOfData;
    RakNet::BitStream stream((char*)rpcData, rpcBits / 8 + 1, false);
    if (g_customModels)
        g_customModels->RequestStop();
}

// 0x0000ecc0
void UnRegisterRPCs(RakClientInterface* client)
{
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetIngameTimer));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerAdd));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerDeath));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerRemove));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldVehicleAdd));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldVehicleRemove));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleParamsEx));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_localRequestClassRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_localSpawnRequestRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcDamageVehicle));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_localEnterVehicleRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_localExitVehicleRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerSkillLevel));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreate3DTextLabel));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroy3DTextLabel));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrChatBubble));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrShowDialog));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrServerJoin));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrServerQuit));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrInitGame));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_localChatRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetCheckpoint));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisableCheckpoint));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetRaceCheckpoint));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisableRaceCheckpoint));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_netPlayersInfoRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcSrvNetStats));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGamemodeRestart));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcConnectionRejected));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrClientMessage));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetWorldTime));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreatePickup));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyPickup));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyWeaponPickup));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_scmEventRpcId));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetWeather));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerTime));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrToggleClock));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_objectEditAttachedRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_objectEditRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_objectSelectionRpc));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCancelEdit));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrUpdateCameraTarget));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcClientCheck));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreateActor));
    client->UnregisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyActor));
}

// 0x00012450
void RegisterRPCs(RakClientInterface* client)
{
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerSkillLevel), ScrSetPlayerSkillLevel);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreate3DTextLabel), ScrCreate3DTextLabel);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroy3DTextLabel), ScrDestroy3DTextLabel);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrChatBubble), ScrChatBubble);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrShowDialog), ScrShowDialog);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetCheckpoint), ScrSetCheckpoint);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisableCheckpoint), ScrDisableCheckpoint);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetRaceCheckpoint), ScrSetRaceCheckpoint);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDisableRaceCheckpoint), ScrDisableRaceCheckpoint);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_netPlayersInfoRpc), UpdateScoresPingsIps);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcSrvNetStats), SrvNetStats);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrGamemodeRestart), ScrGamemodeRestart);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcConnectionRejected), ConnectionRejected);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrClientMessage), ScrClientMessage);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetWorldTime), ScrSetWorldTime);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreatePickup), ScrCreatePickup);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyPickup), ScrDestroyPickup);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyWeaponPickup), ScrDestroyWeaponPickup);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_scmEventRpcId), ScmEvent);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetWeather), ScrSetWeather);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetPlayerTime), ScrSetPlayerTime);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrToggleClock), ScrToggleClock);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetIngameTimer), ScrSetIngameTimer);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerAdd), ScrWorldPlayerAdd);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerDeath), ScrWorldPlayerDeath);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldPlayerRemove), ScrWorldPlayerRemove);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldVehicleAdd), ScrWorldVehicleAdd);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrWorldVehicleRemove), ScrWorldVehicleRemove);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcDamageVehicle), DamageVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrSetVehicleParamsEx), ScrSetVehicleParamsEx);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_localEnterVehicleRpc), EnterVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_localExitVehicleRpc), ExitVehicle);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrServerJoin), ScrServerJoin);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrServerQuit), ScrServerQuit);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrInitGame), ScrInitGame);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_localChatRpc), Chat);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_localRequestClassRpc), RequestClass);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_localSpawnRequestRpc), RequestSpawn);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_objectEditAttachedRpc), EditAttachedObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_objectEditRpc), EditObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_objectSelectionRpc), EnterEditObject);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCancelEdit), ScrCancelEdit);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrUpdateCameraTarget), ScrUpdateCameraTarget);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcClientCheck), ClientCheck);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrCreateActor), ScrCreateActor);
    client->RegisterAsRemoteProcedureCall(const_cast<int*>(&g_rpcScrDestroyActor), ScrDestroyActor);
}
