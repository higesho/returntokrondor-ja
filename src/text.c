/* 画面の文字：英文（空白をまとめたもの）で text.tsv を引き、日本語で描く */
#include "rkjp.h"
#include <stdio.h>
#include <wchar.h>
typedef int(WINAPI *DT_t)(HDC, LPCSTR, int, LPRECT, UINT); static DT_t o_dt;
typedef BOOL(WINAPI *TO_t)(HDC, int, int, LPCSTR, int); static TO_t o_to;
typedef BOOL(WINAPI *ET_t)(HDC, int, int, UINT, const RECT *, LPCSTR, UINT, const INT *); static ET_t o_et;
typedef BOOL(WINAPI *TE_t)(HDC, LPCSTR, int, LPSIZE); static TE_t o_te;
typedef struct { char *en; wchar_t *ja; uint32_t h; int tpl; } ENT;
static ENT *g_e; static int g_n, *g_ht, g_hm, *g_tp, g_tn;
/* ゲームは品物の説明を読むとき行末の「,」を落とすので、カンマは無いものとして引く */
static uint32_t hs(const char *s) { uint32_t h = 2166136261u; for (; *s; s++) if (*s != ',') h = (h ^ (uint8_t)*s) * 16777619u; return h; }
static int lcmp(const char *a, const char *b) { for (;; a++, b++) { while (*a == ',') a++; while (*b == ',') b++; if (*a != *b) return 1; if (!*a) return 0; } }
/* 空白・改行の並びを 1 個の空白にし、両端を落とす */
static int norm(const char *s, int n, char *o, int m)
{
    int k = 0, sp = 0, i; if (n < 0) n = (int)strlen(s);
    for (i = 0; i < n && s[i] && k < m - 2; i++) {
        if ((uint8_t)s[i] <= ' ' || (uint8_t)s[i] == 0xa0) { sp = k > 0; continue; }
        if (sp) { o[k++] = ' '; sp = 0; } o[k++] = s[i];
    }
    o[k] = 0; return k;
}
static wchar_t *u2w(const char *s)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, s, -1, 0, 0), i, k = 0; wchar_t *w = (wchar_t *)malloc(n * 2); MultiByteToWideChar(CP_UTF8, 0, s, -1, w, n);
    for (i = 0; w[i]; i++) { if (w[i] == '\\' && w[i + 1] == 'n') { w[k++] = '\n'; i++; } else if (w[i] == '\\' && w[i + 1] == '\\') { w[k++] = '\\'; i++; } else w[k++] = w[i]; }
    w[k] = 0; return w;
}
static void load(void)
{
    DWORD n; char *b = (char *)read_file("text.tsv", &n), *p, *q, *t; int cap = 0, i;
    if (!b) return; p = b; if ((uint8_t)p[0] == 0xef) p += 3;
    for (; *p; p = q) {
        char e[8192], *s; int k = 0; wchar_t *we; char a[8192];
        q = strchr(p, '\n'); if (q) *q++ = 0; else q = p + strlen(p);
        t = strchr(p, '\r'); if (t) *t = 0; if (*p == '#' || !(t = strchr(p, '\t'))) continue; *t++ = 0; if (!*t) continue;
        for (s = p; *s && k < 8000; s++) { if (*s == '\\' && s[1] == 'n') { e[k++] = '\n'; s++; } else if (*s == '\\' && s[1] == '\\') { e[k++] = '\\'; s++; } else e[k++] = *s; } e[k] = 0;
        /* 英文はゲームと同じ 1252 にそろえる */
        we = (wchar_t *)malloc((k + 2) * 2); MultiByteToWideChar(CP_UTF8, 0, e, -1, we, k + 2); WideCharToMultiByte(1252, 0, we, -1, a, sizeof a, 0, 0); free(we);
        if (!norm(a, -1, e, sizeof e)) continue;
        if (g_n == cap) { cap = cap ? cap * 2 : 4096; g_e = (ENT *)realloc(g_e, cap * sizeof(ENT)); }
        g_e[g_n].en = _strdup(e); g_e[g_n].ja = u2w(t); g_e[g_n].h = hs(e); g_e[g_n].tpl = strstr(e, "{0}") != 0; g_n++;
    }
    free(b); for (g_hm = 1024; g_hm < g_n * 3; g_hm *= 2); g_ht = (int *)calloc(g_hm, 4); g_tp = (int *)malloc((g_n + 1) * 4);
    for (i = 0; i < g_n; i++) { uint32_t h = g_e[i].h & (g_hm - 1); if (g_e[i].tpl) g_tp[g_tn++] = i; while (g_ht[h]) h = (h + 1) & (g_hm - 1); g_ht[h] = i + 1; }
    glog("text %d (tpl %d)", g_n, g_tn);
}
static const wchar_t *look(const char *e)
{
    uint32_t h = hs(e), i; const wchar_t *l = 0; if (!g_n) return 0;
    for (i = h & (g_hm - 1); g_ht[i]; i = (i + 1) & (g_hm - 1)) { ENT *t = &g_e[g_ht[i] - 1]; if (t->h != h) continue; if (!strcmp(t->en, e)) return t->ja; if (!l && !lcmp(t->en, e)) l = t->ja; }
    return l;
}
/* 雛形 "Select Target for {0}" との照合。{0}〜{9}。後ろの項は最短一致 */
static int tmatch(const char *t, const char *s, const char **a, int *al)
{
    for (;;) {
        if (*t == '{' && t[1] >= '0' && t[1] <= '9' && t[2] == '}') {
            int k = t[1] - '0', n; t += 3; if (!*t) { a[k] = s; al[k] = (int)strlen(s); return al[k] > 0; }
            for (n = 1; s[n - 1]; n++) if (s[n] == *t && tmatch(t, s + n, a, al)) { a[k] = s; al[k] = n; return 1; }
            return 0;
        }
        if (*t != *s) return 0; if (!*t) return 1; t++; s++;
    }
}
static int trlist(const char *, wchar_t *, int);
static int digits(const char *s) { for (; *s; s++) if (!strchr("0123456789 .,%()/-+:", *s)) return 0; return 1; }
static int trn(const char *e, wchar_t *o, int m, int dep)
{
    const wchar_t *r = look(e); int i;
    if (r) { wcsncpy(o, r, m - 1); o[m - 1] = 0; return 1; }
    if (dep > 3) return 0; if (dep && trlist(e, o, m)) return 1;
    for (i = 0; i < g_tn; i++) {
        const char *a[10] = { 0 }; int al[10] = { 0 }, k = 0; ENT *t = &g_e[g_tp[i]]; const wchar_t *w; static wchar_t sub[4][10][1024]; int ok = 1, x;
        if (t->en[0] != '{' && t->en[0] != e[0]) continue; if (!tmatch(t->en, e, a, al)) continue;
        for (x = 0; x < 10 && ok; x++) if (a[x]) { char z[1024], y[1024]; int n = al[x] < 1000 ? al[x] : 1000; memcpy(z, a[x], n); z[n] = 0; norm(z, -1, y, sizeof y);
            if (!trn(y, sub[dep][x], 1024, dep + 1)) { if (t->en[0] == '{' && !digits(y) && !strstr(t->en, "{0}'")) ok = 0; MultiByteToWideChar(1252, 0, y, -1, sub[dep][x], 1024); } }
        if (!ok) continue;
        for (w = t->ja; *w && k < m - 1; w++) if (*w == '{' && w[1] >= '0' && w[1] <= '9' && w[2] == '}') { const wchar_t *v = sub[dep][w[1] - '0']; while (*v && k < m - 1) o[k++] = *v++; w += 2; } else o[k++] = *w;
        o[k] = 0; return 1;
    }
    return 0;
}
/* "A, B, C" をそれぞれ訳す。全部訳せたときだけ使う */
static int trlist(const char *e, wchar_t *o, int m)
{
    const char *p = e, *q; int k = 0; char z[256]; wchar_t w[512];
    if (!strstr(e, ", ") && !strstr(e, " and ") && !strstr(e, " but ")) return 0;
    for (;;) { int n, s = 2; const char *q2 = strstr(p, " and "), *q3 = strstr(p, " but "); if (q3 && (!q2 || q3 < q2)) q2 = q3; q = strstr(p, ", "); if (q2 && (!q || q2 < q)) { q = q2; s = 5; } else if (q && !strncmp(q, ", and ", 6)) s = 6; n = q ? (int)(q - p) : (int)strlen(p); if (n > 250) return 0; memcpy(z, p, n); z[n] = 0; if (!trn(z, w, 512, 0)) return 0;
        k += _snwprintf(o + k, m - k - 1, L"%ls%ls", k ? L"、" : L"", w); if (!q) break; p = q + s; }
    return 1;
}
/* 空行の所で分け、前と後ろを別々に訳す（説明文の前に「使用者」が付く形など） */
static int trpara(const char *r, int n, wchar_t *o, int m)
{
    int i, k; static char a[8192], b[8192]; static wchar_t wa[2048];
    for (i = 1; i < n - 1; i++) {
        int j = i, nl = 0; if (r[i] != '\n' && r[i] != '\r') continue; while (j < n && (r[j] == '\n' || r[j] == '\r')) { if (r[j] == '\n') nl++; j++; }
        if (nl >= 1 && norm(r, i, a, sizeof a) && norm(r + j, n - j, b, sizeof b) && trn(a, wa, 2048, 0) && trn(b, o, m, 0)) {
            k = (int)wcslen(wa); if (k + nl + (int)wcslen(o) + 1 >= m) return 0; memmove(o + k + nl, o, (wcslen(o) + 1) * 2); memcpy(o, wa, k * 2); while (nl--) o[k++] = '\n'; return 1; }
        i = j;
    }
    return 0;
}
/* 行ごとに別の語句が並ぶ窓（人物の見立てなど）。全部の行が訳せたときだけ使う */
static int trlines(const char *s, int n, wchar_t *o, int m)
{
    int i = 0, k = 0, c = 0; static char a[1024]; static wchar_t w[1024];
    while (i < n && s[i]) {
        int j = i; while (j < n && s[j] && s[j] != '\n') j++;
        if (j - i > 5 && j < n && !strncmp(s + j - 5, " with", 5)) for (j++; j < n && s[j] && s[j] != '\n'; j++); /* 「腕前 with⏎武器」は続きもの */
        if (j - i > 1000) return 0; if (norm(s + i, j - i, a, sizeof a)) { if (digits(a)) MultiByteToWideChar(1252, 0, a, -1, w, 1024); else if (!trn(a, w, 1024, 0)) {
#ifdef RKJP_TEST
                test_line("NOTL", a);
#endif
                return 0; } if (k + (int)wcslen(w) + 2 >= m) return 0; wcscpy(o + k, w); k += (int)wcslen(w); c++; }
        if (j < n && s[j] == '\n') o[k++] = '\n'; i = j + 1;
    }
    while (k && o[k - 1] == '\n') k--; o[k] = 0; return c > 1;
}
/* 同じ文を毎こま描くので、直近の結果を覚えておく */
#define CN 512
static struct { uint32_t h; int n; char *s; wchar_t *w; } g_c[CN];
const wchar_t *tr(const char *s, int n)
{
    static char e[8192]; static wchar_t o[8192]; uint32_t h; int i, k;
    if (g_en || !g_n || !s) return 0; if (n < 0) n = (int)strlen(s); if (!n || n > 8000) return 0;
    k = norm(s, n, e, sizeof e); if (!k || digits(e)) return 0; h = hs(e); i = h % CN;
    if (g_c[i].s && g_c[i].h == h && !strcmp(g_c[i].s, e)) return g_c[i].w;
    free(g_c[i].s); if (g_c[i].w) free(g_c[i].w); g_c[i].s = _strdup(e); g_c[i].h = h; g_c[i].w = (look(e) && trn(e, o, 8192, 0)) || trpara(s, n, o, 8192) || trn(e, o, 8192, 0) || trlines(s, n, o, 8192) ? _wcsdup(o) : 0;
#ifdef RKJP_TEST
    if (!g_c[i].w) test_line("NOTR", e);
    else { int q = 0, u = 0; const wchar_t *v = g_c[i].w; for (; *v; v++) { if (*v < 128 && iswalpha(*v)) u++; else { if (u > 1) q++; u = 0; if (*v >= 128) q = 0; } if (q + (u > 1) >= 3) { test_line("MIX", e); break; } } }
#endif
    return g_c[i].w;
}
static struct { int px, b; HFONT f; } g_f[48];
HFONT jp_font_px(int px, int bold)
{
    int i; for (i = 0; i < 47 && g_f[i].f; i++) if (g_f[i].px == px && g_f[i].b == bold) return g_f[i].f;
    if (g_f[i].f) return g_f[i].f; g_f[i].px = px; g_f[i].b = bold;
    return g_f[i].f = CreateFontW(-px, 0, 0, 0, bold ? 700 : 400, 0, 0, 0, SHIFTJIS_CHARSET, OUT_TT_ONLY_PRECIS, 0, px >= 20 ? ANTIALIASED_QUALITY : ANTIALIASED_QUALITY, VARIABLE_PITCH, L"BIZ UDMincho");
}
static int nohead(wchar_t c) { return c && wcschr(L"、。，．・：；？！ー）」』】〕〉》〜～…―ぁぃぅぇぉっゃゅょゎァィゥェォッャュョヮヵヶ々%）,.!?:;)", c) != 0; }
static int notail(wchar_t c) { return c && wcschr(L"（「『【〔〈《(", c) != 0; }
static int isal(wchar_t c) { return c < 128 && c > 32; }
typedef struct { const wchar_t *s; int n, w; } LN;
/* 禁則つきの行分け。w<=0 なら改行文字だけで分ける */
static int wrap(HDC dc, const wchar_t *s, int w, LN *o, int m)
{
    int k = 0; SIZE z;
    while (k < m) {
        int n = 0, fit = 0, i; static int dx[8200]; const wchar_t *e = wcschr(s, '\n'); n = e ? (int)(e - s) : (int)wcslen(s); if (n > 8000) n = 8000;
        if (!n) { o[k].s = s; o[k].n = 0; o[k++].w = 0; if (!e) break; s = e + 1; continue; }
        GetTextExtentExPointW(dc, s, n, w > 0 ? w : 0x7fffff, &fit, dx, &z);
        if (fit >= n || w <= 0) { o[k].s = s; o[k].n = n; o[k++].w = z.cx; if (!e) break; s = e + 1; continue; }
        if (fit < 1) fit = 1;
        for (i = fit; i > 1; i--) { if (nohead(s[i]) || notail(s[i - 1])) continue; if (isal(s[i]) && isal(s[i - 1])) continue; if ((s[i] == 0x2026 || s[i] == 0x2015) && s[i - 1] == s[i]) continue; break; }
        if (i <= 1 || i < fit / 2) i = fit;
        o[k].s = s; o[k].n = i; o[k++].w = dx[i - 1]; s += i; while (*s == ' ' || *s == 0x3000) s++; if (!*s) break;
    }
    return k;
}
static int cell(HDC dc) { TEXTMETRICA t; GetTextMetricsA(dc, &t); return t.tmHeight; }
static int size_of(int h) { int p = (h * 80 + 50) / 100; return p < 14 ? (h < 16 ? h : 14) : p; }
int jp_drawtext(HDC dc, const wchar_t *w, LPRECT r, UINT f)
{
    static LN l[400]; int h = cell(dc), px = size_of(h), wd = r->right - r->left, n, i, y, mx = 0, lh = h, tot; HGDIOBJ of = 0;
    if (h == 14 && wd == 155) wd = 133; /* 錬金の本の材料名。枠は紙の右端より広い */
    for (;;) {
        HGDIOBJ p = SelectObject(dc, jp_font_px(px, 0)); if (!of) of = p;
        n = wrap(dc, w, (f & DT_WORDBREAK) && wd > 0 ? wd : 0, l, 400); for (mx = 0, i = 0; i < n; i++) if (l[i].w > mx) mx = l[i].w;
        if ((f & DT_CALCRECT) || px <= 11) break;
        if (mx > wd && wd >= 24 && !(f & DT_WORDBREAK)) { px--; continue; }
        if (((f & DT_WORDBREAK) || n > 1) && n * lh > r->bottom - r->top && r->bottom - r->top >= lh && px > 13) { if (lh > px + 2) lh--; else { px--; lh = px + 2; } continue; }
        break;
    }
    tot = n * lh;
    if (f & DT_CALCRECT) { if (!(f & DT_WORDBREAK) || mx > wd) r->right = r->left + mx; if (f & DT_WORDBREAK && n == 1) r->right = r->left + mx; r->bottom = r->top + tot; SelectObject(dc, of); return tot; }
    y = r->top; if (f & DT_SINGLELINE) { if (f & DT_VCENTER) y += (r->bottom - r->top - lh) / 2; else if (f & DT_BOTTOM) y = r->bottom - lh; }
    for (i = 0; i < n; i++, y += lh) { int x = r->left; if (f & DT_CENTER) x += (wd - l[i].w) / 2; else if (f & DT_RIGHT) x += wd - l[i].w; if (l[i].n) ExtTextOutW(dc, x, y + (lh - px) / 2, 0, 0, l[i].s, l[i].n, 0); }
#ifdef RKJP_TEST
    { char t[64]; if (((f & DT_WORDBREAK) && tot > r->bottom - r->top) || (!(f & DT_WORDBREAK) && mx > wd)) { char b[600]; WideCharToMultiByte(CP_UTF8, 0, w, -1, b, 600, 0, 0); b[599] = 0; sprintf(t, "OVER %dx%d>%dx%d", mx, tot, wd, r->bottom - r->top); test_line(t, b); } }
#endif
    SelectObject(dc, of); return tot;
}
static void rec(const char *t, HDC dc, const char *s, int n, const RECT *r, UINT f)
{
#ifdef RKJP_TEST
    static char b[8192]; char tag[160], face[40]; TEXTMETRICA m; if (n < 0) n = (int)strlen(s); if (n > 8000) n = 8000; memcpy(b, s, n); b[n] = 0; if (!n) return;
    GetTextMetricsA(dc, &m); GetTextFaceA(dc, 40, face); sprintf(tag, "%s %x h%d w%d %s", t, f, m.tmHeight, r ? r->right - r->left : 0, face); test_line(tag, b);
#endif
}
static int WINAPI h_dt(HDC dc, LPCSTR s, int n, LPRECT r, UINT f)
{
    const wchar_t *w = tr(s, n); if (!(f & DT_CALCRECT)) rec("DT", dc, s, n, r, f);
    return w ? jp_drawtext(dc, w, r, f) : o_dt(dc, s, n, r, f);
}
static int g_maxpx = 99; /* TextOut は戦闘画面の左上と体力の行だけで、行送りが 15 画素と狭い */
static void out1(HDC dc, int x, int y, UINT f, const RECT *r, const wchar_t *w)
{
    int h = cell(dc), px = size_of(h), n = (int)wcslen(w); HGDIOBJ of; SIZE z; UINT al = GetTextAlign(dc);
    if (px > g_maxpx) px = g_maxpx; g_maxpx = 99;
    if (r && (f & ETO_OPAQUE)) ExtTextOutW(dc, 0, 0, ETO_OPAQUE, r, L"", 0, 0);
    of = SelectObject(dc, jp_font_px(px, 0)); GetTextExtentPoint32W(dc, w, n, &z);
    while (r && z.cx > r->right - x && r->right - x > 40 && px > 11 && !(al & (TA_CENTER | TA_RIGHT))) { px--; SelectObject(dc, jp_font_px(px, 0)); GetTextExtentPoint32W(dc, w, n, &z); }
    ExtTextOutW(dc, x, (al & TA_BASELINE) == TA_BASELINE ? y : y + (h - px) / 2, f & ETO_CLIPPED, r, w, n, 0); SelectObject(dc, of);
}
static BOOL WINAPI h_to(HDC dc, int x, int y, LPCSTR s, int n) { const wchar_t *w = tr(s, n); rec("TO", dc, s, n, 0, 0); if (!w) return o_to(dc, x, y, s, n); g_maxpx = 14; out1(dc, x, y, 0, 0, w); return TRUE; }
static BOOL WINAPI h_et(HDC dc, int x, int y, UINT f, const RECT *r, LPCSTR s, UINT n, const INT *d) { const wchar_t *w = tr(s, n); rec("ET", dc, s, n, r, f); if (!w) return o_et(dc, x, y, f, r, s, n, d); out1(dc, x, y, f, r, w); return TRUE; }
static BOOL WINAPI h_te(HDC dc, LPCSTR s, int n, LPSIZE z)
{
    const wchar_t *w = tr(s, n); HGDIOBJ of; int h; if (!w) return o_te(dc, s, n, z);
    h = cell(dc); of = SelectObject(dc, jp_font_px(size_of(h), 0)); GetTextExtentPoint32W(dc, w, (int)wcslen(w), z); z->cy = h; SelectObject(dc, of); return TRUE;
}
/* ふち付きの字を下寄せ・中央で描く（字幕） */
void sub_text(HDC dc, const wchar_t *t, int w, int bottom, int px)
{
    static const signed char o[16][2] = { {-2,0},{2,0},{0,-2},{0,2},{-1,-1},{1,-1},{-1,1},{1,1},{-2,-1},{2,-1},{-2,1},{2,1},{-1,-2},{1,-2},{-1,2},{1,2} };
    LN l[8]; int n, i, k, y; SelectObject(dc, jp_font_px(px, 1)); n = wrap(dc, t, w - 40, l, 8);
    SetBkMode(dc, TRANSPARENT); SetTextAlign(dc, TA_CENTER | TA_TOP); y = bottom - n * (px + 4);
    for (i = 0; i < n; i++, y += px + 4) {
        SetTextColor(dc, RGB(8, 8, 8)); for (k = 0; k < 16; k++) ExtTextOutW(dc, w / 2 + o[k][0], y + o[k][1], 0, 0, l[i].s, l[i].n, 0);
        SetTextColor(dc, RGB(255, 250, 225)); ExtTextOutW(dc, w / 2, y, 0, 0, l[i].s, l[i].n, 0); }
}
int text_init(void)
{
    static const char *m[] = { 0, "Rtlib32.dll", "t3dll.dll" }; int i; wchar_t p[MAX_PATH]; char a[MAX_PATH];
    load(); sprintf(a, "%sBIZUDMincho-Regular.ttf", g_dir); MultiByteToWideChar(CP_ACP, 0, a, -1, p, MAX_PATH); i = AddFontResourceExW(p, FR_PRIVATE, 0); glog("font %d", i);
    if (!i || !g_n) return 0;
    for (i = 0; i < 3; i++) { HMODULE e = GetModuleHandleA(m[i]); int a1 = iat_hook(e, "user32.dll", "DrawTextA", h_dt, (void **)&o_dt), a2 = iat_hook(e, "gdi32.dll", "TextOutA", h_to, (void **)&o_to), a3 = iat_hook(e, "gdi32.dll", "ExtTextOutA", h_et, (void **)&o_et), a4 = iat_hook(e, "gdi32.dll", "GetTextExtentPoint32A", h_te, (void **)&o_te);
        glog("%s DT%d TO%d ET%d TE%d", m[i] ? m[i] : "exe", a1, a2, a3, a4); }
    return 1;
}
