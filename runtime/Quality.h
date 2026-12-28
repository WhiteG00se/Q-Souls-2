#pragma once
#include "../third_party/ds2-fps-unlock/src/inline_hook.h"
#include "../third_party/ds2-fps-unlock/src/limiter.h"
#include "../third_party/ds2-fps-unlock/src/patches.h"
#include "NewGameCycle.h"
#include "SellText.h"
#include "LevelCap.h"
#include "ArmorPanel.h"

extern "C" void sellDuplicates(void);
extern "C" void upgradeEquipment(void);

extern "C" int playerLevel(void);
extern "C" int lowerLevel(int cap, BOOL apply);
extern "C" int pageDirection(void);
extern "C" BOOL resetPressed(void);

extern "C" volatile LONG durabilityRework, hideAuras, keepAmmo, eldenRingInputs, levelCap;

namespace {
constexpr int rates[] = {30,60,120};
constexpr int angles[] = {40,44,48,52,56,60,64,68};
constexpr int distances[] = {50,60,70,80,90,100,110,120,130,140,150,160,170,180,190,200,225,250,275,300};
constexpr int damageResolutions[] = {720,1080,1440,2160,2880,3240};
constexpr int switches[] = {0,1};
struct Option {
    const wchar_t *key;
    const int *values;
    int count, initial, index;
    int value() const { return values[index]; }
    void select(int n) {
        index = initial;
        for (int i=0; i<count; ++i) if (values[i]==n) index=i;
    }
};
Option options[] = {
    {L"FPS",rates,ARRAYSIZE(rates),1,1},
    {L"FOV",angles,ARRAYSIZE(angles),2,2},
    {L"Camera Distance",distances,ARRAYSIZE(distances),5,5},
    {L"Damage Number Size",damageResolutions,ARRAYSIZE(damageResolutions),0,0},
    {L"Durability Rework",switches,ARRAYSIZE(switches),0,0},
    {L"Hide Aura Effects",switches,ARRAYSIZE(switches),1,1},
    {L"Arrows & Bolts aren't consumed",switches,ARRAYSIZE(switches),1,1},
    {L"Elden Ring Inputs+",switches,ARRAYSIZE(switches),0,0}
};
constexpr int optionCount = ARRAYSIZE(options);
// The New Game cycle belongs to the character, so its row follows the saved options.
constexpr int durabilityRow = 4, auraRow = 5, ammoRow = 6, eldenRow = 7, capRow = optionCount, cycleRow = optionCount+1, rowCount = optionCount+2;
constexpr int highestLevel = 838;
int editedCap; // Only takes effect once confirmed.
ULONGLONG promptClosed;
wchar_t lowerQuestion[256];
const SellText lowerText = {nullptr,L"Level Cap",lowerQuestion,L"Souls",L"Yes",L"No",nullptr,nullptr,nullptr};
wchar_t qualityPath[MAX_PATH];
InlineHook distanceHook, fovHook, enemyDamageHook;
void *textFieldVtable;
extern "C" {
    volatile float cameraFov, cameraScale, damageScale;
    void *afterDistance, *afterFov, *afterEnemyDamage;
}
int row=0;
void *qualityOwner=nullptr;
const SellText *confirming=nullptr; // The panel asks this instead of showing the settings.
enum { ConfirmSell, ConfirmUpgrade, ConfirmLower } confirmKind=ConfirmSell;
bool armorMode=false;
BOOL lastReset;
unsigned offeredSouls;
enum { AnswerYes, AnswerNo, AnswerCount };
bool saveError=false;
unsigned revision=1;
}
#include "BurnBossSoulsPanel.h"
namespace {

// ExFollowCameraOperator loads its follow distance into xmm7 before
// normalizing the offset into [rbx+0x680] and raycasting walls.
__attribute__((naked)) void scaleDistance()
{
    __asm__("movss 0x724(%rbx), %xmm7\n"
            "mulss cameraScale(%rip), %xmm7\n"
            "jmp *afterDistance(%rip)");
}

// Supply the vertical angle both to the projection and to the parent
// operator, which copies the follow camera's lens after this update.
__attribute__((naked)) void setFov()
{
    __asm__("movss cameraFov(%rip), %xmm1\n"
            "movss %xmm1, 0x90(%rdi)\n"
            "jmp *afterFov(%rip)");
}

// Scale enemy damage numbers around their bottom edge so they grow upwards
// without overlapping the HP bar below, and pass translationOnly=0 so the scale applies.
extern "C" void applyEnemyDamageMatrix(BYTE *node, float *m)
{
    float s = damageScale;
    m[0] = s;
    m[5] = s;
    if (s != 1.0f) {
        BYTE *tf = (*(void **)node == textFieldVtable) ? node : nullptr;
        for (BYTE *c = *(BYTE **)(node + 0x38); !tf && c; c = *(BYTE **)(c + 0x28))
            if (*(void **)c == textFieldVtable) tf = c;
        if (tf) {
            BYTE *data = *(BYTE **)(tf + 0x38);
            if (data) {
                float anchorY = (float)*(int16_t *)(data + 0x0c);
                if (anchorY == 0.0f && *(int16_t *)(data + 0x0a) == 0)
                    anchorY = (float)*(uint16_t *)(data + 0x08);
                m[13] -= (s - 1.0f) * anchorY;
            }
        }
    }
    typedef void (*SetMat)(BYTE *, const float *, BYTE);
    ((SetMat)(*(void ***)node)[0x120 / 8])(node, m, 0);
}

__attribute__((naked)) void scaleEnemyDamage()
{
    __asm__("movq %rax, %rcx\n"
            "leaq 0x60(%rsp), %rdx\n"
            "call applyEnemyDamageMatrix\n"
            "jmp *afterEnemyDamage(%rip)");
}

void applySettings()
{
    InterlockedExchange(&durabilityRework,options[durabilityRow].value());
    InterlockedExchange(&hideAuras,options[auraRow].value());
    InterlockedExchange(&keepAmmo,options[ammoRow].value());
    InterlockedExchange(&eldenRingInputs,options[eldenRow].value());
    cameraFov=options[1].value()*0.01745329252f;
    cameraScale=options[2].value()/100.f;
    damageScale=options[3].value()/720.f;
}

bool saveSetting(const wchar_t *key, int number)
{
    wchar_t value[16];
    swprintf(value,ARRAYSIZE(value),L"%d",number);
    saveError=!WritePrivateProfileStringW(L"Quality",key,value,qualityPath);
    return !saveError;
}

void moveCap(int change)
{
    editedCap=nextLevelCap(editedCap,change,highestLevel);
    saveError=false;
    ++revision;
}

bool applyCap()
{
    if (!saveSetting(L"Level Cap",editedCap)) return false;
    InterlockedExchange(&levelCap,editedCap);
    return true;
}

void confirmCap()
{
    int level=playerLevel(), souls;
    ++revision;
    if (!editedCap || level<=editedCap) {
        applyCap();
        return;
    }
    souls=lowerLevel(editedCap,FALSE);
    saveError=souls<0;
    if (saveError) return;
    swprintf(lowerQuestion,ARRAYSIZE(lowerQuestion),
        L"This lowers your Soul Level from %d to %d.\nThe points are taken from your highest stats.\n"
        L"You can redistribute them for free\nwith Level Up & Respec.\nYou can't hold more than 999,999,999 souls.",level,editedCap);
    confirming=&lowerText;
    confirmKind=ConfirmLower;
    offeredSouls=souls;
    row=AnswerNo;
}

void closePanel()
{
    if (confirming==&lowerText) { // Back to the settings, with the cap still to be applied
        confirming=nullptr;
        row=capRow;
        promptClosed=GetTickCount64();
        ++revision;
    } else if (GetTickCount64()-promptClosed>150) {
        qualityOwner=nullptr; // One press can arrive as a button and a list event.
        armorMode=false;
        burning=false;
        burnStatus[0]=0;
    }
}

void adjust(int delta)
{
    if (row==capRow) {
        moveCap(delta*LevelCapStep);
        return;
    }
    if (row==cycleRow) {
        moveCycle(delta);
        ++revision;
        return;
    }
    Option &choice=options[row];
    int next=choice.index+delta;
    if (next<0 || next>=choice.count) return;
    choice.index=next;
    applySettings();
    saveSetting(choice.key,choice.value());
    ++revision;
}

BOOL drawRow(HDC dc, int width, int height, int index, const wchar_t *name, const wchar_t *value)
{
    int top=height*4+index*height*5/2, split=width*3/5;
    SetTextColor(dc,row==index ? RGB(214,177,106) : RGB(255,255,255));
    RECT labelBox={height*3,top,split,top+height*2};
    RECT valueBox={split,top,width-height*3,top+height*2};
    return DrawTextW(dc,name,-1,&labelBox,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX) &&
           DrawTextW(dc,value,-1,&valueBox,DT_RIGHT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
}

int panelHeight(int height) { return burning ? burnPanelHeight(height) : armorMode ? armorPanelHeight(height) : height*(confirming ? 21 : 12+(5*rowCount+1)/2); }

BOOL drawConfirm(HDC dc, int width, int height)
{
    SetTextColor(dc,RGB(255,255,255));
    RECT box={height*2,height*4,width-height*2,height*12};
    const wchar_t *question = confirmKind==ConfirmUpgrade ? confirming->upgradeQuestion : confirming->question;
    BOOL drawn=DrawTextW(dc,question,-1,&box,DT_CENTER|DT_TOP|DT_NOPREFIX|DT_WORDBREAK)!=0;
    wchar_t summary[64];
    if (confirmKind==ConfirmUpgrade) swprintf(summary,ARRAYSIZE(summary),L"%ls: %u",confirming->upgradeCount,offeredSouls);
    else swprintf(summary,ARRAYSIZE(summary),L"%ls: +%u",confirming->souls,offeredSouls);
    RECT total={height*2,height*12,width-height*2,height*14};
    drawn=DrawTextW(dc,summary,-1,&total,DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX)!=0 && drawn;
    for (int i=0;i<AnswerCount;++i) {
        SetTextColor(dc,row==i ? RGB(214,177,106) : RGB(255,255,255));
        RECT answer={height*2,height*(15+2*i),width-height*2,height*(17+2*i)};
        drawn=DrawTextW(dc,i==AnswerYes ? confirming->yes : confirming->no,-1,&answer,
                        DT_CENTER|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX)!=0 && drawn;
    }
    return drawn;
}

BOOL drawQuality(HDC dc, int width, int height, HFONT font)
{
    HFONT heading=CreateFontW(-(int)(height*3/2),0,0,0,FW_BOLD,FALSE,FALSE,FALSE,
        DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,
        DEFAULT_PITCH|FF_ROMAN,L"Times New Roman");
    if (heading) SelectObject(dc,heading);
    SetTextColor(dc,RGB(214,177,106));
    RECT titleBox={height,height,width-height,height*3};
    const wchar_t *title = burning ? burnTitle : armorMode ? L"Optimize Armor" : !confirming ? L"Q Souls" : confirmKind==ConfirmUpgrade ? confirming->upgrade : confirming->duplicates;
    BOOL drawn=DrawTextW(dc,title,-1,&titleBox,DT_CENTER|DT_TOP|DT_SINGLELINE|DT_NOPREFIX)!=0;
    SelectObject(dc,font);
    if (heading) DeleteObject(heading);
    HPEN rule=CreatePen(PS_SOLID,1,RGB(160,125,65));
    if (rule) {
        HGDIOBJ previousPen=SelectObject(dc,rule);
        MoveToEx(dc,height*3,height*3,nullptr);
        LineTo(dc,width-height*3,height*3);
        SelectObject(dc,previousPen);
        DeleteObject(rule);
    }
    if (burning) return drawBurnBossSouls(dc,width,height) && drawn;
    if (armorMode) return drawArmorPanel(dc,width,height,row,saveError) && drawn;
    if (confirming) return drawConfirm(dc,width,height) && drawn;
    wchar_t value[64];
    for (int i=0;i<optionCount;++i) {
        auto &choice=options[i];
        const wchar_t *unit = i==1 ? L"\xb0" : i==2 ? L"%" : i==3 ? L"p" : L"";
        const wchar_t *suffix = choice.index==choice.initial ? L" (default)" : L"";
        if (choice.values==switches) swprintf(value,ARRAYSIZE(value),L"< %ls%ls >",choice.value() ? L"On" : L"Off",suffix);
        else swprintf(value,ARRAYSIZE(value),L"< %d%ls%ls >",choice.value(),unit,suffix);
        const wchar_t *name = i==1 ? L"FOV (Y axis)" : i==3 ? L"Damage number size" : choice.key;
        drawn=drawRow(dc,width,height,i,name,value) && drawn;
    }
    if (editedCap) swprintf(value,ARRAYSIZE(value),L"< %d%ls >",editedCap,editedCap==LevelCapDefault?L" (default)":L"");
    else wcscpy(value,L"< None >");
    drawn=drawRow(dc,width,height,capRow,L"Level Cap",value) && drawn;
    if (shownCycle>1) swprintf(value,ARRAYSIZE(value),L"< NG+%d >",shownCycle-1);
    else wcscpy(value,shownCycle ? L"< NG >" : L"< - >");
    drawn=drawRow(dc,width,height,cycleRow,L"New Game",value) && drawn;
    const wchar_t *status = saveError ? L"Could not save settings" :
        row==auraRow ? L"Hides the glow of rings, gear and buffs around your character. "
            L"Icons, weapon buffs and ailments stay visible." :
        row==ammoRow ? L"Firing bows, greatbows and crossbows does not consume arrows or bolts. "
            L"You still need at least 1 equipped." :
        row==eldenRow ? L"Tap Y to interact, hold Y + RB / LB to two-hand the right / left weapon. Power stance is automatic if both weapons allow it. "
            L"In it and with a two-handed left weapon, RB / RT attack and LB blocks with the left weapon in both hands." :
        row==durabilityRow ?
            L"Normal hits and blocks cause no wear. Acid stops at 1 durability. "
            L"Special attacks still cost durability. Protection rings still break on death. "
            L"Santier's Spear breaks in 20 hits from full durability." :
        row==capRow ? editedCap!=levelCap ? L"Not active yet. Confirm to apply." :
            L"LB / RB or Page Down / Up change it by 100. The highest possible Soul Level is 838." :
        row==cycleRow ? L"Reload the area to fully apply." : nullptr;
    if (status) {
        SetTextColor(dc,RGB(255,255,255));
        RECT statusBox={height*3,height*(5+(5*rowCount+1)/2),width-height*3,panelHeight(height)-height};
        drawn=DrawTextW(dc,status,-1,&statusBox,DT_LEFT|DT_TOP|DT_NOPREFIX|DT_WORDBREAK)!=0 && drawn;
    }
    return drawn;
}

}

extern "C" void openQuality(void *group)
{
    Lock guard(&renderLock);
    qualityOwner=group;
    confirming=nullptr;
    armorMode=false;
    burning=false;
    burnStatus[0]=0;
    saveError=false;
    row=0;
    editedCap=levelCap;
    shownCycle=readCycle(cycleCounter());
    ++revision;
}

extern "C" void openArmor(void *group)
{
    Lock guard(&renderLock);
    qualityOwner=group;
    confirming=nullptr;
    armorMode=true;
    lastReset=TRUE; // A button held from before must be released first.
    burning=false;
    burnStatus[0]=0;
    saveError=false;
    row=0;
    ++revision;
}

extern "C" void openConfirm(void *group, const SellText *text, unsigned souls)
{
    Lock guard(&renderLock);
    qualityOwner=group;
    confirming=text;
    confirmKind=ConfirmSell;
    armorMode=false;
    burning=false;
    burnStatus[0]=0;
    offeredSouls=souls;
    row=AnswerNo;
    ++revision;
}

extern "C" void openUpgradeConfirm(void *group, const SellText *text, unsigned items)
{
    Lock guard(&renderLock);
    qualityOwner=group;
    confirming=text;
    confirmKind=ConfirmUpgrade;
    armorMode=false;
    burning=false;
    burnStatus[0]=0;
    offeredSouls=items;
    row=AnswerNo;
    ++revision;
}

extern "C" void openBurnBossSouls(void *group, const wchar_t *title)
{
    Lock guard(&renderLock);
    qualityOwner=group;
    confirming=nullptr;
    armorMode=false;
    burning=true;
    burnTitle=title && *title ? title : L"Burn Boss Souls";
    burnIndex=0;
    burnStatus[0]=0;
    refreshHeldBossSouls();
    ++revision;
}

extern "C" void closeQuality(void *group)
{
    Lock guard(&renderLock);
    if (group==qualityOwner) { qualityOwner=nullptr; armorMode=false; burning=false; burnStatus[0]=0; }
}

extern "C" BOOL confirmQuality(void *group)
{
    Lock guard(&renderLock);
    if (qualityOwner!=group) return FALSE;
    if (burning) {
        confirmBurnBossSouls();
        return TRUE;
    }
    if (armorMode) return TRUE;
    if (confirming) {
        auto kind=confirmKind;
        bool yes=row==AnswerYes;
        closePanel();
        if (yes && kind==ConfirmSell) sellDuplicates();
        if (yes && kind==ConfirmUpgrade) upgradeEquipment();
        if (yes && kind==ConfirmLower) {
            int previous=levelCap, chosen=editedCap;
            if (applyCap() && lowerLevel(chosen,TRUE)<0) {
                editedCap=previous;
                applyCap(); // The level stayed, so the old cap does too.
                editedCap=chosen;
                saveError=true;
            }
        }
    } else if (row==capRow) confirmCap();
    return TRUE;
}

extern "C" BOOL cancelQuality(void *group)
{
    Lock guard(&renderLock);
    if (qualityOwner!=group) return FALSE;
    closePanel();
    return TRUE;
}

extern "C" BOOL qualityInput(void *group, BYTE inactive, const DWORD *buttons)
{
    Lock guard(&renderLock);
    if (qualityOwner!=group) return FALSE;
    if (inactive) return TRUE;
    DWORD directions=buttons[0]|buttons[1];
    if (burning) {
        if (buttons[0] & 0x200) closePanel();
        else if (directions & 12) moveBurnBossSouls((directions & 4) ? -1 : 1);
        return TRUE;
    }
    int rows=armorMode ? armorRowCount : confirming ? AnswerCount : rowCount;
    static int lastPage;
    static ULONGLONG pageRepeatAt;
    int page=armorMode || (!confirming && row==capRow) ? pageDirection() : 0;
    BOOL reset=armorMode ? resetPressed() : FALSE;
    ULONGLONG now=GetTickCount64();
    if (buttons[0] & 0x200) closePanel();
    else if (directions & 3) {
        row=(row+((directions & 1)?rows-1:1))%rows;
        saveError=false;
        if (!confirming && !armorMode) editedCap=levelCap;
        ++revision;
    } else if (armorMode && directions & 12) {
        saveError=!moveArmorSetting(qualityPath,row,(directions & 4)?-1:1);
        ++revision;
    } else if (armorMode && reset && !lastReset) {
        saveError=!resetArmorSettings(qualityPath);
        ++revision;
    } else if (!confirming && !armorMode && directions & 12) adjust((directions & 4)?-1:1);
    else if (page && (page!=lastPage || (armorMode && now>=pageRepeatAt))) {
        if (armorMode) {
            saveError=!moveArmorSetting(qualityPath,row,page*10);
            ++revision;
        } else moveCap(page*LevelCapPage);
        pageRepeatAt=now+(page!=lastPage ? 350 : 100);
    }
    lastPage=page;
    lastReset=reset;
    return TRUE;
}

extern "C" DWORD initializeQuality(const wchar_t *root, BYTE *image)
{
    if (swprintf(qualityPath,MAX_PATH,L"%ls\\.local\\quality.ini",root)<0) return ERROR_BUFFER_OVERFLOW;
    for (auto &choice:options)
        choice.select(GetPrivateProfileIntW(L"Quality",choice.key,choice.values[choice.initial],qualityPath));
    int cap=GetPrivateProfileIntW(L"Quality",L"Level Cap",LevelCapDefault,qualityPath);
    InterlockedExchange(&levelCap,cap<0 || cap>highestLevel ? LevelCapDefault : cap);
    loadArmorSettings(qualityPath);
    applySettings();
    Settings settings;
    settings.fix_aspect=false;
    settings.fps_limit=options[0].value();
    settings.fps_limit_early=false;
    limiter_set_early(false);
    afterDistance=image+0x49cb03;
    afterFov=image+0x49b187;
    afterEnemyDamage=image+0x66c38;
    textFieldVtable=image+0x11de698;
    if (!resolveCycle(image) || !patches_apply(settings) ||
        !distanceHook.install(image+0x49cafb,reinterpret_cast<void *>(scaleDistance),8) ||
        !fovHook.install(image+0x49b17f,reinterpret_cast<void *>(setFov),8) ||
        !enemyDamageHook.install(image+0x66c23,reinterpret_cast<void *>(scaleEnemyDamage),8))
        return ERROR_REVISION_MISMATCH;
    return ERROR_SUCCESS;
}
