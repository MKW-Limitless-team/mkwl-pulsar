#include <kamek.hpp>
#include <MarioKartWii/Input/InputManager.hpp>
#include <MarioKartWii/Input/ControllerHolder.hpp>
#include <MarioKartWii/Input/Controller.hpp>
#include <MarioKartWii/System/Identifiers.hpp>
#include <Settings/Settings.hpp>

namespace Pulsar {
namespace Race {
// Simplified Controls [stebler] https://github.com/mkw-sp/mkw-sp/blob/d2511168b4f102ac871bf0b6e9c089f0f8bfeeb0/payload/game/system/InputManager.cc#L25

//Stick direction plus a trigger performs a trick
enum SimplifiedControlsMode {
    SIMPLIFIEDCONTROLS_OFF = 0x0,
    SIMPLIFIEDCONTROLS_NONEXCLUSIVE = 0x1,
    SIMPLIFIEDCONTROLS_EXCLUSIVE = 0x2
};

enum SimplifiedTrick {
    SIMPLIFIEDTRICK_NONE = 0x0,
    SIMPLIFIEDTRICK_UP = 0x1,
    SIMPLIFIEDTRICK_DOWN = 0x2,
    SIMPLIFIEDTRICK_LEFT = 0x3,
    SIMPLIFIEDTRICK_RIGHT = 0x4
};

static const u16 classicTriggerZL = 0x80;
static const u16 gcnTriggerY = 0x800;

static void ProcessSimplified(Input::State& state, bool isPressed, u8 mode) {
    if(mode == SIMPLIFIEDCONTROLS_OFF) return;

    if(mode == SIMPLIFIEDCONTROLS_NONEXCLUSIVE) {
        if(state.motionControlFlickUnmirrored != SIMPLIFIEDTRICK_NONE) return;
    }
    else {
        state.motionControlFlickUnmirrored = SIMPLIFIEDTRICK_NONE;
        state.motionControlFlick = SIMPLIFIEDTRICK_NONE;
    }

    if(!isPressed) return;

    const s32 stickX = static_cast<s32>(state.quantisedStickX) - 7;
    const s32 stickY = static_cast<s32>(state.quantisedStickY) - 7;
    const s32 absX = stickX < 0 ? -stickX : stickX;
    const s32 absY = stickY < 0 ? -stickY : stickY;

    u8 rawTrick;
    if(absX <= 2 * absY) rawTrick = stickY < 0 ? SIMPLIFIEDTRICK_DOWN : SIMPLIFIEDTRICK_UP;
    else rawTrick = stickX < 0 ? SIMPLIFIEDTRICK_LEFT : SIMPLIFIEDTRICK_RIGHT;

    state.motionControlFlickUnmirrored = rawTrick;

    const bool isMirror = Input::Manager::sInstance != nullptr && Input::Manager::sInstance->isMirror;
    if(isMirror && rawTrick == SIMPLIFIEDTRICK_LEFT) state.motionControlFlick = SIMPLIFIEDTRICK_RIGHT;
    else if(isMirror && rawTrick == SIMPLIFIEDTRICK_RIGHT) state.motionControlFlick = SIMPLIFIEDTRICK_LEFT;
    else state.motionControlFlick = rawTrick;
}

static void ApplyToLocalPads(ControllerType type, u16 trigger) {
    Input::Manager* mgr = Input::Manager::sInstance;
    if(mgr == nullptr) return;

    const u8 mode = Settings::Mgr::Get().GetSettingValue(Settings::SETTINGSTYPE_RACE2, SETTINGRACE2_RADIO_SIMPLIFIEDCONTROLS);
    if(mode == SIMPLIFIEDCONTROLS_OFF) return;

    for(int i = 0; i < 4; ++i) {
        Input::RealControllerHolder& holder = mgr->realControllerHolders[i];
        if(holder.curController == nullptr) continue;
        if(holder.curController->GetType() != type) continue;

        Input::State& state = holder.curController->inputState;
        ProcessSimplified(state, (state.buttonRaw & trigger) != 0, mode);
    }
}

static void ProcessSimplifiedClassic() {
    ApplyToLocalPads(CLASSIC, classicTriggerZL);
}

static void ProcessSimplifiedGcn() {
    ApplyToLocalPads(GCN, gcnTriggerY);
}

//The epilogues restore the state pointers, so the pads are reached through the manager
kmBranch(0x8051fa78, ProcessSimplifiedClassic);
kmBranch(0x805206f8, ProcessSimplifiedGcn);

}//namespace Race
}//namespace Pulsar
