#pragma once

static int burnMockCounts[BossSoulRecipeCount];
static int burnAddedIds[16];
static unsigned short burnAddedCounts[16];
static float burnAddedDurabilities[16];
static int burnAddedCount, burnBatchCalls;
static unsigned burnSoulsEarned;
static BYTE burnRemoveShouldFail, burnCanAddShouldFail, burnAddBatchShouldFail;
static BYTE *burnExpectedBag, *burnExpectedInv, *burnExpectedImpl, *burnExpectedStatus;

static unsigned testBurnCountNative(BYTE *bag2, int itemId, const BYTE *filter)
{
    if (bag2 != burnExpectedBag || !filter || *filter != 3) abort();
    for (int i = 0; i < BossSoulRecipeCount; ++i)
        if (bossSoulRecipes[i].itemId == itemId) return (unsigned)burnMockCounts[i];
    return 0;
}

static BYTE testBurnRemoveNative(BYTE *inventory, int itemId, int count)
{
    if (inventory != burnExpectedInv || count != 1) abort();
    if (burnRemoveShouldFail) return 0;
    for (int i = 0; i < BossSoulRecipeCount; ++i) {
        if (bossSoulRecipes[i].itemId == itemId && burnMockCounts[i] > 0) {
            --burnMockCounts[i];
            return 1;
        }
    }
    return 0;
}

static float testBurnDurabilityNative(BYTE *impl, int itemId)
{
    if (impl != burnExpectedImpl) abort();
    return itemId >= 30000000 ? 0.f : 60.f;
}

static BYTE testBurnCanAddNative(BYTE *impl, const BossSoulAddEntry *entries, int count)
{
    if (impl != burnExpectedImpl || !entries || count <= 0 || count > BossSoulMaxRewards) abort();
    for (int i = 0; i < count; ++i)
        if (entries[i].box != 0 || entries[i].count != 1 || entries[i].pad2 != 0) abort();
    return burnCanAddShouldFail ? 0 : 1;
}

static BYTE testBurnAddBatchNative(BYTE *impl, const BossSoulAddEntry *entries, int count, int syncFlag)
{
    if (impl != burnExpectedImpl || !entries || count <= 0 || syncFlag != 0) abort();
    if (burnAddBatchShouldFail) {
        burnAddBatchShouldFail = 0; // Only fail the reward batch; allow the restore call.
        return 0;
    }
    ++burnBatchCalls;
    for (int i = 0; i < count; ++i) {
        // Restore of a boss soul increments its mock count back.
        BOOL restored = FALSE;
        for (int r = 0; r < BossSoulRecipeCount; ++r) {
            if (bossSoulRecipes[r].itemId == entries[i].id) {
                burnMockCounts[r] += entries[i].count;
                restored = TRUE;
                break;
            }
        }
        if (!restored && burnAddedCount < (int)ARRAYSIZE(burnAddedIds)) {
            burnAddedIds[burnAddedCount] = entries[i].id;
            burnAddedCounts[burnAddedCount] = entries[i].count;
            burnAddedDurabilities[burnAddedCount] = entries[i].durability;
            ++burnAddedCount;
        }
    }
    return 1;
}

static void testBurnAddSoulsNative(BYTE *status, unsigned souls)
{
    if (status != burnExpectedStatus) abort();
    burnSoulsEarned += souls;
}

static int findDs2RecipeIndex(int itemId)
{
    for (int i = 0; i < BossSoulRecipeCount; ++i)
        if (bossSoulRecipes[i].itemId == itemId) return i;
    return -1;
}

static int testBurnBossSouls(void)
{
    CHECK(!bossSoulRecipe(-1) && !bossSoulRecipe(BossSoulRecipeCount));
    for (int i = 0; i < BossSoulRecipeCount; ++i) {
        const BossSoulRecipe *r = bossSoulRecipe(i);
        CHECK(r && r->itemId > 0 && r->souls > 0 && r->name && *r->name);
        CHECK(r->rewardCount >= 1 && r->rewardCount <= BossSoulMaxRewards);
        for (int j = 0; j < r->rewardCount; ++j)
            CHECK(r->rewards[j].id > 0 && r->rewards[j].name && *r->rewards[j].name);
        for (int k = i + 1; k < BossSoulRecipeCount; ++k)
            CHECK(bossSoulRecipes[i].itemId != bossSoulRecipes[k].itemId);
    }
    CHECK(!wcscmp(burnBossSoulsLabel(1), L"Burn Boss Souls"));
    CHECK(!wcscmp(burnBossSoulsLabel(3), L"Bossseelen verbrennen"));
    CHECK(!wcscmp(burnBossSoulsLabel(99), burnBossSoulsLabel(1)));

    int dragonrider = findDs2RecipeIndex(64020000);
    int smelter = findDs2RecipeIndex(64110000);
    int velstadt = findDs2RecipeIndex(64200000);
    int nadalia = findDs2RecipeIndex(64540000);
    int alsanna = findDs2RecipeIndex(64550000);
    int sinh = findDs2RecipeIndex(64500000);
    CHECK(dragonrider >= 0 && smelter >= 0 && velstadt >= 0 && nadalia >= 0 && alsanna >= 0 && sinh >= 0);
    CHECK(bossSoulRecipe(dragonrider)->rewardCount == 4 && bossSoulRecipe(dragonrider)->souls == 6000);
    CHECK(bossSoulRecipe(smelter)->rewardCount == 2 && bossSoulRecipe(smelter)->souls == 8000);
    CHECK(bossSoulRecipe(velstadt)->rewardCount == 2 && bossSoulRecipe(velstadt)->souls == 15000);
    CHECK(bossSoulRecipe(nadalia)->rewardCount == 2 && bossSoulRecipe(nadalia)->souls == 30000);
    CHECK(bossSoulRecipe(alsanna)->rewardCount == 1 && bossSoulRecipe(alsanna)->souls == 30000);
    CHECK(bossSoulRecipe(sinh)->rewardCount == 1 && bossSoulRecipe(sinh)->souls == 16000);

    static _Alignas(8) BYTE manager[0xd8], gameData[0x18], inv[0x18], impl[0x20], bag1[0x10], player[0x498], status[0x10];
    enum { ImageSize = 0x1617000 };
    BYTE *savedBase = scholarBase;
    scholarBase = VirtualAlloc(NULL, ImageSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    CHECK(scholarBase);
    burnExpectedBag = bag1;
    burnExpectedInv = inv;
    burnExpectedImpl = impl;
    burnExpectedStatus = status;
    burnCountNative = testBurnCountNative;
    burnRemoveNative = testBurnRemoveNative;
    burnDurabilityNative = testBurnDurabilityNative;
    burnCanAddNative = testBurnCanAddNative;
    burnAddBatchNative = testBurnAddBatchNative;
    burnAddSoulsNative = testBurnAddSoulsNative;

    int indices[BossSoulRecipeCount], counts[BossSoulRecipeCount];
    // No character loaded.
    CHECK(listHeldBossSouls(indices, counts, BossSoulRecipeCount) == 0);
    CHECK(!burnBossSoul(dragonrider));

    *(BYTE **)(scholarBase + 0x16148f0) = manager;
    *(BYTE **)(manager + 0xa8) = gameData;
    *(BYTE **)(gameData + 0x10) = inv;
    *(BYTE **)(inv + 0x10) = impl;
    *(BYTE **)(impl + 0x10) = bag1;
    *(BYTE **)(manager + 0xd0) = player;
    *(BYTE **)(player + 0x490) = status;

    memset(burnMockCounts, 0, sizeof(burnMockCounts));
    burnMockCounts[dragonrider] = 2;
    burnMockCounts[velstadt] = 1;
    burnMockCounts[nadalia] = 1;

    CHECK(listHeldBossSouls(indices, counts, BossSoulRecipeCount) == 3);
    CHECK(indices[0] == dragonrider && counts[0] == 2);
    CHECK(indices[1] == velstadt && counts[1] == 1);
    CHECK(indices[2] == nadalia && counts[2] == 1);

    // Burn Dragonrider (4 rewards in 1 atomic batch + 6000 souls); stack decrements 2 -> 1.
    burnAddedCount = 0; burnBatchCalls = 0; burnSoulsEarned = 0;
    burnRemoveShouldFail = 0; burnCanAddShouldFail = 0; burnAddBatchShouldFail = 0;
    CHECK(burnBossSoul(dragonrider));
    CHECK(burnMockCounts[dragonrider] == 1 && burnBatchCalls == 1);
    CHECK(burnSoulsEarned == 6000 && burnAddedCount == 4);
    CHECK(burnAddedIds[0] == 3290000 && burnAddedIds[1] == 4240000 &&
          burnAddedIds[2] == 5330000 && burnAddedIds[3] == 11560000);
    for (int i = 0; i < 4; ++i) CHECK(burnAddedCounts[i] == 1 && burnAddedDurabilities[i] == 60.f);

    // Burn Velstadt (Sacred Oath spell dur=0 + Sacred Chime Hammer dur=60 + 15000 souls).
    burnAddedCount = 0; burnSoulsEarned = 0;
    CHECK(burnBossSoul(velstadt));
    CHECK(burnMockCounts[velstadt] == 0);
    CHECK(burnSoulsEarned == 15000 && burnAddedCount == 2);
    CHECK(burnAddedIds[0] == 32230000 && burnAddedDurabilities[0] == 0.f &&
          burnAddedIds[1] == 2750000 && burnAddedDurabilities[1] == 60.f);

    // Failure when canAddItems returns 0 (full inventory / item cap) does not consume soul or grant anything.
    burnAddedCount = 0; burnBatchCalls = 0; burnSoulsEarned = 0; burnCanAddShouldFail = 1;
    CHECK(!burnBossSoul(nadalia));
    CHECK(burnMockCounts[nadalia] == 1 && burnBatchCalls == 0 && burnAddedCount == 0 && burnSoulsEarned == 0);
    burnCanAddShouldFail = 0;

    // Failure when removeById returns 0 grants neither items nor souls.
    burnAddedCount = 0; burnBatchCalls = 0; burnSoulsEarned = 0; burnRemoveShouldFail = 1;
    CHECK(!burnBossSoul(nadalia));
    CHECK(burnMockCounts[nadalia] == 1 && burnBatchCalls == 0 && burnAddedCount == 0 && burnSoulsEarned == 0);
    burnRemoveShouldFail = 0;

    // Failure when atomic batch addItems returns 0 restores the boss soul and grants no souls.
    burnAddedCount = 0; burnBatchCalls = 0; burnSoulsEarned = 0; burnAddBatchShouldFail = 1;
    CHECK(!burnBossSoul(nadalia));
    CHECK(burnMockCounts[nadalia] == 1 && burnBatchCalls == 1 && burnAddedCount == 0 && burnSoulsEarned == 0);

    // Burn Nadalia (Outcry + Chime of Screams + 30000 souls).
    burnAddedCount = 0; burnSoulsEarned = 0;
    CHECK(burnBossSoul(nadalia));
    CHECK(burnMockCounts[nadalia] == 0 && burnAddedCount == 2 && burnSoulsEarned == 30000);
    CHECK(burnAddedIds[0] == 33320000 && burnAddedIds[1] == 4120000);

    CHECK(listHeldBossSouls(indices, counts, BossSoulRecipeCount) == 1);
    CHECK(indices[0] == dragonrider && counts[0] == 1);

    burnCountNative = NULL;
    burnRemoveNative = NULL;
    burnDurabilityNative = NULL;
    burnCanAddNative = NULL;
    burnAddBatchNative = NULL;
    burnAddSoulsNative = NULL;
    VirtualFree(scholarBase, 0, MEM_RELEASE);
    scholarBase = savedBase;
    return 0;
}
