#include <UI/CustomVehicles/MenuStyleMessage.hpp>
#include <UI/CustomVehicles/StyleArchives.hpp>
#include <UI/UI.hpp>
#include <MarioKartWii/UI/Section/SectionMgr.hpp>
#include <MarioKartWii/UI/Page/Page.hpp>
#include <MarioKartWii/UI/Page/Other/Message.hpp>
#include <UI/PlaystyleStatBars.hpp>

namespace Pulsar {
namespace CustomVehicles {

// Button used to open the vehicle info message box, indexed by ControllerType
struct StartButton {
    u16 button;
};
static const StartButton START_BUTTONS[4] = {
    {WPAD::WPAD_BUTTON_PLUS},    // WHEEL
    {WPAD::WPAD_BUTTON_PLUS},    // NUNCHUCK
    {WPAD::WPAD_CL_BUTTON_PLUS}, // CLASSIC
    {PAD::PAD_BUTTON_START},     // GCN
};

static u16 messageBoxHeld = 0;
static bool messageBoxShowing = false;

// BMG Information ID for a kart+style: BMG_VEHICLE_STYLE_BASE + (kartId + style*VEHICLE_COUNT)*0x10 + 3
static u32 BmgVehicleInfo(u32 kartId, u8 style) {
    return UI::BMG_VEHICLE_STYLE_BASE + (kartId + style * VEHICLE_COUNT) * 0x10 + 3;
}

static ControllerType ControllerForHud(const SectionMgr& mgr, u8 hud) {
    if(hud >= 4) return GCN;
    const Input::RealControllerHolder* holder = mgr.pad.padInfos[hud].controllerHolder;
    if(holder == nullptr || holder->curController == nullptr) return GCN;
    const ControllerType type = holder->curController->GetType();
    return type <= GCN ? type : GCN;
}

static void EnsureMessageBoxPage(SectionMgr* mgr) {
    if(mgr == nullptr || mgr->curSection == nullptr) return;
    Pages::MessageBoxTransparent* existing = mgr->curSection->Get<Pages::MessageBoxTransparent>();
    if(existing != nullptr) return;
    UI::ExpSection* section = UI::ExpSection::GetSection();
    if(section != nullptr) {
        UI::ExpSection::CreateAndInitPage(*section, PAGE_MESSAGE_BOX_TRANSPARENT);
    }
}

static void ShowVehicleInfoMessage(SectionMgr* mgr, u32 kartId, u8 style) {
    if(mgr == nullptr || mgr->curSection == nullptr) return;
    EnsureMessageBoxPage(mgr);
    Pages::MessageBoxTransparent* msgBox = mgr->curSection->Get<Pages::MessageBoxTransparent>();
    if(msgBox == nullptr) return;

    msgBox->Reset();
    msgBox->SetMessageWindowText(BmgVehicleInfo(kartId, style), nullptr);

    UI::ExpSection* section = UI::ExpSection::GetSection();
    if(section != nullptr) {
        UI::ExpSection::AddPageLayer(*section, PAGE_MESSAGE_BOX_TRANSPARENT);
        messageBoxShowing = true;
    }
}

void MenuStyleMessageUpdate() {
    const SectionMgr* mgr = SectionMgr::sInstance;
    if(mgr == nullptr || mgr->curSection == nullptr || mgr->sectionParams == nullptr) return;

    // Single player only
    if(mgr->sectionParams->localPlayerCount >= 2) return;

    Page* top = mgr->curSection->GetTopLayerPage();
    if(top == nullptr) return;

    // Only on kart select pages
    if(top->pageId != PAGE_KART_SELECT && top->pageId != PAGE_MULTIPLAYER_KART_SELECT) return;
    if(top->currentState != STATE_ACTIVE || top->updateState) return;

    // Track message box dismissal: pressing A returns to the page underneath
    if(messageBoxShowing) {
        Pages::MessageBoxTransparent* msgBox = mgr->curSection->Get<Pages::MessageBoxTransparent>();
        if(msgBox != nullptr &&
           (msgBox->currentState == STATE_EXITING ||
            msgBox->currentState == STATE_EXITED)) {
            Section* section = const_cast<Section*>(mgr->curSection);
            if(section->layerCount > 0) {
                section->activePages[section->layerCount - 1] = nullptr;
                section->layerCount--;
            }
            messageBoxShowing = false;
        }
    }

    Input::RealControllerHolder* holder = mgr->pad.padInfos[0].controllerHolder;
    if(holder == nullptr || holder->curController == nullptr) return;

    const u16 inputs = holder->inputStates[0].buttonRaw;
    const ControllerType type = ControllerForHud(*mgr, 0);
    const u16 startButton = START_BUTTONS[type].button;

    const u16 pressed = static_cast<u16>(inputs & ~messageBoxHeld);
    messageBoxHeld = static_cast<u16>(inputs);

    if((pressed & startButton) == 0) return;

    // Eat the button so the game's own menu pipeline does not also act on it
    holder->inputStates[0].buttonRaw &= static_cast<u16>(~startButton);
    holder->uiinputStates[0].rawButtons &= static_cast<u16>(~startButton);

    const u32 kart = UI::StatBars::GetHoveredVehicle(0, mgr->sectionParams->karts[0]);
    if(kart >= VEHICLE_COUNT) return;

    ShowVehicleInfoMessage(const_cast<SectionMgr*>(mgr), kart, playstyles[0]);
}

}//namespace CustomVehicles
}//namespace Pulsar
