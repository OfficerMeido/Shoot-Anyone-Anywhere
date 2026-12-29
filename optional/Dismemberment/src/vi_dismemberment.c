/* VI Dismemberment for VODKA and Tequila (GTA VI Xbox Series build 1.0.2.1, game_scarlett_master.exe).
   Port of VI-Patch Gore > "Dismemberment" (+ Gore dead bodies, Explosion dismemberment) to a native .asi mod.

   VODKA loads every .asi/.dll in its mods folder before it maps the game. This mod starts a thread that waits
   for the game image to appear in memory (TimeDateStamp 0x6AF783D4, SizeOfImage 0xB06D000), checks every byte
   it is going to change, and only then patches. A different game build changes nothing.

   Options: VI-Dismemberment.ini beside the mod (chance = 0..100, whole_limbs / protected_npcs / mission_npcs / dead_bodies / explosions = 1 or 0).
   Log: VI-Dismemberment.log beside the mod.

   No C runtime: built with clang (x86_64-pc-windows-msvc) + lld-link against kernel32 only. */

typedef unsigned long long u64;
typedef unsigned int u32;
typedef unsigned short u16;
typedef unsigned char u8;
typedef u64 SIZE_T;
typedef int BOOL;
typedef void *HANDLE;
typedef unsigned short WCHAR;

#define WINAPI __stdcall
#define IMPORT __declspec(dllimport)

typedef struct {
    void *BaseAddress, *AllocationBase;
    u32 AllocationProtect;
    u16 PartitionId;
    SIZE_T RegionSize;
    u32 State, Protect, Type;
} MBI;

IMPORT SIZE_T WINAPI VirtualQuery(const void *, MBI *, SIZE_T);
IMPORT void *WINAPI VirtualAlloc(void *, SIZE_T, u32, u32);
IMPORT BOOL WINAPI VirtualProtect(void *, SIZE_T, u32, u32 *);
IMPORT BOOL WINAPI ReadProcessMemory(HANDLE, const void *, void *, SIZE_T, SIZE_T *);
IMPORT HANDLE WINAPI GetCurrentProcess(void);
IMPORT BOOL WINAPI FlushInstructionCache(HANDLE, const void *, SIZE_T);
IMPORT HANDLE WINAPI CreateThread(void *, SIZE_T, u32(WINAPI *)(void *), void *, u32, u32 *);
IMPORT void WINAPI Sleep(u32);
IMPORT u64 WINAPI GetTickCount64(void);
IMPORT u32 WINAPI GetModuleFileNameW(HANDLE, WCHAR *, u32);
IMPORT HANDLE WINAPI GetModuleHandleW(const WCHAR *);
IMPORT HANDLE WINAPI CreateFileW(const WCHAR *, u32, u32, void *, u32, u32, HANDLE);
IMPORT BOOL WINAPI WriteFile(HANDLE, const void *, u32, u32 *, void *);
IMPORT BOOL WINAPI CloseHandle(HANDLE);
IMPORT u32 WINAPI GetPrivateProfileIntW(const WCHAR *, const WCHAR *, int, const WCHAR *);
IMPORT BOOL WINAPI DisableThreadLibraryCalls(HANDLE);
IMPORT BOOL WINAPI CreateDirectoryW(const WCHAR *, void *);
IMPORT short WINAPI GetAsyncKeyState(int);
IMPORT HANDLE WINAPI CreateToolhelp32Snapshot(u32, u32);
IMPORT BOOL WINAPI Thread32First(HANDLE, void *);
IMPORT BOOL WINAPI Thread32Next(HANDLE, void *);
IMPORT HANDLE WINAPI OpenThread(u32, BOOL, u32);
IMPORT u32 WINAPI SuspendThread(HANDLE);
IMPORT u32 WINAPI ResumeThread(HANDLE);
IMPORT BOOL WINAPI GetThreadContext(HANDLE, void *);
IMPORT BOOL WINAPI SetThreadContext(HANDLE, void *);
IMPORT void *WINAPI AddVectoredExceptionHandler(u32, long(WINAPI *)(void *));
IMPORT u32 WINAPI RemoveVectoredExceptionHandler(void *);
IMPORT u32 WINAPI GetCurrentThreadId(void);
IMPORT u32 WINAPI GetCurrentProcessId(void);
IMPORT u32 WINAPI GetPrivateProfileStringW(const WCHAR *, const WCHAR *, const WCHAR *, WCHAR *, u32, const WCHAR *);

#include "patches.h"

#define GAME_STAMP 0x6AF783D4u
#define GAME_SIZE 0xB06D000u
#define VERSION "1.3"

void *memcpy(void *d, const void *s, SIZE_T n) { u8 *a = d; const u8 *b = s; while (n--) *a++ = *b++; return d; }
void *memset(void *d, int c, SIZE_T n) { u8 *a = d; while (n--) *a++ = (u8)c; return d; }
int _fltused = 0;

static HANDLE g_self;
static WCHAR g_ini[600], g_log[600];
static HANDLE g_logf = (HANDLE)-1;

static void logs(const char *s) {
    if (g_logf == (HANDLE)-1) return;
    u32 n = 0, w;
    while (s[n]) n++;
    WriteFile(g_logf, s, n, &w, 0);
}
static void logx(u64 v) {
    char b[19], *p = b + 18;
    *p = 0;
    do { *--p = "0123456789ABCDEF"[v & 15]; v >>= 4; } while (v);
    *--p = 'x'; *--p = '0';
    logs(p);
}
static void logd(u64 v) {
    char b[21], *p = b + 20;
    *p = 0;
    do { *--p = (char)('0' + v % 10); v /= 10; } while (v);
    logs(p);
}
static int peek(u64 addr, void *out, SIZE_T n) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), (const void *)addr, out, n, &got) && got == n;
}
static int same(const u8 *a, const u8 *b, u32 n) { while (n--) if (*a++ != *b++) return 0; return 1; }

static int fix_on[NFIX];
static u32 g_chance;
static volatile u32 g_cnt[3];   /* limb checks: allowed, refused by the game, protected (the character being played) */

static void paths(void) {
    WCHAR m[600];
    u32 n = GetModuleFileNameW(g_self, m, 590), dot = n;
    for (u32 i = n; i > 0; i--) { if (m[i - 1] == '.') { dot = i - 1; break; } if (m[i - 1] == '\\' || m[i - 1] == '/') break; }
    const WCHAR *ei = L".ini", *el = L".log";
    for (u32 i = 0; i < dot; i++) g_ini[i] = g_log[i] = m[i];
    for (u32 i = 0; i < 5; i++) { g_ini[dot + i] = ei[i]; g_log[dot + i] = el[i]; }
}

static void options(void) {
    const WCHAR *S = L"Dismemberment";
    int all = (int)GetPrivateProfileIntW(S, L"enabled", 1, g_ini);
    g_chance = GetPrivateProfileIntW(S, L"chance", 25, g_ini);
    if (g_chance > 100) g_chance = 100;
    fix_on[1] = all && g_chance > 0;
    fix_on[2] = all && GetPrivateProfileIntW(S, L"whole_limbs", 1, g_ini) != 0;
    fix_on[3] = all && GetPrivateProfileIntW(S, L"protected_npcs", 1, g_ini) != 0;
    fix_on[4] = all && GetPrivateProfileIntW(S, L"dead_bodies", 1, g_ini) != 0;
    fix_on[5] = all && GetPrivateProfileIntW(S, L"explosions", 1, g_ini) != 0;
    fix_on[6] = all && GetPrivateProfileIntW(S, L"mission_npcs", 1, g_ini) != 0;
}

/* Tequila native: the program that loads this mod is the game itself (a copy of the game's exe with two sections added at its end, so a
   larger SizeOfImage; nothing in it has moved). Elsewhere the game is an image that the program loads. */
static u64 own_game(void) {
    u64 b = (u64)GetModuleHandleW(0); u8 h[2]; u32 pe, id[2];
    if (b && peek(b, h, 2) && h[0] == 'M' && h[1] == 'Z' && peek(b + 0x3c, &pe, 4) && pe < 0x1000 &&
        peek(b + pe + 8, &id[0], 4) && peek(b + pe + 0x50, &id[1], 4) && id[0] == GAME_STAMP && id[1] >= GAME_SIZE && id[1] < GAME_SIZE + 0x1000000u) return b;
    return 0;
}
/* There this runs while the mod is being loaded, before the game's first instruction and before Tequila makes its own changes, so nobody else is
   writing to the code. What has to go on during play gets a thread of its own. */
static void run(u32(WINAPI *f)(void *), void *arg) { HANDLE t = CreateThread(0, 0, f, arg, 0, 0); if (t) CloseHandle(t); }

static u64 find_game(void) {
    u64 mine = own_game(); if (mine) return mine;
    u64 own = (u64)GetModuleHandleW(0), me = (u64)g_self, a = 0x10000;
    MBI m;
    while (a < 0x7FFFFFFF0000ull && VirtualQuery((void *)a, &m, sizeof m)) {
        u64 b = (u64)m.BaseAddress, sz = m.RegionSize ? m.RegionSize : 0x1000;
        if (m.State == 0x1000 && b == (u64)m.AllocationBase && b != own && b != me) {
            u8 h[2]; u32 pe, id[2];
            if (peek(b, h, 2) && h[0] == 'M' && h[1] == 'Z' && peek(b + 0x3c, &pe, 4) && pe < 0x1000 &&
                peek(b + pe + 8, &id[0], 4) && peek(b + pe + 0x50, &id[1], 4) && id[0] == GAME_STAMP && id[1] == GAME_SIZE)
                return b;
        }
        a = b + sz;
    }
    return 0;
}

static u8 *alloc_near(u64 base) {
    u64 above = (base + GAME_SIZE + 0xFFFF) & ~0xFFFFull, below = base & ~0xFFFFull;
    for (u64 i = 0; i < 0x4000; i++) {
        void *p = VirtualAlloc((void *)(above + i * 0x10000), 0x1000, 0x3000, 0x40);
        if (p) return p;
        if (below > (i + 1) * 0x10000 + 0x10000) {
            p = VirtualAlloc((void *)(below - (i + 1) * 0x10000), 0x1000, 0x3000, 0x40);
            if (p) return p;
        }
    }
    return 0;
}

static void write_code(u64 at, const u8 *src, u32 n) {
    u32 old, tmp;
    VirtualProtect((void *)at, n, 0x40, &old);
    memcpy((void *)at, src, n);
    VirtualProtect((void *)at, n, old, &tmp);
    FlushInstructionCache(GetCurrentProcess(), (void *)at, n);
}

#define NP (sizeof PATCHES / sizeof PATCHES[0])

static int check(u64 base, int *bad) {
    int done = 0, want = 0;
    for (u32 i = 0; i < NP; i++) {
        const struct patch *p = &PATCHES[i];
        if (!fix_on[p->fix]) continue;
        want++;
        u8 cur[32];
        if (!peek(base + p->rva, cur, p->n)) { *bad = (int)i; return 1; }
        if (same(cur, p->orig, p->n)) continue;
        if ((p->kind == 'b' && same(cur, p->new_, p->n)) || (p->kind == 'h' && cur[0] == 0xE9)) { done++; continue; }
        *bad = (int)i;
        return 1;
    }
    return want && done == want ? 2 : 0;
}

static u8 *g_cave;
static int patch(u64 base) {
    u8 *cave = 0;
    for (u32 i = 0; i < NP; i++) if (fix_on[PATCHES[i].fix] && PATCHES[i].kind == 'h') { cave = alloc_near(base); break; }
    int made = 0;
    for (u32 i = 0; i < NP; i++) {
        const struct patch *p = &PATCHES[i];
        if (!fix_on[p->fix]) continue;
        if (p->kind == 'b') {
            write_code(base + p->rva, p->new_, p->n);
        } else {
            if (!cave) { logs("  no memory near the game for the caves; part "); logd(p->fix); logs(" left out\r\n"); continue; }
            u8 *c = cave + p->cave_off;
            memcpy(c, p->cave, p->cave_len);
            for (u32 k = 0; k < p->nslots; k++) {
                u64 v = base + p->slots[k];
                memcpy(c + p->cave_len - 8 * p->nslots + 8 * k, &v, 8);
            }
            if (p->fix == 1) {                       /* the chance, as a float 0..1, in front of the slot */
                float f = (float)g_chance / 100.0f;
                memcpy(c + p->cave_len - 16, &f, 4);
            }
            if (p->rva == 0x33A9685) { u64 v = (u64)g_cnt; memcpy(c + p->cave_len - 32, &v, 8); }
            u64 at = base + p->rva;
            long long rel = (long long)(u64)c - (long long)(at + 5);
            if (rel > 0x7FFFFFFFll || rel < -0x80000000ll) { logs("  cave out of reach; part "); logd(p->fix); logs(" left out\r\n"); continue; }
            u8 j[32];
            j[0] = 0xE9;
            u32 r = (u32)rel;
            memcpy(j + 1, &r, 4);
            for (u32 k = 5; k < p->n; k++) j[k] = 0x90;
            write_code(at, j, p->n);
        }
        made++;
    }
    if (cave) { u32 old; VirtualProtect(cave, 0x1000, 0x20, &old); FlushInstructionCache(GetCurrentProcess(), cave, 0x1000); }
    g_cave = cave;
    for (int f = 1; f < NFIX; f++) {
        logs(fix_on[f] ? "  on   " : "  off  "); logs(FIX_NAME[f]);
        if (f == 1 && fix_on[1]) { logs("  [chance "); logd(g_chance); logs("%]"); }
        logs("\r\n");
    }
    return made;
}

static u64 g_start;
static void loop(void) {
    if (fix_on[6]) for (u32 a = 0, b = 0, d = 0, lines = 0; lines < 500; Sleep(2000)) {
        if (g_cnt[0] == a && g_cnt[1] == b && g_cnt[2] == d) continue;
        a = g_cnt[0]; b = g_cnt[1]; d = g_cnt[2]; lines++;
        logs("  t="); logd((GetTickCount64() - g_start) / 1000); logs("s limb checks: allowed "); logd(a); logs(", refused by the game "); logd(b); logs(", protected "); logd(d); logs("\r\n");
    }
}
static u32 WINAPI later(void *arg) { (void)arg; loop(); CloseHandle(g_logf); return 0; }
static u32 WINAPI worker(void *arg) {
    int now = arg != 0;
    paths();
    g_logf = CreateFileW(g_log, 0x40000000, 1, 0, 2, 0x80, 0);
    logs("VI Dismemberment " VERSION " for VODKA and Tequila (GTA VI Xbox Series 1.0.2.1)\r\n");
    options();
    int any = 0;
    for (int i = 1; i < NFIX; i++) any |= fix_on[i];
    if (!any) { logs("everything is off in the ini; nothing to do\r\n"); CloseHandle(g_logf); return 0; }
    u64 start = GetTickCount64(), base = 0;
    int reported = -1;
    while (GetTickCount64() - start < 30ull * 60 * 1000) {
        if (!base) base = find_game();
        if (base) {
            int bad = -1, r = check(base, &bad);
            if (r == 2) { logs("game at "); logx(base); logs(": already patched\r\n"); break; }
            if (r == 0) {
                logs("game at "); logx(base); if (now) logs(" (Tequila native: the program is the game)"); logs("\r\n");
                int n = patch(base);
                logs("patched ("); logd((u64)n); logs(" changes)\r\n");
                g_start = start;
                if (now) { run(later, 0); return 0; }
                loop();
                break;
            }
            if (now) { CloseHandle(g_logf); run(worker, 0); return 0; }   /* the code is not the original yet: wait for it as elsewhere */
            if (bad != reported && GetTickCount64() - start > 20000) {
                reported = bad;
                logs("game at "); logx(base); logs(": code differs at +"); logx(PATCHES[bad].rva);
                logs(" (part "); logd((u64)PATCHES[bad].fix); logs("); still waiting. A different game build is not supported.\r\n");
            }
        }
        Sleep(1);
    }
    if (!base) logs("game image not found in memory within 30 minutes; nothing patched\r\n");
    else if (reported >= 0 && GetTickCount64() - start >= 30ull * 60 * 1000) logs("gave up after 30 minutes; nothing patched\r\n");
    CloseHandle(g_logf);
    return 0;
}

BOOL WINAPI DllMain(HANDLE inst, u32 reason, void *res) {
    (void)res;
    if (reason == 1) {
        g_self = inst;
        DisableThreadLibraryCalls(inst);
        if (own_game()) worker((void *)1); else run(worker, 0);
    }
    return 1;
}
