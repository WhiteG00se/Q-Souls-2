#pragma once
#include "ArmorOptimizer.h"
#include "SellDuplicates.h"

// Equipment overview screen SELECT hook: optimizes empty armor slots without exceeding target equip weight %.
enum {
    ScholarArmorSlotStart = 6,
    ScholarSymbolOfAvarice = 21710100,
    ScholarConfirmSound = 0x5f5e10e,
    ScholarErrorSound = 0x5f5e119
};

typedef struct {
    BYTE kind, padding;
    uint16_t uid, extra;
} ArmorItemRef;
_Static_assert(sizeof(ArmorItemRef) == 6, "Scholar item reference size");

static double ds2ArmorScore(const BYTE *info, const LONG tenths[ArmorStatCount])
{
    float phys = *(const float *)(info + 0x00);
    // Armor stat struct order: Phys(+00), Strike(+04), Slash(+08), Thrust(+0c),
    // Magic(+10), Lightning(+14), Fire(+18), Dark(+1c), Poison(+20), Bleed(+24),
    // Petrify(+2c), Curse(+30), Poise(+34).
    float stats[ArmorStatCount] = {
        *(const float *)(info + 0x04),
        *(const float *)(info + 0x08),
        *(const float *)(info + 0x0c),
        *(const float *)(info + 0x10),
        *(const float *)(info + 0x18),
        *(const float *)(info + 0x14),
        *(const float *)(info + 0x1c),
        *(const float *)(info + 0x34),
        (*(const float *)(info + 0x20) + *(const float *)(info + 0x24) +
         *(const float *)(info + 0x2c) + *(const float *)(info + 0x30)) / 4.0f
    };
    return scoreArmorStats(phys, stats, tenths);
}

typedef enum {
    ArmorAddsStrength, ArmorAddsDexterity, ArmorAddsIntelligence, ArmorAddsFaith, // Same order as attributes below.
    ArmorAddsSpellSlot, ArmorAddsVigor, ArmorAddsEndurance, ArmorAddsVitality, ArmorAddsAdaptability,
    ArmorAddsEquipLoad, ArmorAddsMaxHp // Percent
} ArmorEffect;

// From the game's SpEffectArmor.emevd; every upgrade level has the same bonus.
static const struct { int id; ArmorEffect effect; float amount; } ds2ArmorEffects[] = {
    {21230100, ArmorAddsIntelligence, 2.0f}, // Moon Hat
    {21360100, ArmorAddsEquipLoad, 1.0f}, // Helm of Aurous
    {21360101, ArmorAddsEquipLoad, 1.5f}, // Armor of Aurous
    {21360102, ArmorAddsEquipLoad, 1.0f}, // Gauntlets of Aurous
    {21360103, ArmorAddsEquipLoad, 1.5f}, // Leggings of Aurous
    {21470100, ArmorAddsIntelligence, 1.0f}, // Moon Butterfly Hat
    {21501100, ArmorAddsSpellSlot, 1.0f}, // Black Witch Hat
    {21502100, ArmorAddsMaxHp, -10.0f}, // Black Witch Domino Mask
    {21650100, ArmorAddsDexterity, 1.0f}, {21650100, ArmorAddsEndurance, 1.0f}, {21650100, ArmorAddsFaith, 1.0f}, {21650100, ArmorAddsIntelligence, 1.0f}, {21650100, ArmorAddsStrength, 1.0f},
    {21650100, ArmorAddsVigor, -1.0f}, {21650100, ArmorAddsVitality, -1.0f}, // Crown of the Sunken King
    {21690103, ArmorAddsEndurance, 1.0f}, {21690103, ArmorAddsVigor, 2.0f}, // Flower Skirt
    {22060100, ArmorAddsFaith, 1.0f}, // White Priest Headpiece
    {22062100, ArmorAddsFaith, 1.0f}, // Priestess Headpiece
    {22180100, ArmorAddsIntelligence, 1.0f}, // Black Hollow Mage Hood
    {22182100, ArmorAddsIntelligence, 1.0f}, // White Hollow Mage Hood
    {22310100, ArmorAddsIntelligence, 1.0f}, // Archdrake Helm
    {22360100, ArmorAddsFaith, 1.0f}, {22360100, ArmorAddsIntelligence, 1.0f}, // Dark Mask
    {22370100, ArmorAddsIntelligence, 2.0f}, // Warlock Mask
    {22480100, ArmorAddsFaith, 2.0f}, {22480100, ArmorAddsIntelligence, -1.0f}, // Peasant Hat
    {22480101, ArmorAddsAdaptability, 2.0f}, {22480101, ArmorAddsIntelligence, -1.0f}, // Peasant Attire
    {22480102, ArmorAddsAdaptability, 2.0f}, {22480102, ArmorAddsIntelligence, -1.0f}, // Peasant Long Gloves
    {22480103, ArmorAddsAdaptability, 2.0f}, {22480103, ArmorAddsIntelligence, -1.0f}, // Peasant Trousers
    {23070100, ArmorAddsVitality, 2.0f}, // Vengarl's Helm
    {23160100, ArmorAddsIntelligence, 3.0f}, // Desert Sorceress Hood
    {23171100, ArmorAddsFaith, 1.0f}, {23171100, ArmorAddsIntelligence, 1.0f}, // Dragon Sage Hood
    {23330100, ArmorAddsEndurance, 1.0f}, {23330100, ArmorAddsVitality, 1.0f}, // Velstadt's Helm
    {25040100, ArmorAddsFaith, 1.0f}, // Looking Glass Mask
    {25060102, ArmorAddsFaith, 1.0f}, // Agdayne's Cuffs
    {25090100, ArmorAddsFaith, 1.0f}, {25090100, ArmorAddsIntelligence, 1.0f}, // Leydia Black Hood
    {25100100, ArmorAddsFaith, 2.0f}, // Insolent Helm
    {25130100, ArmorAddsFaith, 3.0f}, {25130100, ArmorAddsIntelligence, 3.0f}, // King's Crown
    {26260100, ArmorAddsEquipLoad, 3.0f}, // Penal Mask
    {27510100, ArmorAddsDexterity, 2.0f}, {27510100, ArmorAddsEndurance, 1.0f}, // Cale's Helm
    {27550100, ArmorAddsAdaptability, 2.0f}, // Mad Warrior Mask
    {27680100, ArmorAddsFaith, 2.0f}, {27680100, ArmorAddsIntelligence, 2.0f}, // Black Hood
    {27690100, ArmorAddsFaith, 1.0f}, // Saint's Hood
    {27700100, ArmorAddsFaith, 1.0f}, {27700100, ArmorAddsIntelligence, 1.0f}, // Hexer's Hood
    {27710100, ArmorAddsIntelligence, 3.0f}, // Chaos Hood
};

static void addDs2ArmorEffects(ArmorCandidate *c, int id, float maxLoad, int targetPercent, const int attributes[4])
{
    enum {
        HpPercentScore = 160, // Simulated for NG+: 1% max HP is worth as much as 160 defense points.
        VigorScore = 200,     // About 1.2% max HP per level at 40-50 Vigor.
        LevelScore = 100,
        InvestedLevel = 20    // Attack stats only matter to characters that use them.
    };
    for (size_t i = 0; i < ARRAYSIZE(ds2ArmorEffects); ++i) {
        if (ds2ArmorEffects[i].id != id) continue;
        ArmorEffect effect = ds2ArmorEffects[i].effect;
        double amount = ds2ArmorEffects[i].amount, load = 0.0, score = amount * LevelScore;
        if (effect <= ArmorAddsFaith) {
            if (attributes[effect] < InvestedLevel) score = 0.0;
        } else if (effect == ArmorAddsSpellSlot) {
            if (max(attributes[ArmorAddsIntelligence], attributes[ArmorAddsFaith]) < InvestedLevel) score = 0.0;
        } else if (effect == ArmorAddsVigor) {
            score = amount * VigorScore;
        } else if (effect == ArmorAddsVitality) {
            // A level is worth 0.3 to 1.5 load, up to 2.2 with every load bonus: assume the worst to never exceed the target.
            load = amount * (amount > 0.0 ? 0.3 : 2.2);
        } else if (effect == ArmorAddsEquipLoad) {
            load = maxLoad * amount / 100.0;
            score = 0.0;
        } else if (effect == ArmorAddsMaxHp) {
            score = amount * HpPercentScore;
        }
        addArmorBonus(c, load, targetPercent, score);
    }
}

static void playScholarEquipSound(BOOL ok)
{
    if (ok) {
        _Alignas(16) BYTE sound[0x28] = {0};
        ((void (*)(BYTE *, int))(scholarBase + 0x40e70))(sound, ScholarConfirmSound);
        ((void (*)(BYTE *))(scholarBase + 0xafe4a0))(sound);
    } else {
        uint64_t code = (uint64_t)ScholarErrorSound | (0x80000001ULL << 32);
        ((void (*)(uint64_t))(scholarBase + 0x40f90))(code);
    }
}

// A slot's icon keeps pointing at its last texture, which the game frees once the armor is taken off.
// The refresh shows the icon before the new texture has loaded, so go back to the layout's own image first.
static void clearArmorIcon(BYTE *equipTop, int armor)
{
    enum { Scene = 0xd0, Cells = 0x7428, CellSize = 0x58, FirstArmorCell = 0x20, CellIcon = 0x20, SetTexture = 0xe0, IconLayer = 1 };
    BYTE *cell = *(BYTE **)(equipTop + Scene) + Cells + (FirstArmorCell + armor)*CellSize;
    BYTE *icon = *(BYTE **)(cell + CellIcon);
    if (icon) ((void (*)(BYTE *, void *, int, int))(*(void ***)icon)[SetTexture / 8])(icon, NULL, 0, IconLayer);
}

static BOOL optimizeScholarArmor(BYTE *equipTop)
{
    BYTE *manager = *(BYTE **)(scholarBase + 0x16148f0);
    if (!manager) return FALSE;
    BYTE *bagHolder = *(BYTE **)(manager + 0xa8);
    BYTE *inventory = bagHolder ? *(BYTE **)(bagHolder + 0x10) : NULL;
    BYTE *bag = spellBag(manager);
    BYTE *player = *(BYTE **)(manager + 0xd0);
    BYTE *frontend = *(BYTE **)(manager + 0x22e0);
    if (!bag || !player || !frontend) return FALSE;

    void *playerRef = player;
    void *pair[2] = {NULL, NULL};
    ((void *(*)(void *, void *))(scholarBase + 0x1009f0))(&playerRef, pair);
    void *playerEquip = pair[1];
    BYTE *playerStats = ((BYTE *(*)(BYTE *))(scholarBase + 0x4ffb20))(frontend);
    if (!pair[0] || !playerEquip || !playerStats) return FALSE;

    BYTE **equipped = (BYTE **)(bag + 0x25830);
    BOOL empty[4] = {FALSE, FALSE, FALSE, FALSE};
    BOOL anyEmpty = FALSE;
    for (int s = 0; s < 4; ++s) {
        empty[s] = equipped[ScholarArmorSlotStart + s] == NULL;
        if (empty[s]) anyEmpty = TRUE;
    }
    if (!anyEmpty) return FALSE;

    typedef float (*WeightFn)(void *);
    float currentWeight = ((WeightFn)(scholarBase + 0x34b390))(playerEquip) +
                          ((WeightFn)(scholarBase + 0x34b2e0))(playerEquip) +
                          ((WeightFn)(scholarBase + 0x34b340))(playerEquip);
    _Alignas(16) BYTE statOut[0x100] = {0};
    ((BYTE *(*)(void *, BYTE *))(scholarBase + 0x101010))(pair, statOut);
    float maxLoad = *(float *)(statOut + 0x1c);

    int targetPercent = InterlockedCompareExchange(&armorTargetPercent, 0, 0);
    LONG tenths[ArmorStatCount];
    for (int i = 0; i < ArmorStatCount; ++i)
        tenths[i] = InterlockedCompareExchange(&armorStatTenths[i], 0, 0);

    ArmorCandidate *lists[4] = {NULL, NULL, NULL, NULL};
    int counts[4] = {0, 0, 0, 0};
    BOOL equippedAny = FALSE;
    for (int s = 0; s < 4; ++s) {
        if (!empty[s]) continue;
        lists[s] = (ArmorCandidate *)malloc((size_t)BagSlots * sizeof(ArmorCandidate));
        if (!lists[s]) goto cleanup;
    }

    const int attributes[4] = { // Strength, Dexterity, Intelligence, Faith
        *(int *)(playerStats + 0xc0), *(int *)(playerStats + 0xd8),
        *(int *)(playerStats + 0xf0), *(int *)(playerStats + 0x108)
    };
    void (*getReqs)(const ArmorItemRef *, int *) = (void (*)(const ArmorItemRef *, int *))(scholarBase + 0x380b0);
    void *(*getInfo)(const ArmorItemRef *, BYTE *) = (void *(*)(const ArmorItemRef *, BYTE *))(scholarBase + 0x35190);

    for (int i = 0; i < BagSlots; ++i) {
        BYTE *slot = bagSlot(bag, i);
        if (!isCarried(slot) || (slot[0x1f] & BagEquipped)) continue;
        BYTE cat = slot[0x1e];
        if (cat < 2 || cat > 5) continue;
        int s = cat - 2;
        if (!empty[s] || spellId(slot) == ScholarSymbolOfAvarice) continue;
        ArmorItemRef ref = {0, 0, *(uint16_t *)(slot + 0x1c), 0};
        int req[4] = {0, 0, 0, 0};
        getReqs(&ref, req);
        if (attributes[0] < req[0] || attributes[1] < req[1] || attributes[2] < req[2] || attributes[3] < req[3]) continue;
        _Alignas(16) BYTE info[0xb0] = {0};
        getInfo(&ref, info);
        if (!info[0xac] || *(float *)(info + 0x8c) <= 0.0f) continue;
        ArmorCandidate c;
        c.weight = *(float *)(info + 0x94);
        c.score = ds2ArmorScore(info, tenths);
        c.token = i;
        addDs2ArmorEffects(&c, spellId(slot), maxLoad, targetPercent, attributes);
        lists[s][counts[s]++] = c;
    }

    const ArmorCandidate *const constLists[4] = {lists[0], lists[1], lists[2], lists[3]};
    int chosen[4];
    if (solveArmorSlots(constLists, counts, currentWeight, maxLoad, targetPercent, chosen)) {
        void (*equipSlot)(BYTE *, int, BYTE *) = (void (*)(BYTE *, int, BYTE *))(scholarBase + 0x1ac510);
        for (int s = 0; s < 4; ++s) {
            if (chosen[s] >= 0) {
                equipSlot(inventory, ScholarArmorSlotStart + s, bagSlot(bag, chosen[s]));
                clearArmorIcon(equipTop, s);
                equippedAny = TRUE;
            }
        }
        if (equippedAny) {
            equipTop[0x52a] = 1;
            ((void (*)(BYTE *))(scholarBase + 0x97150))(equipTop);
            ArmorItemRef emptyRef = {0, 0, 0xffff, 0};
            ((void (*)(BYTE *, const ArmorItemRef *))(scholarBase + 0x8f7c0))(equipTop + 0x1ff8, &emptyRef);
        }
    }

cleanup:
    for (int s = 0; s < 4; ++s) free(lists[s]);
    return equippedAny;
}

static void onEquipHelp(BYTE *equipTop)
{
    typedef BYTE (*IsActive)(BYTE *);
    if (!equipTop || !((IsActive)(*(void ***)equipTop)[0x48 / 8])(equipTop)) return;
    BYTE *manager = *(BYTE **)(scholarBase + 0x16148f0);
    BYTE *frontend = manager ? *(BYTE **)(manager + 0x22e0) : NULL;
    if (!frontend || ((BYTE (*)(BYTE *))(scholarBase + 0x500770))(frontend)) return;
    playScholarEquipSound(optimizeScholarArmor(equipTop));
}

static BOOL optimizeArmorLayout(BYTE *image)
{
    return !memcmp(image + 0x950a0, "\x40\x53\x48\x83\xec\x20\x48\x8b\x01\x48\x8b\xd9\xff\x50\x48\x84", 16) &&
           !memcmp(image + 0x95160, "\x40\x53\x48\x83\xec\x50\x48\x8b\x05\xe3\xca\x54\x01\x48\x33\xc4", 16) &&
           !memcmp(image + 0x97150, "\x40\x55\x41\x54\x41\x56\x41\x57\x48\x8d\xac\x24", 12) &&
           // Slot icons: cell address, icon and texture call, the cleared texture, and the four armor cells.
           !memcmp(image + 0x9723b, "\x49\x8b\x96\xd0\x00\x00\x00", 7) &&
           !memcmp(image + 0x97252, "\x48\x81\xc2\x28\x74\x00\x00", 7) &&
           !memcmp(image + 0x9727d, "\x48\x63\x4f\x10\x48\x6b\xc9\x58", 8) &&
           !memcmp(image + 0x98db9, "\x48\x8b\x52\x20", 4) &&
           !memcmp(image + 0x40c23, "\x44\x8b\xcd\x45\x33\xc0\x48\x8b\xce\x41\xff\x92\xe0\x00\x00\x00", 16) &&
           !memcmp(image + 0xb6f0fa, "\x49\x8b\xf8\x48\x8b\xd9\x4d\x85\xc0\x75\x15\x48\xc7\x01\x00\x00\x00\x00", 18) &&
           *(DWORD *)(image + 0x106fa1f) == 0x20 && *(DWORD *)(image + 0x106f852) == 0x21 &&
           *(DWORD *)(image + 0x106f9d2) == 0x22 && *(DWORD *)(image + 0x106fd72) == 0x23 &&
           !memcmp(image + 0x8f7c0, "\x40\x55\x56\x57\x41\x54\x41\x57\x48\x8d\xac\x24", 12) &&
           !memcmp(image + 0x35190, "\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x48\x89", 12) &&
           !memcmp(image + 0x380b0, "\x40\x53\x48\x81\xec\xe0\x00\x00\x00\x48\x8b\x05", 12) &&
           !memcmp(image + 0x1ac510, "\x48\x8b\x49\x10\xe9\x67\xb6\xff\xff", 9) &&
           !memcmp(image + 0x1009f0, "\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xec\x20\x48", 16) &&
           !memcmp(image + 0x101010, "\x40\x53\x48\x83\xec\x20\x33\xc0\x48\x8b\xda\x48\x89\x02\x48\x89", 16) &&
           !memcmp(image + 0x34b2e0, "\x48\x8b\x81\x98\x02\x00\x00\x0f\x57\xc9\x48\x85", 12) &&
           !memcmp(image + 0x34b340, "\x48\x8b\x81\xd0\x03\x00\x00\x0f\x57\xc9\x48\x85", 12) &&
           !memcmp(image + 0x34b390, "\x48\x8b\x41\x58\x0f\x57\xc9\x48\x85\xc0\x74\x0c", 12) &&
           !memcmp(image + 0x4ffb20, "\x48\x8b\x81\x38\x01\x00\x00\xc3", 8) &&
           !memcmp(image + 0x500770, "\x48\x8b\x89\xf0\x00\x00\x00\x48\x85\xc9\x0f\x85", 12) &&
           !memcmp(image + 0x40e70, "\x48\x89\x5c\x24\x18\x57\x48\x81\xec\x40\x01\x00", 12) &&
           !memcmp(image + 0x40f90, "\x48\x89\x4c\x24\x08\x53\x48\x83\xec\x20\x48\x8d", 12) &&
           !memcmp(image + 0xafe4a0, "\x48\x8d\x05\xa9\x7f\x6d\x00\x48\x89\x01\xc3", 11);
}
