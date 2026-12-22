#pragma once
#include <windows.h>
#include <stdint.h>
#include "sigs.h"
extern char g_dir[MAX_PATH], g_gamedir[MAX_PATH];
extern int g_en;
#ifdef RKJP_TEST
void glog(const char *fmt, ...);
void test_init(void);
void test_line(const char *tag, const char *s);
void test_frame(void *surf);
void test_dc(HDC d, int w, int h, int k);
void test_movie(HWND h, const char *f, int k);
#else
#define glog(...) ((void)0)
#define test_line(a, b) ((void)0)
#define test_frame(a) ((void)0)
#endif
void wr_mem(uint32_t a, const void *p, int n);
int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old);
uint8_t *read_file(const char *name, DWORD *n);
/* text.c */
int text_init(void);
const wchar_t *tr(const char *s, int n);
HFONT jp_font_px(int px, int bold);
/* subs.c: 会話の字幕 */
int subs_init(void);
void sub_text(HDC dc, const wchar_t *t, int w, int bottom, int px);
/* movie.c: ムービーの字幕 */
int movie_init(void);
/* image.c: 文字入り画像 */
int image_init(void);
