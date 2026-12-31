/* VI Weapons Anywhere for VODKA and Tequila (GTA VI Xbox Series build 1.0.2.1, game_scarlett_master.exe).
   Port of VI-Patch "Weapons anywhere" (PS5 fixes 1-4 and 6-11) to a native .asi / .dll mod.

   VODKA loads every .asi/.dll in its mods folder before it maps the game. This mod starts a thread that waits
   for the game image to appear in memory (TimeDateStamp 0x6AF783D4, SizeOfImage 0xB06D000), checks every byte
   it is going to change, and only then patches. A different game build changes nothing.

   Options: section [WeaponsAnywhere] of killanyone.ini beside the mod (optional).
   Log: killanyone.log beside the mod.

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
IMPORT u32 WINAPI GetPrivateProfileStringW(const WCHAR *, const WCHAR *, const WCHAR *, WCHAR *, u32, const WCHAR *);

#include "../ka.h"
#include "patches.h"

#define GAME_STAMP 0x6AF783D4u
#define GAME_SIZE 0xB06D000u
#define VERSION "2.3"

/* the compiler may emit calls to these */
void *memcpy(void *, const void *, SIZE_T);
void *memset(void *, int, SIZE_T);

static HANDLE g_self;
static WCHAR g_ini[600], g_log[600];

static void logs(const char *s) { ka_log(KA_WEAPONS, s); }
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

static int fix_on[28];
static u8 *g_dl; static u32 g_dl_len; static volatile u64 *g_pp[32]; static int g_npp, g_nway; static volatile u64 *g_pickin, *g_leavein, *g_animin, *g_deadin, *g_dyin, *g_posein, *g_deafin, *g_way[16]; static volatile u32 g_focus[16], g_fled[512];
static volatile u8 *g_mel[2]; static int g_nmel;
static volatile u8 *g_rwatch[2]; static int g_nrw;
static volatile u8 *g_tl[16]; static u64 tl_base; static int g_ntl;
static volatile u8 *tl_force;
static volatile u8 *g_flag[3], *g_shot, *g_atk, *g_probe, *g_ask, *g_equip; static int g_nflag;
static u32 g_f20; static u64 g_zfon[3]; static volatile u64 *g_zfonp[3];
static volatile u64 *g_z1, *g_z2;
/* test35: parts 1 and 3 of fix 20 are switched on only while fix 18 sees the zone's per-frame weapon block (the player
   is inside the zone); at mission start and outside the zone their calls go through untouched */
static void zone_tick(void) {
    static u64 last_c, last_ms; static int act;
    if (!g_z1) return;
    u64 now = GetTickCount64(), c = g_z1[0];
    if (c != last_c) { last_c = c; last_ms = now; }
    int a = now - last_ms < 300 && c > 0;
    if (a == act) return;
    act = a;
    for (int z = 0; z < 3; z += 2) if (g_zfonp[z]) *g_zfonp[z] = a ? g_zfon[z] : 0;
} static volatile u32 *g_curscript;
static volatile u64 *g_zf[3], *g_zfr[3]; static volatile u32 *g_zfw[3]; static int g_nzf;
static volatile u64 *g_cs;
static volatile u64 *g_wl;
static volatile u64 *g_uw;

static u8 *g_cave;
static volatile u64 *g_pcomp, *g_rulecount, *g_npccount;
static volatile u32 *g_rawrules, *g_allp, *g_seen;
static void rule_list(const WCHAR *key, const WCHAR *def, u32 *m, const char *what);

static void paths(void) {
    WCHAR m[600];
    u32 n = GetModuleFileNameW(g_self, m, 590), dot = n;
    for (u32 i = n; i > 0; i--) { if (m[i - 1] == '.') { dot = i - 1; break; } if (m[i - 1] == '\\' || m[i - 1] == '/') break; }
    const WCHAR *ei = L".ini", *el = L".log";
    for (u32 i = 0; i < dot; i++) g_ini[i] = g_log[i] = m[i];
    for (u32 i = 0; i < 5; i++) { g_ini[dot + i] = ei[i]; g_log[dot + i] = el[i]; }
}

static void options(void) {
    static const WCHAR *const key[13] = {0, L"fix1", L"fix2", L"fix3", L"fix4", L"fix5", L"fix6", L"fix7", L"fix8", L"fix9", L"fix10", L"fix11", L"fix12"};
    int all = (int)GetPrivateProfileIntW(L"WeaponsAnywhere", L"enabled", 1, g_ini);
    for (int i = 1; i < 13; i++) fix_on[i] = all && GetPrivateProfileIntW(L"WeaponsAnywhere", key[i], 1, g_ini) != 0;
    g_f20 = GetPrivateProfileIntW(L"WeaponsAnywhere", L"fix20", 2, g_ini);
    fix_on[20] = all && g_f20 != 0;
    fix_on[24] = all && GetPrivateProfileIntW(L"WeaponsAnywhere", L"fix24", 1, g_ini) != 0;
    fix_on[25] = all && GetPrivateProfileIntW(L"WeaponsAnywhere", L"hit_friends", 1, g_ini) != 0;
    fix_on[27] = all;
    fix_on[23] = all && GetPrivateProfileIntW(L"WeaponsAnywhere", L"fix23", 0, g_ini) != 0;
    fix_on[22] = all && GetPrivateProfileIntW(L"WeaponsAnywhere", L"indoor_rules", 1, g_ini) != 0;   /* 2.3 */
    fix_on[18] = all && GetPrivateProfileIntW(L"WeaponsAnywhere", L"fix18", 1, g_ini) != 0;
    fix_on[19] = all && GetPrivateProfileIntW(L"WeaponsAnywhere", L"fix19", 1, g_ini) != 0;
    fix_on[13] = fix_on[20] || fix_on[18] || fix_on[19];   /* fixes 18-20 need the native-call hook to know which script is running */
    fix_on[17] = all && GetPrivateProfileIntW(L"WeaponsAnywhere", L"fix17", 1, g_ini) != 0;
    fix_on[16] = all && GetPrivateProfileIntW(L"WeaponsAnywhere", L"fix16", 1, g_ini) != 0;
    fix_on[15] = all && GetPrivateProfileIntW(L"WeaponsAnywhere", L"fix15", 1, g_ini) != 0;
}

/* The game image: a committed allocation whose first page is a PE header with this build's id. */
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

_Static_assert(CAVE_BYTES <= 0x20000, "cave allocation too small");
/* Memory within rel32 reach of the image for the caves. */
static u8 *alloc_near(u64 base) {
    u64 above = (base + GAME_SIZE + 0xFFFF) & ~0xFFFFull, below = base & ~0xFFFFull;
    for (u64 i = 0; i < 0x4000; i++) {
        void *p = VirtualAlloc((void *)(above + i * 0x10000), 0x20000, 0x3000, 0x40);
        if (p) return p;
        if (below > (i + 2) * 0x10000 + 0x10000) {
            p = VirtualAlloc((void *)(below - (i + 2) * 0x10000), 0x20000, 0x3000, 0x40);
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

/* 0 = all wanted patches match the original code, 1 = some differ (not yet copied, or another build), 2 = already patched */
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

static int g_detail;   /* task_log = 1: the detailed test lines in the log */
#include "hits.h"
static int patch(u64 base) {
    u8 *cave = 0; tl_base = base;
    for (u32 i = 0; i < NP; i++) if (fix_on[PATCHES[i].fix] && PATCHES[i].kind == 'h') { cave = alloc_near(base); break; }
    int made = 0;
    for (u32 i = 0; i < NP; i++) {
        const struct patch *p = &PATCHES[i];
        if (!fix_on[p->fix]) continue;
        if (p->kind == 'b') {
            write_code(base + p->rva, p->new_, p->n);
        } else {
            if (!cave) { logs("  no memory near the game for the caves; fix "); logd(p->fix); logs(" left out\r\n"); continue; }
            u8 *c = cave + p->cave_off;
            memcpy(c, p->cave, p->cave_len);
            for (u32 k = 0; k < p->nslots; k++) {
                u64 v = base + p->slots[k];
                memcpy(c + p->cave_len - 8 * p->nslots + 8 * k, &v, 8);
            }
            u64 at = base + p->rva;
            long long rel = (long long)(u64)c - (long long)(at + 5);
            if (rel > 0x7FFFFFFFll || rel < -0x80000000ll) { logs("  cave out of reach; fix "); logd(p->fix); logs(" left out\r\n"); continue; }
            u8 j[32];
            j[0] = 0xE9;
            u32 r = (u32)rel;
            memcpy(j + 1, &r, 4);
            for (u32 k = 5; k < p->n; k++) j[k] = 0x90;
            write_code(at, j, p->n);
        }
        made++;
    }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 12 && fix_on[12] && cave) {
        u32 clr[3], set[3];
        rule_list(L"area_rules_clear", L"0,1,4,5,6,8,9,10,11,13,14,22,23,25,26,28,31,32,34,38,40,46,47,49,50,54,55,56,59,62,70,75,80", clr, "  fix 12: area rules cleared for the player:");
        rule_list(L"area_rules_set", L"", set, "  fix 12: area rules set for the player:");
        u8 *c = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
        memcpy(c - 40, clr, 12);
        memcpy(c - 28, set, 12);
        g_pcomp = (volatile u64 *)(c - 16);
        g_rulecount = (volatile u64 *)(c - 48);
        if (GetPrivateProfileIntW(L"WeaponsAnywhere", L"npc_rules", 1, g_ini) != 0) {   /* 2.3 */
            u32 nclr[3]; rule_list(L"npc_rules_clear", L"0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95", nclr, "  npc_rules: area rules cleared for the other characters in the same buildings:");
            memcpy(c - 88, nclr, 12); g_allp = (volatile u32 *)(c - 76); g_seen = (volatile u32 *)(c - 104); g_npccount = (volatile u64 *)(c - 72);
        } else logs("  off  npc_rules (ini)\r\n");
        g_rawrules = (volatile u32 *)(c - 64);
    }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].rva == 0xA48530 && fix_on[5] && cave) g_equip = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 13 && fix_on[13] && cave) {
        u8 *c = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
        g_curscript = (volatile u32 *)(c - 16);
    }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 17 && fix_on[17] && cave) {
        g_cs = (volatile u64 *)(cave + PATCHES[i].cave_off + PATCHES[i].cave_len - 64);
        g_cs[2] = 1;
    }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 20 && fix_on[20] && cave && g_curscript) {
        u8 *c = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
        u32 want = 0xF93C0C05u; u64 cp = (u64)g_curscript;
        memcpy(c - 68, &want, 4); memcpy(c - 64, &cp, 8);
        g_zfon[g_nzf] = !((g_f20 >> g_nzf) & 1) ? 0 : g_nzf == 1 ? 1 : 2;   /* test34: parts 1 and 3 pass frame value 0 instead of leaving the call out */
        g_zfonp[g_nzf] = (volatile u64 *)(c - 40);
        *g_zfonp[g_nzf] = g_nzf == 1 ? g_zfon[1] : 0;   /* test35: parts 1 and 3 only while the zone's weapon block is being sent (zone_tick) */
        if (g_nzf < 3) { g_zf[g_nzf] = (volatile u64 *)(c - 56); g_zfr[g_nzf] = (volatile u64 *)(c - 200); g_zfw[g_nzf++] = (volatile u32 *)(c - 72); }
    }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 23 && fix_on[23] && cave && g_nmel < 2)
        g_mel[g_nmel++] = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 22 && fix_on[22] && cave)
        {
            u8 *end = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
            if (PATCHES[i].rva == 0x4F68C0A || PATCHES[i].rva == 0x52893E0) { if (g_nrw < 2) g_rwatch[g_nrw++] = end; }
            else if (PATCHES[i].rva == 0x103CD40) g_probe = end;
            else if (PATCHES[i].rva == 0x50B1FF0 || PATCHES[i].rva == 0x4E8D27 || PATCHES[i].rva == 0x4E8D3C || PATCHES[i].rva == 0x4E8DC8 || PATCHES[i].rva == 0x1415826
                     || PATCHES[i].rva == 0x4E8CAB || PATCHES[i].rva == 0x4E8DA4 || PATCHES[i].rva == 0xA368B0 || PATCHES[i].rva == 0x50AA2CD
                     || PATCHES[i].rva == 0x50A9FE4 || PATCHES[i].rva == 0x50AA0E1 || PATCHES[i].rva == 0x11390A0 || PATCHES[i].rva == 0x1A899A0 || PATCHES[i].rva == 0xA42280 || PATCHES[i].rva == 0xA46D60) {
                /* address of the hook's ring pointer: the slot right before its patch slots */
                if (g_ntl < 16) g_tl[g_ntl++] = end - 8 * (PATCHES[i].nslots + 1);
                if (PATCHES[i].rva == 0x1415826) tl_force = end;
            }
            else if (PATCHES[i].rva == 0x577830) g_ask = end;
            else if (g_nflag < 3) g_flag[g_nflag++] = end;
        }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 24 && fix_on[24] && cave) {
        u8 *end = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
        if (PATCHES[i].rva == 0x172BC14) { *(volatile u64 *)(end - 24) = (u64)ht_tab; *(volatile u64 *)(end - 32) = (u64)ht_calc; continue; }
        if (PATCHES[i].rva == 0x172B7C7 || PATCHES[i].rva == 0x172B815 || PATCHES[i].rva == 0x172B889) { *(volatile u64 *)(end - 24) = (u64)ht_gate; continue; }
        u32 v = GetPrivateProfileIntW(L"WeaponsAnywhere", L"npc_health", 150, g_ini);
        ht_base = base; ht_normal = (float)(v < 20 ? 20 : v > 100000 ? 100000 : v);
        ht_mission = GetPrivateProfileIntW(L"WeaponsAnywhere", L"mission_only", 1, g_ini) != 0;
        ht_prot = (int)GetPrivateProfileIntW(L"WeaponsAnywhere", L"kill_protected", 1, g_ini);
        logs("  kill_protected = "); logd((u64)(u32)ht_prot); logs(", mission_only = "); logd(ht_mission); logs("\r\n");
        ht_head = GetPrivateProfileIntW(L"WeaponsAnywhere", L"headshot_kill", 1, g_ini) != 0;
        ht_log = GetPrivateProfileIntW(L"WeaponsAnywhere", L"hit_log", 0, g_ini) != 0;
        *(volatile u64 *)(end - 24) = (u64)ht_post; *(volatile u64 *)(end - 32) = (u64)ht_pre;
    }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 27 && PATCHES[i].kind == 'h' && fix_on[27] && cave) {
        if (PATCHES[i].rva == 0x5504C00) { g_dl = cave + PATCHES[i].cave_off; g_dl_len = PATCHES[i].cave_len; continue; }
        if (PATCHES[i].rva == 0x36C1AF3 || PATCHES[i].rva == 0x12C7315 || PATCHES[i].rva == 0x12C733E || PATCHES[i].rva == 0x30ABD4B || PATCHES[i].rva == 0x69AF92)   /* 'Break Open' was pressed: when, at which door */
            *(volatile u64 *)(cave + PATCHES[i].cave_off + PATCHES[i].cave_len - 8 * (PATCHES[i].nslots + 2)) = (u64)g_focus;
        if (g_nway < 16) g_way[g_nway++] = (volatile u64 *)(cave + PATCHES[i].cave_off + PATCHES[i].cave_len - 8 * (PATCHES[i].nslots + 1));   /* 'always', set in doorlock.h */
    }
    for (u32 i = 0; i < NP; i++) if (fix_on[25] && fix_on[PATCHES[i].fix] && cave) {   /* fix 25: where the hooks keep the partner, and before that the shared times (partner.h) */
        static const u32 both[] = {0x4FE0120, 0x5E4A60, 0xEA1AF5, 0x37B5747, 0x36AFB10, 0x37B9196, 0x2CBEF6D, 0x20E5047, 0x20EAF56, 0x20EC677, 0x20DEDF4, 0x871795, 0x87F9E7, 0xC44620, 0x625430, 0x2D604FF, 0x2D60737, 0x36D9E5A, 0x36C1AE0, 0x1743130, 0x53242E0};
        volatile u64 *d = (volatile u64 *)(cave + PATCHES[i].cave_off + PATCHES[i].cave_len - 8 * (PATCHES[i].nslots + 1));
        if (PATCHES[i].rva == 0xD1C240) { d[-6] = (u64)g_focus; g_pp[g_npp++] = d - 5; continue; }   /* he may attack the player character while he fights */
        if (PATCHES[i].rva == 0x369F2F0 || PATCHES[i].rva == 0x369F36C) { g_pp[g_npp++] = d; continue; }
        if (PATCHES[i].rva == 0x12896A8) { *d = (u64)g_focus; continue; }   /* people in clubs: letreact, leavenow, pick */
        if (PATCHES[i].rva == 0x33C09C0) { static u32 busy[1024]; *d = (u64)g_focus; g_leavein = d - 2; d[-3] = (u64)busy; continue; }
        if (PATCHES[i].rva == 0x4A38160) { *d = (u64)g_focus; g_animin = d - 2; d[-3] = (u64)ht_ped; d[-4] = (u64)g_fled; continue; }   /* people a script put there: animstop, nopose, deadpose, dyingstate, notdeaf */
        if (PATCHES[i].rva == 0x1120AE1) { *d = (u64)g_fled; g_posein = d - 2; d[-3] = (u64)ht_ped; continue; }
        if (PATCHES[i].rva == 0x17DE0F0) { g_deadin = d - 1; d[-2] = (u64)ht_ped; continue; }
        if (PATCHES[i].rva == 0x17DEDF0) { g_dyin = d - 1; d[-2] = (u64)ht_ped; continue; }
        if (PATCHES[i].rva == 0x53242E0) g_deafin = d - 3;
        if (PATCHES[i].rva == 0xEA1AF5) g_pickin = d - 3;
        for (u32 k = 0; k < sizeof both / sizeof *both; k++) if (PATCHES[i].rva == both[k]) { d[-1] = (u64)g_focus; g_pp[g_npp++] = d; }
    }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 3 && fix_on[3] && cave)
        g_atk = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 7 && fix_on[7] && cave)
        g_shot = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 18 && fix_on[18] && cave) {
        u8 *c = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
        g_z1 = (volatile u64 *)(c - 56); g_z1[2] = 1;
        u32 want = 0xF93C0C05u; u64 cp = (u64)g_curscript;   /* test42: only the zone script's calls (the wheel's own put-away to unarmed goes through) */
        memcpy(c - 68, &want, 4); memcpy(c - 64, &cp, 8);
    }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 19 && fix_on[19] && cave) {
        u8 *c = cave + PATCHES[i].cave_off + PATCHES[i].cave_len;
        g_z2 = (volatile u64 *)(c - 56); g_z2[2] = 1;
        u32 want = 0xF93C0C05u; u64 cp = (u64)g_curscript;   /* test42: only the zone script's calls (the wheel's own put-away to unarmed goes through) */
        memcpy(c - 68, &want, 4); memcpy(c - 64, &cp, 8);
    }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 16 && fix_on[16] && cave) {
        g_wl = (volatile u64 *)(cave + PATCHES[i].cave_off + PATCHES[i].cave_len - 56);
        g_wl[2] = 1;
    }
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 15 && fix_on[15] && cave) {
        g_uw = (volatile u64 *)(cave + PATCHES[i].cave_off + PATCHES[i].cave_len - 48);
        g_uw[2] = GetPrivateProfileIntW(L"WeaponsAnywhere", L"fix15_force", 1, g_ini) != 0;
    }
    /* the cave page stays writable: fix 11 keeps its counters there */
    if (cave) FlushInstructionCache(GetCurrentProcess(), cave, 0x4000);
    g_cave = cave;
    for (int f = 1; f < 28; f++) {
        if (f == 14 || f == 21 || f == 26) continue;   /* numbers no longer used */
        logs(fix_on[f] ? "  on   fix " : "  off  fix "); logd((u64)f); logs(": "); logs(FIX_NAME[f]); logs("\r\n");
    }
    return made;
}




static u64 base_g;
typedef u64 (*getent_t)(u32);
static void rule_list(const WCHAR *key, const WCHAR *def, u32 *m, const char *what) {
    WCHAR b[1024];
    GetPrivateProfileStringW(L"WeaponsAnywhere", key, def, b, 1023, g_ini);
    u32 v = 0; int have = 0;
    m[0] = m[1] = m[2] = 0;
    for (int i = 0;; i++) {
        WCHAR ch = b[i];
        if (ch >= '0' && ch <= '9') { v = v * 10 + (u32)(ch - '0'); have = 1; continue; }
        if (have && v < 96) m[v / 32] |= 1u << (v % 32);
        v = 0; have = 0;
        if (!ch) break;
    }
    if (!what) return;
    logs(what);
    int any = 0;
    for (int r = 0; r < 96; r++) if (m[r / 32] >> (r % 32) & 1) { logs(" "); logd((u64)r); any = 1; }
    logs(any ? "\r\n" : " none\r\n");
}
static void pcomp_tick(u64 base) {
    if (!g_pcomp) return;
    u64 ped, rec, comp;
    u32 id;
    if (!peek(base + PED_RVA, &ped, 8) || !ped || !peek(ped + 0x9C, &id, 4)) return;
    rec = ((getent_t)(base + 0x4DA6540))(id);
    if (!rec || !peek(rec + 0x1080, &comp, 8) || !comp) return;
    if (*g_pcomp != comp + 0x18) *g_pcomp = comp + 0x18;
}

/* 2.3: while the player is inside a restricted building the listed area rules are answered 'no' for everyone;
   each (rule, asked by) is logged once, inside and outside separately */
#include "tasklog.h"
#include "partner.h"
#include "doorlock.h"
static void rwatch_tick(u64 t0) {
    static u32 rd[2], msk[3]; static u64 seen[400]; static int ns, got, was;
    if (!g_nrw) return;
    static int gotd; if (!gotd) { gotd = 1; g_detail = GetPrivateProfileIntW(L"WeaponsAnywhere", L"task_log", 0, g_ini) != 0; }
    if (!got) {
        static const WCHAR all[] = L"0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31,32,33,34,35,36,37,38,39,40,41,42,43,44,45,46,47,48,49,50,51,52,53,54,55,56,57,58,59,60,61,62,63,64,65,66,67,68,69,70,71,72,73,74,75,76,77,78,79,80,81,82,83,84,85,86,87,88,89,90,91,92,93,94,95";
        rule_list(L"indoor_rules_off", all, msk, "  indoor_rules: rules answered 'no' for everyone inside:");
        got = 1;
    }
    u32 v[3] = {0, 0, 0}; if (g_rawrules) for (int i = 0; i < 3; i++) v[i] = g_rawrules[i];
    static u32 cl[3]; static int gotc; if (!gotc) { rule_list(L"area_rules_clear", L"0,1,4,5,6,8,9,10,11,13,14,22,23,25,26,28,31,32,34,38,40,46,47,49,50,54,55,56,59,62,70,75,80", cl, 0); gotc = 1; }
    int in = ((v[0] & cl[0]) | (v[1] & cl[1]) | (v[2] & cl[2])) != 0;
    /* 2.4: still on for 20 s after leaving, so the police coming in through the door keep their guns out */
    static u64 lastin; if (in) lastin = GetTickCount64(); else if (lastin && GetTickCount64() - lastin < 20000) in = 1;
    for (int i = 0; i < 3; i++) tl_rules[i] = cl[i];
    if (in != was) { was = in; if (g_detail) { logs("  t="); logd((GetTickCount64() - t0) / 1000); logs(in ? "s indoor_rules: ON (inside)\r\n" : "s indoor_rules: off\r\n"); } }
    for (int h = 0; h < g_nflag; h++) *(volatile u32 *)(g_flag[h] - 24) = (u32)in;
    if (g_shot) *(volatile u32 *)(g_shot - 24) = (u32)in;
    if (g_atk) *(volatile u32 *)(g_atk - 24) = (u32)in;
    if (g_probe) *(volatile u32 *)(g_probe - 24) = (u32)in;
    if (g_ask) *(volatile u32 *)(g_ask - 24) = (u32)in;
    if (g_allp) *g_allp = (u32)in;
    if (g_pickin) *(volatile u32 *)g_pickin = (u32)in;
    if (g_leavein) *(volatile u32 *)g_leavein = (u32)in;
    if (g_animin) *(volatile u32 *)g_animin = (u32)in;
    if (g_deadin) *(volatile u32 *)g_deadin = (u32)in;
    if (g_dyin) *(volatile u32 *)g_dyin = (u32)in;
    if (g_posein) *(volatile u32 *)g_posein = (u32)in;
    if (g_deafin) *(volatile u32 *)g_deafin = (u32)in;
    tl_tick(t0, in); if (ht_log) ht_tick();
    static u32 slast[3];
    if (g_detail && g_seen && (g_seen[0] != slast[0] || g_seen[1] != slast[1] || g_seen[2] != slast[2])) {
        for (int i = 0; i < 3; i++) slast[i] = g_seen[i];
        logs("  t="); logd((GetTickCount64() - t0) / 1000); logs("s rules carried by others inside:");
        for (int r = 0; r < 96; r++) if (slast[r / 32] >> (r % 32) & 1) { logs(" "); logd((u64)r); }
        logs("  (cleared "); logd(g_npccount ? *g_npccount : 0); logs("x)\r\n");
    }
    static u64 clt, clast;
    if (GetTickCount64() - clt >= 5000) {
        clt = GetTickCount64();
        u64 v[10] = {0};
        if (g_probe) { v[0] = *(volatile u64 *)(g_probe - 40); v[1] = *(volatile u64 *)(g_probe - 32); }
        if (g_shot) for (int i = 0; i < 4; i++) v[2 + i] = *(volatile u64 *)(g_shot - 56 + 8 * i);
        if (g_atk) for (int i = 0; i < 4; i++) v[6 + i] = *(volatile u64 *)(g_atk - 56 + 8 * i);
        u64 sum = 0; for (int i = 0; i < 10; i++) sum += v[i];
        if (g_detail && sum != clast) {
            clast = sum;
            logs("  t="); logd((clt - t0) / 1000); logs("s others (totals, inside/outside): gun probe "); logd(v[0]); logs("/"); logd(v[1]);
            logs("  shot-blocked asked "); logd(v[2]); logs("/"); logd(v[3]); logs(" (yes "); logd(v[4]); logs("/"); logd(v[5]);
            logs(")  may attack player asked "); logd(v[6]); logs("/"); logd(v[7]); logs(" (no "); logd(v[8]); logs("/"); logd(v[9]); logs(")\r\n");
        }
    }
    static u64 last, lt; u64 now = GetTickCount64();
    if (now - lt >= 5000) {
        lt = now;
        u64 a = g_nflag > 0 ? *(volatile u64 *)(g_flag[0] - 16) : 0, b = g_nflag > 1 ? *(volatile u64 *)(g_flag[1] - 16) : 0;
        u64 d = g_nflag > 2 ? *(volatile u64 *)(g_flag[2] - 16) : 0;
        u64 si = g_shot ? *(volatile u64 *)(g_shot - 40) : 0, so = g_shot ? *(volatile u64 *)(g_shot - 32) : 0;
        if (g_detail && a + b + d + si + so != last) {
            last = a + b + d + si + so;
            logs("  t="); logd((now - t0) / 1000); logs("s gun marks left off inside: protected="); logd(a + d);
            logs(" no-fire space="); logd(b); logs("  others' shot-blocked answers: inside="); logd(si);
            logs(" outside="); logd(so); logs("\r\n");
        }
    }
    for (int h = 0; h < g_nrw; h++) {
        volatile u8 *c = g_rwatch[h];
        memcpy((void *)(c - 40), msk, 12);
        *(volatile u32 *)(c - 44) = (u32)in;
        volatile u64 *ring = (volatile u64 *)(c - 48 - 512);
        u32 w = *(volatile u32 *)(c - 48);
        if (w - rd[h] > 64) rd[h] = w - 64;
        for (; rd[h] != w; rd[h]++) {
            u64 q = ring[rd[h] & 63]; if (!q || !g_detail) continue;
            u64 key = q | ((u64)in << 61);
            int k = 0; for (; k < ns; k++) if (seen[k] == key) break;
            if (k < ns || ns >= 400) continue;
            seen[ns++] = key;
            logs("  t="); logd((GetTickCount64() - t0) / 1000); logs(in ? "s inside: rule " : "s outside: rule "); logd(q & 0xFF);
            logs((q >> 63) & 1 ? " by position, asked by +" : ", asked by +"); logx((q >> 8) & 0xFFFFFFFFull);
            logs((q >> 62) & 1 ? " (answered no)\r\n" : "\r\n");
        }
    }
}
/* the work that has to go on while the game runs */
static void monitor(void) {
    if (!g_cave) return;
    for (u32 i = 0; i < NP; i++) if (PATCHES[i].fix == 11 && PATCHES[i].kind == 'h' && fix_on[11]) {
        volatile u64 *c = (volatile u64 *)(g_cave + PATCHES[i].cave_off + PATCHES[i].cave_len - 112);
        void *ring = VirtualAlloc(0, 8192 * 8, 0x3000, 0x04);   /* the hook's branch list: never switched on, but its pointer stays valid */
        if (ring) c[12] = (u64)ring;
    }
    u64 t0 = GetTickCount64();
    for (;;) {
        Sleep(1);
        pcomp_tick(base_g);
        zone_tick();
        rwatch_tick(t0);
        partner_tick();
        dl_tick(t0);
    }
}
static u32 WINAPI later(void *arg) { (void)arg; monitor(); return 0; }
static u32 WINAPI worker(void *arg) {
    int now = arg != 0;
    paths();
    logs("VI Weapons Anywhere " VERSION " for VODKA and Tequila (GTA VI Xbox Series 1.0.2.1)\r\n");
    options();
    int any = 0;
    for (int i = 1; i < 14; i++) any |= fix_on[i];
    if (!any) { logs("all fixes are off in the ini; nothing to do\r\n"); return 0; }
    u64 start = GetTickCount64(), base = 0;
    int reported = -1, left = 0;
    u64 seen = 0;
    while (GetTickCount64() - start < 30ull * 60 * 1000) {
        if (!base) { base = find_game(); seen = GetTickCount64(); }
        if (base) {
            int bad = -1, r = check(base, &bad);
            if (r == 2) { logs("game at "); logx(base); logs(": already patched\r\n"); break; }
            if (r == 0) {
                if (ka_standalone(KA_WEAPONS)) return 0;
                logs("game at "); logx(base); if (now) logs(" (Tequila native: the program is the game)"); logs("\r\n");
                base_g = base;
                int n = patch(base);
                logs("patched ("); logd((u64)n); logs(" changes)\r\n");
                if (now) { run(later, 0); return 0; }
                monitor();
                break;
            }
            if (now) { run(worker, 0); return 0; }   /* the code is not the original yet: wait for it as elsewhere */
            if (GetTickCount64() - seen > 20000 && left < 4) {   /* one changed place turns off its own fix, not the whole part */
                int f = PATCHES[bad].fix; left++;
                logs("  off  fix "); logd((u64)f); logs(": the code at +"); logx(PATCHES[bad].rva); logs(" is not the original; the other fixes go on\r\n");
                fix_on[f] = 0;
                if (f == 13) { fix_on[18] = fix_on[19] = fix_on[20] = 0; logs("  off  fixes 18, 19 and 20: they need fix 13\r\n"); }
                continue;
            }
            if (bad != reported && GetTickCount64() - seen > 20000) {
                reported = bad;
                logs("game at "); logx(base); logs(": code differs at +"); logx(PATCHES[bad].rva);
                logs(" (fix "); logd((u64)PATCHES[bad].fix); logs("); still waiting. A different game build is not supported.\r\n");
            }
        }
        Sleep(1);
    }
    if (!base) logs("game image not found in memory within 30 minutes; nothing patched\r\n");
    else if (reported >= 0 && GetTickCount64() - start >= 30ull * 60 * 1000) logs("gave up after 30 minutes; nothing patched\r\n");
   
    return 0;
}

void ka_start_weapons(HANDLE inst) {
    g_self = inst;
    if (own_game()) worker((void *)1); else run(worker, 0);
}
