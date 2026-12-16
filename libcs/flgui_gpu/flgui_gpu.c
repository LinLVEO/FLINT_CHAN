#define COBJMACROS
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>
#include <d2d1.h>
#include <dwrite.h>
#include <stdint.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#define CIRCLE_MARK 0x43495243

static const GUID my_IID_ID2D1Factory = { 0x06152247, 0x6f50, 0x465a, { 0x92, 0x45, 0x11, 0x8b, 0xfd, 0x3b, 0x60, 0x07 } };
static const GUID my_IID_IDWriteFactory = { 0xb859ee5a, 0xd838, 0x4b5b, { 0xa2, 0xe8, 0x1a, 0xdc, 0x7d, 0x93, 0xdb, 0x48 } };

typedef struct {
    HWND hwnd;
    int w;
    int h;
    int tearing;
    ID3D11Device *dev;
    ID3D11DeviceContext *ctx;
    IDXGIFactory2 *fac2;
    IDXGISwapChain1 *swap;
    ID2D1Factory *d2f;
    ID2D1RenderTarget *rt;
    IDWriteFactory *dw;
} Gpu;

static Gpu G;

typedef struct {
    int bg, panel, btn, btn_hot, btn_down, border, box, track, fill, text, radius, shadow;
} Theme;
static Theme T;

static int sh_blur, sh_dx, sh_dy, sh_spread, sh_color, sh_strength;

#define FMT_N 32
typedef struct { HFONT hf; IDWriteTextFormat *f; } Fmt;
static Fmt g_fmt[FMT_N];
static int g_nfmt;

#define LC_N 512
typedef struct {
    HFONT hf;
    unsigned hash;
    int len;
    char *key;
    wchar_t *wt;
    IDWriteTextLayout *lay;
    unsigned age;
} LC;
static LC g_lc[LC_N];
static int g_nlc;
static unsigned g_lc_tick;

#define BR_N 256
typedef struct { int key; ID2D1SolidColorBrush *b; } Br;
static Br g_br[BR_N];
static int g_nbr;

#define GR_N 128
typedef struct {
    int mode, dir, c0, c1, c2, a0, a1, ca;
    int x, y, w, h;
    ID2D1Brush *b;
} Grad;
static Grad g_grad[GR_N];
static int g_ngrad;

static int clamp255(int v) { if (v < 0) { return 0; } if (v > 255) { return 255; } return v; }

static D2D1_COLOR_F colorf(int rgb, int alpha) {
    D2D1_COLOR_F c;
    c.r = (float)(rgb & 255) / 255.0f;
    c.g = (float)((rgb >> 8) & 255) / 255.0f;
    c.b = (float)((rgb >> 16) & 255) / 255.0f;
    c.a = (float)clamp255(alpha) / 255.0f;
    return c;
}

static D2D1_MATRIX_3X2_F m_identity(void) {
    D2D1_MATRIX_3X2_F m;
    m.m11 = 1.0f; m.m12 = 0.0f;
    m.m21 = 0.0f; m.m22 = 1.0f;
    m.dx = 0.0f; m.dy = 0.0f;
    return m;
}

static void clear_frame_caches(void) {
    int i;
    for (i = 0; i < g_nbr; i++) {
        if (g_br[i].b) { ((IUnknown *)g_br[i].b)->lpVtbl->Release((IUnknown *)g_br[i].b); }
        g_br[i].b = NULL;
    }
    g_nbr = 0;
    for (i = 0; i < g_ngrad; i++) {
        if (g_grad[i].b) { ((IUnknown *)g_grad[i].b)->lpVtbl->Release((IUnknown *)g_grad[i].b); }
        g_grad[i].b = NULL;
    }
    g_ngrad = 0;
}

static void clear_text_caches(void) {
    int i;
    for (i = 0; i < g_nlc; i++) {
        if (g_lc[i].lay) { g_lc[i].lay->lpVtbl->Release(g_lc[i].lay); }
        free(g_lc[i].key);
        free(g_lc[i].wt);
        memset(&g_lc[i], 0, sizeof(g_lc[i]));
    }
    g_nlc = 0;
    for (i = 0; i < g_nfmt; i++) {
        if (g_fmt[i].f) { g_fmt[i].f->lpVtbl->Release(g_fmt[i].f); }
        memset(&g_fmt[i], 0, sizeof(g_fmt[i]));
    }
    g_nfmt = 0;
}

static void drop_rt(void) {
    clear_frame_caches();
    if (G.rt) { ((IUnknown *)G.rt)->lpVtbl->Release((IUnknown *)G.rt); G.rt = NULL; }
}

static void cleanup_gpu(void) {
    drop_rt();
    clear_text_caches();
    if (G.swap) { G.swap->lpVtbl->Release(G.swap); G.swap = NULL; }
    if (G.fac2) { G.fac2->lpVtbl->Release(G.fac2); G.fac2 = NULL; }
    if (G.d2f) { ((IUnknown *)G.d2f)->lpVtbl->Release((IUnknown *)G.d2f); G.d2f = NULL; }
    if (G.dw) { G.dw->lpVtbl->Release(G.dw); G.dw = NULL; }
    if (G.ctx) { G.ctx->lpVtbl->Release(G.ctx); G.ctx = NULL; }
    if (G.dev) { G.dev->lpVtbl->Release(G.dev); G.dev = NULL; }
    G.w = 0; G.h = 0; G.tearing = 0;
}

static ID2D1SolidColorBrush *solid_brush(int rgb, int alpha) {
    int i;
    int key;
    D2D1_COLOR_F c;
    ID2D1SolidColorBrush *b = NULL;
    alpha = clamp255(alpha);
    if (alpha == 0) { return NULL; }
    key = (rgb & 0xFFFFFF) | (alpha << 24);
    for (i = 0; i < g_nbr; i++) {
        if (g_br[i].key == key) { return g_br[i].b; }
    }
    if (g_nbr >= BR_N) {
        clear_frame_caches();
    }
    c = colorf(rgb, alpha);
    if (FAILED(G.rt->lpVtbl->CreateSolidColorBrush(G.rt, &c, NULL, &b))) { return NULL; }
    g_br[g_nbr].key = key;
    g_br[g_nbr].b = b;
    g_nbr++;
    return b;
}

static int make_rt(void) {
    IDXGISurface *surf = NULL;
    D2D1_RENDER_TARGET_PROPERTIES rp;
    HRESULT hr;
    if (G.swap == NULL) { return 0; }
    if (G.rt != NULL) { drop_rt(); }
    hr = G.swap->lpVtbl->GetBuffer(G.swap, 0, &IID_IDXGISurface, (void **)&surf);
    if (FAILED(hr) || surf == NULL) { return 0; }
    memset(&rp, 0, sizeof(rp));
    rp.type = D2D1_RENDER_TARGET_TYPE_DEFAULT;
    rp.pixelFormat.format = DXGI_FORMAT_B8G8R8A8_UNORM;
    rp.pixelFormat.alphaMode = D2D1_ALPHA_MODE_PREMULTIPLIED;
    rp.dpiX = 96.0f;
    rp.dpiY = 96.0f;
    rp.usage = D2D1_RENDER_TARGET_USAGE_NONE;
    rp.minLevel = D2D1_FEATURE_LEVEL_DEFAULT;
    hr = G.d2f->lpVtbl->CreateDxgiSurfaceRenderTarget(G.d2f, surf, &rp, &G.rt);
    surf->lpVtbl->Release(surf);
    if (FAILED(hr) || G.rt == NULL) { return 0; }
    G.rt->lpVtbl->SetAntialiasMode(G.rt, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
    G.rt->lpVtbl->SetTextAntialiasMode(G.rt, D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    return 1;
}

__declspec(dllexport) int fgpu_init(void *hwnd, int w, int h) {
    HRESULT hr;
    D3D_FEATURE_LEVEL fl;
    D3D_FEATURE_LEVEL fls[3] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0 };
    IDXGIDevice *dxdev = NULL;
    IDXGIAdapter *adapter = NULL;
    DXGI_SWAP_CHAIN_DESC1 sd;
    if (hwnd == NULL || w < 1 || h < 1) { return -1; }
    cleanup_gpu();
    G.hwnd = (HWND)hwnd;
    G.w = w;
    G.h = h;
    hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_HARDWARE, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                           fls, 3, D3D11_SDK_VERSION, &G.dev, &fl, &G.ctx);
    if (FAILED(hr)) {
        hr = D3D11CreateDevice(NULL, D3D_DRIVER_TYPE_WARP, NULL, D3D11_CREATE_DEVICE_BGRA_SUPPORT,
                               fls, 3, D3D11_SDK_VERSION, &G.dev, &fl, &G.ctx);
    }
    if (FAILED(hr) || G.dev == NULL) { cleanup_gpu(); return (int)hr; }
    hr = G.dev->lpVtbl->QueryInterface(G.dev, &IID_IDXGIDevice, (void **)&dxdev);
    if (FAILED(hr)) { cleanup_gpu(); return (int)hr; }
    hr = dxdev->lpVtbl->GetAdapter(dxdev, &adapter);
    if (FAILED(hr)) { dxdev->lpVtbl->Release(dxdev); cleanup_gpu(); return (int)hr; }
    hr = adapter->lpVtbl->GetParent(adapter, &IID_IDXGIFactory2, (void **)&G.fac2);
    dxdev->lpVtbl->Release(dxdev);
    adapter->lpVtbl->Release(adapter);
    if (FAILED(hr) || G.fac2 == NULL) { cleanup_gpu(); return (int)hr; }
    memset(&sd, 0, sizeof(sd));
    sd.Width = (UINT)w;
    sd.Height = (UINT)h;
    sd.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = 2;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING;
    hr = G.fac2->lpVtbl->CreateSwapChainForHwnd(G.fac2, (IUnknown *)G.dev, G.hwnd, &sd, NULL, NULL, &G.swap);
    if (SUCCEEDED(hr)) {
        G.tearing = 1;
    } else {
        sd.Flags = 0;
        hr = G.fac2->lpVtbl->CreateSwapChainForHwnd(G.fac2, (IUnknown *)G.dev, G.hwnd, &sd, NULL, NULL, &G.swap);
        G.tearing = 0;
    }
    if (FAILED(hr) || G.swap == NULL) { cleanup_gpu(); return (int)hr; }
    hr = D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &my_IID_ID2D1Factory, NULL, (void **)&G.d2f);
    if (FAILED(hr) || G.d2f == NULL) { cleanup_gpu(); return (int)hr; }
    hr = DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, &my_IID_IDWriteFactory, (IUnknown **)&G.dw);
    if (FAILED(hr) || G.dw == NULL) { cleanup_gpu(); return (int)hr; }
    if (make_rt() == 0) { cleanup_gpu(); return -2; }
    return 0;
}

__declspec(dllexport) int fgpu_resize(int w, int h) {
    HRESULT hr;
    if (w < 1 || h < 1) { return 0; }
    if (G.swap == NULL) { return -1; }
    if (w == G.w && h == G.h && G.rt != NULL) { return 0; }
    drop_rt();
    hr = G.swap->lpVtbl->ResizeBuffers(G.swap, 0, (UINT)w, (UINT)h, DXGI_FORMAT_UNKNOWN,
                                       G.tearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0);
    if (FAILED(hr)) { return (int)hr; }
    G.w = w;
    G.h = h;
    if (make_rt() == 0) { return -3; }
    return 0;
}

__declspec(dllexport) int fgpu_theme(int bg, int panel, int btn, int btn_hot, int btn_down,
                                     int border, int box, int track, int fill, int text,
                                     int radius, int shadow) {
    T.bg = bg; T.panel = panel; T.btn = btn; T.btn_hot = btn_hot; T.btn_down = btn_down;
    T.border = border; T.box = box; T.track = track; T.fill = fill; T.text = text;
    T.radius = radius; T.shadow = shadow;
    return 0;
}

__declspec(dllexport) int fgpu_shadow(int blur, int dx, int dy, int spread, int color, int strength) {
    sh_blur = blur; sh_dx = dx; sh_dy = dy; sh_spread = spread; sh_color = color; sh_strength = strength;
    return 0;
}

static HFONT g_fbase;
static HFONT g_ftier[2];

__declspec(dllexport) int fgpu_fonts(void *hf, void *ft0, void *ft2) {
    g_fbase = (HFONT)hf;
    g_ftier[0] = (HFONT)ft0;
    g_ftier[1] = (HFONT)ft2;
    return 0;
}

static int gdi_text_width(HFONT hf, const wchar_t *s, int n) {
    HDC scr = GetDC(NULL);
    HDC mem;
    HGDIOBJ old;
    SIZE sz;
    int w = 0;
    if (scr == NULL) { return 0; }
    mem = CreateCompatibleDC(scr);
    if (mem != NULL) {
        old = SelectObject(mem, hf);
        if (GetTextExtentPoint32W(mem, s, n, &sz)) { w = sz.cx; }
        SelectObject(mem, old);
        DeleteDC(mem);
    }
    ReleaseDC(NULL, scr);
    return w;
}

static IDWriteTextFormat *font_format(HFONT hf) {
    int i;
    LOGFONTW lf;
    wchar_t face[LF_FACESIZE + 2];
    int px;
    int weight;
    float fpx;
    IDWriteTextFormat *f = NULL;
    if (hf == NULL || G.dw == NULL) { return NULL; }
    for (i = 0; i < g_nfmt; i++) {
        if (g_fmt[i].hf == hf) { return g_fmt[i].f; }
    }
    memset(&lf, 0, sizeof(lf));
    if (GetObjectW(hf, sizeof(lf), &lf) == 0) { return NULL; }
    wcsncpy(face, lf.lfFaceName, LF_FACESIZE);
    face[LF_FACESIZE] = 0;
    if (face[0] == 0) { wcsncpy(face, L"Segoe UI", LF_FACESIZE); face[LF_FACESIZE] = 0; }
    px = lf.lfHeight;
    if (px > 0) { fpx = (float)px * 0.8f; }
    else { fpx = (float)(-px); }
    if (fpx < 4.0f) { fpx = 4.0f; }
    weight = lf.lfWeight;
    if (weight < 100) { weight = 400; }
    {
        IDWriteTextFormat *tmp = NULL;
        static const wchar_t cal[] = L"Remember me";
        int gw = gdi_text_width(hf, cal, 11);
        if (gw > 0 && SUCCEEDED(G.dw->lpVtbl->CreateTextFormat(G.dw, face, NULL, (DWRITE_FONT_WEIGHT)weight,
                DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, fpx, L"", &tmp))) {
            IDWriteTextLayout *tl = NULL;
            tmp->lpVtbl->SetWordWrapping(tmp, DWRITE_WORD_WRAPPING_NO_WRAP);
            if (SUCCEEDED(G.dw->lpVtbl->CreateTextLayout(G.dw, cal, 11, tmp, 4096.0f, 4096.0f, &tl)) && tl != NULL) {
                DWRITE_TEXT_METRICS m;
                memset(&m, 0, sizeof(m));
                tl->lpVtbl->GetMetrics(tl, &m);
                if (m.width > 0.1f) {
                    float ratio = (float)gw / m.width;
                    if (ratio > 0.4f && ratio < 2.0f) { fpx *= ratio; }
                }
                ((IUnknown *)tl)->lpVtbl->Release((IUnknown *)tl);
            }
            ((IUnknown *)tmp)->lpVtbl->Release((IUnknown *)tmp);
        }
    }
    if (fpx < 4.0f) { fpx = 4.0f; }
    if (fpx > 512.0f) { fpx = 512.0f; }
    if (FAILED(G.dw->lpVtbl->CreateTextFormat(G.dw, face, NULL, (DWRITE_FONT_WEIGHT)weight,
                                              DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL,
                                              fpx, L"", &f))) {
        return NULL;
    }
    f->lpVtbl->SetWordWrapping(f, DWRITE_WORD_WRAPPING_NO_WRAP);
    f->lpVtbl->SetTextAlignment(f, DWRITE_TEXT_ALIGNMENT_LEADING);
    f->lpVtbl->SetParagraphAlignment(f, DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
    if (g_nfmt >= FMT_N) {
        clear_text_caches();
    }
    g_fmt[g_nfmt].hf = hf;
    g_fmt[g_nfmt].f = f;
    g_nfmt++;
    return f;
}

static unsigned hash_bytes(const char *s, int n) {
    unsigned h = 2166136261u;
    int i;
    for (i = 0; i < n; i++) { h ^= (unsigned char)s[i]; h *= 16777619u; }
    return h;
}

static IDWriteTextLayout *layout_for(HFONT hf, const char *text, int len) {
    int i;
    int slot;
    unsigned hash;
    unsigned oldest;
    IDWriteTextFormat *fmt;
    int wn;
    wchar_t *wt;
    IDWriteTextLayout *lay = NULL;
    if (hf == NULL || text == NULL || len <= 0 || G.dw == NULL) { return NULL; }
    hash = hash_bytes(text, len);
    for (i = 0; i < g_nlc; i++) {
        if (g_lc[i].hf == hf && g_lc[i].len == len && g_lc[i].hash == hash &&
            memcmp(g_lc[i].key, text, (size_t)len) == 0) {
            g_lc[i].age = ++g_lc_tick;
            return g_lc[i].lay;
        }
    }
    fmt = font_format(hf);
    if (fmt == NULL) { return NULL; }
    wn = MultiByteToWideChar(CP_UTF8, 0, text, len, NULL, 0);
    if (wn <= 0) {
        wn = MultiByteToWideChar(CP_ACP, 0, text, len, NULL, 0);
    }
    if (wn <= 0) { return NULL; }
    wt = (wchar_t *)malloc((size_t)(wn + 1) * sizeof(wchar_t));
    if (wt == NULL) { return NULL; }
    if (MultiByteToWideChar(CP_UTF8, 0, text, len, wt, wn) <= 0) {
        if (MultiByteToWideChar(CP_ACP, 0, text, len, wt, wn) <= 0) {
            free(wt);
            return NULL;
        }
    }
    wt[wn] = 0;
    if (FAILED(G.dw->lpVtbl->CreateTextLayout(G.dw, wt, (UINT32)wn, fmt, 4096.0f, 4096.0f, &lay)) ||
        lay == NULL) {
        free(wt);
        return NULL;
    }
    if (g_nlc >= LC_N) {
        slot = 0;
        oldest = g_lc[0].age;
        for (i = 1; i < LC_N; i++) {
            if (g_lc[i].age < oldest) { oldest = g_lc[i].age; slot = i; }
        }
        if (g_lc[slot].lay) { g_lc[slot].lay->lpVtbl->Release(g_lc[slot].lay); }
        free(g_lc[slot].key);
        free(g_lc[slot].wt);
        memset(&g_lc[slot], 0, sizeof(g_lc[slot]));
    } else {
        slot = g_nlc;
        g_nlc++;
    }
    g_lc[slot].key = (char *)malloc((size_t)len);
    if (g_lc[slot].key == NULL) {
        ((IUnknown *)lay)->lpVtbl->Release((IUnknown *)lay);
        free(wt);
        return NULL;
    }
    memcpy(g_lc[slot].key, text, (size_t)len);
    g_lc[slot].hf = hf;
    g_lc[slot].hash = hash;
    g_lc[slot].len = len;
    g_lc[slot].wt = wt;
    g_lc[slot].lay = lay;
    g_lc[slot].age = ++g_lc_tick;
    return lay;
}

static void draw_text(int x, int y, int rgb, int alpha, HFONT hf, const char *text, int len) {
    IDWriteTextLayout *lay;
    ID2D1SolidColorBrush *br;
    D2D1_POINT_2F pt;
    if (alpha <= 0 || text == NULL || len <= 0) { return; }
    lay = layout_for(hf, text, len);
    if (lay == NULL) { return; }
    br = solid_brush(rgb, alpha);
    if (br == NULL) { return; }
    pt.x = (float)x;
    pt.y = (float)y;
    G.rt->lpVtbl->DrawTextLayout(G.rt, pt, lay, (ID2D1Brush *)br, D2D1_DRAW_TEXT_OPTIONS_NONE);
}

static int box_radius(int k, int w, int h) {
    int r = T.radius;
    if (r <= 0) { return 0; }
    if (k == 1 || k == 2 || k == 3 || k == 4 || k == 9 || k == 12 || k == 13 || k == 14) {
        if (r > 8) { r = 8; }
        if (r > w / 2) { r = w / 2; }
        if (r > h / 2) { r = h / 2; }
        if (r < 0) { r = 0; }
        return r;
    }
    return 0;
}

static int kind_color(int k) {
    if (k == 2) { return T.btn; }
    if (k == 3) { return T.btn_hot; }
    if (k == 4) { return T.btn_down; }
    if (k == 8) { return T.border; }
    if (k == 9) { return T.box; }
    if (k == 10) { return T.border; }
    if (k == 11) { return T.track; }
    if (k == 12) { return T.fill; }
    if (k == 13) { return T.btn; }
    if (k == 14) { return T.btn; }
    if (k == 15) { return T.text; }
    return T.panel;
}

static int kind_border(int k) {
    return (k == 2 || k == 3 || k == 4 || k == 14) ? 1 : 0;
}

static void fill_round_rect(ID2D1Brush *b, int x, int y, int w, int h, int r) {
    D2D1_RECT_F rc;
    D2D1_ROUNDED_RECT rr;
    rc.left = (float)x; rc.top = (float)y; rc.right = (float)(x + w); rc.bottom = (float)(y + h);
    if (r <= 0) {
        G.rt->lpVtbl->FillRectangle(G.rt, &rc, b);
    } else {
        rr.rect = rc;
        rr.radiusX = (float)r;
        rr.radiusY = (float)r;
        G.rt->lpVtbl->FillRoundedRectangle(G.rt, &rr, b);
    }
}

static void stroke_round_rect(ID2D1Brush *b, int x, int y, int w, int h, int r, float width) {
    D2D1_RECT_F rc;
    D2D1_ROUNDED_RECT rr;
    rc.left = (float)x + 0.5f;
    rc.top = (float)y + 0.5f;
    rc.right = (float)(x + w) - 0.5f;
    rc.bottom = (float)(y + h) - 0.5f;
    if (rc.right <= rc.left || rc.bottom <= rc.top) { return; }
    if (r <= 0) {
        G.rt->lpVtbl->DrawRectangle(G.rt, &rc, b, width, NULL);
    } else {
        rr.rect = rc;
        rr.radiusX = (float)r > 0.5f ? (float)r - 0.5f : 0.0f;
        rr.radiusY = rr.radiusX;
        G.rt->lpVtbl->DrawRoundedRectangle(G.rt, &rr, b, width, NULL);
    }
}

static void draw_shadow(int x, int y, int w, int h, int a) {
    int i;
    int grow;
    int al;
    int radius;
    int weights[4] = { 5, 10, 20, 35 };
    ID2D1SolidColorBrush *b;
    if (sh_blur <= 0 || sh_strength <= 0 || a <= 0) { return; }
    if (sh_blur > 24) { sh_blur = 24; }
    if (sh_spread < 0) { sh_spread = 0; }
    if (sh_spread > 16) { sh_spread = 16; }
    for (i = 3; i >= 0; i--) {
        grow = sh_spread + (sh_blur * i) / 4;
        al = sh_strength * weights[i] / 100;
        al = al * a / 255;
        if (al <= 0) { continue; }
        b = solid_brush(sh_color, al);
        if (b == NULL) { continue; }
        radius = T.radius;
        if (radius > 8) { radius = 8; }
        radius = radius + grow;
        fill_round_rect((ID2D1Brush *)b, x + sh_dx - grow, y + sh_dy - grow,
                        w + grow * 2, h + grow * 2, radius);
    }
}

static void draw_disc(int x, int y, int w, int h, int rgb, int a, int ring) {
    D2D1_ELLIPSE el;
    ID2D1SolidColorBrush *b;
    if (a <= 0 || w <= 0 || h <= 0) { return; }
    b = solid_brush(rgb, a);
    if (b == NULL) { return; }
    el.point.x = (float)x + (float)w / 2.0f;
    el.point.y = (float)y + (float)h / 2.0f;
    if (ring) {
        el.radiusX = (float)w / 2.0f - 0.5f;
        el.radiusY = (float)h / 2.0f - 0.5f;
        if (el.radiusX > 0.0f && el.radiusY > 0.0f) {
            G.rt->lpVtbl->DrawEllipse(G.rt, &el, (ID2D1Brush *)b, 1.0f, NULL);
        }
    } else {
        el.radiusX = (float)w / 2.0f;
        el.radiusY = (float)h / 2.0f;
        G.rt->lpVtbl->FillEllipse(G.rt, &el, (ID2D1Brush *)b);
    }
}

static void draw_line(int x0, int y0, int x1, int y1, int rgb, int width, int a) {
    ID2D1SolidColorBrush *b;
    D2D1_POINT_2F p0, p1;
    if (a <= 0 || width <= 0) { return; }
    b = solid_brush(rgb, a);
    if (b == NULL) { return; }
    p0.x = (float)x0; p0.y = (float)y0;
    p1.x = (float)x1; p1.y = (float)y1;
    G.rt->lpVtbl->DrawLine(G.rt, p0, p1, (ID2D1Brush *)b, (float)width, NULL);
}

static void draw_box(int k, int x, int y, int w, int h, int col, int a, int circle) {
    int r;
    int rgb;
    ID2D1SolidColorBrush *b;
    if (a <= 0 || w <= 0 || h <= 0) { return; }
    if ((k == 8 || k == 9) && circle) {
        draw_disc(x, y, w, h, k == 8 ? T.border : T.box, a, k == 8);
        return;
    }
    if (k == 1) { draw_shadow(x, y, w, h, a); }
    r = box_radius(k, w, h);
    rgb = kind_color(k);
    b = solid_brush(rgb, a);
    if (b == NULL) { return; }
    fill_round_rect((ID2D1Brush *)b, x, y, w, h, r);
    if (kind_border(k) && r > 0) {
        b = solid_brush(T.border, a);
        if (b != NULL) { stroke_round_rect((ID2D1Brush *)b, x, y, w, h, r, 1.0f); }
    }
}

static ID2D1Brush *gradient_brush(int i, int alpha, const int *fx, const int *x,
                                  const int *y, const int *w, const int *h) {
    int mode = fx[i * 8];
    int dir = fx[i * 8 + 1];
    int c0 = fx[i * 8 + 2];
    int c1 = fx[i * 8 + 3];
    int c2 = fx[i * 8 + 4];
    int a0 = fx[i * 8 + 5];
    int a1 = fx[i * 8 + 6];
    int gx = x[i], gy = y[i], gw = w[i], gh = h[i];
    int j;
    Grad *g;
    D2D1_GRADIENT_STOP st[3];
    ID2D1GradientStopCollection *gsc = NULL;
    UINT32 nst;
    HRESULT hr;
    if (a0 == 0 && a1 == 0) { a0 = 255; a1 = 255; }
    if (alpha <= 0 || gw <= 0 || gh <= 0) { return NULL; }
    for (j = 0; j < g_ngrad; j++) {
        g = &g_grad[j];
        if (g->mode == mode && g->dir == dir && g->c0 == c0 && g->c1 == c1 && g->c2 == c2 &&
            g->a0 == a0 && g->a1 == a1 && g->ca == alpha && g->x == gx && g->y == gy &&
            g->w == gw && g->h == gh) {
            return g->b;
        }
    }
    if (g_ngrad >= GR_N) { clear_frame_caches(); }
    st[0].position = 0.0f;
    st[0].color = colorf(c0, a0 * alpha / 255);
    if (mode == 2) {
        st[1].position = 0.5f;
        st[1].color = colorf(c2, ((a0 + a1) / 2) * alpha / 255);
        st[2].position = 1.0f;
        st[2].color = colorf(c1, a1 * alpha / 255);
        nst = 3;
    } else {
        st[1].position = 1.0f;
        st[1].color = colorf(c1, a1 * alpha / 255);
        nst = 2;
    }
    hr = G.rt->lpVtbl->CreateGradientStopCollection(G.rt, st, nst, D2D1_GAMMA_1_0,
                                                    D2D1_EXTEND_MODE_CLAMP, &gsc);
    if (FAILED(hr) || gsc == NULL) { return NULL; }
    if (mode == 3) {
        D2D1_RADIAL_GRADIENT_BRUSH_PROPERTIES rp;
        ID2D1RadialGradientBrush *rb = NULL;
        float cx = (float)gx + (float)gw / 2.0f;
        float cy = (float)gy + (float)gh / 2.0f;
        rp.center.x = cx;
        rp.center.y = cy;
        rp.gradientOriginOffset.x = 0.0f;
        rp.gradientOriginOffset.y = 0.0f;
        rp.radiusX = 0.5f * (float)gw + 0.5f * (float)gh;
        rp.radiusY = rp.radiusX;
        hr = G.rt->lpVtbl->CreateRadialGradientBrush(G.rt, &rp, NULL, gsc, &rb);
        ((IUnknown *)gsc)->lpVtbl->Release((IUnknown *)gsc);
        if (FAILED(hr) || rb == NULL) { return NULL; }
        g = &g_grad[g_ngrad];
        g->b = (ID2D1Brush *)rb;
    } else {
        D2D1_LINEAR_GRADIENT_BRUSH_PROPERTIES lp;
        ID2D1LinearGradientBrush *lb = NULL;
        float x0 = (float)gx, y0 = (float)gy;
        float x1 = (float)(gx + gw), y1 = (float)(gy + gh);
        if (dir == 0) { lp.startPoint.x = x0; lp.startPoint.y = y0; lp.endPoint.x = x1; lp.endPoint.y = y0; }
        else if (dir == 1) { lp.startPoint.x = x0; lp.startPoint.y = y0; lp.endPoint.x = x0; lp.endPoint.y = y1; }
        else if (dir == 2) { lp.startPoint.x = x0; lp.startPoint.y = y0; lp.endPoint.x = x1; lp.endPoint.y = y1; }
        else { lp.startPoint.x = x1; lp.startPoint.y = y0; lp.endPoint.x = x0; lp.endPoint.y = y1; }
        hr = G.rt->lpVtbl->CreateLinearGradientBrush(G.rt, &lp, NULL, gsc, &lb);
        ((IUnknown *)gsc)->lpVtbl->Release((IUnknown *)gsc);
        if (FAILED(hr) || lb == NULL) { return NULL; }
        g = &g_grad[g_ngrad];
        g->b = (ID2D1Brush *)lb;
    }
    g->mode = mode; g->dir = dir; g->c0 = c0; g->c1 = c1; g->c2 = c2;
    g->a0 = a0; g->a1 = a1; g->ca = alpha;
    g->x = gx; g->y = gy; g->w = gw; g->h = gh;
    g_ngrad++;
    return g->b;
}

static void draw_gradient(int i, int alpha, const int *kind, const int *x, const int *y,
                          const int *w, const int *h, const int *fx) {
    ID2D1Brush *b;
    int r;
    if (alpha <= 0 || w[i] <= 0 || h[i] <= 0) { return; }
    b = gradient_brush(i, alpha, fx, x, y, w, h);
    if (b == NULL) { return; }
    r = box_radius(kind[i], w[i], h[i]);
    fill_round_rect(b, x[i], y[i], w[i], h[i], r);
}

static int find_group_end(const int *fx, int n, int start) {
    int depth = 0;
    int j;
    for (j = start; j < n; j++) {
        if (fx[j * 8] == 7) { depth++; }
        if (fx[j * 8] == 8) {
            depth--;
            if (depth == 0) { return j; }
        }
    }
    return -1;
}

__declspec(dllexport) int fgpu_frame(const int *kind, const int *x, const int *y, const int *w,
                                     const int *h, const int *toff, const int *tlen, const int *col,
                                     const int *alpha, const int *fx, const char *text, int n) {
    int i;
    int k;
    int a;
    int fm;
    int tier = 1;
    HFONT cur_font = g_fbase;
    int layer_stack[8];
    int layer_depth = 0;
    int layer_alpha = 255;
    int clip_depth = 0;
    int pxf = 0, ptx = 0, pty = 0, psx = 256, psy = 256, prot = 0;
    int xform_stack = 0;
    D2D1_MATRIX_3X2_F xform_old[4];
    int xform_clip[4];
    D2D1_COLOR_F bg;
    HRESULT hr = S_OK;
    if (G.rt == NULL) { if (make_rt() == 0) { return -1; } }
    if (n < 0) { n = 0; }
    if (n > 256) { n = 256; }
    G.rt->lpVtbl->BeginDraw(G.rt);
    bg = colorf(T.bg, 255);
    G.rt->lpVtbl->Clear(G.rt, &bg);
    for (i = 0; i < n; i++) {
        k = kind[i];
        a = alpha[i];
        fm = fx[i * 8];
        if (layer_depth > 0) {
            if (layer_alpha > 0) { a = a * 255 / layer_alpha; } else { a = 255; }
            if (a > 255) { a = 255; }
        }
        if (k == 22 || k == 23) {
            tier = w[i];
            if (tier < 0 || tier > 2) { tier = 1; }
            cur_font = g_fbase;
            if (tier == 0 && g_ftier[0] != NULL) { cur_font = g_ftier[0]; }
            if (tier == 2 && g_ftier[1] != NULL) { cur_font = g_ftier[1]; }
            continue;
        }
        if (fm == 6) {
            pxf = 1;
            ptx = fx[i * 8 + 2];
            pty = fx[i * 8 + 3];
            psx = fx[i * 8 + 4];
            psy = fx[i * 8 + 5];
            prot = fx[i * 8 + 6];
            continue;
        }
        if (fm == 7) {
            int j = find_group_end(fx, n, i);
            int bx0 = 0, by0 = 0, bx1 = 0, by1 = 0, any = 0, q;
            if (j < 0) { continue; }
            if (pxf == 0) { psx = 256; psy = 256; ptx = 0; pty = 0; prot = 0; }
            for (q = i + 1; q < j; q++) {
                int qf = fx[q * 8];
                int qk = kind[q];
                if (qk < 20 && qf != 4 && qf != 5 && qf != 6 && qf != 7 && qf != 8) {
                    int ax0 = x[q], ay0 = y[q], ax1 = x[q] + w[q], ay1 = y[q] + h[q];
                    if (any == 0) { bx0 = ax0; by0 = ay0; bx1 = ax1; by1 = ay1; any = 1; }
                    else {
                        if (ax0 < bx0) { bx0 = ax0; }
                        if (ay0 < by0) { by0 = ay0; }
                        if (ax1 > bx1) { bx1 = ax1; }
                        if (ay1 > by1) { by1 = ay1; }
                    }
                }
            }
            if (any == 0) { i = j; continue; }
            {
                int gx0 = x[i], gy0 = y[i], gx1 = gx0 + w[i], gy1 = gy0 + h[i];
                if (bx0 < gx0) { bx0 = gx0; }
                if (by0 < gy0) { by0 = gy0; }
                if (bx1 > gx1) { bx1 = gx1; }
                if (by1 > gy1) { by1 = gy1; }
                if (bx0 < 0) { bx0 = 0; }
                if (by0 < 0) { by0 = 0; }
                if (bx1 > G.w) { bx1 = G.w; }
                if (by1 > G.h) { by1 = G.h; }
                if (bx1 <= bx0 || by1 <= by0) { i = j; continue; }
                if (xform_stack < 4) {
                    D2D1_MATRIX_3X2_F m;
                    float c, s, sx, sy, cx, cy, fr;
                    D2D1_RECT_F clip;
                    xform_clip[xform_stack] = 0;
                    if (w[i] > 0 && h[i] > 0) {
                        clip.left = (float)gx0; clip.top = (float)gy0;
                        clip.right = (float)gx1; clip.bottom = (float)gy1;
                        G.rt->lpVtbl->PushAxisAlignedClip(G.rt, &clip, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                        xform_clip[xform_stack] = 1;
                    }
                    G.rt->lpVtbl->GetTransform(G.rt, &xform_old[xform_stack]);
                    if (psx <= 0) { psx = 256; }
                    if (psy <= 0) { psy = 256; }
                    sx = (float)psx / 256.0f;
                    sy = (float)psy / 256.0f;
                    cx = (float)(bx0 + bx1) / 2.0f;
                    cy = (float)(by0 + by1) / 2.0f;
                    fr = (float)prot * 3.14159265358979f / 180.0f;
                    c = (float)cos(fr); s = (float)sin(fr);
                    m.m11 = sx * c; m.m21 = -sy * s;
                    m.m12 = sx * s; m.m22 = sy * c;
                    m.dx = cx - (cx * m.m11 + cy * m.m21) + (float)ptx;
                    m.dy = cy - (cx * m.m12 + cy * m.m22) + (float)pty;
                    G.rt->lpVtbl->SetTransform(G.rt, &m);
                    xform_stack++;
                }
            }
            continue;
        }
        if (fm == 8) {
            if (xform_stack > 0) {
                xform_stack--;
                G.rt->lpVtbl->SetTransform(G.rt, &xform_old[xform_stack]);
                if (xform_clip[xform_stack]) { G.rt->lpVtbl->PopAxisAlignedClip(G.rt); }
            }
            pxf = 0;
            continue;
        }
        if (fm == 4) { continue; }
        if (fm == 5) {
            draw_line(x[i], y[i], x[i] + w[i] - 1, y[i] + h[i] - 1, fx[i * 8 + 2], fx[i * 8 + 3], a);
            continue;
        }
        if (fm >= 1 && fm <= 3) {
            draw_gradient(i, a, kind, x, y, w, h, fx);
            continue;
        }
        if (k == 5) {
            if (a > 0) {
                draw_text(x[i], y[i], col[i] != 0 ? col[i] : T.text, a, cur_font, text + toff[i], tlen[i]);
            }
            continue;
        }
        if (k == 6) {
            D2D1_RECT_F rc;
            rc.left = (float)x[i]; rc.top = (float)y[i];
            rc.right = (float)(x[i] + w[i]); rc.bottom = (float)(y[i] + h[i]);
            if (rc.right > rc.left && rc.bottom > rc.top) {
                G.rt->lpVtbl->PushAxisAlignedClip(G.rt, &rc, D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
                clip_depth++;
            }
            continue;
        }
        if (k == 7) {
            if (clip_depth > 0) { G.rt->lpVtbl->PopAxisAlignedClip(G.rt); clip_depth--; }
            continue;
        }
        if (k == 20) {
            if (layer_depth < 8) {
                D2D1_LAYER_PARAMETERS lp;
                memset(&lp, 0, sizeof(lp));
                lp.contentBounds.left = -1000000.0f;
                lp.contentBounds.top = -1000000.0f;
                lp.contentBounds.right = 1000000.0f;
                lp.contentBounds.bottom = 1000000.0f;
                lp.opacity = (float)clamp255(a) / 255.0f;
                lp.maskAntialiasMode = D2D1_ANTIALIAS_MODE_PER_PRIMITIVE;
                lp.maskTransform = m_identity();
                lp.layerOptions = D2D1_LAYER_OPTIONS_NONE;
                G.rt->lpVtbl->PushLayer(G.rt, &lp, NULL);
                layer_stack[layer_depth] = a;
                layer_alpha = a;
                layer_depth++;
            }
            continue;
        }
        if (k == 21) {
            if (layer_depth > 0) {
                G.rt->lpVtbl->PopLayer(G.rt);
                layer_depth--;
                layer_alpha = layer_depth > 0 ? layer_stack[layer_depth - 1] : 255;
            }
            continue;
        }
        if (k < 1 || k > 15) { continue; }
        draw_box(k, x[i], y[i], w[i], h[i], col[i], a, col[i] == CIRCLE_MARK);
    }
    while (xform_stack > 0) {
        xform_stack--;
        G.rt->lpVtbl->SetTransform(G.rt, &xform_old[xform_stack]);
        if (xform_clip[xform_stack]) { G.rt->lpVtbl->PopAxisAlignedClip(G.rt); }
    }
    while (layer_depth > 0) { G.rt->lpVtbl->PopLayer(G.rt); layer_depth--; }
    while (clip_depth > 0) { G.rt->lpVtbl->PopAxisAlignedClip(G.rt); clip_depth--; }
    hr = G.rt->lpVtbl->EndDraw(G.rt, NULL, NULL);
    if (hr == D2DERR_RECREATE_TARGET) { drop_rt(); return 0; }
    if (FAILED(hr)) { return (int)hr; }
    return 0;
}

__declspec(dllexport) int fgpu_present(void) {
    HRESULT hr;
    if (G.swap == NULL) { return -1; }
    hr = G.swap->lpVtbl->Present(G.swap, 0, G.tearing ? DXGI_PRESENT_ALLOW_TEARING : 0);
    if (FAILED(hr) && G.tearing) {
        G.tearing = 0;
        hr = G.swap->lpVtbl->Present(G.swap, 0, 0);
    }
    return FAILED(hr) ? (int)hr : 0;
}


__declspec(dllexport) int fgpu_frame_ex(const int *kind, const int *x, const int *y, const int *w,
                                        const int *h, const int *toff, const int *tlen, const int *col,
                                        const int *alpha, const int *fx, const char *text, int n,
                                        const int *cfg, void *hf, void *ft0, void *ft2) {
    RECT cr;
    int cw;
    int ch;
    int hr;
    if (cfg != NULL) {
        T.bg = cfg[0]; T.panel = cfg[1]; T.btn = cfg[2]; T.btn_hot = cfg[3]; T.btn_down = cfg[4];
        T.border = cfg[5]; T.box = cfg[6]; T.track = cfg[7]; T.fill = cfg[8]; T.text = cfg[9];
        T.radius = cfg[10]; T.shadow = cfg[11];
        sh_blur = cfg[12]; sh_dx = cfg[13]; sh_dy = cfg[14]; sh_spread = cfg[15];
        sh_color = cfg[16]; sh_strength = cfg[17];
    }
    g_fbase = (HFONT)hf;
    g_ftier[0] = (HFONT)ft0;
    g_ftier[1] = (HFONT)ft2;
    if (G.hwnd != NULL && G.swap != NULL) {
        memset(&cr, 0, sizeof(cr));
        if (GetClientRect(G.hwnd, &cr)) {
            cw = (int)(cr.right - cr.left);
            ch = (int)(cr.bottom - cr.top);
            if (cw > 0 && ch > 0 && (cw != G.w || ch != G.h)) {
                fgpu_resize(cw, ch);
            }
        }
    }
    hr = fgpu_frame(kind, x, y, w, h, toff, tlen, col, alpha, fx, text, n);
    if (hr != 0) { return hr; }
    return fgpu_present();
}

