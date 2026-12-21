#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>
#include "ControllerHelper.h"

static HMODULE self;

// Explicit initialization lets the launcher report a failure before starting the game.
__declspec(dllexport) DWORD WINAPI InitializeQSouls(void *unused)
{
    (void)unused;
    wchar_t root[MAX_PATH];
    DWORD length = GetModuleFileNameW(self, root, MAX_PATH);
    if (!length || length >= MAX_PATH) return ERROR_BUFFER_OVERFLOW;
    wchar_t *slash = wcsrchr(root, L'\\');
    if (!slash) return ERROR_BAD_PATHNAME;
    *slash = 0;
    slash = wcsrchr(root, L'\\');
    if (!slash) return ERROR_BAD_PATHNAME;
    *slash = 0;
    initializeControllerHelper(root);
    return ERROR_SUCCESS;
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
