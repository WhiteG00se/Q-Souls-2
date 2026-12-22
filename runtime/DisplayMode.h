#pragma once

#include <windows.h>
#include <dxgi.h>
#include <string.h>

namespace displaymode {

struct Candidate {
    DWORD width;
    DWORD height;
    DWORD bpp;
    DWORD refresh;
    DWORD fixedOutput;
};

static inline bool isBetterMode(const Candidate &a, const Candidate &b, bool haveBest,
                                DWORD wantW, DWORD wantH, DWORD curBpp, DWORD curRefresh)
{
    if (a.width != wantW || a.height != wantH || a.bpp != curBpp) return false;
    if (!haveBest) return true;
    bool aMatch = (a.refresh == curRefresh), bMatch = (b.refresh == curRefresh);
    if (aMatch != bMatch) return aMatch;
    if (a.refresh != b.refresh) return a.refresh > b.refresh;
    return a.fixedOutput == DMDFO_DEFAULT && b.fixedOutput != DMDFO_DEFAULT;
}

class Sync {
    bool initialized = false;
    bool enabled = false;
    bool switched = false;
    wchar_t device[32] = {};
    UINT appliedW = 0, appliedH = 0;
    bool lastActive = false;
    UINT lastWantW = 0, lastWantH = 0;

    static bool findBestMode(const wchar_t *dev, UINT wantW, UINT wantH,
                             DWORD curBpp, DWORD prefRefresh, DEVMODEW *out)
    {
        DEVMODEW dm = {}, best = {};
        dm.dmSize = sizeof(dm);
        bool found = false;
        Candidate bestC = {};
        for (DWORD i = 0; EnumDisplaySettingsW(dev, i, &dm); ++i) {
            Candidate c = {dm.dmPelsWidth, dm.dmPelsHeight, dm.dmBitsPerPel,
                           dm.dmDisplayFrequency,
                           (dm.dmFields & DM_DISPLAYFIXEDOUTPUT) ? dm.dmDisplayFixedOutput : DMDFO_DEFAULT};
            if (isBetterMode(c, bestC, found, wantW, wantH, curBpp, prefRefresh)) {
                best = dm;
                bestC = c;
                found = true;
            }
            dm.dmSize = sizeof(dm);
        }
        if (!found) return false;
        best.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL | DM_DISPLAYFREQUENCY |
                        (best.dmFields & DM_DISPLAYFIXEDOUTPUT);
        *out = best;
        return true;
    }

    static bool isFocused(HWND hwnd)
    {
        if (!IsWindowVisible(hwnd) || IsIconic(hwnd)) return false;
        HWND fg = GetForegroundWindow();
        if (!fg) return true;
        DWORD pid = 0;
        GetWindowThreadProcessId(fg, &pid);
        return pid == GetCurrentProcessId();
    }

    static void alignWindow(HWND hwnd, HMONITOR mon, UINT wantW, UINT wantH)
    {
        MONITORINFOEXW mi = {};
        mi.cbSize = sizeof(mi);
        if (GetMonitorInfoW(mon, &mi)) {
            SetWindowPos(hwnd, nullptr, mi.rcMonitor.left, mi.rcMonitor.top,
                         (int)wantW, (int)wantH,
                         SWP_NOZORDER | SWP_NOACTIVATE | SWP_FRAMECHANGED | SWP_ASYNCWINDOWPOS);
        }
    }

public:
    void restore()
    {
        if (!switched) return;
        if (ChangeDisplaySettingsExW(device, nullptr, nullptr, 0, nullptr) != DISP_CHANGE_SUCCESSFUL) return;
        switched = false;
        appliedW = appliedH = 0;
    }

    void update(IDXGISwapChain *chain)
    {
        if (!initialized) {
            initialized = true;
            wchar_t value[4] = {};
            enabled = GetEnvironmentVariableW(L"QSOULS_DSR_FIX", value, 4) == 1 && value[0] == L'1';
        }
        if (!enabled) return;

        DXGI_SWAP_CHAIN_DESC sc = {};
        if (!chain || FAILED(chain->GetDesc(&sc)) || !sc.OutputWindow) return;
        HWND hwnd = sc.OutputWindow;
        UINT wantW = sc.BufferDesc.Width, wantH = sc.BufferDesc.Height;
        if (!wantW || !wantH) return;

        bool fullscreen = !sc.Windowed || (GetWindowLongW(hwnd, GWL_STYLE) & WS_CAPTION) == 0;
        bool active = fullscreen && isFocused(hwnd);

        if (active == lastActive && wantW == lastWantW && wantH == lastWantH) return;
        lastActive = active;
        lastWantW = wantW;
        lastWantH = wantH;

        if (!active) {
            restore();
            return;
        }
        if (switched && appliedW == wantW && appliedH == wantH) return;

        HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
        MONITORINFOEXW mi = {};
        mi.cbSize = sizeof(mi);
        if (!mon || !GetMonitorInfoW(mon, &mi)) return;

        DEVMODEW cur = {};
        cur.dmSize = sizeof(cur);
        if (!EnumDisplaySettingsW(mi.szDevice, ENUM_CURRENT_SETTINGS, &cur)) return;

        if (cur.dmPelsWidth == wantW && cur.dmPelsHeight == wantH) {
            if (switched && wcscmp(device, mi.szDevice) != 0) restore();
            return;
        }

        DEVMODEW reg = {};
        reg.dmSize = sizeof(reg);
        bool haveReg = EnumDisplaySettingsW(mi.szDevice, ENUM_REGISTRY_SETTINGS, &reg) != 0;
        if (switched && wcscmp(device, mi.szDevice) == 0 &&
            haveReg && reg.dmPelsWidth == wantW && reg.dmPelsHeight == wantH) {
            restore();
            alignWindow(hwnd, mon, wantW, wantH);
            return;
        }

        DWORD prefRefresh = haveReg ? reg.dmDisplayFrequency : cur.dmDisplayFrequency;
        DEVMODEW target = {};
        if (!findBestMode(mi.szDevice, wantW, wantH, cur.dmBitsPerPel, prefRefresh, &target)) return;

        if (switched && wcscmp(device, mi.szDevice) != 0) restore();

        if (ChangeDisplaySettingsExW(mi.szDevice, &target, nullptr, 0, nullptr) != DISP_CHANGE_SUCCESSFUL) return;

        wcsncpy(device, mi.szDevice, 31);
        device[31] = 0;
        switched = true;
        appliedW = wantW;
        appliedH = wantH;

        alignWindow(hwnd, mon, wantW, wantH);
    }
};

} // namespace displaymode
