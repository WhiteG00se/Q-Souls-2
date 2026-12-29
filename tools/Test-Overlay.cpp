// Off-screen software rendering, no game process.
#include "../runtime/BurnBossSouls.h"
static int sales, upgrades;
extern "C" void countSale(void) { ++sales; }
extern "C" void countUpgrade(void) { ++upgrades; }
#define sellDuplicates countSale
#define upgradeEquipment countUpgrade
static int testPlayerLevel=120, lowerings, page, refund=5000;
static BOOL resetBtn=FALSE;
extern "C" int testLevel(void) { return testPlayerLevel; }
extern "C" int testLower(int cap, int apply)
{
    if (apply && refund>=0) { testPlayerLevel=cap; ++lowerings; }
    return refund;
}
extern "C" int testPage(void) { return page; }
extern "C" BOOL testReset(void) { return resetBtn; }
static int mockSoulCounts[2] = {2, 1};
static int mockBurnCalls = 0;
static const BossSoulRecipe mockSoulRecipes[2] = {
    {64020000, 6000, L"Dragonrider Soul", 4, {
        {3290000, L"Dragonrider's Halberd"},
        {4240000, L"Dragonrider Bow"},
        {5330000, L"Dragonrider Twinblade"},
        {11560000, L"Dragonrider Greatshield"}}},
    {64200000, 15000, L"Soul of Velstadt", 2, {
        {32230000, L"Sacred Oath"},
        {2750000, L"Sacred Chime Hammer"}}}
};
extern "C" int testListHeldBossSouls(int *indices, int *counts, int capacity)
{
    int found = 0;
    for (int i = 0; i < 2 && found < capacity; ++i) {
        if (mockSoulCounts[i] <= 0) continue;
        indices[found] = i;
        counts[found] = mockSoulCounts[i];
        ++found;
    }
    return found;
}
extern "C" const BossSoulRecipe *testBossSoulRecipe(int index)
{
    return index >= 0 && index < 2 ? &mockSoulRecipes[index] : nullptr;
}
extern "C" BOOL testBurnBossSoul(int index)
{
    if (index < 0 || index >= 2 || mockSoulCounts[index] <= 0) return FALSE;
    --mockSoulCounts[index];
    ++mockBurnCalls;
    return TRUE;
}
#define playerLevel testLevel
#define lowerLevel testLower
#define pageDirection testPage
#define resetPressed testReset
#define listHeldBossSouls testListHeldBossSouls
#define bossSoulRecipe testBossSoulRecipe
#define burnBossSoul testBurnBossSoul
#include "../runtime/TitleOverlay.cpp"
#define REQUIRE(x) do { if (!(x)) return __LINE__; } while (0)

extern "C" int testOverlay(const wchar_t *root, BYTE *image, const wchar_t *temporary)
{
    static volatile LONG active = 1;
    REQUIRE(!initializeTitleOverlay(root, &active));
    REQUIRE(strstr(label, "Q SOULS 2   v") == label);
    HWND window = CreateWindowW(L"STATIC",L"",WS_POPUP,-32000,-32000,16,16,nullptr,nullptr,nullptr,nullptr);
    REQUIRE(window);
    DXGI_SWAP_CHAIN_DESC desc = {};
    desc.BufferDesc.Width = 2000; desc.BufferDesc.Height = 852;
    desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 1; desc.OutputWindow = window; desc.Windowed = TRUE;
    Com<IDXGISwapChain> chain;
    Com<ID3D11Device> device;
    Com<ID3D11DeviceContext> context;
    REQUIRE(SUCCEEDED(D3D11CreateDeviceAndSwapChain(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,
        D3D11_SDK_VERSION,&desc,&chain.p,&device.p,nullptr,&context.p)));
    Com<ID3D11Texture2D> buffer, copy;
    REQUIRE(SUCCEEDED(chain->GetBuffer(0,__uuidof(ID3D11Texture2D),(void **)&buffer.p)));
    Com<ID3D11RenderTargetView> target;
    REQUIRE(SUCCEEDED(device->CreateRenderTargetView(buffer.p,nullptr,&target.p)));
    float black[4] = {};
    context->ClearRenderTargetView(target.p,black);
    REQUIRE(renderer.draw(chain.p)==S_OK);
    D3D11_TEXTURE2D_DESC t;
    buffer->GetDesc(&t);
    t.Usage=D3D11_USAGE_STAGING; t.BindFlags=0; t.CPUAccessFlags=D3D11_CPU_ACCESS_READ; t.MiscFlags=0;
    REQUIRE(SUCCEEDED(device->CreateTexture2D(&t,nullptr,&copy.p)));
    context->CopyResource(copy.p,buffer.p);
    D3D11_MAPPED_SUBRESOURCE map;
    REQUIRE(SUCCEEDED(context->Map(copy.p,0,D3D11_MAP_READ,0,&map)));
    unsigned gold=0;
    for (UINT y=0;y<t.Height;++y) for (UINT x=0;x<t.Width;++x) {
        BYTE *pixel=(BYTE *)map.pData+y*map.RowPitch+x*4;
        if (!pixel[0]) continue;
        REQUIRE(y>112 && y<180 && x>1400 && x<1810);
        if (pixel[0]>200 && pixel[1]>140 && pixel[2]<110) ++gold;
    }
    context->Unmap(copy.p,0);
    REQUIRE(gold>100);
    scholarImage=(HMODULE)image;
    wchar_t folder[MAX_PATH];
    swprintf(folder,MAX_PATH,L"%ls\\.local",temporary);
    CreateDirectoryW(folder,nullptr);
    void *present=(*reinterpret_cast<void ***>(chain.p))[8];
    wchar_t ini[MAX_PATH];
    swprintf(ini,MAX_PATH,L"%ls\\quality.ini",folder);
    WritePrivateProfileStringW(L"Quality",L"Durability Rework",nullptr,ini);
    WritePrivateProfileStringW(L"Quality",L"Hide Aura Effects",nullptr,ini);
    WritePrivateProfileStringW(L"Quality",L"Arrows & Bolts aren't consumed",nullptr,ini);
    WritePrivateProfileStringW(L"Quality",L"Elden Ring Inputs+",nullptr,ini);
    WritePrivateProfileStringW(L"Quality",L"Level Cap",nullptr,ini);
    REQUIRE(!initializeQuality(temporary,image));
    REQUIRE(!durabilityRework && hideAuras==1 && keepAmmo==1 && !eldenRingInputs);
    REQUIRE(image[0x49cafb]==0xe9 && image[0x49b17f]==0xe9 && image[0x66c23]==0xe9);
    // Replace native calls: the test never executes game code.
    static BYTE game[0xb0], data[0xc8], status[0x70], events[0x28], eventFlags[1];
    static bool hosted, ngPlus, ngPlus2;
    gameManager=new BYTE *(nullptr);
    effectiveCycle=[]() { return hosted ? 5 : *cycleCounter(); };
    setEventFlag=[](void *, unsigned id, BYTE value) -> BYTE {
        (id==100100 ? ngPlus : ngPlus2)=value;
        return id==100100 || id==100110;
    };
    REQUIRE(!readCycle(cycleCounter()));
    *gameManager=game;
    *(BYTE **)(game+0xa8)=data; *(BYTE **)(data+0xc0)=status;
    *(BYTE **)(game+0x70)=events; *(BYTE **)(events+0x20)=eventFlags;
    int &cycle=*(int *)(status+0x68);
    cycle=1;
    openQuality(image);
    REQUIRE(shownCycle==1);
    auto input=[&](DWORD press,DWORD repeat) {
        DWORD words[7]={press,repeat};
        return qualityInput(image,0,words);
    };
    const float backdrop[4]={0.2f,0.4f,0.6f,1.f};
    context->ClearRenderTargetView(target.p,backdrop);
    REQUIRE(renderer.draw(chain.p,true)==S_OK);
    context->CopyResource(copy.p,buffer.p);
    REQUIRE(SUCCEEDED(context->Map(copy.p,0,D3D11_MAP_READ,0,&map)));
    unsigned selected=0, plain=0, preserved=0;
    for (UINT y=0;y<t.Height;++y) for (UINT x=0;x<t.Width;++x) {
        BYTE *pixel=(BYTE *)map.pData+y*map.RowPitch+x*4;
        if (x<500 || x>1500) {
            REQUIRE(pixel[0]>40 && pixel[1]>90 && pixel[2]>140);
            ++preserved;
        }
        if (pixel[0]>140 && pixel[1]>100 && pixel[2]<90) ++selected;
        if (pixel[0]>180 && pixel[1]>180 && pixel[2]>180) ++plain;
    }
    BYTE *corner=(BYTE *)map.pData+((t.Height-renderer.textHeight)/2+4)*map.RowPitch+((t.Width-renderer.textWidth)/2+4)*4;
    REQUIRE(corner[2]>0 && corner[2]<30);
    context->Unmap(copy.p,0);
    REQUIRE(preserved>100000 && selected>100 && plain>100);
    DWORD other[7]={0x200};
    REQUIRE(!qualityInput(image+1,0,other) && qualityOwner==image);
    REQUIRE(qualityInput(image,1,other) && qualityOwner==image);
    for (int i=0;i<optionCount;++i) {
        Option &choice=options[i];
        choice.select(-1);
        REQUIRE(choice.index==choice.initial);
        for (int j=0;j<25;++j) REQUIRE(input(0,4));
        REQUIRE(choice.index==0);
        if (i==durabilityRow) REQUIRE(!durabilityRework);
        if (i==auraRow) REQUIRE(!hideAuras);
        if (i==ammoRow) REQUIRE(!keepAmmo);
        if (i==eldenRow) REQUIRE(!eldenRingInputs);
        for (int j=0;j<25;++j) REQUIRE(input(0,8));
        REQUIRE(choice.index==choice.count-1 && !saveError);
        if (choice.values==switches) REQUIRE(renderer.draw(chain.p,true)==S_OK);
        REQUIRE((int)GetPrivateProfileIntW(L"Quality",choice.key,0,qualityPath)==choice.value());
        REQUIRE(input(0,2));
    }
    REQUIRE(durabilityRework==1 && hideAuras==1 && keepAmmo==1 && eldenRingInputs==1);
    // The level cap only takes effect once confirmed.
    auto turnPage=[&](int direction) { page=0; input(0,0); page=direction; return input(0,0) && input(0,0); };
    auto savedCap=[&]() { return (int)GetPrivateProfileIntW(L"Quality",L"Level Cap",-1,qualityPath); };
    REQUIRE(row==capRow && levelCap==100 && editedCap==100);
    REQUIRE(input(0,8) && turnPage(1) && editedCap==205 && levelCap==100 && savedCap()==-1);
    REQUIRE(renderer.draw(chain.p,true)==S_OK);
    REQUIRE(input(0,1) && input(0,2) && row==capRow && editedCap==100);
    REQUIRE(turnPage(1) && confirmQuality(image) && !confirming && levelCap==200 && savedCap()==200);
    REQUIRE(turnPage(-1) && confirmQuality(image) && confirming==&lowerText && row==AnswerNo && levelCap==200);
    REQUIRE(wcsstr(lowerQuestion,L"from 120 to 100") && offeredSouls==5000 && renderer.draw(chain.p,true)==S_OK);
    REQUIRE(confirmQuality(image) && !confirming && qualityOwner && row==capRow && editedCap==100 && levelCap==200);
    REQUIRE(confirmQuality(image) && confirming && input(0,2) && cancelQuality(image) && input(0x200,0));
    REQUIRE(!confirming && qualityOwner && !lowerings && levelCap==200);
    REQUIRE(confirmQuality(image) && input(0,2));
    refund=-1;
    REQUIRE(confirmQuality(image) && !confirming && saveError && !lowerings && levelCap==200 && savedCap()==200);
    refund=5000;
    REQUIRE(confirmQuality(image) && input(0,2) && confirmQuality(image) && qualityOwner && !confirming && !saveError);
    REQUIRE(lowerings==1 && testPlayerLevel==100 && levelCap==100 && savedCap()==100 && !sales);
    for (int i=0;i<8;++i) REQUIRE(turnPage(1));
    REQUIRE(!editedCap && confirmQuality(image) && !levelCap && savedCap()==0 && renderer.draw(chain.p,true)==S_OK);
    REQUIRE(input(0,4) && editedCap==835);
    promptClosed=0; page=0;
    REQUIRE(input(0,2) && editedCap==0);
    REQUIRE(row==cycleRow && input(0,4) && cycle==1 && !ngPlus);
    REQUIRE(input(0,8) && cycle==2 && ngPlus && !ngPlus2);
    REQUIRE(input(0,8) && cycle==3 && ngPlus && ngPlus2);
    for (int i=0;i<10;++i) REQUIRE(input(0,8));
    REQUIRE(cycle==lastCycle);
    hosted=true;
    REQUIRE(input(0,4) && cycle==lastCycle && shownCycle==5);
    cycle=5;
    REQUIRE(input(0,4) && shownCycle==5); // Still the host's, even from an equal cycle.
    hosted=false;
    for (int i=0;i<10;++i) REQUIRE(input(0,4));
    REQUIRE(cycle==1 && !ngPlus && !ngPlus2);
    REQUIRE(renderer.draw(chain.p,true)==S_OK && input(0,2));
    REQUIRE(row==0 && cameraFov>1.186f && cameraFov<1.187f && cameraScale==3.f && damageScale==4.5f);
    // Verify enemy damage numbers scale from 720p and stay anchored at their bottom edge.
    static float capturedMat[16];
    static BYTE capturedFlag = 99;
    static auto mockSetMat = [](BYTE *, const float *m, BYTE flag) {
        memcpy(capturedMat, m, sizeof(capturedMat)); capturedFlag = flag;
    };
    static void *nodeVt[0x130 / 8] = {};
    nodeVt[0x120 / 8] = (void *)+mockSetMat;
    static BYTE mockData[0x20] = {};
    *(int16_t *)(mockData + 0x0a) = 0;
    *(int16_t *)(mockData + 0x0c) = 24;
    static BYTE mockTf[0x40] = {};
    *(void **)mockTf = textFieldVtable;
    *(BYTE **)(mockTf + 0x38) = mockData;
    static BYTE mockNode[0x40] = {};
    *(void **)mockNode = nodeVt;
    *(BYTE **)(mockNode + 0x38) = mockTf;
    auto runMat = [&](int res, float py) {
        options[3].select(res); applySettings();
        float m[16] = {1,0,0,0, 0,1,0,0, 0,0,1,0, 500.f,py,0,1};
        applyEnemyDamageMatrix(mockNode, m);
    };
    runMat(720, 300.f);
    REQUIRE(capturedFlag==0 && capturedMat[0]==1.f && capturedMat[5]==1.f && capturedMat[13]==300.f);
    runMat(1440, 300.f);
    // Bottom edge: 2.0 * 24 + (300 - 24) = 324 == 1.0 * 24 + 300.
    REQUIRE(capturedMat[0]==2.f && capturedMat[5]==2.f && capturedMat[13]==276.f && capturedMat[12]==500.f);
    runMat(2160, 300.f);
    // Bottom edge: 3.0 * 24 + (300 - 48) = 324.
    REQUIRE(capturedMat[0]==3.f && capturedMat[5]==3.f && capturedMat[13]==252.f);
    REQUIRE(input(0x200,0) && !qualityOwner);
    REQUIRE(!input(0,0));
    // The sell question starts at No. Only a confirmed Yes sells.
    for (unsigned language=0;language<12;++language) {
        openConfirm(image,sellText(language),999999999);
        REQUIRE(renderer.draw(chain.p,true)==S_OK);
        HDC dc=CreateCompatibleDC(nullptr);
        HFONT font=CreateFontW(-26,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_ROMAN,L"Times New Roman");
        HGDIOBJ previous=SelectObject(dc,font);
        RECT box={0,0,26*23,0};
        DrawTextW(dc,confirming->question,-1,&box,DT_CALCRECT|DT_NOPREFIX|DT_WORDBREAK);
        SelectObject(dc,previous); DeleteObject(font); DeleteDC(dc);
        REQUIRE(box.right<=26*23 && box.bottom<=26*8);
    }
    sales=0;
    REQUIRE(!confirmQuality(image+1) && confirmQuality(image) && !qualityOwner && !sales);
    openConfirm(image,sellText(1),5);
    REQUIRE(input(0,8) && input(0,1) && cancelQuality(image) && !qualityOwner && !sales);
    REQUIRE(!cancelQuality(image) && !confirmQuality(image));
    openConfirm(image,sellText(1),5);
    REQUIRE(input(0,2) && confirmQuality(image) && !qualityOwner && sales==1);
    // The upgrade question starts at No across all 12 languages; only confirmed Yes upgrades.
    for (unsigned language=0;language<12;++language) {
        openUpgradeConfirm(image,sellText(language),42);
        REQUIRE(renderer.draw(chain.p,true)==S_OK);
        HDC dc=CreateCompatibleDC(nullptr);
        HFONT font=CreateFontW(-26,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_ROMAN,L"Times New Roman");
        HGDIOBJ previous=SelectObject(dc,font);
        RECT box={0,0,26*23,0};
        DrawTextW(dc,confirming->upgradeQuestion,-1,&box,DT_CALCRECT|DT_NOPREFIX|DT_WORDBREAK);
        SelectObject(dc,previous); DeleteObject(font); DeleteDC(dc);
        REQUIRE(box.right<=26*23 && box.bottom<=26*8);
    }
    upgrades=0;
    REQUIRE(confirmQuality(image) && !qualityOwner && !upgrades);
    openUpgradeConfirm(image,sellText(1),7);
    REQUIRE(input(0,2) && confirmQuality(image) && !qualityOwner && upgrades==1 && sales==1);
    openQuality(image);
    REQUIRE(!confirming && confirmQuality(image) && qualityOwner && sales==1);
    closeQuality(image);
    // Optimize Armor panel: rendering, defaults, D-pad 1%/0.1x, LB/RB 10%/1.0x, INI persistence.
    WritePrivateProfileStringW(L"OptimizeArmor",nullptr,nullptr,ini);
    loadArmorSettings(ini);
    REQUIRE(armorTargetPercent==50 && armorStatTenths[4]==17 && armorStatTenths[7]==10 && armorStatTenths[8]==1);
    openArmor(image);
    REQUIRE(armorMode && renderer.draw(chain.p,true)==S_OK);
    REQUIRE(input(0,4) && armorTargetPercent==49 && GetPrivateProfileIntW(L"OptimizeArmor",L"EquipWeightPercent",0,ini)==49);
    REQUIRE(turnPage(-1) && armorTargetPercent==39 && turnPage(1) && armorTargetPercent==49);
    REQUIRE(input(0,2) && row==1); // Strike Defense (default 1.5x)
    REQUIRE(input(0,8) && armorStatTenths[0]==16 && turnPage(1) && armorStatTenths[0]==26 && turnPage(-1) && armorStatTenths[0]==16);
    loadArmorSettings(ini);
    REQUIRE(armorTargetPercent==49 && armorStatTenths[0]==16);
    // A reset button held while the panel opens does nothing until it is pressed again.
    resetBtn=TRUE; openArmor(image);
    REQUIRE(input(0,0) && input(0,0) && armorTargetPercent==49 && armorStatTenths[0]==16);
    resetBtn=FALSE; REQUIRE(input(0,0));
    resetBtn=TRUE; REQUIRE(input(0,0) && armorTargetPercent==50 && armorStatTenths[0]==15);
    resetBtn=FALSE; REQUIRE(input(0,0));
    loadArmorSettings(ini);
    REQUIRE(armorTargetPercent==50 && armorStatTenths[0]==15);
    REQUIRE(confirmQuality(image) && armorMode && qualityOwner==image);
    REQUIRE(renderer.draw(chain.p,true)==S_OK);
    {
        HDC dc=CreateCompatibleDC(nullptr);
        HFONT font=CreateFontW(-26,0,0,0,FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_ROMAN,L"Times New Roman");
        HGDIOBJ previous=SelectObject(dc,font);
        RECT box={0,0,26*21,0};
        DrawTextW(dc,L"D-pad: 1% / 0.1x. LB/RB or PgDn/PgUp: 10% / 1.0x. Y / R: Reset defaults. SELECT on Equipment screen.",-1,&box,DT_CALCRECT|DT_NOPREFIX|DT_WORDBREAK);
        SelectObject(dc,previous); DeleteObject(font); DeleteDC(dc);
        REQUIRE(box.bottom<=armorPanelHeight(26)-26*123/5);
    }
    REQUIRE(cancelQuality(image) && !armorMode && !qualityOwner);
    // Burn Boss Souls panel: switch left/right with wrap, burn stack, burn last, render empty, close with B.
    mockSoulCounts[0]=2; mockSoulCounts[1]=1; mockBurnCalls=0;
    openBurnBossSouls(image, L"Burn Boss Souls");
    REQUIRE(qualityOwner==image && burning && heldSoulCount==2 && burnIndex==0);
    REQUIRE(renderer.draw(chain.p,true)==S_OK);
    REQUIRE(input(0,8) && burnIndex==1);
    REQUIRE(input(0,8) && burnIndex==0);
    REQUIRE(input(0,4) && burnIndex==1);
    REQUIRE(renderer.draw(chain.p,true)==S_OK);
    // Confirm burns Velstadt (1 -> 0); clamps back to Dragonrider (index 0).
    REQUIRE(confirmQuality(image) && mockBurnCalls==1 && mockSoulCounts[1]==0 && heldSoulCount==1 && burnIndex==0);
    REQUIRE(wcsstr(burnStatus, L"Soul of Velstadt") != nullptr && renderer.draw(chain.p,true)==S_OK);
    // Confirm burns Dragonrider (2 -> 1); stays on Dragonrider.
    REQUIRE(confirmQuality(image) && mockBurnCalls==2 && mockSoulCounts[0]==1 && heldSoulCount==1 && burnIndex==0);
    // Confirm burns last Dragonrider (1 -> 0); empty state renders cleanly.
    REQUIRE(confirmQuality(image) && mockBurnCalls==3 && mockSoulCounts[0]==0 && heldSoulCount==0);
    REQUIRE(renderer.draw(chain.p,true)==S_OK);
    REQUIRE(cancelQuality(image) && !qualityOwner && !burning);
    openBurnBossSouls(image, L"Burn Boss Souls");
    REQUIRE(qualityOwner==image && burning && heldSoulCount==0);
    REQUIRE(input(0x200,0) && !qualityOwner && !burning);
    active=0;
    for (int fps:rates) {
        options[0].select(fps);
        REQUIRE(SUCCEEDED(presentTitle(chain.p,0,0)));
        REQUIRE((*reinterpret_cast<void ***>(chain.p))[8]==present);
    }
    limiter_stop();
    renderer.reset();
    DestroyWindow(window);
    return 0;
}
