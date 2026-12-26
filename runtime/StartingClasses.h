#pragma once
#include "GameplayParams.h"

// PARAM files arrive here after the game loads regulation data.
// Only the eight starting classes change. Default, gifts and NPCs stay intact.
static BOOL applyClasses(BYTE *data, size_t size)
{
    static const unsigned ids[] = {20,30,50,70,80,90,100,110};
    BYTE *rows[8] = {0};
    ParamTable table;
    if (!openParam(&table, data, size, "PLAYER_STATUS_PARAM")) return FALSE;
    for (size_t i = 0; i < table.count; ++i) {
        unsigned id;
        BYTE *row = paramRow(&table, i, 28, &id);
        for (size_t j = 0; j < 8; ++j) {
            if (id != ids[j]) continue;
            if (rows[j] || !row) return FALSE;
            rows[j] = row;
        }
    }
    for (size_t i = 0; i < 8; ++i)
        if (!rows[i] || (i && rows[i] < rows[i-1] + 28)) return FALSE;

    // PLAYER_STATUS_PARAM: SL, VGR, reserved dword, END, ATN, VIT, STR, DEX, INT, FTH, ADP.
    static const WORD levelAndVigor[] = {1,6};
    static const WORD attributes[] = {6,6,6,6,6,6,6,6};
    for (size_t i = 0; i < 8; ++i) {
        memcpy(rows[i] + 4, levelAndVigor, sizeof(levelAndVigor));
        memcpy(rows[i] + 12, attributes, sizeof(attributes));
    }
    return TRUE;
}

static void captureUpgradeParam(BYTE *data, size_t size);

typedef BOOLEAN (*LoadParam)(void *, BYTE *, int);
static LoadParam loadParam;
static BOOLEAN loadGameParam(void *resource, BYTE *data, int size)
{
    if (size > 0) {
        captureUpgradeParam(data, (size_t)size);
        if (!applyClasses(data, (size_t)size) && !applyHealing(data, (size_t)size) &&
            !applyHollowingFloor(data, (size_t)size) && !applyShopPrices(data, (size_t)size) &&
            !applySellPrices(data, (size_t)size))
            applyBlocking(data, (size_t)size);
    }
    return loadParam(resource, data, size);
}
