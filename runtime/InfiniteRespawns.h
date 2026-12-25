#pragma once

// Scholar skips the 12-kill despawn limit for normal enemies (GENERATOR_PARAM+0x48 bit 0x80)
// when the player is in the Company of Champions (EnemyGeneratorManager+0x305 bit 0x10).
// Turn those four covenant checks into unconditional jumps so normal enemies always respawn,
// while one-time enemies, bosses, mimics and crystal lizards stay unaffected.
typedef struct {
    DWORD site;
    BYTE length;
    BYTE jumpOffset;
    const BYTE *expected;
} RespawnPatch;

static const BYTE respawnDeathBytes[] = {
    0xf6,0x46,0x48,0x80,                 // test byte ptr [rsi+0x48], 0x80
    0x74,0x09,                           // je +9
    0xf6,0x85,0x05,0x03,0x00,0x00,0x10,  // test byte ptr [rbp+0x305], 0x10
    0x75,0x45                            // jne +0x45 (skip dead-counter increment)
};

static const BYTE respawnCanSpawnBytes[] = {
    0xf6,0x40,0x48,0x80,                 // test byte ptr [rax+0x48], 0x80
    0x74,0x14,                           // je +0x14
    0x48,0x8b,0x05,0x30,0x28,0x20,0x01,  // mov rax, [GameManagerImp]
    0x48,0x8b,0x48,0x40,                 // mov rcx, [rax+0x40]
    0xf6,0x81,0x05,0x03,0x00,0x00,0x10,  // test byte ptr [rcx+0x305], 0x10
    0x75,0xa5                            // jne -0x5b (return true)
};

static const BYTE respawnNextBytes[] = {
    0xf6,0x40,0x48,0x80,                 // test byte ptr [rax+0x48], 0x80
    0x74,0x14,                           // je +0x14
    0x48,0x8b,0x05,0xa8,0x27,0x20,0x01,  // mov rax, [GameManagerImp]
    0x48,0x8b,0x48,0x40,                 // mov rcx, [rax+0x40]
    0xf6,0x81,0x05,0x03,0x00,0x00,0x10,  // test byte ptr [rcx+0x305], 0x10
    0x75,0x9d                            // jne -0x63 (return true)
};

static const BYTE respawnDespawnedBytes[] = {
    0xf6,0x40,0x48,0x80,                 // test byte ptr [rax+0x48], 0x80
    0x74,0x14,                           // je +0x14
    0x48,0x8b,0x05,0x1a,0x21,0x20,0x01,  // mov rax, [GameManagerImp]
    0x48,0x8b,0x48,0x40,                 // mov rcx, [rax+0x40]
    0xf6,0x81,0x05,0x03,0x00,0x00,0x10,  // test byte ptr [rcx+0x305], 0x10
    0x75,0xaf                            // jne -0x51 (return false)
};

static const RespawnPatch respawnPatches[] = {
    {0x40fe82, sizeof(respawnDeathBytes), 13, respawnDeathBytes},
    {0x4120b3, sizeof(respawnCanSpawnBytes), 24, respawnCanSpawnBytes},
    {0x41213b, sizeof(respawnNextBytes), 24, respawnNextBytes},
    {0x4127c9, sizeof(respawnDespawnedBytes), 24, respawnDespawnedBytes}
};

static BOOL infiniteRespawnsLayout(const BYTE *image)
{
    for (size_t i = 0; i < ARRAYSIZE(respawnPatches); ++i)
        if (memcmp(image + respawnPatches[i].site, respawnPatches[i].expected, respawnPatches[i].length))
            return FALSE;
    return TRUE;
}

static BOOL enableInfiniteRespawns(BYTE *image)
{
    for (size_t i = 0; i < ARRAYSIZE(respawnPatches); ++i) {
        BYTE *jump = image + respawnPatches[i].site + respawnPatches[i].jumpOffset;
        DWORD old;
        if (!VirtualProtect(jump, 1, PAGE_EXECUTE_READWRITE, &old)) return FALSE;
        *jump = 0xeb;
        FlushInstructionCache(GetCurrentProcess(), jump, 1);
        if (!VirtualProtect(jump, 1, old, &old)) return FALSE;
    }
    return TRUE;
}
