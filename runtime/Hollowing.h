#pragma once

enum { HollowingPenaltySite = 0x2029b5 };
#define HOLLOWING_MULTIPLY "\xf3\x0f\x59\x86\x30\x04\x00\x00"

static BOOL hollowingLayout(const BYTE *image)
{
    return !memcmp(image + HollowingPenaltySite - 4,
        "\xf3\x0f\x5c\x00" HOLLOWING_MULTIPLY "\xf3\x0f\x5c\xc8", 16);
}

static BOOL installBindingRing(BYTE *image, BYTE *stub)
{
    // Scholar multiplies HP lost to hollowing by 0.5 with the Ring of Binding.
    // Cancel that loss while equipped, keeping the native hollowing counter.
    static const BYTE adjustPenalty[] =
        "\x81\xbe\x30\x04\x00\x00\x00\x00\x00\x3f" // cmp dword ptr [rsi+430h], 0.5f
        "\x74\x09"                              // je ignorePenalty
        HOLLOWING_MULTIPLY
        "\xc3"                                  // ret
        "\x0f\x57\xc0\xc3";                      // ignorePenalty: xorps xmm0, xmm0; ret
    BYTE *site = image + HollowingPenaltySite;
    BYTE call[] = {0xe8, 0, 0, 0, 0, 0x90, 0x90, 0x90};
    DWORD displacement = (DWORD)((uintptr_t)stub - (uintptr_t)(site+5));
    memcpy(call+1, &displacement, sizeof(displacement));

    DWORD old;
    if (!VirtualProtect(stub, sizeof(adjustPenalty)-1, PAGE_EXECUTE_READWRITE, &old)) return FALSE;
    memcpy(stub, adjustPenalty, sizeof(adjustPenalty)-1);
    FlushInstructionCache(GetCurrentProcess(), stub, sizeof(adjustPenalty)-1);
    if (!VirtualProtect(stub, sizeof(adjustPenalty)-1, old, &old) ||
        !VirtualProtect(site, sizeof(call), PAGE_EXECUTE_READWRITE, &old)) return FALSE;
    memcpy(site, call, sizeof(call));
    FlushInstructionCache(GetCurrentProcess(), site, sizeof(call));
    return VirtualProtect(site, sizeof(call), old, &old);
}
