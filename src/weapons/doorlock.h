/* Doors that lock when there is trouble outside. A door has 13 reasons (which flags, which values; at +0x40, the last one that has a say wins)
   and 0x5504C00(door) works out its flags at +0x34 from them: bit 0 locked, bit 19 'open anyway' unless bit 21. While the player is wanted, or
   has aimed or fired in the last minute, a door that is normally open stays open: 'locked' is taken out of the result. Normally open = it
   has been open for 5 seconds, or the map says so (reason 0) and the lock is one for trouble (reason 5).
   With open_locked_doors = 1 normally locked doors do not lock then either; 2 = every door is open, always;
   3 = locked doors stay locked, but can be broken open or picked with the snap gun (a door that can take neither stays as the game has it). The reasons are left as
   they are, so the game's own answer is back the next time it works the door out after that. Doors that were locked before the trouble
   open when the game works them out again during it (it does that for the doors around the player). */
typedef struct { u32 ready, before, after, wanted, aim, kept, script, nr, rva[6], why[26]; u64 door, name; } DLEV;
static DLEV *dl_ev; static volatile u32 dl_nev; static volatile u64 dl_aim; static u64 dl_orig; static int dl_on, dl_all;
static int dl_locked(u32 f) { return (f & 1) && (f & 0x280000) != 0x80000; }
static u32 dl_wanted(void) {
    u64 pl = *(volatile u64 *)(base_g + PED_RVA); if (!pl) return 0;
    u64 r = ((__attribute__((ms_abi)) u64 (*)(u64))(base_g + 0x53C150u))(pl);
    return r ? *(u32 *)(r + 0x5F2C) : 0;
}
typedef struct { u64 door, name, open; u32 ways, z; } DLKNOWN;
static DLKNOWN dl_known[2048];
/* The game locks for trouble with reason 5; the others (2: a script keeps the door shut) are doors that are normally locked, whatever the map says. */
static int dl_top(u64 door) { const volatile u32 *r = (const volatile u32 *)(door + 0x40); for (int i = 12; i >= 0; i--) if (r[2 * i] & 1) return i; return -1; }
static int dl_normally_open(u64 door, u64 now) {
    DLKNOWN *k = &dl_known[(door / 0x130) & 2047]; const u32 *r0 = (const u32 *)(door + 0x40);
    if (dl_top(door) == 5 && (r0[0] & 1) && !(r0[1] & 1)) return 1;
    return k->door == door && k->name == *(u64 *)(door + 0x10) && k->open && now - k->open >= 5000;
}
static void dl_learn(u64 door, u64 now, int locked) {
    DLKNOWN *k = &dl_known[(door / 0x130) & 2047]; u64 name = *(u64 *)(door + 0x10);
    if (k->door != door || k->name != name) { k->door = door; k->name = name; k->open = 0; k->ways = 0; }
    if (locked || !(*(volatile u32 *)(door + 0x40) & 1) || dl_top(door) == 10) k->open = 0;   /* open does not count: the door is going away (no map reason), or it was broken or picked (reason 10) */
    else if (!k->open) k->open = now;
}
/* What can be done with a locked door: 1 = known, 2 = it can be broken open, 4 = it can be picked. These are the
   game's own rules (0xE7D1B0, 0xE7CFC0, 0xE7BFE0). Known only while the door is there; remembered per door. */
static u32 dl_ways(u64 door) {
    DLKNOWN *k = &dl_known[(door / 0x130) & 2047]; u64 name = *(u64 *)(door + 0x10); u32 id = *(volatile u32 *)(door + 0x2C), w = 1;
    u32 old = k->door == door && k->name == name ? k->ways : 0;
    if (!id || id == 0x1FFFF) return old;
    u64 e = ((__attribute__((ms_abi)) u64 (*)(u32))(base_g + 0x54AA3E0u))(id); if (!e) return old;
    u64 in = ((__attribute__((ms_abi)) u64 (*)(u32))(base_g + 0x4FBBE70u))(*(u32 *)(e + 0x9C)); if (!in || *(u64 *)(in + 0x40) != door) return old;
    u64 set = *(u64 *)(in + 0x50); if (!set) return old;
    u8 grp = *(u8 *)(set + 0xD), cls = *(u8 *)(in + 0x7E); u32 type = *(u16 *)(door + 0x20), f2 = *(volatile u32 *)(door + 0x38);
    int never = (*(u8 *)(set + 6) & 8) || (f2 & 0x40) || grp == 0xB || grp == 0x13 || grp == 0x16 || grp == 0x17 || ((type == 3 || type == 4) && grp >= 3 && grp <= 6);
    if (!never) {
        if (cls == 3 && grp <= 12 && ((0x11FAu >> grp) & 1) && !(f2 & 0x40000)) w |= 2;
        if (grp == 1 || grp == 9) w |= 4;
    }
    return w;
}
static __attribute__((ms_abi, noinline)) void dl_look(u64 door, u32 before, u64 *sp) {
    volatile u32 *f = (volatile u32 *)(door + 0x34); u32 after = *f, kept = 0;
    u64 now = GetTickCount64(); int normal = dl_normally_open(door, now);
    if (dl_on && dl_all == 3) {   /* a locked door stays locked, but it can be broken open or picked with the snap gun: bit 8 = a kick
                                     breaks the lock, bit 10 = 'Break Open' (the door action is a button; without it there is 'Plant Explosive'), bit 12 = the snap gun, 6, 7, 9 and 11 are what the game's own doors of that kind have too, bit 21 = can not move. A door that is normally open does not lock in trouble. */
        if (dl_locked(after)) {
            u64 m = dl_aim;
            if (normal && (dl_wanted() || (m && now - m < 60000))) { *f = after & ~1u; }
            else {
                u32 w = dl_ways(door);
                if (w == 1 && (after & 0x1000) && *(u16 *)(door + 0x20) != 1) { *f = after & ~0x200000u; }   /* a sliding door of the game's own that can be forced */
                else if (w == 1) { }   /* it can not be broken or picked: it stays as the game has it */
                else { *f = (after & ~0x200000u) | 0xFC0u | (!w || (w & 4) ? 0x1000u : 0); }
                dl_learn(door, now, 1); dl_known[(door / 0x130) & 2047].ways = w; return;
            }
        }
        dl_learn(door, now, dl_locked(*f)); return;
    }
    if (dl_on && dl_all == 2) {   /* every door is open, always: 'locked' and 'can not move' (bit 21) are taken out */
        if (dl_locked(after)) { *f = after & ~0x200001u; }
        dl_learn(door, now, 0); return;
    }
    int still = dl_locked(before) && dl_locked(after);   /* it was locked before the trouble: the game works it out again then, so with dl_all it opens here */
    if (dl_locked(before) == dl_locked(after) && !(still && dl_on && dl_all)) { dl_learn(door, now, dl_locked(after)); return; }
    u32 wanted = dl_wanted(); u64 a = dl_aim; u32 aim = a ? (u32)((GetTickCount64() - a) / 1000) : 9999;
    if (still && !wanted && aim >= 60) { dl_learn(door, now, 1); return; }
    if (dl_on && dl_locked(after) && (wanted || aim < 60)) { if (normal || dl_all) { *f = after & ~1u; kept = 1; } else kept = 2; }
    dl_learn(door, now, dl_locked(*f) || (kept == 1 && !normal));
    if (!dl_ev || dl_nev >= 4096) return;
    u32 n = __atomic_fetch_add(&dl_nev, 1, __ATOMIC_SEQ_CST); if (n >= 4096) return;
    DLEV *e = &dl_ev[n]; e->before = before; e->after = after; e->wanted = wanted; e->aim = aim; e->kept = kept; e->script = g_curscript ? *g_curscript : 0; e->door = door;
    for (int i = 0; i < 26; i++) e->why[i] = ((volatile u32 *)(door + 0x40))[i];
    e->name = *(volatile u64 *)(door + 0x10); e->nr = 0;
    u64 *end; __asm__ volatile("movq %%gs:8, %0" : "=r"(end));
    for (u32 i = 0; i < 200 && sp < end && e->nr < 6; i++, sp++) {
        u64 r = *sp - base_g; if (r < 0x1010 || r >= 0x5F40000u) continue;
        const u8 *c = (const u8 *)*sp;
        if (c[-5] == 0xE8 || (c[-6] == 0xFF && c[-5] == 0x90) || (c[-3] == 0xFF && (c[-2] & 0xF8) == 0x50) || (c[-2] == 0xFF && (c[-1] & 0xF8) == 0xD0)) e->rva[e->nr++] = (u32)r;
    }
    __atomic_store_n(&e->ready, 1, __ATOMIC_SEQ_CST);
}
static __attribute__((ms_abi)) u64 dl_hook(u64 door) {
    u32 before = *(volatile u32 *)(door + 0x34);
    u64 r = ((__attribute__((ms_abi)) u64 (*)(u64))dl_orig)(door);
    dl_look(door, before, (u64 *)__builtin_frame_address(0));
    return r;
}
static void dl_tick(u64 t0) {
    static u32 rd; static u64 lastc; static int up;
    if (!g_dl) return;
    if (!up) { up = 1; if (GetPrivateProfileIntW(L"WeaponsAnywhere", L"door_log", 0, g_ini)) dl_ev = VirtualAlloc(0, sizeof(DLEV) * 4096, 0x3000, 4); dl_on = GetPrivateProfileIntW(L"WeaponsAnywhere", L"doors_stay_open", 1, g_ini) != 0;
        dl_orig = (u64)g_dl + 16; *(volatile u64 *)(g_dl + g_dl_len - 16) = (u64)dl_hook; dl_all = (int)GetPrivateProfileIntW(L"WeaponsAnywhere", L"open_locked_doors", 3, g_ini); 
        for (int i = 0; i < g_nway; i++) *g_way[i] = dl_on && dl_all == 3; logs("  doors_stay_open = "); logd((u64)dl_on); logs(", open_locked_doors = "); logd((u64)dl_all); logs("\r\n"); }
    if (g_shot) { u64 c = *(volatile u64 *)(g_shot - 64); if (c != lastc) { lastc = c; dl_aim = GetTickCount64(); } }
    for (; dl_ev && rd < 4096 && rd < dl_nev && dl_ev[rd].ready; rd++) {
        DLEV *e = &dl_ev[rd]; int top = -1; for (int i = 12; i >= 0; i--) if (e->why[2 * i] & 1) { top = i; break; }
        logs("D "); logd((GetTickCount64() - t0) / 1000); logs(e->kept == 1 ? dl_locked(e->before) ? " OPENED (was locked before)" : " LOCK REFUSED" : e->kept == 2 ? " locked (normally locked)" : dl_locked(e->after) ? " locked" : " unlocked"); logs(" by reason "); if (top < 0) logs("none"); else logd((u64)top);
        logs(" wanted "); logd(e->wanted); logs(" last aimed "); logd(e->aim); logs("s flags "); logx(e->before); logs(">"); logx(e->after); logs(" door "); logx(e->door); logs(" "); logx(e->name);
        logs(" script "); logx(e->script); logs(" reasons:"); for (int i = 0; i < 13; i++) if (e->why[2 * i]) { logs(" "); logd((u64)i); logs("="); logx(e->why[2 * i]); logs("/"); logx(e->why[2 * i + 1]); }
        logs(" from:"); for (u32 i = 0; i < e->nr; i++) { logs(" "); logx(e->rva[i]); } logs("\r\n");
    }
}
