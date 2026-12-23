#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <string.h>
#include <wchar.h>
#include "ControllerHelper.h"

static HMODULE self;

// name can also be an ordinal, as in GetProcAddress.
static void **findImportInImage(BYTE *base, const char *library, const char *name)
{
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)base;
    IMAGE_NT_HEADERS64 *nt = (IMAGE_NT_HEADERS64 *)(base + dos->e_lfanew);
    DWORD rva = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT].VirtualAddress;
    if (!rva) return NULL;
    IMAGE_IMPORT_DESCRIPTOR *desc = (IMAGE_IMPORT_DESCRIPTOR *)(base + rva);
    for (; desc->Name; ++desc) {
        if (_stricmp((char *)(base + desc->Name), library) != 0) continue;
        if (!desc->OriginalFirstThunk) return NULL;
        IMAGE_THUNK_DATA64 *names = (IMAGE_THUNK_DATA64 *)(base + desc->OriginalFirstThunk);
        IMAGE_THUNK_DATA64 *slots = (IMAGE_THUNK_DATA64 *)(base + desc->FirstThunk);
        for (; names->u1.AddressOfData; ++names, ++slots) {
            if (IS_INTRESOURCE(name) || IMAGE_SNAP_BY_ORDINAL64(names->u1.Ordinal)) {
                if (names->u1.Ordinal == (IMAGE_ORDINAL_FLAG64 | (uintptr_t)name)) return (void **)&slots->u1.Function;
                continue;
            }
            IMAGE_IMPORT_BY_NAME *entry = (IMAGE_IMPORT_BY_NAME *)(base + names->u1.AddressOfData);
            if (strcmp((char *)entry->Name, name) == 0) return (void **)&slots->u1.Function;
        }
    }
    return NULL;
}

static void **findImport(const char *library, const char *name)
{
    return findImportInImage((BYTE *)GetModuleHandleW(NULL), library, name);
}

static BOOL replaceImport(void **slot, void *replacement)
{
    DWORD oldProtect, ignored;
    if (!VirtualProtect(slot, sizeof(*slot), PAGE_READWRITE, &oldProtect)) return FALSE;
    InterlockedExchangePointer(slot, replacement);
    return VirtualProtect(slot, sizeof(*slot), oldProtect, &ignored);
}

#include "SaveExtension.h"
#include "Scholar.h"

extern void restoreDisplayMode(void);
static void (WINAPI *originalExitProcess)(UINT);

static void WINAPI hookedExitProcess(UINT code)
{
    restoreDisplayMode();
    originalExitProcess(code);
}

static void enableDpiAwareness(void)
{
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    if (!user32) return;
    typedef BOOL (WINAPI *SetCtxFn)(HANDLE);
    SetCtxFn setCtx = (SetCtxFn)(void *)GetProcAddress(user32, "SetProcessDpiAwarenessContext");
    if (setCtx && setCtx((HANDLE)(INT_PTR)-4)) return;
    typedef BOOL (WINAPI *SetAwareFn)(void);
    SetAwareFn setAware = (SetAwareFn)(void *)GetProcAddress(user32, "SetProcessDPIAware");
    if (setAware) setAware();
}

static BOOL isDsrFixEnabled(void)
{
    wchar_t value[4] = {0};
    return GetEnvironmentVariableW(L"QSOULS_DSR_FIX", value, 4) == 1 && value[0] == L'1';
}

// Explicit initialization lets the launcher report a failure before starting the game.
__declspec(dllexport) DWORD WINAPI InitializeQSouls(void *unused)
{
    (void)unused;
    if (isDsrFixEnabled()) {
        enableDpiAwareness();
        void **exitSlot = findImport("kernel32.dll", "ExitProcess");
        if (exitSlot && *exitSlot) {
            originalExitProcess = (void (WINAPI *)(UINT))*exitSlot;
            replaceImport(exitSlot, hookedExitProcess);
        }
    }
    wchar_t root[MAX_PATH];
    DWORD length = GetModuleFileNameW(self, root, MAX_PATH);
    if (!length || length >= MAX_PATH) return ERROR_BUFFER_OVERFLOW;
    wchar_t *slash = wcsrchr(root, L'\\');
    if (!slash) return ERROR_BAD_PATHNAME;
    *slash = 0;
    slash = wcsrchr(root, L'\\');
    if (!slash) return ERROR_BAD_PATHNAME;
    *slash = 0;
    DWORD saveError = initializeSaveExtension();
    if (saveError) return saveError;
    DWORD scholarError = initializeScholar(root);
    if (scholarError) return scholarError;
    initializeControllerHelper(root);
    return hookEldenRingPad();
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, void *reserved)
{
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) {
        self = instance;
        DisableThreadLibraryCalls(instance);
    }
    return TRUE;
}
