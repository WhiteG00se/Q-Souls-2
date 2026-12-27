#pragma once
#include "BurnBossSouls.h"

namespace {
bool burning = false;
const wchar_t *burnTitle = L"Burn Boss Souls";
int heldSouls[BossSoulRecipeCount], heldCounts[BossSoulRecipeCount];
int heldSoulCount = 0, burnIndex = 0;
wchar_t burnStatus[160] = {};

void refreshHeldBossSouls(int preferredRecipe = -1)
{
    heldSoulCount = listHeldBossSouls(heldSouls, heldCounts, BossSoulRecipeCount);
    if (!heldSoulCount) {
        burnIndex = 0;
        return;
    }
    if (preferredRecipe >= 0) {
        for (int i = 0; i < heldSoulCount; ++i) {
            if (heldSouls[i] == preferredRecipe) {
                burnIndex = i;
                return;
            }
        }
    }
    if (burnIndex >= heldSoulCount) burnIndex = heldSoulCount - 1;
}

void moveBurnBossSouls(int delta)
{
    if (heldSoulCount <= 1) return;
    burnIndex = (burnIndex + (delta < 0 ? heldSoulCount - 1 : 1)) % heldSoulCount;
    burnStatus[0] = 0;
    ++revision;
}

void confirmBurnBossSouls()
{
    if (!heldSoulCount) return;
    int recipeIdx = heldSouls[burnIndex];
    const BossSoulRecipe *recipe = bossSoulRecipe(recipeIdx);
    if (recipe && burnBossSoul(recipeIdx)) {
        swprintf(burnStatus, ARRAYSIZE(burnStatus), L"Burned %ls (+%u souls).", recipe->name, recipe->souls);
        refreshHeldBossSouls(recipeIdx);
    } else {
        wcscpy(burnStatus, L"Could not burn boss soul.");
    }
    ++revision;
}

int burnPanelHeight(int height) { return height * 24; }

BOOL drawBurnBossSouls(HDC dc, int width, int height)
{
    BOOL drawn = TRUE;
    if (!heldSoulCount) {
        SetTextColor(dc, RGB(255, 255, 255));
        RECT emptyBox = {height * 3, height * 5, width - height * 3, height * 11};
        drawn = DrawTextW(dc, L"No boss souls in inventory.", -1, &emptyBox, DT_CENTER | DT_TOP | DT_NOPREFIX | DT_WORDBREAK) != 0 && drawn;
        if (*burnStatus) {
            RECT statusBox = {height * 3, height * 12, width - height * 3, height * 17};
            drawn = DrawTextW(dc, burnStatus, -1, &statusBox, DT_CENTER | DT_TOP | DT_NOPREFIX | DT_WORDBREAK) != 0 && drawn;
        }
        RECT hintBox = {height * 3, height * 20, width - height * 3, height * 23};
        drawn = DrawTextW(dc, L"B / Esc: Back", -1, &hintBox, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX) != 0 && drawn;
        return drawn;
    }
    const BossSoulRecipe *recipe = bossSoulRecipe(heldSouls[burnIndex]);
    if (!recipe) return FALSE;
    wchar_t header[160], countText[16] = {};
    if (heldCounts[burnIndex] > 1) swprintf(countText, ARRAYSIZE(countText), L" x%d", heldCounts[burnIndex]);
    swprintf(header, ARRAYSIZE(header), L"< %ls%ls (%d/%d) >", recipe->name, countText, burnIndex + 1, heldSoulCount);
    SetTextColor(dc, RGB(214, 177, 106));
    RECT selectorBox = {height * 2, height * 4, width - height * 2, height * 6};
    drawn = DrawTextW(dc, header, -1, &selectorBox, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX) != 0 && drawn;

    SetTextColor(dc, RGB(255, 255, 255));
    wchar_t body[512];
    int pos = swprintf(body, ARRAYSIZE(body), L"Souls: +%u\n\nItems:", recipe->souls);
    if (pos < 0) pos = 0;
    if (!recipe->rewardCount) {
        swprintf(body + pos, ARRAYSIZE(body) - pos, L" None");
    } else {
        for (int i = 0; i < recipe->rewardCount && (size_t)pos < ARRAYSIZE(body); ++i) {
            int added = swprintf(body + pos, ARRAYSIZE(body) - pos, L"\n- %ls", recipe->rewards[i].name);
            if (added < 0) break;
            pos += added;
        }
    }
    RECT bodyBox = {height * 3, height * 7, width - height * 3, height * 17};
    drawn = DrawTextW(dc, body, -1, &bodyBox, DT_LEFT | DT_TOP | DT_NOPREFIX | DT_WORDBREAK) != 0 && drawn;
    if (*burnStatus) {
        RECT statusBox = {height * 3, height * 17, width - height * 3, height * 20};
        drawn = DrawTextW(dc, burnStatus, -1, &statusBox, DT_LEFT | DT_TOP | DT_NOPREFIX | DT_WORDBREAK) != 0 && drawn;
    }
    RECT hintBox = {height * 2, height * 20, width - height * 2, height * 23};
    drawn = DrawTextW(dc, L"Left / Right: Switch   A: Burn   B: Back", -1, &hintBox, DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX) != 0 && drawn;
    return drawn;
}
}
