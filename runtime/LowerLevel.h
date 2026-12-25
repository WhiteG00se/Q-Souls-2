#pragma once
#include "Respec.h"

// Used by the Q Souls menu when its Level Cap is below the character's level.
#define NATIVE(rva, result, ...) ((result (*)(__VA_ARGS__))(scholarBase + (rva)))
enum { StatusLevel = 0xd0, StatusSouls = 0xec, StatusSoulsLocked = 0xf0 };

static BYTE *playerStatus(void)
{
    BYTE *manager = *(BYTE **)(scholarBase + 0x16148f0), *player = manager ? *(BYTE **)(manager + 0xd0) : NULL;
    return player ? *(BYTE **)(player + 0x490) : NULL;
}

int playerLevel(void)
{
    BYTE *status = playerStatus();
    return status ? *(int *)(status + StatusLevel) : 0;
}

static BOOL lowerDraft(LevelDraft *d, int levels)
{
    for (; levels; --levels) {
        unsigned highest = 0;
        for (unsigned i = 1; i < 9; ++i)
            if (d->stats[i] > d->stats[highest]) highest = i;
        if (!lowerStat(d, highest)) return FALSE;
    }
    return TRUE;
}

// Returns the souls refunded for all levels above the cap, or -1 when lowering is not possible.
int lowerLevel(int cap, BOOL apply)
{
    enum { MaxSouls = 999999999 };
    BYTE *status = playerStatus();
    int level = playerLevel(), souls = status ? *(int *)(status + StatusSouls) : 0;
    if (cap < 1 || level <= cap || souls < 0 || souls > MaxSouls || status[StatusSoulsLocked]) return -1;
    long long refund = 0;
    // The native price is the cost of the level after the given one.
    for (int i = cap; i < level; ++i) refund += NATIVE(0x38d140, int, int)(i);
    refund = min(refund, MaxSouls - souls);
    if (!apply) return (int)refund;

    // Same steps as confirming the native Level Up screen.
    _Alignas(16) LevelDraft draft;
    NATIVE(0x1fb530, void *, LevelDraft *)(&draft);
    BOOL lowered = lowerDraft(&draft, level - cap) && draft.level == cap;
    if (lowered) {
        loweredDraft = &draft;
        NATIVE(0x38b1a0, void, BYTE *, LevelDraft *)(status, &draft);
        loweredDraft = NULL;
        // Not through the native reward function, which would also raise Soul Memory.
        *(int *)(status + StatusSouls) = souls + (int)refund;
        BYTE *data = *(BYTE **)(*(BYTE **)(scholarBase + 0x16148f0) + 0xa8);
        BYTE *inventory = data ? *(BYTE **)(data + 0x10) : NULL;
        if (inventory) {
            NATIVE(0x1ac590, void, BYTE *)(inventory);
            NATIVE(0x1ac360, void, BYTE *, float, int)(inventory, 0, 0);
        }
    }
    NATIVE(0x1fb520, void, LevelDraft *)(&draft);
    return lowered ? (int)refund : -1;
}
#undef NATIVE

static BOOL lowerLevelLayout(BYTE *image)
{
    return !memcmp(image + 0x1fb530, "\x48\x89\x5c\x24\x08\x57\x48\x83\xec\x20\x48\x8b\xf9\xe8\x1e\x0b\x19\x00", 18) &&
           !memcmp(image + 0x1fb520, "\xe9\x9b\x0b\x19\x00", 5) &&
           !memcmp(image + 0x38d140, "\x48\x89\x5c\x24\x10\x48\x89\x6c\x24\x18\x57\x48\x83\xec\x20\x48\x8b\x05\x9a\x77\x28\x01", 22) &&
           // The status getter returns +8, where the draft's level at +0xc8 lands at +0xd0.
           !memcmp(image + 0x38b990, "\xe9\x0e\x74\xce\xff", 5) && !memcmp(image + 0x72da3, "\x48\x8d\x41\x08", 4) &&
           // Level Up confirmation: commit, held souls and their lock, then the inventory refresh.
           !memcmp(image + 0x38b1a0, "\x48\x85\xd2\x0f\x84\xa0\x01\x00\x00\x48\x89\x5c\x24\x18", 14) &&
           !memcmp(image + 0x38b2d0, "\x8b\x8b\xec\x00\x00\x00\x3b\xc1", 8) &&
           !memcmp(image + 0x38b2e0, "\x80\xbb\xf0\x00\x00\x00\x00", 7) &&
           !memcmp(image + 0xc9fde, "\xe8\xad\x25\x0e\x00\x45\x33\xc0\x48\x8b\xcd\x0f\x57\xc9\xe8\x6f\x23\x0e\x00", 19);
}
