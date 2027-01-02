/* killanyone for VODKA (GTA VI Xbox Series build 1.0.2.1, game_scarlett_master.exe): VI Weapons Anywhere 2.3, VI Cover 1.0 and
   VI No Movement Restriction 1.0 and VI Free Cutscene in one .asi. Each part keeps its own source file, its own thread and its own section in
   killanyone.ini (optional: without it everything recommended is on); this file starts them and holds what they share (log, lock, check for the separate mods).
   No C runtime: built with clang (x86_64-pc-windows-msvc) + lld-link against kernel32 only. */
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
IMPORT u32 WINAPI GetFileAttributesW(const WCHAR *);
IMPORT u32 WINAPI GetModuleFileNameW(HANDLE, WCHAR *, u32);
IMPORT HANDLE WINAPI GetModuleHandleW(const WCHAR *);
IMPORT BOOL WINAPI DisableThreadLibraryCalls(HANDLE);
IMPORT void WINAPI Sleep(u32);
#include "ka.h"
volatile unsigned long long ka_foe; volatile unsigned ka_foe_at, ka_fight;
#define VERSION "1.6"

/* the compiler may emit calls to these */
void *memcpy(void *d, const void *s, SIZE_T n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, SIZE_T n) { u8 *a = d; while (n--) *a++ = (u8)c; return d; }
int _fltused = 0;

static volatile int g_wlock, g_llock;
static void lock(volatile int *l) { while (__sync_lock_test_and_set(l, 1)) Sleep(0); }
static void unlock(volatile int *l) { __sync_lock_release(l); }
void ka_lock(void) { lock(&g_wlock); }
void ka_unlock(void) { unlock(&g_wlock); }

static HANDLE g_file = (HANDLE)-1;
static struct { u32 n; char b[1000]; } g_line[5];
static const char *const g_mark[5] = {"[weapons]  ", "[cover]    ", "[movement] ", "[scenes]   ", ""};
static void flush(int p) {
    u32 w, k = 0; char o[1020];
    for (const char *m = g_mark[p]; *m; m++) o[k++] = *m;
    memcpy(o + k, g_line[p].b, g_line[p].n);
    lock(&g_llock); WriteFile(g_file, o, k + g_line[p].n, &w, 0); unlock(&g_llock);
    g_line[p].n = 0;
}
/* each part logs from one thread, piece by piece; a line is written when it is complete */
void ka_log(int p, const char *s) {
    if (g_file == (HANDLE)-1) return;
    for (; *s; s++) {
        g_line[p].b[g_line[p].n++] = *s;
        if (*s == '\n' || g_line[p].n == sizeof g_line[p].b) flush(p);
    }
}

int ka_standalone(int p) {
    static const WCHAR *const name[5] = {L"VI-WeaponsAnywhere.asi", L"VI-Cover.asi", L"VI-NoMovementRestriction.asi", L"VI-FreeCutscene.asi", L"NoMovementRestrictions.asi"};
    for (int i = p; i < 5; i += p == KA_MOVEMENT ? 2 : 5) if (GetModuleHandleW(name[i])) {
        ka_log(p, "OFF: "); char c[2] = {0, 0}; for (const WCHAR *q = name[i]; *q; q++) { c[0] = (char)*q; ka_log(p, c); }
        ka_log(p, " is installed too and does this job. killanyone already has it built in: remove the separate mod.\r\n");
        return 1;
    }
    return 0;
}

void ka_start_weapons(HANDLE), ka_start_cover(HANDLE), ka_start_movement(HANDLE), ka_start_scenes(HANDLE);
BOOL WINAPI DllMain(HANDLE inst, u32 reason, void *res) {
    (void)res;
    if (reason == 1) {
        DisableThreadLibraryCalls(inst);
        static WCHAR m[600]; u32 n = GetModuleFileNameW(inst, m, 590), dot = n;
        for (u32 i = n; i > 0; i--) { if (m[i - 1] == '.') { dot = i - 1; break; } if (m[i - 1] == '\\' || m[i - 1] == '/') break; }
        const WCHAR *ei = L".ini"; for (u32 i = 0; i < 5; i++) m[dot + i] = ei[i];
        int have = GetFileAttributesW(m) != 0xFFFFFFFFu;
        const WCHAR *el = L".log"; for (u32 i = 0; i < 5; i++) m[dot + i] = el[i];
        g_file = CreateFileW(m, 0x40000000, 1, 0, 2, 0x80, 0);   /* GENERIC_WRITE, share read, CREATE_ALWAYS */
        ka_log(KA_MAIN, "killanyone " VERSION " for VODKA and Tequila (GTA VI Xbox Series 1.0.2.1): weapons anywhere, cover, no movement restrictions, scenes\r\n");
        ka_log(KA_MAIN, have ? "settings: from the .ini next to the mod\r\n" : "settings: built in, everything on (no .ini needed)\r\n");
        ka_start_movement(inst); ka_start_weapons(inst); ka_start_cover(inst); ka_start_scenes(inst);
    }
    return 1;
}
