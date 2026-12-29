/* VI Cover, the cover part of killanyone for VODKA and Tequila (GTA VI Xbox Series build 1.0.2.1, game_scarlett_master.exe).
   Lets the player character take cover against walls indoors. Waits for the game image, checks every place it changes, and only
   changes code that is still the original. Options: section [Cover] of killanyone.ini (optional). */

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
IMPORT BOOL WINAPI DisableThreadLibraryCalls(HANDLE);
IMPORT BOOL WINAPI CreateDirectoryW(const WCHAR *, void *);

IMPORT u32 WINAPI GetPrivateProfileStringW(const WCHAR *, const WCHAR *, const WCHAR *, WCHAR *, u32, const WCHAR *);

#include "../ka.h"

#define GAME_STAMP 0x6AF783D4u
#define GAME_SIZE 0xB06D000u
#define VERSION "1.0"
#include "chooselog.h"
#include "placet.h"
void *memcpy(void *, const void *, SIZE_T);
void *memset(void *, int, SIZE_T);

static HANDLE g_self;
static WCHAR g_ini[600], g_log[600];

static void logs(const char *s) { ka_log(KA_COVER, s); }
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
static void logi(long long v) { if (v < 0) { logs("-"); v = -v; } logd((u64)v); }
static int peek(u64 addr, void *out, SIZE_T n) {
    SIZE_T got = 0;
    return ReadProcessMemory(GetCurrentProcess(), (const void *)addr, out, n, &got) && got == n;
}
static int same(const u8 *a, const u8 *b, u32 n) { while (n--) if (*a++ != *b++) return 0; return 1; }

static void paths(void) {
    WCHAR m[600];
    u32 n = GetModuleFileNameW(g_self, m, 590), dot = n;
    for (u32 i = n; i > 0; i--) { if (m[i - 1] == '.') { dot = i - 1; break; } if (m[i - 1] == '\\' || m[i - 1] == '/') break; }
    const WCHAR *ei = L".ini", *el = L".log";
    for (u32 i = 0; i < dot; i++) g_ini[i] = g_log[i] = m[i];
    for (u32 i = 0; i < 5; i++) { g_ini[dot + i] = ei[i]; g_log[dot + i] = el[i]; }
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
        void *p = VirtualAlloc((void *)(above + i * 0x10000), 0x2000, 0x3000, 0x40);
        if (p) return p;
        if (below > (i + 1) * 0x10000 + 0x10000) {
            p = VirtualAlloc((void *)(below - (i + 1) * 0x10000), 0x2000, 0x3000, 0x40);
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

static int code_ready(u64 base) {
    static const struct { u32 rva; u8 b[4]; } c[] = {{0xAF30D5, {0x74, 0x3B, 0x80, 0xBE}}, {0xAF30DE, {0x74, 0x32, 0x0F, 0xB7}}, {0x3AD0AC2, {0x80, 0x4D, 0x39, 0x02}}, {0x3AD09C4, {0x80, 0x48, 0x39, 0x02}}, {0x3AA76D2, {0x44, 0x8A, 0x44, 0x10}}, {0x3AA77BF, {0x41, 0xF6, 0x46, 0x39}}, {0x3AA7F04, {0x41, 0xF6, 0x44, 0x05}}, {0x3ACD795, {0xC5, 0xF8, 0x2E, 0xF8}}, {0x54F5C09, {0x41, 0x08, 0xC6, 0x48}}, {0x3AA94CB, {0x3C, 0x02, 0x0F, 0x84}}, {0x3AAA236, {0x0F, 0x84, 0x5B, 0x02}}, {0x3AAA2C6, {0x0F, 0x84, 0xCB, 0x01}}, {0x3AAADDF, {0x0F, 0x84, 0xA8, 0x00}}, {0x3AAADEA, {0x0F, 0x85, 0x9D, 0x00}}, {0x3AD084F, {0xC5, 0x7B, 0x10, 0x0D}}, {0x3AB1C5C, {0x41, 0x8B, 0x8C, 0x24}}, {0x3AA771C, {0x83, 0x7D, 0x24, 0x00}}, {0x3AA7801, {0xC4, 0x41, 0x7A, 0x10}}};
    for (u32 i = 0; i < sizeof c / sizeof c[0]; i++) { u8 cur[4]; if (!peek(base + c[i].rva, cur, 4) || !same(cur, c[i].b, 4)) return 0; }
    return 1;
}

static u32 WINAPI worker(void *arg) {
    int now = arg != 0;
    paths();
    logs("VI Cover " VERSION " for VODKA and Tequila (GTA VI Xbox Series 1.0.2.1)\r\n");
    int any = GetPrivateProfileIntW(L"Cover", L"enabled", 1, g_ini) != 0;   /* 1.0 on its own ignored this */
    if (!any) { logs("everything is off in the ini; nothing to do\r\n"); return 0; }
    u64 start = GetTickCount64(), base = 0, seen = 0;
    while (GetTickCount64() - start < 30ull * 60 * 1000) {
        if (!base) { base = find_game(); seen = GetTickCount64(); }
        if (base) {
            /* wait until the game's code is in place: the places this part changes hold the original code (or, after 20 s, whatever is there) */
            if (now && !code_ready(base)) { run(worker, 0); return 0; }   /* wait for it as elsewhere */
            if (!code_ready(base) && GetTickCount64() - seen < 20000) { Sleep(1); continue; }
            {
                if (ka_standalone(KA_COVER)) return 0;
                logs("game at "); logx(base); if (now) logs(" (Tequila native: the program is the game)"); logs("\r\n");
                if (GetPrivateProfileIntW(L"Cover", L"keep_searching", 1, g_ini)) {
                    /* The player's cover runner 0xAF30A0 stops running the cover module while a cover entry is requested
                       (flags +0x35C14 0x0A) and no cover spot (+0x35880) is chosen yet: at an indoor wall the module
                       then never gets the frames it needs to pick a spot. Keep it running: je 0xAF3112 at 0xAF30D5 -> nop. */
                    u8 cur[2] = {0}; static const u8 org[2] = {0x74, 0x3B}, nw[2] = {0x90, 0x90};
                    peek(base + 0xAF30D5, cur, 2);
                    if (same(cur, org, 2)) { write_code(base + 0xAF30D5, nw, 2); logs("  on   keep_searching: the cover module keeps running while waiting for a cover spot (0xAF30D5 je -> nop)\r\n"); }
                    else if (same(cur, nw, 2)) logs("  on   keep_searching: already patched\r\n");
                    else { logs("  off  keep_searching: code at 0xAF30D5 differs ("); logx(cur[0]); logs(" "); logx(cur[1]); logs("), not patched\r\n"); }
                    { u8 c2[2] = {0}; static const u8 o2[2] = {0x74, 0x32}; peek(base + 0xAF30DE, c2, 2);
                      if (same(c2, o2, 2)) { write_code(base + 0xAF30DE, nw, 2); logs("  on   keep_searching: also while the spot is of type 4 (0xAF30DE)\r\n"); } }
                } else logs("  off  keep_searching (ini)\r\n");
                if (GetPrivateProfileIntW(L"Cover", L"keep_candidates", 1, g_ini)) {
                    /* the cover evaluation 0x3ACE850 marks a candidate unusable (+0x39 |= 2) when it has no stored
                       protection result (0x3AD0AC2) or no valid range (0x3AD09C4). Indoors no candidate ever gets one,
                       so the spot chooser 0x3AA75C0 never has anything to pick. Test: skip both marks. */
                    static const u32 at[2] = {0x3AD0AC2, 0x3AD09C4}; static const u8 org[2][4] = {{0x80, 0x4D, 0x39, 0x02}, {0x80, 0x48, 0x39, 0x02}};
                    static const u8 nw[4] = {0x0F, 0x1F, 0x40, 0x00};
                    for (int i = 0; i < 2; i++) { u8 cur[4]; peek(base + at[i], cur, 4);
                        logs("  "); if (same(cur, org[i], 4)) { write_code(base + at[i], nw, 4); logs("on   keep_candidates: unusable mark at "); }
                        else if (same(cur, nw, 4)) logs("on   keep_candidates: already patched at "); else logs("off  keep_candidates: code differs at ");
                        logx(at[i]); logs("\r\n"); }
                } else logs("  off  keep_candidates (ini)\r\n");
                if (GetPrivateProfileIntW(L"Cover", L"force_pick", 1, g_ini)) {
                    /* the cover spot chooser 0x3AA75C0 skips candidates with +0x39 bit 0x02 ("unusable"). Indoors every
                       candidate arrives with it (copied in from the cover source list), so it never picks a spot.
                       Test: make the chooser ignore that bit (prescan load, loop test, final test). */
                    static const u32 at[3] = {0x3AA76D2, 0x3AA77BF, 0x3AA7F04}; static const u8 ln[3] = {5, 5, 6};
                    static const u8 org[3][6] = {{0x44, 0x8A, 0x44, 0x10, 0x39}, {0x41, 0xF6, 0x46, 0x39, 0x02}, {0x41, 0xF6, 0x44, 0x05, 0x39, 0x02}};
                    static const u8 nw[3][6] = {{0x45, 0x30, 0xC0, 0x66, 0x90}, {0x38, 0xC0, 0x0F, 0x1F, 0x00}, {0x38, 0xC0, 0x0F, 0x1F, 0x40, 0x00}};
                    for (int i = 0; i < 3; i++) { u8 cur[6]; peek(base + at[i], cur, ln[i]);
                        logs("  "); if (same(cur, org[i], ln[i])) { write_code(base + at[i], nw[i], ln[i]); logs("on   force_pick: chooser ignores the unusable mark at "); }
                        else if (same(cur, nw[i], ln[i])) logs("on   force_pick: already patched at "); else logs("off  force_pick: code differs at ");
                        logx(at[i]); logs("\r\n"); }
                } else logs("  off  force_pick (ini)\r\n");
                if (GetPrivateProfileIntW(L"Cover", L"score_all", 1, g_ini)) {
                    /* the candidate builder 0x3ACD5A0 copies each cover candidate into a per-threat list and skips scoring
                       (0x3ABB070) when the copy carries +0x39 bit 0x02. Indoors every copy inherits that bit from the source
                       list, so no indoor candidate is ever scored. Clear the bit on the copy; still mark it when the threat
                       direction is zero (original rule). */
                    static const u8 org[22] = {0xC5, 0xF8, 0x2E, 0xF8, 0x76, 0x07, 0x80, 0xC9, 0x02, 0x41, 0x88, 0x4F, 0x39, 0xF6, 0xC1, 0x02, 0x0F, 0x85, 0x22, 0x01, 0x00, 0x00};
                    static const u8 nw[22] = {0x41, 0x80, 0x67, 0x39, 0xFD, 0xC5, 0xF8, 0x2E, 0xF8, 0x76, 0x0B, 0x41, 0x80, 0x4F, 0x39, 0x02, 0xE9, 0x23, 0x01, 0x00, 0x00, 0x90};
                    u8 cur[22]; peek(base + 0x3ACD795, cur, 22);
                    logs("  "); if (same(cur, org, 22)) { write_code(base + 0x3ACD795, nw, 22); logs("on   score_all: indoor cover candidates get scored at "); }
                    else if (same(cur, nw, 22)) logs("on   score_all: already patched at "); else logs("off  score_all: code differs at ");
                    logx(0x3ACD795); logs("\r\n");
                } else logs("  off  score_all (ini)\r\n");
                if (GetPrivateProfileIntW(L"Cover", L"ignore_entry_block", 1, g_ini)) {
                    /* cover entry probe 0x54F5A40: a capsule test from the player character to the chosen cover position.
                       Indoors it reports hits (0x3ACC630) and the entry is cancelled; outside it reports none.
                       Ignore the hit result: or r14b,al at 0x54F5C09 -> nop. */
                    static const u8 org[3] = {0x41, 0x08, 0xC6}, nw[3] = {0x0F, 0x1F, 0x00}; u8 cur[3]; peek(base + 0x54F5C09, cur, 3);
                    logs("  "); if (same(cur, org, 3)) { write_code(base + 0x54F5C09, nw, 3); logs("on   ignore_entry_block: cover entry ignores the blocked-path test at "); }
                    else if (same(cur, nw, 3)) logs("on   ignore_entry_block: already patched at "); else logs("off  ignore_entry_block: code differs at ");
                    logx(0x54F5C09); logs("\r\n");
                } else logs("  off  ignore_entry_block (ini)\r\n");
                if (GetPrivateProfileIntW(L"Cover", L"module_accepts", 1, g_ini)) {
                    /* the player's cover module 0x3AA9340 drops the cover request when its first candidate is marked
                       unusable (+0x39 & 0x0A == 0x02) and never runs the cover job 0x3AA9C30, so no cover points are
                       built indoors. Ignore the mark: cmp al,2 at 0x3AA94CB -> cmp al,0xFF. */
                    static const u8 org[2] = {0x3C, 0x02}, nw[2] = {0x3C, 0xFF}; u8 cur[2]; peek(base + 0x3AA94CB, cur, 2);
                    logs("  "); if (same(cur, org, 2)) { write_code(base + 0x3AA94CB, nw, 2); logs("on   module_accepts: cover module keeps the indoor cover request at "); }
                    else if (same(cur, nw, 2)) logs("on   module_accepts: already patched at "); else logs("off  module_accepts: code differs at ");
                    logx(0x3AA94CB); logs("\r\n");
                } else logs("  off  module_accepts (ini)\r\n");
                if (GetPrivateProfileIntW(L"Cover", L"pick_enclosed", 1, g_ini)) {
                    /* the cover job's pick 0x3AA9FC0 rejects a candidate whose exposure arcs (+0x80, checked by 0x51F1810)
                       cover the whole circle. Indoors every candidate is like that, so nothing is picked and no cover points
                       are built. Ignore that test: je at 0x3AAA236 and 0x3AAA2C6 -> nop. */
                    static const u32 at[2] = {0x3AAA236, 0x3AAA2C6};
                    static const u8 org[2][6] = {{0x0F, 0x84, 0x5B, 0x02, 0x00, 0x00}, {0x0F, 0x84, 0xCB, 0x01, 0x00, 0x00}}, nw[6] = {0x66, 0x0F, 0x1F, 0x44, 0x00, 0x00};
                    for (int i = 0; i < 2; i++) { u8 cur[6]; peek(base + at[i], cur, 6);
                        logs("  "); if (same(cur, org[i], 6)) { write_code(base + at[i], nw, 6); logs("on   pick_enclosed: cover job picks enclosed candidates at "); }
                        else if (same(cur, nw, 6)) logs("on   pick_enclosed: already patched at "); else logs("off  pick_enclosed: code differs at ");
                        logx(at[i]); logs("\r\n"); }
                } else logs("  off  pick_enclosed (ini)\r\n");
                if (GetPrivateProfileIntW(L"Cover", L"no_full_exposure", 1, g_ini)) {
                    /* cover evaluation 0x3ACE850, path B: a candidate with no protection result gets a full-circle exposure
                       arc (0.0..1.0, loaded at 0x3AD084F, added at 0x3AD0ABD). Indoors every candidate gets it, so no
                       protected side is left and no cover points are built. Give it a 1 percent arc (0.0..0.01) instead:
                       later code expects at least one arc (0.50 crashed with none). */
                    static const u8 org[8] = {0xC5, 0x7B, 0x10, 0x0D, 0x69, 0x93, 0x68, 0x02}, nw[8] = {0xC5, 0x7B, 0x10, 0x0D, 0x19, 0xA1, 0x68, 0x02}; u8 cur[8]; peek(base + 0x3AD084F, cur, 8);
                    logs("  "); if (same(cur, org, 8)) { write_code(base + 0x3AD084F, nw, 8); logs("on   no_full_exposure: indoor candidates get a small exposure arc, not a full circle, at "); }
                    else if (same(cur, nw, 8)) logs("on   no_full_exposure: already patched at "); else logs("off  no_full_exposure: code differs at ");
                    logx(0x3AD084F); logs("\r\n");
                } else logs("  off  no_full_exposure (ini)\r\n");
                if (GetPrivateProfileIntW(L"Cover", L"keep_edges", 1, g_ini)) {
                    /* the cover job's edge filter 0x3AAAA50 drops edges marked unusable (+0x39 bit 0x02) or with full
                       exposure (0x51F1810). Indoors it drops the only edge (the chosen spot), so the source list for the
                       cover points is empty. Keep them: je at 0x3AAADDF and jne at 0x3AAADEA -> nop. */
                    static const u32 at[2] = {0x3AAADDF, 0x3AAADEA};
                    static const u8 org[2][6] = {{0x0F, 0x84, 0xA8, 0x00, 0x00, 0x00}, {0x0F, 0x85, 0x9D, 0x00, 0x00, 0x00}}, nw[6] = {0x66, 0x0F, 0x1F, 0x44, 0x00, 0x00};
                    for (int i = 0; i < 2; i++) { u8 cur[6]; peek(base + at[i], cur, 6);
                        logs("  "); if (same(cur, org[i], 6)) { write_code(base + at[i], nw, 6); logs("on   keep_edges: cover job keeps the indoor cover edge at "); }
                        else if (same(cur, nw, 6)) logs("on   keep_edges: already patched at "); else logs("off  keep_edges: code differs at ");
                        logx(at[i]); logs("\r\n"); }
                } else logs("  off  keep_edges (ini)\r\n");
                {   /* guard (always on): the cover point builder 0x3AB1260 reads the last exposure arc of the chosen edge
                       (count at +0x84) and crashed when an indoor edge had none (0.50 to 0.52). Count 0 -> 1.0. */
                    static const u8 cv[64] = {0x41, 0x8B, 0x8C, 0x24, 0x84, 0x00, 0x00, 0x00, 0x83, 0xE0, 0x03, 0x83, 0xF8, 0x01, 0x0F, 0x94, 0xC0, 0x85, 0xC9, 0x74, 0x12, 0xFF, 0xC9, 0xC4, 0xC1, 0x7A, 0x10, 0x84, 0xCC, 0x8C, 0x00, 0x00, 0x00, 0xFF, 0x25, 0x11, 0x00, 0x00, 0x00, 0xB9, 0x00, 0x00, 0x80, 0x3F, 0xC5, 0xF9, 0x6E, 0xC1, 0xFF, 0x25, 0x02, 0x00, 0x00, 0x00, 0x90, 0x90, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00};
                    static const u8 org[29] = {0x41, 0x8B, 0x8C, 0x24, 0x84, 0x00, 0x00, 0x00, 0x83, 0xE0, 0x03, 0x83, 0xF8, 0x01, 0x0F, 0x94, 0xC0, 0xFF, 0xC9, 0xC4, 0xC1, 0x7A, 0x10, 0x84, 0xCC, 0x8C, 0x00, 0x00, 0x00};
                    u8 cur[29]; peek(base + 0x3AB1C5C, cur, 29); u8 *cave = same(cur, org, 29) ? alloc_near(base) : 0;
                    if (cave) { memcpy(cave, cv, sizeof cv); u64 back = base + 0x3AB1C79; memcpy(cave + 0x38, &back, 8);
                        long long rel = (long long)(u64)cave - (long long)(base + 0x3AB1C5C + 5);
                        if (rel < 0x7FFFFFFFll && rel > -0x80000000ll) { u8 j[29]; for (int i = 0; i < 29; i++) j[i] = 0x90; j[0] = 0xE9; u32 r32 = (u32)rel; memcpy(j + 1, &r32, 4);
                            FlushInstructionCache(GetCurrentProcess(), cave, sizeof cv); write_code(base + 0x3AB1C5C, j, 29); logs("  on   arc_guard: cover point builder handles edges with no exposure arc (0x3AB1C5C)\r\n"); }
                        else logs("  off  arc_guard: hook out of reach\r\n"); }
                    else logs("  off  arc_guard: code differs or no memory\r\n");
                }
                int pm = GetPrivateProfileIntW(L"Cover", L"place_mode", 3, g_ini) & 3;
                int nfc = GetPrivateProfileIntW(L"Cover", L"nearest_cover", 1, g_ini) != 0;
                if (nfc) {   /* 0.57: chooser capture; 0.59: nearest_cover */
                    static const u8 org[10] = {0x83, 0x7D, 0x24, 0x00, 0x0F, 0x84, 0x49, 0x08, 0x00, 0x00};
                    u8 cur[10]; peek(base + 0x3AA771C, cur, 10); u8 *cave = same(cur, org, 10) ? alloc_near(base) : 0;
                    if (cave) { memcpy(cave, cave_chooselog, sizeof cave_chooselog); u8 *e = cave + sizeof cave_chooselog;
                        u64 v = base + 0xAB56E38; memcpy(e - 24, &v, 8); v = base + 0x3AA7F6F; memcpy(e - 16, &v, 8); v = base + 0x3AA7726; memcpy(e - 8, &v, 8);
                        long long rel = (long long)(u64)cave - (long long)(base + 0x3AA771C + 5);
                        if (rel < 0x7FFFFFFFll && rel > -0x80000000ll) { u8 j[10]; for (int i = 0; i < 10; i++) j[i] = 0x90; j[0] = 0xE9; u32 r32 = (u32)rel; memcpy(j + 1, &r32, 4);
                            FlushInstructionCache(GetCurrentProcess(), cave, sizeof cave_chooselog); write_code(base + 0x3AA771C, j, 10); *(u32 *)(e - 28) = nfc ? 1 | (pm & 1 ? 2 : 0) : 0;
                            if (nfc) logs("  on   nearest_cover: the cover spot nearest to the player character is chosen indoors, and outdoors when the top spot is on another level; she is placed on the wall in front of her (0x3AA771C)\r\n"); }
                        else logs("  off  chooser capture: hook out of reach\r\n"); }
                    else logs("  off  chooser capture: code differs or no memory\r\n");
                }
                if (nfc && (pm & 2)) {   /* 0.63: place_on_wall */
                    static const u8 org[6] = {0xC4, 0x41, 0x7A, 0x10, 0x56, 0x34};
                    u8 cur[6]; peek(base + 0x3AA7801, cur, 6); u8 *cave = same(cur, org, 6) ? alloc_near(base) : 0;
                    if (cave) { memcpy(cave, cave_placet, sizeof cave_placet); u8 *e = cave + sizeof cave_placet;
                        u64 v = base + 0xAB56E38; memcpy(e - 16, &v, 8); v = base + 0x3AA7807; memcpy(e - 8, &v, 8);
                        long long rel = (long long)(u64)cave - (long long)(base + 0x3AA7801 + 5);
                        if (rel < 0x7FFFFFFFll && rel > -0x80000000ll) { u8 j[6] = {0xE9, 0, 0, 0, 0, 0x90}; u32 r32 = (u32)rel; memcpy(j + 1, &r32, 4);
                            FlushInstructionCache(GetCurrentProcess(), cave, sizeof cave_placet); write_code(base + 0x3AA7801, j, 6);
                            logs("  on   place_on_wall: indoors she is put on the wall right in front of her (0x3AA7801)\r\n"); }
                        else logs("  off  place_on_wall: hook out of reach\r\n"); }
                    else logs("  off  place_on_wall: code differs or no memory\r\n");
                }
                logs("  place_mode = "); logd(pm); logs(" (1 = spot value, 2 = at placing, 3 = both, 0 = none)\r\n");
                break;
            }
        }
        Sleep(1);
    }
    if (!base) logs("game image not found in memory within 30 minutes; nothing patched\r\n");
   
    return 0;
}

void ka_start_cover(HANDLE inst) {
    g_self = inst;
    if (own_game()) worker((void *)1); else run(worker, 0);
}
