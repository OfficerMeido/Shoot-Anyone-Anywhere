/* killanyone, part 'scenes' (made from VI Free Cutscene). GTA VI Xbox Series build 1.0.2.1.
   Always on ([Scenes] in killanyone.ini): the limits missions put on walking and running, zones the player character may not walk into, people in
   cutscenes can be hit, killed, taunted and robbed.
   F3 (key = 3), or always_on = 1: free during cutscenes: the player character leaves the scene and keeps control, camera, weapons and HUD. F4 = first / third person.
   No C runtime: clang + lld-link against kernel32 only. */
typedef unsigned long long u64; typedef unsigned int u32; typedef unsigned short u16; typedef unsigned char u8;
typedef u64 SIZE_T; typedef int BOOL; typedef void *HANDLE; typedef unsigned short WCHAR;
#include "../ka.h"
#include "loader.h"
#include "natives.h"
IMPORT HANDLE WINAPI LoadLibraryW(const WCHAR *);
IMPORT BOOL WINAPI Beep(u32, u32);
IMPORT void *WINAPI GetProcAddress(HANDLE, const char *);

#define PED_RVA 0xAB56E38u
#define F_CUTSCENE 0x1D7B350u      /* () -> bool */
#define SCENE_ID 0x8002EDCu
#define F_INSCENE 0x3162D20u       /* (ref *) -> slot of the scene this one is in, or -1 */
#define F_COMP 0x4DA10F0u          /* (id) -> AI part, +0x650 its tasks */
#define F_TASK 0x4F3EA40u          /* (tasks, type) -> task or 0 */
#define F_PLAYER 0x53C150u         /* (ped) -> player record: +0x14 bit 5, +0x5F38, +0x5F40 = control locked */
#define DIRS 0x8012930u            /* camera directors: array, +8 u16 how many; +0x258 state, +0x25E 'leave this one out' */
#define CAM_GAME 0x99FECE8u
#define F_INFO 0x4DA6540u          /* (id) -> +0x1080 player info: +0xC4 = why the controls are off (0 = on) */
#define F_FLAGS 0x4E59150u         /* (id) -> +0x2B bit 0 / 1: may he have the pad */
#define PADSYS 0xAB77B90u          /* buttons: +0x48 table of 0x160 bytes each, +0x158 bit 1 = switched on */
#define F_BUTTON 0xB1B050u         /* (sys, out, name hash) -> {u16 number, u8} */
#define F_VIEW 0x5047900u          /* () -> view settings: +0xD0 a script's choice is on, +0xB4 that choice, +0xAC the player's; 2 = first person */
#define F_VIEWSET 0x41F8E40u       /* (0-2) */
#define F_VIEWCLEAR 0x41F8E60u     /* () */
#define N_CLEAR 0x44BD5C0u         /* CLEAR_PED_TASKS_IMMEDIATELY(ped, 0, 0) */
typedef struct { u64 a, b; } REF;
#define CALL(ret, rva, ...) ((ret (*)(__VA_ARGS__))(g_base + (rva)))

static u64 g_base;
/* settings */
static u32 o_speed = 1, o_walls = 1, o_kill = 1, o_talk = 1, o_always, o_beep = 1, o_key = 3, o_mute = 1;
static volatile u32 sc_on;                 /* free during cutscenes, the key */
static volatile u32 g_hold;                /* a mission holds the player character (slow, no weapons or no control), no cutscene */
static volatile u32 g_ghosts;              /* time: somebody who is in a scene is near */
/* on by itself: see sig_see() */
static volatile u32 sig_noctl, sig_nowpn; static volatile int spd_lim = 300; static u32 auto_on; static volatile u32 played;
static volatile u32 k_free, k_cam, k_first, forced;                 /* set by the keys */
static volatile long g_busy;
static volatile u32 *g_cavehud; static u32 g_view;
static volatile u32 *g_cavefree;                   /* read by the hook at 0x5071920 */
static const u32 BTN[] = { 0x4D8FB4C1, 0xFDA83190, 0xA987235F, 0xD2047988, 0xD9D0E1C0, 0x8FFC75D6, 0xF84FA74F, 0x07CE1E61, 0x9469BE68, 0xB2F377E8, 0x215BD5F2, 0xB238FE0B, 0x080B8809, 0xE30CD707, 0xDE794E3E, 0xDB096B85, 0xCEFD9220 };
#define NB 17   /* move l/r, u/d, look l/r, u/d, jump, sprint, aim, attack, draw weapon, melee, light, put away, weapon wheel, reload, cover, duck, enter */
static u8 *btn[NB];
static const u32 SKIP[2] = { 0xCDC4E4E9, 0x1257E930 };   /* skip cutscene, skip sequence: on the sprint button */
static u8 *skip[2]; static u32 skip_off;

static void native(u32 rva, const REF *who, u64 *ret) {
    u64 args[16], ctx[4]; for (int i = 0; i < 16; i++) { ((volatile u64 *)args)[i] = 0; ret[i] = 0; }
    args[0] = who->a; args[1] = who->b; ctx[0] = (u64)args; ctx[1] = (u64)ret; ctx[2] = 0; ctx[3] = 0;
    CALL(void, rva, u64 *)(ctx);
}
static u64 *dirs(u32 *n) { u64 *a = *(u64 **)(g_base + DIRS); *n = a ? *(u16 *)(g_base + DIRS + 8) : 0; if (*n > 32) *n = 32; return a; }
static u32 sig_now, left_out, was_cut, started, frees, last_free;
static void camera(int on) {
    u32 n; u64 *a = dirs(&n), game = *(u64 *)(g_base + CAM_GAME);
    for (u32 i = 0; i < n; i++) {
        if (!a[i] || a[i] == game) continue;
        u8 *f = (u8 *)(a[i] + 0x25D);                    /* [0] for the next update, [1] the current one */
        if (on) { f[0] = 1; f[1] = 1; left_out |= 1u << i; }
        else if (left_out >> i & 1) f[0] = f[1] = 0;
    }
    if (!on) left_out = 0;
}
/* 0x53AF5E0 (camera, ..): every frame, for each camera right before the game picks one. It takes the mark [0] over to [1] and wipes it, so it is set here:
   set from the scripts' side only, a frame in which no script asks for the player character would show the cutscene's camera. */
static void cam_update(u64 cam, u64 b, u64 c, u64 d) {
    if (was_cut && k_cam && cam != *(u64 *)(g_base + CAM_GAME)) *(volatile u8 *)(cam + 0x25D) = 1;
    CALL(void, 0x53AF5E0u, u64, u64, u64, u64)(cam, b, c, d);
}
static u8 *button(u32 name) {
    struct { u16 n; u8 k, x; u32 y; } o = { 0, 0, 0, 0 };
    CALL(u64, F_BUTTON, u64, void *, u32)(g_base + PADSYS, &o, name);
    u64 t = *(u64 *)(g_base + PADSYS + 0x48);
    return o.n && o.k && t && o.n < *(u32 *)(g_base + 0xAB77BD4u) ? (u8 *)(t + (u64)o.n * 0x160 + 0x158) : 0;
}
/* Every button the game knows (857 names at ACTIONS): those that are on in normal play are kept on while free, whatever the cutscene or the mission switches off
   (the weapon wheel, for one). The two for skipping stay out of it. */
#define ACTIONS 0x6191244u
#define NACT 857
static const u32 WHEEL[] = { 0xAC4BD4F1, 0x390948DC, 0xBA60039F };
static u8 *wheel_btn[3]; static u8 *act[NACT]; static u16 act_on[NACT]; static u32 act_n;
static void act_find(void) { const u32 *h = (const u32 *)(g_base + ACTIONS); for (u32 i = 0; i < NACT; i++) act[i] = h[i] && h[i] != SKIP[0] && h[i] != SKIP[1] ? button(h[i]) : 0; }
static void act_look(void) {
    act_find(); if (++act_n > 200) { act_n /= 2; for (u32 i = 0; i < NACT; i++) act_on[i] /= 2; }
    for (u32 i = 0; i < NACT; i++) if (act[i] && (*act[i] & 2)) act_on[i]++;
}
static int act_mine(u32 i) { if (act_n >= 3 && act_on[i] * 2 > act_n) return 1; u32 h = ((const u32 *)(g_base + ACTIONS))[i]; return h == WHEEL[0] || h == WHEEL[1] || h == WHEEL[2]; }
static void act_free(void) { for (u32 i = 0; i < NACT; i++) if (act[i] && !(*act[i] & 2) && act_mine(i)) *(volatile u8 *)act[i] |= 2; }
/* 'may not choose a weapon' (0x4A80B10, 0x4A81440): bit 25 at + 0x10 of his marks. It lasts, so one from before he/she was free is taken off, and put back if it is still the cutscene's turn afterwards */
/* the same for the weapon wheel's buttons alone, right before its script looks at them */
static void act_wheel(void) { for (u32 i = 0; i < 3; i++) { u8 *b = wheel_btn[i]; if (b && !(*b & 2)) *(volatile u8 *)b |= 2; } }
/* The weapon wheel is one of the player's 'actions' (class 0x5D728C0, name 0x47008ED, + 0x24). 0x36D9460 (all, action, who and what), called at 0xFEFF3 every frame, says whether an
   action may start: 1 = yes, else the reason why not (kept at + 0x74). Each action has marks for what it does not care about; while free the wheel gets those for everything a
   cutscene brings along, only for the length of the question. The button and the rest are asked as always.
   + 0xD4: 2 (reason 0x145), 8 (0x1BE), 0x40 (0xD7), 0x80 (0xD8), 0x100 (0xCC) = does not matter; 0x200 (0x235), 0x400 (0x35A), 0x800 (0x35D), 0x4000 (0x34D), 0x100000 (0x262),
   0x2000000 (0xE7) = matters. + 0xD3: 0x10 (0xE0) = does not matter. + 0xE8: marks of the person that forbid it (0x22). all + 0x1B71: no actions at all (0x3CF) */
#define WHEEL_ACTION 0x47008EDu
static int freed(void);
static u32 may_start(u64 all, u64 act, u64 in) {
    if (!act || *(u32 *)(act + 0x24) != WHEEL_ACTION || !freed()) return CALL(u32, 0x36D9460u, u64, u64, u64)(all, act, in);
    volatile u32 *a = (volatile u32 *)(act + 0xD4), *e = (volatile u32 *)(act + 0xE8); volatile u8 *d = (volatile u8 *)(act + 0xD3), *n = (volatile u8 *)(all + 0x1B71); u32 a0 = *a, e0 = *e; u8 d0 = *d, n0 = *n;
    *a = (a0 | 0x1CAu) & ~0x2104E00u; *e = 0; *d = d0 | 0x10; *n = 0;
    u32 r = CALL(u32, 0x36D9460u, u64, u64, u64)(all, act, in);
    *a = a0; *e = e0; *d = d0; *n = n0; return r;
}
/* The wheel's own question (0xA31440) first asks whether the mark 0x3CF23439 is on (0xA31520, called at 0xA31452): a cutscene puts it on with the rest of what it hides, and the
   answer is then 0x3A8. While free it counts as off, for the wheel only */
static u32 wheel_hidden(u32 mark) { return freed() ? 0 : CALL(u32, 0xA31520u, u32)(mark); }
/* The wheel's script is told as well. The game keeps a list of who wants to hear about which mark (0x7BC5D40 places of 16, 0x7BC5D48: 16 bytes used or not, then 16 x { mark, script, what to
   call for 'on', for 'off' }). 'On' makes the script block its wheel (0x2A1EF10), 'off' unblocks it (0x29D43D0). While free it gets an 'off' although the mark stays on, and the 'on' again when the
   player character is no longer free; the 'off' of the cutscene itself is then not passed on a second time. Done the way the script commands for marks do it: with their lock, from inside a command */
#define WHEEL_MARK 0x3CF23439u
static volatile u32 k_told;                                         /* 1 = the script was told 'off' while the mark is on */
static u64 mark_entry(u32 mark) {
    u32 c = *(u32 *)(g_base + 0x7BC5D40u), i = mark >> 7; u64 a = *(u64 *)(g_base + 0x7BC5D48u); if (!c || (c & (c - 1)) || !a) return 0;
    for (u32 t = 0; t < c; t++, i++) { u64 g = a + (i & (c - 1)) * 0x110ull; int gap = 0; for (u32 k = 0; k < 16; k++) { u8 u = *(u8 *)(g + k); if (u == 0x80) gap = 1; if (u == (mark & 0x7F) && *(u32 *)(g + 0x10 + k * 16) == mark) return g + 0x10 + k * 16; } if (gap) return 0; }
    return 0;
}
static void mark_on(u64 who, u32 inside, u64 what) { if (who && *(u32 *)(who - 4) == WHEEL_MARK) k_told = 0; CALL(void, 0x2A1EF10u, u64, u32, u64)(who, inside, what); }
static void mark_off(u64 who, u32 inside) { if (who && *(u32 *)(who - 4) == WHEEL_MARK && k_told) { k_told = 0; return; } CALL(void, 0x29D43D0u, u64, u32)(who, inside); }
static void wheel_tell(void) {
    u32 f = freed() ? 1 : 0; if (f == k_told) return;
    u64 tls;
#ifdef MOCK
    tls = mock_tls;
#else
    __asm__ volatile("movq %%gs:0x58, %0" : "=r"(tls)); tls = *(u64 *)tls;
#endif
    u64 in = *(u64 *)(tls + 0x1478); if (!in || !*(u64 *)(in + 8)) return;
    u64 box[16]; CALL(void, 0x4B40u, u64)(g_base + 0xAAD44E0u); CALL(void, 0x644B10u, u64, u32)((u64)box, 2);      /* 2 = the store the 'what to call' is in */
    if (!(CALL(u32, 0xA31520u, u32)(WHEEL_MARK) & 255)) k_told = 0;
    else { u64 e = mark_entry(WHEEL_MARK); if (e && f) { k_told = 1; CALL(void, 0x29D43D0u, u64, u32)(e + 4, 1); }
        else if (e) { k_told = 0; u32 w[4] = { WHEEL_MARK, 0, *(u32 *)(*(u64 *)(in + 8) + 0x348), 0 }; CALL(void, 0x2A1EF10u, u64, u32, u64)(e + 4, 1, (u64)w); } }
    CALL(void, 0x644920u, u64)((u64)box); CALL(void, 0x4D9DAB0u, u64)(g_base + 0xAAD44E0u);
}
static u32 no_choice;
static void choice(u64 ped, int on) {
    u64 m = CALL(u64, 0x4EDA820u, u32)(*(u32 *)(ped + 0x9C)); if (!m) return; volatile u32 *f = (volatile u32 *)(m + 0x10);
    if (on) { if (*f & 0x2000000u) { no_choice = 1; *f &= ~0x2000000u; } } else if (no_choice) { no_choice = 0; if (was_cut) *f |= 0x2000000u; }
}
static void buttons(void) { for (u32 i = 0; i < NB; i++) btn[i] = button(BTN[i]); for (u32 i = 0; i < 2; i++) skip[i] = button(SKIP[i]); skip_off = 0; act_find(); for (u32 i = 0; i < 3; i++) wheel_btn[i] = button(WHEEL[i]); }
static void no_skip(int on) {
    for (u32 i = 0; i < 2; i++) if (skip[i]) {
        if (on) { if (*skip[i] & 2) { *skip[i] &= 0xFD; skip_off |= 1u << i; } }
        else if (skip_off >> i & 1) *skip[i] |= 2;
    }
    if (!on) skip_off = 0;
}
/* his weapon part: +0x1454 bit 5 = he may have a weapon in his hands (scripts: 0x9827464987FCF387); off = the wheel's choice is dropped (0x1A84EB0) */
static u8 *may_hold(u64 ped) { u64 w = CALL(u64, 0x4F3A1D0u, u32)(*(u32 *)(ped + 0x9C)); return w ? (u8 *)(w + 0x1454) : 0; }
static volatile u32 g_hold;
static u32 *off_why(u64 ped) { u64 r = CALL(u64, F_INFO, u32)(*(u32 *)(ped + 0x9C)), p = r ? *(u64 *)(r + 0x1080) : 0; return p ? (u32 *)(p + 0xC4) : 0; }
/* third person unless F4 asked for first person */
static void view(int on) {
    if (on) { u64 w = CALL(u64, F_VIEW, void)(); CALL(void, F_VIEWSET, u32)(k_first ? 2 : w && *(u32 *)(w + 0xAC) <= 2 ? *(u32 *)(w + 0xAC) : 1); g_view = 1; }
    else if (g_view) { CALL(void, F_VIEWCLEAR, void)(); g_view = 0; }
}
static u32 picks, free_at, tr_t; static volatile u32 tr_on, tr_tid, tr_force;      /* a gun is being picked at the wheel, on this thread */
#ifdef MOCK
static u32 tid(void) { return 77; }
#else
static u32 tid(void) { u32 t; __asm__ volatile("movl %%gs:0x48, %0" : "=r"(t)); return t; }
#endif
static volatile u32 tr_done, keep;
static int tracing(void) { return tr_on && !tr_done && tr_tid == tid(); }
static u32 in_hand0(u64 e) { u64 it = *(u64 *)(e + 0x90); return it ? *(u32 *)(it + 0x18) : 0; }
static u64 player(void) { return *(volatile u64 *)(g_base + PED_RVA); }
static int freed(void) { return was_cut && k_free; }
static int hold(void) { return freed() || g_hold; }
static volatile u32 g_real;
/* 0x11390A0: every change of what somebody holds is carried out there. a = his slots (-> his equipment), b = list of moves (0x48 bytes each):
   +0x20 from slot, +0x2C to slot (-1 = none). Slots 0, 1, 14-17 are the hands. While free, the gun picked at the wheel stays in the
   hand: a change that only takes it out is refused, unless it is the wheel's own. */
static volatile u32 put_wish;         /* the same, as long as the button is down */
static volatile u32 put_away_at;      /* the player pressed a weapon button with something in the hand: may be put away */
static u64 change(u64 a, u64 b) {
    u64 ped = player(), e = ped ? CALL(u64, 0x50E1520u, u32)(*(u32 *)(ped + 0x9C)) : 0;
    if (!e || *(u64 *)a != e) return CALL(u64, 0x11390A0u, u64, u64)(a, b);
    int own = tracing(); u32 had = in_hand0(e), out = 0, in = 0, nm = *(u32 *)(b + 0x34); u64 m = *(u64 *)(b + 0x38);
    if (!m || nm > 32) nm = 0;
    for (u32 i = 0; i < nm; i++, m += 0x48) { u32 f = *(u32 *)(m + 0x20), t = *(u32 *)(m + 0x2C); if (t < 18 && (0x3C003u >> t & 1)) in = 1; else if (f < 18 && (0x3C003u >> f & 1)) out = 1; }
    if (!own && had && out && !in && freed() && had == keep && !(put_away_at && (int)((u32)GetTickCount64() - put_away_at) < 1500)) return 0;
    u64 r = CALL(u64, 0x11390A0u, u64, u64)(a, b);
    if (own) { keep = in_hand0(e); tr_done = 1; } else if (freed() && in && in_hand0(e)) keep = in_hand0(e);      /* drawn with a button: stays too */
    return r;
}
/* ---- what scripts do to his/her speed and actions. Speed limits: never done. Ways of walking: not done while a mission holds him/her or while free. The rest: only while free. */
/* which: 0-3 speeds, 4 and 5 gait and walking with somebody, 6 actions off, 7 restricted, 8 no shooting. 1 = not done */
static int limit(u32 k) { return k < 4 ? o_speed || freed() : k == 6 || k == 8 ? freed() : freed() || (o_speed && hold()); }
static void l_max(u64 p, float v) { if (p && p == player() && limit(0)) return; CALL(void, 0x4BE0BD0u, u64, float)(p, v); }
static void l_min(u64 p, float v) { if (p && p == player() && limit(1)) return; CALL(void, 0x4BE04B0u, u64, float)(p, v); }
static void l_rate(u64 p, float v) { if (p && p == player() && limit(2)) return; CALL(void, 0x4BE35C0u, u64, float)(p, v); }
static void l_mult(float v, u8 x) { if (limit(3) && v < 1.0f) return; CALL(void, 0x44ED960u, float, u8)(v, x); }
static void l_gait(u8 p, float v, int ms, float h, u8 x, u8 y) { if (limit(4)) return; CALL(void, 0x450F7D0u, u8, float, int, float, u8, u8)(p, v, ms, h, x, y); }
static void l_with(u8 p, REF *r, u64 c) { if (limit(5)) return; CALL(void, 0x450FFD0u, u8, REF *, u64)(p, r, c); }
static void l_acts(u8 m) { if (limit(6)) return; CALL(void, 0x451A4C0u, u8)(m); }
static void l_restr(u8 p, u8 on) { if (on && limit(7)) return; CALL(void, 0x4512980u, u8, u8)(p, on); }
static void l_fire(u64 a) { if (limit(8)) return; CALL(void, 0x451A430u, u64)(a); }
/* Marks (the list of SET_PED_CONFIG_FLAG) a mission puts on him/her: 772, 808, 948, 999 in the first scene, one of them probably slows him down. Those that are
   not on in normal play are kept off while free and put back afterwards. want: 1 = the script wants it off, 2 = on. */
static u8 want_mark[1116], held_mark[1116]; static u32 base_mark[35]; static volatile u32 have_base, nheld;
static int is_base(u32 f) { return (int)(base_mark[f >> 5] >> (f & 31) & 1); }
static void set_mark(u64 p, u32 f, u32 on) { CALL(void, 0x1267370u, u64, u32, u32)(p, f, on); }
static void l_flag(REF *r, u32 flag, u8 on) {
    REF k = *r; u64 p = k.a ? CALL(u64, 0x526E340u, REF *)(&k) : 0;
    if (p && p == player() && flag < 1116) {
        want_mark[flag] = on ? 2 : 1; int keep_off = on && (freed() || (o_speed && g_hold)) && have_base && !is_base(flag);
        if (keep_off) { held_mark[flag] = 1; nheld = 1; return; }
        held_mark[flag] = 0;
    }
    CALL(void, 0x1267310u, REF *, u32, u8)(r, flag, on);
}
static void marks_free(u64 p, int on) {
    if (on) { if (!have_base) return; for (u32 f = 0; f < 1116; f++) if (want_mark[f] == 2 && !is_base(f)) { set_mark(p, f, 0); held_mark[f] = 1; nheld = 1; } }
    else if (nheld) { nheld = 0; for (u32 f = 0; f < 1116; f++) if (held_mark[f]) { held_mark[f] = 0; if (want_mark[f] == 2) set_mark(p, f, 1); } }
}
/* ---- scripts that turn the camera or pull the player along. Not done while free. */
static int camstop(void) { return was_cut && k_cam; }
static void c_hp(float a, float b, float c, u8 d) { if (camstop()) return; CALL(void, 0x3CEABF0u, float, float, float, u8)(a, b, c, d); }
static void c_rel(float a, float b, float c) { if (camstop()) return; CALL(void, 0x3CEABA0u, float, float, float)(a, b, c); }
static void c_world(float a, float b, u8 c) { if (camstop()) return; CALL(void, 0x3CEAB80u, float, float, u8)(a, b, c); }
static void c_cut(float a, float b) { if (camstop()) return; CALL(void, 0x3CE3DB0u, float, float)(a, b); }
static void c_lim(u8 a, float b, float c) { if (camstop() && a) return; CALL(void, 0x3CE3250u, u8, float, float)(a, b, c); }
static void c_after(float a, float b) { if (camstop()) return; CALL(void, 0x4482120u, float, float)(a, b); }
static void c_next(float a, float b) { if (camstop()) return; CALL(void, 0x44820B0u, float, float)(a, b); }
static void c_speed(float a) { CALL(void, 0x451BFD0u, float)(freed() && a < 1.0f ? 1.0f : a); }
static u64 c_strength(float a, float b) { if (freed()) a = b = 0.0f; return CALL(u64, 0x451BEF0u, float, float)(a, b); }
/* ---- the black bars: 0x98C16C8 counts who wants them (0x56D93E0 adds and takes off). Held at 0 while free. */
static u32 bars_held;
static void bars(int off, int real) {
    volatile short *n = (volatile short *)(g_base + 0x98C16C8u);
    if (off) { if (*n > 0) { bars_held += (u32)*n; *n = 0; } if (!real) bars_held = 0; }
    else if (bars_held) { if (real) *n = (short)(*n + (short)bars_held); bars_held = 0; }
}
/* limits that were already there when it came on: taken off, every time the scripts are asked who the player is */
static void unlimit(u64 ped) {
    u32 id = *(u32 *)(ped + 0x9C); u64 l = CALL(u64, 0x4D9F7C0u, u32)(id), m = CALL(u64, 0x4DD79F0u, u32)(id), r = CALL(u64, F_INFO, u32)(id);
    if (l) { *(volatile u8 *)(l + 0x14E8) = 0; *(volatile u8 *)(l + 0x14E9) = 0; *(volatile u8 *)(l + 0x1D20) = 0; }      /* top speed, lowest speed, pace */
    if (m && *(u32 *)(m + 0x1610)) *(volatile u32 *)(m + 0x1610) = 0;                                                     /* walk style */
    float *fac = (float *)(g_base + 0x6D31440u); if (*fac > 0.0f && *fac < 1.0f) *(volatile float *)fac = -1.0f;
    volatile u8 *acts = (volatile u8 *)(g_base + 0x9E24F51u); if (*acts) *acts = 0;
    if (r) {
        volatile u8 *x = (volatile u8 *)(r + 0x100A); if (*x & 0x40) *x &= 0xBF;
        u64 g = *(u64 *)(r + 0x10B8), w = *(u64 *)(r + 0x10C0);
        if (g && *(u8 *)(g + 0xE3B)) { *(volatile u8 *)(g + 0xE3B) = 0; *(volatile u32 *)(g + 0xE4C) = 0; }                 /* set gait */
        if (w && *(u64 *)(w + 0x708)) CALL(void, 0x40F8090u, u64, u64, float)(w, 0, 0.0f);                                 /* walks with somebody */
    }
}
/* the marks he/she has in normal play */
static void marks_normal(u64 ped) {
    u64 f = CALL(u64, 0x4EF6280u, u32)(*(u32 *)(ped + 0x9C)); if (!f) return;
    for (u32 i = 0; i < 35; i++) base_mark[i] = *(u32 *)(f + 0x10 + i * 4) | *(u32 *)(f + 0x9C + i * 4); have_base = 1;
}
static u64 tasks_of(u32 id); static u32 in_gun_aim(u64 t); static void nleft_reset(void); static void people(const REF *me, u64 ped, u32 now); static void map_on(int on); static volatile u32 g_armed; static volatile u32 g_aim; static void scene_now(int real, u32 now); static void mute_tick(const REF *me, u64 ped, int real); static void orders_tick(const REF *me, u64 ped);
static void buttons_on(u32 now);
static void tick(const REF *me) {
    static u32 last; u32 now = (u32)GetTickCount64();
    u64 ped = *(volatile u64 *)(g_base + PED_RVA);
    if (!ped || !me->a) return;
    if (tr_on && (tr_tid == tid() || (int)(now - tr_t) > 500)) tr_on = 0;
    if (was_cut && k_cam) camera(1);
    /* the scene's own lock on him (a list of the scripts that asked for it), taken off the way the script does it */
    if (!was_cut || !k_free) free_at = 0; else if (!free_at) free_at = now | 1;
    else if ((int)(now - free_at) > 1000) { u64 p = CALL(u64, F_PLAYER, u64)(ped); for (u32 i = 0; p && i < 16 && *(u32 *)(p + 0x5F40); i++) { u32 had = *(u32 *)(p + 0x5F40); CALL(void, 0x178E840u, u64, u32)(p, *(u32 *)(p + 0x5F44)); if (*(u32 *)(p + 0x5F40) >= had) break; } }
    { static u32 was_free, calm, nmarks; u32 mv = freed() || (o_speed && g_hold); if (mv && !was_free) marks_free(ped, 1); if (!mv && was_free) marks_free(ped, 0); was_free = mv;
      if (was_cut || g_hold || g_real) calm = 0; else if (!calm) calm = now | 1; else if (nmarks < 4 && (int)(now - calm) > 8000) { nmarks++; calm = now + 30000; marks_normal(ped); } }
    if (freed() || (o_speed && g_hold)) unlimit(ped);
    if (was_cut && k_free) {
        u32 *why = off_why(ped); if (why && *why) *why = 0;
        for (u32 i = 0; i < NB; i++) if (btn[i] && !(*btn[i] & 2)) *btn[i] |= 2;
        { static u32 was; u32 b = (CALL(u64, 0xB1AFB0u, u32, u32)(0, WHEEL[0]) & 255) || (CALL(u64, 0xB1AFB0u, u32, u32)(0, 0xB238FE0Bu) & 255); u64 e = CALL(u64, 0x50E1520u, u32)(*(u32 *)(ped + 0x9C));
          static u32 full; if (b && !was) { full = e && in_hand0(e); put_away_at = full ? now | 1 : 0; } if (b && full) put_wish = now | 1; was = b; }
        act_free(); choice(ped, 1); buttons_on(now); no_skip(1);
    }
    if (g_cavefree) *g_cavefree = was_cut && k_free;
    if (g_cavehud) *g_cavehud = was_cut && k_cam;
    if (was_cut && k_free) { u64 fl = CALL(u64, F_FLAGS, u32)(*(u32 *)(ped + 0x9C)); if (fl) *(volatile u8 *)(fl + 0x2B) &= 0xF7; }   /* 'he is in a cutscene' */
    if (was_cut && k_free) { u8 *h = may_hold(ped); if (h && !(*h & 0x20)) *(volatile u8 *)h |= 0x20; }
    if (was_cut && k_cam) view(1);
    if (now - last < 15) return;
    last = now;
    static int real_was; int real = (CALL(u32, F_CUTSCENE, void)() & 255) != 0; scene_now(real, now); people(me, ped, now); mute_tick(me, ped, real); wheel_tell(); orders_tick(me, ped); map_on(was_cut && k_cam); bars(was_cut && k_cam, real); { u64 e = CALL(u64, 0x50E1520u, u32)(*(u32 *)(ped + 0x9C)); g_armed = e && in_hand0(e) != 0; }
    { u64 t = tasks_of(*(u32 *)(ped + 0x9C)); u32 a = t && g_armed && in_gun_aim(t); static u32 was, since; if (a && !was) since = now; was = a; g_aim = a && now - since > 300; }
    if (real != real_was && forced) { if (real) { frees = 0; free_at = 0; } else if (!auto_on) forced = 0; }
    real_was = real;
    /* on by itself: in the scenes the game counts as cutscenes (not the one right after loading, before there was any walking), and while a mission holds him/her */
    { static u32 sig_at, look_at; if ((sig_noctl && (int)(now - sig_noctl) < 1500) || (sig_nowpn && (int)(now - sig_nowpn) < 500 && spd_lim < 200)) sig_at = now | 1;
      int sig = sig_at && (int)(now - sig_at) < 3000;
      if (!played && !real && !was_cut && now - look_at > 250) { look_at = now; float x = CALL(float, 0xA33560u, u32, u32)(0, BTN[0]), y = CALL(float, 0xA33560u, u32, u32)(0, BTN[1]);
          if (x > 0.3f || x < -0.3f || y > 0.3f || y < -0.3f) { u64 r[16]; native(0x4BCC2D0u, me, r); if (*(float *)r > 0.5f) { played = 1; } } }
      g_hold = (u32)(sig && !real); sig_now = (u32)sig;
      /* between two parts of a cutscene it is over for a moment: stay free */
      static u32 end_at; if (real) end_at = 0; else if (!end_at) end_at = now | 1;
      if (auto_on && !real && !sig && (int)(now - end_at) < 700) sig = 1;
      if (auto_on && !real && sig) forced = 1;
      if (auto_on && ((!sig && !real) || !sc_on)) { auto_on = 0; k_free = k_cam = 0; forced = 0; }
      else if (sc_on && !auto_on && !k_free && played && (sig || real)) { auto_on = 1; if (!real) forced = 1; k_free = k_cam = 1; } }
    int cut = real || forced;
    if (cut && !was_cut) { started = now; nleft_reset(); frees = 0; picks = 0; if (!forced && !auto_on) k_free = k_cam = 0; buttons(); }
    if (!cut && was_cut) { k_free = k_cam = 0; auto_on = 0; }
    was_cut = (u32)cut;
    if (!cut || !k_free) { if (skip_off) no_skip(0); choice(ped, 0); }
    { static u32 look; if (!cut && !real && !sig_now && played && now - look > 1000) { look = now; act_look(); } }
    if (!cut) { view(0); if (g_cavehud) *g_cavehud = 0; if (left_out) camera(0); k_free = k_cam = 0; if (g_cavefree) *g_cavefree = 0; }
    if (cut) {
        if (!k_cam && left_out) camera(0);
        if (!k_cam) view(0);
        if (!k_free) frees = 0;
        else if (frees < 6 && (!frees || now - last_free > 400)) {
            REF k = *me; u64 c = CALL(u64, F_COMP, u32)(*(u32 *)(ped + 0x9C)), t = c ? *(u64 *)(c + 0x650) : 0;
            int held = CALL(int, F_INSCENE, REF *)(&k) != -1 || (t && (CALL(u64, F_TASK, u64, u32)(t, 0xE9) || CALL(u64, F_TASK, u64, u32)(t, 1)));
            if (!frees || held) {
                u64 r[16]; 
                native(N_CLEAR, me, r); frees++; last_free = now;
            } else frees = 99;                               /* he is out: leave him alone from now on */
        }
    }
}
/* the game's own 'which one is the player character' for scripts; asked many times a frame */
static u64 my_ped_id(REF *out) {
    u64 r = CALL(u64, 0x5172940u, REF *)(out);
    if (!__sync_lock_test_and_set(&g_busy, 1)) { REF k = *out; tick(&k); __sync_lock_release(&g_busy); }
    return r;
}
/* DISABLE_CONTROL_ACTION */
static void my_disable(u32 pad, u32 action, u32 x) {
    if (freed()) return;
    CALL(void, 0x4BED290u, u32, u32, u32)(pad, action, x);
}
/* ANIMSCENE::_IS_CUTSCENE_PLAYING, for the scripts (and for this mod): always the truth */
static u64 *real_scene(u64 *out) { return CALL(u64 *, 0x50A0u, u64 *, u32, u32)(out, *(volatile u32 *)(g_base + SCENE_ID), 0); }
/* A gun picked at the wheel: the checks between the wheel and the hand. It all runs inside the script's one call, on its thread. From the second
   pick on, while free, three of them and the 'can not use weapons' mark are overruled. */
#define STEP(name, rva, want) static u64 name(u64 a, u64 b, u64 c, u64 d) { u64 r = CALL(u64, rva, u64, u64, u64, u64)(a, b, c, d); return tracing() && tr_force && (r & 255) != want ? want : r; }
STEP(s1, 0x4FA9440u, 1) STEP(s2, 0xCB7410u, 0) STEP(s3, 0x1F89460u, 1)
static u8 no_marks[64];
static u64 s16(u64 a) { u64 r = CALL(u64, 0x4E59150u, u64)(a); return r && tracing() && tr_force && (*(u8 *)(r + 0x10) & 2) ? (u64)no_marks : r; }
/* 0x1137480 'put everything away' (slots, list, options): also forgets which weapon is chosen, so there is no aiming. Run every frame by the
   mission. Not done for the gun picked at the wheel while free. slots + 8 = the person. */
static u32 no_putaway(u64 slots, u64 b, u64 c, u64 back) {
    u64 ped = player(); (void)b; (void)c;
    if (put_away_at && (int)((u32)GetTickCount64() - put_away_at) < 1500) return 0;
    if (!freed() || !ped || (*(u64 *)(slots + 8) & ~15ull) != (ped & ~15ull)) return 0;
    u64 e = CALL(u64, 0x50E1520u, u32)(*(u32 *)(ped + 0x9C));
    if (!e || tracing() || !keep || in_hand0(e) != keep) return 0;
    return 1;
}
/* ---- people in scenes can be hurt: only hits by the player character. free or not, except in a real cutscene while not free (then he/she is part of it) */
static int killable(void) { return freed() || (o_kill && !g_real && (g_hold || (g_ghosts && (int)((u32)GetTickCount64() - g_ghosts) < 3000))); }
static int victim_ok(u64 v) { return v && v != player() && *(u8 *)(v + 0x30) == 3; }
/* fire and blasts do not name the player character: the source is a thing, nobody or the burning person. They count as his/hers for 30 s after an attack. */
static volatile u32 hurt_at; static int scene_one(u32 id), has_left(u32 id);
static int from_player(u64 hit, u64 v) {
    u64 p = player(), q = CALL(u64, 0x167EE90u, u32)(*(u32 *)(hit + 0x64)); if (!p) return 0; if (q == p) return 1;
    if (!hurt_at || (int)((u32)GetTickCount64() - hurt_at) > 30000 || (q && q != v && *(u8 *)(q + 0x30) == 3)) return 0; u32 id = *(u32 *)(v + 0x9C); return scene_one(id) || has_left(id);
}
static u32 immune(u32 id) { u64 p = player(); u32 r = CALL(u32, 0x4E59120u, u32)(id) & 255; if (killable() && p && id != *(u32 *)(p + 0x9C)) return 0; return r; }
static float feels(u64 t, u32 kind) { float r = CALL(float, 0xFB0030u, u64, u32)(t, kind); if (killable() && r < 0.001f && r > -0.001f) return 1.0f; return r; }
static u32 may_hurt(u64 hit, u64 victim, u64 c, u64 back) { (void)c; (void)back; if (!killable() || !victim_ok(victim) || !from_player(hit, victim)) return 0; return 1; }
static int fist_no(void);
static struct { volatile u64 ped; volatile u32 id, fist; volatile float dmg; } out_q[8]; static volatile u32 out_n;
static u64 hit_marks(u64 hit, u64 m, u64 v, u64 res, u64 e, u64 f, u64 g, u64 h, u64 i, u64 j, u64 k, u64 l) {
    u64 r = CALL(u64, 0x128F0B0u, u64, u64, u64, u64, u64, u64, u64, u64, u64, u64, u64, u64)(hit, m, v, res, e, f, g, h, i, j, k, l);
    if (!killable() || !victim_ok(v) || !from_player(hit, v)) return r;
    u32 id = *(u32 *)(v + 0x9C);
    if (*(u8 *)(res + 0xA) & 0x10) *(volatile u8 *)(res + 0xA) &= 0xEF;      /* 'no damage', twice */
    if (*(u32 *)m >> 30 & 1) *(volatile u32 *)m &= ~0x40000000u;
    u64 c = CALL(u64, 0x4DB7B80u, u32)(id), d = c ? *(u64 *)(c + 0x20) : 0; if (d && *(u32 *)(d + 0xB4) < 6) *(volatile u32 *)(d + 0xB4) = 6;      /* the worst injury he may get */
    u32 n = out_n; if (n < 8) { out_q[n].ped = v; out_q[n].id = id; out_q[n].fist = !fist_no(); out_q[n].dmg = *(float *)(hit + 0x70); __sync_synchronize(); out_n = n + 1; }
    return r;
}
/* ---- people in a cutscene are ghosts: their collision is switched off (entity + 0x31 bit 1), so shots and blows go through them. While free it is
   switched on again for everyone within 40 m who is not in a vehicle. Whoever the player character shoots at, hits or punches leaves the scene, the
   way the player character did, and can fall, run or fight. All on the script thread. */
#define N_CAMPOS 0x3CD2F10u
#define N_CAMROT 0x3CD3090u
#define F_COLL 0x20833E0u        /* (entity, on, keep physics, x) */
static struct { u32 id, tries, next; } left[32]; static u32 nleft; 
static u32 fight_at, made[32], nmade;
static int has_left(u32 id) { for (u32 k = 0; k < nleft; k++) if (left[k].id == id) return 1; return 0; }
static void dead_reset(void);
static void nleft_reset(void) { nleft = 0; out_n = 0; nmade = 0; dead_reset(); }
static float wrap(float a) { while (a > 180.0f) a -= 360.0f; while (a < -180.0f) a += 360.0f; return a; }
static float sin_d(float a) { a = wrap(a); if (a > 90.0f) a = 180.0f - a; if (a < -90.0f) a = -180.0f - a; float x = a * 0.01745329f, q = x * x; return x * (1.0f - q * (1.0f / 6 - q * (1.0f / 120 - q / 5040))); }
static float cos_d(float a) { return sin_d(a + 90.0f); }
static void place(const float *f, float *o) { const short *w = (const short *)f; o[0] = f[0] + 32.0f * (float)w[6]; o[1] = f[1] + 32.0f * (float)w[7]; o[2] = f[2]; }
static u32 in_gun_aim(u64 t) { return CALL(u64, F_TASK, u64, u32)(t, 0x152) || CALL(u64, F_TASK, u64, u32)(t, 0x154) || CALL(u64, F_TASK, u64, u32)(t, 0x150); }
static void nat_call(u32 rva, const u64 *a, u32 n, u64 *ret);
static u64 tasks_of(u32 id) { u64 c = CALL(u64, F_COMP, u32)(id); return c ? *(u64 *)(c + 0x650) : 0; }
static int in_scene(u32 id) { u64 fl = CALL(u64, F_FLAGS, u32)(id), t = tasks_of(id); return (fl && (*(u8 *)(fl + 0x2B) & 8)) || (t && (CALL(u64, F_TASK, u64, u32)(t, 0xE9) || CALL(u64, F_TASK, u64, u32)(t, 1))); }
static void let_go(u64 v);
static void wake(u64 v) {
    if (!victim_ok(v)) return;
    u32 id = *(u32 *)(v + 0x9C), k = 0; while (k < nleft && left[k].id != id) k++; if (k < nleft) return; if (nleft >= 32) { for (k = 0; k < 31; k++) left[k] = left[k + 1]; nleft = 31; }
    left[nleft].id = id; left[nleft].tries = 0; left[nleft].next = 0; nleft++;
    
    if (o_talk) let_go(v);
}
static u64 pad_down(u32 name) { return CALL(u64, 0xB1AFB0u, u32, u32)(0, name) & 255; }
/* in a scene for sure: the game's own mark, or the task of a scene. Task 1 (an animation by a script) only counts while a mission holds the player
   character or while free: in normal play people in clubs and shops have it too. */
static int scene_one(u32 id) {
    if (freed() || g_hold) return in_scene(id); u64 fl = CALL(u64, F_FLAGS, u32)(id), t = tasks_of(id);
    return (fl && (*(u8 *)(fl + 0x2B) & 8)) || (t && CALL(u64, F_TASK, u64, u32)(t, 0xE9));
}
/* ---- taunt, provoke, rob: the game leaves people in scenes out of all that (72 places ask for the mark 'in a cutscene'), and missions forbid it for some.
   Hold the aim button at somebody for 0.3 s: he leaves the scene and the three orders of the mission about him are taken back and not taken again. */
#define N_NOTALK 0x4506440u      /* (player, whom, on) 'the player can not interact with him' */
#define N_NOAIM 0x45064C0u       /* (player, whom, on) 'the player can not target him' */
#define N_DEAF 0x4BD5CB0u        /* (whom, on) 'he ignores what happens around him' */
#define N_PROOFS 0x3C14AC0u      /* (whom, bits, x) bullets, fire, blasts ... do nothing; 0x3C0A600 (whom) asks */
#define N_IMMORTAL 0x3C14370u    /* (whom, on) */
#define N_FIRES 0x3C0BC20u       /* (place, radius) -> how many */
#define N_THROWN 0x3E8C350u      /* (corner, corner, only mine) -> something thrown or shot is in the air */
#define N_NOCHAT 0x44FE320u      /* (whom, which) greet, taunt, rob ... switched off one by one */
#define N_PREVENT 0x3C0FDC0u     /* (whom, on) */
#define N_NOROB 0x4BDB560u       /* (whom, on) robbing leaves him out */
#define N_NOLOCK 0x3C13880u      /* (whom, on) */
#define N_NOGREET 0x4BDB1A0u     /* (whom, player, on) */
#define F_MARKS 0x4EF6280u       /* (id) -> his marks: +0x10 set for good, the same again + 0x8C for this frame */
/* the marks the game's own checks for 'may he be taunted, provoked, hit' refuse on (0x369EF90, 0x13EAD70, 0x12F5B50, 0x36C70B0, 0x36C72C0), and the
   list of actions a script has switched off for him (+0x620, +0x624). */
static void clean(u32 id) {
    static const struct { u8 at, bits; } B[] = { { 0x2F, 0x80 }, { 0x31, 0x10 }, { 0x3A, 8 }, { 0x4F, 0x30 }, { 0x76, 0x40 } }; u64 m = CALL(u64, F_MARKS, u32)(id), c = CALL(u64, 0x4EDA700u, u32)(id);
    if (m) for (u32 i = 0; i < 5; i++) for (u32 k = 0; k < 2; k++) { volatile u8 *p = (volatile u8 *)(m + B[i].at + k * 0x8C); if (*p & B[i].bits) *p &= (u8)~B[i].bits; }
    if (c && (*(u32 *)(c + 0x620) | *(u32 *)(c + 0x624))) { *(volatile u32 *)(c + 0x620) = 0; *(volatile u32 *)(c + 0x624) = 0; CALL(void, 0xA7C530u, u64, u32, u32)(c, 0x12, 0); }
    u64 fl = CALL(u64, F_FLAGS, u32)(id); if (fl && *(u8 *)(fl + 0x2B) & 8) *(volatile u8 *)(fl + 0x2B) &= 0xF7;
}
/* asked by those checks: the marks of somebody who can be talked to / of the player character */
static u64 marks_him(u32 id) { u64 m = CALL(u64, F_MARKS, u32)(id), p = player(); if (m && o_talk && p && id != *(u32 *)(p + 0x9C) && (freed() || !g_real) && (has_left(id) || scene_one(id))) for (u32 k = 0; k < 2; k++) { volatile u8 *q = (volatile u8 *)(m + k * 0x8C); q[0x2F] &= 0x7F; q[0x31] &= 0xEF; q[0x4F] &= 0xCF; q[0x76] &= 0xBF; } return m; }
static u64 marks_me(u32 id) { u64 m = CALL(u64, F_MARKS, u32)(id), p = player(); if (m && o_talk && p && id == *(u32 *)(p + 0x9C) && (freed() || g_hold)) for (u32 k = 0; k < 2; k++) { volatile u8 *q = (volatile u8 *)(m + k * 0x8C); q[0x76] &= 0xDF; q[0x59] &= 0xFC; q[0x5F] &= 0xFB; q[0x67] &= 0x7F; } return m; }
/* ---- blasts: 0x2518FE0(what: type, + 0x10 place, + 0x28 who) starts one. People in a scene are not in the physics then, so a blast passes them. Everybody near
   it leaves the scene at once; if he has lost no health 0.4 s later he gets the damage of that blast by the script command. */
#define BLAST 0x2518FE0u
static struct { volatile u32 at; u32 type; float p[3], rad, dmg, edge; } bl[8]; static volatile u32 nbl; static u32 bl_done;
static struct { u32 id, at; float hp, dmg; } hurt[16];
static float health(u32 id) { u64 c = CALL(u64, 0x4DB7B80u, u32)(id), d = c ? *(u64 *)(c + 0x20) : 0, h = d ? *(u64 *)(d + 0x68) : 0; return h ? *(float *)(h + 0x40) : 0.0f; }
/* on his feet: the game's list of injuries (3 and up = down or dead). The health itself is not kept for somebody who was never hurt: 0 then */
static int alive(u32 id) { u64 t = *(u64 *)(g_base + 0x7C331D8u); u32 k = id & 0x1FFFF; return t && k != 0x1FFFF ? *(u8 *)(t + k) < 3 : health(id) > 0.0f; }
static u32 blast(u64 rec, u64 b, u64 c, u64 back) {
    (void)b; (void)c; (void)back; u64 p = player(), who = *(u64 *)(rec + 0x28); if (!p || (who != p && !(hurt_at && (int)((u32)GetTickCount64() - hurt_at) < 30000))) return 0;
    static volatile long busy; while (__sync_lock_test_and_set(&busy, 1)) Sleep(0); u32 i = nbl & 7; u64 inf = CALL(u64, 0xC65040u, u32)(*(u32 *)rec); bl[i].type = *(u32 *)rec; for (u32 k = 0; k < 3; k++) bl[i].p[k] = *(float *)(rec + 0x10 + k * 4);
    bl[i].rad = inf ? *(float *)(inf + 4) : 0; bl[i].dmg = inf ? *(float *)(inf + 0xC) * *(float *)(inf + 0x24) : 0; bl[i].edge = inf ? *(float *)(inf + 0x10) : 0; bl[i].at = (u32)GetTickCount64() | 1; __sync_synchronize(); nbl = nbl + 1; __sync_lock_release(&busy);
    return 0;
}
/* 'this one is not hurt here' (a zone, or a protected one somebody aims at), asked for every victim of a blast */
static u64 blast_no(u64 a, u64 v, u64 c, u64 d) { u64 r = CALL(u64, 0xFB9530u, u64, u64, u64, u64)(a, v, c, d); if ((r & 255) && a && a == player() && victim_ok(v) && killable()) return r & ~255ull; return r; }
static REF free_to[32]; static u32 nfree_to;
static int is_free_to(u64 a, u64 b) { for (u32 i = 0; i < 32; i++) if (a && free_to[i].a == a && free_to[i].b == b) return 1; return 0; }
static struct { u32 id, at; } mort[32]; static u32 nmort;
/* what a mission gives somebody in a scene against damage is taken off, every 2 s while he can be hit */
static void mortal(u64 v, u32 now) {
    u32 id = *(u32 *)(v + 0x9C), k = 0; while (k < 32 && mort[k].id != id) k++; if (k == 32) { k = nmort++ & 31; mort[k].id = id; } else if ((int)(now - mort[k].at) < 2000) return; mort[k].at = now;
    __attribute__((aligned(16))) REF q; q.a = q.b = 0; CALL(void, 0x2A6520u, u64, REF *, u32)(v, &q, 2); if (!q.a) return; u64 x[16]; native(0x3C0A600u, &q, x);
    u64 a[4] = { q.a, q.b, 0, 0 }; if ((u32)x[0]) nat_call(N_PROOFS, a, 4, x); nat_call(N_IMMORTAL, a, 3, x);
}
static void mort_now(u32 id) { for (u32 k = 0; k < 32; k++) if (mort[k].id == id) mort[k].at = (u32)GetTickCount64() - 5000; }
static int danger(const float *at) {    /* something thrown in the air, or fire, within 30 m */
    __attribute__((aligned(16))) float a[4] = { at[0] - 30.0f, at[1] - 30.0f, at[2] - 10.0f, 0 }, b[4] = { at[0] + 30.0f, at[1] + 30.0f, at[2] + 20.0f, 0 }, c[4] = { at[0], at[1], at[2], 0 }; u64 x[16]; float rad = 30.0f;
    u64 q[5] = { ((u64 *)a)[0], ((u64 *)a)[1], ((u64 *)b)[0], ((u64 *)b)[1], 0 }; nat_call(N_THROWN, q, 5, x); if (x[0] & 255) return 1;
    u64 f[3] = { ((u64 *)c)[0], ((u64 *)c)[1], 0 }; f[2] = *(u32 *)&rad; nat_call(N_FIRES, f, 3, x); return (int)x[0] > 0;
}
static void let_go(u64 v) {
    u32 id = *(u32 *)(v + 0x9C); __attribute__((aligned(16))) REF q; q.a = q.b = 0; CALL(void, 0x2A6520u, u64, REF *, u32)(v, &q, 2); if (!q.a) return;
    u64 x[16], t[4] = { 0, q.a, q.b, 0 };
    free_to[nfree_to++ & 31] = q; nat_call(N_NOTALK, t, 4, x); nat_call(N_NOAIM, t, 4, x); u64 d[3] = { q.a, q.b, 0 }; nat_call(N_DEAF, d, 3, x);
    nat_call(N_NOCHAT, d, 3, x); nat_call(N_PREVENT, d, 3, x); nat_call(N_NOROB, d, 3, x); nat_call(N_NOLOCK, d, 3, x); { u64 g[4] = { q.a, q.b, 0, 0 }; nat_call(N_NOGREET, g, 4, x); } nat_call(0x4BF8B40u, d, 3, x); /* STOP_PED_SPEAKING off */
    clean(id);
}
/* Every action of the game at somebody (taunt, provoke, rob, hit ...) has a button: + 0x2E8 its number, + 0x2EA its kind. A button that is switched off gives
   no prompt, and a cutscene switches off all of them. While the player aims at somebody who has left the scene, the buttons of the actions at him are on.
   Actions: a pool, + 0x58 whom, + 0x70 / + 0x78 / + 0x80 / + 0x84 what the game's checks say (1 = yes). */
static volatile u32 g_him, g_him_at; static u8 *volatile hbtn[40]; static volatile u32 nhbtn;
static u8 *act_button(u64 a) { u32 n = *(u16 *)(a + 0x2E8); u64 t = *(u64 *)(g_base + PADSYS + 0x48); return n && *(u8 *)(a + 0x2EA) && t && n < *(u32 *)(g_base + 0xAB77BD4u) ? (u8 *)(t + (u64)n * 0x160 + 0x158) : 0; }
static int act_pool(u64 *mem, u32 *size, u32 *cap, u32 *mask, const u32 **live) {
    u64 pool = *(u64 *)(g_base + 0xA9B3F48u); if (!pool || !*(u64 *)pool) return 0; *mem = *(u64 *)pool; *size = *(u32 *)(pool + 8); *cap = *(u32 *)(pool + 0xC); *mask = *(u32 *)(pool + 0x30); *live = *(const u32 **)(pool + 0x28);
    return *live && *cap <= 20000 && *size >= 0x2F0;
}
static void his_buttons(u32 id) {
    u64 mem; u32 size, cap, mask, n = 0; const u32 *live; if (!act_pool(&mem, &size, &cap, &mask, &live)) return;
    for (u32 i = 0; i < cap && n < 40; i++) { if ((live[i] & mask) != mask) continue; u64 a = mem + (u64)i * size; if (*(u32 *)(a + 0x58) != id) continue; u8 *b = act_button(a); if (!b) continue; u32 k = 0; while (k < n && hbtn[k] != b) k++; if (k == n) hbtn[n++] = b; }
    nhbtn = n;
}
static void buttons_on(u32 now) { if (!freed() || !g_him || (int)(now - g_him_at) > 2500) return; for (u32 i = 0; i < nhbtn && i < 40; i++) { u8 *b = hbtn[i]; if (b && !(*b & 2)) *(volatile u8 *)b |= 2; } }
/* 0x14EA20 (question, who, at whom): is he somebody to do something to. No = reason 0x56 for most actions. Yes for those who left the scene. */
static u64 reach(u64 q, u64 who, u64 at) {
    u64 r = CALL(u64, 0x14EA20u, u64, u64, u64)(q, who, at); if ((r & 255) || !o_talk || !at || !who || who != player() || *(u8 *)(at + 0x30) != 3 || !(freed() || (g_hold && !g_real)) || !has_left(*(u32 *)(at + 0x9C))) return r;
    return r | 1;
}
/* whom the game says the gun is aimed at */
static u64 gun_target(u64 ped) { u64 i = CALL(u64, F_INFO, u32)(*(u32 *)(ped + 0x9C)), t = i ? *(u64 *)(i + 0x10B0) : 0; if (!t) return 0; u64 v = *(u64 *)(t + 0x4E0); return v ? v : *(u64 *)(t + 0xF80); }
static volatile u32 g_fwho, g_fwhen;      /* the focus went to him (aim button without a gun) */
static int ref_of(u64 v, REF *q) { q->a = q->b = 0; CALL(void, 0x2A6520u, u64, REF *, u32)(v, q, 2); return q->a != 0; }
static int thrown_near(const float *p) { __attribute__((aligned(16))) float a[4] = { p[0] - 5.0f, p[1] - 5.0f, p[2] - 3.0f, 0 }, b[4] = { p[0] + 5.0f, p[1] + 5.0f, p[2] + 4.0f, 0 }; u64 x[16], q[5] = { ((u64 *)a)[0], ((u64 *)a)[1], ((u64 *)b)[0], ((u64 *)b)[1], 0 }; nat_call(N_THROWN, q, 5, x); return (x[0] & 255) != 0; }
static int thrown_all(const float *p) { __attribute__((aligned(16))) float a[4] = { p[0] - 60.0f, p[1] - 60.0f, p[2] - 20.0f, 0 }, b[4] = { p[0] + 60.0f, p[1] + 60.0f, p[2] + 30.0f, 0 }; u64 x[16], q[5] = { ((u64 *)a)[0], ((u64 *)a)[1], ((u64 *)b)[0], ((u64 *)b)[1], 0 }; nat_call(N_THROWN, q, 5, x); return (x[0] & 255) != 0; }
static int fire_near(const float *p) { __attribute__((aligned(16))) float c[4] = { p[0], p[1], p[2] - 0.6f, 0 }; float rad = 1.3f; u64 x[16], f[3] = { ((u64 *)c)[0], ((u64 *)c)[1], 0 }; f[2] = *(u32 *)&rad; nat_call(N_FIRES, f, 3, x); return (int)x[0] > 0; }
/* ---- voices. Taunt, provoke and rob are lines the player character says: the game picks the line and gets it ready before the button can be pressed (reason
   0x60 = not there, 0x61 = may not be said now: the button is grey), and the other one answers with a line too. In a cutscene, or while a mission holds
   the player character, nobody may speak. 0xF27660 (voice, question) is the one place that decides; it is only reached through a table. 0x4B..0x4F = yes. */
#define MAY_SPEAK 0xF27660u
#define VOICE_TAB 0x631D928u     /* the table of people's voices, + 0x18 */
static int yes_(u64 r) { return (u32)r - 0x4Bu <= 4u; }
/* somebody who still plays his part in the cutscene: for him the city stays quiet, as the game has it. Otherwise he starts some small talk and the scene cuts it off at once */
static volatile u32 part_of[16]; static int scene_one(u32 id);
static int in_part(u64 voice) {
    if (!g_real || !freed()) return 0; u64 h = *(u64 *)(voice + 0x40), v = h ? CALL(u64, 0x5213AD0u, u64)(h) : 0; if (!victim_ok(v)) return 0; u32 id = *(u32 *)(v + 0x9C); return !has_left(id) && scene_one(id);
}
static u64 speak(u64 voice, u64 q, u64 c, u64 d) {
    u32 t = tid(), k = t >> 2 & 15; int part = in_part(voice); if (part) part_of[k] = t;
    u64 r = CALL(u64, MAY_SPEAK, u64, u64, u64, u64)(voice, q, c, d); u32 why = (u32)r; if (part && part_of[k] == t) part_of[k] = 0;
    if (yes_(r) || !o_talk || !(freed() || (g_hold && !g_real))) return r;
    u64 h = *(u64 *)(voice + 0x40), v = h ? CALL(u64, 0x5213AD0u, u64)(h) : 0, p = player(); if (!v || !p || *(u8 *)(v + 0x30) != 3) return r;
    u32 id = *(u32 *)(v + 0x9C); int me = v == p; if (!me && !has_left(id)) return r;
    /* only what a cutscene, a conversation or a script forbids. Not: dead, no such line, said just now, busy with another line */
    static const u8 OK[] = { 0x0E, 0x0F, 0x20, 0x23, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2C, 0x2D, 0x2F, 0x30, 0x32, 0x35 }; int ok = 0; for (u32 i = 0; i < sizeof OK; i++) if (OK[i] == why) ok = 1;
    u64 out = r;
    if (me && why >= 0x15 && why <= 0x19 && g_him && (int)((u32)GetTickCount64() - g_him_at) < 2500) {     /* 'said not long ago': a taunt may be said again */
        u64 t = CALL(u64, 0x2A90500u, u64, u64)(voice, q); if (yes_(t)) { t = CALL(u64, 0x2A907E0u, u64, u64)(voice, q); for (u32 i = 0; i < sizeof OK; i++) if (OK[i] == (u32)t) t = 0x4C; } out = t;
    }
    if (ok) { out = 0x4C; if (why < 0x20) {     /* the later questions were not asked yet */
        u64 t = CALL(u64, 0x2A902E0u, u64, u64)(voice, q); if (!yes_(t)) out = t; else { t = CALL(u64, 0x2A903C0u, u64, u32)(q, *(u32 *)(g_base + 0xAA31A7Cu)); if (!yes_(t)) out = t; else { t = CALL(u64, 0x2A90500u, u64, u64)(voice, q); if (!yes_(t)) out = t; } } } }
    return out;
}
static u32 swing_check(u64 act, u64 q);
static int table(u32 tab, u32 was_fn, u64 to) {     /* 0 = the table is not as expected (yet) */
    u64 at = g_base + tab, was = 0; u32 old, tmp; if (!peek(at, (u8 *)&was, 8)) return 0; if (was == to) return 1; if (was != g_base + was_fn) return 0;
    if (!VirtualProtect((void *)at, 8, 4, &old)) return 0; *(volatile u64 *)at = to; VirtualProtect((void *)at, 8, old, &tmp); return 1;
}
static int voices(void) { int a = table(VOICE_TAB, MAY_SPEAK, (u64)speak), b = table(0x64B9AD0u, 0x36AF790u, (u64)swing_check); return a && b; }
/* ---- who died during the cutscene. Somebody shot without being aimed at never 'left' the scene, but his part in it is over as well. Only who was seen alive first: a scene can have a body in it */
static struct { u32 id, at; } dead[32]; static volatile u32 ndead, scene_dead; static u32 seen_up[32], nseen;
static void dead_reset(void) { ndead = 0; scene_dead = 0; nseen = 0; }
static u32 dead_since(u32 id) {      /* ms; the first time somebody asks about him it is 0 */
    u32 now = (u32)GetTickCount64(), n = ndead; for (u32 i = 0; i < n && i < 32; i++) if (dead[i].id == id) return now - dead[i].at;
    if (n < 32) { dead[n].id = id; dead[n].at = now; __sync_synchronize(); ndead = n + 1; return 0; } return 99999;
}
static void dead_look(u32 id) {
    u32 k = 0; while (k < nseen && seen_up[k] != id) k++; if (alive(id)) { if (k == nseen && nseen < 32) seen_up[nseen++] = id; return; }
    if (k < nseen) { scene_dead = 1; dead_since(id); }
}
static int scene_broken(void) { return nleft || scene_dead; }
static int main_one(u32 id) { return (CALL(u64, 0x4E238F0u, u32)(id) & 255) != 0; }
/* 0x283FFE0 (who, whom): can he be threatened with a gun (then robbed). No = reason 0x7C */
static u64 may_rob(u64 who, u64 him) {
    u64 r = CALL(u64, 0x283FFE0u, u64, u64)(who, him); if ((r & 255) || !o_talk || !him || !who || who != player() || *(u8 *)(him + 0x30) != 3 || !(freed() || (g_hold && !g_real))) return r;
    u32 id = *(u32 *)(him + 0x9C); if (!has_left(id)) return r; int boss = main_one(id), ok = !boss && g_armed && alive(id);
    return ok ? r | 1 : r;
}
/* 0x36C1AE0 (.., who, action, ..): the player has pressed it */
#define V_SWING 0x64B9910u
#define V_TAUNT 0x6496760u
static volatile u32 g_told, g_told_at;      /* whom the last taunt was for */
#define V_GRAB 0x64BB850u
static struct { volatile u32 vt, id, at; } pr[8]; static volatile u32 npr; static u32 pr_done;
static u64 pressed(u64 a, u64 who, u64 act, u64 d) {
    if (act && who && who == player() && (freed() || g_hold) && (*(u64 *)act - g_base) != 0x649E400u) { u32 i = npr & 7, t = (u32)(*(u64 *)act - g_base), to = *(u32 *)(act + (t == V_SWING || t == V_GRAB ? 0x9E0 : 0x58)); if ((to & 0x1FFFF) == 0x1FFFF || to == *(u32 *)(who + 0x9C)) goto go; pr[i].vt = t; pr[i].id = to; if (t == V_TAUNT) { g_told = to; g_told_at = (u32)GetTickCount64() | 1; } pr[i].at = (u32)GetTickCount64() | 1; __sync_synchronize(); npr = npr + 1; }
go: return CALL(u64, 0x36C1AE0u, u64, u64, u64, u64)(a, who, act, d);
}
/* Afterwards: does he do anything about it? If not (a script has him by the hand), he gets the task for it: face the player, the second time fight,
   at gunpoint hands up (the task robbing waits for, 0x16E). */
#define V_SHOUT 0x64E7EF0u
#define V_THREAT 0x64A08D0u
static struct { u32 id, at, n, hands; } rx[8]; static u32 nrx;
static u32 rx_of(u32 id) { u32 k = 0; while (k < 8 && rx[k].id != id) k++; if (k == 8) { k = nrx++ & 7; rx[k].id = id; rx[k].at = rx[k].n = rx[k].hands = 0; } return k; }
static u32 doing(u64 v, const REF *q, const REF *me) {   /* 1 fights him, 2 runs, 4 hands up */
    u64 x[16], a[6] = { q->a, q->b, me->a, me->b, 0, 0 }; u32 r = 0; (void)v; nat_call(0x3CD46A0u, a, 6, x); if (x[0] & 255) r |= 1; nat_call(0x4BD0AF0u, a, 6, x); if (x[0] & 255) r |= 1; native(0x4BD05E0u, q, x); if (x[0] & 255) r |= 2; native(0x4BD0D20u, q, x); if (x[0] & 255) r |= 4; return r;
}
/* ---- fists. Who was robbed or frightened only runs, and the game gives him a push instead of a punch then. Hit by the player character's fists he fights back:
   the task first; if he runs on, everything he does is taken from him and he gets it again. */
static u32 foe_id, foe_at;
/* whom the player character deals with, for the weapons part (ka.h): up to 20 s after the last look, 60 s after a fight began. Not with a gun in the hand. */
static void foe_tick(u32 now);
static int fist_no(void) { return g_armed != 0; }
static struct { u32 id, next, stage, zero, done; } bw[8]; static u32 nbw;
static u32 bw_of(u32 id) { u32 k = 0; while (k < 8 && bw[k].id != id) k++; if (k == 8) { k = nbw++ & 7; bw[k].id = id; bw[k].next = bw[k].stage = bw[k].zero = bw[k].done = 0; } return k; }
static void brawl_add(u32 id, u32 now) { u32 k = bw_of(id); if (!bw[k].next && (!bw[k].done || (int)(now - bw[k].done) > 2500)) { bw[k].next = (now + 300) | 1; bw[k].stage = 0; } }
static void punched(u64 v, float dmg, u32 now) {
    u32 id = *(u32 *)(v + 0x9C), k = bw_of(id); brawl_add(id, now); if (dmg >= 1.0f) { bw[k].zero = 0; return; }
    if (++bw[k].zero < 2) return; u32 h = 0; while (h < 15 && hurt[h].id && hurt[h].id != id) h++; if (hurt[h].id != id) { hurt[h].id = id; hurt[h].at = now; hurt[h].hp = health(id); hurt[h].dmg = 10.0f; }
}
static void brawl(u64 mem, u32 size, u32 cap, u32 mask, const u32 *live, const REF *me, u32 now) {
    for (u32 k = 0; k < 8; k++) {
        if (!bw[k].next || (int)(now - bw[k].next) < 0) continue; u32 id = bw[k].id, at = id & 0x1FFFF, st = bw[k].stage; bw[k].next = 0;
        if (!freed() || at >= cap || (live[at] & mask) != mask) continue; u64 v = mem + (u64)at * size; __attribute__((aligned(16))) REF q;
        if (*(u32 *)(v + 0x9C) != id || !victim_ok(v) || !alive(id) || !ref_of(v, &q)) continue; u32 d = doing(v, &q, me); u64 x[16];
        if ((d & 1) || st >= 3) { bw[k].done = now | 1; continue; }
        if (st) { u64 c[3] = { q.a, q.b, 0 }; nat_call(0x44BD5C0u, c, 3, x); }
        { static const u8 A[3][2] = { { 5, 1 }, { 46, 1 }, { 17, 0 } }; for (u32 i = 0; i < 3; i++) { u64 a[4] = { q.a, q.b, A[i][0], A[i][1] }; nat_call(0x3CD7A40u, a, 4, x); } }
        { u64 a[4] = { q.a, q.b, 0, 0 }; nat_call(0x4BD8D60u, a, 4, x); }      /* SET_PED_FLEE_ATTRIBUTES none */
        /* The order of a script loses against what he wants to do himself (run). The weapons part gives it the way the partner gets it; the script's way only when that part does not take it. */
        if (st && ka_fight == id) { u64 a[8] = { q.a, q.b, me->a, me->b, 0x08000000, 0, (u32)-1000, 0 }; ka_fight = 0; nat_call(0x44C4990u, a, 8, x); } else ka_fight = id;
        foe_id = id; foe_at = now;
        bw[k].stage = st + 1; bw[k].next = (now + 1000) | 1;
    }
}
/* 0x37B5720 (who, whom, how): may he hit him, 0 = yes. 0xEA1A70 (question: who, whom): is he one to swing at */
static u32 may_hit(u64 who, u64 him, u64 how) {
    u32 r = CALL(u32, 0x37B5720u, u64, u64, u64)(who, him, how); if (!r || !o_talk || !him || !who || who != player() || !victim_ok(him) || !freed() || !has_left(*(u32 *)(him + 0x9C))) return r;
    int ok = r == 5 || r == 7 || r == 0x18 || r == 0x29 || r == 0x2A;
    return ok ? 0 : r;
}
static u32 may_pick(u64 q) {
    u32 r = CALL(u32, 0xEA1A70u, u64)(q); if ((r & 255) || !o_talk || g_armed || !freed()) return r; u64 who = *(u64 *)q, him = *(u64 *)(q + 8); if (!who || who != player() || !victim_ok(him) || !has_left(*(u32 *)(him + 0x9C)) || !alive(*(u32 *)(him + 0x9C))) return r;
    float a[3], b[3]; place((const float *)(who + 0x70), a); place((const float *)(him + 0x70), b); float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2]; if (!(x * x + y * y + z * z < 5.0f)) return r;
    return r | 1;
}
/* ---- after a taunt the button is off until he has answered (reason 0x67), and then for a while (0x6D, 0x6E ...: times kept with him, 0x82C90 (he, which, who)).
   Somebody from a scene often does not answer. 2.5 s after the taunt it may be pressed again. */
static int again(u32 id) { return o_talk && freed() && has_left(id) && (g_told != id || (int)((u32)GetTickCount64() - g_told_at) > 2500); }
static u32 when_(u64 him, u32 which, u64 who) { u32 r = CALL(u32, 0x82C90u, u64, u32, u64)(him, which, who); return r && him && who && who == player() && victim_ok(him) && again(*(u32 *)(him + 0x9C)) ? 0 : r; }
static u32 open_(u64 part, u64 who) {
    u32 r = CALL(u32, 0x12F5EC0u, u64, u64)(part, who), id = g_him; if ((r & 255) || !id || !who || who != player() || !again(id)) return r;
    u64 c = CALL(u64, 0x4F01400u, u32)(id); return c && c + 0x10 == part ? r | 1 : r;
}
/* ---- the swing. The game looks for the one to hit among people who can be fought with; who comes from a scene is often not among them and the blow goes past him.
   The melee button's check (a table entry, V_SWING + 0x1C0) works out the move for a target: with no gun in the hand the nearest one from the scene within
   2.1 m is that target. If there is no move for him from here, the check is made again without. */
#define SWING_CHECK 0x36AF790u
static volatile u32 g_near, g_near_at; static volatile int aimed, aimed_used; static u64 put_what; static u32 put_id; static u8 put_was;
/* the target written into the action is taken out again before every check: he may have moved on */
static void put_back(u64 what) { if (put_what == what && *(u32 *)(what + 0x60) == put_id) { *(u32 *)(what + 0x60) = 0x1FFFF; *(u8 *)(what + 0xB0) = put_was; } if (put_what == what) put_what = 0; }
static u64 swing_ctx(u64 ctx, u64 who, u64 what, u64 flags) {
    if (aimed && who && who == player() && (*(u32 *)(what + 0x60) & 0x1FFFF) == 0x1FFFF) { u64 v = CALL(u64, 0x4F200A0u, u32)(g_near); if (victim_ok(v)) { put_was = *(u8 *)(what + 0xB0); CALL(void, 0xA51600u, u64, u64)(what, v); put_what = what; put_id = *(u32 *)(what + 0x60); aimed_used = 1; } }
    return CALL(u64, 0x1BBEC10u, u64, u64, u64, u64)(ctx, who, what, flags);
}
static u32 swing_check(u64 act, u64 q) {
    u64 p = player(); put_back(act + 0x980); aimed_used = 0; aimed = p && *(u64 *)q == p && o_kill && freed() && !g_armed && g_near && (int)((u32)GetTickCount64() - g_near_at) < 250;
    u32 r = CALL(u32, SWING_CHECK, u64, u64)(act, q); int used = aimed_used; aimed = 0;
    if (used && r != 1) { put_back(act + 0x980); r = CALL(u32, SWING_CHECK, u64, u64)(act, q); }
    return r;
}
static void foe_tick(u32 now) {
    static u32 look; if (g_him && !g_armed && (int)(now - g_him_at) < 300) { if (foe_id != g_him || (int)(now - foe_at) > 60000) { foe_id = g_him; foe_at = now - 60001; } look = now; }
    u64 v = 0; if (foe_id && freed() && has_left(foe_id) && !g_armed && ((int)(now - look) < 20000 || (int)(now - foe_at) < 60000)) { v = CALL(u64, 0x4F200A0u, u32)(foe_id); if (!victim_ok(v) || !alive(foe_id)) v = 0; }
    ka_foe_at = (u32)GetTickCount64(); ka_foe = v;
}
static void hands_up(u64 v, const REF *q, const REF *me, u32 now) {
    u32 id = *(u32 *)(v + 0x9C), k = rx_of(id); if (main_one(id) || (rx[k].hands && (int)(now - rx[k].hands) < 15000)) return; rx[k].hands = now | 1;
    u64 x[16], a[10] = { q->a, q->b, me->a, me->b, 0, 0, 0, 0, 0, 0 }; nat_call(0x44C6CE0u, a, 10, x); 
}
static void answers(u64 mem, u32 size, u32 cap, u32 mask, const u32 *live, const REF *me, u32 now) {
    u32 end = npr; if (end - pr_done > 8) pr_done = end - 8;
    while (pr_done != end) {
        u32 i = pr_done & 7, id = pr[i].id, vt = pr[i].vt; int taunt = vt == V_TAUNT || vt == V_SHOUT; if ((int)(now - pr[i].at) < (taunt ? 1800 : 1000)) return; pr_done++;
        u32 at = id & 0x1FFFF; if (at >= cap || (live[at] & mask) != mask) continue; u64 v = mem + (u64)at * size; if (*(u32 *)(v + 0x9C) != id || *(u8 *)(v + 0x30) != 3) continue;
        __attribute__((aligned(16))) REF q; if (!ref_of(v, &q)) continue; u32 d = doing(v, &q, me); int up = alive(id);
        if (!up || !freed()) continue; if (!has_left(id)) wake(v); u64 x[16]; u32 k = rx_of(id);
        if (taunt) {
            if (rx[k].at && (int)(now - rx[k].at) > 60000) rx[k].n = 0; rx[k].at = now | 1; rx[k].n++; if ((d & 1) || (d && rx[k].n < 2)) continue;
            if (rx[k].n < 2) { u64 a[7] = { q.a, q.b, me->a, me->b, 3000, 0, 0 }; nat_call(0x44C87F0u, a, 7, x); }
            else { rx[k].n = 0; brawl_add(id, now); }
        } else if (vt == V_THREAT && !d && g_armed) hands_up(v, &q, me, now);
    }
}
static u32 aim_id, aim_since;
/* a gun held at somebody close who has left the scene, for 1.5 s: hands up, unless he fights or runs */
static void at_gunpoint(u64 v, const REF *me, float d2, u32 now) {
    u32 id = *(u32 *)(v + 0x9C); static u32 last; if (aim_id != id || (int)(now - last) > 600) { aim_id = id; aim_since = now; } last = now; if ((int)(now - aim_since) < 1500 || !(d2 < 64.0f) || !freed()) return;
    aim_since = now; __attribute__((aligned(16))) REF q; if (!alive(id) || !ref_of(v, &q) || doing(v, &q, me)) return; hands_up(v, &q, me, now);
}
static struct { u32 id, since, did; } burn[16]; static u32 nburn;
/* he stands in fire: out of the scene; half a second later he burns if the game has not seen to it */
static void fire_on(u64 v, u32 id, u32 now) {
    u32 k = 0; while (k < 16 && burn[k].id != id) k++; if (k == 16 || (int)(now - burn[k].since) > 20000) { if (k == 16) k = nburn++ & 15; burn[k].id = id; burn[k].since = now; burn[k].did = 0; }
    if (burn[k].did || (int)(now - burn[k].since) < 500) return; burn[k].did = 1;
    __attribute__((aligned(16))) REF q; u64 x[16]; if (!ref_of(v, &q)) return; native(0x3C0E2C0u, &q, x); int on = (x[0] & 255) != 0; float one = 1.0f; u64 a[5] = { q.a, q.b, 0, 0, 0 }; a[2] = *(u32 *)&one;
    if (!on) nat_call(0x3C16D70u, a, 5, x); 
}
/* what the game has worked out for its actions at him: which one (its code), why not (1 = can be done) */
/* he/she is fighting with the fists now; somebody who bleeds is 'hit by the player character' every half second too */
static int in_melee(u64 ped) { u64 t = tasks_of(*(u32 *)(ped + 0x9C)); return t && (CALL(u64, F_TASK, u64, u32)(t, 0x89) || CALL(u64, F_TASK, u64, u32)(t, 0x8B)); }
/* ---- the sound of a cutscene while the player character is free: it goes on without him/her, so it is silent.
   1. The loaded sound of a scene: 23 places of 0x100 bytes at SND; [place] = the sound, +0x84 = 2 loads, 3 ready, 4 plays, +0x88 = its volume in dB. The game silences one
      of them in 0x13B35C0 (slow motion): volume -100 on the sound. The same is done here every frame, and the scene's own volume comes back afterwards.
   2. Lines of the people in the scene (0x1423720, r8 bit 0 = say it now). 3. Single sounds of the scene (0x4C257D0). Both are left out.
   Only for the cutscene itself: people in the street, in clubs and so on are in scenes too, with sounds in the same places. Every function gets (clip, scene);
   the cutscene has a mark at + 0x45C and its number + 0x60 is the one at SCENE_ID. */
#define SND 0xAB44500u
#define SND_N 23
static volatile u32 g_mute;
static volatile u32 place_key[SND_N]; static volatile u8 place_cut[SND_N], place_low[SND_N]; static float place_own[SND_N];    /* whose sound is at that place (+0x70 = the scene's key) */
static int one_cut(u64 sc) { u32 no = *(volatile u32 *)(g_base + SCENE_ID); return sc > 0x10000 && (*(u8 *)(sc + 0x45C) || (no && *(u32 *)(sc + 0x60) == no)); }
static int of_cutscene(u64 clip, u64 scene) {
    u64 o = *(u64 *)(clip + 0x48), root = o ? *(u64 *)(o + 0x30) : 0; int cut = one_cut(scene) || one_cut(root);
    return cut;
}
/* whose sound: a clip hangs on somebody or something (+ 0x50). 0 = nobody, 1 = the player character, otherwise the person's id */
static u32 clip_owner(u64 clip) {
    u64 q = 0, e = 0; CALL(u64, 0x5227D00u, u64, u64 *)(clip + 0x50, &q); if (q) CALL(u64, 0x119FB10u, u64, u64 *)(q, &e);
    return !e || *(u8 *)(e + 0x30) != 3 ? 0 : e == player() ? 1 : *(u32 *)(e + 0x9C);
}
/* mute_scene_audio = 1: who is still playing his part is heard, softer with the distance (full up to 6 m, gone at 25 m). Silent: the player character, whoever has
   left the scene (taunted, provoked, robbed) or is dead. What belongs to nobody (most of it: one sound for all) goes by the nearest one who still plays his part,
   and is silent once somebody has left. 2 = everything of the cutscene is silent. Answer in dB, -100 = silent */
static float from_at[3], near_d2 = 1e9f; static volatile u32 near_when;      /* the nearest one who still plays his part */
static u64 person_of(u32 id) {
    u64 pool = *(u64 *)(g_base + 0xABB6918u); u32 at = id & 0x1FFFF; if (!pool || !*(u64 *)pool || at >= *(u32 *)(pool + 0xC)) return 0;
    u64 v = *(u64 *)pool + (u64)at * *(u32 *)(pool + 8); return *(u32 *)(v + 0x9C) == id ? v : 0;
}
static float scene_db(u32 who) {
    u64 me = player(); float a[3], b[3]; if (o_mute > 1 || who == 1 || !me) return -100.0f; place((const float *)(me + 0x70), a);
    float d2; int close = !who && near_when;
    if (!who) { if (scene_broken()) return -100.0f; for (u32 i = 0; i < 3; i++) b[i] = from_at[i]; }
    else {
        if (has_left(who) || !alive(who)) return -100.0f;
        u64 v = person_of(who); if (!v) return -100.0f; place((const float *)(v + 0x70), b);
    }
    float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2], d = 6.0f; d2 = close ? ((int)((u32)GetTickCount64() - near_when) < 1500 ? near_d2 : 1e9f) : x * x + y * y + z * z; if (d2 <= 36.0f) return 0.0f; if (!(d2 < 625.0f)) return -100.0f;
    while (d * d < d2) d += 0.25f;
    return (6.0f - d) * 1.6f;
}
/* + 0x88 is the volume the game itself writes to the sound again and again (0x13B35C0), also between two of the mod's turns: so the change is made there */
static float place_is[SND_N]; static volatile u32 place_who[SND_N];
static void place_set(u32 i, float db) {
    volatile float *v = (volatile float *)(g_base + SND + i * 0x100u + 0x88); float f = *v; if (!place_low[i] || f != place_is[i]) { if (f < -99.0f) return; place_own[i] = f; }
    f = db <= -99.0f || place_own[i] + db < -99.0f ? -100.0f : place_own[i] + db; place_is[i] = f; place_low[i] = 1; *v = f;
}
/* 0x1F72810 (place, dB), called at 0x488D38A: a scene fades its sound in and out and writes that straight to the sound, every frame, past + 0x88. So what is taken off there is
   taken off here as well: otherwise the two take turns and a silent sound is heard in scraps. */
static void scene_fade(u64 at, float db) {
    u32 i = (u32)((at - g_base - SND) >> 8);
    if (g_mute && i < SND_N && place_low[i]) { db = place_is[i] <= -99.0f ? -100.0f : db + place_is[i] - place_own[i]; if (!(db > -100.0f)) db = -100.0f; }
    CALL(void, 0x1F72810u, u64, float)(at, db);
}
static void place_low_off(u32 i) { volatile float *v = (volatile float *)(g_base + SND + i * 0x100u + 0x88); if (place_low[i]) { place_low[i] = 0; if (*v == place_is[i]) *v = place_own[i]; } }
static void snd_volume(u64 snd, float db) {
    u32 no = *(u16 *)(snd + 0xD4), set = *(u8 *)(snd + 0x7E); u64 all = *(u64 *)(g_base + 0xAB73AA0u); if (!all || set > 14 || no == 0xFFFF) return;
    u64 at = *(u64 *)(all + (u64)set * 0x8AD0u + 0x8AC0u); if (!at) return;
    CALL(void, 0x4E63040u, u64, float)(at + (u64)no * *(u32 *)(g_base + 0xAB73A8Cu), db);
}
/* 0x12E6040 (place) puts the audio into a sound that was just made for a scene, seconds before its turn, and leaves it paused at full volume; turned down later, a scrap of it can still be
   heard. So once somebody of the scene has left or died, the cutscene's next sounds for all are silent from that moment on. (Not left without audio: the game starts them all the same and
   crashes at 0x1894F81.) cut_key: what the cutscene's sounds for all go by (+ 0x70), known from the ones that had their turn */
static volatile u32 cut_key;
static int place_quiet(u64 at) { return g_mute && cut_key && *(volatile u32 *)(at + 0x70) == cut_key && (scene_broken() || o_mute > 1); }
static u32 place_ready(u64 at) {
    u32 r = CALL(u32, 0x12E6040u, u64)(at); if (at < g_base + SND || at >= g_base + SND + SND_N * 0x100u || !place_quiet(at)) return r;
    u32 i = (u32)((at - g_base - SND) >> 8); volatile float *v = (volatile float *)(at + 0x88); u64 snd = CALL(u64, 0x4DA31B0u, u64)(at); if (!snd) return r;
    if (*(volatile u32 *)(at + 0x84) == 3) { if (*v < -99.0f) *v = 0.0f; place_low[i] = 0; place_set(i, -100.0f); }      /* ready: + 0x88 was just read back from the sound */
    snd_volume(snd, -100.0f); return r;
}
/* the start and the running of a loaded sound: remember whose it is */
static u32 scene_loaded(u64 clip, u64 scene, u64 c, u64 ret) {
    u32 at = *(u32 *)(clip + 0x9C); if (at >= SND_N) return 0;
    u32 key = *(volatile u32 *)(g_base + SND + at * 0x100u + 0x70); int cut = of_cutscene(clip, scene);
    if (!(place_cut[at] && place_key[at] == key)) place_cut[at] = (u8)cut;      /* once the cutscene's, always the cutscene's: another part of it may ask with its own scene */
    place_key[at] = key; if (g_mute && place_cut[at]) { place_who[at] = clip_owner(clip); if (!place_who[at]) cut_key = key; place_set(at, scene_db(place_who[at]));
        /* it was made ready at full volume: turned down now, not a frame after it starts */
        u64 pl = g_base + SND + at * 0x100u, snd = CALL(u64, 0x4DA31B0u, u64)(pl); if (snd && place_is[at] < place_own[at]) snd_volume(snd, place_is[at]); } return 0;
}
/* 0xB440C0 () 'a cutscene is playing': asked before anybody may say something (0x2A90842, 0x2A909C2); while it plays nobody in the whole city talks. Not while free. */
static u32 quiet_city(void) { u32 r = CALL(u32, 0xB440C0u, void)(); u32 t = tid(); return (r & 255) && o_talk && freed() && part_of[t >> 2 & 15] != t ? 0 : r; }
static void hush(u64 v, const REF *me) {      /* what the player character, or somebody who leaves the scene, is saying right now */
    __attribute__((aligned(16))) REF q; if (me) q = *me; else if (!ref_of(v, &q)) return;
    u64 a[3] = { q.a, q.b, 0 }, x[16]; nat_call(0x4BF9AF0u, a, 3, x);       /* STOP_CURRENT_PLAYING_SPEECH */
}
/* ---- the sound mix of a cutscene. A cutscene starts 'mixes' (kind 3 in part 6 of the sound data) that turn everybody else's voice down, so whatever is said
   while the player character is free plays but is silent. 0x14A55D0 (what, where the owner keeps it, ..) starts one, 0x14EA9B0 (mix, 0) ends it and clears the
   owner's pointer. Running ones: list at [MIX_POOL], + 0x370 what it is, + 0x380 the owner's pointer, + 0x3A4 name. MIX_OWN: the game's own 63 (radio, guns, slow motion): kept.
   While free in a cutscene the ones that came with it are ended and not started again until it is over or he/she is no longer free. */
#define MIX_POOL 0x9E58320u
#define MIX_OWN 0x9E25DC0u
#define MIX_LOCK 0x9E68A20u
static struct { u32 tag, born, ret; u8 live, done; u64 what; } mx[256]; static volatile u64 mix_no[32]; static volatile u32 mix_non;
static struct { volatile u64 what; u32 ret; } mix_new[32]; static volatile u32 mix_newn; static volatile u32 mix_want;
static int mix_refused(u64 what) { u32 n = mix_non; for (u32 i = 0; i < n && i < 32; i++) if (mix_no[i] == what) return 1; return 0; }
static u32 mix_start(u64 what, u64 owner, u64 c, u64 ret) {
    (void)owner; (void)c; if (!what) return 0; if (mix_want && mix_refused(what)) return 1;
    u32 i = __sync_fetch_and_add(&mix_newn, 1) & 31; mix_new[i].ret = (u32)(ret - g_base); mix_new[i].what = what; return 0;
}
/* started by something that belongs to a scene: its clips (0x4C25D10) and the players of 0x13DA3E0 */
static int mix_of_scene(u32 ret) { return ret == 0x4C2630Eu || ret == 0x13DA432u; }
static void mix_tick(int real, u32 now) {
    static u32 cut_at, scans; static int was_real; if (real && !was_real) cut_at = now; was_real = real;
    u32 want = real && freed(); if (!want && mix_want) { mix_want = 0; mix_non = 0; for (u32 i = 0; i < 256; i++) mx[i].done = 0; } mix_want = want;
    u64 pool = *(u64 *)(g_base + MIX_POOL); if (!pool || !*(u64 *)pool) return;
    CALL(void, 0x4B40u, u64)(g_base + MIX_LOCK);
    u64 mem = *(u64 *)pool; u32 size = *(u32 *)(pool + 8), cap = *(u32 *)(pool + 0xC), mask = *(u32 *)(pool + 0x30); const u32 *live = *(const u32 **)(pool + 0x28);
    for (u32 i = 0; live && i < cap && i < 256; i++) {
        if ((live[i] & mask) != mask) { mx[i].live = 0; continue; }
        u64 m = mem + (u64)i * size, what = *(u64 *)(m + 0x370); u32 tag = live[i] & 0x7FE0000u; if (!what) continue;
        if (!mx[i].live || mx[i].tag != tag || mx[i].what != what) {
            mx[i].live = 1; mx[i].done = 0; mx[i].tag = tag; mx[i].what = what; mx[i].born = scans ? now : now - 60000; mx[i].ret = 0;
            for (u32 k = 0; k < 32; k++) { u32 j = (mix_newn - 1 - k) & 31; if (mix_new[j].what == what) { mx[i].ret = mix_new[j].ret; break; } }
        }
        if (!want || mx[i].done) continue;
        if ((int)(mx[i].born - (cut_at - 1500)) < 0) continue;
        if (!mix_of_scene(mx[i].ret) && (int)(mx[i].born - (cut_at + 3000)) > 0) continue;
        int own = 0; for (u32 k = 0; k < 63; k++) if (*(u64 *)(g_base + MIX_OWN + k * 8) == m) own = 1; if (own) continue;
        mx[i].done = 1; if (mix_non < 32 && !mix_refused(what)) { mix_no[mix_non] = what; __sync_synchronize(); mix_non++; }
        CALL(void, 0x14EA9B0u, u64, u32)(m, 0);
    }
    scans = 1; CALL(void, 0x4D9DAB0u, u64)(g_base + MIX_LOCK);
}
/* ---- single spoken lines. Two kinds of voices play one (tables at 0x631F098 and 0x631F1B8, + 0x18: voice, .., the sound, about it: + 0x1A8 whose mouth). While free in the cutscene a line
   is left out (no sound = the game's own 'it did not work') when the one who says it has been dead for more than a moment (the last cry stays), or when it belongs to nobody and somebody
   of the scene has left or died. What is being said at that moment is turned down */
static struct { volatile u64 obj; u64 snd; u32 id; } ln[32]; static volatile u32 lnn;
static int line_over(u32 id) { return !id ? scene_broken() : !alive(id) && dead_since(id) > 1500; }
static u32 line_play(u32 fn, u64 obj, u64 par, u64 wave, u64 about, u64 e, u64 f) {
    u64 h = about ? *(u64 *)(about + 0x1A8) : 0, v = h ? CALL(u64, 0x5213AB0u, u64)(h) : 0; u32 id = v ? *(u32 *)(v + 0x9C) : 0; int care = g_mute && v != player() && (!v || *(u8 *)(v + 0x30) == 3), no = care && line_over(id);
    u32 r = CALL(u32, fn, u64, u64, u64, u64, u64, u64)(obj, par, no ? 0 : wave, about, e, f);
    if (care && !no && (r & 255)) { u32 k = __sync_fetch_and_add(&lnn, 1) & 31; ln[k].obj = 0; __sync_synchronize(); ln[k].snd = *(u64 *)(obj + 0x1C8); ln[k].id = id; __sync_synchronize(); ln[k].obj = obj; }
    return r;
}
static u32 line_play1(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f) { return line_play(0xF27D50u, a, b, c, d, e, f); }
static u32 line_play2(u64 a, u64 b, u64 c, u64 d, u64 e, u64 f) { return line_play(0xF29890u, a, b, c, d, e, f); }
static void lines_tick(void) {
    { static u32 ok; if (ok != 3) { if (!(ok & 1) && table(0x631F0B0u, 0xF27D50u, (u64)line_play1)) ok |= 1; if (!(ok & 2) && table(0x631F1D0u, 0xF29890u, (u64)line_play2)) ok |= 2; } }
    for (u32 k = 0; k < 32; k++) {
        u64 o = ln[k].obj; if (!o) continue; __attribute__((aligned(16))) u64 h[2] = { 0, 0 }; if (!g_mute || !peek(o + 0x1C8, (u8 *)h, 8) || h[0] != ln[k].snd) { ln[k].obj = 0; continue; }
        u64 snd = CALL(u64, 0x4DA31B0u, u64)((u64)h); if (!snd) { ln[k].obj = 0; continue; } if (line_over(ln[k].id)) snd_volume(snd, -100.0f);
    }
    { static u32 told; if (told > ndead) told = 0; if (g_mute && told < ndead && dead_since(dead[told].id) > 1500) { u64 v = person_of(dead[told].id); if (v && !alive(dead[told].id)) hush(v, 0); told++; } }
}
static void mute_tick(const REF *me, u64 ped, int real) {
    lines_tick();
    mix_tick(real, (u32)GetTickCount64());
    static u8 mine[SND_N]; static u32 was; u32 on = o_mute && real && freed();
    if (on && !g_mute) { place((const float *)(ped + 0x70), from_at); near_when = 0; }
    g_mute = on; if (!on) cut_key = 0;
    for (u32 i = 0; i < SND_N; i++) {
        u64 at = g_base + SND + i * 0x100u; u32 st = *(volatile u32 *)(at + 0x84); if (st < 2 || st > 16) { place_low_off(i); mine[i] = place_cut[i] = 0; continue; }
        int his = on && place_cut[i] && place_key[i] == *(volatile u32 *)(at + 0x70); if (!his && on && st == 3 && place_quiet(at)) { u64 snd = CALL(u64, 0x4DA31B0u, u64)(at); if (snd) { place_set(i, -100.0f); snd_volume(snd, -100.0f); mine[i] = 8; } continue; }
        if (!his && !mine[i]) continue;
        u64 snd = CALL(u64, 0x4DA31B0u, u64)(at); if (!snd) continue;
        if (his) { place_set(i, scene_db(place_who[i])); if (*(float *)(at + 0x88) < -99.0f) snd_volume(snd, -100.0f); mine[i] = 8; }
        else if (on && mine[i] > 4) mine[i]--;      /* not for a moment only */
        else { if (mine[i] > 4) mine[i] = 4; place_low_off(i); snd_volume(snd, *(float *)(at + 0x88)); mine[i]--; }
    }
    if (on && !was) hush(ped, me);
    { static u32 gone; if (!on || gone > nleft) gone = 0; for (; on && gone < nleft; gone++) { u64 v = person_of(left[gone].id); if (v) hush(v, 0); } }
    was = on;
}
/* 0x1D54DB0 starts a loaded sound (once). One that is to be silent for good is not started; the scene goes on by its own clock */
static u32 scene_start(u64 clip, u64 scene, u64 c, u64 ret) {
    scene_loaded(clip, scene, c, ret); u32 at = *(u32 *)(clip + 0x9C); if (!g_mute || at >= SND_N || !place_cut[at]) return 0;
    u32 who = place_who[at]; return o_mute > 1 || who == 1 || (who ? has_left(who) || !alive(who) : scene_broken());
}
static u32 scene_line(u64 clip, u64 scene, u64 flags, u64 ret) { if (!g_mute || !(flags & 1) || !of_cutscene(clip, scene)) return 0; return scene_db(clip_owner(clip)) < -99.0f; }
/* 0x1423660 (somebody) 'stop what he says': done before every line of the scene, also before one that is left out. Not for the player character and those who left */
static void line_stop(u64 who) {
    u64 e = 0; if (g_mute && who) { CALL(u32, 0x119FB10u, u64, u64 *)(who, &e); if (e && *(u8 *)(e + 0x30) == 3 && (e == player() || has_left(*(u32 *)(e + 0x9C)))) return; }
    CALL(void, 0x1423660u, u64)(who);
}
static u32 scene_sound(u64 clip, u64 scene, u64 c, u64 ret) { if (!g_mute || !of_cutscene(clip, scene) || scene_db(clip_owner(clip)) > -99.0f) return 0; *(u32 *)(clip + 0x98) = 0xFFFFFFFFu; return 1; }
static void people(const REF *me, u64 ped, u32 now) {
    u32 n = out_n; for (u32 i = 0; i < n && i < 8; i++) { u64 v = out_q[i].ped; if (killable() && victim_ok(v) && *(u32 *)(v + 0x9C) == out_q[i].id && (freed() || scene_one(out_q[i].id))) { wake(v); if (out_q[i].fist && in_melee(ped)) punched(v, out_q[i].dmg, now); } } out_n = 0;
    { static int tried; if (!tried) { tried = 1; voices(); } }
    int all = freed(); if (!all && (!o_kill || g_real)) return;
    u64 pool = *(u64 *)(g_base + 0xABB6918u); if (!pool || !*(u64 *)pool) return;
    u64 mem = *(u64 *)pool; u32 size = *(u32 *)(pool + 8), cap = *(u32 *)(pool + 0xC), mask = *(u32 *)(pool + 0x30); const u32 *live = *(const u32 **)(pool + 0x28); if (!live || cap > 4096) return;
    float me_at[3], cam[3], dir[3]; place((const float *)(ped + 0x70), me_at);
    u64 r[16]; native(0x4BD1930u, me, r); int shot = (r[0] & 255) != 0, blow = 0;
    if (!shot && (!keep || keep == 0x1FFFF)) blow = pad_down(BTN[7]) || pad_down(BTN[9]);
    int held = freed() || g_hold, aim = o_talk && held && pad_down(BTN[6]) != 0;   /* in normal play people in clubs and shops stay where they are */
    if (shot || blow || aim) { REF two = { 2, 0 }; native(N_CAMPOS, &two, r); for (u32 i = 0; i < 3; i++) cam[i] = ((float *)r)[i];   /* metres already: place() would add the map square twice */  native(N_CAMROT, &two, r); float *q = (float *)r, c = cos_d(q[0]); dir[0] = -sin_d(q[2]) * c; dir[1] = cos_d(q[2]) * c; dir[2] = sin_d(q[0]); }
    {   /* solid only while he fights: otherwise the people the scene moves around push him and the camera about */
        u64 t = tasks_of(*(u32 *)(ped + 0x9C)); static const u16 F[] = { 0x89, 0x8B, 0x150, 0x152, 0x154 }; int on = shot || blow || pad_down(BTN[6]) || pad_down(BTN[7]) || pad_down(BTN[9]);
        for (u32 i = 0; i < 5 && !on && t; i++) if (CALL(u64, F_TASK, u64, u32)(t, F[i])) on = 1;
        if (shot || blow || pad_down(BTN[7]) || pad_down(BTN[9])) hurt_at = now | 1;
        static u32 look_at; if (!on && hurt_at && (int)(now - hurt_at) < 30000 && (int)(now - look_at) >= 200) { look_at = now; on = danger(me_at); }
        if (on) fight_at = now | 1;
    }
    int solid = fight_at && (int)(now - fight_at) < 1500;
    u32 blasts = nbl, bn = blasts - bl_done; if (bn > 8) bn = 8;
    int lately = hurt_at && (int)(now - hurt_at) < 30000; static u32 slow_at; int slow = (int)(now - slow_at) >= 100; if (slow) slow_at = now; int air = 0;
    if (lately && slow) air = thrown_all(me_at);
    for (u32 i = 0; i < 16; i++) if (hurt[i].id && (int)(now - hurt[i].at) > 2000) hurt[i].id = 0;
    if (g_him && (int)(now - g_him_at) < 2500) his_buttons(g_him); else nhbtn = 0;
    static u32 scan_at; if (!all && !solid && !nmade && !nleft && !bn && (int)(now - scan_at) < 250) return; scan_at = now; bl_done = blasts;
    u64 gun = aim && g_armed ? gun_target(ped) : 0;
    float part_d2 = 1e9f; float nd = 99.0f; u32 nid = 0; u64 best = 0, talk = 0; float bt = 120.0f, tb = g_armed ? 225.0f : 36.0f;
    for (u32 i = 0; i < cap; i++) {
        if ((live[i] & mask) != mask) continue;
        u64 v = mem + (u64)i * size; if (v == ped || *(u8 *)(v + 0x30) != 3) continue;
        float p[3]; place((const float *)(v + 0x70), p); float x = p[0] - me_at[0], y = p[1] - me_at[1], z = p[2] - me_at[2], d2 = x * x + y * y + z * z;
        if (!(d2 < 1600.0f)) continue;
        u32 id = *(u32 *)(v + 0x9C); if (CALL(u64, 0x1FFFA00u, u64)(v) & 255) continue;      /* in a vehicle */
        int sc = scene_one(id); if (sc && g_real && !has_left(id) && alive(id) && d2 < part_d2) part_d2 = d2; if (sc) g_ghosts = now | 1; if (sc && g_real && all) dead_look(id); u32 kn = 0; while (kn < nmade && made[kn] != id) kn++; if (!all && !sc && kn == nmade && !has_left(id)) continue;
        if (has_left(id)) g_ghosts = now | 1;
        if (all && (sc || has_left(id)) && d2 < 4.4f && d2 < nd && alive(id)) { nd = d2; nid = id; }
        u32 mk = 0; while (mk < nmade && made[mk] != id) mk++;
        int out = has_left(id); if (out && o_talk) clean(id); if (out && !(*(u8 *)(v + 0x31) & 2)) CALL(void, F_COLL, u64, u32, u32, u32)(v, 1, 1, 0);
        if (o_kill && (sc || out) && killable()) {
            for (u32 i = 0; i < bn; i++) { u32 w = (blasts - 1 - i) & 7; float ex = p[0] - bl[w].p[0], ey = p[1] - bl[w].p[1], ez = p[2] - bl[w].p[2], rad = bl[w].rad > 2.5f ? bl[w].rad : 2.5f, e2 = ex * ex + ey * ey + ez * ez; if (rad > 12.0f) rad = 12.0f; if (!(e2 < rad * rad)) continue;
                mort_now(id); mortal(v, now); if (!out) wake(v); out = 1; float far = e2 * (1.0f / (rad * rad)), dmg = bl[w].dmg * (1.0f - far * (1.0f - bl[w].edge)); u32 h = 0; while (h < 15 && hurt[h].id && hurt[h].id != id) h++; if (dmg >= 1.0f && hurt[h].id != id) { hurt[h].id = id; hurt[h].at = now; hurt[h].hp = health(id); hurt[h].dmg = dmg; } }
            if (air && !out && thrown_near(p)) { wake(v); out = 1; }
            if (slow && lately && fire_near(p)) { mortal(v, now); if (!out) wake(v); out = 1; fire_on(v, id, now); }
            for (u32 h = 0; h < 16; h++) if (hurt[h].id == id && (int)(now - hurt[h].at) >= 400) { float hp = health(id); int self = hp < hurt[h].hp - 0.5f; hurt[h].id = 0; if (!self && alive(id)) { __attribute__((aligned(16))) REF q; if (ref_of(v, &q)) { u64 x[16], a[8] = { q.a, q.b, 0, 0, me->a, me->b, 0, 0 }; a[2] = (u32)(int)hurt[h].dmg; a[3] = a[7] = 0xFFFFFFFFu; nat_call(0x4BD88B0u, a, 8, x); } } }
        }
        if (o_talk && held && g_fwho == id && g_fwhen && (int)(now - g_fwhen) < 700 && (sc || out)) { if (!out) { wake(v); out = 1; } g_him = id; g_him_at = now | 1; }
        if (out && aim && !g_armed && g_him == id) g_him_at = now | 1;
        if (solid && o_kill && (sc || has_left(id))) mortal(v, now);
        if (solid) { if (!(*(u8 *)(v + 0x31) & 2)) { CALL(void, F_COLL, u64, u32, u32, u32)(v, 1, 1, 0); if (mk == nmade && nmade < 32) made[nmade++] = id; } }
        else if (mk < nmade) { u32 w = 0; while (w < nleft && left[w].id != id) w++; if (w == nleft && (*(u8 *)(v + 0x31) & 2) && in_scene(id)) CALL(void, F_COLL, u64, u32, u32, u32)(v, 0, 1, 0); made[mk] = made[--nmade]; }
        if (aim && v == gun) { if (sc && !has_left(id)) wake(v); if (has_left(id)) { g_him = id; g_him_at = now | 1; at_gunpoint(v, me, d2, now); } }
        if (aim && sc && d2 < tb) { float a = p[0] - cam[0], b = p[1] - cam[1], c = p[2] - cam[2], t = a * dir[0] + b * dir[1] + c * dir[2], ex = a - dir[0] * t, ey = b - dir[1] * t; if (t > 0.0f && ex * ex + ey * ey < 0.64f) { tb = d2; talk = v; } }
        if (shot) { float a = p[0] - cam[0], b = p[1] - cam[1], c = p[2] - cam[2], h = dir[0] * dir[0] + dir[1] * dir[1]; if (h > 0.01f) { float t = (a * dir[0] + b * dir[1]) / h, ex = a - dir[0] * t, ey = b - dir[1] * t, ez = c - dir[2] * t; if (t > 0.0f && t < bt && ex * ex + ey * ey < 0.36f && ez < 1.3f && ez > -1.3f) { bt = t; best = v; } } }
        else if (blow && d2 < 3.2f && x * dir[0] + y * dir[1] > 0.0f && d2 < bt) { bt = d2; best = v; }
    }
    if (part_d2 < 1e8f) { near_d2 = part_d2; near_when = now | 1; }
    if (nid) { g_near = nid; g_near_at = now; } else g_near = 0;
    foe_tick(now); answers(mem, size, cap, mask, live, me, now); brawl(mem, size, cap, mask, live, me, now);
    if (best) wake(best);
    { static u32 who, since; u32 id = talk ? *(u32 *)(talk + 0x9C) : 0; if (id != who) { who = id; since = now; } else if (id && (int)(now - since) >= 300 && since) { u32 k = 0; while (k < nleft && left[k].id != id) k++; if (k == nleft) wake(talk); } }
    for (u32 k = 0; k < nleft; k++) {
        if (left[k].tries >= 6 || (left[k].next && (int)(now - left[k].next) < 0)) continue;
        u32 id = left[k].id, at = id & 0x1FFFF; if (at >= cap || (live[at] & mask) != mask) { left[k].tries = 99; continue; }
        u64 v = mem + (u64)at * size; if (*(u32 *)(v + 0x9C) != id || *(u8 *)(v + 0x30) != 3) { left[k].tries = 99; continue; }
        if (left[k].tries && !in_scene(id)) { left[k].tries = 99; continue; }
        u64 fl = CALL(u64, F_FLAGS, u32)(id); if (fl) *(volatile u8 *)(fl + 0x2B) &= 0xF7;
        CALL(void, 0x1C976C0u, u64, u32, u32)(v, 0, 0); left[k].tries++; left[k].next = (now + 400) | 1;
    }
}
/* ---- HUD: each part's state is worked out at 0x8EE95 (node, ...): node + 4 state (2 and 8 = hidden), + 0xC number. What was on the screen in
   the last 5 s before the cutscene stays on while free. */
static volatile u32 g_armed;
/* the free-roam HUD: number, its group, state to give, 1 = always, 2 = with a weapon in the hand, 0 = when it is on most of the time in normal play */
static const u8 PARTS[][4] = { { 34, 0, 4, 1 }, { 59, 0, 1, 1 }, { 62, 59, 4, 1 }, { 38, 0, 1, 2 }, { 1, 38, 4, 2 }, { 2, 38, 4, 2 }, { 88, 0, 4, 0 }, { 116, 0, 1, 0 }, { 76, 0, 4, 0 }, { 69, 0, 4, 0 }, { 63, 59, 4, 0 }, { 60, 59, 4, 0 }, { 103, 0, 4, 0 } };
#define NP 13
static u32 aim_on[125], aim_n;    /* seen while aiming in normal play */
static u32 on_n[NP], all_n[NP]; static u32 map_was = 9;
static u64 map_part(void) { return *(u64 *)(g_base + 0x74FC260u); }      /* + 0x488: 'show the map anyway' (MAP::_SET_SHOW_MINIMAP_OVERRIDE) */
static void map_on(int on) { u64 m = map_part(); if (!m) return; volatile u8 *b = (volatile u8 *)(m + 0x488); if (on) { if (map_was == 9) map_was = *b; *b = 1; } else if (map_was != 9) { *b = (u8)map_was; map_was = 9; } }
static void scene_now(int real, u32 now) { (void)now; g_real = (u32)real; }
static void hud_part(u64 node, u64 ctx) {
    CALL(void, 0x4DDA0F0u, u64, u64)(node, ctx);
    u32 k = *(u32 *)(node + 0xC), st = *(u32 *)(node + 4), want = 0; if (k >= 125) return;
    int out = was_cut && k_cam;
    if (g_aim) { if (!was_cut) { if (!k) aim_n++; if (st && !(st & 0xA)) aim_on[k]++; } else if (out) { if (k && (st & 0xA) && aim_n > 20 && aim_on[k] * 2 > aim_n) want = 4; } }
    if (k == 0) { if (out && (st & 0xA)) want = 1; }
    else for (u32 i = 0; i < NP; i++) if (PARTS[i][0] == k) {
        if (!was_cut) { all_n[i]++; if (st && !(st & 0xA)) on_n[i]++; return; }
        if (!out || (st && !(st & 0xA))) return;
        if (PARTS[i][3] == 1 || (PARTS[i][3] == 2 && g_armed) || (!PARTS[i][3] && all_n[i] > 300 && on_n[i] * 2 > all_n[i])) want = PARTS[i][2];
        break;
    }
    if (want) *(volatile u32 *)(node + 4) = want;
}
/* whose weapon a script changes (0x526E340: handle -> person). Picked at the wheel: see STEP. 'Hide it for the cutscene' is refused while free. */
static u64 wpn_by_item(REF *r) {
    u64 p = CALL(u64, 0x526E340u, REF *)(r);
    if (p && p == player() && !tr_on) { tr_done = 0; tr_tid = tid(); tr_t = (u32)GetTickCount64(); tr_force = freed() && ++picks > 1; __sync_synchronize(); tr_on = 1; }
    return p;
}
static u64 wpn_hide(REF *r) { u64 p = CALL(u64, 0x526E340u, REF *)(r); return p && freed() && p == player() ? 0 : p; }
typedef struct { u32 at, real; const void *fn; } SITE;
/* ---- the focus: the game turns the camera to somebody (or a place) and slows the player character down. info + 0x10C0 -> +0x10 the focus part -> +0x18 its
   list; 0x73F790(list) = the one that counts now, asked by the camera and everything else. While free the answer is 'nobody', unless the player holds
   the aim button. 0x3622CF0(focus part, preset, whom) puts one in the list: only written down. */
static volatile u64 g_flist, g_fpart; static volatile u32 g_aimheld;
static u32 focus_who(u64 list, u64 b, u64 c, u64 back) { (void)b; (void)c; (void)back; if (!list || list != g_flist || g_aimheld || !freed() || !*(u64 *)(list + 8)) return 0; return 1; }
static u32 focus_add(u64 part, u64 preset, u64 whom, u64 back) {
    if (part == g_fpart && part && whom && back - g_base == 0x286782Fu) { g_fwho = *(u32 *)(whom + 0x28); g_fwhen = (u32)GetTickCount64() | 1; }
    return 0;
}
/* ---- 'look at this': the camera turns to an entry in a list. 0x3DDD1A0(number, number, {.., +0x10 place, +0x28 whom, +0x30 name, +0x34}) puts one in, for the
   hints of the scripts (called on an object, no ordinary command: start 0x3215730, stop 0x3213360) and for the game itself. While free none gets in
   (answer: did not work), and the camera does not find those that were already there (0x5E8CB0 = look one up). */
static u32 look_add(u64 a, u64 b, u64 rec, u64 back) {
    (void)a; (void)b; (void)rec; (void)back; return was_cut && k_cam;
}
static u64 look_get(u64 pair) { u64 r = CALL(u64, 0x5E8CB0u, u64)(pair); return r && was_cut && k_cam ? 0 : r; }
/* ---- every script command goes through one call in the script interpreter (0x3DE750B: vzeroupper; call r15; rcx = {args, result, how many}).
   1. While free, the commands in BLOCK are not done for the player character: they pull the camera to somebody, slow him/her down or move the stick.
   2. What a mission is doing is read from them (sig_see, wheel_see). */
#define AT_NATIVE 0x3DE750Bu
static const u8 NAT_OLD[6] = { 0xC5, 0xF8, 0x77, 0x41, 0xFF, 0xD7 };
typedef struct { u64 *args, *ret; int n; } NCTX;
/* when: 0 = while free, 1 = also while a mission holds him/her, 2 = always. who 4, 5: an order about somebody the player character has taken out of a scene (argument 1 / 0).
   who: 0 = always, 1 = only if the first argument is the player character, 2 = the same, but not when a weapon button was just pressed, 3 = only if the first argument is NO_CONTROL; val: 1 = answer 'done' */
#define NO_CONTROL 0x250A2665u   /* name hash of "NoPlayerControl": the set of buttons in which nothing moves the player character or the camera */
static const struct { u32 rva; u8 who, val, when; } BLOCK[] = {
    { 0x44FDA50, 0, 0, 0 /* focus preset at */ }, { 0x44FDBD0, 0, 0, 0 /* focus preset on */ }, { 0x44FDD70, 0, 0, 0 /* focus area at */ }, { 0x44FDEF0, 0, 0, 0 /* focus area on */ }, { 0x44FE090, 0, 0, 0 /* focus target at */ },
    { 0x44FE130, 0, 0, 0 /* focus target on */ }, { 0x450AC00, 0, 0, 0 /* focus update */ }, { 0x450AB60, 0, 0, 0 /* focus update heading */ }, { 0x4507C30, 0, 0, 0 /* behaviour camera */ }, { 0x4507C70, 0, 0, 0 /* behaviour flags */ },
    { 0x4508070, 0, 0, 0 /* lead and talk */ }, { 0x3CD7730, 0, 0, 0 /* look sensitivity */ }, { 0x4BD5E70, 0, 1, 0 /* stick moved by script */ }, { 0x4BD8A40, 1, 0, 1 /* way of walking */ }, { 0x4BD2F40, 1, 0, 1 /* mood walk */ },
    { 0x4BCA100, 1, 1, 1 /* forced motion */ }, { 0x4BD9560, 1, 0, 1 /* partner motion */ }, { 0x4BDA1C0, 1, 0, 1 /* motion focus */ }, { 0x4BDAA60, 1, 0, 1 /* walk style */ }, { 0x4BDBC80, 1, 0, 1 /* walk and talk */ },
    { 0x44C3900, 1, 0, 1 /* wanted pace */ }, { 0x44C3FF0, 1, 0, 1 /* walk and talk style */ },
    { 0x4A80B10, 1, 0, 0 /* no weapon choice */ }, { 0x4A885A0, 2, 0, 0 /* hide weapons */ },
    { 0x4BC60C0, 3, 0, 0 /* no player control */ }, { 0x4BC6130, 3, 0, 0 /* no player control (lasting) */ },
    { 0x4BC64B0, 1, 0, 2 /* stay out of an area */ }, { 0x4BC6530, 1, 0, 2 /* stay out of a volume */ },
    { N_NOTALK, 4, 0, 2 /* no interaction */ }, { N_NOAIM, 4, 0, 2 /* no target */ }, { N_DEAF, 5, 0, 2 /* ignores everything */ },
    { N_NOCHAT, 5, 0, 2 /* no greeting or taunt */ }, { N_PREVENT, 5, 0, 2 /* no interaction (2) */ }, { N_NOROB, 5, 0, 2 /* no robbing */ }, { N_NOLOCK, 5, 0, 2 /* no lock-on */ }, { 0x4BDA820, 6, 0, 2 /* action off */ }, { 0x4BDA880, 6, 0, 2 /* actions off */ },
    { 0x3E8EF00, 1, 0, 1 /* his thrown things taken away */ }, { 0x4A8CDF0, 0, 0, 1 /* thrown things taken away */ } };
#define NBL 39
/* The weapon buttons: a tap puts the gun away with 'hide weapons'. That one is the player's own wish: it is done, and the gun may leave the hand.
   (Refused, the gun stays in the list of the hands, he/she stands there unarmed, and the aim button looks at people instead.)
   Known by the commands of the game's weapon wheel script: it puts a note (0x865DAADF) on the player character while the wheel button is down and
   takes it off again, with a few button commands around it. A mission that hides weapons does none of that. */
#define WHEEL_SCRIPT 0xA660EB63u      /* name hash of the script with the weapon wheel; a mission that hides weapons again and again is another one */
static volatile u32 wheel_at, wheel_open;
static int own_wish(void) { return wheel_at && (int)((u32)GetTickCount64() - wheel_at) < (wheel_open ? 15000 : 1000); }
static void wheel_see(u32 rva, int me, const u64 *a, int n) {
    if (rva == 0x4BC9230u || rva == 0x44FD7C0u || (rva == 0x4BC91E0u && n > 1 && (u32)a[1] == 0x07CE1E61u)) wheel_at = (u32)GetTickCount64() | 1;
    else if (me && n > 2 && (u32)a[2] == 0x865DAADFu) { if (rva == 0x4BD7CC0u) { wheel_open = 1; wheel_at = (u32)GetTickCount64() | 1; } else if (rva == 0x4BD42D0u) { wheel_open = 0; wheel_at = (u32)GetTickCount64() | 1; } }
}
/* ---- on by itself. What a mission does while it holds the player character: "NoPlayerControl", or no weapon choice together with a speed limit. */
static void sig_see(u32 rva, int me, const u64 *a, int n) {
    if ((rva == 0x4BC60C0u || rva == 0x4BC6130u) && n > 0 && (u32)a[0] == 0x250A2665u) sig_noctl = (u32)GetTickCount64() | 1;
    else if (me && rva == 0x4A80B10u) sig_nowpn = (u32)GetTickCount64() | 1;
    else if (me && rva == 0x4BD9930u && n > 2) { u32 v = (u32)a[2]; spd_lim = (int)(*(float *)&v * 100.0f); }
    else if (me && rva == 0x4BC7EE0u) spd_lim = 300;
}
#define NH 16384
static struct { u32 rva; u8 cls, block; } nat[NH];   /* cls: 1 = camera, pad, player; 2 = only asks; 0 = written down if it is about him/her */
static volatile u32 nat_on; static REF nat_me; 
static u32 nat_slot(u32 rva) { u32 h = (rva >> 4) * 0x9E3779B1u >> 18; for (u32 i = 0; i < NH; i++, h = (h + 1) & (NH - 1)) if (nat[h].rva == rva || !nat[h].rva) return h; return NH; }
static void nat_init(void) {
    for (u32 i = 0; i < sizeof NAT_I / 4; i++) { u32 h = nat_slot(NAT_I[i]); nat[h].rva = NAT_I[i]; nat[h].cls = 1; }
    for (u32 i = 0; i < sizeof NAT_G / 4; i++) { u32 h = nat_slot(NAT_G[i]); nat[h].rva = NAT_G[i]; nat[h].cls = 2; }
    for (u32 i = 0; i < NBL; i++) { u32 h = nat_slot(BLOCK[i].rva); nat[h].rva = BLOCK[i].rva; nat[h].cls = 1; nat[h].block = (u8)(i + 1); }
}
/* 1 = do not do it */
static int nat_see(NCTX *c, u32 rva, int wheel) {
    u32 h = nat_slot(rva); if (h >= NH) return 0;
    if (!nat[h].rva) nat[h].rva = rva;
    u32 b = nat[h].block; if (nat[h].cls == 2 && !b) return 0;
    int n = c->n & 0xFFFF, me = n >= 2 && nat_me.a && c->args[0] == nat_me.a && c->args[1] == nat_me.b;
    if (nat[h].cls != 1 && !me && (rva < 0x3212000u || rva >= 0x3219000u)) return 0;     /* that range: commands called on a camera object */
    wheel_see(rva, me, c->args, n); sig_see(rva, me, c->args, n);
    if (!b) return 0; int when = BLOCK[b - 1].when, who = BLOCK[b - 1].who, free = freed() || (when == 1 && o_speed && g_hold) || (when == 2 && (who > 3 || o_walls)), stop = 0;
    if (who == 3 ? n > 0 && (u32)c->args[0] == NO_CONTROL : who == 4 ? n > 3 && (c->args[3] & 255) && is_free_to(c->args[1], c->args[2]) : who == 5 ? n > 2 && (u32)c->args[2] && is_free_to(c->args[0], c->args[1]) : who == 6 ? n > 1 && is_free_to(c->args[0], c->args[1]) : me || !who) {
        if (free && who == 2 && wheel && own_wish() && put_wish && (int)((u32)GetTickCount64() - put_wish) < 1500) keep = 0;
        else if (free) stop = 1; }
    if (stop && c->ret && (BLOCK[b - 1].val || BLOCK[b - 1].who == 3)) *c->ret = BLOCK[b - 1].val;
    return stop;
}
static void on_native(NCTX *c, void (*fn)(NCTX *), u64 prog) {      /* prog = the script that runs; + 0x114 its name hash */
    u64 rva = (u64)fn - g_base; int wheel = prog && *(u32 *)(prog + 0x114) == WHEEL_SCRIPT;
    if (wheel && freed()) act_wheel();
    if (nat_on && rva < 0x6000000u && nat_see(c, (u32)rva, wheel)) return;
    fn(c);
}
/* what is already set when it comes on: the script's focus (slot 9 of 10; +0x1280 = somebody has the focus) is let go, the look speed is 1 */
static void unfocus(u64 ped) { u32 id = *(u32 *)(ped + 0x9C); u64 r = CALL(u64, F_INFO, u32)(id), w = r ? *(u64 *)(r + 0x10C0) : 0; if (w && *(u8 *)(w + 0x1280)) { CALL(void, 0x594D710u, u32, u32)(id, 9); } }
static u32 aim_down(void) { return pad_down(BTN[6]) != 0; }
static void nat_call(u32 rva, const u64 *a, u32 n, u64 *ret) {
    __attribute__((aligned(16))) u64 args[16]; u64 ctx[4]; for (u32 i = 0; i < 16; i++) { ((volatile u64 *)args)[i] = i < n ? a[i] : 0; ((volatile u64 *)ret)[i] = 0; }
    ctx[0] = (u64)args; ctx[1] = (u64)ret; ctx[2] = n; ctx[3] = 0; CALL(void, rva, u64 *)(ctx);
}
/* ---- the invisible walls. Before every step the game asks 0xBF8ED0 'are there zones this one may not walk into'; if so 0xBF8E50 works out whether the step goes
   into one and then sets the wanted speed to 0 or turns the step aside. For the player character the answer is no. Everybody else keeps the zones. */
#define ZONED 0xBF8ED0u
static u32 zoned(u32 id) {
    u32 v = CALL(u32, ZONED, u32)(id) & 255; u64 me = *(volatile u64 *)(g_base + 0xAB56E38u); if (v && o_walls && me && id == *(u32 *)(me + 0x9C)) return 0; return v;
}
/* every frame: who the player character is and where his/her focus is kept; while free the focus is let go and the look speed is normal */
/* 0x3DE5CEA, in the script machine: a script calls a function of an object. A mission whose people were taken out of its cutscene may ask one that is not there any more: the
   game reads address 0 and crashes. Every run of a script is one call (0x3DE1F10) that ends with the last return; here that call ends at once and answers 0, tidied up the way
   the return does it (0x3DE7A80). vm: + 0x48 the frame (0x38 bytes: + 0x10 its values, + 0x20 for + 0x70), + 0x50 the first one, + 0x90 top of the values, + 0x10 = 2 ended. */
#define AT_OBJ 0x3DE5CEAu
static volatile u32 ended;
static void script_end(u64 vm, u64 ip, u32 what) {
    (void)ip; (void)what; u64 tls = 0;
#ifndef MOCK
    __asm__ volatile("movq %%gs:0x58, %0" : "=r"(tls)); tls = *(u64 *)tls;
#else
    tls = mock_tls;
#endif
    u64 first = *(u64 *)(vm + 0x50), f = *(u64 *)(vm + 0x48), at = *(u64 *)(f + 0x10);
    for (u32 i = 0; i < 512 && f >= first; i++, f -= 0x38) {
        at = *(u64 *)(f + 0x10); *(u64 *)(vm + 0x70) = *(u64 *)(f + 0x20); *(u64 *)(vm + 0x48) = f - 0x38;
        int d = *(int *)(tls + 0xF30); if (!d) continue;
        *(u64 *)(tls + (u64)(u32)d * 8 + 0xB28) = 0; if (*(u32 *)(tls + 0xF34)) --*(u32 *)(tls + 0xF34); else *(int *)(tls + 0xF30) = d - 1;
    }
    for (u32 i = 0; i < 4; i++) ((u64 *)at)[i] = 0;
    *(u64 *)(vm + 0x90) = at + 32; *(u8 *)(vm + 0x10) = 2; ended++;
}
static const u8 OBJ_OLD[9] = { 0x49, 0x8B, 0x3F, 0x48, 0x89, 0xF9, 0xC5, 0xF8, 0x77 };
static u8 *obj_hook(u64 base, u8 *c) {
    /* test r15,r15; je bad; mov rdi,[r15]; test rdi,rdi; je bad; mov rcx,rdi; vzeroupper; jmp back; bad: vzeroupper; mov rcx,[rsp+0x58]; mov rdx,rsi; mov r8d,ebx; mov rax,fn; call rax; jmp out */
    static const u8 N[] = { 0x4D, 0x85, 0xFF, 0x74, 0x13, 0x49, 0x8B, 0x3F, 0x48, 0x85, 0xFF, 0x74, 0x0B, 0x48, 0x89, 0xF9, 0xC5, 0xF8, 0x77, 0xE9, 0, 0, 0, 0,
        0xC5, 0xF8, 0x77, 0x48, 0x8B, 0x4C, 0x24, 0x58, 0x48, 0x89, 0xF2, 0x41, 0x89, 0xD8, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xD0, 0xE9, 0, 0, 0, 0 };
    u8 cur[9], j[9]; if (!peek(base + AT_OBJ, cur, 9) || !same(cur, OBJ_OLD, 9)) { logs("left alone, already changed: "); logx(AT_OBJ); logs("\r\n"); return c; }
    memcpy(c, N, sizeof N); put4(c + 20, base + AT_OBJ + 9 - ((u64)c + 24)); put8(c + 40, (u64)script_end); put4(c + 51, base + 0x3DE7D66u - ((u64)c + 55)); FlushInstructionCache(GetCurrentProcess(), c, 64);
    j[0] = 0xE9; put4(j + 1, (u64)c - (base + AT_OBJ + 5)); j[5] = j[6] = j[7] = j[8] = 0x90; write_code(base + AT_OBJ, j, 9); return c + 64;
}
static void orders_tick(const REF *me, u64 ped) {
    static int was; nat_me = *me; nat_on = 1;
    u64 p = CALL(u64, F_INFO, u32)(*(u32 *)(ped + 0x9C)), w = p ? *(u64 *)(p + 0x10C0) : 0, m = w ? *(u64 *)(w + 0x10) : 0; g_fpart = m; g_flist = m ? *(u64 *)(m + 0x18) : 0;
    if (freed() && !was) CALL(void, 0x41FA000u, float)(1.0f);
    was = freed(); if (!was) { g_aimheld = 0; return; }
    unfocus(ped); g_aimheld = aim_down();
}
static const SITE SITES[] = { { 0x45044A7, 0x5172940, my_ped_id }, { 0x4BC951E, 0x4BED290, my_disable },
    { 0x1D7B366, 0x4DA3570, real_scene },
    { 0x4AA31EC, 0x4FA9440, s1 }, { 0x4AA31FF, 0xCB7410, s2 }, { 0x4AA2FA0, 0x1F89460, s3 },
    { 0x533441, 0x11390A0, change },
    { 0x1A84B31, 0x11390A0, change }, { 0x1138DD0, 0x11390A0, change }, { 0x1A89ECF, 0x11390A0, change }, { 0x1F88E58, 0x11390A0, change },
    { 0x4BD9983, 0x4BE0BD0, l_max }, { 0x4BDA083, 0x4BE04B0, l_min }, { 0x4BD63C3, 0x4BE35C0, l_rate }, { 0x44C3C0C, 0x44ED960, l_mult }, { 0x4509144, 0x450F7D0, l_gait },
    { 0x4508655, 0x450FFD0, l_with }, { 0x44FE3A3, 0x451A4C0, l_acts }, { 0x450628A, 0x4512980, l_restr }, { 0x44FE3EA, 0x451A430, l_fire }, { 0x4BD86A9, 0x1267310, l_flag },
    { 0x3CCDBA7, 0x3CEABF0, c_hp }, { 0x3CCDBFF, 0x3CEABA0, c_rel }, { 0x3CCDC62, 0x3CEAB80, c_world }, { 0x3CD004A, 0x3CE3DB0, c_cut }, { 0x3CD0971, 0x3CE3250, c_lim }, { 0x44609EA, 0x4482120, c_after },
    { 0x4460A8A, 0x44820B0, c_next }, { 0x44FCAC5, 0x451BFD0, c_speed }, { 0x44FCB1A, 0x451BEF0, c_strength },
    { 0x54167E, 0x4E59120, immune }, { 0xFAFFFF, 0xFB0030, feels }, { 0x172BA55, 0x128F0B0, hit_marks }, { 0x8EE95, 0x4DDA0F0, hud_part }, { 0x1138F47, 0x4E59150, s16 },
    { 0x4A8EC38, 0x526E340, wpn_by_item }, { 0x4AA90B2, 0x526E340, wpn_hide },
    { 0x4246C17, 0x5E8CB0, look_get }, { 0x4246C59, 0x5E8CB0, look_get }, { 0x42476C9, 0x5E8CB0, look_get }, { 0xBF8E6C, ZONED, zoned },
    { 0x369F044, F_MARKS, marks_him }, { 0x13EAD8A, F_MARKS, marks_him }, { 0x12F5B6B, F_MARKS, marks_him }, { 0x13EB053, F_MARKS, marks_him }, { 0x369EFAB, F_MARKS, marks_me }, { 0x13EADBC, F_MARKS, marks_me }, { 0x12F5B95, F_MARKS, marks_me }, { 0x14E572, F_MARKS, marks_me },
    { 0x1A68E60, 0xFB9530, blast_no }, { 0x2546619, 0xFB9530, blast_no }, { 0x14E50B, 0x14EA20, reach }, { 0x36C69F2, 0x14EA20, reach },
    { 0x36BCE32, 0x283FFE0, may_rob }, { 0x36BD419, 0x283FFE0, may_rob }, { 0x2840821, 0x283FFE0, may_rob }, { 0x36C1A10, 0x36C1AE0, pressed }, { 0x36DD634, 0x36C1AE0, pressed },
    { 0x1811E16, 0x37B5720, may_hit }, { 0x28416D3, 0x37B5720, may_hit }, { 0x284220E, 0x37B5720, may_hit }, { 0x28423F2, 0x37B5720, may_hit }, { 0x36AD56B, 0x37B5720, may_hit }, { 0x469CB76, 0x37B5720, may_hit },
    { 0xE9F84C, 0xEA1A70, may_pick }, { 0xFE6AB0, 0xEA1A70, may_pick }, { 0x1453462, 0xEA1A70, may_pick }, { 0x3510726, 0xEA1A70, may_pick },
    { 0x12F5CC9, 0x12F5EC0, open_ }, { 0x223AA84, 0x12F5EC0, open_ }, { 0x12F5D3F, 0x82C90, when_ }, { 0x12F5D7C, 0x82C90, when_ }, { 0x12F5D99, 0x82C90, when_ }, { 0x223A734, 0x82C90, when_ }, { 0x223A751, 0x82C90, when_ }, { 0x223A787, 0x82C90, when_ }, { 0x223AB39, 0x82C90, when_ },
    { 0x36AF96B, 0x1BBEC10, swing_ctx }, { 0x2A90842, 0xB440C0, quiet_city }, { 0x2A909C2, 0xB440C0, quiet_city }, { 0x488D38A, 0x1F72810, scene_fade }, { 0x1423628, 0x1423660, line_stop }, { 0x4CA1A9B, 0x1423660, line_stop }, { 0xFEFF3, 0x36D9460, may_start }, { 0xA31452, 0xA31520, wheel_hidden }, { 0x1BC0340, 0x12E6040, place_ready }, { 0x12E5B7C, 0x12E6040, place_ready },
    { 0x2A1E81B, 0x2A1EF10, mark_on }, { 0x2A1FEC4, 0x2A1EF10, mark_on }, { 0x2A206B5, 0x2A1EF10, mark_on }, { 0x29D2E85, 0x29D43D0, mark_off }, { 0x29D3F3C, 0x29D43D0, mark_off }, { 0x2A1F942, 0x29D43D0, mark_off }, { 0xC6C753, 0x53AF5E0, cam_update } };
#define NS 94
#define NMUST 3
/* 0x4DA3590 'which cutscene plays' (mov eax,[id]; ret): none while free. Everything but the scene itself goes by this: weapons,
   the skip prompt, the HUD, the camera. */
#define AT_ID 0x4DA3590u
static const u8 ID_OLD[7] = { 0x8B, 0x05, 0x46, 0xF9, 0x25, 0x03, 0xC3 };
/* 0x4DDA237, 'is this HUD mark on': mov ecx,[rcx+0xC]; mov rax,[rax+8] */
#define AT_HUD 0x4DDA237u
static const u8 HUD_OLD[7] = { 0x8B, 0x49, 0x0C, 0x48, 0x8B, 0x40, 0x08 };
/* 0x5071920 'which pad does this person get': mov eax, [player info + 0xC4] (controls off); 0 while free */
#define AT_PAD 0x5071920u
static const u8 PAD_OLD[6] = { 0x8B, 0x80, 0xC4, 0, 0, 0 };
/* hooks at the start of a function: fn(rcx, rdx, r8, return address); 1 = leave at once with 'val' */
typedef struct { u32 at, n, val; u8 old[8]; const void *fn; } ENTRY;
static const ENTRY ENTRIES[] = { { 0x1137480, 5, 0, { 0x41, 0x56, 0x56, 0x57, 0x53 }, no_putaway }, { 0x26CF4A0, 6, 1, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55 }, may_hurt },
    /* test rcx,rcx; jne +3; xor eax,eax; ret (the jump lands right behind these 8 bytes, so they can be moved) */
    { 0x73F790, 8, 0, { 0x48, 0x85, 0xC9, 0x75, 0x03, 0x31, 0xC0, 0xC3 }, focus_who }, { 0x3622CF0, 6, 0, { 0x56, 0x57, 0x48, 0x83, 0xEC, 0x38 }, focus_add },
    { 0x3DDD1A0, 5, 0, { 0x56, 0x48, 0x83, 0xEC, 0x60 }, look_add },
    { BLAST, 6, 0, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55 }, blast },
    { 0x1423720, 6, 0, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55 }, scene_line },
    { 0x4C257D0, 7, 0, { 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x40 }, scene_sound }, { 0x1D54DB0, 6, 0, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55 }, scene_start },
    { 0x4C24A30, 6, 0, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55 }, scene_loaded },
    { 0x14A55D0, 6, 0, { 0x41, 0x57, 0x41, 0x56, 0x41, 0x55 }, mix_start } };
#define NE 11
static u8 *entry(u64 base, u8 *c, const ENTRY *e) {
    u8 cur[8], j[8]; if (!peek(base + e->at, cur, e->n) || !same(cur, e->old, e->n)) { logs("left alone, already changed: "); logx(e->at); return c; }
    /* push rcx, rdx, r8, r9; sub rsp,28h; mov r9,[rsp+48h]; mov rax,fn; call rax; add rsp,28h; pop r9, r8, rdx, rcx; test al,al; je +6; mov eax,val; ret */
    static const u8 A[] = { 0x51, 0x52, 0x41, 0x50, 0x41, 0x51, 0x48, 0x83, 0xEC, 0x28, 0x4C, 0x8B, 0x4C, 0x24, 0x48, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xD0,
        0x48, 0x83, 0xC4, 0x28, 0x41, 0x59, 0x41, 0x58, 0x5A, 0x59, 0x84, 0xC0, 0x74, 0x06, 0xB8, 0, 0, 0, 0, 0xC3 };
    u32 n = sizeof A; memcpy(c, A, n); put8(c + 17, (u64)e->fn); put4(c + 42, e->val); memcpy(c + n, e->old, e->n); n += e->n;
    c[n] = 0xE9; put4(c + n + 1, base + e->at + e->n - ((u64)c + n + 5)); n += 5; FlushInstructionCache(GetCurrentProcess(), c, n);
    j[0] = 0xE9; put4(j + 1, (u64)c - (base + e->at + 5)); j[5] = j[6] = j[7] = 0x90; write_code(base + e->at, j, e->n);
    return c + 80;
}
static u32 check(u64 base) {
    u8 cur[8], want[5];
    for (u32 i = 0; i < NMUST; i++) { want[0] = 0xE8; put4(want + 1, SITES[i].real - (SITES[i].at + 5)); if (!peek(base + SITES[i].at, cur, 5) || !same(cur, want, 5)) return SITES[i].at; }
    if (!peek(base + AT_ID, cur, 7) || !same(cur, ID_OLD, 7)) return AT_ID;
    if (!peek(base + AT_PAD, cur, 6) || !same(cur, PAD_OLD, 6)) return AT_PAD;
    return 0;
}
static int patch_(u64 base) {
    u8 *c = alloc_near(base), b[4]; if (!c) return 0;
    g_base = base;
    for (u32 i = 0; i < NS; i++, c += 16) {
        u8 cur[5], want[5]; want[0] = 0xE8; put4(want + 1, SITES[i].real - (SITES[i].at + 5));
        if (!peek(base + SITES[i].at, cur, 5) || !same(cur, want, 5)) { logs("left alone, already changed: "); logx(SITES[i].at); continue; }
        c[0] = 0x48; c[1] = 0xB8; put8(c + 2, (u64)SITES[i].fn); c[10] = 0xFF; c[11] = 0xE0; FlushInstructionCache(GetCurrentProcess(), c, 12);
        put4(b, (u64)c - (base + SITES[i].at + 5)); write_code(base + SITES[i].at + 1, b, 4);
    }
    for (u32 i = 0; i < NE; i++) c = entry(base, c, &ENTRIES[i]);
    c = obj_hook(base, c);
    voices();
    /* mov eax,[rax+0xC4]; cmp dword [flag],0; je +2; xor eax,eax; jmp back */
    static const u8 H[] = { 0x8B, 0x80, 0xC4, 0, 0, 0, 0x83, 0x3D, 0, 0, 0, 0, 0, 0x74, 0x02, 0x31, 0xC0, 0xE9, 0, 0, 0, 0 };
    u8 j[6]; memcpy(c, H, sizeof H); put4(c + 8, 32 - 13); put4(c + 32, 0); put4(c + 18, base + AT_PAD + 6 - ((u64)c + 22));
    FlushInstructionCache(GetCurrentProcess(), c, 40); g_cavefree = (volatile u32 *)(c + 32);
    j[0] = 0xE9; put4(j + 1, (u64)c - (base + AT_PAD + 5)); j[5] = 0x90; write_code(base + AT_PAD, j, 6);
    /* the same; cmp dword [flag],0; je out; cmp dword [rax+rcx*8],HUD_CUT; jne out; xor eax,eax; ret; out: jmp back */
    /* mov ecx (kept), eax = id; cmp dword [flag],0; je out; xor eax,eax; out: ret */
    static const u8 K[] = { 0x8B, 0x05, 0, 0, 0, 0, 0x83, 0x3D, 0, 0, 0, 0, 0, 0x74, 0x02, 0x31, 0xC0, 0xC3 };
    c += 64; memcpy(c, K, sizeof K); put4(c + 2, base + SCENE_ID - ((u64)c + 6)); put4(c + 8, (u64)g_cavefree - ((u64)c + 13));
    FlushInstructionCache(GetCurrentProcess(), c, 32);
    j[0] = 0xE9; put4(j + 1, (u64)c - (base + AT_ID + 5)); j[5] = 0x90; write_code(base + AT_ID, j, 6);
    static const u8 D[] = { 0x8B, 0x49, 0x0C, 0x48, 0x8B, 0x40, 0x08, 0x83, 0x3D, 0, 0, 0, 0, 0, 0x74, 0x15, 0x81, 0x3C, 0xC8, 0xE5, 0x15, 0xFE, 0x85, 0x74, 0x09,
        0x81, 0x3C, 0xC8, 0x5E, 0xEB, 0xEE, 0xE3, 0x75, 0x03, 0x31, 0xC0, 0xC3, 0xE9, 0, 0, 0, 0 };   /* 85FE15E5 no HUD, E3EEEB5E no map */
    u8 h[7];
    if (peek(base + AT_HUD, h, 7) && same(h, HUD_OLD, 7)) {
        c += 64; memcpy(c, D, sizeof D); put4(c + 9, 48 - 14); put4(c + 48, 0); put4(c + 38, base + AT_HUD + 7 - ((u64)c + 42));
        FlushInstructionCache(GetCurrentProcess(), c, 64); g_cavehud = (volatile u32 *)(c + 48);
        h[0] = 0xE9; put4(h + 1, (u64)c - (base + AT_HUD + 5)); h[5] = h[6] = 0x90; write_code(base + AT_HUD, h, 7);
    } else logs("left alone, already changed: HUD");
    /* vzeroupper; mov rdx,r15; mov rax,fn; call rax; jmp back */
    { static const u8 N[] = { 0xC5, 0xF8, 0x77, 0x4C, 0x8B, 0x44, 0x24, 0x50, 0x4C, 0x89, 0xFA, 0x48, 0xB8, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xD0, 0xE9, 0, 0, 0, 0 }; u8 q[8];
      if (peek(base + AT_NATIVE, q, 8) && same(q, NAT_OLD, 6)) {
          nat_init(); c += 64; memcpy(c, N, sizeof N); put8(c + 13, (u64)on_native); put4(c + 24, base + AT_NATIVE + 6 - ((u64)c + 28)); FlushInstructionCache(GetCurrentProcess(), c, 32);
          u32 old, tmp; u64 v = 0; q[0] = 0xE9; put4(q + 1, (u64)c - (base + AT_NATIVE + 5)); for (u32 i = 0; i < 5; i++) v |= (u64)q[i] << (8 * i);
          u64 at = base + AT_NATIVE - 3;                      /* all five bytes at once: 0x3DE7508 is on a multiple of 8 */
          if (VirtualProtect((void *)at, 8, 0x40, &old)) { u64 was = *(volatile u64 *)at; *(volatile u64 *)at = (was & 0xFFFFFFull) | v << 24; VirtualProtect((void *)at, 8, old, &tmp); FlushInstructionCache(GetCurrentProcess(), (void *)at, 8); }
      } else logs("left alone, already changed: script commands"); }
    return 1;
}
static int patch(u64 base) { ka_lock(); int r = patch_(base); ka_unlock(); return r; }
static void loop(void) {
    HANDLE u = LoadLibraryW(L"user32.dll"); short(WINAPI *key)(int) = u ? (short(WINAPI *)(int))GetProcAddress(u, "GetAsyncKeyState") : 0;
    u32 was = 0; if (!key) logs("no keyboard: the keys do not work\r\n");
    for (;;) {
        u32 now = 0; if (key) { if (key(0x6F + (int)o_key) & 0x8000) now |= 1; if ((key(0x73) & 0x8000) && !(key(0x12) & 0x8000)) now |= 2; }
        u32 hit = now & ~was; was = now;
        if (hit & 1) { sc_on ^= 1; if (sc_on) played = 1; stamp((u32)GetTickCount64()); logs(sc_on ? "key: free during cutscenes ON\r\n" : "key: free during cutscenes OFF\r\n"); if (o_beep) Beep(sc_on ? 1200 : 500, 120); }
        if ((hit & 2) && was_cut) k_first ^= 1;
        Sleep(10);
    }
}
static u32 WINAPI later(void *arg) { (void)arg; loop(); return 0; }
static u32 opt(const WCHAR *k, int d) { return GetPrivateProfileIntW(L"Scenes", k, d, g_ini) != 0; }
static u32 WINAPI worker(void *arg) {
    int now = arg != 0;
    WCHAR m[600]; u32 n = GetModuleFileNameW(g_self, m, 590), dot = n;
    for (u32 i = n; i > 0; i--) { if (m[i - 1] == '.') { dot = i - 1; break; } if (m[i - 1] == '\\' || m[i - 1] == '/') break; }
    const WCHAR *el = L".ini"; for (u32 i = 0; i < dot; i++) g_ini[i] = m[i]; for (u32 i = 0; i < 5; i++) g_ini[dot + i] = el[i];
    logs("Scenes, for VODKA and Tequila (GTA VI Xbox Series 1.0.2.1)\r\n");
    if (!opt(L"enabled", 1)) { logs("off in the ini\r\n"); return 0; }
    o_speed = opt(L"no_mission_limits", 1); o_walls = opt(L"no_invisible_walls", 1); o_kill = opt(L"kill_in_scenes", 1); o_talk = opt(L"taunt_in_scenes", 1); o_beep = opt(L"beep", 1); o_mute = GetPrivateProfileIntW(L"Scenes", L"mute_scene_audio", 1, g_ini); sc_on = o_always = opt(L"always_on", 0);
    o_key = GetPrivateProfileIntW(L"Scenes", L"key", 3, g_ini); if (o_key < 1 || o_key > 24) o_key = 3;
    u64 base = 0; u32 bad = 0, told = 0; t0 = GetTickCount64();
    while (GetTickCount64() - t0 < 30ull * 60 * 1000) {
        if (!base) base = find_game();
        if (base && ka_standalone(KA_SCENES)) return 0;
        if (base && !(bad = check(base))) {
            logs("game at "); logx(base); logs("\r\n"); if (!patch(base)) { logs("no free memory near the game; nothing changed\r\n"); return 0; }
            logs(o_speed ? "  on   " : "  off  "); logs("missions do not slow the player character down\r\n"); logs(o_walls ? "  on   " : "  off  "); logs("no invisible walls\r\n");
            logs(o_kill ? "  on   " : "  off  "); logs("people in scenes can be killed\r\n"); logs(o_talk ? "  on   " : "  off  "); logs("people in scenes can be taunted, provoked and robbed\r\n"); logs(voices() ? "  on   " : "  off  "); logs("voices and fist fights in scenes\r\n"); logs(o_mute ? "  on   " : "  off  "); logs("while the player character is free: cutscene sound only from people still in the scene and close by\r\n");
            logs(o_always ? "  on   free during cutscenes (always_on = 1); the key F" : "  off  free during cutscenes; the key F"); { char k[3] = { (char)(o_key > 9 ? '0' + o_key / 10 : '0' + o_key), (char)(o_key > 9 ? '0' + o_key % 10 : 0), 0 }; logs(k); } logs(" turns it on and off\r\n");
            if (now) { run(later, 0); return 0; }
            loop();
        }
        if (now) { run(worker, 0); return 0; }
        if (base && bad != told && GetTickCount64() - t0 > 20000) { told = bad; logs("code differs at +"); logx(bad); logs("; still waiting\r\n"); }
        Sleep(1);
    }
    return 0;
}
void ka_start_scenes(HANDLE inst) { g_self = inst; if (own_game()) worker((void *)1); else run(worker, 0); }
