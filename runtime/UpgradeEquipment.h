#pragma once
#include <stdlib.h>

// Raises every carried weapon, shield and armor piece to the highest upgrade level
// among carried equipment that uses the same upgrade material family.
// Field offsets: soulsmods/Paramdex DS2S.
enum {
    UpgradeWeaponRow = 188, UpgradeArmorRow = 84,
    UpgradeArmorReinforceRow = 116, UpgradeCostRow = 100
};

typedef struct { unsigned id; int a, b; } UpgradeMapEntry;
typedef struct { UpgradeMapEntry *rows; size_t count; } UpgradeMap;

static SRWLOCK upgradeParamLock = SRWLOCK_INIT;
static UpgradeMap upgradeItems, upgradeWeapons, upgradeArmors;
static UpgradeMap upgradeWeaponRules, upgradeArmorRules, upgradeCosts;

static int compareUpgradeEntry(const void *left, const void *right)
{
    unsigned a = ((const UpgradeMapEntry *)left)->id, b = ((const UpgradeMapEntry *)right)->id;
    return a < b ? -1 : a > b;
}

static void storeUpgradeMap(UpgradeMap *map, UpgradeMapEntry *rows, size_t count)
{
    if (count > 1) qsort(rows, count, sizeof(*rows), compareUpgradeEntry);
    AcquireSRWLockExclusive(&upgradeParamLock);
    UpgradeMapEntry *previous = map->rows;
    map->rows = rows;
    map->count = count;
    ReleaseSRWLockExclusive(&upgradeParamLock);
    if (previous) HeapFree(GetProcessHeap(), 0, previous);
}

static const UpgradeMapEntry *findUpgradeEntry(const UpgradeMap *map, unsigned id)
{
    size_t low = 0, high = map->count;
    while (low < high) {
        size_t mid = low + (high - low) / 2;
        unsigned current = map->rows[mid].id;
        if (current == id) return &map->rows[mid];
        if (current < id) low = mid + 1;
        else high = mid;
    }
    return NULL;
}

static BOOL captureTable(BYTE *data, size_t size, const char *type, size_t rowSize,
                         size_t offA, size_t offB, BOOL bIsWord, UpgradeMap *target)
{
    ParamTable table;
    if (!openParam(&table, data, size, type)) return FALSE;
    for (size_t i = 0; i < table.count; ++i) {
        unsigned id;
        if (!paramRow(&table, i, rowSize, &id)) return FALSE;
    }
    UpgradeMapEntry *rows = table.count ? HeapAlloc(GetProcessHeap(), 0, table.count * sizeof(*rows)) : NULL;
    if (table.count && !rows) return FALSE;
    size_t written = 0;
    for (size_t i = 0; i < table.count; ++i) {
        unsigned id;
        BYTE *row = paramRow(&table, i, rowSize, &id);
        int a = 0, b = 0;
        memcpy(&a, row + offA, 4);
        if (offB != (size_t)-1) {
            if (bIsWord) { WORD w = 0; memcpy(&w, row + offB, 2); b = w; }
            else memcpy(&b, row + offB, 4);
        }
        rows[written++] = (UpgradeMapEntry){id, a, b};
    }
    storeUpgradeMap(target, rows, written);
    return TRUE;
}

static void captureUpgradeParam(BYTE *data, size_t size)
{
    if (captureTable(data, size, "ITEM_PARAM", ItemRow, 0x14, 0x18, FALSE, &upgradeItems)) return;
    if (captureTable(data, size, "WEAPON_PARAM", UpgradeWeaponRow, 0x08, (size_t)-1, FALSE, &upgradeWeapons)) return;
    if (captureTable(data, size, "ARMOR_PARAM", UpgradeArmorRow, 0x18, (size_t)-1, FALSE, &upgradeArmors)) return;
    if (captureTable(data, size, "WEAPON_REINFORCE_PARAM", ReinforceRow, 0x48, 0xf0, FALSE, &upgradeWeaponRules)) return;
    if (captureTable(data, size, "ARMOR_REINFORCE_PARAM", UpgradeArmorReinforceRow, 0x60, 0x70, FALSE, &upgradeArmorRules)) return;
    captureTable(data, size, "REINFORCE_COST_PARAM", UpgradeCostRow, 0x28, 0x50, TRUE, &upgradeCosts);
}

// Caller holds upgradeParamLock shared.
static BOOL upgradeRuleLocked(int itemId, BYTE category, int *material, int *maxLevel)
{
    if (itemId <= 0 || category > BagLegs) return FALSE;
    const UpgradeMapEntry *item = findUpgradeEntry(&upgradeItems, (unsigned)itemId);
    if (!item) return FALSE;
    const UpgradeMapEntry *rule = NULL;
    if (category <= BagShield) {
        if (item->a <= 0) return FALSE;
        const UpgradeMapEntry *weapon = findUpgradeEntry(&upgradeWeapons, (unsigned)item->a);
        if (!weapon || weapon->a < 0) return FALSE;
        rule = findUpgradeEntry(&upgradeWeaponRules, (unsigned)weapon->a);
    } else {
        if (item->b <= 0) return FALSE;
        const UpgradeMapEntry *armor = findUpgradeEntry(&upgradeArmors, (unsigned)item->b);
        if (!armor || armor->a < 0) return FALSE;
        rule = findUpgradeEntry(&upgradeArmorRules, (unsigned)armor->a);
    }
    if (!rule || rule->a <= 0 || rule->a > 10 || rule->b <= 0) return FALSE;
    const UpgradeMapEntry *cost = findUpgradeEntry(&upgradeCosts, (unsigned)rule->b);
    if (!cost || cost->a <= 0 || cost->b <= 0) return FALSE;
    *material = cost->a;
    *maxLevel = rule->a;
    return TRUE;
}

// Returns the number of carried items that can be upgraded, and upgrades them when apply is TRUE.
static unsigned upgradeableItems(BOOL apply)
{
    BYTE *manager = *(BYTE **)(scholarBase + 0x16148f0), *bag = manager ? spellBag(manager) : NULL;
    if (!bag) return 0;
    void (*setReinforce)(BYTE *, BYTE *, BYTE) = (void (*)(BYTE *, BYTE *, BYTE))(scholarBase + 0x1b68a0);
    struct { int material, best; } pools[32];
    int poolCount = 0;
    AcquireSRWLockShared(&upgradeParamLock);
    for (int i = 0; i < BagSlots; ++i) {
        const BYTE *slot = bagSlot(bag, i);
        int material, maxLevel;
        if (!isCarried(slot) || !upgradeRuleLocked(spellId(slot), slot[0x1e], &material, &maxLevel)) continue;
        int level = slot[0x25] & 15;
        if (level > maxLevel) continue;
        int p = 0;
        while (p < poolCount && pools[p].material != material) ++p;
        if (p == poolCount) {
            if (poolCount == ARRAYSIZE(pools)) continue;
            pools[poolCount].material = material;
            pools[poolCount++].best = level;
        } else if (level > pools[p].best) pools[p].best = level;
    }
    unsigned upgraded = 0;
    for (int i = 0; i < BagSlots; ++i) {
        BYTE *slot = bagSlot(bag, i);
        int material, maxLevel;
        if (!isCarried(slot) || !upgradeRuleLocked(spellId(slot), slot[0x1e], &material, &maxLevel)) continue;
        int level = slot[0x25] & 15, p = 0;
        while (p < poolCount && pools[p].material != material) ++p;
        if (p == poolCount) continue;
        int target = min(pools[p].best, maxLevel);
        if (target <= level) continue;
        ++upgraded;
        if (apply) setReinforce(bag, slot, (BYTE)target);
    }
    ReleaseSRWLockShared(&upgradeParamLock);
    return upgraded;
}

void upgradeEquipment(void) { upgradeableItems(TRUE); }

static BOOL upgradeLayout(const BYTE *image)
{
    // Native bag slot reinforce setter (updates bag slot, save mirror, and equipped dirty flag).
    return !memcmp(image + 0x1b68a0, "\x48\x85\xd2\x0f\x84\xb9\x00\x00\x00\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xec\x30\x48\x8b\xda\x8b\x52\x14", 30) &&
           !memcmp(image + 0x1adec0, "\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x80\x7a\x1e\x05\x48\x8b\xda\x48\x8b\xf9\x77\x08\x80\x62", 24);
}
