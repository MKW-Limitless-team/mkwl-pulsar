#include <UI/CustomVehicles/CustomVehicles.hpp>
#include <UI/CustomVehicles/StyleArchives.hpp>

namespace Pulsar {
namespace CustomVehicles {

u8 playstyles[4] = {0, 0, 0, 0};
u8 ghostPlaystyles[4] = {0, 0, 0, 0};
u8 cpuPlaystyles[12] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

bool IsBattleMode(GameMode gamemode) {
    return gamemode == MODE_BATTLE || gamemode == MODE_PUBLIC_BATTLE || gamemode == MODE_PRIVATE_BATTLE;
}

u8 GetGimmickMode() {
    static u8 lastGimmickMode = GIMMICK_DISABLED;
    const System* system = System::sInstance;
    const Racedata* raceData = Racedata::sInstance;
    u8 mode = GIMMICK_DISABLED;
    if(raceData != nullptr) {
        const GameMode gamemode = raceData->menusScenario.settings.gamemode;
        const RKNet::Controller* controller = RKNet::Controller::sInstance;

        //Battle mode: never gimmick
        if(!IsBattleMode(gamemode)) {
            //OnlineTT: never gimmick
            if(!(system != nullptr && system->IsContext(PULSAR_MODE_OTT))) {
                //Friend room: use the host's synced mode from hostSystemContext bits 12-13
                if(controller != nullptr && (controller->roomType == RKNet::ROOMTYPE_FROOM_HOST
                    || controller->roomType == RKNet::ROOMTYPE_FROOM_NONHOST)) {
                    if(system != nullptr) {
                        u32 ctx = system->netMgr.hostContext;
                        if(ctx & (1 << PULSAR_GIMMICK_EXCLUSIVE)) mode = GIMMICK_EXCLUSIVE;
                        else if(ctx & (1 << PULSAR_GIMMICK_ENABLED)) mode = GIMMICK_ENABLED;
                        else mode = GIMMICK_DISABLED;
                    }
                }
                //Public/regional room: never gimmick
                else if(controller != nullptr && controller->roomType != RKNet::ROOMTYPE_NONE) {
                    mode = GIMMICK_DISABLED;
                }
                //Local/offline: local Host setting
                else if(system != nullptr) {
                    mode = static_cast<u8>(Settings::Mgr::Get().GetSettingValue(
                        Settings::SETTINGSTYPE_HOST, SETTINGHOST_RADIO_GIMMICK));
                }
            }
        }
    }

    //Reset stored gimmick styles back to base when gimmick is turned off
    if(mode == GIMMICK_DISABLED && lastGimmickMode != GIMMICK_DISABLED) {
        for(u8 i = 0; i < 4; ++i) {
            if(playstyles[i] == STYLE_COUNT - 1) playstyles[i] = 0;
            if(ghostPlaystyles[i] == STYLE_COUNT - 1) ghostPlaystyles[i] = 0;
        }
        for(u8 i = 0; i < 12; ++i) {
            if(cpuPlaystyles[i] == STYLE_COUNT - 1) cpuPlaystyles[i] = 0;
        }
    }
    //Force every player to the gimmick style when entering exclusive mode
    if(mode == GIMMICK_EXCLUSIVE && lastGimmickMode != GIMMICK_EXCLUSIVE) {
        for(u8 i = 0; i < 4; ++i) {
            playstyles[i] = STYLE_COUNT - 1;
            ghostPlaystyles[i] = STYLE_COUNT - 1;
        }
        for(u8 i = 0; i < 12; ++i) {
            cpuPlaystyles[i] = STYLE_COUNT - 1;
        }
    }
    lastGimmickMode = mode;
    return mode;
}

u8 ApplyStyleRestriction(u8 style) {
    switch(GetGimmickMode()) {
        case GIMMICK_DISABLED: return style == STYLE_COUNT - 1 ? 0 : style;
        case GIMMICK_EXCLUSIVE: return STYLE_COUNT - 1;
        case GIMMICK_ENABLED:
        default: return style;
    }
}

u32 BmgPlaystyleName(u32 kartId, u8 style) {
    return UI::BMG_VEHICLE_STYLE_BASE + (kartId + style * VEHICLE_COUNT) * 0x10 + 1;
}

//---- style resolution ----

u8 StyleForPlayer(u8 playerId) {
    const Racedata* raceData = Racedata::sInstance;
    if(raceData == nullptr) return 0;
    const RacedataScenario& scenario = raceData->racesScenario;
    const GameMode gamemode = scenario.settings.gamemode;
    if(IsBattleMode(gamemode)) return ApplyStyleRestriction(0);

    if(playerId < 4 && scenario.players[playerId].playerType == PLAYER_GHOST) {
        return ApplyStyleRestriction(ghostPlaystyles[playerId]);
    }
    if(playerId < 12 && scenario.players[playerId].playerType == PLAYER_CPU) {
        return ApplyStyleRestriction(cpuPlaystyles[playerId]);
    }

    const RKNet::Controller* controller = RKNet::Controller::sInstance;
    const bool isOnlineRace = gamemode == MODE_PUBLIC_VS || gamemode == MODE_PRIVATE_VS;
    if(!isOnlineRace || controller == nullptr) return playerId < 4 ? ApplyStyleRestriction(playstyles[playerId]) : ApplyStyleRestriction(0);

    const RKNet::ControllerSub& sub = controller->subs[controller->currentSub];
    const u8 rawAid = controller->aidsBelongingToPlayerIds[playerId];
    const u8 aid = rawAid & 0xF; //AI and offline seats hold 0xFF or garbage
    if(aid >= 12 || rawAid == 0xFF) return ApplyStyleRestriction(0);

    //two players on one console are the two race players sharing that aid
    const bool isLocal = aid == sub.localAid;
    const u8 playersAtConsole = isLocal ? sub.localPlayerCount
                                        : sub.connectionUserDatas[aid].playersAtConsole;
    u8 slot = 0;
    if(playersAtConsole == 2 && playerId > 0
        && (controller->aidsBelongingToPlayerIds[playerId - 1] & 0xF) == aid) slot = 1;
    if(isLocal) return ApplyStyleRestriction(playstyles[slot]);

    const System* system = System::sInstance;
    if(system == nullptr) return ApplyStyleRestriction(0);
    return ApplyStyleRestriction(static_cast<u8>(system->remoteStyles[aid][slot]));
}

//---- randomised styles ----

void RandomiseCpuPlaystyles() {
    const Racedata* raceData = Racedata::sInstance;
    if(raceData == nullptr) return;
    const RacedataScenario& scenario = raceData->racesScenario;
    const GameMode gamemode = scenario.settings.gamemode;
    if(gamemode != MODE_GRAND_PRIX && gamemode != MODE_VS_RACE) return;
    Random random(scenario.settings.randomSeed);
    const u8 gimmick = GetGimmickMode();
    for(u8 i = 0; i < 12; ++i) {
        if(scenario.players[i].playerType != PLAYER_CPU) {
            cpuPlaystyles[i] = 0;
            continue;
        }
        if(gimmick == GIMMICK_EXCLUSIVE) {
            cpuPlaystyles[i] = STYLE_COUNT - 1;
        } else if(gimmick == GIMMICK_DISABLED) {
            cpuPlaystyles[i] = static_cast<u8>(1 + random.NextLimited(STYLE_COUNT - 2));
        } else { //ENABLED: styles 1-4 inclusive
            cpuPlaystyles[i] = static_cast<u8>(1 + random.NextLimited(STYLE_COUNT - 1));
        }
    }
}

void RandomiseLocalPlaystyles() {
    SectionMgr* sectionMgr = SectionMgr::sInstance;
    if(sectionMgr == nullptr || sectionMgr->curSection == nullptr) return;
    SectionParams* sectionParams = sectionMgr->sectionParams;
    if(sectionParams == nullptr) return;
    const Racedata* raceData = Racedata::sInstance;
    if(raceData != nullptr && IsBattleMode(raceData->menusScenario.settings.gamemode)) return;

    u32 count = sectionParams->localPlayerCount;
    if(count == 0 || count > 4) count = 1;
    Random random;
    const u8 gimmick = GetGimmickMode();
    for(u32 hud = 0; hud < count; ++hud) {
        u8 style;
        if(gimmick == GIMMICK_EXCLUSIVE) {
            style = STYLE_COUNT - 1;
        } else if(gimmick == GIMMICK_DISABLED) {
            style = static_cast<u8>(random.NextLimited(STYLE_COUNT - 1));
        } else {
            style = static_cast<u8>(random.NextLimited(STYLE_COUNT));
        }
        NoteComboRandomisedStyle(static_cast<u8>(hud), sectionParams->characters[hud], style);
    }
}


extern "C" void SetModelColorsImpl(void*, void*);

//star colours are only safe once the styled archive has actually provided them
static void SetModelColorsIfReady(void* starAnm, void* drawMdl) {
    if(drawMdl == nullptr) return;
    const u8* model = static_cast<const u8*>(drawMdl);
    if(*reinterpret_cast<void* const*>(model + 0x10) == nullptr) return;
    for(u32 i = 0; i < 2; ++i) {
        if(*reinterpret_cast<void* const*>(model + 0x14 + i * sizeof(void*)) == nullptr) return;
    }
    SetModelColorsImpl(starAnm, drawMdl);
}
kmCall(0x80592e24, SetModelColorsIfReady);
kmCall(0x80592e40, SetModelColorsIfReady);

}//namespace CustomVehicles
}//namespace Pulsar