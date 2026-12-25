#pragma once
#include "Respec.h"

// Hides the lasting glow of rings, gear and buffs around the local player. Only the effect's
// visual action is held back, so its HUD icon and gameplay stay.
volatile LONG hideAuras;

typedef struct { int sfx; BYTE dummy, loop, priority, condition; float limit; } EffectVisual;

static BOOL isAura(const EffectVisual *visual)
{
    // Auras compete by priority and only the lowest number shows. 1-4 are harmful effects.
    enum { FirstBuff = 5, UseEffectPriority = 0xff };
    // Rings, armor and spells whose glow is always shown instead of competing.
    static const int always[] = {
        937, 938, 939, // Redeye Ring, Gower's Ring of Protection, Slumbering Dragoncrest Ring
        5182, 5183,    // Hush, Fall Control
        5218, 5219,    // Magic Barrier, Great Magic Barrier
        5446, 5466     // Sanctum Knight Leggings, Crown of the Old Iron King
    };
    if (visual->loop != 1) return FALSE;
    for (size_t i = 0; i < ARRAYSIZE(always); ++i) if (visual->sfx == always[i]) return TRUE;
    return visual->priority >= FirstBuff && visual->priority != UseEffectPriority;
}

// Effect controllers keep the character that carries the effect at +8.
static BOOL hiddenFor(BYTE *controller)
{
    BYTE *manager = *(BYTE **)(scholarBase + 0x16148f0), *player = manager ? *(BYTE **)(manager + 0xd0) : NULL;
    return hideAuras && player && *(BYTE **)(controller + 8) == player;
}

// The game asks this every frame and stops a running visual once it returns false.
static BYTE auraVisible(BYTE *action)
{
    if (isAura(*(EffectVisual **)(action + 0x48)) && hiddenFor(*(BYTE **)(action + 0x38))) return FALSE;
    return ((BYTE (*)(BYTE *))(scholarBase + 0x21ce70))(action);
}

static void startBodyVisual(BYTE *controller, int id)
{
    BOOL barrier = id == 501010 || id == 501020; // Magic Barrier, Great Magic Barrier
    if (!barrier || !hiddenFor(controller)) ((void (*)(BYTE *, int))(scholarBase + 0x23c2d0))(controller, id);
}

static const CallPatch auraCalls[] = {
    {0x21cbc4, 0x21ce70, auraVisible}, {0x21cf2d, 0x21ce70, auraVisible},
    {0x21c973, 0x23c2d0, startBodyVisual}
};

static BOOL auraLayout(BYTE *image)
{
    return matchCalls(image, auraCalls, ARRAYSIZE(auraCalls)) &&
           !memcmp(image + 0x21ce76, "\x48\x8b\x51\x38\x48\x8b\xd9\x48\x8b\x42\x08", 11) && // Controller, then character.
           !memcmp(image + 0x21ce98, "\x48\x8b\x41\x48\x0f\xb6\x48\x07", 8) &&
           !memcmp(image + 0x21c72c, "\x80\x7a\x05\x01", 4) && !memcmp(image + 0x21c73c, "\x0f\xb6\x42\x06", 4);
}
