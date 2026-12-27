#pragma once
#include "ArmorOptimizer.h"

extern "C" {
volatile LONG armorTargetPercent = ArmorTargetDefault;
volatile LONG armorStatTenths[ArmorStatCount] = ARMOR_DEFAULT_TENTHS;
}

namespace {
struct ArmorStatDef {
    const wchar_t *label;
    const wchar_t *key;
};

constexpr ArmorStatDef armorStats[ArmorStatCount] = {
    {L"Strike Defense", L"Strike"},
    {L"Slash Defense", L"Slash"},
    {L"Thrust Defense", L"Thrust"},
    {L"Magic Defense", L"Magic"},
    {L"Fire Defense", L"Fire"},
    {L"Lightning Defense", L"Lightning"},
    {L"Dark Defense", L"Dark"},
    {L"Poise", L"Poise"},
    {L"Poison Resistance", L"Poison"},
    {L"Bleed Resistance", L"Bleed"},
    {L"Petrify Resistance", L"Petrify"},
    {L"Curse Resistance", L"Curse"}
};

constexpr int armorRowCount = 1 + ArmorStatCount;

void loadArmorSettings(const wchar_t *path)
{
    int target = GetPrivateProfileIntW(L"OptimizeArmor", L"EquipWeightPercent", ArmorTargetDefault, path);
    InterlockedExchange(&armorTargetPercent, target >= ArmorTargetMin && target <= ArmorTargetMax ? target : ArmorTargetDefault);
    for (int i = 0; i < ArmorStatCount; ++i) {
        wchar_t raw[32] = {};
        GetPrivateProfileStringW(L"OptimizeArmor", armorStats[i].key, L"", raw, ARRAYSIZE(raw), path);
        InterlockedExchange(&armorStatTenths[i], parseArmorTenths(raw, armorDefaultTenths[i]));
    }
}

bool saveArmorValue(const wchar_t *path, int index, int value)
{
    wchar_t text[16];
    if (!index) swprintf(text, ARRAYSIZE(text), L"%d", value);
    else swprintf(text, ARRAYSIZE(text), L"%d.%d", value / 10, value % 10);
    return WritePrivateProfileStringW(L"OptimizeArmor", index ? armorStats[index - 1].key : L"EquipWeightPercent", text, path) != FALSE;
}

bool moveArmorSetting(const wchar_t *path, int index, int delta)
{
    if (index < 0 || index >= armorRowCount) return true;
    int current = index ? InterlockedCompareExchange(&armorStatTenths[index - 1], 0, 0) :
        InterlockedCompareExchange(&armorTargetPercent, 0, 0);
    int next = index ? clampArmorTenths(current + delta) : clampArmorTarget(current + delta);
    if (next == current) return true;
    if (!saveArmorValue(path, index, next)) return false;
    if (!index) InterlockedExchange(&armorTargetPercent, next);
    else InterlockedExchange(&armorStatTenths[index - 1], next);
    return true;
}

bool resetArmorSettings(const wchar_t *path)
{
    if (!WritePrivateProfileStringW(L"OptimizeArmor", nullptr, nullptr, path)) return false;
    InterlockedExchange(&armorTargetPercent, ArmorTargetDefault);
    for (int i = 0; i < ArmorStatCount; ++i)
        InterlockedExchange(&armorStatTenths[i], armorDefaultTenths[i]);
    return true;
}

int armorPanelHeight(int height) { return height * 35; }

BOOL drawArmorPanel(HDC dc, int width, int height, int selectedRow, bool failed)
{
    SetTextColor(dc, RGB(220, 205, 175));
    RECT subBox = {height * 3, height * 33 / 10, width - height * 3, height * 47 / 10};
    BOOL drawn = DrawTextW(dc, L"Base: Physical Defense (1.0x)", -1, &subBox,
                           DT_CENTER | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX) != 0;
    int split = width * 3 / 5;
    int target = InterlockedCompareExchange(&armorTargetPercent, 0, 0);
    for (int i = 0; i < armorRowCount; ++i) {
        int top = height * 5 + i * height * 18 / 10;
        SetTextColor(dc, selectedRow == i ? RGB(214, 177, 106) : RGB(255, 255, 255));
        RECT labelBox = {height * 3, top, split, top + height * 16 / 10};
        RECT valueBox = {split, top, width - height * 3, top + height * 16 / 10};
        wchar_t value[48];
        const wchar_t *name = i ? armorStats[i - 1].label : L"Equip Weight";
        if (!i) swprintf(value, ARRAYSIZE(value), L"< %d%%%ls >", target, target == ArmorTargetDefault ? L" (default)" : L"");
        else {
            int tenths = InterlockedCompareExchange(&armorStatTenths[i - 1], 0, 0);
            swprintf(value, ARRAYSIZE(value), L"< %d.%dx%ls >", tenths / 10, tenths % 10,
                     tenths == armorDefaultTenths[i - 1] ? L" (default)" : L"");
        }
        drawn = DrawTextW(dc, name, -1, &labelBox, DT_LEFT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX) &&
                DrawTextW(dc, value, -1, &valueBox, DT_RIGHT | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX) && drawn;
    }
    const wchar_t *status = failed ? L"Could not save settings" :
        L"D-pad: 1% / 0.1x. LB/RB or PgDn/PgUp: 10% / 1.0x. Y / R: Reset defaults. SELECT on Equipment screen.";
    SetTextColor(dc, RGB(255, 255, 255));
    RECT statusBox = {height * 3, height * 29, width - height * 3, armorPanelHeight(height) - height};
    return DrawTextW(dc, status, -1, &statusBox, DT_LEFT | DT_TOP | DT_NOPREFIX | DT_WORDBREAK) && drawn;
}
}
