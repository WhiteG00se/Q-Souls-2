#pragma once

enum { HollowingPenaltySite = 0x2029b5, HollowingDeathSite = 0x37dd44 };
#define HOLLOWING_MULTIPLY "\xf3\x0f\x59\x86\x30\x04\x00\x00"
#define HOLLOWING_BLESSING_TEST "\x48\x85\x87\xb8\x04\x00\x00"

static BOOL hollowingLayout(const BYTE *image)
{
    return !memcmp(image + HollowingPenaltySite - 4,
               "\xf3\x0f\x5c\x00" HOLLOWING_MULTIPLY "\xf3\x0f\x5c\xc8", 16) &&
           !memcmp(image + HollowingDeathSite - 10,
               "\x48\xb8\x00\x00\x00\x00\x00\x00\x00\x04" HOLLOWING_BLESSING_TEST "\x75\x13", 19);
}

static BOOL installHollowingStub(BYTE *site, size_t siteLength, BYTE *stub, const BYTE *code, size_t codeLength)
{
    BYTE call[8] = {0xe8, 0, 0, 0, 0, 0x90, 0x90, 0x90};
    DWORD displacement = (DWORD)((uintptr_t)stub - (uintptr_t)(site + 5));
    memcpy(call + 1, &displacement, sizeof(displacement));

    DWORD old;
    if (!VirtualProtect(stub, codeLength, PAGE_EXECUTE_READWRITE, &old)) return FALSE;
    memcpy(stub, code, codeLength);
    FlushInstructionCache(GetCurrentProcess(), stub, codeLength);
    if (!VirtualProtect(stub, codeLength, old, &old) ||
        !VirtualProtect(site, siteLength, PAGE_EXECUTE_READWRITE, &old)) return FALSE;
    memcpy(site, call, siteLength);
    FlushInstructionCache(GetCurrentProcess(), site, siteLength);
    return VirtualProtect(site, siteLength, old, &old);
}

static BOOL installBindingRing(BYTE *image, BYTE *stub)
{
    // Scholar multiplies HP lost to hollowing by 0.5 with the Ring of Binding.
    // Cancel that loss while equipped, and skip death hollowing like Vendrick's Blessing.
    static const BYTE adjustPenalty[] =
        "\x81\xbe\x30\x04\x00\x00\x00\x00\x00\x3f" // cmp dword ptr [rsi+430h], 0.5f
        "\x74\x09"                                 // je ignorePenalty
        HOLLOWING_MULTIPLY
        "\xc3"                                     // ret
        "\x0f\x57\xc0\xc3";                        // ignorePenalty: xorps xmm0, xmm0; ret
    static const BYTE preventHollowing[] =
        "\x81\xbf\x30\x04\x00\x00\x00\x00\x00\x3f" // cmp dword ptr [rdi+430h], 0.5f
        "\x74\x08"                                 // je keepHuman
        HOLLOWING_BLESSING_TEST                    // test qword ptr [rdi+4b8h], rax
        "\xc3"                                     // ret
        "\x48\x85\xff\xc3";                        // keepHuman: test rdi, rdi; ret
    return installHollowingStub(image + HollowingPenaltySite, 8, stub, adjustPenalty, sizeof(adjustPenalty) - 1) &&
           installHollowingStub(image + HollowingDeathSite, 7, stub + 32, preventHollowing, sizeof(preventHollowing) - 1);
}
