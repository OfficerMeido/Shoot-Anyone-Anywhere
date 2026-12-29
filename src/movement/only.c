/* No Movement Restrictions only: the movement part of killanyone as a mod of its own. This file gives it what killanyone.c gives the parts
   there (a log, a lock, the start). */
typedef unsigned long long u64;
typedef unsigned int u32;
typedef unsigned char u8;
typedef u64 SIZE_T;
typedef int BOOL;
typedef void *HANDLE;
typedef unsigned short WCHAR;
#define WINAPI __stdcall
#define IMPORT __declspec(dllimport)
IMPORT HANDLE WINAPI CreateFileW(const WCHAR *, u32, u32, void *, u32, u32, HANDLE);
IMPORT BOOL WINAPI WriteFile(HANDLE, const void *, u32, u32 *, void *);
IMPORT u32 WINAPI GetModuleFileNameW(HANDLE, WCHAR *, u32);
IMPORT BOOL WINAPI DisableThreadLibraryCalls(HANDLE);
#include "../ka.h"
void *memcpy(void *d, const void *s, SIZE_T n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, SIZE_T n) { u8 *a = d; while (n--) *a++ = (u8)c; return d; }
int _fltused = 0;

static HANDLE g_file = (HANDLE)-1;
void ka_log(int p, const char *s) {   /* only one thread logs at any time */
    (void)p; u32 n = 0, w; if (g_file == (HANDLE)-1) return;
    while (s[n]) n++;
    WriteFile(g_file, s, n, &w, 0);
}
int ka_standalone(int p) { (void)p; return 0; }
void ka_lock(void) {}
void ka_unlock(void) {}
void ka_start_movement(HANDLE);
BOOL WINAPI DllMain(HANDLE inst, u32 reason, void *res) {
    (void)res;
    if (reason == 1) {
        DisableThreadLibraryCalls(inst);
        static WCHAR m[600]; u32 n = GetModuleFileNameW(inst, m, 590), dot = n;
        for (u32 i = n; i > 0; i--) { if (m[i - 1] == '.') { dot = i - 1; break; } if (m[i - 1] == '\\' || m[i - 1] == '/') break; }
        const WCHAR *el = L".log"; for (u32 i = 0; i < 5; i++) m[dot + i] = el[i];
        g_file = CreateFileW(m, 0x40000000, 1, 0, 2, 0x80, 0);
        ka_start_movement(inst);
    }
    return 1;
}
