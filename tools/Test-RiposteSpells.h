#pragma once

static int nativeCriticals;
static _Alignas(8) BYTE testList[0x40], testParams[0x40], testRow[0x28];
static void testLookup(BYTE *params, int id)
{
    if (params != testParams) abort();
    *(BYTE **)(params + 0x38) = testRow;
    *(int *)(testRow + 0x24) = id + 100;
}
static int testMaxUses(int key) { return key - 100; }
static void testCritical(BYTE *attacker) { nativeCriticals += !!attacker; }

// Spell IDs double as their maximum uses.
static int testAddUses(void *list, BYTE *node, int uses)
{
    if (list != &testList || uses <= 0) abort();
    int total = node[0x20] + uses, limit = spellId(node);
    node[0x20] = (BYTE)min(total, limit);
    return total - node[0x20];
}

static void testJump(size_t address, void *target)
{
    memcpy(scholarBase + address, "\xff\x25\0\0\0\0", 6);
    memcpy(scholarBase + address + 6, &target, 8);
}

static int testRiposteSpells(void)
{
    static const BYTE spells[][3] = { // Limit, uses before and after a riposte
        {5,0,1}, {6,6,6}, {7,0,2}, {8,0,3}, {8,0,0}, {8,0,0}, {7,7,7}, {3,2,3}, {3,0,0}, {4,9,4}, {4,0,1},
        {9,0,1}, {10,0,2}, {39,0,4}
    };
    enum { Count = ARRAYSIZE(spells), ImageSize = 0x1615000 };
    static _Alignas(8) BYTE nodes[Count][0x28], bag[0x259d0], links[3][0x18], manager[0xd8], player[8], attacker[0x28], grab[0x20];
    BYTE *image = scholarBase;
    scholarBase = VirtualAlloc(NULL, ImageSize, MEM_RESERVE | MEM_COMMIT, PAGE_EXECUTE_READWRITE);
    CHECK(scholarBase);
    testJump(0x32c530, testCritical);
    testJump(0x1aee80, testAddUses);
    testJump(0x1bb0f0, testLookup);
    testJump(0x1ab750, testMaxUses);
    *(BYTE **)(testList + 0x38) = testParams;
    BYTE **global = (BYTE **)(scholarBase + 0x16148f0);
    *global = manager;
    *(BYTE **)(manager + 0xa8) = links[0];
    *(BYTE **)(links[0] + 0x10) = links[1];
    *(BYTE **)(links[1] + 0x10) = links[2];
    *(BYTE **)(links[2] + 0x10) = bag;
    *(void **)(bag + 0x259c8) = &testList;
    *(BYTE **)(manager + 0xd0) = *(BYTE **)(attacker + 8) = player;
    *(BYTE **)(attacker + 0x20) = grab;
    for (int i = 0; i < Count; ++i) {
        ((BYTE **)(bag + 0x25910))[i] = nodes[i];
        *(int *)(nodes[i] + 0x14) = spells[i][0];
    }
    for (int test = 0; test < 7; ++test) {
        BOOL restores = test == 0 || test == 2; // Parry and guard break, but no backstab
        *(int *)(grab + 0x1c) = test < 3 ? test : 0;
        *(BYTE **)(attacker + 8) = test == 3 ? grab : player; // Another character
        *(BYTE **)(attacker + 0x20) = test == 4 ? NULL : grab;
        *global = test == 5 ? NULL : manager;
        *(BYTE **)(links[2] + 0x10) = test == 6 ? NULL : bag;
        for (int i = 0; i < Count; ++i) nodes[i][0x20] = spells[i][1];
        onCritical(attacker);
        CHECK(nativeCriticals == test + 1);
        for (int i = 0; i < Count; ++i) CHECK(nodes[i][0x20] == spells[i][restores ? 2 : 1]);
    }
    VirtualFree(scholarBase, 0, MEM_RELEASE);
    scholarBase = image;
    return 0;
}
