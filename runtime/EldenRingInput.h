#pragma once
#include <wchar.h>
#include "EldenRingPad.h"
#include "Respec.h"

// Scholar side of the Elden Ring controller layout. A power stance is the default if both weapons allow it.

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

static BOOL onlyLeft; // two-hand the left weapon, although a power stance is possible

// The game's two-handing of the left weapon prefers a power stance.
static int stanceAllowed(void *left, void *right)
{
    return onlyLeft ? 0 : ((int (*)(void *, void *))eldenRingAt(0x34d930))(left, right);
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

// How the player holds their weapons. The game mirrors its attack buttons for
// a two-handed left weapon and attacks with both on the left ones in a power stance.
enum { GripLeft = 2, GripRight = 3, GripReady = 4, GripStance = 5, GripStanceLast = 6 }; // GripReady: one-handed, but fit for a power stance
enum { AttackRight = 5, AttackLeft = 10 }; // bits: RB, LB, RT, LT
enum { TwoHand = 1 << 8 };
enum { AttackPressed, AttackHeld, AttackReleased, AttackStates };
enum { StanceReturnTime = 150, StanceQueueTime = 500 };

typedef struct {
    BYTE unused[0x10];
    int grip;
    BYTE unused2[0x21], changed;
    BYTE unused3[5], changing; // set while the game applies a change
} WeaponHands;

// Why the left weapon of a possible power stance is in both hands.
static enum { LeftUnset, LeftLowered, LeftChosen } leftUse; // for LB or LT, or with Y + LB
static BOOL stanceChanging, twoHandTaken; // the game must not see the current Y press
static int chosenGrip; // waits until the hands are free
static ULONGLONG chosenTime;
static DWORD stanceQueue; // presses that wait for a grip change
static ULONGLONG stanceQueued, stanceUsed;

static WeaponHands *weaponHands(BYTE *player) { return ((WeaponHands *(*)(BYTE *))eldenRingAt(0x34e6f0))(player); }
static BOOL powerStance(const WeaponHands *hands) { return hands->grip >= GripStance && hands->grip <= GripStanceLast; }

static BYTE *localPlayer(void)
{
    BYTE *game = *(BYTE **)eldenRingAt(0x16148f0);
    return game ? *(BYTE **)(game + 0xd0) : NULL;
}

static void setGrip(BYTE *player, int grip)
{
    onlyLeft = grip == GripLeft;
    ((void (*)(BYTE *, int))eldenRingAt(0x34f530))(player, grip == GripRight);
    onlyLeft = FALSE;
    // Without a power stance the game two-hands the left weapon, such as after switching weapons.
    if (grip == GripStance && weaponHands(player)->grip == GripLeft) ((void (*)(BYTE *))eldenRingAt(0x34f470))(player);
}

// The game chooses a power stance or a two-handed left weapon again after every change.
static void renewGrip(BYTE *player, int right)
{
    const WeaponHands *hands = player && player == localPlayer() ? weaponHands(player) : NULL;
    if (hands && hands->grip == GripLeft && leftUse) setGrip(player, GripLeft);
    else if (hands && eldenRingInputs && powerStance(hands)) setGrip(player, GripStance);
    else ((void (*)(BYTE *, int))eldenRingAt(0x34f530))(player, right);
}

static BOOL changeGrip(BYTE *player, int grip, int use)
{
    BYTE (*canChange)(BYTE *, int) = (BYTE (*)(BYTE *, int))eldenRingAt(0x34d9b0);
    if (!canChange(player, 0) || !canChange(player, 1)) return FALSE;
    leftUse = use;
    stanceChanging = TRUE;
    setGrip(player, grip);
    return TRUE;
}

// The grip for Y + RB / LB while the game sees that Y press.
static int padGrip(ULONGLONG now)
{
    for (int i = 0; i < XUSER_MAX_COUNT; ++i)
        if (padPulsing(&remappedPads[i].y, now)) return remappedPads[i].chord & XINPUT_GAMEPAD_LEFT_SHOULDER ? GripLeft : GripRight;
    return 0;
}

// Y + RB / LB two-hand a weapon straight from a power stance or the other two-handed weapon,
// where the game's Y only goes back to one hand.
// Returns whether a choice is still waiting or was just applied.
static BOOL chooseGrip(BYTE *player, const WeaponHands *hands, DWORD *buttons)
{
    ULONGLONG now = GetTickCount64();
    int wanted = padGrip(now);
    BOOL other = wanted && hands->grip == (wanted == GripLeft ? GripRight : GripLeft);
    if ((buttons[AttackPressed] & TwoHand) && eldenRingInputs && (powerStance(hands) || leftUse == LeftLowered || other)) {
        twoHandTaken = TRUE;
        chosenGrip = wanted ? wanted : GripRight;
        chosenTime = now;
        // The long press for the left weapon would hold up the next combination.
        for (int i = 0; i < XUSER_MAX_COUNT; ++i)
            if (padPulsing(&remappedPads[i].y, now)) remappedPads[i].y.until = now;
    }
    if (twoHandTaken) {
        twoHandTaken = !!((buttons[AttackPressed] | buttons[AttackHeld]) & TwoHand);
        for (int i = 0; i < AttackStates; ++i) buttons[i] &= ~TwoHand;
    }
    if (now - chosenTime >= StanceQueueTime) chosenGrip = 0;
    if (!chosenGrip) return FALSE;
    if (changeGrip(player, chosenGrip, chosenGrip == GripLeft ? LeftChosen : LeftUnset)) chosenGrip = 0;
    return TRUE;
}

// LB and LT of a power stance first take the left weapon into both hands and then work as usual.
// The power stance returns once they are released and the action is over.
static void useStance(BYTE *player, const WeaponHands *hands, DWORD *buttons)
{
    ULONGLONG now = GetTickCount64();
    DWORD left = eldenRingInputs ? (buttons[AttackPressed] | buttons[AttackHeld]) & AttackLeft : 0;
    if (now - stanceQueued >= StanceQueueTime) stanceQueue = 0;
    if (hands->grip != GripLeft) leftUse = LeftUnset; // The player or the game changed it.
    if (chooseGrip(player, hands, buttons)) {
        stanceQueue = 0;
        if (powerStance(hands)) for (int i = 0; i < AttackStates; ++i) buttons[i] &= ~AttackLeft;
    } else if (eldenRingInputs && hands->grip == GripReady) changeGrip(player, GripStance, LeftUnset);
    else if (eldenRingInputs && powerStance(hands)) {
        if (buttons[AttackPressed] & AttackLeft) {
            stanceQueue = buttons[AttackPressed] & AttackLeft;
            stanceQueued = now;
        }
        if (left || (stanceQueue & AttackLeft)) changeGrip(player, GripLeft, LeftLowered);
        for (int i = 0; i < AttackStates; ++i) buttons[i] &= ~AttackLeft;
    } else if (leftUse == LeftLowered) {
        if (left) stanceUsed = now;
        else if (!(stanceQueue & AttackLeft) && (now - stanceUsed >= StanceReturnTime || (buttons[AttackPressed] & AttackRight)))
            changeGrip(player, GripStance, LeftUnset);
    }
    if (stanceChanging && (hands->changed || hands->changing)) {
        // An action that starts before the game applied the new grip would use the old animations.
        DWORD pressed = buttons[AttackPressed] & (AttackLeft | AttackRight);
        if (pressed) {
            stanceQueue |= pressed;
            stanceQueued = now;
        }
        for (int i = 0; i < AttackStates; ++i) buttons[i] &= ~(AttackLeft | AttackRight);
        return;
    }
    stanceChanging = FALSE;
    DWORD ready = powerStance(hands) ? stanceQueue & AttackRight : stanceQueue;
    if (!ready) return;
    buttons[AttackPressed] |= ready;
    buttons[AttackHeld] |= ready;
    stanceQueue &= ~ready;
    stanceUsed = now;
}

// Swap the left and right attack buttons, so that the right ones always attack.
static void readAttackButtons(BYTE *pad, void *source, void *map)
{
    enum { Buttons = 0x128 };
    ((void (*)(BYTE *, void *, void *))eldenRingAt(0x364e40))(pad, source, map);
    DWORD *buttons = (DWORD *)(pad + Buttons);
    BYTE *player = localPlayer();
    const WeaponHands *hands = weaponHands(player);
    if (!hands) return;
    useStance(player, hands, buttons);
    if (!eldenRingInputs || (hands->grip != GripLeft && !powerStance(hands))) return;
    for (int i = 0; i < AttackStates; ++i)
        buttons[i] = (buttons[i] & ~(AttackRight | AttackLeft)) | (buttons[i] & AttackRight) << 1 | (buttons[i] & AttackLeft) >> 1;
}

static const CallPatch eldenRingCalls[] = {
    {0x3677ce, 0x364e40, readAttackButtons},
    {0x194838, 0x194a30, watchScreen}, {0x34f5ad, 0x34d930, stanceAllowed},
    {0x37d25d, 0x34f530, renewGrip}, {0x37d4a9, 0x34f530, renewGrip},
    {0x508e96, 0x503620, promptText}, {0x508fb6, 0x503620, promptText},
    {0x508ecd, 0x509510, setPrompt}, {0x508fce, 0x509510, setPrompt}, {0x455a78, 0xaf3f30, promptButtons},
    {0x455a8d, 0x455710, stepPrompt}
};

static BOOL eldenRingLayout(BYTE *image)
{
    return matchCalls(image, eldenRingCalls, ARRAYSIZE(eldenRingCalls)) &&
           !memcmp(image + 0x34f5e0, "\x89\x47\x10\x80\x89\xf0\x04\x00\x00\x01\xc6\x47\x35\x01", 14) &&
           !memcmp(image + 0x34f4ff, "\x48\x8b\x0b\x89\x43\x10\x80\x89\xf0\x04\x00\x00\x01\xc6\x43\x35\x01", 17) &&
           !memcmp(image + 0x1fb3bc, "\x41\x8b\x80\x28\x01\x00\x00\x0f\x28\xd1\xc1\xe8\x08", 13) &&
           !memcmp(image + 0x34d9b0, "\x48\x85\xc9\x74\x35\x48\x83\xb9\x78\x03\x00\x00\x00", 13) &&
           !memcmp(image + 0x34a768, "\x88\x4b\x3b", 3) &&
           !memcmp(image + 0x395bbf, "\x8b\x50\x10\x83\xea\x05", 6) &&
           !memcmp(image + 0x395e4f, "\x8b\x8f\x28\x01\x00\x00", 6) &&
           !memcmp(image + 0x395e72, "\x8b\x8f\x2c\x01\x00\x00", 6) &&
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
        remapUser(user, state, known ? (PadMode)eldenRingScreen : PadRaw);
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

// Hook the controller after the optional helper, which also polls it from its own thread.
static DWORD hookEldenRingPad(void)
{
    enum { XInputGetStateOrdinal = 2 };
    void **slot = findImport("xinput1_3.dll", MAKEINTRESOURCEA(XInputGetStateOrdinal));
    if (!slot || !*slot) return ERROR_PROC_NOT_FOUND;
    readPad = *slot;
    return replaceImport(slot, eldenRingPad) ? ERROR_SUCCESS : ERROR_WRITE_FAULT;
}
