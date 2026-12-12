#include <kamek.hpp>
#include <UI/UI.hpp>
#include <UI/PlaystyleStatBars.hpp>
#include <UI/CustomVehicles/CustomVehicles.hpp>
#include <UI/CustomVehicles/VehicleNames.hpp>
#include <MarioKartWii/UI/Ctrl/UIControl.hpp>

namespace Pulsar {
namespace CustomVehicles {

// 0 = vehicle name, 1 = playstyle name, 2 = author name, 3 = information
static u32 BmgVehicleField(u32 kartId, u8 style, u32 field) {
    return UI::BMG_VEHICLE_STYLE_BASE + (kartId + style * VEHICLE_COUNT) * 0x10 + field;
}

// Maps BMG ID to kart ID
static u32 KartFromNameMsg(u32 bmgId) {
    if(bmgId >= 0x238c && bmgId <= 0x239d) return bmgId - 0x238c;
    if(bmgId >= 0x23be && bmgId <= 0x23cf) return bmgId - 0x23ac;
    return VEHICLE_COUNT;
}

// The plate is the only layout that carries an author box
static bool IsNamePlate(const LayoutUIControl* control) {
    return control != nullptr && control->layout.GetPaneByName("author_name") != nullptr;
}

static void SetPaneVisible(nw4r::lyt::Pane* pane, bool visible) {
    if(visible) pane->flag |= 0x1;
    else pane->flag &= ~0x1;
}

// L/R buttons flanking the plate; hidden during exclusive gimmick mode
static void WriteStylePrompts(LayoutUIControl* control, const Text::Info* info) {
    nw4r::lyt::Pane* left = control->layout.GetPaneByName("button_prompt_l");
    nw4r::lyt::Pane* right = control->layout.GetPaneByName("button_prompt_r");
    if(left == nullptr || right == nullptr) return;

    const bool locked = GetGimmickMode() == GIMMICK_EXCLUSIVE;
    SetPaneVisible(left, !locked);
    SetPaneVisible(right, !locked);
    if(locked) return;

    control->SetTextBoxMessage("button_prompt_l", UI::StatBars::StyleChangePromptBmg(0, 0), info);
    control->SetTextBoxMessage("button_prompt_r", UI::StatBars::StyleChangePromptBmg(0, 1), info);
}

static void WriteNamePlate(LayoutUIControl* control, u32 kartId, u8 style, const Text::Info* info) {
    control->SetMessage(BmgVehicleField(kartId, style, 0), info);
    const u32 author = BmgVehicleField(kartId, style, 2);
    control->SetTextBoxMessage("author_name", author, info);
    control->SetTextBoxMessage("shadow_auth", author, info);
    WriteStylePrompts(control, info);
}

void RefreshVehicleNamePlate(LayoutUIControl* control, u32 kartId, u8 style) {
    if(kartId >= VEHICLE_COUNT || !IsNamePlate(control)) return;
    WriteNamePlate(control, kartId, style, nullptr);
}

static void VehicleNameHook(LayoutUIControl* control, u32 bmgId, Text::Info* info) {
    if(!IsNamePlate(control)) return;
    const u32 kart = KartFromNameMsg(bmgId);
    if(kart >= VEHICLE_COUNT) return;
    WriteNamePlate(control, kart, playstyles[0], info);
}
kmCall(0x80846f5c, VehicleNameHook);

}//namespace CustomVehicles
}//namespace Pulsar
