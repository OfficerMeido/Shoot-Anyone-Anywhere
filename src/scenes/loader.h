/* finding the game, patching, log */
#define WINAPI __stdcall
#define IMPORT __declspec(dllimport)
typedef struct { void *BaseAddress, *AllocationBase; u32 AllocationProtect; u16 PartitionId; SIZE_T RegionSize; u32 State, Protect, Type; } MBI;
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
void *memcpy(void *, const void *, SIZE_T); void *memset(void *, int, SIZE_T);

#define GAME_STAMP 0x6AF783D4u
#define GAME_SIZE 0xB06D000u
static HANDLE g_self;
static WCHAR g_ini[600];
static void logs(const char *s) { ka_log(KA_SCENES, s); }
static void logx(u64 v) { char b[19], *p = b + 18; *p = 0; do { *--p = "0123456789ABCDEF"[v & 15]; v >>= 4; } while (v); *--p = 'x'; *--p = '0'; logs(p); }
static void logd(u64 v) { char b[21], *p = b + 20; *p = 0; do { *--p = (char)('0' + v % 10); v /= 10; } while (v); logs(p); }
static u64 t0;
static void stamp(u32 t) { u32 d = t - (u32)t0; logs("  t="); logd(d / 1000); logs("."); logd(d / 100 % 10); logs("s "); }
static int peek(u64 at, void *out, SIZE_T n) { SIZE_T got = 0; return ReadProcessMemory(GetCurrentProcess(), (const void *)at, out, n, &got) && got == n; }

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
    u64 own = (u64)GetModuleHandleW(0), me = (u64)g_self, a = 0x10000; MBI m;
    while (a < 0x7FFFFFFF0000ull && VirtualQuery((void *)a, &m, sizeof m)) {
        u64 b = (u64)m.BaseAddress, sz = m.RegionSize ? m.RegionSize : 0x1000;
        if (m.State == 0x1000 && b == (u64)m.AllocationBase && b != own && b != me) {
            u8 h[2]; u32 pe, id[2];
            if (peek(b, h, 2) && h[0] == 'M' && h[1] == 'Z' && peek(b + 0x3c, &pe, 4) && pe < 0x1000 &&
                peek(b + pe + 8, &id[0], 4) && peek(b + pe + 0x50, &id[1], 4) && id[0] == GAME_STAMP && id[1] == GAME_SIZE) return b;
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
        if (below > (i + 1) * 0x10000 + 0x10000) { p = VirtualAlloc((void *)(below - (i + 1) * 0x10000), 0x1000, 0x3000, 0x40); if (p) return p; }
    }
    return 0;
}
static void write_code(u64 at, const u8 *src, u32 n) {
    u32 old, tmp;
    if (!VirtualProtect((void *)at, n, 0x40, &old)) return;
    memcpy((void *)at, src, n);
    VirtualProtect((void *)at, n, old, &tmp);
    FlushInstructionCache(GetCurrentProcess(), (void *)at, n);
}
static void put4(u8 *p, u64 v) { for (int i = 0; i < 4; i++) p[i] = (u8)(v >> (8 * i)); }
static void put8(u8 *p, u64 v) { for (int i = 0; i < 8; i++) p[i] = (u8)(v >> (8 * i)); }
static int same(const u8 *a, const u8 *b, u32 n) { while (n--) if (*a++ != *b++) return 0; return 1; }

