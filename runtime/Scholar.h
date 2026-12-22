#pragma once
#include <stdio.h>
#include "StartingClasses.h"
#include "TitleMusic.h"
#include "Respec.h"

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

static const struct {
    DWORD slot, target;
    void **original;
    void *handler;
} scholarHooks[] = {
    {0x10bd960, 0xfd980, NULL, skipLogo},
    {0x10bda00, 0xfda10, (void **)&enterMain, onMain},
    {0x10bda70, 0xfde90, (void **)&enterTopMenu, onTopMenu},
    {0x10bda78, 0xfeb50, (void **)&leaveTopMenu, offTopMenu},
    {0x10bdbb0, 0xfdcd0, (void **)&enterPrologue, onPrologue},
    {0x10bdc00, 0xfde30, (void **)&enterGame, onGame},
    {0x10bc590, 0xef060, (void **)&leaveTitle, onLeave},
    {0x10d9b28, 0xb2e770, (void **)&loadParam, loadClassParam}
};

static BOOL scholarLayout(BYTE *image, size_t size, uintptr_t base)
{
    if (size < 0x1616cbc || !levelLayout(image)) return FALSE;
    if (*(uintptr_t *)(image + 0x10ae408) != base + 0x20bd0) return FALSE;
    for (size_t i = 0; i < ARRAYSIZE(scholarHooks); ++i)
        if (*(uintptr_t *)(image + scholarHooks[i].slot) != base + scholarHooks[i].target) return FALSE;
    return !memcmp(image + 0xfd9fb, "\xc7\x43\x20\x04\x00\x00\x00", 7) &&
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
    if (!installLevels(image, (BYTE *)slot + 16) ||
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
    if (!installPresentation(image)) return ERROR_WRITE_FAULT;
    eventUpdate = *update;
    if (!replaceImport(update, updateTitleMusic)) return ERROR_WRITE_FAULT;
    for (size_t i = 0; i < ARRAYSIZE(scholarHooks); ++i) {
        void **slot = (void **)(image + scholarHooks[i].slot);
        if (scholarHooks[i].original) *scholarHooks[i].original = *slot;
        if (!replaceImport(slot, scholarHooks[i].handler)) return ERROR_WRITE_FAULT;
    }
    return ERROR_SUCCESS;
}
