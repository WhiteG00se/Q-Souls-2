#pragma once
#include "Respec.h"

volatile LONG durabilityRework;
static BOOL reworkEnabled(void) { return InterlockedCompareExchange(&durabilityRework,0,0)!=0; }

// Incoming hit and guard wear. Effect damage and death-ring destruction have
// their own paths, so leave those dispatches intact.
static void (*singleWear)(void *,int,int,float);
static void (*groupWear)(void *,int,float);
static void onSingleWear(void *ctrl,int type,int slot,float amount)
{
    if (!reworkEnabled()) singleWear(ctrl,type,slot,amount);
}
static void onGroupWear(void *ctrl,int type,float amount)
{
    if (!reworkEnabled()) groupWear(ctrl,type,amount);
}

typedef BYTE (*ChangeDurability)(BYTE *,int,float,BYTE);
typedef float (*ReadDurability)(void *,int);
typedef void (*WriteDurability)(void **,int,float);

static float acidFloor(float current,float next)
{
    return next<1 && next<current ? (current<1 ? current : 1) : next;
}

// The native weapon routine resolves active hand (-2/-1) or explicit slot.
// Follow its equipment lookup so swapped weapons and both hands work.
static void *wearEquipment(BYTE *ctrl)
{
    typedef void *(*Get)(void *);
    void *owner=*(void **)(ctrl+8);
    void *player=(*(Get **)owner)[0x120/8](owner);
    return player ? (*(Get **)player)[0x70/8](player) : NULL;
}

static float hitCost(int id) { return id==3250000 ? 25.f : 0.f; }

static BYTE onWeaponHit(BYTE *ctrl,int slot,float delta,BYTE broken)
{
    if (reworkEnabled()) {
        void *gear=wearEquipment(ctrl);
        if (!gear) return 0;
        typedef int (*SlotQuery)(void *,int);
        int index=((SlotQuery)(scholarBase+0x34e6a0))(gear,slot);
        if ((unsigned)index>=6) return 0;
        int id=((SlotQuery)(scholarBase+0x348a80))(gear,index);
        delta=-hitCost(id);
        if (!delta) return 0;
    }
    return ((ChangeDurability)(scholarBase+0x1f8710))(ctrl,slot,delta,broken);
}

static BYTE onWeaponEffect(BYTE *ctrl,int slot,float delta,BYTE broken)
{
    if (delta<0 && reworkEnabled()) {
        BYTE *status=*(BYTE **)(*(BYTE **)(ctrl+8)+0xb8);
        // Corrosion targets all weapons or also damages armor/rings. A
        // weapon-only skill must still be able to spend its last point.
        if (slot>=0 || *(int *)(status+0x35c)<0 || *(int *)(status+0x360)<0) {
            void *gear=wearEquipment(ctrl);
            if (!gear) return 0;
            float current=((ReadDurability)(scholarBase+0x349070))(gear,slot);
            delta=acidFloor(current,current+delta)-current;
        }
    }
    return ((ChangeDurability)(scholarBase+0x1f8710))(ctrl,slot,delta,broken);
}

static void onArmorEffect(void **pair,int slot,float value)
{
    if (value<1 && reworkEnabled())
        value=acidFloor(((ReadDurability)(scholarBase+0x348650))(pair[1],slot),value);
    ((WriteDurability)(scholarBase+0x154540))(pair,slot,value);
}
static void onRingEffect(void **pair,int slot,float value)
{
    if (value<1 && reworkEnabled())
        value=acidFloor(((ReadDurability)(scholarBase+0x348c80))(pair[1],slot),value);
    ((WriteDurability)(scholarBase+0x154600))(pair,slot,value);
}

static const CallPatch durabilityCalls[] = {
    {0x1f82fb,0x1f8710,onWeaponHit}, {0x1f83c1,0x1f8710,onWeaponHit},
    {0x1f8c6e,0x1f8710,onWeaponEffect}, {0x1f8cb5,0x1f8710,onWeaponEffect},
    {0x1f8d4c,0x1f8710,onWeaponEffect},
    {0x1f857c,0x154540,onArmorEffect}, {0x1f8f25,0x154600,onRingEffect}
};
