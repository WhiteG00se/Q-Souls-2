#pragma once
#include "RiposteSpells.h"

// Keeps the best copy of every armor piece and shield, and the best two of every other weapon.
enum { BagSlots = 0xf00, BagSlotSize = 0x28, BagEquipped = 2, BagStored = 4 };
enum { BagWeapon = 0, BagShield = 1, BagLegs = 5 }; // Head, chest, arms and legs follow the shields.

static BYTE *bagSlot(BYTE *bag, int index) { return bag + 0x28 + index*BagSlotSize; }

// The game clears a free slot. Copies in the item box or in a special state don't count at all.
static BOOL isCarried(const BYTE *slot) { return spellId(slot) && !slot[0x10] && !(slot[0x1f] & BagStored); }

// Copies to keep, or 0 for items that are never sold here.
static int copiesToKeep(const BYTE *slot)
{
    BYTE category = slot[0x1e];
    if (!isCarried(slot) || category > BagLegs) return 0;
    return category == BagWeapon ? 2 : 1;
}

static BOOL sameItem(const BYTE *a, const BYTE *b)
{
    return spellId(a) == spellId(b) && !((a[0x26] ^ b[0x26]) & 15); // Item and infusion
}

static BOOL isSurplus(BYTE *bag, int index)
{
    const BYTE *slot = bagSlot(bag, index);
    int keep = copiesToKeep(slot), better = 0;
    if (!keep || slot[0x1f] & BagEquipped) return FALSE;
    for (int i = 0; i < BagSlots && better < keep; ++i) {
        const BYTE *other = bagSlot(bag, i);
        if (i == index || !isCarried(other) || !sameItem(slot, other)) continue;
        int upgrade = (other[0x25] & 15) - (slot[0x25] & 15);
        better += upgrade > 0 || (!upgrade && (i < index || other[0x1f] & BagEquipped));
    }
    return better >= keep;
}

// Returns the souls for all surplus copies, and sells them when asked to.
static unsigned surplusSouls(BOOL sellThem)
{
    BYTE *manager = *(BYTE **)(scholarBase + 0x16148f0), *bag = manager ? spellBag(manager) : NULL;
    BYTE *player = bag ? *(BYTE **)(manager + 0xd0) : NULL, *status = player ? *(BYTE **)(player + 0x490) : NULL;
    if (!status) return 0;
    // The calls and the price of the native sell screen.
    BYTE *inventory = *(BYTE **)(*(BYTE **)(manager + 0xa8) + 0x10);
    BYTE *(*itemParam)(BYTE *, int) = (BYTE *(*)(BYTE *, int))(scholarBase + 0x1abf30);
    BYTE (*canSell)(BYTE *, int, int) = (BYTE (*)(BYTE *, int, int))(scholarBase + 0x1abaa0);
    BYTE (*sell)(BYTE *, int, int) = (BYTE (*)(BYTE *, int, int))(scholarBase + 0x1ac420);
    unsigned earned = 0;
    for (int i = BagSlots - 1; i >= 0; --i) {
        if (!isSurplus(bag, i)) continue;
        BYTE *row = itemParam(inventory, spellId(bagSlot(bag, i)));
        int price = row ? *(int *)(row + 0x34) : 0;
        if (price > 0 && canSell(inventory, i, 1) && (!sellThem || sell(inventory, i, 1))) earned = min(earned + price, 999999999u);
    }
    if (sellThem && earned) ((void (*)(BYTE *, unsigned))(scholarBase + 0x38ab40))(status, earned);
    return earned;
}

void sellDuplicates(void) { surplusSouls(TRUE); }

static BOOL sellLayout(BYTE *image)
{
    // Sell screen: size and arguments; the bonfire holds the same layout pair at +0x300.
    return !memcmp(image + 0xc662f, "\xb9\xd0\x3d\x00\x00", 5) &&
           !memcmp(image + 0xae966, "\x48\x8b\xbe\x08\x01\x00\x00\x48\x8b\xb6\x10\x01\x00\x00", 14) &&
           !memcmp(image + 0xd8856, "\x48\x8d\x91\x00\x03\x00\x00", 7) &&
           // Inventory: item lookup, sellable check, sale and slot cleanup.
           !memcmp(image + 0x1abf30, "\x48\x8b\x49\x10\xe9\x17\xac\xff\xff", 9) &&
           !memcmp(image + 0x1abaa0, "\x48\x8b\x49\x10\xe9\x07\xa9\xff\xff", 9) &&
           !memcmp(image + 0x1ac420, "\x48\x8b\x49\x10\xe9\xd7\xb4\xff\xff", 9) &&
           // Slot flags: equipping sets 2, the item box toggles 4.
           !memcmp(image + 0x1b3fdb, "\x80\x48\x1f\x02", 4) &&
           !memcmp(image + 0x1b350a, "\xf6\x47\x1f\x04", 4) &&
           !memcmp(image + 0x1af27b, "\x44\x0f\xb6\x43\x1f\x0f\xb6\x43\x10", 9) &&
           !memcmp(image + 0x1af30c, "\x48\x89\x53\x10", 4) &&
           !memcmp(image + 0x382a6, "\x8b\x40\x34", 3) &&
           !memcmp(image + 0x38ab40, "\x48\x83\xec\x28\x48\x8b\x01\x48\x85\xc0\x74\x23\x48\x8b\x80\xb8\x00\x00\x00", 19);
}
