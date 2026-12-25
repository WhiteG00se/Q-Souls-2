#pragma once

// Move bonfire torch lighting from the standing prompt into the bonfire menu.
// Sconces and braziers keep their normal standing prompts because they lack MapObjBonfireComponent.
enum {
    BonfireActionUpdateJump = 0x4559e7,
    BonfireActionUpdateTarget = 0x453ce0,
    ActionTypeLightTorch = 0x1c
};

static const wchar_t *torchLabel(unsigned language)
{
    // Same order as levelTitle.
    static const wchar_t *const labels[] = {
        L"たいまつに火を灯す", L"Light Torch",
        L"Allumer la torche", L"Fackel anzünden",
        L"Accendi torcia", L"Encender antorcha",
        L"횃불에 불 붙이기", L"點燃火把",
        L"Зажечь факел", L"Zapal pochodnię",
        L"Acender tocha", L"Encender antorcha"
    };
    return labels[language < ARRAYSIZE(labels) ? language : 1];
}

static BYTE *torchPlayer(void)
{
    BYTE *manager = *(BYTE **)(scholarBase + 0x16148f0);
    return manager ? *(BYTE **)(manager + 0xd0) : NULL;
}

static BOOL canLightTorch(void)
{
    BYTE *player = torchPlayer();
    return player && ((BYTE (*)(BYTE *))(scholarBase + 0x16e250))(player);
}

static BOOL lightPlayerTorch(void)
{
    if (!canLightTorch()) return FALSE;
    BYTE *player = torchPlayer();
    BYTE *state = player ? *(BYTE **)(player + 0xb8) : NULL;
    if (!state) return FALSE;
    *(WORD *)(state + 0x6d5) = 0x0101;
    ((void (*)(BYTE *, int))(scholarBase + 0x34f300))(player, 0);
    return TRUE;
}

static BOOL isBonfireTorchPrompt(BYTE *button)
{
    if (!button || *(DWORD *)(button + 0x8c) != ActionTypeLightTorch) return FALSE;
    BYTE *obj = ((BYTE *(*)(BYTE *))(scholarBase + 0x17b830))(button + 0x90);
    if (!obj) return FALSE;
    typedef BYTE *(*GetClass)(void *);
    BYTE *cls = ((GetClass)(*(void ***)obj)[3])(obj);
    BYTE *mapObjClass = ((BYTE *(*)(void))(scholarBase + 0x3baa40))();
    while (cls && cls != mapObjClass) cls = *(BYTE **)(cls + 8);
    if (cls != mapObjClass) return FALSE;
    void *bonfireVtable = scholarBase + 0x10c5848;
    for (BYTE *comp = *(BYTE **)(obj + 0x18); comp; comp = *(BYTE **)(comp + 0x10))
        if (*(void **)comp == bonfireVtable) return TRUE;
    return FALSE;
}

static void updateActionButton(BYTE *button)
{
    if (isBonfireTorchPrompt(button)) return;
    ((void (*)(BYTE *))(scholarBase + BonfireActionUpdateTarget))(button);
}

static const CallPatch torchCalls[] = {
    {BonfireActionUpdateJump, BonfireActionUpdateTarget, updateActionButton}
};

static BOOL bonfireTorchLayout(const BYTE *image, uintptr_t base)
{
    DWORD disp;
    memcpy(&disp, image + BonfireActionUpdateJump + 1, 4);
    return image[BonfireActionUpdateJump] == 0xe9 &&
           BonfireActionUpdateJump + 5 + disp == BonfireActionUpdateTarget &&
           *(uintptr_t *)(image + 0x10c5848) == base + 0x1cbc50 &&
           !memcmp(image + 0x453d7a, "\x83\xbb\x8c\x00\x00\x00\x1c\x75\x12\x48\x8b\xcf\xe8\xc5\xa4\xd1\xff", 17) &&
           !memcmp(image + 0x453f9a, "\x48\x8d\x8b\x90\x00\x00\x00", 7) &&
           !memcmp(image + 0x453fb4, "\xe8\x77\x78\xd2\xff", 5) &&
           !memcmp(image + 0x16e250, "\x48\x85\xc9\x75\x03\x32\xc0\xc3\x48\x8b\x81\xb8\x00\x00\x00\x48", 16) &&
           !memcmp(image + 0x34f338, "\x41\xb8\x80\x8d\x5b\x00\x8b\xd7\x48\x8b\xc8\xe8\x88\xab\xff\xff", 16) &&
           !memcmp(image + 0x482fb6, "\x33\xd2\x66\xc7\x80\xd5\x06\x00\x00\x01\x01\xe8\x3a\xc3\xec\xff", 16) &&
           !memcmp(image + 0x2c680, "\x4c\x8d\x41\x38\x49\x8b\xc0\x4d\x8b\x88\x08\x08", 12);
}
