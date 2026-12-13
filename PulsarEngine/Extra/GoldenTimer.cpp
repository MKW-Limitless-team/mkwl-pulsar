#include <kamek.hpp>

namespace Pulsar {

// Golden Mushroom Timer Bar [Ro] https://mariokartwii.com/showthread.php?tid=2828
extern "C" void* sInstance__10SectionMgr;
extern "C" void* GetPaneByName__10BaseLayoutCFPCc(void*, const char*);

static const char kGoldenWindow[] = "golden_window";
static const char kHilightNext[] = "hilight_next";
static const float kBarValues[] = {450.0f, -18.125f, -26.125f, 1.0f};

asmFunc GoldenMushroomTimerBar() {
    ASM(
        nofralloc;
        stwu sp, -0x80(sp);
        stmw r3, 8(sp);

        lis r12, sInstance__10SectionMgr@ha;
        lwz r12, sInstance__10SectionMgr@l(r12);
        lwz r12, 0(r12);
        lbz r12, 0x389(r12);
        cmpwi r12, 0;
        bne end;

        mr r31, r3;

        addi r3, r28, 0xA8;
        lis r12, kGoldenWindow@h;
        ori r12, r12, kGoldenWindow@l;
        mr r4, r12;
        lis r12, GetPaneByName__10BaseLayoutCFPCc@h;
        ori r12, r12, GetPaneByName__10BaseLayoutCFPCc@l;
        mtctr r12;
        bctrl;
        cmpwi r3, 0;
        beq end;

        mr r29, r3;

        lis r12, kHilightNext@h;
        ori r12, r12, kHilightNext@l;
        mr r4, r12;
        addi r3, r28, 0xA8;
        lis r12, GetPaneByName__10BaseLayoutCFPCc@h;
        ori r12, r12, GetPaneByName__10BaseLayoutCFPCc@l;
        mtctr r12;
        bctrl;

        lis r12, kBarValues@h;
        ori r12, r12, kBarValues@l;
        mr r11, r12;

        lwz r0, 0xD8(r3);
        stw r0, 0xD8(r29);
        stw r0, 0x2BC(r29);

        lwz r0, 0xDC(r3);
        stw r0, 0xDC(r29);
        stw r0, 0x2C0(r29);

        lwz r0, 0xE0(r3);
        stw r0, 0xE0(r29);
        stw r0, 0x2C4(r29);

        lwz r0, 0xE4(r3);
        stw r0, 0xE4(r29);
        stw r0, 0x2C8(r29);

        li r0, 0;

        lwz r12, 0(r31);
        lwz r12, 4(r12);
        lwz r12, 0x14(r12);
        andi. r12, r12, 0x8;
        bne end;

        lfs f0, 0(r11);
        lfs f1, 4(r11);

        lwz r12, 0x8C(r31);
        cmpwi r12, 0xA;
        bne storeHeightAndTimer;

        lfs f2, 8(r11);
        lfs f1, 0x30(r29);
        fcmpo cr0, f1, f2;
        ble setDefaultBarTimer;

        lfs f2, 0xC(r11);
        fsubs f1, f1, f2;

    setDefaultBarTimer:
        lha r0, 0xAA(r31);
        cmpwi r0, 0;
        beq setVisible;

        lfd f0, 0x118(r30);
        stfd f0, 0x7C(sp);
        stw r0, 0x80(sp);
        lfd f2, 0x7C(sp);
        fsub f0, f2, f0;
        frsp f0, f0;

    setVisible:
        li r0, 1;

    storeHeightAndTimer:
        stfs f0, 0x230(r29);
        stfs f1, 0x30(r29);

    storeVisibility:
        stb r0, 0xBB(r29);

    end:
        lmw r3, 8(sp);
        addi sp, sp, 0x80;
        lwz r0, 0x58(r3);
        blr;
    )
}

kmBranch(0x807EEFBC, GoldenMushroomTimerBar);
kmPatchExitPoint(GoldenMushroomTimerBar, 0x807EEFC0);

} // namespace Pulsar
