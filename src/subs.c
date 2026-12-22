#include "rkjp.h"
typedef int(__cdecl *UD_t)(void *); static UD_t o_ud;
/* 3D の場面は +0x14 の作業面に描かれ、更新時に +0x10（裏画面）へ写る。写し済みの印が +0x54 */
static void *cur_surf(void *ctx) { char *c = (char *)ctx; if (!c) return 0; return *(void **)(c + 0x14) && !*(int *)(c + 0x54) ? *(void **)(c + 0x14) : *(void **)(c + 0x10); }
/* ---- 会話の字幕 ----
 * RtK_JP\\subs.tsv: "=音声定義名" の行のあとに「開始秒<TAB>終了秒<TAB>訳」。
 * 音声を作る関数で定義名と開始時刻を控え、ゲーム世界の時計（ミリ秒）と比べて出す。 */
typedef struct { int a, b; const wchar_t *t; } Line;
typedef struct { char n[40]; int at, cnt; } Snd;
static Line *g_l; static Snd *g_s; static int g_nl, g_ns;
static struct { void *def; int s; } g_def[64]; static int g_nd;
static void *g_snd, *g_w; static int g_cur = -1; static uint32_t g_t0;
typedef uint32_t(__cdecl *WT_t)(void *); static WT_t p_wt;
static int cmp(const void *a, const void *b) { return _stricmp(((const Snd *)a)->n, ((const Snd *)b)->n); }
static void load(void)
{
    DWORD n; char *d = (char *)read_file("subs.tsv", &n), *p, *e; int cl = 0, cs = 0; if (!d) return;
    for (p = d; p < d + n; p++) { if (*p == '\n') cl++; if (*p == '=') cs++; }
    g_l = calloc(cl + 2, sizeof *g_l); g_s = calloc(cs + 2, sizeof *g_s);
    for (p = d; p < d + n; p = e + 1) {
        char *t1, *t2, *q; e = memchr(p, '\n', d + n - p); if (!e) e = d + n - 1; else *e = 0; if (e > p && e[-1] == '\r') e[-1] = 0;
        if (*p == '=') { strncpy(g_s[g_ns].n, p + 1, 39); g_s[g_ns++].at = g_nl; continue; }
        if (!g_ns || *p == '#' || !(t1 = strchr(p, '\t')) || !(t2 = strchr(t1 + 1, '\t'))) continue;
        { char *o = t2 + 1; for (q = o; *q; q++) if (q[0] == '\\' && q[1] == 'n') { *o++ = '\n'; q++; } else *o++ = *q; *o = 0; }
        { int k = MultiByteToWideChar(CP_UTF8, 0, t2 + 1, -1, 0, 0); wchar_t *w = malloc(k * 2); MultiByteToWideChar(CP_UTF8, 0, t2 + 1, -1, w, k); g_l[g_nl].t = w; }
        g_l[g_nl].a = (int)(atof(p) * 1000); g_l[g_nl++].b = (int)(atof(t1 + 1) * 1000); g_s[g_ns - 1].cnt++;
    }
    free(d); qsort(g_s, g_ns, sizeof *g_s, cmp); glog("subs %d sounds %d lines", g_ns, g_nl);
}
#define Q(x) (IsBadStringPtrA((const char *)(x), 100) ? "?" : (const char *)(x))
typedef void *(__cdecl *CS_t)(void *, void *, void *, uint32_t, void *, void *); static CS_t o_cs;
static void *__cdecl h_cs(void *w, void *def, void *pos, uint32_t t, void *cb, void *u)
{
    void *r = o_cs(w, def, pos, t, cb, u); int i; glog("CreateSound def=%p t=%u now=%u -> %p", def, t, p_wt ? p_wt(w) : 0, r);
    if (r) for (i = 0; i < 64; i++) if (g_def[i].def == def) { g_snd = r; g_w = w; g_t0 = t; g_cur = g_def[i].s; glog("sub start %s", g_s[g_cur].n); break; }
    return r;
}
typedef void *(__cdecl *DS_t)(void *, void *, const char *, const char *, const char *, void *, void *, void *, int, int, int, int); static DS_t o_ds;
static void *__cdecl h_ds(void *w, void *a, const char *b, const char *c, const char *d, void *e, void *f, void *g, int h, int i, int j, int k)
{
    void *r = o_ds(w, a, b, c, d, e, f, g, h, i, j, k); Snd x, *y; int n; glog("DefineSound a=%s -> %p", Q(a), r);
    for (n = 0; n < 64; n++) if (g_def[n].def == r) g_def[n].def = 0;
    if (r && g_ns && !IsBadStringPtrA((const char *)a, 100)) { strncpy(x.n, (const char *)a, 39); x.n[39] = 0; if ((y = bsearch(&x, g_s, g_ns, sizeof x, cmp)) != 0) { g_def[g_nd].def = r; g_def[g_nd].s = (int)(y - g_s); g_nd = (g_nd + 1) & 63; } }
    return r;
}
typedef int(__cdecl *D2_t)(void *, void *); static D2_t o_dx; static int __cdecl h_dx(void *a, void *b) { if (g_snd && (a == g_snd || b == g_snd)) { glog("sub end"); g_cur = -1; g_snd = 0; } return o_dx(a, b); }
static D2_t o_dw; static int __cdecl h_dw(void *w, void *b) { if (w == g_w) { g_cur = -1; g_snd = g_w = 0; } memset(g_def, 0, sizeof g_def); return o_dw(w, b); }
static const wchar_t *sub_now(void)
{
    int i, t; Snd *s; if (g_cur < 0 || !g_w || !p_wt) return 0; s = g_s + g_cur;
    t = (int)(p_wt(g_w) - g_t0); if (t < 0 || t > 600000) return 0;
    for (i = s->at; i < s->at + s->cnt; i++) if (t >= g_l[i].a && t < g_l[i].b) return g_l[i].t;
    return 0;
}
#include <ddraw.h>
static void subs_frame(void *surf)
{
    const wchar_t *t = g_en ? 0 : sub_now(); HDC dc; int s; if (!t || !surf) return;
    if (IDirectDrawSurface_GetDC((IDirectDrawSurface *)surf, &dc)) return;
    s = SaveDC(dc); sub_text(dc, t, 640, 436, 20); RestoreDC(dc, s); IDirectDrawSurface_ReleaseDC((IDirectDrawSurface *)surf, dc);
#ifdef RKJP_TEST
    { static const wchar_t *l; char u[1024]; if (t != l) { l = t; WideCharToMultiByte(CP_UTF8, 0, t, -1, u, 1024, 0, 0); test_line("SUB", u); } }
#endif
}
static int __cdecl h_ud(void *ctx)
{
    static int last; int r; void *s = cur_surf(ctx); subs_frame(s); test_frame(s); r = o_ud(ctx);
    if (r != last) { glog("UD ret %x surf14=%p used=%p", r, ctx ? *(void **)((char *)ctx + 0x14) : 0, s); last = r; }
#ifdef RKJP_TEST
    { static DWORD l; DWORD n = GetTickCount(); if (n - l < 15) Sleep(15 - (n - l)); l = GetTickCount(); }   /* 速すぎるとゲームの時間計算が止まる */
    r = 0;
#endif
    return r;
}
#ifdef RKJP_TEST
/* 描画系の戻り値が変わったときだけ記録する */
typedef int(__cdecl *G8)(int, int, int, int, int, int, int, int);
#define TR(n) static G8 o_##n; static int __cdecl h_##n(int a, int b, int c, int d, int e, int f, int g, int h) { static int l = -12345, k; int r = o_##n(a, b, c, d, e, f, g, h); if (r != l && k++ < 40) { glog(#n " -> %x", r); l = r; } return r; }
TR(t3dBeginScene) TR(t3dEndScene) TR(t3dDDrawLockBackBuffer) TR(t3dDDrawApplyOverlay) TR(t3dRenderActors) TR(t3dDDrawUnlockBackBuffer) TR(t3dSetRenderContextCoverageBuffer) TR(t3dDDrawClearBackBufferEx)
#endif
int subs_init(void)
{
    HMODULE e = GetModuleHandleA(0);
    glog("UD %d", iat_hook(e, "t3dll.dll", "t3dDDrawUpdateDisplay", h_ud, (void **)&o_ud));
    iat_hook(e, "t3dll.dll", "t3dCreateSoundEx", h_cs, (void **)&o_cs); iat_hook(e, "t3dll.dll", "t3dDefineSound", h_ds, (void **)&o_ds);
    iat_hook(e, "t3dll.dll", "t3dDestroySound", h_dx, (void **)&o_dx); iat_hook(e, "t3dll.dll", "t3dDestroyWorld", h_dw, (void **)&o_dw);
    { HMODULE t = GetModuleHandleA("t3dll.dll"); if (t) p_wt = (WT_t)GetProcAddress(t, "t3dGetWorldTime"); } load();
#ifdef RKJP_TEST
#define TH(n) iat_hook(e, "t3dll.dll", #n, h_##n, (void **)&o_##n);
    TH(t3dBeginScene) TH(t3dEndScene) TH(t3dDDrawLockBackBuffer) TH(t3dDDrawApplyOverlay) TH(t3dRenderActors) TH(t3dDDrawUnlockBackBuffer) TH(t3dSetRenderContextCoverageBuffer) TH(t3dDDrawClearBackBufferEx)
#endif
    return 1;
}
