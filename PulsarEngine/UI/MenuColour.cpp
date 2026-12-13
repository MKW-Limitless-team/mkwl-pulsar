#include <UI/MenuColour.hpp>
#include <UI/RaceHUDColour.hpp>
#include <Settings/UI/SettingsPanel.hpp>
#include <MarioKartWii/UI/Section/SectionMgr.hpp>
#include <MarioKartWii/UI/Page/Page.hpp>
#include <core/nw4r/lyt/Material.hpp>
#include <core/nw4r/lyt/Picture.hpp>
#include <runtimeWrite.hpp>

namespace Pulsar {
namespace UI {

// Picture::DrawSelf passes this array to GX; it sits at this offset in the pane
static const u32 kVertexColoursOffset = 0xD8;

// Full gradient treatment: every fuchi* pane except the vanilla base pane fuchi_black.
static bool IsFullThemePane(const char* name) {
    if (strcmp(name, "fuchi_black") == 0) return false;
    return strstr(name, "fuchi") != nullptr;
}

// A name plate's plate pane is named black_parts_t and lives under a pane named
// mii_name_null. Other black_parts_t panes (WFC vote/team-confirm/member-confirm)
// stay vanilla.
static bool IsNamePlate(const nw4r::lyt::Picture* picture) {
    const nw4r::lyt::Pane* parent = picture->parent; // Pane at +0xC
    while (parent != nullptr) {
        if (strcmp(parent->name, "mii_name_null") == 0) return true;
        parent = parent->parent;
    }
    return false;
}

// Name plate base pane: material neutralised (per-player tint from init), but no
// vertex gradient; the pane keeps its own baked shading so it looks like a plate.
static bool IsNamePlateBase(const nw4r::lyt::Picture* picture) {
    if (strcmp(picture->name, "black_parts_t") != 0) return false;
    return IsNamePlate(picture);
}

// Glint overlays black_parts_t_00 / black_parts_t_01 inside a name plate: material
// tev cleared so the per-player glint tint written at init by CharaName::InitSelf
// cannot show through. Vertex colours stay vanilla.
static bool IsNamePlateGlint(const nw4r::lyt::Picture* picture) {
    if (strncmp(picture->name, "black_parts_t_", 14) != 0) return false;
    return IsNamePlate(picture);
}

static void GetThemeGradient(u32& startColour, u32& endColour, RaceHUDColour::Direction& direction) {
    SectionMgr* mgr = SectionMgr::sInstance;
    if (mgr == nullptr) {
        RaceHUDColour::GetCurrentGradient(startColour, endColour, direction);
        return;
    }
    const Section* section = mgr->curSection;
    if (section == nullptr) {
        RaceHUDColour::GetCurrentGradient(startColour, endColour, direction);
        return;
    }
    const Page* page = section->GetTopLayerPage();
    if (page != nullptr && page->pageId == PULPAGE_SETTINGS) {
        const SettingsPanel* panel = static_cast<const SettingsPanel*>(page);
        if (panel->GetLiveThemeGradient(startColour, endColour, direction)) return;
    }
    RaceHUDColour::GetCurrentGradient(startColour, endColour, direction);
}

static void SetGradient(nw4r::ut::Color* colours, u32 startColour, u32 endColour,
                        RaceHUDColour::Direction direction) {
    u32 gradient[4];
    switch (direction) {
    case RaceHUDColour::Direction_Vertical:
        gradient[0] = startColour;
        gradient[1] = startColour;
        gradient[2] = endColour;
        gradient[3] = endColour;
        break;
    case RaceHUDColour::Direction_Horizontal:
        gradient[0] = startColour;
        gradient[1] = endColour;
        gradient[2] = startColour;
        gradient[3] = endColour;
        break;
    case RaceHUDColour::Direction_Diagonal:
        gradient[0] = startColour;
        gradient[1] = endColour;
        gradient[2] = endColour;
        gradient[3] = startColour;
        break;
    default:
        gradient[0] = startColour;
        gradient[1] = startColour;
        gradient[2] = startColour;
        gradient[3] = startColour;
        break;
    }
    u32* packed = reinterpret_cast<u32*>(colours);
    for (u32 i = 0; i < 4; ++i) {
        packed[i] = (gradient[i] & 0xFFFFFF00) | (packed[i] & 0xFF);
    }
}

// Stop the material's own colours tinting the vertex gradient
static void SetMaterialWhite(nw4r::lyt::Material* material) {
    if (material == nullptr) return;
    material->tevColours[0].r = 0xFF; material->tevColours[0].g = 0xFF; material->tevColours[0].b = 0xFF;
    material->tevColours[1].r = 0xFF; material->tevColours[1].g = 0xFF; material->tevColours[1].b = 0xFF;
    material->tevColours[2].r = 0xFF; material->tevColours[2].g = 0xFF; material->tevColours[2].b = 0xFF;
}

void MenuColour::ApplyPictureTheme(nw4r::lyt::Picture* picture) {
    if (!Settings::Mgr::IsCreated() || RaceHUDColour::IsSplitscreen()) return;
    if (!picture->name) return;

    const char* name = picture->name;

    if (IsFullThemePane(name)) {
        u32 startColour, endColour;
        RaceHUDColour::Direction direction;
        GetThemeGradient(startColour, endColour, direction);
        SetGradient(picture->vertexColours, startColour, endColour, direction);
        SetMaterialWhite(picture->material);
        return;
    }

    if (IsNamePlateGlint(picture)) {
        // Neutralise the material so the per-player glint tint from init cannot
        // show through. Vertex colours stay vanilla.
        SetMaterialWhite(picture->material);
        return;
    }

    if (IsNamePlateBase(picture)) {
        // Name plate base pane: apply the theme gradient (vertex colours) and
        // neutralise material tev so the per-player tint from init cannot show
        // through.
        u32 startColour, endColour;
        RaceHUDColour::Direction direction;
        GetThemeGradient(startColour, endColour, direction);
        SetGradient(picture->vertexColours, startColour, endColour, direction);
        SetMaterialWhite(picture->material);
        return;
    }
}

typedef u32 (*IsModulateVertexColorFunc)(nw4r::ut::Color* colours, u8 alpha);
kmRuntimeUse(0x80084610);

static u32 ThemePictureDraw(nw4r::ut::Color* vertexColours, u8 alpha) {
    nw4r::lyt::Picture* picture = reinterpret_cast<nw4r::lyt::Picture*>(
        reinterpret_cast<char*>(vertexColours) - kVertexColoursOffset);
    MenuColour::ApplyPictureTheme(picture);
    return reinterpret_cast<IsModulateVertexColorFunc>(kmRuntimeAddr(0x80084610))(vertexColours, alpha);
}
kmCall(0x8007B268, ThemePictureDraw);

}//namespace UI
}//namespace Pulsar
