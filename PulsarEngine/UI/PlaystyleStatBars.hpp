#ifndef _PLAYSTYLESTATBARS_
#define _PLAYSTYLESTATBARS_

#include <kamek.hpp>
#include <MarioKartWii/System/Identifiers.hpp>

namespace Pulsar {
namespace UI {
namespace StatBars {

void RefreshGridBars(u8 hud, KartId hoveredKart);
KartId GetHoveredVehicle(u8 hud, KartId fallback);
u32 StyleChangePromptBmg(u8 hud, u32 side);
static const u8 PANE_FLAG_VISIBLE = 0x1;

}//namespace StatBars
}//namespace UI
}//namespace Pulsar

#endif
