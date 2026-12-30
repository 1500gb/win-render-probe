#include <windows.h>
#include <d3d9.h>
#include <d3d11.h>
#include <cstdio>

LRESULT CALLBACK WndProc(HWND h, UINT m, WPARAM w, LPARAM l) { return DefWindowProc(h, m, w, l); }

static HRESULT D3DCreateTextureStub(IDirect3DDevice9 *dev, IDirect3DTexture9 **out) {
    HRESULT hr = dev->CreateTexture(256, 256, 1, 0, D3DFMT_X8R8G8B8, D3DPOOL_MANAGED, out, 0);
    if (FAILED(hr) || !*out) return hr;
    D3DLOCKED_RECT lr;
    if (SUCCEEDED((*out)->LockRect(0, &lr, 0, 0))) {
        for (int y = 0; y < 256; y++) {
            unsigned char *row = (unsigned char *)lr.pBits + y * lr.Pitch;
            for (int x = 0; x < 256; x++) {
                row[x * 4 + 0] = (unsigned char)(x);
                row[x * 4 + 1] = (unsigned char)(y);
                row[x * 4 + 2] = (unsigned char)((x ^ y) & 0xff);
                row[x * 4 + 3] = 255;
            }
        }
        (*out)->UnlockRect(0);
    }
    return S_OK;
}

int main() {
    WNDCLASSA wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandleA(0);
    wc.lpszClassName = "ProbeWnd";
    RegisterClassA(&wc);
    HWND hwnd = CreateWindowExA(0, "ProbeWnd", "probe", WS_OVERLAPPEDWINDOW,
                                50, 50, 800, 600, 0, 0, wc.hInstance, 0);
    if (!hwnd) { printf("WINDOW: FAIL err=%lu\n", GetLastError()); return 1; }
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    printf("WINDOW: OK at 50,50 800x600\n");

    IDirect3D9 *d3d = Direct3DCreate9(D3D_SDK_VERSION);
    if (!d3d) { printf("D3D9_CREATE: FAIL (Direct3DCreate9 returned null)\n"); return 1; }
    printf("D3D9_CREATE: OK adapters=%u\n", d3d->GetAdapterCount());

    D3DADAPTER_IDENTIFIER9 id;
    ZeroMemory(&id, sizeof(id));
    if (SUCCEEDED(d3d->GetAdapterIdentifier(D3DADAPTER_DEFAULT, 0, &id)))
        printf("ADAPTER: '%s' driver='%s' vendor=0x%04x device=0x%04x\n",
               id.Description, id.Driver, id.VendorId, id.DeviceId);

    D3DCAPS9 caps;
    ZeroMemory(&caps, sizeof(caps));
    HRESULT chr = d3d->GetDeviceCaps(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, &caps);
    printf("HAL_CAPS: hr=0x%08lx vs=%lu.%lu ps=%lu.%lu maxtex=%lu\n", (unsigned long)chr,
           (unsigned long)(caps.VertexShaderVersion >> 8), (unsigned long)(caps.VertexShaderVersion & 0xff),
           (unsigned long)(caps.PixelShaderVersion >> 8), (unsigned long)(caps.PixelShaderVersion & 0xff),
           (unsigned long)caps.MaxTextureWidth);

    D3DPRESENT_PARAMETERS pp;
    ZeroMemory(&pp, sizeof(pp));
    pp.Windowed = TRUE;
    pp.SwapEffect = D3DSWAPEFFECT_DISCARD;
    pp.BackBufferFormat = D3DFMT_X8R8G8B8;
    pp.BackBufferWidth = 800;
    pp.BackBufferHeight = 600;
    pp.hDeviceWindow = hwnd;
    pp.PresentationInterval = D3DPRESENT_INTERVAL_IMMEDIATE;

    struct T { const char *name; D3DDEVTYPE type; DWORD flags; };
    T tests[3] = {
        {"HAL_HWVP", D3DDEVTYPE_HAL, D3DCREATE_HARDWARE_VERTEXPROCESSING},
        {"HAL_SWVP", D3DDEVTYPE_HAL, D3DCREATE_SOFTWARE_VERTEXPROCESSING},
        {"REF",      D3DDEVTYPE_REF, D3DCREATE_SOFTWARE_VERTEXPROCESSING}
    };

    for (int t = 0; t < 3; t++) {
        IDirect3DDevice9 *dev = 0;
        HRESULT hr = d3d->CreateDevice(D3DADAPTER_DEFAULT, tests[t].type, hwnd, tests[t].flags, &pp, &dev);
        printf("DEVICE %s: hr=0x%08lx %s\n", tests[t].name, (unsigned long)hr, SUCCEEDED(hr) ? "OK" : "FAIL");
        if (FAILED(hr) || !dev) continue;
        dev->Clear(0, 0, D3DCLEAR_TARGET, D3DCOLOR_XRGB(0, 200, 0), 1.0f, 0);
        dev->BeginScene();
        dev->EndScene();
        hr = dev->Present(0, 0, 0, 0);
        printf("  present hr=0x%08lx\n", (unsigned long)hr);
        IDirect3DSurface9 *fb = 0;
        if (SUCCEEDED(dev->CreateOffscreenPlainSurface(GetSystemMetrics(SM_CXSCREEN),
                                                      GetSystemMetrics(SM_CYSCREEN),
                                                      D3DFMT_A8R8G8B8, D3DPOOL_SYSTEMMEM, &fb, 0)) && fb) {
            if (SUCCEEDED(dev->GetFrontBufferData(0, fb))) {
                D3DLOCKED_RECT lr;
                if (SUCCEEDED(fb->LockRect(&lr, 0, D3DLOCK_READONLY))) {
                    unsigned char *p = (unsigned char *)lr.pBits;
                    unsigned long long r = 0, g = 0, b = 0;
                    int n = 0;
                    for (int y = 300; y < 400; y += 10) {
                        for (int x = 400; x < 500; x += 10) {
                            unsigned char *px = p + y * lr.Pitch + x * 4;
                            b += px[0]; g += px[1]; r += px[2]; n++;
                        }
                    }
                    printf("  frontbuffer pitch=%d center_avg_rgb=%llu,%llu,%llu (0,200,0 means the clear colour reached the screen)\n",
                           lr.Pitch, r / n, g / n, b / n);
                    fb->UnlockRect();
                } else printf("  frontbuffer lock FAIL\n");
            } else printf("  GetFrontBufferData FAIL\n");
            fb->Release();
        } else printf("  offscreen surface FAIL\n");
        dev->Release();
    }

    ID3D11Device *d11 = 0;
    D3D_FEATURE_LEVEL fl = (D3D_FEATURE_LEVEL)0;
    HRESULT hr11 = D3D11CreateDevice(0, D3D_DRIVER_TYPE_WARP, 0, 0, 0, 0, D3D11_SDK_VERSION, &d11, &fl, 0);
    printf("D3D11_WARP: hr=0x%08lx featurelevel=0x%x %s\n", (unsigned long)hr11, (unsigned)fl,
           SUCCEEDED(hr11) ? "OK" : "FAIL");
    if (d11) d11->Release();

    // display modes the runner reports, and whether a bigger mode can be set
    DEVMODE dm;
    ZeroMemory(&dm, sizeof(dm));
    dm.dmSize = sizeof(dm);
    printf("MODES:\n");
    for (int i = 0; EnumDisplaySettingsA(NULL, i, &dm); i++) {
        printf("  mode %lux%lu %lubpp %luHz\n", (unsigned long)dm.dmPelsWidth, (unsigned long)dm.dmPelsHeight,
               (unsigned long)dm.dmBitsPerPel, (unsigned long)dm.dmDisplayFrequency);
        if (i > 40) break;
    }
    int want[4][2] = {{1920, 1080}, {1600, 900}, {1280, 720}, {1366, 768}};
    for (int w = 0; w < 4; w++) {
        DEVMODE d2;
        ZeroMemory(&d2, sizeof(d2));
        d2.dmSize = sizeof(d2);
        d2.dmPelsWidth = want[w][0];
        d2.dmPelsHeight = want[w][1];
        d2.dmBitsPerPel = 32;
        d2.dmFields = DM_PELSWIDTH | DM_PELSHEIGHT | DM_BITSPERPEL;
        LONG r = ChangeDisplaySettingsA(&d2, 0);
        printf("SETMODE %dx%d: %ld %s\n", want[w][0], want[w][1], (long)r, r == DISP_CHANGE_SUCCESSFUL ? "OK" : "FAIL");
        if (r == DISP_CHANGE_SUCCESSFUL) {
            DEVMODE cur;
            ZeroMemory(&cur, sizeof(cur));
            cur.dmSize = sizeof(cur);
            EnumDisplaySettingsA(NULL, ENUM_CURRENT_SETTINGS, &cur);
            printf("  now %lux%lu %lubpp %luHz\n", (unsigned long)cur.dmPelsWidth, (unsigned long)cur.dmPelsHeight,
                   (unsigned long)cur.dmBitsPerPel, (unsigned long)cur.dmDisplayFrequency);
        }
    }

    // crude per-frame cost floor: clear + present only, no geometry
    int sizes[2][2] = {{1024, 768}, {1280, 720}};
    for (int s = 0; s < 2; s++) {
        D3DPRESENT_PARAMETERS p2 = pp;
        p2.BackBufferWidth = sizes[s][0];
        p2.BackBufferHeight = sizes[s][1];
        IDirect3DDevice9 *dev = 0;
        if (SUCCEEDED(d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &p2, &dev)) && dev) {
            LARGE_INTEGER f, t0, t1;
            QueryPerformanceFrequency(&f);
            int frames = 60;
            QueryPerformanceCounter(&t0);
            for (int i = 0; i < frames; i++) {
                dev->Clear(0, 0, D3DCLEAR_TARGET, D3DCOLOR_XRGB(i % 255, 100, 100), 1.0f, 0);
                dev->BeginScene();
                dev->EndScene();
                dev->Present(0, 0, 0, 0);
            }
            QueryPerformanceCounter(&t1);
            double sec = (double)(t1.QuadPart - t0.QuadPart) / (double)f.QuadPart;
            printf("FILLRATE %dx%d: %d clear+present in %.3fs = %.1f fps\n", sizes[s][0], sizes[s][1], frames, sec, frames / sec);
            dev->Release();
        } else printf("FILLRATE %dx%d: device FAIL\n", sizes[s][0], sizes[s][1]);
    }


    // triangle throughput at 1280x720, software vertex processing, no texture
    {
        D3DPRESENT_PARAMETERS p3 = pp;
        p3.BackBufferWidth = 1280;
        p3.BackBufferHeight = 720;
        IDirect3DDevice9 *dev = 0;
        if (SUCCEEDED(d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &p3, &dev)) && dev) {
            dev->SetRenderState(D3DRS_LIGHTING, FALSE);
            dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
            dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
            D3DMATRIX ortho;
            ZeroMemory(&ortho, sizeof(ortho));
            ortho._11 = 2.0f / 1280.0f;
            ortho._22 = -2.0f / 720.0f;
            ortho._33 = 1.0f;
            ortho._44 = 1.0f;
            ortho._41 = -1.0f;
            ortho._42 = 1.0f;
            dev->SetTransform(D3DTS_PROJECTION, &ortho);
            D3DMATRIX idm;
            ZeroMemory(&idm, sizeof(idm));
            idm._11 = idm._22 = idm._33 = idm._44 = 1.0f;
            dev->SetTransform(D3DTS_VIEW, &idm);
            dev->SetTransform(D3DTS_WORLD, &idm);
            int loads[3] = {2000, 10000, 40000};
            for (int l = 0; l < 3; l++) {
                int tris = loads[l];
                int quads = tris / 2;
                int verts = quads * 6;
                struct V { float x, y, z; DWORD c; };
                V *buf = (V *)malloc(sizeof(V) * (size_t)verts);
                if (!buf) { printf("LOAD %d tris: malloc failed\n", tris); continue; }
                for (int i = 0; i < quads; i++) {
                    float x = (float)((i * 37) % 1270);
                    float y = (float)((i * 53) % 710);
                    float s = 8.0f;
                    V q[6] = {{x, y, 0, 0xffff0000}, {x + s, y, 0, 0xff00ff00}, {x, y + s, 0, 0xff0000ff},
                              {x + s, y, 0, 0xff00ff00}, {x + s, y + s, 0, 0xffffff00}, {x, y + s, 0, 0xff0000ff}};
                    for (int k = 0; k < 6; k++) buf[i * 6 + k] = q[k];
                }
                int frames = 30;
                LARGE_INTEGER f, t0, t1;
                QueryPerformanceFrequency(&f);
                QueryPerformanceCounter(&t0);
                for (int fr = 0; fr < frames; fr++) {
                    dev->Clear(0, 0, D3DCLEAR_TARGET, D3DCOLOR_XRGB(20, 20, 30), 1.0f, 0);
                    dev->BeginScene();
                    HRESULT dhr = dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, (UINT)tris, buf, sizeof(V));
                    if (fr == 0) printf("  draw hr=0x%08lx\n", (unsigned long)dhr);
                    dev->EndScene();
                    dev->Present(0, 0, 0, 0);
                }
                QueryPerformanceCounter(&t1);
                double sec = (double)(t1.QuadPart - t0.QuadPart) / (double)f.QuadPart;
                printf("LOAD %d tris @1280x720: %.1f fps\n", tris, frames / sec);
                free(buf);
            }
            dev->Release();
        } else printf("LOAD: device FAIL\n");
    }


    // textured full-screen fill: how fast can it shade pixels, not just clear them
    {
        D3DPRESENT_PARAMETERS p4 = pp;
        p4.BackBufferWidth = 1280;
        p4.BackBufferHeight = 720;
        IDirect3DDevice9 *dev = 0;
        if (SUCCEEDED(d3d->CreateDevice(D3DADAPTER_DEFAULT, D3DDEVTYPE_HAL, hwnd, D3DCREATE_SOFTWARE_VERTEXPROCESSING, &p4, &dev)) && dev) {
            IDirect3DTexture9 *tex = 0;
            if (SUCCEEDED(D3DCreateTextureStub(dev, &tex))) {
                dev->SetTexture(0, tex);
                dev->SetSamplerState(0, D3DSAMP_MINFILTER, D3DTEXF_LINEAR);
                dev->SetSamplerState(0, D3DSAMP_MAGFILTER, D3DTEXF_LINEAR);
            }
            dev->SetRenderState(D3DRS_LIGHTING, FALSE);
            dev->SetRenderState(D3DRS_CULLMODE, D3DCULL_NONE);
            dev->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE | D3DFVF_TEX1);
            struct VT { float x, y, z; DWORD c; float u, v; };
            VT quad[6] = {{0, 0, 0, 0xffffffff, 0, 0}, {1280, 0, 0, 0xffffffff, 4, 0}, {0, 720, 0, 0xffffffff, 0, 4},
                          {1280, 0, 0, 0xffffffff, 4, 0}, {1280, 720, 0, 0xffffffff, 4, 4}, {0, 720, 0, 0xffffffff, 0, 4}};
            D3DMATRIX ortho;
            ZeroMemory(&ortho, sizeof(ortho));
            ortho._11 = 2.0f / 1280.0f;
            ortho._22 = -2.0f / 720.0f;
            ortho._33 = 1.0f;
            ortho._44 = 1.0f;
            ortho._41 = -1.0f;
            ortho._42 = 1.0f;
            dev->SetTransform(D3DTS_PROJECTION, &ortho);
            D3DMATRIX idm;
            ZeroMemory(&idm, sizeof(idm));
            idm._11 = idm._22 = idm._33 = idm._44 = 1.0f;
            dev->SetTransform(D3DTS_VIEW, &idm);
            dev->SetTransform(D3DTS_WORLD, &idm);
            int passes[3] = {1, 8, 32};
            for (int p = 0; p < 3; p++) {
                int frames = 20;
                LARGE_INTEGER f, t0, t1;
                QueryPerformanceFrequency(&f);
                QueryPerformanceCounter(&t0);
                for (int fr = 0; fr < frames; fr++) {
                    dev->Clear(0, 0, D3DCLEAR_TARGET, D3DCOLOR_XRGB(10, 10, 10), 1.0f, 0);
                    dev->BeginScene();
                    for (int k = 0; k < passes[p]; k++)
                        dev->DrawPrimitiveUP(D3DPT_TRIANGLELIST, 2, quad, sizeof(VT));
                    dev->EndScene();
                    dev->Present(0, 0, 0, 0);
                }
                QueryPerformanceCounter(&t1);
                double sec = (double)(t1.QuadPart - t0.QuadPart) / (double)f.QuadPart;
                double mpx = (double)passes[p] * 1280.0 * 720.0 * frames / 1e6;
                printf("FILL %dx full-screen textured: %.1f fps, %.0f Mpix/s\n", passes[p], frames / sec, mpx / sec);
            }
            if (tex) tex->Release();
            dev->Release();
        } else printf("FILL: device FAIL\n");
    }

    d3d->Release();
    return 0;
}
