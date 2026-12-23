#pragma once
#include "Respec.h"

// Count all attuned copies together and grant the extra use once per spell.
enum { SpellNodes = 14 };
enum { CriticalBackstab = 1 }; // GrabParam kind; 0 follows a parry and 2 a guard break.

static BYTE *spellBag(BYTE *manager)
{
    BYTE *bag = *(BYTE **)(manager + 0xa8);
    for (int i = 0; bag && i < 3; ++i) bag = *(BYTE **)(bag + 0x10);
    return bag;
}

static int spellId(const BYTE *node) { return *(const int *)(node + 0x14); }

static void restoreSpells(BYTE *bag)
{
    // Adds uses up to the spell's limit and returns the rest.
    int (*addUses)(void *, BYTE *, int) = (int (*)(void *, BYTE *, int))(scholarBase + 0x1aee80);
    void (*lookup)(BYTE *, int) = (void (*)(BYTE *, int))(scholarBase + 0x1bb0f0);
    int (*maxUses)(int) = (int (*)(int))(scholarBase + 0x1ab750);
    BYTE *list = *(BYTE **)(bag + 0x259c8);
    BYTE *params = list ? *(BYTE **)(list + 0x38) : NULL;
    if (!params) return;
    BYTE **nodes = (BYTE **)(bag + 0x25910);
    for (int i = 0; i < SpellNodes && nodes[i]; ++i) {
        int id = spellId(nodes[i]), first = 0, copies = 0;
        while (spellId(nodes[first]) != id) ++first;
        if (first != i) continue; // Handled with its first copy.
        for (int j = i; j < SpellNodes && nodes[j]; ++j) copies += spellId(nodes[j]) == id;
        // Follow the same spell lookup and player-adjusted limit as addUses.
        lookup(params, id);
        BYTE *row = *(BYTE **)(params + 0x38);
        if (!row) continue;
        int limit = maxUses(*(int *)(row + 0x24));
        if (limit <= 0) continue;
        int uses = limit * copies / 10 + 1;
        // A full copy leaves its share to the next one.
        for (int j = i; j < SpellNodes && nodes[j] && uses > 0; ++j) {
            if (spellId(nodes[j]) != id) continue;
            int rest = addUses(list, nodes[j], uses);
            uses = min(uses, rest); // A copy above its limit returns more than it was given.
        }
    }
}

static void onCritical(BYTE *attacker)
{
    ((void (*)(BYTE *))(scholarBase + 0x32c530))(attacker);
    BYTE *manager = *(BYTE **)(scholarBase + 0x16148f0), *grab = *(BYTE **)(attacker + 0x20);
    if (!manager || !grab || *(int *)(grab + 0x1c) == CriticalBackstab) return;
    BYTE *player = *(BYTE **)(manager + 0xd0), *bag = spellBag(manager);
    if (player && player == *(BYTE **)(attacker + 8) && bag) restoreSpells(bag);
}

static const CallPatch riposteCalls[] = {{0x15bc14, 0x32c530, onCritical}};

static BOOL riposteLayout(BYTE *image)
{
    return matchCalls(image, riposteCalls, ARRAYSIZE(riposteCalls)) &&
           !memcmp(image + 0x32c5d8, "\x80\x7f\x14\x01\x48\x8b\x47\x20\x8b\x50\x30", 11) &&
           !memcmp(image + 0x40427, "\x48\x8b\x80\xa8\x00\x00\x00", 7) &&
           !memcmp(image + 0x1b2f25, "\x4d\x8d\xbd\x10\x59\x02\x00", 7) &&
           !memcmp(image + 0x1b31a7, "\x49\x8b\x8d\xc8\x59\x02\x00\x49\x8b\xd1\xe8", 11) &&
           !memcmp(image + 0x1aee80, "\x40\x53\x55\x56\x57\x41\x56\x48\x83\xec\x20\x48\x8b\xea\x8b\x52\x14\x4c\x8b\xf1"
                                     "\x48\x8b\x49\x38\x41\x8b\xd8\x33\xff\xe8\x4e\xc2\x00\x00"
                                     "\x49\x8b\x46\x38\x0f\xb6\x75\x20\x48\x8b\x50\x38\x03\xf3\x8b\x4a\x24\x89\x74\x24\x58"
                                     "\xe8\x94\xc8\xff\xff", 60);
}
