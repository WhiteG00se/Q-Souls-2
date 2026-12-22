#pragma once

// The player's fall damage by height: 0-5% of maximum HP at 5-7 m, up to 30% at 10 m, always lethal from 19.5 m.
// Cap the height at 7 m, so damage never exceeds 5%. Enemies use another routine.
enum { FallDamageSite = 0x380600 };

static BOOL fallDamageLayout(const BYTE *image)
{
    return !memcmp(image + FallDamageSite,
        "\x0f\x2f\xf1\xf3\x48\x0f\x2a\xd1\x72\x19\x48\x8b\x46\x08\xf3\x0f\x10\x7b\x0c", 19);
}

static BOOL capFallDamage(BYTE *image)
{
    static const BYTE patch[] = {
        0xf3,0x48,0x0f,0x2a,0xd1,                 // cvtsi2ss xmm2, rcx (maximum HP, as before)
        0xf3,0x44,0x0f,0x5d,0x8f,0xf8,0x01,0,0,   // minss xmm9, [7 m]
        0xeb,0x13                                 // Skip the lethal-height branch.
    };
    BYTE *site = image + FallDamageSite;
    DWORD old;
    if (!VirtualProtect(site, sizeof(patch), PAGE_EXECUTE_READWRITE, &old)) return FALSE;
    memcpy(site, patch, sizeof(patch));
    FlushInstructionCache(GetCurrentProcess(), site, sizeof(patch));
    return VirtualProtect(site, sizeof(patch), old, &old);
}
