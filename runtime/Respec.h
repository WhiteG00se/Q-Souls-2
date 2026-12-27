#pragma once
#include <stddef.h>
#include "SellText.h"
#include "ArmorText.h"

static BYTE *scholarBase;
#define NATIVE(rva, result, ...) ((result (*)(__VA_ARGS__))(scholarBase + (rva)))

// The level screen edits this draft. Scholar applies it only after confirmation.
typedef struct {
    short stats[9];
    BYTE derived[0xc8 - 18];
    int level;
    short delta[11], assigned, perLevel, available;
    int bought, original, target, souls, remaining, price;
    BYTE vessel;
} LevelDraft;
_Static_assert(offsetof(LevelDraft, vessel) == 0x100, "Scholar level draft");

enum { RespecMinimum = 5 };

volatile LONG levelCap; // Set in the Q Souls menu; 0 means no cap.
static const LevelDraft *loweredDraft; // Set while the Level Cap lowers the character.

static BYTE canLower(LevelDraft *d, unsigned stat)
{
    if (stat >= 9) return 0;
    if (d->vessel) return NATIVE(0x1fb6e0, BYTE, LevelDraft *, unsigned)(d, stat);
    // Older saves can start below the minimum. Allow undoing a pending increase.
    return d->stats[stat] > RespecMinimum || d->delta[stat] > 0;
}

static BYTE lowerStat(LevelDraft *d, unsigned stat)
{
    if (!canLower(d, stat)) return 0;
    if (d->delta[stat] > 0)
        return NATIVE(0x1fb890, BYTE, LevelDraft *, unsigned)(d, stat);
    // Native decrease requires a positive allocation. Preserve the signed
    // change while it recalculates derived stats and releases one point.
    short before = d->delta[stat];
    d->delta[stat] = 1;
    BYTE ok = NATIVE(0x1fb890, BYTE, LevelDraft *, unsigned)(d, stat);
    d->delta[stat] = before - (ok != 0);
    return ok;
}

static BYTE canBuy(LevelDraft *d)
{
    // Native undo refunds pending purchases first. Once those are gone,
    // a decrease leaves a free point that must be spent before buying.
    int limit = d->vessel || !levelCap ? 1000 : levelCap;
    return !d->available && d->remaining >= d->price && d->target < limit;
}

static int levelChanged(LevelDraft *d)
{
    if (d->bought) return d->bought;
    for (unsigned i = 0; i < 9; ++i)
        if (d->delta[i]) return 1;
    return 0;
}

static BYTE validLevel(LevelDraft *d)
{
    if (d == loweredDraft) return 1;
    if (d->vessel || d->bought)
        return NATIVE(0x1fbd70, BYTE, LevelDraft *)(d);
    // Native validation requires a purchase. For a free redistribution,
    // require the same final level, soul balance and total stat points.
    if (!levelChanged(d) || d->available || d->assigned || d->remaining < 0 || d->remaining != d->souls ||
        d->level != d->original || d->target != d->original) return 0;
    int net = 0;
    for (unsigned i = 0; i < 9; ++i) {
        if (d->delta[i] < 0 && d->stats[i] < RespecMinimum) return 0;
        net += d->delta[i];
    }
    return net == 0;
}

// The native preview adds unassigned points to its recalculated stat level.
// Only pending purchases should change the level shown during redistribution.
static int previewOffset(LevelDraft *d)
{
    return d->vessel ? d->available : d->target - d->level;
}

// Negative values are display-only markers between the price lookup and
// its text widget. The draft's actual purchase price stays untouched.
static int previewPrice(LevelDraft *d)
{
    return !d->vessel && d->available > 0 ? -d->available : d->price;
}

// The price row normally shows a max-level label when all effective stats
// are capped. While redistributing, check the edited base stats instead.
static short priceRowStat(LevelDraft *d, unsigned stat)
{
    if (!d->vessel && d->available > 0 && stat < 9) return d->stats[stat];
    return NATIVE(0x38d510, short, LevelDraft *, unsigned)(d, stat);
}

typedef void *(*ResolvePriceRow)(BYTE *, void *, int, int, int, BYTE);
typedef void (*SetPriceStyle)(BYTE *, int, BYTE, float);

static void drawPrice(BYTE *widget, int value, ResolvePriceRow resolve, SetPriceStyle style,
                      void (*number)(void *, int))
{
    _Alignas(16) BYTE row[0x90];
    if (value < 0) {
        // Resolve the parent from the price text's layout (+0x58 - 0x30).
        void *layout = *(void **)(widget + 0x28);
        resolve(row, layout, 0x11, 0, 0, 0);
        style(row + 0x40, 0x99, 0, 0.0f);
        // Each color has its own text field. Fetch the visible one after switching.
        resolve(row, layout, 0x11, 0, 0, 1);
        widget = row + 0x30;
        value = -value;
    }
    number(widget, value);
}

static void showPrice(BYTE *widget, int value)
{
    drawPrice(widget, value, (ResolvePriceRow)(scholarBase + 0xca8a0),
              (SetPriceStyle)(scholarBase + 0x20bd0), NATIVE(0x29890, void, void *, int));
}

typedef struct {
    void *vtable;
    int state, previous, id;
} LevelRow;
typedef struct {
    BYTE header[0x28];
    int selected;
    BYTE padding[0x38 - 0x2c];
    LevelRow **rows;
    int count;
} LevelMenu;

enum { RowDisabled = 2, RowIdle = 3, RowFocused = 4 };

// Scholar edits the stat at +0x28, but navigates from the row in state 4.
// Restore focus before the native widget update, including on first open.
static void focusLevel(LevelMenu *menu, DWORD *input)
{
    if (!menu->rows || menu->count != 10) return;
    int first = -1;
    for (int i = 0; i < 10; ++i) {
        LevelRow *row = menu->rows[i];
        if (!row || row->id != i) return;
        if (first < 0 && row->state != RowDisabled) first = i;
    }
    if (first < 0) return;
    if ((unsigned)menu->selected >= 10 || menu->rows[menu->selected]->state == RowDisabled)
        menu->selected = first;

    // This call site receives the level screen's private input copy. Consume
    // vertical movement once and leave horizontal edits and confirmation native.
    if (!(input[0] & 0x100)) {
        // Scholar requires a fresh press to wrap at either end of the list.
        unsigned up = input[menu->selected == 0 ? 0 : 1] & 1;
        unsigned down = input[menu->selected == 9 ? 0 : 1] & 2;
        if (up || down) {
            int step = up ? 9 : 1;
            do {
                menu->selected = (menu->selected + step) % 10;
            } while (menu->rows[menu->selected]->state == RowDisabled);
        }
        input[0] &= ~3u;
        input[1] &= ~3u;
    }
    for (int i = 0; i < 10; ++i) {
        LevelRow *row = menu->rows[i];
        if (i == menu->selected) row->state = RowFocused;
        else if (row->state == RowFocused) row->state = RowIdle;
    }
}

static void levelInput(LevelMenu *menu, float elapsed, BYTE blocked, DWORD *input)
{
    LevelDraft *draft = (LevelDraft *)((BYTE *)menu + 0x1cb0);
    if (!blocked && !draft->vessel) focusLevel(menu, input);
    NATIVE(0x1093b0, void, LevelMenu *, float, BYTE, DWORD *)(menu, elapsed, blocked, input);
}

// Reuse the bonfire's submenu job and return-to-bonfire callback. The
// native factory handles IDs 1..4. Only our menu entries request the others.
enum { LevelSubmenu = 5, SellSubmenu = 6, InfuseSubmenu = 7 };
static DWORD openingThread;
static int openingSubmenu;
static void *openSubmenu(void *scene, void *result, int id)
{
    openingSubmenu = id;
    openingThread = GetCurrentThreadId();
    void *job = NATIVE(0xd90b0, void *, void *, void *)(scene, result);
    openingThread = 0;
    return job;
}
static void *openLevel(void *scene, void *result) { return openSubmenu(scene, result, LevelSubmenu); }
static void *openSell(void *scene, void *result) { return openSubmenu(scene, result, SellSubmenu); }
static void *openInfuse(void *scene, void *result) { return openSubmenu(scene, result, InfuseSubmenu); }

static void *submenuJob(void *job, void *owner, void *factory, int id)
{
    if (openingThread == GetCurrentThreadId()) id = openingSubmenu;
    return NATIVE(0x56450, void *, void *, void *, void *, int)(job, owner, factory, id);
}

// A cached layout skips row creation on re-entry. Give each bonfire
// Level Up group its own PlayerLevelUpLayoutScene for its lifetime.
enum { LevelGroupSize = 0x1dd0, LevelLayoutSize = 0x158 };

static BOOL ownsLevelLayout(BYTE *group)
{
    return *(uintptr_t *)(group + 0xc8) == (uintptr_t)group + LevelGroupSize;
}

static void afterLevelConfirm(BYTE *group)
{
    // Scholar resets selection to row zero next. Keep our group active
    // so the cursor can receive input after the dialog closes.
    if (!ownsLevelLayout(group)) NATIVE(0x105b00, void, BYTE *)(group);
}

static void destroyLevel(BYTE *group)
{
    BOOL owned = ownsLevelLayout(group);
    NATIVE(0xc8020, void, BYTE *)(group);
    if (owned) NATIVE(0x20890, void, BYTE *)(group + LevelGroupSize);
}

// The merchants' sell screen reads its layout pair at +0x108. The bonfire
// keeps the same pair for its item box at +0x300.
static void *sellGroup(BYTE *scene, void *heap)
{
    void *group = NATIVE(0x833320, void *, size_t, size_t, void *)(0x3dd0, 8, heap);
    return group ? NATIVE(0xae920, void *, void *, BYTE *)(group, scene + 0x300 - 0x108) : NULL;
}

static void *infuseGroup(BYTE *scene, void *heap);

static void *bonfireGroup(BYTE *scene, void *heap, int id)
{
    if (id == SellSubmenu) return sellGroup(scene, heap);
    if (id == InfuseSubmenu) return infuseGroup(scene, heap);
    if (id != LevelSubmenu) return NATIVE(0xd87c0, void *, BYTE *, void *, int)(scene, heap, id);
    size_t size = LevelGroupSize + LevelLayoutSize;
    BYTE *group = NATIVE(0x833320, void *, size_t, size_t, void *)(size, 8, heap);
    if (!group) return NULL;
    memset(group, 0, size);
    BYTE *layout = group + LevelGroupSize;
    NATIVE(0xc7c70, void *, BYTE *, void *, int)(layout, *(void **)(scene + 0x118), 1);
    // Match Scholar's ordinary Level Up constructor and temporary cleanup.
    _Alignas(16) BYTE options[0x168];
    NATIVE(0xc8290, void *, BYTE *)(options);
    NATIVE(0xc7a80, void *, void *, BYTE *, BYTE *)(group, layout, options);
    NATIVE(0x1fb520, void, BYTE *)(options + 0x58);
    if (*(size_t *)(options + 0x30) >= 8) {
        void ***allocator = *(void ****)(options + 0x38);
        ((void (*)(void *, void *))(*allocator)[13])(allocator, *(void **)(options + 0x18));
    }
    return group;
}

typedef struct {
    void *vtable;
    int references, padding;
    void *(*invoke)(void *, void *);
    intptr_t adjustment;
    void *scene;
} BonfireAction;

static const wchar_t *levelTitle(unsigned language)
{
    // Same order as Scholar's message directory table at 0x1588140.
    static const wchar_t *const titles[] = {
        L"レベルアップ・能力再配分", L"Level Up & Respec",
        L"Monter de niveau et réattribuer", L"Levelaufstieg & Neuverteilung",
        L"Sali di livello e ridistribuisci", L"Subir de nivel y redistribuir",
        L"레벨 업 및 능력치 재분배", L"升級與能力重分配",
        L"Повышение уровня и перераспределение", L"Awans i ponowny przydział",
        L"Subir de nível e redistribuir", L"Subir de nivel y redistribuir"
    };
    return titles[language < ARRAYSIZE(titles) ? language : 1];
}

static const wchar_t qualityLabel[] = L"Q Souls";

static DWORD scholarLanguage(void) { return *(DWORD *)(scholarBase + 0x1616cb8); }

typedef void *(*AppendRow)(void *, const wchar_t *, BonfireAction **);
static void addSubmenu(AppendRow append, void *menu, const wchar_t *label, const BonfireAction *original,
                       void *(*open)(void *, void *))
{
    if (!original) return;
    void *heap = NATIVE(0x46bd0, void *, void)();
    BonfireAction *action = NATIVE(0x833320, void *, size_t, size_t, void *)(sizeof(*action), 8, heap);
    if (!action) return;
    *action = (BonfireAction){original->vtable, 0, 0, open, 0, original->scene};
    NATIVE(0x833650, void, int *)(&action->references);
    append(menu, label, &action); // consumes the reference
}

static const wchar_t *torchLabel(unsigned language);
static const wchar_t *burnBossSoulsLabel(unsigned language);
static BOOL canLightTorch(void);
static const wchar_t *infuseLabel(unsigned language);

// Appends our nine bonfire rows alongside up to six native rows (list capacity is 256).
static void *addRows(void *menu, const wchar_t *label, BonfireAction **original)
{
    AppendRow append = (AppendRow)(scholarBase + 0x2b240);
    const SellText *text = sellText(scholarLanguage());
    // Appending the native row (Attune spells) consumes its action.
    BonfireAction copy, *native = NULL;
    if (*original) {
        copy = **original;
        native = &copy;
    }
    addSubmenu(append, menu, levelTitle(scholarLanguage()), native, openLevel);
    append(menu, label, original);
    addSubmenu(append, menu, infuseLabel(scholarLanguage()), native, openInfuse);
    // The list confirmation handler opens our panel without starting a submenu job.
    BonfireAction *none = NULL;
    append(menu, text->upgrade, &none);
    append(menu, text->duplicates, &none);
    addSubmenu(append, menu, text->items, native, openSell);
    append(menu, burnBossSoulsLabel(scholarLanguage()), &none);
    append(menu, qualityLabel, &none);
    append(menu, armorLabel(scholarLanguage()), &none);
    append(menu, torchLabel(scholarLanguage()), &none);
    return NATIVE(0x2c680, void *, void *, BYTE)(menu, (BYTE)canLightTorch());
}
#undef NATIVE

typedef struct { DWORD site, target; void *handler; } CallPatch;
static const CallPatch levelCalls[] = {
    {0xca0d4, 0x105b00, afterLevelConfirm}, {0xc81bf, 0xc8020, destroyLevel},
    {0xce3de, 0x1093b0, levelInput},
    {0xcd105, 0x1fb960, previewOffset}, {0xcd2ab, 0x1fb940, previewPrice},
    {0xcd305, 0x38d510, priceRowStat}, {0xcd3ca, 0x29890, showPrice},
    {0xd72bb, 0x2b240, addRows}, {0xd9113, 0x56450, submenuJob},
    {0xd73f1, 0xd87c0, bonfireGroup},
    {0xce1aa, 0x1fb6e0, canLower}, {0xce1bc, 0x1fb890, lowerStat},
    {0xc9eb3, 0x1fb7b0, canBuy},
    {0xcd5cf, 0x1fb930, levelChanged}, {0xcd751, 0x1fb930, levelChanged},
    {0xce27b, 0x1fb930, levelChanged},
    {0xc9ff4, 0x1fbd70, validLevel}, {0x38b1d1, 0x1fbd70, validLevel}
};

static BOOL matchCalls(BYTE *image, const CallPatch *calls, size_t count)
{
    for (size_t i = 0; i < count; ++i) {
        DWORD site = calls[i].site, displacement;
        memcpy(&displacement, image + site + 1, 4);
        if (image[site] != 0xe8 || site + 5 + displacement != calls[i].target) return FALSE;
    }
    return TRUE;
}

static BOOL levelLayout(BYTE *image)
{
    return matchCalls(image, levelCalls, ARRAYSIZE(levelCalls)) &&
           !memcmp(image + 0xc654a, "\x48\x8d\x97\x58\x01\x00\x00", 7) &&
           !memcmp(image + 0xcd338, "\xe8\x63\xd5\xff\xff", 5) &&
           !memcmp(image + 0xcd146, "\x81\xc3\x98\x00\x00\x00", 6);
}

// Place jump stubs within rel32 range in the existing Present dispatch page.
static BOOL installCalls(BYTE *image, BYTE *stubs, const CallPatch *calls, size_t count)
{
    DWORD old;
    if (!VirtualProtect(stubs, 16*count, PAGE_EXECUTE_READWRITE, &old)) return FALSE;
    for (size_t i = 0; i < count; ++i) {
        BYTE *stub = stubs + 16*i;
        memcpy(stub, "\xff\x25\0\0\0\0", 6);
        memcpy(stub + 6, &calls[i].handler, 8);
    }
    if (!VirtualProtect(stubs, 16*count, PAGE_EXECUTE_READ, &old)) return FALSE;
    FlushInstructionCache(GetCurrentProcess(), stubs, 16*count);
    for (size_t i = 0; i < count; ++i) {
        BYTE *operand = image + calls[i].site + 1;
        DWORD disp = (DWORD)((uintptr_t)(stubs + 16*i) - (uintptr_t)(operand + 4));
        if (!VirtualProtect(operand, 4, PAGE_EXECUTE_READWRITE, &old)) return FALSE;
        memcpy(operand, &disp, 4);
        FlushInstructionCache(GetCurrentProcess(), operand, 4);
        if (!VirtualProtect(operand, 4, old, &old)) return FALSE;
    }
    return TRUE;
}
