// Off-screen software rendering, no game process.
#include "../runtime/TitleOverlay.cpp"
#define REQUIRE(x) do { if (!(x)) return __LINE__; } while (0)

extern "C" int testOverlay(const wchar_t *root)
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
    renderer.reset();
    DestroyWindow(window);
    return 0;
}
