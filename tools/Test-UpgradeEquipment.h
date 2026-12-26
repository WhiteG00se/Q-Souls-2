#pragma once

static _Alignas(8) BYTE upgradeBag[0x28 + BagSlots * BagSlotSize];
static int upgradeCalls;

static void testSetReinforce(BYTE *bag, BYTE *slot, BYTE level)
{
    if (bag != upgradeBag || level > 10) abort();
    slot[0x25] = (BYTE)((slot[0x25] & 0xf0) | (level & 15));
    ++upgradeCalls;
}

static size_t buildParam(BYTE *buf, const char *name, size_t rowSize, size_t count, const unsigned *ids)
{
    size_t start = 64 + 24 * count;
    memset(buf, 0, start + rowSize * count);
    buf[10] = (BYTE)count;
    buf[11] = (BYTE)(count >> 8);
    buf[0x2d] = 4;
    strcpy((char *)buf + 12, name);
    for (size_t i = 0; i < count; ++i) {
        *(DWORD *)(buf + 64 + 24 * i) = ids[i];
        *(DWORD *)(buf + 72 + 24 * i) = (DWORD)(start + rowSize * i);
    }
    return start + rowSize * count;
}

static int testUpgradeEquipment(void)
{
    enum {
        MatShard = 60950000, MatTwinkling = 60980000, MatBone = 60990000, MatFireSeed = 60995000,
        Worn = 2, Stored = 4, ImageSize = 0x1617000
    };
    static BYTE tableBuf[32768];

    // 1. ITEM_PARAM (intentionally unsorted to test sorting): weapons, Broken Santier's, armor, unupgradeable.
    const unsigned itemIds[] = {2000, 1000, 3251000, 3000, 4000, 5000, 5001, 6000, 7000, 8000, 9000};
    const int itemWep[]      = { 200,  100,     325,  300,  400,  500,  501,  600,    0,    0,    0};
    const int itemArm[]      = {   0,    0,       0,    0,    0,    0,    0,    0,  700,  800,  900};
    size_t sz = buildParam(tableBuf, "ITEM_PARAM", ItemRow, ARRAYSIZE(itemIds), itemIds);
    size_t start = 64 + 24 * ARRAYSIZE(itemIds);
    for (size_t i = 0; i < ARRAYSIZE(itemIds); ++i) {
        memcpy(tableBuf + start + i * ItemRow + 0x14, &itemWep[i], 4);
        memcpy(tableBuf + start + i * ItemRow + 0x18, &itemArm[i], 4);
    }
    captureUpgradeParam(tableBuf, sz);

    // 2. WEAPON_PARAM
    const unsigned wepIds[] = {100, 200, 300, 325, 400, 500, 501, 600};
    const int wepReinf[]    = {10,  10,  20,  20,  30,  40,  40,  50};
    sz = buildParam(tableBuf, "WEAPON_PARAM", UpgradeWeaponRow, ARRAYSIZE(wepIds), wepIds);
    start = 64 + 24 * ARRAYSIZE(wepIds);
    for (size_t i = 0; i < ARRAYSIZE(wepIds); ++i)
        memcpy(tableBuf + start + i * UpgradeWeaponRow + 0x08, &wepReinf[i], 4);
    captureUpgradeParam(tableBuf, sz);

    // 3. ARMOR_PARAM
    const unsigned armIds[] = {700, 800, 900};
    const int armReinf[]    = {70,  80,  90};
    sz = buildParam(tableBuf, "ARMOR_PARAM", UpgradeArmorRow, ARRAYSIZE(armIds), armIds);
    start = 64 + 24 * ARRAYSIZE(armIds);
    for (size_t i = 0; i < ARRAYSIZE(armIds); ++i)
        memcpy(tableBuf + start + i * UpgradeArmorRow + 0x18, &armReinf[i], 4);
    captureUpgradeParam(tableBuf, sz);

    // 4. WEAPON_REINFORCE_PARAM (10=Regular +10, 20=Twinkling +5, 30=DragonBone +5, 40=FireSeed +10, 50=Unupgradeable)
    const unsigned wrIds[] = {10, 20, 30, 40, 50};
    const int wrMax[]      = {10,  5,  5, 10,  0};
    const int wrCost[]     = { 1,  2,  3,  4,  0};
    sz = buildParam(tableBuf, "WEAPON_REINFORCE_PARAM", ReinforceRow, ARRAYSIZE(wrIds), wrIds);
    start = 64 + 24 * ARRAYSIZE(wrIds);
    for (size_t i = 0; i < ARRAYSIZE(wrIds); ++i) {
        memcpy(tableBuf + start + i * ReinforceRow + 0x48, &wrMax[i], 4);
        memcpy(tableBuf + start + i * ReinforceRow + 0xf0, &wrCost[i], 4);
    }
    captureUpgradeParam(tableBuf, sz);

    // 5. ARMOR_REINFORCE_PARAM (70=Regular +10, 80=Twinkling +5, 90=Unupgradeable cost=5 with 0 amount)
    const unsigned arIds[] = {70, 80, 90};
    const int arMax[]      = {10,  5,  5};
    const int arCost[]     = { 1,  2,  5};
    sz = buildParam(tableBuf, "ARMOR_REINFORCE_PARAM", UpgradeArmorReinforceRow, ARRAYSIZE(arIds), arIds);
    start = 64 + 24 * ARRAYSIZE(arIds);
    for (size_t i = 0; i < ARRAYSIZE(arIds); ++i) {
        memcpy(tableBuf + start + i * UpgradeArmorReinforceRow + 0x60, &arMax[i], 4);
        memcpy(tableBuf + start + i * UpgradeArmorReinforceRow + 0x70, &arCost[i], 4);
    }
    captureUpgradeParam(tableBuf, sz);

    // 6. REINFORCE_COST_PARAM
    const unsigned costIds[] = {1, 2, 3, 4, 5};
    const int costMat[]      = {MatShard, MatTwinkling, MatBone, MatFireSeed, MatShard};
    const WORD costAmt[]     = {1, 1, 1, 1, 0}; // cost 5 has 0 amount -> unupgradeable
    sz = buildParam(tableBuf, "REINFORCE_COST_PARAM", UpgradeCostRow, ARRAYSIZE(costIds), costIds);
    start = 64 + 24 * ARRAYSIZE(costIds);
    for (size_t i = 0; i < ARRAYSIZE(costIds); ++i) {
        memcpy(tableBuf + start + i * UpgradeCostRow + 0x28, &costMat[i], 4);
        memcpy(tableBuf + start + i * UpgradeCostRow + 0x50, &costAmt[i], 2);
    }
    captureUpgradeParam(tableBuf, sz);

    static const struct { int id; BYTE cat, flags, lv, inf, state, expected; } items[] = {
        {1000, BagWeapon, Worn, 0x36, 0, 0, 0x36},    // 0: Regular +6 (highest Regular; upper nibble 0x30 preserved)
        {2000, BagWeapon, 0, 0x21, 3, 0, 0x26},       // 1: Regular infused +1 -> +6 (upper nibble & infusion kept)
        {7000, 2, Worn, 2, 0, 0, 6},                  // 2: Regular armor +2 -> +6
        {3000, BagWeapon, 0, 3, 0, 0, 3},             // 3: Twinkling +3 (highest Twinkling)
        {3251000, BagWeapon, 0, 0, 1, 0, 3},          // 4: Broken Santier's Spear (Twinkling) +0 -> +3
        {8000, 3, 0, 1, 0, 0, 3},                     // 5: Twinkling armor +1 -> +3
        {4000, BagWeapon, 0, 2, 0, 0, 2},             // 6: Dragon Bone +2 (only boss weapon, stays +2)
        {5000, BagWeapon, 0, 7, 0, 0, 7},             // 7: Pyromancy Flame +7 (highest Fire Seed)
        {5001, BagWeapon, 0, 0, 0, 0, 7},             // 8: Dark Pyromancy Flame +0 -> +7
        {6000, BagWeapon, 0, 0, 0, 0, 0},             // 9: Unupgradeable weapon (max 0)
        {9000, 4, 0, 0, 0, 0, 0},                     // 10: Unupgradeable armor (cost amount 0)
        {1000, BagWeapon, Stored, 10, 0, 0, 10},      // 11: Stored +10 in Item Box (must NOT raise carried pool!)
        {2000, BagWeapon, Stored, 0, 0, 0, 0},        // 12: Stored +0 in Item Box (must NOT be upgraded!)
        {2000, BagWeapon, 0, 9, 0, 1, 9},             // 13: Special state slot[0x10]=1 (ignored)
        {1000, 6, 0, 10, 0, 0, 10}                    // 14: Non-equipment category (ignored)
    };
    enum { Count = ARRAYSIZE(items), Spacing = BagSlots / Count };
    static _Alignas(8) BYTE links[3][0x18], manager[0xd8];
    BYTE *image = scholarBase;
    scholarBase = VirtualAlloc(NULL, ImageSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    CHECK(scholarBase);
    testJump(0x1b68a0, testSetReinforce);
    upgradeEquipment(); // No character loaded.
    *(BYTE **)(scholarBase + 0x16148f0) = manager;
    *(BYTE **)(manager + 0xa8) = links[0];
    *(BYTE **)(links[0] + 0x10) = links[1];
    *(BYTE **)(links[1] + 0x10) = links[2];
    *(BYTE **)(links[2] + 0x10) = upgradeBag;
    memset(upgradeBag, 0, sizeof(upgradeBag));
    for (int i = 0; i < Count; ++i) {
        BYTE *slot = bagSlot(upgradeBag, i * Spacing);
        *(int *)(slot + 0x14) = items[i].id;
        slot[0x10] = items[i].state;
        slot[0x1e] = items[i].cat;
        slot[0x1f] = items[i].flags;
        slot[0x25] = items[i].lv;
        slot[0x26] = items[i].inf;
    }
    upgradeCalls = 0;
    CHECK(upgradeableItems(FALSE) == 5 && !upgradeCalls && (bagSlot(upgradeBag, Spacing)[0x25] & 15) == 1);
    upgradeEquipment();
    CHECK(upgradeCalls == 5);
    for (int i = 0; i < Count; ++i) {
        BYTE *slot = bagSlot(upgradeBag, i * Spacing);
        CHECK(slot[0x25] == items[i].expected && slot[0x26] == items[i].inf);
    }
    upgradeCalls = 0;
    CHECK(upgradeableItems(FALSE) == 0);
    upgradeEquipment();
    CHECK(!upgradeCalls);
    // Armor leading regular pool also raises weapons.
    bagSlot(upgradeBag, 2 * Spacing)[0x25] = 9;
    CHECK(upgradeableItems(FALSE) == 2);
    upgradeEquipment();
    CHECK(upgradeCalls == 2 && bagSlot(upgradeBag, 0)[0x25] == 0x39 && bagSlot(upgradeBag, Spacing)[0x25] == 0x29);
    VirtualFree(scholarBase, 0, MEM_RELEASE);
    scholarBase = image;
    return 0;
}
