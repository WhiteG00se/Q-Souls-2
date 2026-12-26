#pragma once
#include "Respec.h"

// Keeps arrows, greatarrows and bolts when firing without affecting dropping,
// selling or storing them in the Item Box.
volatile LONG keepAmmo;

static void onConsumeArrow(BYTE *bag, void *list, BYTE *slot, int count, BYTE reason)
{
    if (InterlockedCompareExchange(&keepAmmo, 0, 0)) {
        // Restore the pending slot index when firing the last arrow so multi-shot bursts keep working.
        if (bag && slot) *(unsigned short *)(bag + 0x259e8) = *(unsigned short *)(slot + 0x1c);
        return;
    }
    ((void (*)(BYTE *, void *, BYTE *, int, BYTE))(scholarBase + 0x1b0c10))(bag, list, slot, count, reason);
}

static const CallPatch ammoCalls[] = {
    {0x1b6bda, 0x1b0c10, onConsumeArrow}
};

static BOOL ammoLayout(BYTE *image)
{
    return matchCalls(image, ammoCalls, ARRAYSIZE(ammoCalls)) &&
           !memcmp(image + 0x1b6b7a, "\x0f\xb7\x91\xe8\x59\x02\x00", 7) &&
           !memcmp(image + 0x1b6bbb, "\x66\x89\x83\xe8\x59\x02\x00", 7);
}
