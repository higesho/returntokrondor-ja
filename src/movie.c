/* ムービーの字幕。RtkMovie.dll は DirectShow で親窓の中の子窓に映すだけなので、
   文字の形に切り抜いた子窓をその上に重ねる。時刻は IMediaPosition から取る（一時停止・遅れにも合う） */
#define CINTERFACE
#define COBJMACROS
#include "rkjp.h"
#include <initguid.h>
#include <control.h>
#include <stdio.h>
#include <stdlib.h>
DEFINE_GUID(I_MediaControl, 0x56a868b1, 0x0ad4, 0x11ce, 0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70);
DEFINE_GUID(I_MediaPosition, 0x56a868b2, 0x0ad4, 0x11ce, 0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70);
DEFINE_GUID(I_VideoWindow, 0x56a868b4, 0x0ad4, 0x11ce, 0xb0, 0x3a, 0x00, 0x20, 0xaf, 0x0b, 0xa7, 0x70);
typedef struct { char f[32]; double a, b; wchar_t *t; } MS;
static MS g_ms[128]; static int g_mn, g_cur = -1, g_off, g_w, g_h; static char g_file[64];
static HWND g_sw, g_par; static HDC g_dc; static HBITMAP g_bm; static uint32_t *g_px;
static IMediaPosition *g_pos; static IMediaControl *g_mc;

static LRESULT CALLBACK wp(HWND h, UINT m, WPARAM w, LPARAM l)
{
    if (m == WM_PAINT) { PAINTSTRUCT p; HDC d = BeginPaint(h, &p); if (g_dc) BitBlt(d, 0, 0, g_w, g_h, g_dc, 0, 0, SRCCOPY); EndPaint(h, &p); return 0; }
    if (m == WM_ERASEBKGND) return 1; if (m == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(h, m, w, l);
}
static void end(void)
{
    if (g_sw) DestroyWindow(g_sw); g_sw = 0; if (g_dc) DeleteDC(g_dc); g_dc = 0; if (g_bm) DeleteObject(g_bm); g_bm = 0;
    if (g_pos) IMediaPosition_Release(g_pos); g_pos = 0; if (g_mc) IMediaControl_Release(g_mc); g_mc = 0; g_cur = -1;
}
static void show(int i)
{
    RECT r; HRGN g; int x, y, s; RGNDATA *rd; RECT *q; int n = 0;
    if (i < 0) { ShowWindow(g_sw, SW_HIDE); return; }
    GetClientRect(g_par, &r); if (r.right < 100 || r.bottom < 100) return;
    if (!g_dc || r.right != g_w || r.bottom != g_h) {
        BITMAPINFO b = { 0 }; if (g_dc) DeleteDC(g_dc); if (g_bm) DeleteObject(g_bm); g_w = r.right; g_h = r.bottom;
        b.bmiHeader.biSize = 40; b.bmiHeader.biWidth = g_w; b.bmiHeader.biHeight = -g_h; b.bmiHeader.biPlanes = 1; b.bmiHeader.biBitCount = 32;
        g_dc = CreateCompatibleDC(0); g_bm = CreateDIBSection(g_dc, &b, 0, (void **)&g_px, 0, 0); if (!g_bm) { DeleteDC(g_dc); g_dc = 0; return; } SelectObject(g_dc, g_bm);
    }
    memset(g_px, 0, g_w * g_h * 4); s = g_h * 22 / 480; if (s < 14) s = 14; sub_text(g_dc, g_ms[i].t, g_w, g_h - g_h * 12 / 480, s); GdiFlush();
#ifdef RKJP_TEST
    test_dc(g_dc, g_w, g_h, i);
#endif
    rd = (RGNDATA *)malloc(sizeof(RGNDATAHEADER) + sizeof(RECT) * 40000); if (!rd) return; q = (RECT *)rd->Buffer;
    for (y = 0; y < g_h; y++) for (x = 0; x < g_w && n < 40000; ) { int a; while (x < g_w && !(g_px[y * g_w + x] & 0xffffff)) x++; if (x >= g_w) break; a = x; while (x < g_w && (g_px[y * g_w + x] & 0xffffff)) x++; SetRect(&q[n++], a, y, x, y + 1); }
    rd->rdh.dwSize = sizeof(RGNDATAHEADER); rd->rdh.iType = RDH_RECTANGLES; rd->rdh.nCount = n; rd->rdh.nRgnSize = n * sizeof(RECT); SetRect(&rd->rdh.rcBound, 0, 0, g_w, g_h);
    g = ExtCreateRegion(0, sizeof(RGNDATAHEADER) + n * sizeof(RECT), rd); free(rd); SetWindowRgn(g_sw, g, FALSE);
    SetWindowPos(g_sw, HWND_TOP, 0, 0, g_w, g_h, SWP_NOACTIVATE | SWP_SHOWWINDOW); InvalidateRect(g_sw, 0, FALSE); UpdateWindow(g_sw);
    glog("movie sub %d rgn %d par %p vis %d", i, n, g_par, IsWindowVisible(g_sw));
}
static void tick(void)
{
    double t; int i, k = -1; if (!g_pos || !g_sw || FAILED(IMediaPosition_get_CurrentPosition(g_pos, &t))) return;
    for (i = 0; i < g_mn; i++) if (t >= g_ms[i].a && t < g_ms[i].b && !_stricmp(g_ms[i].f, g_file)) k = i;
    if (k != g_cur) { g_cur = k; glog("movie %s %.2f -> %d", g_file, t, k); show(k); }
    /* 親窓や映像が上から塗ることがあるので、出ている間は描き直す */
    if (k >= 0) { static DWORD lt; DWORD c = GetTickCount(); if (c - lt > 150) { lt = c; SetWindowPos(g_sw, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE); InvalidateRect(g_sw, 0, FALSE); UpdateWindow(g_sw); } }
#ifdef RKJP_TEST
    if (k < 0 && GetEnvironmentVariableA("RKJP_SKIM", 0, 0)) { double z = 1e9; for (i = 0; i < g_mn; i++) if (!_stricmp(g_ms[i].f, g_file) && g_ms[i].a > t && g_ms[i].a < z) z = g_ms[i].a; if (z < 1e8 && z - t > 2) IMediaPosition_put_CurrentPosition(g_pos, z - 1); if (z > 1e8) { double d = 0; IMediaPosition_get_Duration(g_pos, &d); if (d - t > 3) IMediaPosition_put_CurrentPosition(g_pos, d - 1.5); } }
    { static int last; int z = (int)(t * 2); if (z != last && k >= 0) { last = z; if (t > g_ms[k].a + .6) test_movie(g_par, g_file, k); } }
#endif
}
static void begin(void *self)
{
    IUnknown *u; int i, any = 0; end();
    for (i = 0; i < g_mn; i++) any |= !_stricmp(g_ms[i].f, g_file); glog("movie start %s any %d off %x", g_file, any, g_off); if (!any || !g_off || !self) return;
    u = *(IUnknown **)((char *)self + g_off); if (!u) return;
    u->lpVtbl->QueryInterface(u, &I_MediaControl, (void **)&g_mc); u->lpVtbl->QueryInterface(u, &I_MediaPosition, (void **)&g_pos); if (!g_mc || !g_pos) { end(); return; }
}
/* 親窓は IVideoWindow の持ち主。映像の窓ができた後（最初の GetMessage）で調べる */
static void window(void)
{
    IVideoWindow *v = 0; OAHWND o = 0; WNDCLASSW c = { 0 }; if (g_sw || !g_mc) return;
    if (FAILED(IMediaControl_QueryInterface(g_mc, &I_VideoWindow, (void **)&v))) return; IVideoWindow_get_Owner(v, &o); IVideoWindow_Release(v); if (!o) return; g_par = (HWND)o;
    c.lpfnWndProc = wp; c.hInstance = GetModuleHandleA(0); c.lpszClassName = L"RtKJPSub"; RegisterClassW(&c);
    g_sw = CreateWindowExW(WS_EX_NOPARENTNOTIFY, L"RtKJPSub", L"", WS_CHILD | WS_CLIPSIBLINGS, 0, 0, 16, 16, g_par, 0, c.hInstance, 0); glog("movie window %p in %p", g_sw, g_par);
}
static HWND(WINAPI *o_cw)(DWORD, LPCSTR, LPCSTR, DWORD, int, int, int, int, HWND, HMENU, HINSTANCE, LPVOID);
static HWND WINAPI h_cw(DWORD ex, LPCSTR c, LPCSTR n, DWORD st, int x, int y, int w, int h, HWND p, HMENU m, HINSTANCE hi, LPVOID l) { HWND r = o_cw(ex, c, n, st, x, y, w, h, p, m, hi, l); begin(l); return r; }
static int(WINAPI *o_mb)(UINT, DWORD, LPCSTR, int, LPWSTR, int);
static int WINAPI h_mb(UINT cp, DWORD f, LPCSTR s, int n, LPWSTR w, int m)
{
    const char *p, *e; if (s && n == -1 && w && (e = strrchr(s, '.')) != 0 && !_stricmp(e, ".avi")) { for (p = e; p > s && p[-1] != '\\' && p[-1] != '/'; p--); if (e - p < 60) { memcpy(g_file, p, e - p); g_file[e - p] = 0; } }
    return o_mb(cp, f, s, n, w, m);
}
static BOOL(WINAPI *o_gm)(LPMSG, HWND, UINT, UINT);
static BOOL WINAPI h_gm(LPMSG m, HWND h, UINT a, UINT b)
{
    if (g_pos) { window(); for (;;) { tick(); if (PeekMessageA(m, h, a, b, PM_REMOVE)) return m->message != WM_QUIT; /* 覗いてから GetMessage を呼ぶと、間に消えたとき止まる */ MsgWaitForMultipleObjects(0, 0, FALSE, 30, QS_ALLINPUT); } }
    return o_gm(m, h, a, b);
}
static LRESULT(WINAPI *o_dm)(const MSG *);
static LRESULT WINAPI h_dm(const MSG *m)
{
    LRESULT r = o_dm(m); OAFilterState s = 1; if (g_mc && g_sw && SUCCEEDED(IMediaControl_GetState(g_mc, 0, &s)) && s == 0) { glog("movie end"); end(); } return r;
}
/* player の中の IMediaControl の置き場所: lea eax,[esi+x]; push eax; push &IID_IMediaControl */
static int find_off(HMODULE h)
{
    uint8_t *b = (uint8_t *)h, *p, *e; IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew); uint32_t sz = nt->OptionalHeader.SizeOfImage;
    IMAGE_SECTION_HEADER *s = IMAGE_FIRST_SECTION(nt); p = b + s->VirtualAddress; e = p + s->Misc.VirtualSize - 16;
    for (; p < e; p++) if (p[0] == 0x8d && (p[1] & 0xf8) == 0x80 && p[6] == 0x50 && p[7] == 0x68) { uint32_t a = *(uint32_t *)(p + 8) - (uint32_t)b; if (a < sz - 16 && !memcmp(b + a, &I_MediaControl, 16)) return *(int *)(p + 2); }
    return 0;
}
static void hook_movie(HMODULE h)
{
    static HMODULE done; if (h == done && o_gm) { void *t; if (!iat_hook(h, "user32.dll", "GetMessageA", h_gm, &t)) return; if (t != (void *)h_gm) o_gm = t; else return; } done = h;
    if (!(g_off = find_off(h))) { glog("movie: no offset"); return; }
    iat_hook(h, "kernel32.dll", "MultiByteToWideChar", h_mb, (void **)&o_mb); iat_hook(h, "user32.dll", "CreateWindowExA", h_cw, (void **)&o_cw);
    iat_hook(h, "user32.dll", "GetMessageA", h_gm, (void **)&o_gm); iat_hook(h, "user32.dll", "DispatchMessageA", h_dm, (void **)&o_dm); glog("movie hooked off %x", g_off);
}
static HMODULE(WINAPI *o_ll)(LPCSTR);
static HMODULE WINAPI h_ll(LPCSTR n) { HMODULE h = o_ll(n); const char *p; if (h && n) { p = strrchr(n, '\\'); p = p ? p + 1 : n; if (!_strnicmp(p, "RtkMovie", 8)) hook_movie(h); } return h; }
int movie_init(void)
{
    DWORD n; char *b = (char *)read_file("movie.tsv", &n), *p, *q; int k_hook; if (g_en || !b) return 0;
    for (p = b + ((uint8_t)*b == 0xef ? 3 : 0); *p && g_mn < 128; p = q) {
        char *c[4]; int k = 0; wchar_t *w; q = strchr(p, '\n'); if (q) *q++ = 0; else q = p + strlen(p); if ((c[0] = strchr(p, '\r')) != 0) *c[0] = 0; if (*p == '#') continue;
        for (c[k++] = p; k < 4 && (p = strchr(p, '\t')) != 0;) { *p++ = 0; c[k++] = p; } if (k < 4 || strlen(c[0]) > 31) continue;
        strcpy(g_ms[g_mn].f, c[0]); g_ms[g_mn].a = atof(c[1]); g_ms[g_mn].b = atof(c[2]); n = MultiByteToWideChar(CP_UTF8, 0, c[3], -1, 0, 0); w = (wchar_t *)malloc(n * 2); MultiByteToWideChar(CP_UTF8, 0, c[3], -1, w, n);
        { wchar_t *s = w, *d = w; for (; *s; s++) if (s[0] == '\\' && s[1] == 'n') { *d++ = '\n'; s++; } else *d++ = *s; *d = 0; } g_ms[g_mn++].t = w;
    }
    free(b); k_hook = iat_hook(GetModuleHandleA(0), "kernel32.dll", "LoadLibraryA", h_ll, (void **)&o_ll); glog("movie subs %d hook %d", g_mn, k_hook);
    return 1;
}
