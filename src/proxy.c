/* dsound.dll の代理: システムの dsound.dll（SysWOW64）の全関数を中継する（tools/gen_proxy.py で生成） */
#include <windows.h>

static HMODULE g_real;
void *pf_DirectSoundCaptureCreate;
void *pf_DirectSoundCaptureCreate8;
void *pf_DirectSoundCaptureEnumerateA;
void *pf_DirectSoundCaptureEnumerateW;
void *pf_DirectSoundCreate;
void *pf_DirectSoundCreate8;
void *pf_DirectSoundEnumerateA;
void *pf_DirectSoundEnumerateW;
void *pf_DirectSoundFullDuplexCreate;
void *pf_DllCanUnloadNow;
void *pf_DllGetClassObject;
void *pf_GetDeviceID;

void proxy_init(void)
{
    char path[MAX_PATH];
    UINT n = GetSystemDirectoryA(path, MAX_PATH);
    lstrcpyA(path + n, "\\dsound.dll");
    g_real = LoadLibraryA(path);
    if (!g_real) return;
    pf_DirectSoundCaptureCreate = (void *)GetProcAddress(g_real, "DirectSoundCaptureCreate");
    pf_DirectSoundCaptureCreate8 = (void *)GetProcAddress(g_real, "DirectSoundCaptureCreate8");
    pf_DirectSoundCaptureEnumerateA = (void *)GetProcAddress(g_real, "DirectSoundCaptureEnumerateA");
    pf_DirectSoundCaptureEnumerateW = (void *)GetProcAddress(g_real, "DirectSoundCaptureEnumerateW");
    pf_DirectSoundCreate = (void *)GetProcAddress(g_real, "DirectSoundCreate");
    pf_DirectSoundCreate8 = (void *)GetProcAddress(g_real, "DirectSoundCreate8");
    pf_DirectSoundEnumerateA = (void *)GetProcAddress(g_real, "DirectSoundEnumerateA");
    pf_DirectSoundEnumerateW = (void *)GetProcAddress(g_real, "DirectSoundEnumerateW");
    pf_DirectSoundFullDuplexCreate = (void *)GetProcAddress(g_real, "DirectSoundFullDuplexCreate");
    pf_DllCanUnloadNow = (void *)GetProcAddress(g_real, "DllCanUnloadNow");
    pf_DllGetClassObject = (void *)GetProcAddress(g_real, "DllGetClassObject");
    pf_GetDeviceID = (void *)GetProcAddress(g_real, "GetDeviceID");
}

__declspec(naked) void p_DirectSoundCaptureCreate(void) { __asm { jmp dword ptr [pf_DirectSoundCaptureCreate] } }
__declspec(naked) void p_DirectSoundCaptureCreate8(void) { __asm { jmp dword ptr [pf_DirectSoundCaptureCreate8] } }
__declspec(naked) void p_DirectSoundCaptureEnumerateA(void) { __asm { jmp dword ptr [pf_DirectSoundCaptureEnumerateA] } }
__declspec(naked) void p_DirectSoundCaptureEnumerateW(void) { __asm { jmp dword ptr [pf_DirectSoundCaptureEnumerateW] } }
__declspec(naked) void p_DirectSoundCreate(void) { __asm { jmp dword ptr [pf_DirectSoundCreate] } }
__declspec(naked) void p_DirectSoundCreate8(void) { __asm { jmp dword ptr [pf_DirectSoundCreate8] } }
__declspec(naked) void p_DirectSoundEnumerateA(void) { __asm { jmp dword ptr [pf_DirectSoundEnumerateA] } }
__declspec(naked) void p_DirectSoundEnumerateW(void) { __asm { jmp dword ptr [pf_DirectSoundEnumerateW] } }
__declspec(naked) void p_DirectSoundFullDuplexCreate(void) { __asm { jmp dword ptr [pf_DirectSoundFullDuplexCreate] } }
__declspec(naked) void p_DllCanUnloadNow(void) { __asm { jmp dword ptr [pf_DllCanUnloadNow] } }
__declspec(naked) void p_DllGetClassObject(void) { __asm { jmp dword ptr [pf_DllGetClassObject] } }
__declspec(naked) void p_GetDeviceID(void) { __asm { jmp dword ptr [pf_GetDeviceID] } }
