/* 文字入り画像の差し替え
 *  RtK_JP\images.bin は「変えた画素だけ」を持つ。元の絵はゲームのファイルから読んだものを使い、
 *  元の絵が控えと一致したときだけ書き換える。
 *  形: "RKIM" 個数 { u16 番号 u16 幅 u16 高さ u16 0 u32 元の検査値 u32 長さ データ }
 *  データ: { u16 飛ばす画素数 u16 書く画素数 画素… } を下の行から順に。 */
#include "rkjp.h"
#include "minhook/include/MinHook.h"
typedef struct { uint32_t size, w, stride, h, flags; int x, y; uint32_t id; uint8_t *bits; } Bmp;   /* Rtlib32 の BITMAP 資源 */
#pragma pack(push, 1)
typedef struct { uint16_t id, w, h, z; uint32_t crc, len; } Ent;
#pragma pack(pop)
static Ent **g_ent; static int g_ne;
typedef void *(__stdcall *Alloc_t)(uint32_t, int); typedef void *(__stdcall *Free_t)(void *);
static Alloc_t p_alloc; static Free_t p_free;
typedef Bmp *(__stdcall *LR_t)(void *, uint32_t, uint32_t *); static LR_t o_lr;
static int unrle(const Bmp *b, uint8_t *o)
{
    const uint8_t *p = b->bits + 2 * b->h; uint32_t y, q; int c;
    for (y = 0; y < b->h; y++, o += b->w)
        for (q = 0;;) {
            c = *p++; if (!c) break;
            if (c <= 0x7f) { if (q + c > b->w) return 0; memset(o + q, *p++, c); }
            else { c ^= 0xff; if (!c) c = *p++; if (q + c > b->w) return 0; memcpy(o + q, p, c); p += c; }
            q += c;
        }
    return 1;
}
static uint32_t rle(const uint8_t *s, uint32_t w, uint32_t h, uint8_t *o)
{
    uint8_t *p = o + 2 * h; uint32_t y, i, j, k;
    for (y = 0; y < h; y++, s += w) {
        uint32_t off = (uint32_t)(p - o); if (off > 65535) return 0;
        o[2 * (h - 1 - y)] = (uint8_t)off; o[2 * (h - 1 - y) + 1] = (uint8_t)(off >> 8);
        for (i = 0; i < w; i = j) {
            for (j = i + 1; j < w && s[j] == s[i] && j - i < 127; j++);
            if (j - i >= 3 || j == w) { *p++ = (uint8_t)(j - i); *p++ = s[i]; continue; }
            for (j = i; j < w && j - i < 127 && !(j + 2 < w && s[j] == s[j + 1] && s[j] == s[j + 2]); j++);
            for (k = i; k < j && s[k]; k++);
            if (k < j) { *p++ = 0xff; *p++ = (uint8_t)(j - i); } else *p++ = (uint8_t)(~(j - i));
            memcpy(p, s + i, j - i); p += j - i;
        }
        *p++ = 0;
    }
    *p++ = 0; return (uint32_t)(p - o);
}
static Bmp *__stdcall h_lr(void *f, uint32_t id, uint32_t *sz)
{
    uint32_t n = 0, y, x, crc = 2166136261u; Bmp *b = o_lr(f, id, &n), *r; Ent *e = 0; uint8_t *px, *d, *z; int lo = 0, hi = g_ne - 1;
    if (sz) *sz = n;
    if (!b || g_en) return b;
    while (lo <= hi) { int m = (lo + hi) / 2; if (g_ent[m]->id == id) { e = g_ent[m]; break; } if (g_ent[m]->id < id) lo = m + 1; else hi = m - 1; }
    if (!e || b->size != 0x24 || b->id != id || b->w != e->w || b->h != e->h) return b;
    if (!(px = malloc(b->w * b->h))) return b;
    if (b->flags & 0x80) { if (!unrle(b, px)) { free(px); return b; } }
    else for (y = 0; y < b->h; y++) memcpy(px + y * b->w, b->bits + y * b->stride, b->w);
    for (x = 0; x < b->w * b->h; x++) crc = (crc ^ px[x]) * 16777619u;
    if (crc != e->crc) { glog("image %u crc mismatch", id); free(px); return b; }
    for (d = (uint8_t *)(e + 1), z = d + e->len, x = 0; d + 4 <= z;) { uint32_t c = *(uint16_t *)(d + 2); x += *(uint16_t *)d; d += 4; if (x + c > b->w * b->h || d + c > z) break; memcpy(px + x, d, c); x += c; d += c; }
    if (!(b->flags & 0x80)) { for (y = 0; y < b->h; y++) memcpy(b->bits + y * b->stride, px + y * b->w, b->w); }
    else {
        uint8_t *t = malloc(b->w * b->h * 2 + b->h * 8 + 64); uint32_t k = t ? rle(px, b->w, b->h, t) : 0;
        if (k && (r = p_alloc(k + 0x24, 0)) != 0) { *r = *b; r->bits = (uint8_t *)r + 0x24; memcpy(r->bits, t, k); p_free(b); b = r; if (sz) *sz = k + 0x24; }
        free(t);
    }
    glog("image %u replaced", id); free(px); return b;
}
static int cmp(const void *a, const void *b) { return (int)(*(Ent **)a)->id - (int)(*(Ent **)b)->id; }
int image_init(void)
{
    DWORD n; uint8_t *d = read_file("images.bin", &n), *p; int i; HMODULE rt = GetModuleHandleA("Rtlib32.dll");
    if (!d || n < 8 || memcmp(d, "RKIM", 4) || !rt) return 0;
    p_alloc = (Alloc_t)GetProcAddress(rt, "winmalloc"); p_free = (Free_t)GetProcAddress(rt, "winfree"); if (!p_alloc || !p_free) return 0;
    i = *(int *)(d + 4); if (i <= 0 || i > 20000 || !(g_ent = malloc(i * sizeof *g_ent))) return 0;
    for (p = d + 8; g_ne < i && p + sizeof(Ent) <= d + n; p += sizeof(Ent) + ((Ent *)p)->len) g_ent[g_ne++] = (Ent *)p;
    qsort(g_ent, g_ne, sizeof *g_ent, cmp);
    { void *t = (void *)GetProcAddress(rt, "ResLoadResource"); MH_Initialize(); i = t && !MH_CreateHook(t, h_lr, (void **)&o_lr) && !MH_EnableHook(t); }
    glog("image %d entries hook %d", g_ne, i); return i;
}
