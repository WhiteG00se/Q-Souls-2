// Read the installed image as data only. Never invoke a game function.
#include "../runtime/RuntimeStartup.c"
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
void initializeControllerHelper(const wchar_t *root) { (void)root; }
#include "Test-EldenRing.h"
#include "Test-RiposteSpells.h"
#include "Test-SellDuplicates.h"
#include "Test-UpgradeEquipment.h"
#include "Test-OptimizeArmor.h"
#include "Test-LowerLevel.h"
#include "Test-AuraEffects.h"
#include "Test-BurnBossSouls.h"

static unsigned forwarded;
static void testConfirm(BYTE *group, unsigned index) { if (group) forwarded=index+1; }

static unsigned cancelled;
static void testCancel(void *group) { if (group) ++cancelled; }

static int testQualityRow(void)
{
    _Alignas(8) BYTE group[0x168]={0}, list[0x838]={0}, item[0x18]={0};
    *(BYTE **)(group+0xf8)=list;
    *(size_t *)(list+0x830)=3;
    ((BYTE **)(list+0x28))[2]=item;
    *(const wchar_t **)(item+0x10)=qualityLabel;
    confirmList=testConfirm;
    DWORD back[7]={0x200};
    group[0x158]=1;
    onListConfirm(group,2);
    CHECK(forwarded==3 && !qualityInput(group,0,back));
    group[0x158]=0;
    onListConfirm(group,1);
    CHECK(forwarded==2);
    onListConfirm(group,2);
    CHECK(forwarded==2 && qualityInput(group,0,back));
    CHECK(!qualityInput(group,0,back));
    // Confirm reaches an open panel as another list event, never as a button.
    cancelList=testCancel;
    *(const wchar_t **)(item+0x10)=sellText(scholarLanguage())->upgrade;
    onListConfirm(group,2);
    CHECK(qualityInput(group,0,(DWORD[7]){0}));
    onListCancel(group);
    CHECK(!cancelled && !qualityInput(group,0,back));
    *(const wchar_t **)(item+0x10)=sellText(scholarLanguage())->duplicates;
    onListConfirm(group,2);
    CHECK(qualityInput(group,0,(DWORD[7]){0}));
    onListConfirm(group,2);
    CHECK(!qualityInput(group,0,back) && forwarded==2);
    onListConfirm(group,2);
    onListCancel(group);
    CHECK(!cancelled && !qualityInput(group,0,back));
    onListCancel(group);
    CHECK(cancelled==1);
    *(const wchar_t **)(item+0x10)=torchLabel(scholarLanguage());
    onListConfirm(group,2);
    CHECK(forwarded==2 && cancelled==1);
    *(const wchar_t **)(item+0x10)=armorLabel(scholarLanguage());
    onListConfirm(group,2);
    CHECK(forwarded==2 && qualityInput(group,0,back));
    CHECK(!qualityInput(group,0,back));
    *(const wchar_t **)(item+0x10)=burnBossSoulsLabel(scholarLanguage());
    onListConfirm(group,2);
    CHECK(forwarded==2 && qualityInput(group,0,back));
    CHECK(!qualityInput(group,0,back));
    *(const wchar_t **)(item+0x10)=qualityLabel;
    onListConfirm(group,2);
    closeQuality(group);
    CHECK(!qualityInput(group,0,back));
    return 0;
}

static int testLevelScreen(BYTE *image, uintptr_t base)
{
    const wchar_t *languages[] = {L"Japanese", L"English", L"French", L"Germany",
        L"Italian", L"Spanish", L"Korean", L"Chinese", L"Russian", L"Polish",
        L"Portuguese", L"NeutralSpanish"};
    for (unsigned i=0; i<ARRAYSIZE(languages); ++i) {
        uintptr_t address = ((uintptr_t *)(image + 0x1588140))[i];
        CHECK(address >= base && address-base < 0x1588140);
        CHECK(!wcscmp((wchar_t *)(image + (address-base)), languages[i]));
        CHECK(*levelTitle(i));
        CHECK(*armorLabel(i));
        CHECK(*torchLabel(i));
        CHECK(*infuseLabel(i));
        CHECK(*burnBossSoulsLabel(i));
    }
    CHECK(!wcscmp(armorLabel(1), L"Optimize Armor"));
    CHECK(!wcscmp(armorLabel(3), L"Rüstung optimieren"));
    CHECK(!wcscmp(armorLabel(99), armorLabel(1)));
    CHECK(!wcscmp(infuseLabel(1), L"Infuse Weapon"));
    CHECK(!wcscmp(infuseLabel(3), L"Waffe durchwirken"));
    CHECK(!wcscmp(infuseLabel(99), infuseLabel(1)));
    CHECK(!wcscmp(torchLabel(1), L"Light Torch"));
    CHECK(!wcscmp(torchLabel(3), L"Fackel anzünden"));
    CHECK(!wcscmp(torchLabel(99), torchLabel(1)));
    CHECK(!wcscmp(levelTitle(1), L"Level Up & Respec"));
    CHECK(!wcscmp(levelTitle(3), L"Levelaufstieg & Neuverteilung"));
    CHECK(!wcscmp(levelTitle(99), levelTitle(1)));
    _Alignas(16) BYTE group[LevelGroupSize + LevelLayoutSize] = {0};
    CHECK(!ownsLevelLayout(group));
    *(BYTE **)(group + 0xc8) = group + LevelGroupSize;
    group[0x1e] = 1;
    for (int i=0; i<2; ++i) {
        CHECK(ownsLevelLayout(group));
        afterLevelConfirm(group);
        CHECK(group[0x1e] == 1);
    }
    // Verify the layout cleanup matches Scholar's bonfire teardown.
    int displacement;
    memcpy(&displacement, image + 0xd5b74, 4);
    CHECK(image[0xd5b73] == 0xe8 && 0xd5b78 + displacement == 0x20890);
    return 0;
}

static InfusionCost *mockInfusionCost(void *spec, InfusionCost *out, BYTE attr)
{
    (void)spec;
    *out = (InfusionCost){2000, 60530000 + attr, 1};
    return out;
}

static InfusionCost paidInfusionCost;
static void *mockInfusionPay(void *owner, void *action, const InfusionCost *cost)
{
    (void)owner;
    paidInfusionCost = *cost;
    return action;
}

static int testInfuse(void)
{
    InfusionCost cost = {99, 99, 99};
    CHECK(zeroInfusionSouls(mockInfusionCost, NULL, &cost, 2) == &cost);
    CHECK(cost.souls == 0 && cost.item == 60530002 && cost.count == 1);
    paidInfusionCost = (InfusionCost){2000, 60530002, 1};
    int marker = 0;
    CHECK(skipInfusionPayment(mockInfusionPay, NULL, &marker) == &marker);
    CHECK(paidInfusionCost.souls == 0 && paidInfusionCost.item == 0 && paidInfusionCost.count == 0);
    _Alignas(8) BYTE scene[0x310] = {0}, group[InfuseGroupSize + sizeof(InfuseLayoutPair)] = {0};
    int layoutToken = 0;
    *(void **)(scene + 0x300) = &layoutToken;
    InfuseLayoutPair *pair = initInfuseDialogLayout(group, scene);
    CHECK(pair == (InfuseLayoutPair *)(group + InfuseGroupSize));
    CHECK(pair->scene == &layoutToken && pair->index == 9 && pair->pad == 0);
    return 0;
}

static int testInstalledCalls(BYTE *image, const CallPatch *calls, size_t count)
{
    for (size_t i=0; i<count; ++i) {
        BYTE *site = image + calls[i].site;
        int offset;
        memcpy(&offset, site+1, 4);
        BYTE *stub = site+5+offset;
        CHECK(!memcmp(stub,"\xff\x25\0\0\0\0",6));
        CHECK(!memcmp(stub+6,&calls[i].handler,8));
    }
    return 0;
}

static int testLevelCursor(void)
{
    LevelRow rows[10] = {0}, *items[10];
    for (int i=0; i<10; ++i) {
        items[i] = &rows[i];
        rows[i].id = i;
        rows[i].state = RowIdle;
    }
    LevelMenu menu = {.rows=items, .count=10};
    DWORD idle[] = {0,0};
    rows[9].state = RowDisabled;
    menu.selected = -2;
    focusLevel(&menu,idle);
    CHECK(menu.selected == 0 && rows[0].state == RowFocused);
    for (int i=0; i<9; ++i) {
        DWORD down[] = {2,2};
        rows[(i+1)%9].state = RowFocused;
        focusLevel(&menu,down);
        CHECK(menu.selected == (i+1)%9 && !down[0] && !down[1]);
        CHECK(rows[i].state == RowIdle && rows[menu.selected].state == RowFocused);
    }
    focusLevel(&menu,(DWORD[]){0,1});
    CHECK(menu.selected == 0);
    focusLevel(&menu,(DWORD[]){1,0});
    CHECK(menu.selected == 8);
    rows[9].state = RowIdle;
    focusLevel(&menu,(DWORD[]){0,2});
    CHECK(menu.selected == 9);
    focusLevel(&menu,(DWORD[]){0,2});
    CHECK(menu.selected == 9);
    focusLevel(&menu,(DWORD[]){2,0});
    CHECK(menu.selected == 0);
    focusLevel(&menu,(DWORD[]){1,0});
    CHECK(menu.selected == 9);
    rows[9].state = RowDisabled;
    focusLevel(&menu,idle);
    CHECK(menu.selected == 0 && rows[0].state == RowFocused);
    rows[1].state = RowDisabled;
    focusLevel(&menu,(DWORD[]){0,2});
    CHECK(menu.selected == 2);
    menu.selected = 10;
    focusLevel(&menu,idle);
    CHECK(menu.selected == 0);
    DWORD down[] = {2,2};
    rows[3].id = 4;
    focusLevel(&menu,down);
    CHECK(menu.selected == 0 && down[1] == 2);
    items[3] = NULL;
    focusLevel(&menu,down);
    CHECK(menu.selected == 0 && down[1] == 2);
    return 0;
}

static int priceStyleId, blueNumber, normalNumber;

static void *resolvePrice(BYTE *row, void *layout, int id, int x, int y, BYTE child)
{
    if (layout != &priceStyleId || id != 0x11 || x || y) abort();
    if (child) *(int **)(row + 0x30) = priceStyleId == 0x99 ? &blueNumber : &normalNumber;
    else *(int **)(row + 0x40) = layout;
    return row;
}

static void setPriceStyle(BYTE *target, int style, BYTE flag, float delay)
{
    if (flag || delay) abort();
    **(int **)target = style;
}

static void writeNumber(void *target, int number) { **(int **)target = number; }

static int testLevel(void)
{
    LevelDraft d = {.level=3, .original=3, .target=3, .souls=100, .remaining=100, .price=100};
    for (unsigned i=0; i<9; ++i) {
        d.stats[i] = 6;
        CHECK(canLower(&d,i));
        d.stats[i] = 5;
        CHECK(!canLower(&d,i));
    }
    d.stats[0] = 7;
    CHECK(canLower(&d,0) && !canLower(&d,8) && !canLower(&d,9));
    d.delta[8] = 1;
    CHECK(canLower(&d,8)); // Undo a pending increase on a legacy character.
    d.delta[8] = 0;
    CHECK(!levelChanged(&d) && !validLevel(&d) && canBuy(&d));
    d.stats[0] -= 2;
    d.delta[0] = d.assigned = -2;
    d.available = 2;
    CHECK(previewPrice(&d) == -2 && d.price == 100);
    void *widget[6] = {&normalNumber, NULL, NULL, NULL, NULL, &priceStyleId};
    priceStyleId = 0x67;
    drawPrice((BYTE *)widget, previewPrice(&d), resolvePrice, setPriceStyle, writeNumber);
    CHECK(priceStyleId == 0x99 && blueNumber == 2 && normalNumber == 0);
    d.available = 1;
    drawPrice((BYTE *)widget, previewPrice(&d), resolvePrice, setPriceStyle, writeNumber);
    CHECK(blueNumber == 1 && normalNumber == 0);
    LevelDraft capped = {.available=1, .stats={99,99,99,99,99,99,99,99,98}};
    CHECK(priceRowStat(&capped,0) == 99 && priceRowStat(&capped,8) == 98);
    d.available = 2;
    d.vessel = 1;
    CHECK(previewPrice(&d) == 100 && previewOffset(&d) == 2);
    d.vessel = 0;
    CHECK(d.level + previewOffset(&d) == 3);
    d.level = 1;
    CHECK(d.level + previewOffset(&d) == 3);
    d.level = 3;
    CHECK(!canLower(&d,0) && !canBuy(&d) && !validLevel(&d));
    d.stats[8] += 2;
    d.delta[8] = 2;
    d.available = d.assigned = 0;
    CHECK(previewPrice(&d) == 100 && previewOffset(&d) == 0);
    priceStyleId = 0x98;
    drawPrice((BYTE *)widget, previewPrice(&d), resolvePrice, setPriceStyle, writeNumber);
    CHECK(priceStyleId == 0x98 && normalNumber == 100 && blueNumber == 1);
    CHECK(levelChanged(&d) && validLevel(&d) && canBuy(&d));
    --d.remaining;
    CHECK(!canBuy(&d) && !validLevel(&d));
    d.remaining = d.souls = 0;
    CHECK(!canBuy(&d) && validLevel(&d));
    --d.stats[0];
    CHECK(!validLevel(&d));
    ++d.stats[0];
    ++d.target;
    CHECK(!validLevel(&d));
    --d.target;
    ++d.delta[8];
    CHECK(!validLevel(&d));
    return 0;
}

static int testClasses(unsigned flags)
{
    BYTE file[2048] = {0}, expected[2048];
    unsigned ids[] = {10,20,30,50,70,80,90,100,110,500};
    file[10] = ARRAYSIZE(ids);
    file[0x2d] = (BYTE)flags;
    if (flags & 128) *(DWORD *)(file+16) = 1800;
    strcpy((char *)file + (flags & 128 ? 1800 : 12), "PLAYER_STATUS_PARAM");
    int width = flags & 4 ? 8 : 4;
    int header = flags & 7 ? 64 : 48;
    for (int i = 0; i < 10; ++i) {
        BYTE *entry = file + header + 3*width*i;
        *(DWORD *)entry = ids[i];
        if (width == 8) entry[4] = 0xff; // Padding after the 32-bit ID is unspecified.
        *(DWORD *)(entry + width) = 512 + 96*i;
        memset(file+512+96*i, i+1, 96);
    }
    memcpy(expected, file, sizeof(file));
    for (int i = 1; i <= 8; ++i) {
        WORD *row = (WORD *)(expected+512+96*i);
        row[2]=1; row[3]=6;
        for (int j=6; j<=13; ++j) row[j] = 6;
    }
    CHECK(!applyClasses(file, 710));
    CHECK(file[512+96+4] == 2);
    CHECK(applyClasses(file, sizeof(file)));
    CHECK(!memcmp(file, expected, sizeof(file)));
    file[header+3*width] = 21;
    CHECK(!applyClasses(file, sizeof(file)));
    return 0;
}

static float paramFloat(const BYTE *row, size_t offset) { float value; memcpy(&value, row+offset, 4); return value; }
#include "Test-ShopPrices.h"

static int testHealing(void)
{
    enum { rows = HealRows+2, start = 64+24*rows };
    static BYTE file[start + DamageRow*rows], before[sizeof(file)];
    unsigned ids[rows] = {32010000, ExcerptHeal}, count = 2; // The first row is a cast flash.
    static const unsigned groups[] = {3201,3202,3204,3205,3208};
    for (int i=0; i<5; ++i)
        for (int j=10; j<=14; ++j) ids[count++] = groups[i]*10000 + j;
    ids[count++] = 33200000; // Warmth
    CHECK(count == rows);
    file[10] = rows;
    file[0x2d] = 4;
    strcpy((char *)file+12, "DAMAGE_PARAM");
    for (int i=0; i<rows; ++i) {
        *(DWORD *)(file+64+24*i) = ids[i];
        *(DWORD *)(file+72+24*i) = start + DamageRow*i;
        BYTE *row = file + start + DamageRow*i;
        BOOL sunlight = ids[i]/10000 == 3205 || ids[i]/10000 == 3208;
        *(float *)(row+0x34) = sunlight ? 10 : 3;
        *(float *)(row+0x74) = sunlight ? 12 : 0;
        row[0x40] = ids[i] == ExcerptHeal ? 4 : 12;
    }
    memcpy(before, file, sizeof(file));
    *(DWORD *)(file+64+24) = 1; // A missing heal leaves everything untouched.
    CHECK(!applyHealing(file, sizeof(file)));
    CHECK(!memcmp(file+start, before+start, sizeof(file)-start));
    *(DWORD *)(file+64+24) = ExcerptHeal;
    CHECK(applyHealing(file, sizeof(file)));
    for (int i=0; i<rows; ++i) {
        BYTE *row = file + start + DamageRow*i, *old = before + start + DamageRow*i;
        float radius = healRadius(ids[i]);
        CHECK(radius == (!i || i == rows-1 ? 0 : i < 17 ? 40 : 60));
        if (radius) {
            CHECK(paramFloat(row,0x34) == radius && row[0x40] == 12);
            CHECK(paramFloat(row,0x74) == (radius == 60 ? 60 : 0));
            memcpy(old+0x34, row+0x34, 4);
            memcpy(old+0x74, row+0x74, 4);
            old[0x40] = 12;
        }
    }
    CHECK(!memcmp(file, before, sizeof(file)));
    return 0;
}

static int testBlocking(void)
{
    // Greatshield +10, boss dagger +5, bow, NPC weapon.
    static const unsigned ids[] = {11510, 1130, 4200, 900};
    enum { rows = ARRAYSIZE(ids), start = 64+24*rows };
    BYTE file[start + ReinforceRow*rows] = {0}, before[sizeof(file)];
    file[10] = rows;
    file[0x2d] = 4;
    strcpy((char *)file+12, "WEAPON_REINFORCE_PARAM");
    for (int i=0; i<rows; ++i) {
        *(DWORD *)(file+64+24*i) = ids[i];
        *(DWORD *)(file+72+24*i) = start + ReinforceRow*i;
        BYTE *row = file + start + ReinforceRow*i;
        for (int j=0; j<ReinforceRow; j+=4) *(float *)(row+j) = 7;
        *(float *)(row+0x50) = ids[i] == 4200 ? 0 : 100;
        *(int *)(row+0x48) = ids[i] == 1130 ? 5 : 10;
    }
    memcpy(before, file, sizeof(file));
    CHECK(!applyBlocking(file, sizeof(file)-1) && !memcmp(file, before, sizeof(file)));
    CHECK(applyBlocking(file, sizeof(file)));
    BYTE *shield = file + start, *dagger = shield + ReinforceRow;
    CHECK(paramFloat(shield,0x50) == 91 && paramFloat(dagger,0x50) == 85);
    CHECK(paramFloat(shield,0x74) == 80 && paramFloat(shield,0x88) == 84 && paramFloat(shield,0x9c) == 88);
    CHECK(paramFloat(dagger,0x74) == 60 && paramFloat(dagger,0x88) == 66 && paramFloat(dagger,0x9c) == 66);
    for (int i=0; i<2; ++i) { // Only physical block and stability may differ.
        BYTE *row = shield + ReinforceRow*i, *old = before + start + ReinforceRow*i;
        memcpy(old+0x50, row+0x50, 4);
        memcpy(old+0x74, row+0x74, 44);
    }
    CHECK(!memcmp(file, before, sizeof(file)));
    static const struct { unsigned id; int type; } known[] = {
        {2800,4}, {2896,4}, {2900,4}, {3000,3}, {3080,3}, {3200,4}, {3210,3}, {3220,4}, {3370,4},
        {3400,3}, {3600,1}, {3660,1}, {3800,1}, {3910,4}, {3930,1}, {4610,0}, {4630,3}
    };
    for (size_t i=0; i<ARRAYSIZE(known); ++i) CHECK(blockClass(known[i].id) == known[i].type);
    return 0;
}

static int testHollowingFloor(void)
{
    enum { start = 64 + 24 };
    BYTE file[start + 12] = {0}, expected[sizeof(file)];
    file[10] = 1;
    file[0x2d] = 4;
    strcpy((char *)file+12, "CRIMINAL_AND_DECEASED_PARAM");
    file[72] = start;
    const BYTE row[] = {1,1,1,10,100,1,5,5,50,5,50,0};
    memcpy(file+start, row, sizeof(row));
    CHECK(!applyHollowingFloor(file, sizeof(file)-1));
    CHECK(!memcmp(file+start, row, sizeof(row)));
    memcpy(expected, file, sizeof(file));
    expected[start+8] = expected[start+9] = 80;
    CHECK(applyHollowingFloor(file, sizeof(file)));
    CHECK(!memcmp(file, expected, sizeof(file)));
    return 0;
}

static int testBindingRing(const BYTE *image)
{
    const BYTE *site = image + HollowingPenaltySite;
    CHECK(site[0] == 0xe8 && !hollowingLayout(image));
    int displacement;
    memcpy(&displacement, site+1, 4);
    const BYTE *stub = site+5+displacement;
    float stats[0x430/sizeof(float)+1] = {0};
    const float multipliers[] = {1.0f, 0.5f, 0.75f};
    const float expected[] = {20.0f, 0.0f, 15.0f};
    for (size_t i = 0; i < ARRAYSIZE(multipliers); ++i) {
        stats[ARRAYSIZE(stats)-1] = multipliers[i];
        float loss = 20;
        // The leaf stub takes the native XMM0 penalty and RSI stats pointer.
        __asm__ volatile ("movss %0, %%xmm0; call *%1; movss %%xmm0, %0"
                          : "+m"(loss) : "r"(stub), "S"(stats) : "xmm0", "cc", "memory");
        CHECK(loss == expected[i]);
    }
    const BYTE *deathSite = image + HollowingDeathSite;
    CHECK(deathSite[0] == 0xe8 && deathSite[5] == 0x90 && deathSite[6] == 0x90);
    memcpy(&displacement, deathSite+1, 4);
    const BYTE *deathStub = deathSite+5+displacement;
    _Alignas(8) BYTE effects[0x4c0] = {0};
    const ULONGLONG blessingBit = 0x400000000000000ULL;
    const struct { float rate; ULONGLONG flags; BYTE skip; } cases[] = {
        {1.0f, 0, 0}, {0.5f, 0, 1}, {0.75f, 0, 0},
        {1.0f, blessingBit, 1}, {0.5f, blessingBit, 1}
    };
    for (size_t i = 0; i < ARRAYSIZE(cases); ++i) {
        memcpy(effects + 0x430, &cases[i].rate, sizeof(cases[i].rate));
        memcpy(effects + 0x4b8, &cases[i].flags, sizeof(cases[i].flags));
        BYTE skip = 2;
        ULONGLONG mask = blessingBit;
        __asm__ volatile ("call *%2; setne %0"
                          : "=q"(skip), "+a"(mask) : "r"(deathStub), "D"(effects) : "cc", "memory");
        CHECK(skip == cases[i].skip);
    }
    return 0;
}

static int testFallDamage(BYTE *image)
{
    // Both jumps must land on the same instruction: the tiered formula after the lethal check.
    BYTE *site = image + FallDamageSite, before[64];
    memcpy(before, site, sizeof(before));
    CHECK(fallDamageLayout(image) && site[8] == 0x72);
    BYTE *formula = site + 10 + site[9];
    CHECK(!memcmp(formula, "\xf3\x0f\x10\x87\xfc\x01\x00\x00", 8)); // Reads the 10 m tier.
    CHECK(capFallDamage(image) && !fallDamageLayout(image));
    CHECK(!memcmp(site, before + 3, 5)); // Maximum HP conversion is kept.
    CHECK(!memcmp(site + 5, "\xf3\x44\x0f\x5d\x8f\xf8\x01\x00\x00", 9)); // Height is capped at the 7 m tier.
    CHECK(site[14] == 0xeb && site + 16 + site[15] == formula);
    CHECK(!memcmp(site + 16, before + 16, sizeof(before) - 16));
    return 0;
}

static int testInfiniteRespawns(BYTE *image)
{
    BYTE before[ARRAYSIZE(respawnPatches)][32];
    CHECK(infiniteRespawnsLayout(image));
    for (size_t i = 0; i < ARRAYSIZE(respawnPatches); ++i) {
        const RespawnPatch *p = &respawnPatches[i];
        memcpy(before[i], image + p->site, p->length);
        BYTE *jump = image + p->site + p->jumpOffset;
        BYTE *target = jump + 2 + (signed char)jump[1];
        if (i == 0) CHECK(!memcmp(target, "\x48\x8b\xb4\x24\x80\x00\x00\x00", 8));
        else if (i < 3) CHECK(!memcmp(target, "\xb0\x01\x48\x83\xc4\x20\x5b\xc3", 8));
        else CHECK(!memcmp(target, "\x32\xc0\x48\x83\xc4\x20\x5b\xc3", 8));
    }
    CHECK(enableInfiniteRespawns(image) && !infiniteRespawnsLayout(image));
    for (size_t i = 0; i < ARRAYSIZE(respawnPatches); ++i) {
        const RespawnPatch *p = &respawnPatches[i];
        BYTE *site = image + p->site;
        CHECK(site[p->jumpOffset] == 0xeb);
        before[i][p->jumpOffset] = 0xeb;
        CHECK(!memcmp(site, before[i], p->length));
    }
    return 0;
}

static void dummy(void *state) { (void)state; }
static int releases, volumePercent;
static BOOL nativeMuted;
static BOOL ready;
static float level = 1;
static int category(void *events, const char *name, void **out)
{
    *out = events;
    return !ready || strcmp(name,"music");
}
static int volume(void *bus, float *value) { (void)bus; *value=level; return 0; }
static int updated(void *events) { return events ? 0 : 7; }
static int stopped(void *handle) { if (handle) ++releases; return 0; }
static int identity(void *input, void **output) { *output = input; return 0; }
static int mutedNow(void *channel, BOOL *value) { (void)channel; *value=nativeMuted; return 0; }
static int mute(void *channel, BOOL value) { (void)channel; nativeMuted=value; return 0; }
static int create(void *system, const void *bytes, unsigned mode, void *info, void **sound)
{
    (void)system;
    *sound=themeBytes;
    return bytes!=themeBytes || mode!=0x80a || ((DWORD *)info)[1]!=themeLength;
}
static int play(void *system, int index, void *sound, BOOL paused, void **channel)
{
    (void)system;
    *channel=sound;
    return index!=-1 || !paused;
}
static int gain(void *channel, float volume) { (void)channel; volumePercent=(int)(volume*100); return 0; }
static int pauseTheme(void *channel, BOOL paused) { (void)channel; return paused; }

static int wearCount;
static void recordWear(void *owner,int type,float amount)
{
    if (!owner && type==2 && amount==3.f) ++wearCount;
}
static void recordSingleWear(void *owner,int type,int slot,float amount)
{
    if (slot==1) recordWear(owner,type,amount);
}

int wmain(int argc, wchar_t **argv)
{
    CHECK(argc == 4);
    HANDLE exe = CreateFileW(argv[1], GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    CHECK(exe != INVALID_HANDLE_VALUE);
    HANDLE map = CreateFileMappingW(exe, NULL, PAGE_READONLY | SEC_IMAGE_NO_EXECUTE, 0, 0, NULL);
    CHECK(map);
    BYTE *view = MapViewOfFile(map, FILE_MAP_READ, 0, 0, 0);
    CHECK(view);
    IMAGE_NT_HEADERS64 *nt = (void *)(view + ((IMAGE_DOS_HEADER *)view)->e_lfanew);
    size_t size = nt->OptionalHeader.SizeOfImage;
    uintptr_t base = nt->OptionalHeader.ImageBase;
    BYTE *image = VirtualAlloc(NULL, size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    CHECK(image);
    memcpy(image, view, nt->OptionalHeader.SizeOfHeaders);
    IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(nt);
    for (WORD i=0; i<nt->FileHeader.NumberOfSections; ++i,++section)
        memcpy(image+section->VirtualAddress, view+section->VirtualAddress, section->Misc.VirtualSize);
    UnmapViewOfFile(view); CloseHandle(map); CloseHandle(exe);
    image[0x508e97] ^= 1; // another mod's prompt hook
    CHECK(!scholarLayout(image, size, base));
    image[0x508e97] ^= 1;
    CHECK(scholarLayout(image, size, base));
    CHECK(!testLevelScreen(image, base));
    CHECK(findImportInImage(image,"fmod_event64.dll","?update@EventSystem@FMOD@@QEAA?AW4FMOD_RESULT@@XZ"));
    CHECK(!scholarLayout(image, size, base+1));
    extern int testOverlay(const wchar_t *, BYTE *, const wchar_t *);
    void **factory=findImportInImage(image,"dxgi.dll","CreateDXGIFactory");
    void **device=findImportInImage(image,"d3d11.dll","D3D11CreateDevice");
    CHECK(factory && device);
    void *oldFactory=*factory, *oldDevice=*device;
    int failure=testOverlay(argv[2],image,argv[3]);
    if (failure) fprintf(stderr,"Overlay test failed at line %d\n",failure);
    CHECK(!failure);
    scholarBase = image;
    CHECK(!testQualityRow());
    CHECK(*factory==oldFactory && *device==oldDevice);
    CHECK(!testFallDamage(image));
    CHECK(!testInfiniteRespawns(image));
    CHECK(findImportInImage(image,"xinput1_3.dll",MAKEINTRESOURCEA(2)));
    singleWear=recordSingleWear;
    groupWear=recordWear;
    for (int enabled=0;enabled<=1;++enabled) {
        InterlockedExchange(&durabilityRework,enabled);
        onSingleWear(NULL,2,1,3.f);
        onGroupWear(NULL,2,3.f);
        CHECK(wearCount==2);
    }
    CHECK(hitCost(3250000)*20==500 && !hitCost(3251000) && !hitCost(123));
    CHECK(acidFloor(5,-2)==1 && acidFloor(2,1.5f)==1.5f && acidFloor(0,0)==0);
    CHECK(acidFloor(0.5f,0)==0.5f && acidFloor(0,12)==12);
    CHECK(installPresentation(image));
    CHECK(!matchCalls(image,durabilityCalls,ARRAYSIZE(durabilityCalls)));
    CHECK(!testBindingRing(image));
    CHECK(!levelLayout(image) && !bonfireTorchLayout(image, base) && !eldenRingLayout(image) && !riposteLayout(image));
    CHECK(!testInstalledCalls(image, levelCalls, ARRAYSIZE(levelCalls)));
    CHECK(!testInstalledCalls(image, torchCalls, ARRAYSIZE(torchCalls)));
    CHECK(!testInstalledCalls(image, auraCalls, ARRAYSIZE(auraCalls)) && !testAuraEffects());
    CHECK(!testInstalledCalls(image, ammoCalls, ARRAYSIZE(ammoCalls)));
    CHECK(!testInstalledCalls(image, infuseCalls, ARRAYSIZE(infuseCalls)) && !testInfuse());
    {
        static BYTE bag[0x25a00];
        BYTE slot[0x28] = {0};
        *(unsigned short *)(slot + 0x1c) = 42;
        *(unsigned short *)(bag + 0x259e8) = 0xffff;
        LONG previous = keepAmmo;
        keepAmmo = 1;
        onConsumeArrow(bag, NULL, slot, 1, 9); // Must not reach game code, and must restore pending slot.
        CHECK(*(unsigned short *)(bag + 0x259e8) == 42);
        keepAmmo = previous;
    }
    CHECK(!testInstalledCalls(image, eldenRingCalls, ARRAYSIZE(eldenRingCalls)));
    CHECK(!testInstalledCalls(image, riposteCalls, ARRAYSIZE(riposteCalls)) && !testRiposteSpells() && !testSellDuplicates() && !testUpgradeEquipment() && !testOptimizeArmorEndToEnd() && !testBurnBossSouls());
    CHECK(!testEldenRingPad() && !testEldenRing(image));
    {
        CHECK(parseArmorTenths(L"0.5", 99) == 5 && parseArmorTenths(L"3.1", 99) == 31 && parseArmorTenths(L"bad", 7) == 7);
        _Alignas(16) BYTE info[0xb0] = {0};
        *(float *)(info + 0x00) = 100.0f; // phys
        *(float *)(info + 0x18) = 50.0f;  // fire (+0x18)
        *(float *)(info + 0x14) = 20.0f;  // lightning (+0x14)
        *(float *)(info + 0x34) = 10.0f;  // poise (+0x34)
        LONG tenths[ArmorStatCount] = {0, 0, 0, 0, 12, 8, 0, 20, 10};
        *(float *)(info + 0x20) = 10.0f; *(float *)(info + 0x24) = 20.0f; // poison, bleed
        *(float *)(info + 0x2c) = 30.0f; *(float *)(info + 0x30) = 60.0f; // petrify, curse
        // 100 + 50*1.2 + 20*0.8 + 10*2.0 + average status 30*1.0 = 226.
        CHECK(fabs(ds2ArmorScore(info, tenths) - 226.0) < 1e-4);
        ArmorCandidate h[] = {{5.0f, 30.0, 1}, {10.0f, 55.0, 2}};
        ArmorCandidate b[] = {{10.0f, 60.0, 3}, {15.0f, 80.0, 4}};
        ArmorCandidate a[] = {{4.0f, 20.0, 5}, {8.0f, 45.0, 6}};
        ArmorCandidate l[] = {{6.0f, 25.0, 7}, {12.0f, 50.0, 8}};
        const ArmorCandidate *slots[4] = {h, b, a, l};
        int counts[4] = {2, 2, 2, 2}, chosen[4];
        CHECK(solveArmorSlots(slots, counts, 40.0f, 100.0f, 70, chosen));
        CHECK(chosen[0] == 2 && chosen[1] == 3 && chosen[2] == 6 && chosen[3] == -1);
        l[0].score = 30.0;
        CHECK(solveArmorSlots(slots, counts, 40.0f, 100.0f, 70, chosen));
        CHECK(chosen[0] == 1 && chosen[1] == 3 && chosen[2] == 6 && chosen[3] == 7);
        l[0].score = 25.0;
        int partial[4] = {2, 0, 2, 2};
        CHECK(solveArmorSlots(slots, partial, 50.0f, 100.0f, 70, chosen) && chosen[1] == -1);
        CHECK(!solveArmorSlots(slots, counts, 71.0f, 100.0f, 70, chosen));
        // A load-raising piece makes room for a piece that is too heavy on its own, but never beyond the target.
        ArmorCandidate mask = {4.0f, 10.0, 1}, heavy = {6.0f, 50.0, 2};
        addArmorBonus(&mask, 10.0, 50, 0.0); // 4 weight - 50% of 10 = -1
        const ArmorCandidate *loadSlots[4] = {&mask, NULL, &heavy, NULL};
        int loadCounts[4] = {1, 0, 1, 0};
        CHECK(solveArmorSlots(loadSlots, loadCounts, 44.9f, 100.0f, 50, chosen) && chosen[0] == 1 && chosen[2] == 2);
        CHECK(solveArmorSlots(loadSlots, loadCounts, 45.0f, 100.0f, 50, chosen) && chosen[0] == 1 && chosen[2] == -1);
        CHECK(solveArmorSlots(loadSlots, loadCounts, 50.5f, 100.0f, 50, chosen) && chosen[0] == 1 && chosen[2] == -1);
        // Item, strength/dexterity/intelligence/faith, then the expected weight (from 5) and score (from 1000) at 100 load and 50%.
        static const struct { int id, attributes[4]; float weight; double score; } effects[] = {
            {26260100, {6, 6, 6, 6}, 3.5f, 1000}, // Penal Mask
            {23070100, {6, 6, 6, 6}, 4.7f, 1200}, // Vengarl's Helm
            {25130100, {40, 40, 6, 6}, 5.0f, 1000}, // King's Crown without and with intelligence
            {25130100, {6, 6, 40, 6}, 5.0f, 1300},
            {21501100, {6, 6, 6, 30}, 5.0f, 1100}, // Black Witch Hat
            {21690103, {6, 6, 6, 6}, 5.0f, 1500}, // Flower Skirt
            {21650100, {6, 6, 6, 6}, 6.1f, 800}, // Crown of the Sunken King: also lowers vigor and vitality
            {22480101, {6, 6, 40, 6}, 5.0f, 1100}, // Peasant Attire: also lowers intelligence
            {21502100, {6, 6, 6, 6}, 5.0f, -600}, // Black Witch Domino Mask
            {22510100, {40, 40, 40, 40}, 5.0f, 1000} // Ironclad Helm: no bonus
        };
        for (size_t i = 0; i < ARRAYSIZE(effects); ++i) {
            ArmorCandidate c = {5.0f, 1000.0, 0};
            addDs2ArmorEffects(&c, effects[i].id, 100.0f, 50, effects[i].attributes);
            CHECK(fabs(c.weight - effects[i].weight) < 1e-3 && fabs(c.score - effects[i].score) < 1e-3);
        }
    }
    CHECK(!testLevelCursor() && !testLevel() && !testLowerLevel());
    CHECK(!memcmp(image+0xf3a7d, "\x48\x8d\x15\x84\x93\xfc\x00", 7));
    CHECK(image[0xf3124d]==0xff && image[0xf3124e]==0x15);
    DWORD disp;
    memcpy(&disp,image+0xf3124f,4);
    CHECK(*(void **)(image+0xf31253+disp) == (void *)presentTitle);
    CHECK(!scholarLayout(image, size, base));
    VirtualFree(image, 0, MEM_RELEASE);
    DWORD state[10] = {0};
    skipLogo(state);
    CHECK(state[8] == 4 && !state[9]);
    CHECK(!testClasses(0) && !testClasses(3) && !testClasses(0x84));
    CHECK(!testHealing() && !testBlocking() && !testHollowingFloor() && !testShopPrices() && !testSellPrices());
    CHECK(readTheme(argv[2]));
    enterMain = enterGame = enterPrologue = leaveTitle = dummy;
    enterTopMenu = leaveTopMenu = dummy;
    onMain(NULL); CHECK(titleActive && !topMenuVisible);
    onTopMenu(NULL); CHECK(topMenuVisible);
    offTopMenu(NULL); CHECK(titleActive && !topMenuVisible); // Continue / Data List
    onTopMenu(NULL); CHECK(topMenuVisible); // Back
    offTopMenu(NULL); onGame(NULL); CHECK(!titleActive && !topMenuVisible);
    onMain(NULL); onTopMenu(NULL); onPrologue(NULL); CHECK(!titleActive && !topMenuVisible);
    onMain(NULL); onTopMenu(NULL); onLeave(NULL); CHECK(!titleActive && !topMenuVisible);
    getSystem = identity; getCategory = category; getVolume = volume;
    getMute = mutedNow; setMute = mute;
    createSound = create; playSound = play; setVolume = gain; setPaused = pauseTheme;
    stopChannel = releaseSound = stopped;
    eventUpdate = updated;
    onMain(NULL);
    CHECK(!updateTitleMusic(state) && !themeChannel);
    ready = TRUE;
    CHECK(!updateTitleMusic(state) && nativeMuted && volumePercent==10 && themeChannel);
    level=0;
    CHECK(!updateTitleMusic(state) && volumePercent==0);
    onGame(NULL);
    CHECK(updateTitleMusic(NULL) == 7 && !themeSound && !themeChannel);
    CHECK(!nativeMuted && releases==2);
    nativeMuted = TRUE; level=1;
    onMain(NULL); CHECK(!updateTitleMusic(state) && volumePercent==0);
    onLeave(NULL); CHECK(!updateTitleMusic(state) && nativeMuted);
    puts("PASS: Scholar layout, respec, FMOD import, logo, version, class rows, healing, blocking, fall damage, infinite respawns, hollowing HP, riposte spells, aura effects, selling, Elden Ring inputs, title audio, state transitions, FPS hooks, settings and camera.");
    return 0;
}
