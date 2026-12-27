#pragma once
#include <stdio.h>
#include "StartingClasses.h"
#include "TitleMusic.h"
#include "Respec.h"
#include "LowerLevel.h"
#include "BonfireTorch.h"
#include "EldenRingInput.h"
#include "FallDamage.h"
#include "InfiniteRespawns.h"
#include "Hollowing.h"
#include "RiposteSpells.h"
#include "Durability.h"
#include "AuraEffects.h"
#include "Ammo.h"
#include "Infuse.h"
#include "SellDuplicates.h"
#include "UpgradeEquipment.h"
#include "OptimizeArmor.h"
#define BURN_BOSS_SOULS_RUNTIME
#include "BurnBossSouls.h"

// Scholar x64. Validate each original vtable target before changing any entry.
typedef void (*EnterState)(void *);
static EnterState enterMain, enterPrologue, enterGame, leaveTitle;
static EnterState enterTopMenu, leaveTopMenu;
static volatile LONG topMenuVisible;

static void skipLogo(void *state)
{
    // FeSubStateTitleLogo uses phase 4 for its normal no-animation exit.
    *(DWORD *)((BYTE *)state + 0x20) = 4;
}
static void onMain(void *state) { InterlockedExchange(&titleActive, 1); enterMain(state); }
// FeSubStateTitleTopMenu owns the native version labels. Music spans submenus.
static void onTopMenu(void *state) { enterTopMenu(state); InterlockedExchange(&topMenuVisible, 1); }
static void offTopMenu(void *state) { InterlockedExchange(&topMenuVisible, 0); leaveTopMenu(state); }
static void hideTitle(void)
{
    InterlockedExchange(&topMenuVisible, 0);
    InterlockedExchange(&titleActive, 0);
}
static void onPrologue(void *state) { hideTitle(); enterPrologue(state); }
static void onGame(void *state) { hideTitle(); enterGame(state); }
static void onLeave(void *state) { hideTitle(); leaveTitle(state); }

typedef void (*ListUpdate)(void *, float, BYTE, const DWORD *);
static ListUpdate updateList;
static void (*confirmList)(BYTE *, unsigned);
static EnterState leaveList, cancelList;
extern void openQuality(void *group);
extern void openArmor(void *group);
extern void openConfirm(void *group, const SellText *text, unsigned souls);
extern void openUpgradeConfirm(void *group, const SellText *text, unsigned items);
extern void openBurnBossSouls(void *group, const wchar_t *title);
extern BOOL confirmQuality(void *group);
extern BOOL cancelQuality(void *group);
extern void closeQuality(void *group);
extern BOOL qualityInput(void *group, BYTE inactive, const DWORD *buttons);
extern DWORD initializeQuality(const wchar_t *root, BYTE *image);

// Scholar's shared list stores the original label pointer in each row.
// Match our own pointer so hidden rows and other lists need no fixed index.
// The game turns confirm and cancel into these events and clears them from
// the input that onListUpdate gets, so an open panel handles them here.
static void onListConfirm(BYTE *group, unsigned index)
{
    if (confirmQuality(group)) return;
    BYTE *list = *(BYTE **)(group + 0xf8);
    if (list && !group[0x158] && index < *(size_t *)(list + 0x830) && index < 256) {
        uintptr_t rows = ((uintptr_t)(list + 0x28) + 7) & ~(uintptr_t)7;
        BYTE *item = ((BYTE **)rows)[index];
        const wchar_t *label = item ? *(const wchar_t **)(item + 0x10) : NULL;
        const SellText *text = sellText(scholarLanguage());
        if (label == qualityLabel) {
            openQuality(group);
            return;
        }
        if (label == text->upgrade) {
            openUpgradeConfirm(group, text, upgradeableItems(FALSE));
            return;
        }
        if (label == armorLabel(scholarLanguage())) {
            openArmor(group);
            return;
        }
        if (label == text->duplicates) {
            openConfirm(group, text, surplusSouls(FALSE));
            return;
        }
        if (label == burnBossSoulsLabel(scholarLanguage())) {
            openBurnBossSouls(group, label);
            return;
        }
        if (label == torchLabel(scholarLanguage())) {
            if (lightPlayerTorch()) cancelList(group);
            return;
        }
    }
    confirmList(group, index);
}

static void onListCancel(void *group)
{
    if (!cancelQuality(group)) cancelList(group);
}

static void onListUpdate(void *group, float dt, BYTE inactive, const DWORD *buttons)
{
    static const DWORD neutral[7] = {0};
    updateList(group, dt, inactive, qualityInput(group, inactive, buttons) ? neutral : buttons);
}

static void onListLeave(void *group)
{
    closeQuality(group);
    leaveList(group);
}

static const struct {
    DWORD slot, target;
    void **original;
    void *handler;
} scholarHooks[] = {
    {0x10c9e98, 0x1f8060, (void **)&singleWear, onSingleWear},
    {0x10c9ea0, 0x1f7f50, (void **)&groupWear, onGroupWear},
    {0x10ae170, 0x1d990, (void **)&updateList, onListUpdate},
    {0x10ae1a0, 0x1c1a0, (void **)&cancelList, onListCancel},
    {0x10ae200, 0x1d060, (void **)&leaveList, onListLeave},
    {0x10ae260, 0x1c320, (void **)&confirmList, onListConfirm},
    {0x10b4980, 0x950a0, NULL, onEquipHelp},
    {0x10bd960, 0xfd980, NULL, skipLogo},
    {0x10bda00, 0xfda10, (void **)&enterMain, onMain},
    {0x10bda70, 0xfde90, (void **)&enterTopMenu, onTopMenu},
    {0x10bda78, 0xfeb50, (void **)&leaveTopMenu, offTopMenu},
    {0x10bdbb0, 0xfdcd0, (void **)&enterPrologue, onPrologue},
    {0x10bdc00, 0xfde30, (void **)&enterGame, onGame},
    {0x10bc590, 0xef060, (void **)&leaveTitle, onLeave},
    {0x10d9b28, 0xb2e770, (void **)&loadParam, loadGameParam}
};

static BOOL scholarLayout(BYTE *image, size_t size, uintptr_t base)
{
    if (size < 0x1616cbc || !levelLayout(image) || !lowerLevelLayout(image) || !bonfireTorchLayout(image, base) || !fallDamageLayout(image) || !infiniteRespawnsLayout(image) || !hollowingLayout(image) || !riposteLayout(image) ||
        !matchCalls(image, durabilityCalls, ARRAYSIZE(durabilityCalls)) || !auraLayout(image) || !ammoLayout(image) || !infuseLayout(image) || !sellLayout(image) || !upgradeLayout(image) || !optimizeArmorLayout(image) || !burnBossSoulsLayout(image) || !eldenRingLayout(image)) return FALSE;
    if (*(uintptr_t *)(image + 0x10ae408) != base + 0x20bd0) return FALSE;
    if (*(uintptr_t *)(image + 0x11de698 + 0x40) != base + 0xb6d740) return FALSE;
    for (size_t i = 0; i < ARRAYSIZE(scholarHooks); ++i)
        if (*(uintptr_t *)(image + scholarHooks[i].slot) != base + scholarHooks[i].target) return FALSE;
    return !memcmp(image + 0x49cafb, "\xf3\x0f\x10\xbb\x24\x07\x00\x00\xf3\x0f\x5e\xf8", 12) &&
           !memcmp(image + 0x49b17f, "\xf3\x0f\x10\x8f\x90\x00\x00\x00", 8) &&
           !memcmp(image + 0x66c23, "\x4c\x8b\x08\x48\x8d\x54\x24\x60\x41\xb0\x01\x48\x8b\xc8\x41\xff\x91\x20\x01\x00\x00", 21) &&
           !memcmp(image + 0xfd9fb, "\xc7\x43\x20\x04\x00\x00\x00", 7) &&
           !memcmp(image + 0xf31245, "\x48\x8b\x0f\x45\x33\xc0\x8b\xd6\x48\x8b\x01\xff\x50\x40\x3d\x01\x00\x7a\x08", 19);
}

extern DWORD initializeTitleOverlay(const wchar_t *root, volatile LONG *active);
extern HRESULT presentTitle(void *chain, UINT interval, UINT flags);

// Replace only Scholar's six-byte vtable dispatch. The wrapper calls the live
// swap chain's Present so other overlays keep their normal dispatch path.
static BOOL installPresentation(BYTE *image)
{
    BYTE *site = image + 0xf3124d;
    void **slot = NULL;
    for (uintptr_t offset = 0x2000000; !slot && offset < 0x80000000; offset += 65536)
        slot = VirtualAlloc((void *)((uintptr_t)image + offset), 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    if (!slot) return FALSE;
    *slot = presentTitle;
    DWORD old;
    // Even a partial installation can reference this page. Keep it until
    // process exit, including when the launcher aborts initialization.
    scholarBase = image;
    BYTE *levelStubs = (BYTE *)slot + 16;
    BYTE *riposteStubs = levelStubs + 16*ARRAYSIZE(levelCalls);
    BYTE *eldenRingStubs = riposteStubs + 16*ARRAYSIZE(riposteCalls);
    BYTE *torchStubs = eldenRingStubs + 16*ARRAYSIZE(eldenRingCalls);
    BYTE *wearStubs = torchStubs + 16*ARRAYSIZE(torchCalls);
    BYTE *auraStubs = wearStubs + 16*ARRAYSIZE(durabilityCalls);
    BYTE *ammoStubs = auraStubs + 16*ARRAYSIZE(auraCalls);
    BYTE *infuseStubs = ammoStubs + 16*ARRAYSIZE(ammoCalls);
    BYTE *bindingStub = infuseStubs + 16*ARRAYSIZE(infuseCalls);
    if (!installCalls(image, levelStubs, levelCalls, ARRAYSIZE(levelCalls)) ||
        !installCalls(image, riposteStubs, riposteCalls, ARRAYSIZE(riposteCalls)) ||
        !installCalls(image, torchStubs, torchCalls, ARRAYSIZE(torchCalls)) ||
        !installCalls(image, wearStubs, durabilityCalls, ARRAYSIZE(durabilityCalls)) ||
        !installCalls(image, auraStubs, auraCalls, ARRAYSIZE(auraCalls)) ||
        !installCalls(image, ammoStubs, ammoCalls, ARRAYSIZE(ammoCalls)) ||
        !installCalls(image, infuseStubs, infuseCalls, ARRAYSIZE(infuseCalls)) ||
        !installCalls(image, eldenRingStubs, eldenRingCalls, ARRAYSIZE(eldenRingCalls)) || !installBindingRing(image, bindingStub) ||
        !VirtualProtect(site, 6, PAGE_EXECUTE_READWRITE, &old)) return FALSE;
    DWORD relative = (DWORD)((uintptr_t)slot - (uintptr_t)(site+6));
    site[0] = 0xff; site[1] = 0x15;
    memcpy(site+2, &relative, 4);
    FlushInstructionCache(GetCurrentProcess(), site, 6);
    return VirtualProtect(site, 6, old, &old);
}

static DWORD initializeScholar(const wchar_t *root)
{
    BYTE *image = (BYTE *)GetModuleHandleW(NULL);
    IMAGE_NT_HEADERS64 *nt = (void *)(image + ((IMAGE_DOS_HEADER *)image)->e_lfanew);
    if (!scholarLayout(image, nt->OptionalHeader.SizeOfImage, (uintptr_t)image)) return ERROR_REVISION_MISMATCH;
    void **update = findImport("fmod_event64.dll", "?update@EventSystem@FMOD@@QEAA?AW4FMOD_RESULT@@XZ");
    if (!update || !*update || !bindMusic()) return ERROR_PROC_NOT_FOUND;
    if (!readTheme(root)) return ERROR_INVALID_DATA;
    DWORD error = initializeTitleOverlay(root, &topMenuVisible);
    if (error) return error;
    error = initializeQuality(root, image);
    if (error) return error;
    if (!installPresentation(image) || !capFallDamage(image) || !enableInfiniteRespawns(image)) return ERROR_WRITE_FAULT;
    eventUpdate = *update;
    if (!replaceImport(update, updateTitleMusic)) return ERROR_WRITE_FAULT;
    for (size_t i = 0; i < ARRAYSIZE(scholarHooks); ++i) {
        void **slot = (void **)(image + scholarHooks[i].slot);
        if (scholarHooks[i].original) *scholarHooks[i].original = *slot;
        if (!replaceImport(slot, scholarHooks[i].handler)) return ERROR_WRITE_FAULT;
    }
    return ERROR_SUCCESS;
}
