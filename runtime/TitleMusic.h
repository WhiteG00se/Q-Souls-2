#pragma once

// Use the game's FMOD 4.44 mixer. Only the mixer update thread owns channel handles.
static volatile LONG titleActive;
static BYTE *themeBytes;
static DWORD themeLength;
static void *themeSound, *themeChannel, *musicCategory;
static int (*eventUpdate)(void *);
static int (*getSystem)(void *, void **);
static int (*createSound)(void *, const void *, unsigned, void *, void **);
static int (*playSound)(void *, int, void *, BOOL, void **);
static int (*setVolume)(void *, float);
static int (*setPaused)(void *, BOOL);
static int (*stopChannel)(void *);
static int (*releaseSound)(void *);
static int (*getCategory)(void *, const char *, void **);
static int (*getMute)(void *, BOOL *);
static int (*setMute)(void *, BOOL);
static int (*getVolume)(void *, float *);
static BOOL previousMute;

static void endTheme(void)
{
    if (themeChannel) stopChannel(themeChannel);
    if (themeSound) releaseSound(themeSound);
    if (musicCategory) setMute(musicCategory, previousMute);
    themeChannel = themeSound = musicCategory = NULL;
}

static void updateTheme(void *events)
{
    void *category, *system;
    // The title track uses the core mixer outside the game's event categories.
    // Wait for the music bus before starting, even when banks load late.
    if (getCategory(events, "music", &category) || !category) {
        if (themeSound) endTheme();
        return;
    }
    if (category != musicCategory) {
        if (themeSound) endTheme();
        if (getSystem(events, &system) || getMute(category, &previousMute)) return;
        // FMOD 4.44 x64 CREATESOUNDEXINFO. OPENMEMORY | 2D | LOOP_NORMAL.
        DWORD info[54] = {sizeof(info), themeLength};
        if (createSound(system, themeBytes, 0x80a, info, &themeSound) ||
            playSound(system, -1, themeSound, TRUE, &themeChannel)) {
            endTheme();
            return;
        }
        musicCategory = category;
    }
    float volume = 0;
    if (getVolume(category, &volume) || setMute(category, TRUE) ||
        setVolume(themeChannel, previousMute ? 0 : 0.10f * volume) ||
        setPaused(themeChannel, FALSE)) endTheme();
}

static int updateTitleMusic(void *events)
{
    if (InterlockedCompareExchange(&titleActive, 0, 0)) updateTheme(events);
    else if (themeSound) endTheme();
    return eventUpdate(events);
}

static BOOL bindMusic(void)
{
    HMODULE core = GetModuleHandleW(L"fmodex64.dll");
    HMODULE events = GetModuleHandleW(L"fmod_event64.dll");
    if (!core || !events) return FALSE;
#define BIND(fn, module, symbol) if (!(fn = (void *)GetProcAddress(module, "FMOD_" #symbol))) return FALSE
    BIND(getSystem, events, EventSystem_GetSystemObject);
    BIND(createSound, core, System_CreateSound);
    BIND(playSound, core, System_PlaySound);
    BIND(setVolume, core, Channel_SetVolume);
    BIND(setPaused, core, Channel_SetPaused);
    BIND(stopChannel, core, Channel_Stop);
    BIND(releaseSound, core, Sound_Release);
    BIND(getCategory, events, EventSystem_GetCategory);
    BIND(getMute, events, EventCategory_GetMute);
    BIND(setMute, events, EventCategory_SetMute);
    BIND(getVolume, events, EventCategory_GetVolume);
#undef BIND
    return TRUE;
}

static BOOL readTheme(const wchar_t *root)
{
    wchar_t path[MAX_PATH];
    if (swprintf(path, MAX_PATH, L"%ls\\assets\\audio\\title-theme.wav", root) < 0) return FALSE;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return FALSE;
    themeLength = GetFileSize(file, NULL);
    DWORD read = 0;
    if (themeLength > 44 && themeLength <= 32*1024*1024)
        themeBytes = HeapAlloc(GetProcessHeap(), 0, themeLength);
    BOOL ok = themeBytes && ReadFile(file, themeBytes, themeLength, &read, NULL) &&
              read == themeLength && !memcmp(themeBytes, "RIFF", 4) && !memcmp(themeBytes+8, "WAVE", 4);
    CloseHandle(file);
    return ok;
}
