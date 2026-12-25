#pragma once
// Uses the jump helper from Test-RiposteSpells.h.

static BYTE capStatus[0x100];
static int capCommits, capRefreshes, capDrafts;

static void *testDraft(LevelDraft *d)
{
    memset(d, 0, sizeof(*d));
    memcpy(d->stats, capStatus + 8, sizeof(d->stats));
    d->level = d->original = d->target = *(int *)(capStatus + StatusLevel);
    d->souls = d->remaining = *(int *)(capStatus + StatusSouls);
    ++capDrafts;
    return d;
}
static void testDraftEnd(LevelDraft *d) { if (d) --capDrafts; }
static int testPrice(int level) { return level * 100; }
static BYTE testDecrease(LevelDraft *d, unsigned stat)
{
    if (d->delta[stat] <= 0) return 0;
    --d->stats[stat]; --d->delta[stat]; --d->level;
    return 1;
}
static void testCommit(BYTE *status, LevelDraft *d)
{
    if (status != capStatus || !validLevel(d)) abort();
    memcpy(status + 8, d, offsetof(LevelDraft, level) + 4);
    ++capCommits;
}
static void testSlots(BYTE *inventory) { capRefreshes += inventory == capStatus; }
static void testInventory(BYTE *inventory, float value, int flag) { capRefreshes += inventory == capStatus && !value && !flag; }

static int testLowerLevel(void)
{
    static _Alignas(8) BYTE manager[0xd8], player[0x498], data[0x18];
    BYTE *image = scholarBase;
    scholarBase = VirtualAlloc(NULL, 0x1615000, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    CHECK(scholarBase && !playerLevel());
    testJump(0x1fb530, testDraft); testJump(0x1fb520, testDraftEnd);
    testJump(0x1fb890, testDecrease); testJump(0x38d140, testPrice); testJump(0x38b1a0, testCommit);
    testJump(0x1ac590, testSlots); testJump(0x1ac360, testInventory);
    *(BYTE **)(scholarBase + 0x16148f0) = manager;
    *(BYTE **)(manager + 0xd0) = player; *(BYTE **)(player + 0x490) = capStatus;
    *(BYTE **)(manager + 0xa8) = data; *(BYTE **)(data + 0x10) = capStatus;
    short *stats = (short *)(capStatus + 8);
    for (int i = 0; i < 9; ++i) stats[i] = i == 1 ? 20 : i == 4 ? 19 : 6;
    int *level = (int *)(capStatus + StatusLevel), *souls = (int *)(capStatus + StatusSouls);
    *level = 40; *souls = 1000; *(int *)(capStatus + 0xf4) = 123456;
    CHECK(playerLevel() == 40 && lowerLevel(40, TRUE) == -1 && lowerLevel(0, TRUE) == -1);
    // Levels 38, 39 and 40 were bought at 37, 38 and 39.
    CHECK(lowerLevel(37, FALSE) == 11400 && *level == 40 && !capCommits);
    capStatus[StatusSoulsLocked] = 1;
    CHECK(lowerLevel(37, TRUE) == -1 && *level == 40);
    capStatus[StatusSoulsLocked] = 0;
    CHECK(lowerLevel(37, TRUE) == 11400 && *level == 37 && *souls == 12400 && capCommits == 1 && capRefreshes == 2);
    CHECK(stats[1] == 18 && stats[4] == 18 && stats[0] == 6 && *(int *)(capStatus + 0xf4) == 123456);
    CHECK(!capDrafts && !loweredDraft);
    *souls = 999999000;
    CHECK(lowerLevel(36, TRUE) == 999 && *souls == 999999999);
    VirtualFree(scholarBase, 0, MEM_RELEASE);
    scholarBase = image;

    LevelDraft d = {.level=99, .original=99, .target=99, .souls=100, .remaining=100, .price=100};
    levelCap = 100;
    CHECK(canBuy(&d));
    d.target = 100;
    CHECK(!canBuy(&d));
    d.vessel = 1;
    CHECK(canBuy(&d)); // The Soul Vessel screen stays native.
    d.vessel = 0; levelCap = 0;
    CHECK(canBuy(&d));
    return 0;
}
