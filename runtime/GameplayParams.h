#pragma once
#include "ParamTable.h"

static BOOL applyHollowingFloor(BYTE *data, size_t size)
{
    ParamTable table;
    unsigned id;
    if (!openParam(&table, data, size, "CRIMINAL_AND_DECEASED_PARAM") || table.count != 1)
        return FALSE;
    BYTE *row = paramRow(&table, 0, 12, &id);
    if (!row || id != 0) return FALSE;

    row[8] = 80; // Minimum max HP percentage.
    row[9] = 80; // Minimum for Wretches.
    return TRUE;
}

// Healing miracle range and blocking stats. Field offsets: soulsmods/Paramdex DS2S.
enum { DamageRow = 124, ReinforceRow = 244, HealRows = 26, ExcerptHeal = 32030001, AllyTarget = 8 };

static float healRadius(unsigned id)
{
    if (id == ExcerptHeal) return 40;
    unsigned variant = id % 10000;
    if (variant < 10 || variant > 14) return 0; // Base and four Faith tiers.
    switch (id / 10000) {
    case 3201: case 3202: case 3204: return 40; // Heal, Med Heal, Great Heal
    case 3205: case 3208: return 60;            // Soothing and Bountiful Sunlight
    default: return 0;
    }
}

static BOOL applyHealing(BYTE *data, size_t size)
{
    ParamTable table;
    BYTE *rows[HealRows];
    float radii[HealRows];
    size_t found = 0;
    if (!openParam(&table, data, size, "DAMAGE_PARAM")) return FALSE;
    // Enemy and system damage use the same type but contain none of these rows.
    for (size_t i = 0; i < table.count; ++i) {
        unsigned id;
        BYTE *row = paramRow(&table, i, DamageRow, &id);
        float radius = healRadius(id);
        if (!radius) continue;
        if (!row || found == HealRows) return FALSE;
        rows[found] = row;
        radii[found++] = radius;
    }
    if (found != HealRows) return FALSE;
    for (size_t i = 0; i < HealRows; ++i) {
        float expanded;
        memcpy(&expanded, rows[i] + 0x74, 4);
        memcpy(rows[i] + 0x34, &radii[i], 4);
        // Sunlight miracles expand to a second radius; zero means no expansion.
        if (expanded) memcpy(rows[i] + 0x74, &radii[i], 4);
        // Excerpt targets only its caster (4). The others already use caster and allies (12).
        rows[i][0x40] |= AllyTarget;
    }
    return TRUE;
}

// First reinforcement ID of each run of equipment in the same block class.
// Class 0 stays vanilla: bows, NPC-only rows and unknown equipment.
static int blockClass(unsigned id)
{
    static const struct { unsigned first; int type; } groups[] = {
        {0,0}, {1000,2} /* daggers, straight swords */, {1400,3} /* thrusting swords */,
        {1600,2} /* curved swords, katanas */, {1800,3} /* greatswords */, {2000,2} /* axes */,
        {2100,3} /* Silverblack Sickle */, {2200,4} /* greataxes */, {2400,3} /* hammers */,
        {2600,4} /* great hammers */,
        {2800,3} /* spears */, {2900,4} /* lances, Smelter Hammer */, {3000,3} /* scythes, halberds */,
        {3350,4} /* Drakekeeper's Warpick */, {3370,3} /* Wrathful Axe, fists, claws */, {3600,2} /* whips */,
        {3800,1} /* staves */, {3910,3} /* Pilgrim's Spontoon */, {3930,1} /* staves, chimes */,
        {4200,0} /* bows */, {4630,2} /* Shield Crossbow */, {4640,0}, {5000,3} /* curved greatswords */,
        {5200,4} /* ultra greatswords */, {5300,2} /* twinblades */, {5400,1} /* pyromancy flames */,
        {5500,2} /* DLC dagger, straight sword, axe */, {5530,3} /* Homunculus Mace */,
        {5540,1} /* Transgressor's Staff */, {6000,2} /* torch */, {6001,0}, {11000,2} /* small shields */,
        {11200,3} /* medium shields */, {11500,4} /* greatshields */, {11700,2} /* small shields */,
        {11720,3} /* medium shields */, {11740,4} /* greatshields */, {11800,3} /* medium shields */,
        {11840,2} /* Transgressor's Leather Shield */, {11841,0}
    };
    size_t i = ARRAYSIZE(groups) - 1;
    while (id < groups[i].first) --i;
    return groups[i].type;
}

static BOOL applyBlocking(BYTE *data, size_t size)
{
    static const struct { float physical, low, high; } classes[] = {{70,40,44}, {85,50,55}, {88,60,66}, {91,70,77}};
    ParamTable table;
    unsigned id;
    if (!openParam(&table, data, size, "WEAPON_REINFORCE_PARAM")) return FALSE;
    for (size_t i = 0; i < table.count; ++i)
        if (!paramRow(&table, i, ReinforceRow, &id)) return FALSE;
    for (size_t i = 0; i < table.count; ++i) {
        BYTE *row = paramRow(&table, i, ReinforceRow, &id);
        int type = blockClass(id), maximum;
        float physical;
        memcpy(&physical, row + 0x50, 4);
        if (!type || physical <= 0) continue;
        --type;
        memcpy(row + 0x50, &classes[type].physical, 4);
        memcpy(&maximum, row + 0x48, 4); // +5 for boss equipment, otherwise +10.
        for (int level = 0; level <= 10; ++level) {
            float stability = level < maximum
                ? classes[type].low + (classes[type].high - classes[type].low) * level / maximum
                : classes[type].high;
            memcpy(row + 0x74 + 4*level, &stability, 4);
        }
    }
    return TRUE;
}

enum { ShopRow = 36, ShopPriceRate = 0x1c };

static BOOL isLifegem(unsigned item)
{
    return item == 60010000 || item == 60020000 || item == 60030000; // Lifegem, Radiant, Old Radiant
}

// Shops charge the item's base price times this rate. Trades with a rate of zero stay free.
static BOOL applyShopPrices(BYTE *data, size_t size)
{
    ParamTable table;
    BOOL original = FALSE;
    unsigned id, item;
    float rate;
    if (!openParam(&table, data, size, "SHOP_LINEUP_PARAM")) return FALSE;
    for (size_t i = 0; i < table.count; ++i) {
        BYTE *row = paramRow(&table, i, ShopRow, &id);
        if (!row) return FALSE;
        memcpy(&item, row, 4);
        memcpy(&rate, row + ShopPriceRate, 4);
        if (rate >= 1 && !isLifegem(item)) original = TRUE;
    }
    // Reduced rates are all below 1, so a table that is loaded twice is not reduced again.
    for (size_t i = 0; original && i < table.count; ++i) {
        BYTE *row = paramRow(&table, i, ShopRow, &id);
        memcpy(&item, row, 4);
        if (isLifegem(item)) continue;
        memcpy(&rate, row + ShopPriceRate, 4);
        rate *= 0.1f;
        memcpy(row + ShopPriceRate, &rate, 4);
    }
    return TRUE;
}

enum { ItemRow = 84, ItemBuyPrice = 0x30, ItemSellPrice = 0x34 };

// Items sell for 10% of their base price, which matches the reduced shop prices.
// Only Gilligan's 20% discount on his unlimited stock would allow a profit.
static BOOL applySellPrices(BYTE *data, size_t size)
{
    static const unsigned discounted[] = {
        2430000, 3410000, 3600000, 11400000,    // Reinforced Club, Claws, Whip, Wooden Shield
        21020100, 21020101, 21020102, 21020103, // Thief Mask, Black Leather set
        60240000, 60290000, 60600000            // Aromatic Ooze, Bleeding Serum, Lacerating Knife
    };
    ParamTable table;
    unsigned id;
    int buy, sell;
    if (!openParam(&table, data, size, "ITEM_PARAM")) return FALSE;
    for (size_t i = 0; i < table.count; ++i) {
        BYTE *row = paramRow(&table, i, ItemRow, &id);
        if (!row) return FALSE;
        for (size_t j = 0; j < ARRAYSIZE(discounted); ++j) {
            if (id != discounted[j]) continue;
            memcpy(&buy, row + ItemBuyPrice, 4);
            memcpy(&sell, row + ItemSellPrice, 4);
            if (sell > buy * 8 / 100) sell = buy * 8 / 100;
            memcpy(row + ItemSellPrice, &sell, 4);
        }
    }
    return TRUE;
}
