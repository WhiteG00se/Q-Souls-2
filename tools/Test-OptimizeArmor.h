#pragma once

static BYTE optMockEquip[0x40];
static BYTE optMockStats[0x120];
static BYTE optMockFrontend[0x20];
static int optEquippedSlots[4];
static int optRefreshCalls, optClearCalls, optConfirmSoundCalls, optErrorSoundCalls;
static BYTE optHelpOpen, optEquipActive;

static BYTE optMockStatus[0x20];
static void *optMakePair(void *playerRef, void **pair)
{
    if (!playerRef || !*(void **)playerRef) abort();
    pair[0] = optMockStatus;
    pair[1] = optMockEquip;
    return pair;
}
static BYTE optIsActive(BYTE *equipTop) { (void)equipTop; return optEquipActive; }
static BYTE optIsHelpOpen(BYTE *frontend) { (void)frontend; return optHelpOpen; }
static BYTE *optGetStats(BYTE *frontend) { (void)frontend; return optMockStats; }
static float optWeightZero(void *eq) { (void)eq; return 0.0f; }
static float optWeightTen(void *eq) { (void)eq; return 10.0f; }
static BYTE *optBuildStatus(void **pair, BYTE *out)
{
    if (pair[0] != optMockStatus || pair[1] != optMockEquip) abort();
    *(float *)(out + 0x1c) = 70.0f; // maxLoad = 70 -> 50% = 35, currentWeight = 10 -> budget = 25.
    return out;
}
static void optGetReqs(const ArmorItemRef *ref, int req[4])
{
    req[0] = ref->uid == 102 ? 99 : 10; // uid 102 requires 99 STR -> skipped
    req[1] = req[2] = req[3] = 0;
}
static void *optGetInfo(const ArmorItemRef *ref, BYTE *info)
{
    memset(info, 0, 0xb0);
    info[0xac] = 1;
    *(float *)(info + 0x8c) = ref->uid == 101 ? 0.0f : 50.0f; // uid 101 is broken -> skipped
    if (ref->uid == 100) { *(float *)(info + 0x00) = 500.0f; *(float *)(info + 0x94) = 1.0f; } // Symbol of Avarice would win if not excluded
    if (ref->uid == 101) { *(float *)(info + 0x00) = 500.0f; *(float *)(info + 0x94) = 2.0f; }
    if (ref->uid == 102) { *(float *)(info + 0x00) = 500.0f; *(float *)(info + 0x94) = 2.0f; }
    if (ref->uid == 103) { *(float *)(info + 0x00) = 60.0f; *(float *)(info + 0x18) = 20.0f; *(float *)(info + 0x94) = 5.0f; }
    if (ref->uid == 104) { *(float *)(info + 0x00) = 200.0f; *(float *)(info + 0x94) = 15.0f; }
    if (ref->uid == 105) { *(float *)(info + 0x00) = 80.0f; *(float *)(info + 0x34) = 15.0f; *(float *)(info + 0x94) = 10.0f; }
    if (ref->uid == 106) { *(float *)(info + 0x00) = 70.0f; *(float *)(info + 0x94) = 11.0f; } // 5+10+11=26 only fits with the Penal Mask (25 + 50% of 2.1)
    return info;
}
static void optEquipSlot(BYTE *inventory, int slot, BYTE *bagSlotPtr)
{
    (void)inventory;
    if (slot >= 6 && slot <= 9) optEquippedSlots[slot - 6] = *(uint16_t *)(bagSlotPtr + 0x1c);
}
static struct { void **vtable; void *texture; } optIcons[4];
static BYTE optStaleTexture;
static void optSetTexture(BYTE *icon, void *texture, int name, int layer)
{
    if (name || layer != 1) abort();
    ((void **)icon)[1] = texture;
}
static void optRefreshTop(BYTE *equipTop)
{
    // Only the filled head, arms and legs slots drop their freed icon, and before the refresh shows them.
    for (int s = 0; s < 4; ++s) if (!optIcons[s].texture != (s != 1)) abort();
    if (equipTop && equipTop[0x52a] == 1) ++optRefreshCalls;
}
static void optClearPreview(BYTE *sub, const ArmorItemRef *ref) { (void)sub; if (ref->uid == 0xffff) ++optClearCalls; }
static void optInitSound(BYTE *buf, int id) { *(int *)buf = id; }
static void optPlayConfirm(BYTE *buf) { if (*(int *)buf == ScholarConfirmSound) ++optConfirmSoundCalls; }
static void optPlayError(uint64_t code) { if ((uint32_t)code == ScholarErrorSound) ++optErrorSoundCalls; }

static int testOptimizeArmorEndToEnd(void)
{
    enum { ImageSize = 0x1617000 };
    static _Alignas(16) BYTE optBag[0x25a00];
    static _Alignas(8) BYTE manager[0x2300], links[2][0x18], inv[0x18], player[0x4a0], equipTop[0x2010];
    static void *topVt[0x60 / 8] = {0};
    memset(optBag, 0, sizeof(optBag));
    memset(manager, 0, sizeof(manager));
    memset(equipTop, 0, sizeof(equipTop));
    topVt[0x48 / 8] = (void *)optIsActive;
    *(void **)equipTop = topVt;

    static _Alignas(8) BYTE scene[0x7428 + 0x24*0x58];
    static void *iconVt[0xe8 / 8];
    iconVt[0xe0 / 8] = (void *)optSetTexture;
    *(BYTE **)(equipTop + 0xd0) = scene;
    for (int s = 0; s < 4; ++s) {
        optIcons[s].vtable = iconVt;
        optIcons[s].texture = &optStaleTexture;
        *(void **)(scene + 0x7428 + (0x20 + s)*0x58 + 0x20) = &optIcons[s];
    }

    BYTE *saved = scholarBase;
    scholarBase = VirtualAlloc(NULL, ImageSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    CHECK(scholarBase);
    testJump(0x4ffb20, optGetStats);
    testJump(0x500770, optIsHelpOpen);
    testJump(0x1009f0, optMakePair);
    testJump(0x101010, optBuildStatus);
    testJump(0x34b390, optWeightTen);
    testJump(0x34b2e0, optWeightZero);
    testJump(0x34b340, optWeightZero);
    testJump(0x380b0, optGetReqs);
    testJump(0x35190, optGetInfo);
    testJump(0x1ac510, optEquipSlot);
    testJump(0x97150, optRefreshTop);
    testJump(0x8f7c0, optClearPreview);
    testJump(0x40e70, optInitSound);
    testJump(0xafe4a0, optPlayConfirm);
    testJump(0x40f90, optPlayError);

    *(BYTE **)(scholarBase + 0x16148f0) = manager;
    *(BYTE **)(manager + 0xa8) = links[0];
    *(BYTE **)(links[0] + 0x10) = inv;
    *(BYTE **)(inv + 0x10) = links[1];
    *(BYTE **)(links[1] + 0x10) = optBag;
    *(BYTE **)(manager + 0xd0) = player;
    *(BYTE **)(manager + 0x22e0) = optMockFrontend;
    *(int *)(optMockStats + 0xc0) = 20; // STR = 20

    // Populate carried armor: Symbol of Avarice (head), broken helm, high-STR helm, Penal Mask, chest (slot occupied!), gauntlets, heavy legs.
    const struct { int idx, id; BYTE cat; uint16_t uid; } items[] = {
        {0, 21710100, 2, 100},
        {1, 20000001, 2, 101},
        {2, 20000002, 2, 102},
        {3, 26260100, 2, 103},
        {4, 20000004, 3, 104},
        {5, 20000005, 4, 105},
        {6, 20000006, 5, 106}
    };
    for (size_t i = 0; i < ARRAYSIZE(items); ++i) {
        BYTE *s = bagSlot(optBag, items[i].idx);
        *(int *)(s + 0x14) = items[i].id;
        *(uint16_t *)(s + 0x1c) = items[i].uid;
        s[0x1e] = items[i].cat;
    }
    // Mark chest slot (7) as already occupied!
    ((BYTE **)(optBag + 0x25830))[7] = bagSlot(optBag, 4);

    for (int i = 0; i < 4; ++i) optEquippedSlots[i] = -1;
    optRefreshCalls = optClearCalls = optConfirmSoundCalls = optErrorSoundCalls = 0;
    optEquipActive = 1; optHelpOpen = 0;

    onEquipHelp(equipTop);
    CHECK(optEquippedSlots[0] == 103 && optEquippedSlots[1] == -1 && optEquippedSlots[2] == 105 && optEquippedSlots[3] == 106);
    CHECK(optRefreshCalls == 1 && optClearCalls == 1 && optConfirmSoundCalls == 1 && optErrorSoundCalls == 0);

    // When all 4 slots are filled, plays error sound without changing anything.
    for (int s = 6; s <= 9; ++s) ((BYTE **)(optBag + 0x25830))[s] = bagSlot(optBag, 3);
    onEquipHelp(equipTop);
    CHECK(optErrorSoundCalls == 1 && optConfirmSoundCalls == 1);

    // When help overlay is already open, ignores SELECT.
    optHelpOpen = 1;
    onEquipHelp(equipTop);
    CHECK(optErrorSoundCalls == 1);

    VirtualFree(scholarBase, 0, MEM_RELEASE);
    scholarBase = saved;
    return 0;
}
