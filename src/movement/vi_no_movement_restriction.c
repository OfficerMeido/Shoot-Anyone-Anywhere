/* VI No Movement Restriction for VODKA and Tequila (GTA VI Xbox Series build 1.0.2.1, game_scarlett_master.exe).
   The player character moves inside buildings as outside: no forced slow walk, no scripted control lock,
   running and sprinting indoors.

   VODKA loads every .asi/.dll in its mods folder before it maps the game. This mod starts a thread that waits
   for the game image to appear in memory (TimeDateStamp 0x6AF783D4, SizeOfImage 0xB06D000), checks every byte
   it is going to change, and only then patches. A different game build changes nothing.

   Parts:
   1  control lock: 'player control restricted' 0xEA540 always answers no.
   2  the no-movement area rule 31 is ignored in the player's restriction check 0xEA470.
   3  the area-rule query 0x4F68BD0 answers no for the player character for the rules in area_rules
      (a building's slow-walk / no-movement rules). NPCs keep them.
   4  ped config flags of the player character, a few times a second: PCF_CanSprintInInterior (535) kept on,
      PCF_EnableShopSpeedRestrictions (507) kept off. The flags component (type 0x40, getter 0x4EF6280) holds two
      bitsets, +0x10 (what SET_PED_CONFIG_FLAG 0x1267370 writes) and +0x9C; a flag reads as set when either bit is
      set (GET_PED_CONFIG_FLAG 0x2145910). For these two flags the game's setter has no side effects.

   Options: VI-NoMovementRestriction.ini beside the mod. Log: VI-NoMovementRestriction.log beside the mod.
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
IMPORT u32 WINAPI GetFileAttributesW(const WCHAR *);
IMPORT u32 WINAPI GetModuleFileNameW(HANDLE, WCHAR *, u32);
IMPORT HANDLE WINAPI GetModuleHandleW(const WCHAR *);
IMPORT HANDLE WINAPI CreateFileW(const WCHAR *, u32, u32, void *, u32, u32, HANDLE);
IMPORT BOOL WINAPI WriteFile(HANDLE, const void *, u32, u32 *, void *);
IMPORT BOOL WINAPI CloseHandle(HANDLE);
IMPORT u32 WINAPI GetPrivateProfileIntW(const WCHAR *, const WCHAR *, int, const WCHAR *);
IMPORT u32 WINAPI GetPrivateProfileStringW(const WCHAR *, const WCHAR *, const WCHAR *, WCHAR *, u32, const WCHAR *);
IMPORT BOOL WINAPI DisableThreadLibraryCalls(HANDLE);

#include "../ka.h"
#include "patches.h"

#define GAME_STAMP 0x6AF783D4u
#define GAME_SIZE 0xB06D000u
#ifndef VERSION
#define VERSION "1.0"
#endif
#define PED_GLOBAL 0xAB56E38u      /* player ped pointer */
#define FLAGS_COMP 0x4EF6280u      /* ped id -> ped config flags component */
#define DEFAULT_RULES L"1,5,6,9,10,14,22,23,31,55,56,62,74"

void *memcpy(void *, const void *, SIZE_T);
void *memset(void *, int, SIZE_T);

static HANDLE g_self;
static WCHAR g_ini[600], g_log[600];

static void logs(const char *s) { ka_log(KA_MOVEMENT, s); }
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
static void logw(const WCHAR *w) { char t[2]; t[1] = 0; for (; *w; w++) { t[0] = *w < 128 ? (char)*w : '?'; logs(t); } }
static int peek(u64 addr, void *out, SIZE_T n) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), (const void *)addr, out, n, &got) && got == n;
}
static int same(const u8 *a, const u8 *b, u32 n) { while (n--) if (*a++ != *b++) return 0; return 1; }

static int fix_on[NFIX];
static u32 g_rmask[3];
static int g_sprint, g_shop;

static void paths(void) {
    WCHAR m[600];
    u32 n = GetModuleFileNameW(g_self, m, 590), dot = n;
    for (u32 i = n; i > 0; i--) { if (m[i - 1] == '.') { dot = i - 1; break; } if (m[i - 1] == '\\' || m[i - 1] == '/') break; }
    const WCHAR *ei = L".ini", *el = L".log";
    for (u32 i = 0; i < dot; i++) g_ini[i] = g_log[i] = m[i];
    for (u32 i = 0; i < 5; i++) { g_ini[dot + i] = ei[i]; g_log[dot + i] = el[i]; }
}

static void options(void) {
    const WCHAR *S = L"NoMovementRestriction";
    int all = (int)GetPrivateProfileIntW(S, L"enabled", 1, g_ini);
    fix_on[1] = all && GetPrivateProfileIntW(S, L"control_lock", 1, g_ini) != 0;
    fix_on[2] = all && GetPrivateProfileIntW(S, L"area_rule", 1, g_ini) != 0;
    WCHAR b[256];
    GetPrivateProfileStringW(S, L"area_rules", DEFAULT_RULES, b, 255, g_ini);
    u32 v = 0; int have = 0;
    for (int i = 0;; i++) {
        WCHAR ch = b[i];
        if (ch >= '0' && ch <= '9') { v = v * 10 + (u32)(ch - '0'); have = 1; continue; }
        if (have && v < 96) g_rmask[v / 32] |= 1u << (v % 32);
        v = 0; have = 0;
        if (!ch) break;
    }
    fix_on[3] = all && (g_rmask[0] | g_rmask[1] | g_rmask[2]) != 0;
    g_sprint = all && GetPrivateProfileIntW(S, L"sprint_indoors", 1, g_ini) != 0;
    g_shop = all && GetPrivateProfileIntW(S, L"run_in_shops", 1, g_ini) != 0;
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
    ka_lock();
    VirtualProtect((void *)at, n, 0x40, &old);
    memcpy((void *)at, src, n);
    VirtualProtect((void *)at, n, old, &tmp);
    FlushInstructionCache(GetCurrentProcess(), (void *)at, n);
    ka_unlock();
}

#define NP (sizeof PATCHES / sizeof PATCHES[0])

/* 0 = all original (patch now), 2 = already patched, 1 = code differs (another build or not mapped yet) */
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

static volatile u32 *g_rule_hits;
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
            if (!cave) { logs("  no memory near the game for the hook; part "); logd(p->fix); logs(" left out\r\n"); fix_on[p->fix] = 0; continue; }
            u8 *c = cave + p->cave_off;
            memcpy(c, p->cave, p->cave_len);
            for (u32 k = 0; k < p->nslots; k++) {
                u64 v = base + p->slots[k];
                memcpy(c + p->cave_len - 8 * p->nslots + 8 * k, &v, 8);
            }
            if (p->fix == 3) { memcpy(c + p->cave_len - 32, g_rmask, 12); g_rule_hits = (volatile u32 *)(c + p->cave_len - 20); }
            u64 at = base + p->rva;
            long long rel = (long long)(u64)c - (long long)(at + 5);
            if (rel > 0x7FFFFFFFll || rel < -0x80000000ll) { logs("  hook out of reach; part "); logd(p->fix); logs(" left out\r\n"); fix_on[p->fix] = 0; continue; }
            u8 j[32];
            j[0] = 0xE9;
            u32 r = (u32)rel;
            memcpy(j + 1, &r, 4);
            for (u32 k = 5; k < p->n; k++) j[k] = 0x90;
            FlushInstructionCache(GetCurrentProcess(), c, p->cave_len);
            write_code(at, j, p->n);
        }
        made++;
    }
    for (int f = 1; f < NFIX; f++) {
        logs(fix_on[f] ? "  on   " : "  off  "); logs(FIX_NAME[f]);
        if (f == 3 && fix_on[3]) { logs("  [rules"); for (int r = 0; r < 96; r++) if (g_rmask[r / 32] >> (r % 32) & 1) { logs(" "); logd((u64)r); } logs("]"); }
        logs("\r\n");
    }
    logs(g_sprint ? "  on   " : "  off  "); logs("ped config flag PCF_CanSprintInInterior (535) kept on for the player character (sprint indoors)\r\n");
    logs(g_shop ? "  on   " : "  off  "); logs("ped config flag PCF_EnableShopSpeedRestrictions (507) kept off for the player character (run in shops)\r\n");
    return made;
}

typedef u64 (*getcomp_t)(u32);
static void flag_loop(u64 base) {
    if (!g_sprint && !g_shop) return;
    u32 sets = 0, clears = 0, logged = 0;
    u64 last_log = GetTickCount64();
    for (;;) {
        Sleep(250);
        u64 ped = 0; u32 id = 0;
        if (!peek(base + PED_GLOBAL, &ped, 8) || !ped || !peek(ped + 0x9C, &id, 4) || (id & 0x3E0000) != 0x60000) continue;
        u64 comp = ((getcomp_t)(base + FLAGS_COMP))(id);
        if (!comp) continue;
        if (g_sprint) {   /* 535: word 16, bit 23 */
            volatile u32 *a = (volatile u32 *)(comp + 0x10 + (535 >> 5) * 4);
            u32 bit = 1u << (535 & 31);
            if (!(*a & bit)) { __sync_fetch_and_or(a, bit); sets++; }
        }
        if (g_shop) {     /* 507: word 15, bit 27 */
            volatile u32 *a = (volatile u32 *)(comp + 0x10 + (507 >> 5) * 4), *b = (volatile u32 *)(comp + 0x9C + (507 >> 5) * 4);
            u32 bit = 1u << (507 & 31);
            if ((*a | *b) & bit) { __sync_fetch_and_and(a, ~bit); __sync_fetch_and_and(b, ~bit); clears++; }
        }
        u64 now = GetTickCount64();
        if (logged < 20 && now - last_log >= 60000) {   /* a line a minute for the first 20 minutes */
            last_log = now; logged++;
            logs("  t="); logd(now / 1000); logs("s  sprint flag set again "); logd(sets); logs(" times, shop speed flag cleared "); logd(clears);
            logs(" times, building rules answered no "); logd(g_rule_hits ? *g_rule_hits : 0); logs(" times\r\n");
        }
    }
}

static u32 WINAPI later(void *arg) { flag_loop((u64)arg); return 0; }
static u32 WINAPI worker(void *arg) {
    int now = arg != 0;
    paths();
    logs("VI No Movement Restriction " VERSION " for VODKA and Tequila (GTA VI Xbox Series 1.0.2.1)\r\n");
    options();
    int any = g_sprint || g_shop;
    for (int i = 1; i < NFIX; i++) any |= fix_on[i];
    if (!any) { logs("everything is off in the ini; nothing to do\r\n"); return 0; }
    u64 start = GetTickCount64(), base = 0;
    int reported = -1;
    while (GetTickCount64() - start < 30ull * 60 * 1000) {
        if (!base) base = find_game();
        if (base) {
            int bad = -1, r = check(base, &bad);
            if (r == 2) { logs("game at "); logx(base); logs(": already patched\r\n"); if (now) { run(later, (void *)base); return 0; } flag_loop(base); break; }
            if (r == 0) {
                if (ka_standalone(KA_MOVEMENT)) return 0;
                logs("game at "); logx(base); if (now) logs(" (Tequila native: the program is the game)"); logs("\r\n");
                int n = patch(base);
                logs("patched ("); logd((u64)n); logs(" changes)\r\n");
                if (now) { run(later, (void *)base); return 0; }
                flag_loop(base);
                break;
            }
            if (now) { run(worker, 0); return 0; }   /* the code is not the original yet: wait for it as elsewhere */
            if (bad != reported && GetTickCount64() - start > 20000) {
                reported = bad;
                logs("game at "); logx(base); logs(": code differs at +"); logx(PATCHES[bad].rva);
                logs(" (part "); logd((u64)PATCHES[bad].fix); logs("); still waiting. A different game build is not supported.\r\n");
            }
        }
        Sleep(1);
    }
    if (!base) logs("game image not found in memory within 30 minutes; nothing patched\r\n");
    else if (reported >= 0) logs("gave up after 30 minutes; nothing patched\r\n");
   
    return 0;
}

void ka_start_movement(HANDLE inst) {
    g_self = inst;
    if (own_game()) worker((void *)1); else run(worker, 0);
}
