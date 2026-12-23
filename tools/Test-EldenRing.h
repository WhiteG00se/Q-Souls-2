#pragma once
// Included by Test-Scholar.c after the runtime. Game functions are replaced with test doubles.
#include "Test-EldenRingPad.h"

static BYTE startMenuOpen, dialogClear = 1, noticeClear = 1, busyA, busyB;
static BYTE startMenuDouble(BYTE *frontend, int unused) { (void)frontend; (void)unused; return startMenuOpen; }
static BYTE dialogDouble(BYTE *frontend, int unused) { (void)frontend; (void)unused; return dialogClear; }
static BYTE noticeDouble(BYTE *frontend, int unused) { (void)frontend; (void)unused; return noticeClear; }
static BYTE busyADouble(BYTE *frontend, int unused) { (void)frontend; (void)unused; return busyA; }
static BYTE busyBDouble(BYTE *frontend, int unused) { (void)frontend; (void)unused; return busyB; }
static BYTE talkDouble(void) { return 5; }
static int stanceDouble(void *left, void *right) { return left && right ? 3 : 0; }
static const wchar_t *guideText;
static const wchar_t *textDouble(int category, int id) 
{
    return category != 2 ? NULL : id == 9 ? guideText : id == 708 ? L"\u2460:Toggle" : NULL;
}
static const wchar_t *shownPrompt, *shownHint;
static void setTextDouble(BYTE *frame, int field, const wchar_t *text, BYTE clear)
{
    if (!frame || clear) abort();
    *(field == 0x107ac3 ? &shownHint : &shownPrompt) = text;
}
static DWORD promptIds; // the prompts are numbered from 1
static void stepDouble(BYTE *guide)
{
    DWORD *current = (DWORD *)(guide + 0x234);
    *current = *current % promptIds + 1;
}
static BYTE nativeButtons[0x110];
static BYTE *buttonsDouble(void *source) { return source; }
static WORD heldButtons;
static DWORD WINAPI padDouble(DWORD user, XINPUT_STATE *state)
{
    if (user) return ERROR_DEVICE_NOT_CONNECTED;
    *state = (XINPUT_STATE){.Gamepad.wButtons = heldButtons};
    return ERROR_SUCCESS;
}
static PadMode watchedMode(void) { return watchScreen() == 5 ? (PadMode)eldenRingScreen : (PadMode)-1; }

static int testEldenRing(BYTE *image)
{
    static const struct { DWORD rva; void *function; } doubles[] = {
        {0x5008e0, startMenuDouble}, {0x500440, dialogDouble}, {0x500420, noticeDouble}, {0x500b10, busyADouble},
        {0x5009a0, busyBDouble}, {0x194a30, talkDouble}, {0x34d930, stanceDouble}, {0x503620, textDouble},
        {0x509510, setTextDouble}, {0xaf3f30, buttonsDouble}, {0x455710, stepDouble}
    };
    for (size_t i = 0; i < ARRAYSIZE(doubles); ++i) PAD_CHECK(placeDouble(image + doubles[i].rva, doubles[i].function));

    static BYTE game[0x22f0], frontend[0x3c0], events[0x20], guide[0x2d0];
    DWORD *open = (DWORD *)(frontend + 0x3b8);
    *(BYTE **)(image + 0x16148f0) = NULL;
    PAD_CHECK(watchedMode() == PadRaw);
    *(BYTE **)(image + 0x16148f0) = game;
    *(BYTE **)(game + 0x22e0) = frontend;
    PAD_CHECK(watchedMode() == PadPlay);
    *(BYTE **)(game + 0x70) = events;
    PAD_CHECK(watchedMode() == PadPlay);
    *(BYTE **)(events + 0x18) = guide;
    *(int *)(guide + 0x2c4) = 1;
    PAD_CHECK(watchedMode() == PadPlay);
    *(int *)(guide + 0x2c4) = 2;
    PAD_CHECK(watchedMode() == PadSwitch);
    static const DWORD menus[] = {1 << 1, 1 << 2, 1 << 3, 1 << 4, 1 << 12};
    for (size_t i = 0; i < ARRAYSIZE(menus); ++i) {
        *open = menus[i] | 0x1000000;
        PAD_CHECK(watchedMode() == PadRaw);
        *open = 0x1000000; // The menu has closed; the game clears this bit a little later.
        PAD_CHECK(watchedMode() == PadPopup);
        *open = 0;
        *(int *)(frontend + 0x32c) = (int)i; // The last menu's number stays behind.
        PAD_CHECK(watchedMode() == PadSwitch);
    }
    *(int *)(guide + 0x2c4) = 0;
    PAD_CHECK(watchedMode() == PadPlay);
    BYTE *popups[] = {&dialogClear, &noticeClear, &busyA, &busyB};
    for (size_t i = 0; i < ARRAYSIZE(popups); ++i) {
        *popups[i] ^= 1;
        PAD_CHECK(watchedMode() == PadPopup);
        *popups[i] ^= 1;
    }
    startMenuOpen = 1;
    PAD_CHECK(watchedMode() == PadRaw);
    startMenuOpen = 0;
    PAD_CHECK(watchedMode() == PadPlay);

    guideText = L"\u2472:Open";
    PAD_CHECK(promptText(2, 9) == guideText); // No controller yet
    setPrompt(frontend, 0x107ac1, guideText, 0);
    PAD_CHECK(shownPrompt == guideText && !wcscmp(shownHint, L"\u2460:Toggle"));
    readPad = padDouble;
    XINPUT_STATE state;
    heldButtons = A | B;
    PAD_CHECK(eldenRingPad(1, &state) == ERROR_DEVICE_NOT_CONNECTED && !padConnected());
    PAD_CHECK(!eldenRingPad(0, &state) && state.Gamepad.wButtons == B && padConnected());
    eldenRingScreenTime -= PadStaleTime + 100;
    heldButtons = 0;
    eldenRingPad(0, &state);
    heldButtons = A;
    PAD_CHECK(!eldenRingPad(0, &state) && state.Gamepad.wButtons == A); // Loading screen

    const wchar_t *first = promptText(2, 9);
    PAD_CHECK(!wcscmp(first, L"\u2460:Open") && !wcscmp(guideText, L"\u2472:Open"));
    PAD_CHECK(promptText(2, 9) != first && !promptText(2, 8));
    guideText = L"\u2460:Toggle";
    PAD_CHECK(promptText(2, 9) == guideText);

    setPrompt(frontend, 0x107ac2, first, 0);
    PAD_CHECK(shownPrompt == first && !wcscmp(shownHint, L"\u246d:Toggle"));
    DWORD *native = (DWORD *)(nativeButtons + 0x108);
    *native = 5;
    PAD_CHECK(*(DWORD *)(promptButtons(nativeButtons) + 0x108) == 5);
    remappedPads[0].switched = 1;
    PAD_CHECK(*(DWORD *)(promptButtons(nativeButtons) + 0x108) == 0x8005 && *native == 5);
    PAD_CHECK(*(DWORD *)(promptButtons(nativeButtons) + 0x108) == 5);

    DWORD *current = (DWORD *)(guide + 0x234);
    for (promptIds = 1; promptIds <= 4; ++promptIds) {
        *(DWORD *)(guide + 0x2bc) = promptIds;
        for (DWORD start = 1; start <= promptIds; ++start) {
            *current = start;
            switchBack = FALSE;
            stepPrompt(guide);
            PAD_CHECK(*current == start % promptIds + 1);
            switchBack = TRUE;
            stepPrompt(guide);
            PAD_CHECK(*current == start);
        }
    }

    int weapon;
    PAD_CHECK(stanceAllowed(&weapon, &weapon) == 3);
    remappedPads[0].y = (PadPulse){GetTickCount64(), GetTickCount64() + 60000};
    remappedPads[0].chord = PadShoulders;
    PAD_CHECK(stanceAllowed(&weapon, &weapon) == 3);
    remappedPads[0].chord = LB;
    PAD_CHECK(!stanceAllowed(&weapon, &weapon));
    remappedPads[0].y.until = 0;
    PAD_CHECK(stanceAllowed(&weapon, &weapon) == 3);
    return 0;
}
