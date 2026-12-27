#pragma once
// Uses the jump helper from Test-RiposteSpells.h.

static _Alignas(8) BYTE sellBag[0x28 + BagSlots*BagSlotSize], sellInventory[0x18], sellStatus[8];
static int sellsLeft;
static unsigned soulsEarned;

static BYTE *testItemParam(BYTE *inventory, int id)
{
    static BYTE row[0x38];
    if (inventory != sellInventory) abort();
    *(int *)(row + 0x34) = id == 5 ? 0 : id; // Item 5 has no price.
    return id == 6 ? NULL : row;
}
static BYTE testCanSell(BYTE *inventory, int index, int quantity)
{
    if (inventory != sellInventory || quantity != 1) abort();
    return bagSlot(sellBag, index)[0x10] != 1;
}
static BYTE testSell(BYTE *inventory, int index, int quantity)
{
    BYTE *slot = bagSlot(sellBag, index);
    if (!testCanSell(inventory, index, quantity) || slot[0x1f] & 6) abort();
    if (!sellsLeft) return 0;
    --sellsLeft;
    memset(slot, 0, BagSlotSize);
    return 1;
}
static void testAddSouls(BYTE *status, unsigned souls)
{
    if (status != sellStatus) abort();
    soulsEarned += souls;
}

static const wchar_t *rowLabels[10];
static BonfireAction *rowActions[10];
static int rowCount;
static BonfireAction newActions[3];
static int newActionCount;
static _Alignas(8) BYTE infuseBuffer[InfuseGroupSize + sizeof(InfuseLayoutPair)];
static BYTE *infuseLayoutArg;
static const InfuseLayoutPair *infuseDialogArg;
static void *const *infuseNpcArg;
static void *testAppend(void *menu, const wchar_t *label, BonfireAction **action)
{
    rowLabels[rowCount] = label;
    rowActions[rowCount++] = *action;
    *action = NULL;
    return menu;
}
static void *testHeap(void) { return newActions; }
static void *testAllocate(size_t size, size_t alignment, void *heap)
{
    if (alignment != 8 || heap != newActions) abort();
    if (size == 0x3dd0) return sellStatus;
    if (size == InfuseGroupSize + sizeof(InfuseLayoutPair)) return infuseBuffer;
    return size == sizeof(BonfireAction) && newActionCount < 3 ? &newActions[newActionCount++] : NULL;
}
static void testReference(int *references) { ++*references; }
static void *testSellScreen(void *group, BYTE *arguments) { return group == sellStatus ? arguments + 0x108 : NULL; }
static void *testInfuseScreen(void *group, BYTE *layout, const InfuseLayoutPair *dialog, void *const *npc)
{
    infuseLayoutArg = layout;
    infuseDialogArg = dialog;
    infuseNpcArg = npc;
    return group == infuseBuffer ? group : NULL;
}
static BYTE torchAllowed;
static int torchVisible, torchEquipCalls, torchEquipHand;
static BYTE testCanLightTorch(BYTE *player) { return player ? torchAllowed : 0; }
static void *testSetRowVisible(void *menu, BYTE visible) { torchVisible = visible; return menu; }
static void testEquipTorch(BYTE *player, int hand)
{
    if (!player) abort();
    ++torchEquipCalls;
    torchEquipHand = hand;
}
static BYTE *resolvedObject, *fakeMapObjClass;
static BYTE *testResolveHandle(BYTE *handle) { return handle ? resolvedObject : NULL; }
static BYTE *testMapObjClass(void) { return fakeMapObjClass; }
static BYTE *testObjectClass(void *obj) { return *(BYTE **)((BYTE *)obj + 8); }
static int actionUpdateCalls;
static void testNativeActionUpdate(BYTE *button) { if (button) ++actionUpdateCalls; }

static int testSellRows(void)
{
    BYTE scene[0x310];
    BonfireAction native = {.vtable = sellBag, .scene = scene}, *original = &native, *none = NULL;
    int menu;
    testJump(0x2b240, testAppend);
    testJump(0x2c680, testSetRowVisible);
    testJump(0x46bd0, testHeap);
    testJump(0x16e250, testCanLightTorch);
    testJump(0x34f300, testEquipTorch);
    testJump(0x833320, testAllocate);
    testJump(0x833650, testReference);
    testJump(0xae920, testSellScreen);
    testJump(0xaab80, testInfuseScreen);
    *(DWORD *)(scholarBase + 0x1616cb8) = 3;
    torchAllowed = 1;
    torchVisible = -1;
    CHECK(addRows(&menu, L"Attune spells", &original) == &menu && rowCount == 10 && torchVisible == 1);
    CHECK(rowLabels[0] == levelTitle(3) && rowActions[0]->invoke == openLevel);
    CHECK(!wcscmp(rowLabels[1], L"Attune spells") && rowActions[1] == &native);
    CHECK(rowLabels[2] == infuseLabel(3) && rowActions[2]->invoke == openInfuse);
    CHECK(rowActions[2]->scene == scene && rowActions[2]->vtable == sellBag && rowActions[2]->references == 1);
    CHECK(rowLabels[3] == sellText(3)->upgrade && !rowActions[3]);
    CHECK(rowLabels[4] == sellText(3)->duplicates && !rowActions[4]);
    CHECK(!wcscmp(rowLabels[5], L"Gegenstände verkaufen") && rowActions[5]->invoke == openSell);
    CHECK(rowActions[5]->scene == scene && rowActions[5]->vtable == sellBag && rowActions[5]->references == 1);
    CHECK(rowLabels[6] == burnBossSoulsLabel(3) && !rowActions[6]);
    CHECK(rowLabels[7] == qualityLabel && !rowActions[7]);
    CHECK(rowLabels[8] == armorLabel(3) && !rowActions[8]);
    CHECK(rowLabels[9] == torchLabel(3) && !rowActions[9]);
    rowCount = 0;
    torchAllowed = 0;
    CHECK(addRows(&menu, L"Attune spells", &none) == &menu && rowCount == 7 && newActionCount == 3 && torchVisible == 0);
    CHECK(bonfireGroup(scene, newActions, SellSubmenu) == scene + 0x300); // The item box's layout pair
    int layoutToken = 0;
    *(void **)(scene + 0x300) = &layoutToken;
    CHECK(bonfireGroup(scene, newActions, InfuseSubmenu) == infuseBuffer);
    CHECK(infuseLayoutArg == scene + 0x300 && infuseDialogArg == (const InfuseLayoutPair *)(infuseBuffer + InfuseGroupSize));
    CHECK(infuseDialogArg->scene == &layoutToken && infuseDialogArg->index == 9 && infuseDialogArg->pad == 0);
    CHECK(infuseNpcArg && *infuseNpcArg == NULL);
    for (unsigned i = 0; i < 12; ++i) {
        const SellText *text = sellText(i);
        CHECK(*text->items && *text->duplicates && *text->question && *text->yes && *text->no);
        CHECK(*text->upgrade && *text->upgradeQuestion && *text->upgradeCount);
    }
    CHECK(sellText(99) == sellText(1));
    // Test lighting the player's torch and filtering only bonfire standing torch prompts.
    static _Alignas(8) BYTE torchState[0x6e0] = {0};
    BYTE *player = *(BYTE **)(*(BYTE **)(scholarBase + 0x16148f0) + 0xd0);
    *(BYTE **)(player + 0xb8) = torchState;
    torchAllowed = 0;
    CHECK(!lightPlayerTorch() && !torchEquipCalls && !*(WORD *)(torchState + 0x6d5));
    torchAllowed = 1;
    torchEquipHand = -1;
    CHECK(lightPlayerTorch() && torchEquipCalls == 1 && torchEquipHand == 0 && *(WORD *)(torchState + 0x6d5) == 0x0101);
    testJump(0x17b830, testResolveHandle);
    testJump(0x3baa40, testMapObjClass);
    testJump(BonfireActionUpdateTarget, testNativeActionUpdate);
    static void *objVtable[4] = {NULL, NULL, NULL, (void *)testObjectClass};
    static _Alignas(8) BYTE mapCls[16] = {0}, subCls[16] = {0}, otherCls[16] = {0};
    *(BYTE **)(subCls + 8) = mapCls;
    fakeMapObjClass = mapCls;
    static _Alignas(8) BYTE mapObj[0x20] = {0}, bonfireComp[0x18] = {0}, sconceComp[0x18] = {0};
    *(void **)mapObj = objVtable;
    *(BYTE **)(mapObj + 8) = subCls;
    *(void **)bonfireComp = scholarBase + 0x10c5848;
    *(void **)sconceComp = scholarBase + 0x10c6128;
    resolvedObject = mapObj;
    _Alignas(8) BYTE button[0xa0] = {0};
    // Standing bonfire "Light torch" prompt is blocked.
    *(DWORD *)(button + 0x8c) = ActionTypeLightTorch;
    *(BYTE **)(mapObj + 0x18) = bonfireComp;
    updateActionButton(button);
    CHECK(actionUpdateCalls == 0);
    // Standing sconce "Light torch" prompt still runs.
    *(BYTE **)(mapObj + 0x18) = sconceComp;
    updateActionButton(button);
    CHECK(actionUpdateCalls == 1);
    // Non-torch bonfire prompts (e.g. Rest at bonfire) still run.
    *(BYTE **)(mapObj + 0x18) = bonfireComp;
    *(DWORD *)(button + 0x8c) = 0x0d;
    updateActionButton(button);
    CHECK(actionUpdateCalls == 2);
    // Non-MapObj entities with 0x1c still run.
    *(DWORD *)(button + 0x8c) = ActionTypeLightTorch;
    *(BYTE **)(mapObj + 8) = otherCls;
    updateActionButton(button);
    CHECK(actionUpdateCalls == 3);
    return 0;
}

static int testSellDuplicates(void)
{
    enum { Worn = 2, Stored = 4, Unsellable = 1, Kept = 0, Sold = 1 };
    static const struct { int id; BYTE category, flags, upgrade, infusion, state, sold; } items[] = {
        {100, BagWeapon, 0, 0, 0, 0, Sold}, {100, BagWeapon, 0, 5, 0, 0, Kept}, {100, BagWeapon, 0, 3, 0, 0, Kept},
        {100, BagWeapon, Worn, 0, 0, 0, Kept}, {100, BagWeapon, 0, 0, 2, 0, Kept}, // Other infusion
        {200, BagWeapon, 0, 0, 0, 0, Kept}, {200, BagWeapon, 0, 0, 0, 0, Kept}, {200, BagWeapon, 0, 0, 0, 0, Sold},
        {300, BagShield, 0, 0, 0, 0, Kept}, {300, BagShield, 0, 0, 0, 0, Sold}, {300, BagShield, 0, 0, 1, 0, Kept},
        {400, BagLegs, 0, 0, 0, 0, Sold}, {400, BagLegs, Worn, 0, 0, 0, Kept}, // Worn copy counts.
        {500, 2, Worn, 0, 0, 0, Kept}, {500, 2, Worn, 0, 0, 0, Kept},
        {800, BagShield, Worn, 0, 0, 0, Kept}, {800, BagShield, 0, 5, 0, 0, Kept}, // Never the better copy
        {900, BagShield, 0, 0, 0, 0, Kept}, {900, BagShield, Stored, 5, 0, 0, Kept}, // Stored copies don't count.
        {900, BagShield, Stored, 5, 0, 0, Kept}, {950, BagShield, 0, 0, 0, 0, Kept}, {950, BagShield, 0, 5, 0, 2, Kept},
        {600, 6, 0, 0, 0, 0, Kept}, {600, 6, 0, 0, 0, 0, Kept}, // Ammunition and goods
        {5, BagShield, 0, 0, 0, 0, Kept}, {5, BagShield, 0, 0, 0, 0, Kept}, // No price
        {6, BagShield, 0, 0, 0, 0, Kept}, {6, BagShield, 0, 0, 0, 0, Kept}, // No param row
        {700, BagShield, 0, 0, 0, Unsellable, Kept}, {700, BagShield, 0, 0, 0, Unsellable, Kept}
    };
    enum { Count = ARRAYSIZE(items), Earned = 100 + 200 + 300 + 400, Spacing = BagSlots/Count, ImageSize = 0x1617000 };
    static _Alignas(8) BYTE links[2][0x18], manager[0xd8], player[0x498];
    BYTE *image = scholarBase;
    scholarBase = VirtualAlloc(NULL, ImageSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    CHECK(scholarBase);
    testJump(0x1abf30, testItemParam);
    testJump(0x1abaa0, testCanSell);
    testJump(0x1ac420, testSell);
    testJump(0x38ab40, testAddSouls);
    sellDuplicates(); // No character is loaded.
    *(BYTE **)(scholarBase + 0x16148f0) = manager;
    sellDuplicates();
    *(BYTE **)(manager + 0xa8) = links[0];
    *(BYTE **)(links[0] + 0x10) = sellInventory;
    *(BYTE **)(sellInventory + 0x10) = links[1];
    *(BYTE **)(links[1] + 0x10) = sellBag;
    *(BYTE **)(manager + 0xd0) = player;
    *(BYTE **)(player + 0x490) = sellStatus;
    CHECK(spellBag(manager) == sellBag);
    for (int i = 0; i < Count; ++i) {
        BYTE *slot = bagSlot(sellBag, i*Spacing); // With free slots between them
        *(int *)(slot + 0x14) = items[i].id;
        slot[0x10] = items[i].state;
        slot[0x1e] = items[i].category;
        slot[0x1f] = items[i].flags;
        slot[0x25] = items[i].upgrade;
        slot[0x26] = items[i].infusion;
    }
    CHECK(surplusSouls(FALSE) == Earned && !soulsEarned && spellId(bagSlot(sellBag, 0)) == 100); // Preview only
    sellsLeft = 3; // The game refuses the last sale.
    sellDuplicates();
    CHECK(soulsEarned == 400 + 300 + 200 && spellId(bagSlot(sellBag, 0)) == 100);
    sellsLeft = Count;
    sellDuplicates();
    sellDuplicates(); // Nothing is left to sell.
    CHECK(soulsEarned == 400 + 300 + 200 + 100 && sellsLeft == Count - 1);
    for (int i = 0; i < Count; ++i) CHECK((spellId(bagSlot(sellBag, i*Spacing)) == 0) == items[i].sold);
    CHECK(!testSellRows());
    VirtualFree(scholarBase, 0, MEM_RELEASE);
    scholarBase = image;
    return 0;
}
