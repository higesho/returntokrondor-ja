/* Return to Krondor 日本語化 DLL（dsound.dll の代理）
 *  ゲームのファイルは書き換えない。DLL を消せば英語に戻る。
 *  差し込む場所はすべて名前（インポート表）で探す。固定アドレスは使わない。
 */
#include <windows.h>
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>
#include "rkjp.h"
#include "minhook/include/MinHook.h"

void proxy_init(void);
char g_dir[MAX_PATH];
char g_gamedir[MAX_PATH];
int g_en;

#ifdef RKJP_TEST
static FILE *g_log;
static CRITICAL_SECTION g_logcs;
void glog(const char *fmt, ...)
{
    va_list ap;
    EnterCriticalSection(&g_logcs);
    if (!g_log) {
        char p[MAX_PATH]; sprintf(p, "%srkjp.log", g_dir);
        g_log = fopen(p, "w");
    }
    if (g_log) {
        va_start(ap, fmt); vfprintf(g_log, fmt, ap); va_end(ap);
        fputc('\n', g_log); fflush(g_log);
    }
    LeaveCriticalSection(&g_logcs);
}
#endif

void wr_mem(uint32_t a, const void *p, int n)
{
    DWORD old;
    VirtualProtect((void *)a, n, PAGE_EXECUTE_READWRITE, &old);
    memcpy((void *)a, p, n);
    VirtualProtect((void *)a, n, old, &old);
    FlushInstructionCache(GetCurrentProcess(), (void *)a, n);
}

/* exe の IAT を書き換える */
int iat_hook(HMODULE mod, const char *dll, const char *fn, void *nf, void **old)
{
    uint8_t *b = (uint8_t *)mod;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(b + ((IMAGE_DOS_HEADER *)b)->e_lfanew);
    IMAGE_DATA_DIRECTORY dd = nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_IMPORT];
    IMAGE_IMPORT_DESCRIPTOR *d = (IMAGE_IMPORT_DESCRIPTOR *)(b + dd.VirtualAddress);
    for (; d->Name; d++) {
        IMAGE_THUNK_DATA *ot, *t;
        if (_stricmp((char *)(b + d->Name), dll)) continue;
        ot = (IMAGE_THUNK_DATA *)(b + d->OriginalFirstThunk);
        t = (IMAGE_THUNK_DATA *)(b + d->FirstThunk);
        for (; ot->u1.AddressOfData; ot++, t++) {
            IMAGE_IMPORT_BY_NAME *ibn;
            if (IMAGE_SNAP_BY_ORDINAL(ot->u1.Ordinal)) continue;
            ibn = (IMAGE_IMPORT_BY_NAME *)(b + ot->u1.AddressOfData);
            if (strcmp((char *)ibn->Name, fn)) continue;
            if (old) *old = (void *)t->u1.Function;
            { uint32_t v = (uint32_t)nf; wr_mem((uint32_t)&t->u1.Function, &v, 4); }
            return 1;
        }
    }
    return 0;
}

uint8_t *read_file(const char *name, DWORD *n)
{
    char p[MAX_PATH]; HANDLE h; uint8_t *b; DWORD k = 0;
    _snprintf(p, sizeof p, "%s%s", g_dir, name); p[MAX_PATH - 1] = 0;
    h = CreateFileA(p, GENERIC_READ, FILE_SHARE_READ, 0, OPEN_EXISTING, 0, 0);
    if (h == INVALID_HANDLE_VALUE) return 0;
    *n = GetFileSize(h, 0); b = (uint8_t *)malloc(*n + 4);
    if (b && (!ReadFile(h, b, *n, &k, 0) || k != *n)) { free(b); b = 0; }
    CloseHandle(h);
    if (b) memset(b + *n, 0, 4);
    return b;
}

static void init(void)
{
    char *p; HMODULE exe = GetModuleHandleA(0);
    GetModuleFileNameA(exe, g_gamedir, MAX_PATH - 16);
    p = strrchr(g_gamedir, '\\'); if (p) p[1] = 0;
    sprintf(g_dir, "%sRtK_JP\\", g_gamedir);
#ifdef RKJP_TEST
    InitializeCriticalSection(&g_logcs);
    test_init();
    g_en = GetEnvironmentVariableA("RKJP_EN", 0, 0) != 0;
#endif
    /* CT.exe（ClearType の補助ツール）など、ゲーム本体以外では何もしない */
    if (!GetModuleHandleA("t3dll.dll") || !GetModuleHandleA("Rtlib32.dll")) return;
    if (!text_init()) { glog("text_init failed"); return; }
    subs_init();
    movie_init();
    image_init();
    glog("patch enabled");
}

BOOL WINAPI DllMain(HINSTANCE h, DWORD r, LPVOID x)
{
    if (r == DLL_PROCESS_ATTACH) { DisableThreadLibraryCalls(h); proxy_init(); init(); }
    return TRUE;
}
