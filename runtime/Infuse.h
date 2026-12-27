#pragma once
#include "Respec.h"

// Free weapon infusions (0 souls, stone required in inventory but not consumed)
// and a bonfire menu entry opening McDuff's native infusion screen.
enum { InfuseGroupSize = 0x3d88 };

typedef struct { int souls, item, count; } InfusionCost;
typedef struct { void *scene; int index, pad; } InfuseLayoutPair;
typedef InfusionCost *(*InfusionCostLookup)(void *, InfusionCost *, BYTE);
typedef void *(*InfusionPayBuilder)(void *, void *, const InfusionCost *);

static const wchar_t *infuseLabel(unsigned language)
{
    // Same order as levelTitle.
    static const wchar_t *const labels[] = {
        L"武器の変質強化", L"Infuse Weapon",
        L"Imprégner une arme", L"Waffe durchwirken",
        L"Infondi arma", L"Imbuir arma",
        L"무기 변질 강화", L"質變強化武器",
        L"Закалить оружие", L"Nasyć broń",
        L"Imbuir arma", L"Imbuir arma"
    };
    return labels[language < ARRAYSIZE(labels) ? language : 1];
}

static InfusionCost *zeroInfusionSouls(InfusionCostLookup lookup, void *spec, InfusionCost *out, BYTE attr)
{
    lookup(spec, out, attr);
    out->souls = 0;
    return out;
}

static void *skipInfusionPayment(InfusionPayBuilder build, void *owner, void *action)
{
    InfusionCost free = {0, 0, 0};
    return build(owner, action, &free);
}

static InfusionCost *onInfusionCost(void *spec, InfusionCost *out, BYTE attr)
{
    return zeroInfusionSouls((InfusionCostLookup)(scholarBase + 0x34ee0), spec, out, attr);
}

static void *onInfusionPay(void *owner, void *action, const InfusionCost *cost)
{
    (void)cost;
    return skipInfusionPayment((InfusionPayBuilder)(scholarBase + 0x48b20), owner, action);
}

static InfuseLayoutPair *initInfuseDialogLayout(BYTE *group, const BYTE *scene)
{
    // McDuff's attribute picker uses sub-layout 9 of the same layout scene (0x12) at bonfire +0x300.
    InfuseLayoutPair *dialog = (InfuseLayoutPair *)(group + InfuseGroupSize);
    dialog->scene = *(void *const *)(scene + 0x300);
    dialog->index = 9;
    dialog->pad = 0;
    return dialog;
}

static void *infuseGroup(BYTE *scene, void *heap)
{
    static void *const noNpcParam = NULL;
    BYTE *group = ((BYTE *(*)(size_t, size_t, void *))(scholarBase + 0x833320))(
        InfuseGroupSize + sizeof(InfuseLayoutPair), 8, heap);
    if (!group) return NULL;
    InfuseLayoutPair *dialog = initInfuseDialogLayout(group, scene);
    return ((void *(*)(void *, BYTE *, const InfuseLayoutPair *, void *const *))(scholarBase + 0xaab80))(
        group, scene + 0x300, dialog, &noNpcParam);
}

static const CallPatch infuseCalls[] = {
    {0xab676, 0x34ee0, onInfusionCost},
    {0xabc12, 0x34ee0, onInfusionCost},
    {0xad4f3, 0x34ee0, onInfusionCost},
    {0xad5b6, 0x48b20, onInfusionPay}
};

static BOOL infuseLayout(BYTE *image)
{
    DWORD ctorDisp;
    memcpy(&ctorDisp, image + 0xc675e, 4);
    return matchCalls(image, infuseCalls, ARRAYSIZE(infuseCalls)) &&
           image[0xc675d] == 0xe8 && 0xc6762 + ctorDisp == 0xaab80 &&
           !memcmp(image + 0xc6736, "\xb9\x88\x3d\x00\x00", 5) &&
           !memcmp(image + 0xc6749, "\x4c\x8d\x87\x38\x01\x00\x00\x48\x8d\x97\x08\x01\x00\x00", 14) &&
           !memcmp(image + 0xc5726, "\x41\xc7\x87\x40\x01\x00\x00\x09\x00\x00\x00", 11) &&
           !memcmp(image + 0xd6b21, "\x48\x89\x87\x00\x03\x00\x00\xc7\x87\x08\x03\x00\x00\x04\x00\x00\x00", 17) &&
           !memcmp(image + 0x104010, "\x48\x8b\x01\x48\x85\xc0\x74\x0c", 8) &&
           !memcmp(image + 0x34f19, "\x8b\x04\x82\x89\x07", 5) &&
           !memcmp(image + 0x48b47, "\x44\x8b\x08\x45\x85\xc9\x75\x0c", 8) &&
           !memcmp(image + 0x48b9c, "\x85\xdb\x75\x07", 4) &&
           !memcmp(image + 0xabc17, "\x8b\x4c\x24\x40\x85\xc9\x75\x06\x39\x4c\x24\x44\x7e\x25", 14) &&
           !memcmp(image + 0xad04d, "\x48\x8b\x81\x80\x3d\x00\x00", 7) &&
           !memcmp(image + 0xad10d, "\x48\x8b\x03\x48\x8d\x54\x24\x50\x48\x89\x47\x10\x48\x8b\x43\x08", 16);
}
