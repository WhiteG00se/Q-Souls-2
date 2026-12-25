static int testAuraEffects(void)
{
    static const struct { EffectVisual visual; BOOL aura; } cases[] = {
        {{930,249,1,50,0,0}, TRUE},   // Chloranthy Ring
        {{931,220,1,10,1,30}, TRUE},  // Red Tearstone Ring
        {{937,7,1,0,0,0}, TRUE},      // Redeye Ring
        {{5258,249,1,9,0,0}, TRUE},   // Iron Flesh
        {{5182,5,1,0,0,0}, TRUE},     // Hush
        {{5316,20,1,0,0,0}, FALSE},   // Flame Weapon
        {{651,249,1,0,0,0}, FALSE},   // Ailment
        {{826,249,1,2,0,0}, FALSE},   // Lloyd's Talisman
        {{869,249,0,0,0,0}, FALSE},   // Ring of the Dead, one-shot
        {{5186,10,1,0,0,0}, FALSE}    // Cast Light
    };
    for (size_t i = 0; i < ARRAYSIZE(cases); ++i) CHECK(isAura(&cases[i].visual) == cases[i].aura);

    // Only the local player's own effects are hidden, and only while the setting is on.
    BYTE manager[0xd8] = {0}, player[1], other[1], controller[16] = {0};
    BYTE **global = (BYTE **)(scholarBase + 0x16148f0), *previous = *global;
    LONG setting = hideAuras;
    EffectVisual visual = cases[0].visual;
    BYTE action[0x50] = {0};
    *(BYTE **)(action + 0x38) = controller;
    *(EffectVisual **)(action + 0x48) = &visual;
    *(BYTE **)(controller + 8) = player;
    *global = NULL;
    hideAuras = 1;
    CHECK(!hiddenFor(controller));
    *global = manager;
    CHECK(!hiddenFor(controller)); // No character loaded.
    *(BYTE **)(manager + 0xd0) = player;
    CHECK(hiddenFor(controller) && !auraVisible(action));
    startBodyVisual(controller, 501010); // Must not reach the game.
    *(BYTE **)(controller + 8) = other;
    CHECK(!hiddenFor(controller));
    *(BYTE **)(controller + 8) = player;
    hideAuras = 0;
    CHECK(!hiddenFor(controller));
    hideAuras = setting;
    *global = previous;
    return 0;
}
