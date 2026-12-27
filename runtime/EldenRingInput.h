#pragma once
#include <wchar.h>
#include "EldenRingPad.h"
#include "Respec.h"

// Scholar side of the Elden Ring controller layout. Y + RB + LB is a power stance.
enum { PowerStancePairTime = 100 };

static BYTE *eldenRingAt(DWORD rva) { return scholarBase + rva; }

static volatile LONG eldenRingScreen;
static volatile ULONGLONG eldenRingScreenTime;

// Based on the game's own "can the player talk now" query, but without
// its interact prompt check, which is also set during normal play.
static PadMode screenMode(BYTE *frontend)
{
    typedef BYTE (*Query)(BYTE *, int);
    // One flag per open menu, updated every frame. The menu number at 0x32c is no
    // help: it keeps its last value after a menu, such as the bonfire's, closes.
    enum { Menus = 0x101e };
    DWORD open = *(DWORD *)(frontend + 0x3b8);
    // The Start menu's flag can drop while it loads, so ask for that one directly.
    if ((open & Menus) || ((Query)eldenRingAt(0x5008e0))(frontend, 0)) return PadRaw;
    // Item pickups, player messages and message boxes; the talk query misses some of these.
    BOOL dialog = ((BYTE (*)(void))eldenRingAt(0x500790))();
    BOOL clear = !open && !dialog && ((Query)eldenRingAt(0x500420))(frontend, 0) && !((Query)eldenRingAt(0x500b10))(frontend, 0);
    return clear ? PadPlay : PadPopup;
}

// The game keeps every prompt in reach and marks when there is more than one.
static BOOL promptsOverlap(BYTE *game)
{
    enum { SeveralPrompts = 2 };
    BYTE *events = *(BYTE **)(game + 0x70), *guide = events ? *(BYTE **)(events + 0x18) : NULL;
    return guide && *(int *)(guide + 0x2c4) == SeveralPrompts;
}

// Called once per frame while a character is loaded.
static BYTE watchScreen(void)
{
    BYTE *game = *(BYTE **)eldenRingAt(0x16148f0);
    BYTE *frontend = game ? *(BYTE **)(game + 0x22e0) : NULL;
    PadMode mode = frontend ? screenMode(frontend) : PadRaw;
    eldenRingScreen = mode == PadPlay && promptsOverlap(game) ? PadSwitch : mode;
    eldenRingScreenTime = GetTickCount64();
    return ((BYTE (*)(void))eldenRingAt(0x194a30))();
}

// A long Y press prefers a power stance. Y + LB asks for the left weapon only.
static int stanceAllowed(void *left, void *right)
{
    ULONGLONG now = GetTickCount64();
    for (int i = 0; i < XUSER_MAX_COUNT; ++i)
        if (remappedPads[i].chord == XINPUT_GAMEPAD_LEFT_SHOULDER && padPulsing(&remappedPads[i].y, now)) return 0;
    return ((int (*)(void *, void *))eldenRingAt(0x34d930))(left, right);
}

// The game's button states, read here only for its "switch prompt" button.
static BYTE *promptButtons(void *source)
{
    enum { Buttons = 0x108, Switch = 1 << 15 };
    static _Alignas(8) BYTE copy[Buttons + 4];
    DWORD buttons = *(DWORD *)(((BYTE *(*)(void *))eldenRingAt(0xaf3f30))(source) + Buttons);
    *(DWORD *)(copy + Buttons) = switchPrompt(!!(buttons & Switch)) ? buttons | Switch : buttons & ~Switch;
    return copy;
}

// The game can only step forward and skips some prompts. To go back, walk
// one full round and keep the prompt that came right before the current one.
static void stepPrompt(BYTE *guide)
{
    enum { Current = 0x234, Count = 0x2bc };
    void (*step)(BYTE *) = (void (*)(BYTE *))eldenRingAt(0x455710);
    DWORD *current = (DWORD *)(guide + Current), start = *current;
    step(guide);
    if (!switchBack) return;
    for (DWORD left = *(DWORD *)(guide + Count); left && *current != start; --left) {
        DWORD last = *current;
        step(guide);
        if (*current == start) {
            *current = last;
            return;
        }
    }
}

// Prompts start with the A button's glyph, such as "\u2472:Open".
static const wchar_t *promptText(int category, int id)
{
    enum { GlyphA = 0x2472, GlyphY = 0x2460, PromptLength = 128 };
    static wchar_t prompts[4][PromptLength]; // the game keeps the last prompt while it fades out
    static unsigned next;
    const wchar_t *text = ((const wchar_t *(*)(int, int))eldenRingAt(0x503620))(category, id);
    if (!text || text[0] != GlyphA || !padConnected() || wcslen(text) >= PromptLength) return text;
    wchar_t *prompt = prompts[next++ % 4];
    wcscpy(prompt, text);
    prompt[0] = GlyphY;
    return prompt;
}

// Refresh the switch hint, "\u2460:Toggle", along with the prompt above it.
static void setPrompt(BYTE *frame, int field, const wchar_t *text, BYTE clear)
{
    enum { HintField = 0x107ac3, HintText = 708, GlyphY = 0x2460, GlyphSides = 0x246d };
    typedef void (*SetText)(BYTE *, int, const wchar_t *, BYTE);
    static wchar_t hint[64];
    SetText set = (SetText)eldenRingAt(0x509510);
    set(frame, field, text, clear);
    const wchar_t *native = ((const wchar_t *(*)(int, int))eldenRingAt(0x503620))(2, HintText);
    if (!native) return;
    if (native[0] == GlyphY && padConnected() && wcslen(native) < ARRAYSIZE(hint)) {
        wcscpy(hint, native);
        hint[0] = GlyphSides;
        native = hint;
    }
    set(frame, HintField, native, 0);
}

static const CallPatch eldenRingCalls[] = {
    {0x194838, 0x194a30, watchScreen}, {0x34f5ad, 0x34d930, stanceAllowed},
    {0x508e96, 0x503620, promptText}, {0x508fb6, 0x503620, promptText},
    {0x508ecd, 0x509510, setPrompt}, {0x508fce, 0x509510, setPrompt}, {0x455a78, 0xaf3f30, promptButtons},
    {0x455a8d, 0x455710, stepPrompt}
};

static BOOL eldenRingLayout(BYTE *image)
{
    return matchCalls(image, eldenRingCalls, ARRAYSIZE(eldenRingCalls)) &&
           !memcmp(image + 0x4fe576, "\x83\xb9\xb8\x03\x00\x00\x00", 7) &&
           !memcmp(image + 0x5008e0, "\x48\x8b\x89\xf8\x00\x00\x00", 7) &&
           !memcmp(image + 0x5007b1, "\x48\x8b\x8f\xd8\x00\x00\x00", 7) &&
           !memcmp(image + 0x500420, "\x48\x8b\x89\xf0\x00\x00\x00", 7) &&
           !memcmp(image + 0x500b10, "\x48\x8b\x89\xd8\x00\x00\x00", 7);
}

static DWORD (WINAPI *readPad)(DWORD, XINPUT_STATE *);
static DWORD WINAPI eldenRingPad(DWORD user, XINPUT_STATE *state)
{
    DWORD result = readPad(user, state);
    if (result) forgetUser(user);
    if (!result && state) {
        BOOL known = GetTickCount64() - eldenRingScreenTime <= PadStaleTime;
        remapUser(user, state, known ? (PadMode)eldenRingScreen : PadRaw, PowerStancePairTime);
    }
    return result;
}

// Shoulder and Page keys for large steps in the Q Souls menu: -1 down, 1 up.
// Read here because the menu input that Scholar passes on doesn't identify them.
int pageDirection(void)
{
    static void **slot;
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    if (process != GetCurrentProcessId()) return 0;
    BOOL down = GetAsyncKeyState(VK_NEXT) < 0, up = GetAsyncKeyState(VK_PRIOR) < 0;
    if (!slot) slot = findImport("xinput1_3.dll", MAKEINTRESOURCEA(2));
    DWORD (WINAPI *read)(DWORD, XINPUT_STATE *) = readPad;
    if (!read && slot) read = *slot;
    for (DWORD user = 0; read && user < XUSER_MAX_COUNT; ++user) {
        XINPUT_STATE state;
        if (read(user, &state)) continue;
        down |= !!(state.Gamepad.wButtons & XINPUT_GAMEPAD_LEFT_SHOULDER);
        up |= !!(state.Gamepad.wButtons & XINPUT_GAMEPAD_RIGHT_SHOULDER);
    }
    return up - down;
}

BOOL resetPressed(void)
{
    static void **slot;
    DWORD process = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &process);
    if (process != GetCurrentProcessId()) return FALSE;
    if (GetAsyncKeyState('R') < 0) return TRUE;
    if (!slot) slot = findImport("xinput1_3.dll", MAKEINTRESOURCEA(2));
    DWORD (WINAPI *read)(DWORD, XINPUT_STATE *) = readPad;
    if (!read && slot) read = *slot;
    for (DWORD user = 0; read && user < XUSER_MAX_COUNT; ++user) {
        XINPUT_STATE state;
        if (!read(user, &state) && (state.Gamepad.wButtons & XINPUT_GAMEPAD_Y)) return TRUE;
    }
    return FALSE;
}

static BOOL installEldenRing(BYTE *image, BYTE *stubs)
{
    return !eldenRingInputs() || installCalls(image, stubs, eldenRingCalls, ARRAYSIZE(eldenRingCalls));
}

// Hook the controller after the optional helper, which also polls it from its own thread.
static DWORD hookEldenRingPad(void)
{
    enum { XInputGetStateOrdinal = 2 };
    if (!eldenRingInputs()) return ERROR_SUCCESS;
    void **slot = findImport("xinput1_3.dll", MAKEINTRESOURCEA(XInputGetStateOrdinal));
    if (!slot || !*slot) return ERROR_PROC_NOT_FOUND;
    readPad = *slot;
    return replaceImport(slot, eldenRingPad) ? ERROR_SUCCESS : ERROR_WRITE_FAULT;
}
