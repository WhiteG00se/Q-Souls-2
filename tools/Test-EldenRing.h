#pragma once
// Included by Test-Scholar.c after the runtime. Game functions are replaced with test doubles.
#include "Test-EldenRingPad.h"

static BYTE startMenuOpen, dialogOpen, noticeClear = 1, busy;
static BYTE startMenuDouble(BYTE *frontend, int unused) { (void)frontend; (void)unused; return startMenuOpen; }
static BYTE dialogDouble(void) { return dialogOpen; }
static BYTE noticeDouble(BYTE *frontend, int unused) { (void)frontend; (void)unused; return noticeClear; }
static BYTE busyDouble(BYTE *frontend, int unused) { (void)frontend; (void)unused; return busy; }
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
static WeaponHands hands;
static WeaponHands *handsDouble(BYTE *player) { return player ? &hands : NULL; }
static void attackDouble(BYTE *pad, void *source, void *map) { (void)map; memcpy(pad + 0x128, source, 12); }
static int fixedHand = -1; // the hand that is too busy to change
static BYTE changeDouble(BYTE *player, int hand) { return player && hand != fixedHand; }
static BOOL stanceFits = TRUE; // both weapons allow a power stance
static void changeDoubleGrip(int grip)
{
    if (grip != hands.grip) hands.changed = 1;
    hands.grip = grip;
}
// Like the game: take the power stance whenever the weapons allow it.
static void gripDouble(BYTE *player, int right)
{
    changeDoubleGrip(!player ? 0 : right ? GripRight : stanceAllowed(player, stanceFits ? player : NULL) ? GripStance : GripLeft);
}
static void oneHandDouble(BYTE *player) { changeDoubleGrip(!player ? 0 : stanceFits ? GripReady : 1); }
// One frame of the game: apply a change, then choose the grip once more.
static void applyGrip(BYTE *player)
{
    hands.changing = hands.changed;
    hands.changed = 0;
    if (hands.changing && (hands.grip == GripLeft || hands.grip >= GripStance)) renewGrip(player, 0);
}
static PadMode watchedMode(void) { return watchScreen() == 5 ? (PadMode)eldenRingScreen : (PadMode)-1; }

enum { AttackRB = 1, AttackLB = 2, AttackRT = 4, AttackLT = 8, Other = 0x50 };
static BYTE testPlayer[8];
static _Alignas(4) BYTE attackPad[0x134];
static DWORD *const seen = (DWORD *)(attackPad + 0x128);

// One frame with these buttons, after which the game sees the given pressed and held ones.
static BOOL attackFrame(DWORD pressed, DWORD held, int grip, DWORD seenPressed, DWORD seenHeld)
{
    DWORD native[3] = {pressed, held};
    readAttackButtons(attackPad, native, NULL);
    BOOL expected = hands.grip == grip && seen[0] == seenPressed && seen[1] == seenHeld;
    applyGrip(testPlayer);
    return expected && hands.grip == grip;
}

// Block or LT action from a power stance. The swap makes LB and LT the game's RB and RT.
static int testStance(DWORD button)
{
    const DWORD native = button >> 1;
    hands = (WeaponHands){.grip = GripStance};
    PAD_CHECK(attackFrame(button, button, GripLeft, 0, 0)); // The grip changes first,
    PAD_CHECK(attackFrame(0, button, GripLeft, 0, 0));      // the game applies it,
    PAD_CHECK(attackFrame(0, button, GripLeft, native, native)); // and then the action starts.
    for (int i = 0; i < 100; ++i) PAD_CHECK(attackFrame(0, button, GripLeft, 0, native));
    PAD_CHECK(attackFrame(AttackRB, button | AttackRB, GripLeft, AttackLB, native | AttackLB));
    PAD_CHECK(attackFrame(0, 0, GripLeft, 0, 0));
    stanceUsed -= StanceReturnTime;
    for (fixedHand = 0; fixedHand < 2; ++fixedHand) PAD_CHECK(attackFrame(0, 0, GripLeft, 0, 0));
    fixedHand = -1;
    PAD_CHECK(attackFrame(0, 0, GripStance, 0, 0) && attackFrame(0, 0, GripStance, 0, 0) && attackFrame(0, 0, GripStance, 0, 0));
    PAD_CHECK(!leftUse && !stanceChanging && !stanceQueue);

    // A tap still acts, also when it comes before the hands are free.
    fixedHand = 0;
    PAD_CHECK(attackFrame(button, button, GripStance, 0, 0) && attackFrame(0, 0, GripStance, 0, 0));
    fixedHand = -1;
    PAD_CHECK(attackFrame(0, 0, GripLeft, 0, 0) && attackFrame(0, 0, GripLeft, 0, 0));
    PAD_CHECK(attackFrame(0, 0, GripLeft, native, native) && attackFrame(0, 0, GripLeft, 0, 0));
    // An attack right afterwards uses both weapons again, once the power stance is back.
    PAD_CHECK(attackFrame(AttackRB, AttackRB, GripStance, 0, 0) && attackFrame(0, 0, GripStance, 0, 0));
    PAD_CHECK(attackFrame(0, 0, GripStance, AttackLB, AttackLB) && attackFrame(0, 0, GripStance, 0, 0));
    // An old press is dropped.
    fixedHand = 0;
    PAD_CHECK(attackFrame(button, button, GripStance, 0, 0));
    fixedHand = -1;
    stanceQueued -= StanceQueueTime;
    PAD_CHECK(attackFrame(0, 0, GripStance, 0, 0) && !stanceQueue);
    // Turned off, the power stance returns too.
    PAD_CHECK(attackFrame(button, button, GripLeft, 0, 0) && attackFrame(0, button, GripLeft, 0, 0));
    PAD_CHECK(attackFrame(0, button, GripLeft, native, native));
    eldenRingInputs = FALSE;
    stanceUsed -= StanceReturnTime;
    attackFrame(0, 0, GripStance, 0, 0);
    PAD_CHECK(hands.grip == GripStance && !leftUse);
    applyGrip(testPlayer);
    PAD_CHECK(attackFrame(button, button, GripStance, button, button));
    eldenRingInputs = TRUE;
    return 0;
}

// Y + a shoulder button while the game's Y press is held for a few frames.
static BOOL twoHandFrames(WORD chord, int grip)
{
    remappedPads[0] = (PadRemap){.chord = chord, .y = {0, GetTickCount64() + 60000}};
    BOOL expected = attackFrame(TwoHand, TwoHand, grip, 0, 0) && !padPulsing(&remappedPads[0].y, GetTickCount64());
    for (int i = 0; i < 3; ++i) expected = attackFrame(0, TwoHand, grip, 0, 0) && expected;
    DWORD native[3] = {0, 0, TwoHand};
    readAttackButtons(attackPad, native, NULL);
    expected = expected && !seen[2] && !twoHandTaken && hands.grip == grip;
    remappedPads[0] = (PadRemap){0};
    return expected;
}

static int testGrips(void)
{
    // One-handed weapons that allow it go into a power stance once the hands are free.
    hands = (WeaponHands){.grip = GripReady};
    fixedHand = 1;
    PAD_CHECK(attackFrame(0, 0, GripReady, 0, 0));
    fixedHand = -1;
    PAD_CHECK(attackFrame(0, 0, GripStance, 0, 0) && attackFrame(0, 0, GripStance, 0, 0));
    PAD_CHECK(twoHandFrames(RB, GripRight));
    // The other shoulder button switches directly, also with weapons that do not allow a power stance.
    for (int fits = 0; fits < 2; ++fits) {
        stanceFits = fits;
        PAD_CHECK(twoHandFrames(LB, GripLeft) && leftUse == LeftChosen && attackFrame(0, 0, GripLeft, 0, 0));
        PAD_CHECK(twoHandFrames(RB, GripRight) && attackFrame(0, 0, GripRight, 0, 0) && !leftUse);
        hands = (WeaponHands){.grip = GripLeft}; // two-handed by the game
        PAD_CHECK(twoHandFrames(RB, GripRight) && attackFrame(0, 0, GripRight, 0, 0));
    }
    // The same one leaves the press to the game.
    remappedPads[0] = (PadRemap){.chord = RB, .y = {0, GetTickCount64() + 60000}};
    PAD_CHECK(attackFrame(TwoHand, TwoHand, GripRight, TwoHand, TwoHand));
    remappedPads[0].chord = LB;
    hands = (WeaponHands){.grip = GripLeft};
    PAD_CHECK(attackFrame(TwoHand, TwoHand, GripLeft, TwoHand, TwoHand));
    hands = (WeaponHands){.grip = GripRight};
    remappedPads[0] = (PadRemap){0};
    // From there the game's own Y press goes back to one hand.
    PAD_CHECK(attackFrame(TwoHand, TwoHand, GripRight, TwoHand, TwoHand));
    hands.grip = GripReady;
    PAD_CHECK(attackFrame(0, TwoHand, GripStance, 0, TwoHand) && attackFrame(0, 0, GripStance, 0, 0) && attackFrame(0, 0, GripStance, 0, 0));
    // The left weapon stays in both hands, also when the game chooses again.
    PAD_CHECK(twoHandFrames(LB, GripLeft) && leftUse == LeftChosen);
    for (int i = 0; i < 100; ++i) PAD_CHECK(attackFrame(0, 0, GripLeft, 0, 0));
    PAD_CHECK(attackFrame(AttackLB, AttackLB, GripLeft, AttackRB, AttackRB));
    // Choosing it during LB keeps it there after the release.
    hands = (WeaponHands){.grip = GripStance};
    PAD_CHECK(attackFrame(AttackLB, AttackLB, GripLeft, 0, 0) && attackFrame(0, AttackLB, GripLeft, 0, 0) && leftUse == LeftLowered);
    PAD_CHECK(attackFrame(0, AttackLB, GripLeft, AttackRB, AttackRB));
    PAD_CHECK(twoHandFrames(LB, GripLeft) && leftUse == LeftChosen);
    stanceUsed -= StanceReturnTime;
    PAD_CHECK(attackFrame(0, 0, GripLeft, 0, 0));
    // A choice waits for the hands; an old one is dropped.
    hands = (WeaponHands){.grip = GripStance};
    fixedHand = 0;
    PAD_CHECK(twoHandFrames(RB, GripStance) && attackFrame(AttackLB, AttackLB, GripStance, 0, 0));
    fixedHand = -1;
    PAD_CHECK(attackFrame(0, 0, GripRight, 0, 0) && !chosenGrip);
    hands = (WeaponHands){.grip = GripStance};
    fixedHand = 0;
    PAD_CHECK(twoHandFrames(RB, GripStance));
    fixedHand = -1;
    chosenTime -= StanceQueueTime;
    PAD_CHECK(attackFrame(0, 0, GripStance, 0, 0) && !chosenGrip);
    // Switching to a weapon that does not fit goes back to one hand, also after LB.
    stanceFits = FALSE;
    renewGrip(testPlayer, 0);
    PAD_CHECK(hands.grip == 1 && attackFrame(0, 0, 1, 0, 0) && attackFrame(0, 0, 1, 0, 0));
    hands = (WeaponHands){.grip = GripLeft};
    leftUse = LeftLowered;
    stanceUsed = 0;
    PAD_CHECK(attackFrame(0, 0, 1, 0, 0) && attackFrame(0, 0, 1, 0, 0) && !leftUse);
    stanceFits = TRUE;
    // Other characters and the turned off setting keep the game's choice.
    BYTE other[8];
    hands = (WeaponHands){.grip = GripLeft};
    leftUse = LeftChosen;
    renewGrip(other, 0);
    PAD_CHECK(hands.grip == GripStance);
    leftUse = LeftUnset;
    eldenRingInputs = FALSE;
    hands = (WeaponHands){.grip = GripReady};
    PAD_CHECK(attackFrame(TwoHand, TwoHand, GripReady, TwoHand, TwoHand));
    hands.grip = GripStance;
    PAD_CHECK(attackFrame(TwoHand, TwoHand, GripStance, TwoHand, TwoHand));
    stanceFits = FALSE;
    renewGrip(testPlayer, 0);
    PAD_CHECK(hands.grip == GripLeft);
    stanceFits = TRUE;
    eldenRingInputs = TRUE;
    return 0;
}

static int testAttackButtons(BYTE *game)
{
    DWORD native[3] = {AttackRB | Other, AttackRT, AttackLT};
    PAD_CHECK(offsetof(WeaponHands, grip) == 0x10 && offsetof(WeaponHands, changed) == 0x35 && offsetof(WeaponHands, changing) == 0x3b);
    hands.grip = GripStance;
    *(BYTE **)(game + 0xd0) = NULL;
    readAttackButtons(attackPad, native, NULL);
    PAD_CHECK(!memcmp(seen, native, sizeof(native)));
    *(BYTE **)(game + 0xd0) = testPlayer;
    for (int on = 0; on < 2; ++on) {
        eldenRingInputs = on;
        for (int grip = 1; grip <= 6; ++grip) {
            hands = (WeaponHands){.grip = grip};
            stanceQueue = 0;
            readAttackButtons(attackPad, native, NULL);
            if (on && grip == GripReady) PAD_CHECK(seen[0] == Other && !seen[1] && !seen[2]); // Goes into a power stance.
            else if (on && (grip == 2 || grip >= 5))
                PAD_CHECK(seen[0] == (AttackLB | Other) && seen[1] == AttackLT && seen[2] == (grip == 2 ? AttackRT : 0));
            else PAD_CHECK(!memcmp(seen, native, sizeof(native)));
            PAD_CHECK(hands.grip == (on && grip == GripReady ? GripStance : grip));
        }
    }
    // A left weapon that the player two-handed stays there.
    hands = (WeaponHands){.grip = GripLeft};
    PAD_CHECK(attackFrame(AttackLB, AttackLB, GripLeft, AttackRB, AttackRB) && attackFrame(0, 0, GripLeft, 0, 0) && !leftUse);
    return testStance(AttackLB) || testStance(AttackLT) || testGrips();
}

static int testEldenRing(BYTE *image)
{
    eldenRingInputs = TRUE;
    static const struct { DWORD rva; void *function; } doubles[] = {
        {0x5008e0, startMenuDouble}, {0x500790, dialogDouble}, {0x500420, noticeDouble}, {0x500b10, busyDouble},
        {0x194a30, talkDouble}, {0x34d930, stanceDouble}, {0x503620, textDouble},
        {0x509510, setTextDouble}, {0xaf3f30, buttonsDouble}, {0x455710, stepDouble},
        {0x34e6f0, handsDouble}, {0x364e40, attackDouble}, {0x34d9b0, changeDouble}, {0x34f530, gripDouble}, {0x34f470, oneHandDouble}
    };
    for (size_t i = 0; i < ARRAYSIZE(doubles); ++i) PAD_CHECK(placeDouble(image + doubles[i].rva, doubles[i].function));

    static BYTE game[0x22f0], frontend[0x3c0], events[0x20], guide[0x2d0];
    DWORD *open = (DWORD *)(frontend + 0x3b8);
    *(BYTE **)(image + 0x16148f0) = NULL;
    PAD_CHECK(watchedMode() == PadRaw);
    *(BYTE **)(image + 0x16148f0) = game;
    *(BYTE **)(game + 0x22e0) = frontend;
    PAD_CHECK(watchedMode() == PadPlay && !testAttackButtons(game));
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
    BYTE *popups[] = {&dialogOpen, &noticeClear, &busy};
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
    onlyLeft = TRUE;
    PAD_CHECK(!stanceAllowed(&weapon, &weapon));
    onlyLeft = FALSE;
    return 0;
}
