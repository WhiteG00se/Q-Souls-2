// Read the installed image as data only. Never invoke a game function.
#include "../runtime/RuntimeStartup.c"
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
void initializeControllerHelper(const wchar_t *root) { (void)root; }

static unsigned forwarded;
static void testConfirm(BYTE *group, unsigned index) { if (group) forwarded=index+1; }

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
    }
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
    CHECK(!testQualityRow());
    CHECK(*factory==oldFactory && *device==oldDevice);
    CHECK(installPresentation(image));
    CHECK(!levelLayout(image));
    for (size_t i=0; i<ARRAYSIZE(levelCalls); ++i) {
        BYTE *site = image + levelCalls[i].site;
        int offset;
        memcpy(&offset, site+1, 4);
        BYTE *stub = site+5+offset;
        CHECK(!memcmp(stub,"\xff\x25\0\0\0\0",6));
        CHECK(!memcmp(stub+6,&levelCalls[i].handler,8));
    }
    CHECK(!testLevelCursor() && !testLevel());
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
    puts("PASS: Scholar layout, respec, FMOD import, logo, version, class rows, title audio, state transitions, FPS hooks, settings and camera.");
    return 0;
}
