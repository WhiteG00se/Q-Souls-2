// Read the installed image as data only. Never invoke a game function.
#include "../runtime/RuntimeStartup.c"
#define CHECK(x) do { if (!(x)) { fprintf(stderr, "FAIL line %d: %s\n", __LINE__, #x); return 1; } } while (0)
void initializeControllerHelper(const wchar_t *root) { (void)root; }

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
    CHECK(argc == 3);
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
    CHECK(findImportInImage(image,"fmod_event64.dll","?update@EventSystem@FMOD@@QEAA?AW4FMOD_RESULT@@XZ"));
    CHECK(!scholarLayout(image, size, base+1));
    extern int testOverlay(const wchar_t *);
    CHECK(!testOverlay(argv[2]));
    CHECK(installPresentation(image));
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
    puts("PASS: Scholar layout and FMOD import, logo, version, class rows, title audio and state transitions.");
    return 0;
}
