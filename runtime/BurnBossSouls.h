#pragma once
#include <stdint.h>

// Boss soul burn recipes for Dark Souls II: Scholar of the First Sin.
// Consume souls from SpEffectActiveItem.emevd; rewards from ShopLineupParam.param (Straid & Ornifex).
enum { BossSoulMaxRewards = 4, BossSoulRecipeCount = 44 };

typedef struct {
    int id;
    const wchar_t *name;
} BossSoulReward;

typedef struct {
    int itemId;
    unsigned souls;
    const wchar_t *name;
    int rewardCount;
    BossSoulReward rewards[BossSoulMaxRewards];
} BossSoulRecipe;

#ifdef __cplusplus
extern "C" {
#endif
int listHeldBossSouls(int *recipeIndices, int *counts, int capacity);
const BossSoulRecipe *bossSoulRecipe(int recipeIndex);
BOOL burnBossSoul(int recipeIndex);
#ifdef __cplusplus
}
#endif

#ifdef BURN_BOSS_SOULS_RUNTIME

static const wchar_t *burnBossSoulsLabel(unsigned language)
{
    // Same order as levelTitle.
    static const wchar_t *const labels[] = {
        L"ボスのソウルをくべる", L"Burn Boss Souls",
        L"Brûler des âmes de boss", L"Bossseelen verbrennen",
        L"Brucia anime dei boss", L"Quemar almas de jefes",
        L"보스 소울 태우기", L"燃燒頭目靈魂",
        L"Сжечь души боссов", L"Spal dusze bossów",
        L"Queimar almas de chefes", L"Quemar almas de jefes"
    };
    return labels[language < ARRAYSIZE(labels) ? language : 1];
}

static const BossSoulRecipe bossSoulRecipes[BossSoulRecipeCount] = {
    {64010000, 6000, L"Soul of the Last Giant", 1, {
        {2250000, L"Giant Stone Axe"}}},
    {64000000, 8000, L"Soul of the Pursuer", 2, {
        {5270000, L"Pursuer's Ultra Greatsword"},
        {11610000, L"Pursuer's Greatshield"}}},
    {64020000, 6000, L"Dragonrider Soul", 4, {
        {3290000, L"Dragonrider's Halberd"},
        {4240000, L"Dragonrider Bow"},
        {5330000, L"Dragonrider Twinblade"},
        {11560000, L"Dragonrider Greatshield"}}},
    {64030000, 10000, L"Old Dragonslayer Soul", 1, {
        {2896000, L"Dragonslayer Spear"}}},
    {64040000, 6000, L"Flexile Sentry Soul", 3, {
        {1620000, L"Warped Sword"},
        {2560000, L"Barbed Club"},
        {5010000, L"Arced Sword"}}},
    {64050000, 6000, L"Ruin Sentinel Soul", 1, {
        {31060000, L"Heavy Homing Soul Arrow"}}},
    {64290000, 6000, L"Belfry Gargoyle Soul", 1, {
        {2895000, L"Gargoyle Bident"}}},
    {64060000, 25000, L"Soul of the Lost Sinner", 1, {
        {5295000, L"Lost Sinner's Sword"}}},
    {64070000, 8000, L"Executioner's Chariot Soul", 2, {
        {2940000, L"Chariot Lance"},
        {4630000, L"Shield Crossbow"}}},
    {64080000, 6000, L"Skeleton Lord's Soul", 1, {
        {3320000, L"Roaring Halberd"}}},
    {64090000, 6000, L"Covetous Demon Soul", 1, {
        {3060000, L"Bone Scythe"}}},
    {64100000, 10000, L"Mytha, the Baneful Queen Soul", 1, {
        {1040000, L"Mytha's Bent Blade"}}},
    {64110000, 8000, L"Smelter Demon Soul", 2, {
        {5220000, L"Smelter Sword"},
        {5225000, L"Aged Smelter Sword"}}},
    {64120000, 25000, L"Old Iron King Soul", 1, {
        {2660000, L"Iron King Hammer"}}},
    {64130000, 6000, L"Royal Rat Vanguard Soul", 1, {
        {33120000, L"Toxic Mist"}}},
    {64140000, 25000, L"Soul of the Rotten", 1, {
        {2090000, L"Butcher's Knife"}}},
    {64150000, 8000, L"Scorpioness Najka Soul", 1, {
        {31130000, L"Soul Shower"}}},
    {64160000, 6000, L"Royal Rat Authority Soul", 1, {
        {33130000, L"Acid Surge"}}},
    {64170000, 25000, L"Soul of the Duke's Dear Freja", 2, {
        {1430000, L"Spider's Silk"},
        {1670000, L"Spider Fang"}}},
    {64180000, 18000, L"Looking Glass Knight Soul", 2, {
        {1860000, L"Thorned Greatsword"},
        {11550000, L"King's Mirror"}}},
    {64190000, 12000, L"Demon of Song Soul", 1, {
        {3630000, L"Spotted Whip"}}},
    {64200000, 15000, L"Soul of Velstadt", 2, {
        {32230000, L"Sacred Oath"},
        {2750000, L"Sacred Chime Hammer"}}},
    {64210000, 50000, L"Soul of the King", 3, {
        {1900000, L"Ruler's Sword"},
        {5240000, L"King's Ultra Greatsword"},
        {11260000, L"King's Shield"}}},
    {64220000, 14000, L"Guardian Dragon Soul", 2, {
        {2850000, L"Spitfire Spear"},
        {5230000, L"Drakewing Ultra Greatsword"}}},
    {64230000, 75000, L"Ancient Dragon Soul", 1, {
        {5040000, L"Curved Dragon Greatsword"}}},
    {64240000, 25000, L"Giant Lord Soul", 1, {
        {34080000, L"Repel"}}},
    {64260000, 16000, L"Throne Defender Soul", 2, {
        {1960000, L"Defender Greatsword"},
        {11475000, L"Defender's Shield"}}},
    {64270000, 16000, L"Throne Watcher Soul", 2, {
        {1970000, L"Watcher Greatsword"},
        {11185000, L"Watcher's Shield"}}},
    {64250000, 30000, L"Soul of Nashandra", 3, {
        {3070000, L"Scythe of Want"},
        {4050000, L"Chime of Want"},
        {4280000, L"Bow of Want"}}},
    {64280000, 22000, L"Darklurker Soul", 1, {
        {35080000, L"Lifedrain Patch"}}},
    {64300000, 60000, L"Old Witch Soul", 2, {
        {33170000, L"Flame Weapon"},
        {1720000, L"Chaos Blade"}}},
    {64310000, 75000, L"Old King Soul", 2, {
        {32180000, L"Blinding Bolt"},
        {4420000, L"Dragonslayer Greatbow"}}},
    {64320000, 60000, L"Old Dead One Soul", 2, {
        {34100000, L"Numbness"},
        {5280000, L"Crypt Blacksword"}}},
    {64330000, 60000, L"Old Paledrake Soul", 2, {
        {31100000, L"Crystal Soul Spear"},
        {1871000, L"Moonlight Greatsword"}}},
    {64530000, 30000, L"Soul of Elana, Squalid Queen", 1, {
        {3370000, L"Wrathful Axe"}}},
    {64500000, 16000, L"Soul of Sinh, the Slumbering Dragon", 1, { // Scholar SpEffectActiveItem.emevd grants 16000.
        {2855000, L"Yorgh's Spear"}}},
    {64510000, 16000, L"Soul of the Fume Knight", 2, {
        {1290000, L"Fume Sword"},
        {5250000, L"Fume Ultra Greatsword"}}},
    {64560000, 16000, L"Soul of Sir Alonne", 1, {
        {1790000, L"Bewitched Alonne Sword"}}},
    {64540000, 30000, L"Soul of Nadalia, Bride of Ash", 2, {
        {33320000, L"Outcry"},
        {4120000, L"Chime of Screams"}}},
    {64520000, 16000, L"Soul of Aava, the King's Pet", 1, {
        {1390000, L"Ivory Straight Sword"}}},
    {64580000, 30000, L"Soul of the Ivory King", 1, {
        {5255000, L"Ivory King Ultra Greatsword"}}},
    {64550000, 30000, L"Soul of Alsanna, Silent Oracle", 1, {
        {1630000, L"Eleum Loyce"}}},
    {64610000, 16000, L"Soul of Lud, the King's Pet", 1, {
        {1995000, L"Loyce Greatsword"}}},
    {64590000, 16000, L"Soul of Zallen, the King's Pet", 1, {
        {11290000, L"Loyce Shield"}}}
};

// Matches Scholar's 16-byte ItemInventory2Impl batch add entry (box=0 for carried inventory).
typedef struct {
    BYTE box;
    BYTE pad[3];
    int id;
    float durability;
    unsigned short count;
    unsigned short pad2;
} BossSoulAddEntry;
_Static_assert(sizeof(BossSoulAddEntry) == 0x10, "ItemInventory2Impl add entry size");

// Overridable native dispatchers for isolated tests without executing game code.
static unsigned (*burnCountNative)(BYTE *, int, const BYTE *);
static BYTE (*burnRemoveNative)(BYTE *, int, int);
static float (*burnDurabilityNative)(BYTE *, int);
static BYTE (*burnCanAddNative)(BYTE *, const BossSoulAddEntry *, int);
static BYTE (*burnAddBatchNative)(BYTE *, const BossSoulAddEntry *, int, int);
static void (*burnAddSoulsNative)(BYTE *, unsigned);

static BYTE *burnInventory(BYTE **outImpl, BYTE **outBag1, BYTE **outStatus)
{
    BYTE *manager = *(BYTE **)(scholarBase + 0x16148f0);
    BYTE *gameData = manager ? *(BYTE **)(manager + 0xa8) : NULL;
    BYTE *inventory = gameData ? *(BYTE **)(gameData + 0x10) : NULL;
    BYTE *impl = inventory ? *(BYTE **)(inventory + 0x10) : NULL;
    BYTE *bag1 = impl ? *(BYTE **)(impl + 0x10) : NULL;
    BYTE *player = manager ? *(BYTE **)(manager + 0xd0) : NULL;
    BYTE *status = player ? *(BYTE **)(player + 0x490) : NULL;
    if (outImpl) *outImpl = impl;
    if (outBag1) *outBag1 = bag1;
    if (outStatus) *outStatus = status;
    return inventory;
}

const BossSoulRecipe *bossSoulRecipe(int recipeIndex)
{
    if (recipeIndex < 0 || recipeIndex >= BossSoulRecipeCount) return NULL;
    return &bossSoulRecipes[recipeIndex];
}

int listHeldBossSouls(int *recipeIndices, int *counts, int capacity)
{
    BYTE *bag1 = NULL;
    if (!recipeIndices || !counts || capacity <= 0 || !burnInventory(NULL, &bag1, NULL) || !bag1) return 0;
    unsigned (*countInBag)(BYTE *, int, const BYTE *) = burnCountNative
        ? burnCountNative : (unsigned (*)(BYTE *, int, const BYTE *))(scholarBase + 0x1b1e10);
    const BYTE carried = 3; // Matches ItemInventory2::removeById (bag + belt, excluding item box).
    int found = 0;
    for (int r = 0; r < BossSoulRecipeCount && found < capacity; ++r) {
        unsigned qty = countInBag(bag1, bossSoulRecipes[r].itemId, &carried);
        if (!qty) continue;
        recipeIndices[found] = r;
        counts[found] = (int)qty;
        ++found;
    }
    return found;
}

BOOL burnBossSoul(int recipeIndex)
{
    const BossSoulRecipe *recipe = bossSoulRecipe(recipeIndex);
    BYTE *impl = NULL, *status = NULL;
    BYTE *inventory = burnInventory(&impl, NULL, &status);
    if (!recipe || !inventory || !impl || !status) return FALSE;
    BYTE (*removeById)(BYTE *, int, int) = burnRemoveNative
        ? burnRemoveNative : (BYTE (*)(BYTE *, int, int))(scholarBase + 0x1ac430);
    float (*defaultDurability)(BYTE *, int) = burnDurabilityNative
        ? burnDurabilityNative : (float (*)(BYTE *, int))(scholarBase + 0x1aa050);
    BYTE (*canAddItems)(BYTE *, const BossSoulAddEntry *, int) = burnCanAddNative
        ? burnCanAddNative : (BYTE (*)(BYTE *, const BossSoulAddEntry *, int))(scholarBase + 0x1a60b0);
    BYTE (*addItems)(BYTE *, const BossSoulAddEntry *, int, int) = burnAddBatchNative
        ? burnAddBatchNative : (BYTE (*)(BYTE *, const BossSoulAddEntry *, int, int))(scholarBase + 0x1a7470);
    void (*addSouls)(BYTE *, unsigned) = burnAddSoulsNative
        ? burnAddSoulsNative : (void (*)(BYTE *, unsigned))(scholarBase + 0x38ab40);
    BossSoulAddEntry entries[BossSoulMaxRewards] = {0};
    for (int i = 0; i < recipe->rewardCount; ++i) {
        entries[i].id = recipe->rewards[i].id;
        entries[i].durability = defaultDurability(impl, recipe->rewards[i].id);
        entries[i].count = 1;
    }
    if (recipe->rewardCount > 0 && !canAddItems(impl, entries, recipe->rewardCount)) return FALSE;
    if (!removeById(inventory, recipe->itemId, 1)) return FALSE;
    if (recipe->rewardCount > 0 && !addItems(impl, entries, recipe->rewardCount, 0)) {
        BossSoulAddEntry restore = {0, {0}, recipe->itemId, 0.f, 1, 0};
        addItems(impl, &restore, 1, 0);
        return FALSE;
    }
    if (recipe->souls) addSouls(status, recipe->souls);
    return TRUE;
}

static BOOL burnBossSoulsLayout(const BYTE *image)
{
    // Main bag count (0x1b1e10 -> 0x1b52f0; all boss souls are ItemType 550 in impl+0x10),
    // removeById (0x1ac430 -> 0x1a7960), defaultDurability (0x1aa050),
    // batch canAddItems (0x1a60b0), atomic batch addItems (0x1a7470).
    return !memcmp(image + 0x1b1e10, "\x48\x83\xec\x48\x4c\x89\x44\x24\x20\x44\x8b\xca\x4c\x8d\x44\x24\x30\x48\x8d\x54\x24\x68\xc7\x44\x24\x68\x00\x00\x00\x00\xe8\xbd\x34\x00\x00", 35) &&
           !memcmp(image + 0x1ac430, "\x48\x8b\x49\x10\xe9\x27\xb5\xff\xff", 9) &&
           !memcmp(image + 0x1a7960, "\x48\x89\x5c\x24\x08\x48\x89\x6c\x24\x10\x48\x89\x74\x24\x18\x57\x48\x83\xec\x20", 20) &&
           !memcmp(image + 0x1aa050, "\x40\x53\x48\x83\xec\x30\x48\x8b\xd9\x48\x8b\x49\x08\x0f\x29\x74\x24\x20\x0f\x57", 20) &&
           !memcmp(image + 0x1a60b0, "\x48\x89\x5c\x24\x10\x44\x89\x44\x24\x18\x55\x56\x41\x54\x41\x56\x41\x57\x48\x8b", 20) &&
           !memcmp(image + 0x1a7470, "\x48\x89\x5c\x24\x18\x56\x57\x41\x56\x48\x83\xec\x30\x45\x8b\xf1\x41\x8b\xf0\x48", 20);
}
#endif
