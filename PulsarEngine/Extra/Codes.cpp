#include <kamek.hpp>
#include <MarioKartWii/Race/RaceData.hpp>
#include <MarioKartWii/Race/Raceinfo/Raceinfo.hpp>
#include <PulsarSystem.hpp>
#include <Settings/Settings.hpp>
#include <runtimeWrite.hpp>

namespace Pulsar {

    // Custom Points Distribution [Lanny]
    const u8 vsPoints[12] = {15, 13, 11, 9, 8, 7, 6, 5, 4, 3, 2, 1};

    static const u8* GetPointsRow(u32 unused, const u8 (*gameTable)[12]) {
        const RacedataScenario& scenario = Racedata::sInstance->racesScenario;
        switch (scenario.settings.gamemode) {
            case MODE_VS_RACE:
            case MODE_PRIVATE_VS:
                return vsPoints;
            default:
                return gameTable[scenario.playerCount - 1];
        }
    }
    kmWrite32(0x8052e990, 0x3a200000);  // li r17, 0: start at the first player
    kmCall(0x8052e9ac, GetPointsRow);
    kmWrite32(0x8052e9b0, 0x7c741b78);  // mr r20, r3: store the row

    // Instant Voting Roulette Decide [Ro] https://mariokartwii.com/showthread.php?tid=2123
    kmWrite32(0x80643BC4, 0x60000000);
    kmWrite32(0x80643C2C, 0x60000000);

    // Item Damage Type Modifier [CLF78, Skullface, Supastarrio] https://mariokartwii.com/showthread.php?tid=1638
    kmWrite32(0x80573188, 0x38600000); // Banana
    kmWrite32(0x805731CC, 0x38600009); // Bob-omb explosion
    kmWrite32(0x805731D8, 0x38600000); // Bob-omb spinout
    kmWrite32(0x805731B4, 0x38600002); // Blue Shell explosionk
    kmWrite32(0x805731C0, 0x38600000); // Blue Shell spinout
    kmWrite32(0x805733A4, 0x38600002); // Fake Item Box
    kmWrite32(0x805731A8, 0x38600002); // Green/Red Shell
    kmWrite32(0x805811A4, 0x3880000B); // POW Block
    kmWrite32(0x805808A4, 0x3880000A); // Shock
    kmWrite32(0x805808BC, 0x3880000A); // Thunder Cloud 

    // Use the Intended Mii Stats [B_squo] https://mariokartwii.com/showthread.php?tid=2250
    kmWrite8(0x80592163, 0x18);
    kmWrite8(0x80592143, 0xE8);

    // Remove Worldwide Option [Chadderz] https://mariokartwii.com/showthread.php?tid=994
    kmWrite16(0x8064B982, 0x0005);
    kmWrite32(0x8064BA10, 0x60000000);
    kmWrite32(0x8064BA38, 0x60000000);
    kmWrite32(0x8064BA50, 0x60000000);
    kmWrite32(0x8064BA5C, 0x60000000);
    kmWrite16(0x8064BC12, 0x0001);
    kmWrite16(0x8064BC3E, 0x0484);
    kmWrite16(0x8064BC4E, 0x10D7);
    kmWrite16(0x8064BCB6, 0x0484);
    kmWrite16(0x8064BCC2, 0x10D7);

    // Instant Squash Recovery [Nutmeg] https://mariokartwii.com/showthread.php?tid=176
    kmWrite32(0x8057982C, 0x38000000);

    // Replace Mushroom When No Item Available; Offline Only [Vega] https://mariokartwii.com/showthread.php?tid=2056
    kmWrite32(0x807BA194, 0x38000009);

    // Disable Item Poof [CLF78] https://mariokartwii.com/showthread.php?tid=1716
    kmWrite32(0x807965C0, 0x60000000);

    // Allow Mega in a Mega [Unnamed] https://mariokartwii.com/showthread.php?tid=1939
    kmWrite32(0x807BB764, 0x60000000);

    // Allow Pausing Before Race Starts [Sponge] https://mariokartwii.com/showthread.php?tid=2374
    kmWrite32(0x80856A28, 0x40810050);

    // Allow Looking Backwards During the Countdown [Gaberboo] https://mariokartwii.com/showthread.php?tid=2109
    kmWrite32(0x805A225C, 0x38800001);

    // Allow Looking Backwards During Respawn [Ro] https://mariokartwii.com/showthread.php?tid=2128
    kmWrite32(0x805A2284, 0x60000000);
    
    // Cones Don't Slow [LucioWins] https://mariokartwii.com/showthread.php?tid=2382
    kmWrite32(0x80573778, 0xD0230020);

    // Prediction Removal [Stebler] https://mariokartwii.com/showthread.php?tid=1929
    kmWrite32(0x80891B28, 0x3F800000);

    // WiiLink Compatibility for Wiimmfi Patched Games [mkwcat]
    kmWrite32(0x800EE3A0, 0x2C030000);
    kmWrite32(0x800ECAAC, 0x7C7E1B78);

    // Fix Offroad Affecting Star After Cannon Glitch [Ro] https://mariokartwii.com/showthread.php?tid=2307
    asmFunc FixOffroadAffectingStarAfterCannonGlitch() {
        ASM(
            nofralloc;
            andi. r11, r0, 0x80;
            andis. r12, r0, 0x8000;
            or. r0, r11, r12;
            blr;
        )
    }
    kmBranch(0x8057C3F8, FixOffroadAffectingStarAfterCannonGlitch);
    kmPatchExitPoint(FixOffroadAffectingStarAfterCannonGlitch, 0x8057C3FC);

    // Blue Shell Cooldown [Gaberboo] https://mariokartwii.com/showthread.php?tid=2180
    extern "C" void ItemHolderPlayer_useBlooper();
    asmFunc BlueShellCooldownHook() {
        ASM(
            nofralloc;
            lis r10, (ItemHolderPlayer_useBlooper + 0x17a)@ha;
            lhzu r9, (ItemHolderPlayer_useBlooper + 0x17a)@l(r10);
            lha r8, 0x4(r10);
            rlwinm r9, r9, 16, 0, 15;
            lwzx r7, r9, r8;
            li r10, 0x4b0;
            stw r10, 0x38(r7);
            stwu r1, -0x20(r1);
            blr;
        )
    }
    kmBranch(0x807AC634, BlueShellCooldownHook);
    kmPatchExitPoint(BlueShellCooldownHook, 0x807AC638);

    // Item Box Respawn Timer Modifier [Unnamed] https://mariokartwii.com/showthread.php?tid=2206
    asmFunc ItemBoxRespawnTimerModifier() {
        ASM(
            nofralloc;
            li r12, 0x69;
            stw r12, 0xb8(r27);
            stw r0, 0xb0(r27);
            blr;
        )
    }
    kmBranch(0x80828EDC, ItemBoxRespawnTimerModifier);
    kmPatchExitPoint(ItemBoxRespawnTimerModifier, 0x80828EE0);

    // Anti Lag/Late Start Online [Ro] https://mariokartwii.com/showthread.php?tid=2318
    extern "C" Racedata* sInstance__8Racedata;

    asmFunc AntiLagLateStartOnline() {
        ASM(
            nofralloc;
            lis r12, sInstance__8Racedata@ha;
            lwz r12, sInstance__8Racedata@l(r12);
            lwz r12, 0xB70(r12);
            cmpwi r12, 7;
            blt AntiLagLateStartOnlineEnd;
            li r3, 1;
        AntiLagLateStartOnlineEnd:
            cmpwi r3, 0;
            blr;
        )
    }
    kmBranch(0x80533430, AntiLagLateStartOnline);
    kmPatchExitPoint(AntiLagLateStartOnline, 0x80533434);

    // Fix OTT Item Drop [psq_lx]
    u32 fixOTTItemDrop(bool isTT){
        return System::sInstance->IsContext(PULSAR_MODE_OTT) || isTT;
    }
    kmBranch(0x80790e24, fixOTTItemDrop);

    // Nametag Size Modifier [Luis] https://mariokartwii.com/showthread.php?tid=88

    kmRuntimeUse(0x808a9d3c);

    void shouldDisableNametags() {
        f32* nametagSize = reinterpret_cast<f32*>(kmRuntimeAddr(0x808a9d3c));
        u8 nametagSetting = Settings::Mgr::Get().GetSettingValue(Settings::SETTINGSTYPE_RACE2, SETTINGRACE2_RADIO_NAMETAGS);
        u32 currentSectionId = SectionMgr::sInstance->curSection->sectionId;

        if(nametagSetting == RACE2SETTING_NAMETAGS_ENABLED){
            *nametagSize = 1.0f;
        } else if(nametagSetting == RACE2SETTING_NAMETAGS_DISABLED){
            *nametagSize = 0.0f; 
        } else if(nametagSetting == RACE2SETTING_NAMETAGS_TTDISABLED){
            *nametagSize = currentSectionId == SECTION_TT ? 0.0f : 1.0f;
        }
    }
    RaceLoadHook shouldDisableNametagsHook (shouldDisableNametags);

    // "Values Not Reset" Fix - Minimap Icons [B_squo] https://mariokartwii.com/showthread.php?tid=2595
    extern "C" f32 unfocusedScale;
    extern "C" f32 unfocusedShadowScale;
    asmFunc ResetMinimapIconScales() {
        ASM(
            nofralloc;
                lis r0, 0x3F19;    // Default value is 0.6
                ori r0, r0, 0x999A;
                lis r4, unfocusedScale@ha;
                stw r0, unfocusedScale@l(r4);

                lis r0, 0x3F26;    // Default value is 0.64999998
                ori r0, r0, 0x6666;
                lis r4, unfocusedShadowScale@ha;
                stw r0, unfocusedShadowScale@l(r4);
            blr;
        )
    }
    kmBranch(0x807ea2a8, ResetMinimapIconScales);
    kmPatchExitPoint(ResetMinimapIconScales, 0x807ea2ac);

    // Enhanced Race/Battle Pause Menu (TT Pause in VS/BT) [Ro] https://mariokartwii.com/showthread.php?tid=2533
    kmWrite32(0x8062C658, 0x38800019);  // create TT pause page in VS
    kmWrite32(0x8062C79C, 0x38800019);  // create TT pause page in BT
    kmWrite32(0x8062C8E0, 0x38800019);
    kmWrite32(0x80633970, 0x38600019);  // return TT pause page id (battle HUD)
    kmWrite32(0x80633A98, 0x38600019);  // return TT pause page id (VS HUD)
    kmWrite32(0x8083D618, 0x60000000);  // changing char no longer forces gamemode to TT
    kmWrite32(0x80858E38, 0x48000040);  // skip pause controller images
    kmWrite32(0x80859068, 0x48000808);  // skip pause controller images

    extern "C" SectionMgr* sInstance__10SectionMgr;

    asmFunc RedirectPauseMenuSections() {
        ASM(
            nofralloc;
            lis r6, sInstance__10SectionMgr@ha;
            lwz r3, sInstance__10SectionMgr@l(r6);
            lis r12, sInstance__8Racedata@ha;
            lwz r12, sInstance__8Racedata@l(r12);
            lwz r0, 0x1760(r12);        // menusScenario.settings.gamemode
            cmpwi r0, 2;                // MODE_TIME_TRIAL
            beq RedirectPauseMenuSections_End;
            cmpwi r4, 0x49;             // SECTION_SINGLE_P_TT_CHANGE_CHARA
            beq RedirectPauseMenuSections_DecRaceNum;
            cmpwi r4, 0x4A;             // SECTION_SINGLE_P_TT_CHANGE_COURSE
            bne RedirectPauseMenuSections_End;
            li r4, 0x4B;                // SECTION_SINGLE_P_VS_NEXT_RACE
            cmpwi r0, 1;                // MODE_VS_RACE
            beq RedirectPauseMenuSections_DecRaceNum;
            li r4, 0x4C;                // SECTION_SINGLE_P_BT_NEXT_BATTLE
        RedirectPauseMenuSections_DecRaceNum:
            lwz r6, 0x98(r3);           // SectionMgr::sectionParams
            lwz r31, 0x60(r6);          // vsRaceNumber
            subi r31, r31, 1;
            stw r31, 0x60(r6);
            li r31, 5;
            stw r31, 0x1764(r12);       // menusScenario.settings.gametype
        RedirectPauseMenuSections_End:
            mr r31, r5;
            blr;
        )
    }
    kmBranch(0x806024D8, RedirectPauseMenuSections);
    kmPatchExitPoint(RedirectPauseMenuSections, 0x806024DC);

    asmFunc FixPauseMenuBackModel() {
        ASM(
            nofralloc;
            li r4, 0;                   // original instruction: stop watch model
            lis r5, sInstance__8Racedata@ha;
            lwz r5, sInstance__8Racedata@l(r5);
            lwz r0, 0x1760(r5);
            cmpwi r0, 2;                // MODE_TIME_TRIAL
            beq FixPauseMenuBackModel_End;
            lbz r5, 0x34(r3);           // non-zero = not loading from pause
            cmpwi r5, 0;
            bne FixPauseMenuBackModel_End;
            li r4, 2;                   // VS: flag model
            cmpwi r0, 1;
            beq FixPauseMenuBackModel_End;
            li r4, 3;                   // BT: balloon model
        FixPauseMenuBackModel_End:
            blr;
        )
    }
    kmBranch(0x8084FAC4, FixPauseMenuBackModel);
    kmPatchExitPoint(FixPauseMenuBackModel, 0x8084FAC8);

    // Boost Priority Fix [psq_lx]
    asmFunc FixBoostPriority() {
        ASM(
            nofralloc;
            lfs f1, 0x14 (r3);
            lfsx f2, r7, r0;
            lfs f3, 0x18 (r3);
            lfsx f4, r6, r0;
            lfs f5, 0x20 (r3);
            fcmpu cr5, f0, f1;
            fcmpu cr6, f2, f3;
            fcmpu cr7, f4, f5;
            ble cr5, one;
            stfs f0, 0x14 (r3);
        one:
            ble cr6, two;
            stfs f2, 0x18 (r3);
        two:
            ble cr7, three;
            stfs f4, 0x20 (r3);
        three:
            blr;
        )
    }
    kmBranch(0x80588eb0, FixBoostPriority);
    kmPatchExitPoint(FixBoostPriority, 0x80588ec4);

    // Can Open Friend Room Without Any Friends Added [Ro] https://mariokartwii.com/showthread.php?tid=2571
    kmWrite32(0x8064d364, 0x38600001);

u8 itemboxes[] = {0x65, 0x76, 0xC9, 0xD4, 0xD5, 0xEE, 0x0};
    static bool IsItemBoxesOnMinimapEnabled() {
            return Settings::Mgr::Get().GetSettingValue(Settings::SETTINGSTYPE_RACE2, SETTINGRACE2_RADIO_ITEMBOXDISPLAY)
                    == RACE2SETTING_ITEMBOXDISPLAY_ENABLED;
    }
    // Show Item Boxes on Minimap [Ro] https://mariokartwii.com/showthread.php?tid=2469
    asmFunc ShowItemBoxesOnMinimap() {
        ASM(
            nofralloc;
            stwu sp, -0x80 (r1);
            stmw r3, 0x8 (r1);
            bl IsItemBoxesOnMinimapEnabled;
            cmpwi cr7, r3, 0;
            lmw r3, 0x8 (r1);
            addi r1, r1, 0x80;

            lhz r8, 2 (r7);
            lbz r11, 0xF (r7);
            beq cr7, end;

            lis r12, (itemboxes-1)@ha;
            addi r12, r12, (itemboxes-1)@l;

            loop:
            lbzu r0, 1 (r12);
            cmpwi r0, 0;
            beq end;

            isTargetObjectInTable:
            cmpw r5, r0;
            beq setObjectColor;

            nextTableObjID:
            b loop;

            setObjectColor:
            li r11, 0x7; //cyan

            setObjectSame:
            mr r5, r8;
            end:
            blr;
            )
    }
    kmWrite8(0x8088bff7, 0x01);
    kmBranch(0x8088c128, ShowItemBoxesOnMinimap);
    kmPatchExitPoint(ShowItemBoxesOnMinimap, 0x8088c12c);
    kmWrite32(0x8088c1a0, 0x7D655B78);

    // MKDS Star Character Animation [Ro] https://mariokartwii.com/showthread.php?tid=2288
    asmFunc MKDSStarCharacterAnimation() {
        ASM(
            nofralloc;
            lhz r0, 0xF6 (r31);

            lwz r12, 0 (r31);
            lwz r12, 4 (r12);
            lwz r12, 8 (r12);
            andis. r12, r12, 0x8000;
            beq end;

            li r0, 0x8;
            sth r0, 0xF6 (r31);

        end:
            blr;
        )
    }
    kmBranch(0x807CD2DC, MKDSStarCharacterAnimation);
    kmPatchExitPoint(MKDSStarCharacterAnimation, 0x807CD2E0);

    // Always Show Timer on Vote Screen [Chadderz] https://mariokartwii.com/showthread.php?tid=2356
    kmWrite32(0x80650254, 0x60000000);

    // Disable CPU Rubberbanding Effect [B_squo] https://mariokartwii.com/showthread.php?tid=2217
    kmWrite32(0x8057bD08, 0x38600000);
} // namespace Pulsar
