#ifndef _CUSTOMVEHICLES_
#define _CUSTOMVEHICLES_

#include <kamek.hpp>
#include <UI/UI.hpp>
#include <PulsarSystem.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/RKNet/RKNetController.hpp>
#include <MarioKartWii/System/Random.hpp>
#include <MarioKartWii/UI/Section/SectionMgr.hpp>
#include <core/RK/RKSystem.hpp>
#include <core/rvl/OS/OS.hpp>
#include <runtimeWrite.hpp>
#include <Settings/Settings.hpp>

namespace Pulsar {
namespace CustomVehicles {

const u32 STYLE_COUNT = 5;
const u32 VEHICLE_COUNT = 36;
const u32 CHARACTER_COUNT = 0x30;

extern u8 playstyles[4];
extern u8 ghostPlaystyles[4];
extern u8 cpuPlaystyles[12];

//Gimmick mode (2 context bits in hostSystemContext): Disabled / Enabled / Exclusive
const u8 GIMMICK_DISABLED = 0;
const u8 GIMMICK_ENABLED = 1;
const u8 GIMMICK_EXCLUSIVE = 2;

bool IsBattleMode(GameMode gamemode);
u8 GetGimmickMode();
u8 ApplyStyleRestriction(u8 style);
u32 BmgPlaystyleName(u32 kartId, u8 style);

u8 StyleForPlayer(u8 playerId);
void RandomiseCpuPlaystyles();
void RandomiseLocalPlaystyles();
void NoteMenuStyleSelected(u8 hud);
bool RequestMenuStyleReload(u8 hud);

}//namespace CustomVehicles
}//namespace Pulsar

#endif