#pragma once

namespace {
// Scholar counts playthroughs from 1 (NG) and stops scaling at 8 (NG+7).
constexpr int lastCycle = 8;
BYTE **gameManager;
int shownCycle; // Read on the game thread; the renderer only draws this copy.
int (*effectiveCycle)();
BYTE (*setEventFlag)(void *flags, unsigned id, BYTE value);

BYTE *child(BYTE *object, size_t offset) { return object ? *(BYTE **)(object+offset) : nullptr; }
int *cycleCounter()
{
    BYTE *status=child(child(*gameManager,0xa8),0xc0);
    return status ? (int *)(status+0x68) : nullptr;
}

// The host's cycle in another player's world, or 0 while no character is loaded.
int readCycle(const int *counter)
{
    return counter ? effectiveCycle() : 0;
}

void moveCycle(int delta)
{
    int *counter=cycleCounter();
    int current=shownCycle=readCycle(counter), next=current+delta;
    void *flags=child(child(*gameManager,0x70),0x20);
    if (!current || current!=*counter || !flags || next<1 || (delta>0 && current>=lastCycle)) return;
    *counter=next;
    shownCycle=readCycle(counter);
    // Scholar's own transition raises these for NG+ and NG+2. Loading a save
    // with the first one still set would turn NG back into NG+.
    setEventFlag(flags,100100,next>=2);
    setEventFlag(flags,100110,next>=3);
}

bool resolveCycle(BYTE *image)
{
    gameManager=(BYTE **)(image+0x16148f0);
    effectiveCycle=(int (*)())(image+0x19ee30);
    setEventFlag=(BYTE (*)(void *, unsigned, BYTE))(image+0x474a60);
    return !memcmp(image+0x19ee36,"\x48\x8b\x05\xb3\x5a\x47\x01",7) &&
           !memcmp(image+0x19ee6b,"\x48\x8b\x80\xa8\x00\x00\x00\x48\x85\xc0\x74\x0f\x48\x8b\x80\xc0\x00\x00\x00\x48\x85\xc0\x74\x03\x8b\x58\x68",27) &&
           !memcmp(image+0x47492a,"\xba\x04\x87\x01\x00",5) &&
           !memcmp(image+0x474991,"\xba\x0e\x87\x01\x00",5) &&
           !memcmp(image+0x474a60,"\x48\x89\x5c\x24\x08\x48\x89\x74\x24\x10\x57\x48\x83\xec\x20\x48\x8b\x05\x7a\xfe\x19\x01",22);
}
}
