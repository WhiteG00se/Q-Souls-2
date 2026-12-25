#pragma once

extern "C" BOOL properFullscreenEnabled(void)
{
    static const bool active=[] {
        wchar_t value[4]={};
        return GetEnvironmentVariableW(L"QSOULS_PROPER_FULLSCREEN",value,4)==1 && value[0]==L'1';
    }();
    return active;
}

namespace displaymode {
// Resolve the desktop rate through DXGI. Windows can report 240 Hz for a
// 240085/1000 mode. Never substitute a lower rate to fit a DSR resolution.
template<class Output>
bool choose(Output *output, DXGI_MODE_DESC &mode, const DEVMODEW &desktop)
{
    DXGI_MODE_DESC request={};
    request.Format=mode.Format==DXGI_FORMAT_UNKNOWN ? DXGI_FORMAT_R8G8B8A8_UNORM : mode.Format;
    request.Width=desktop.dmPelsWidth;
    request.Height=desktop.dmPelsHeight;
    request.RefreshRate={desktop.dmDisplayFrequency,1};
    DXGI_MODE_DESC native={};
    if (FAILED(output->FindClosestMatchingMode(&request,&native,nullptr))) return false;
    request.Width=mode.Width;
    request.Height=mode.Height;
    request.RefreshRate=native.RefreshRate;
    DXGI_MODE_DESC chosen={};
    if (FAILED(output->FindClosestMatchingMode(&request,&chosen,nullptr)) ||
        chosen.Width!=mode.Width || chosen.Height!=mode.Height ||
        UINT64(chosen.RefreshRate.Numerator)*native.RefreshRate.Denominator!=
        UINT64(native.RefreshRate.Numerator)*chosen.RefreshRate.Denominator)
        chosen=native;
    mode=chosen;
    return true;
}

bool match(IDXGIOutput *output, DXGI_MODE_DESC &mode, DWORD setting)
{
    DXGI_OUTPUT_DESC info={};
    DEVMODEW desktop={};
    desktop.dmSize=sizeof(desktop);
    if (FAILED(output->GetDesc(&info)) ||
        !EnumDisplaySettingsW(info.DeviceName,setting,&desktop) || desktop.dmDisplayFrequency<2)
        return false;
    return choose(output,mode,desktop);
}

HRESULT create(IDXGIFactory *factory, IUnknown *device, DXGI_SWAP_CHAIN_DESC *desc, IDXGISwapChain **chain)
{
    DXGI_SWAP_CHAIN_DESC adjusted=*desc;
    HMONITOR monitor=MonitorFromWindow(desc->OutputWindow,MONITOR_DEFAULTTONEAREST);
    Com<IDXGIDevice> dxgi;
    Com<IDXGIAdapter> adapter;
    adjusted.BufferDesc.RefreshRate={0,0};
    if (SUCCEEDED(device->QueryInterface(__uuidof(IDXGIDevice),(void **)&dxgi.p)) &&
        SUCCEEDED(dxgi->GetAdapter(&adapter.p))) {
        for (UINT i=0;;++i) {
            Com<IDXGIOutput> output;
            if (FAILED(adapter->EnumOutputs(i,&output.p))) break;
            DXGI_OUTPUT_DESC info={};
            if (SUCCEEDED(output->GetDesc(&info)) && info.Monitor==monitor) {
                DXGI_MODE_DESC mode=desc->BufferDesc;
                if (match(output.p,mode,ENUM_CURRENT_SETTINGS))
                    adjusted.BufferDesc.RefreshRate=mode.RefreshRate;
                break;
            }
        }
    }
    return factory->CreateSwapChain(device,&adjusted,chain);
}

HRESULT resize(IDXGISwapChain *chain, const DXGI_MODE_DESC *mode)
{
    DXGI_MODE_DESC adjusted=*mode;
    Com<IDXGIOutput> output;
    if (FAILED(chain->GetContainingOutput(&output.p)) ||
        !match(output.p,adjusted,ENUM_REGISTRY_SETTINGS)) return S_OK;
    return chain->ResizeTarget(&adjusted);
}

// Replace the vtable load and call with a RIP-relative call, retaining the
// argument setup between them. The original interface stays intact for overlays.
bool redirect(BYTE *site, const char *expected, size_t size, void **slot, void *handler)
{
    if (memcmp(site,expected,size)) return false;
    DWORD old;
    if (!VirtualProtect(site,size,PAGE_EXECUTE_READWRITE,&old)) return false;
    *slot=handler;
    memmove(site,site+3,size-6);
    memcpy(site+size-6,"\xff\x15",2);
    DWORD disp=DWORD(uintptr_t(slot)-uintptr_t(site+size));
    memcpy(site+size-4,&disp,4);
    FlushInstructionCache(GetCurrentProcess(),site,size);
    return VirtualProtect(site,size,old,&old);
}
}

extern "C" BOOL installFullscreen(BYTE *image, void **slot)
{
    if (!properFullscreenEnabled()) return TRUE;
    return displaymode::redirect(image+0xf306ed,"\x48\x8b\x01\x4c\x8d\x45\x87\x4c\x8b\xcf\xff\x50\x50",
                                 13,slot,reinterpret_cast<void *>(displaymode::create)) &&
           displaymode::redirect(image+0xf30e31,"\x48\x8b\x01\x48\x8d\x54\x24\x20\xff\x50\x70",
                                 11,slot+1,reinterpret_cast<void *>(displaymode::resize));
}
