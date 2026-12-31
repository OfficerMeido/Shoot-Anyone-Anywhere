/* 2.3-test17: what each armed character is told and does, from asm/tasklog, firecmd, firewant, firemay, firetrig.
   One line per character every 2 s: combat state, command, firing pattern answers, trigger. */
#define TL_PEDS 128
#define TL_GUN 0x63445A0u
#define TL_COMBAT 0x665A4F0u
#define TL_MASK 8191u
typedef struct { u32 id, n; u64 seen, gun; u32 flags, type, st[4], nst, cmd[3], want[2], may[2], trig[2], pose[4], posen[4], npose, ammo, shots, dmin, dmax, anyway, nomelee, rdy[3], rdyn[3], nrdy, vet[6], vetn[6], nvet; u64 ammot, combat; } TLPED;
static u32 *tl_ring; static TLPED *tl_p;
static char tl_line[900]; static u32 tl_q;
static void tl_s(const char *s) { while (*s && tl_q < sizeof tl_line - 2) tl_line[tl_q++] = *s++; tl_line[tl_q] = 0; }
static void tl_d(long long v) { char b[24], *p = b + 23; int neg = v < 0; if (neg) v = -v; *p = 0; do { *--p = (char)('0' + v % 10); v /= 10; } while (v); if (neg) *--p = '-'; tl_s(p); }
static void tl_h(u32 v) { char b[9]; for (int i = 0; i < 8; i++) b[i] = "0123456789ABCDEF"[(v >> (28 - 4 * i)) & 15]; b[8] = 0; tl_s(b); }
static void tl_pair(const char *n, const u32 *v) { tl_s(n); tl_d(v[1]); tl_s("/"); tl_d(v[0]); }
/* test20: asked by the hooks commit (1), nostow (2), nostate (3), nomelee (4) on the game's own threads. No calls, small stack. */
#define TL_TEXT_END 0x5F40966u
typedef struct { u32 ready, kind, id, val, n, dist, from, to, how, hurt, refused, rva[14]; } TLEV;
static volatile u32 tl_gunmen[TL_PEDS], tl_fighters[TL_PEDS];   /* has been seen with a gun ready; is in a fight */
static u32 tl_rules[3], tl_want;                                /* the 'no weapons' area rules; cops_fire_inside is on */
static TLEV *tl_ev; static volatile u32 tl_nev;
/* the game's injury level of a character: 0 = fine, 6 = dead */
static u32 tl_hurt(u32 id) { const u8 *t = *(const u8 **)(tl_base + 0x7C331D8u); return !t || (id & 0x1FFFF) == 0x1FFFF ? 6 : t[id & 0x1FFFF]; }
/* does hand slot 0 or 1 hold something that takes ammunition? obj = the character's equipment */
static u32 tl_item_gun(u64 item) {
    u64 pool = *(u64 *)(tl_base + 0xABBE2E8u);
    if (!item || !pool) return 0;
    u32 h = *(u32 *)(item + 0x18), k = h & 0x1FFFF;
    if (h == 0x1FFFF || k == 0x1FFFF) return 0;
    u32 gen = (*(u32 **)(pool + 0x28))[k], mask = *(u32 *)(pool + 0x30);
    if ((gen & mask) != mask || (h & 0xFFFE0000u) != (gen & 0x7FE0000u) || !*(u64 *)pool) return 0;
    u64 ent = *(u64 *)pool + (u64)(k * *(u32 *)(pool + 8));
    u64 w = ((__attribute__((ms_abi)) u64 (*)(u32))(tl_base + 0x4EAA5A0u))(*(u32 *)(ent + 0x9C));
    return w && (*(u8 *)(w + 0x11CB) & 2) && *(unsigned short *)(w + 0x330);
}
static u32 tl_gun_in(u64 obj, u32 slot) { return slot > 1 ? 0 : tl_item_gun(*(u64 *)(obj + 0x88 + slot * 0x28 + 8)); }
/* does he stand in a 'no weapons' building himself? (his own area rules, while nobody clears them) */
static int tl_in_area(u32 id) {
    u64 rec = ((__attribute__((ms_abi)) u64 (*)(u32))(tl_base + 0x4DA6540u))(id), comp = rec ? *(u64 *)(rec + 0x1080) : 0;
    if (!comp) return 0;
    const u32 *r = (const u32 *)(comp + 0x18);
    return ((r[0] & tl_rules[0]) | (r[1] & tl_rules[1]) | (r[2] & tl_rules[2])) != 0;
}
/* A fighter with a gun of his own but nothing in his hands (he put it away after losing sight of the player): the game only draws after its
   'choose a weapon' mark is set, and nothing sets it once he is back in the shooting state. Set here every 1.5 s until he has it out. */
typedef struct { volatile u32 id, since, last, tries, asked, yes, forced, noted; } TLEMPTY;
static TLEMPTY tl_empty[256];
static volatile u32 tl_wanted;
static u32 tl_armed(u32 id) {
    u64 obj = ((__attribute__((ms_abi)) u64 (*)(u32))(tl_base + 0x50E1520u))(id);
    if (!obj) return 1;
    for (u32 s = 0; s < 2; s++) { if (tl_gun_in(obj, s)) return 1; }
    return 0;
}
static u32 tl_note(u32 kind, u32 id, u32 val, u32 dist, u32 a, u32 b, u32 c) {
    if (!tl_ev || tl_nev >= 1024) return 0;
    u32 w = __atomic_fetch_add(&tl_nev, 1, __ATOMIC_SEQ_CST); if (w >= 1024) return 0;
    TLEV *e = &tl_ev[w]; e->kind = kind; e->id = id; e->val = val; e->dist = dist; e->from = a; e->to = b; e->how = c; e->hurt = tl_hurt(id); e->refused = 0; e->n = 0;
    __atomic_store_n(&e->ready, 1, __ATOMIC_SEQ_CST); return 1;
}
/* 1 = his hands have been empty for more than 5 s: leave him to the game */
static u32 tl_gaveup(u32 id, u32 clock) { TLEMPTY *m = &tl_empty[id & 255]; return m->id == id && m->since && clock - m->since > 5000; }
static __attribute__((noinline)) void tl_redraw(u64 task, u32 id, u32 d2) {
    TLEMPTY *m = &tl_empty[id & 255]; u32 clock = *(volatile u32 *)(tl_base + 0xABBEF40u) | 1;
    if (m->id != id) { m->since = 0; m->tries = 0; m->last = 0; m->id = id; }
    if (tl_armed(id)) { if (m->since) { tl_note(7, id, clock - m->since, d2, m->tries, 0, 0); m->since = 0; m->tries = 0; } return; }
    if (tl_hurt(id) > 2) return;
    if (!m->since) { m->last = 0; m->tries = 0; m->asked = m->yes = m->forced = m->noted = 0; m->since = clock; }
    if (m->last && clock - m->last < (m->tries < 10 ? 1500u : 5000u)) return;
    m->last = clock; m->tries++;
    volatile u64 *f = (volatile u64 *)(task + 0x9F8);
    if (m->tries <= 6 || !(m->tries % 10)) {
        u32 may = ((__attribute__((ms_abi)) u32 (*)(u64))(tl_base + 0xA398D0u))(task) & 255;
        u32 rem = ((__attribute__((ms_abi)) u32 (*)(u32, u32))(tl_base + 0x5430E70u))(id, 0x1A) & 255;
        tl_note(6, id, (*(u32 *)(task + 0xD0) >> 18) & 127, d2, (u32)*f, m->asked << 16 | (m->yes & 255) << 8 | (m->forced & 255), may | rem << 8 | (u32)*(u8 *)(task + 0xA43) << 16);
    }
    *f |= 1ull << 27;
}
/* 'may this character equip this weapon' 0xA48530 for everyone but the player. A fighter with empty hands may take a gun he owns. */
static __attribute__((ms_abi)) u32 tl_equip(u64 ped, u64 wi, u64 opt, u64 orig) {
    u32 r = ((__attribute__((ms_abi)) u32 (*)(u64, u64, u64))orig)(ped, wi, opt);
    if (!ped || !wi) return r;
    u32 id = *(u32 *)(ped + 0x9C); TLEMPTY *m = &tl_empty[id & 255];
    if (!m->since || m->id != id || !tl_want) return r;
    m->asked++;
    if (r & 255) { m->yes++; return r; }
    u64 inv = ((__attribute__((ms_abi)) u64 (*)(u32))(tl_base + 0x50E1520u))(id);
    if (!inv || tl_hurt(id) > 2) return r;
    u64 *slot = ((__attribute__((ms_abi)) u64 *(*)(u64, u64, u64, u32))(tl_base + 0xA1BB10u))(inv + 0x58, *(u64 *)(wi + 0x20), *(u64 *)(wi + 0x28), 1);
    if (!slot || !*slot || !tl_item_gun(*slot)) return r;
    m->forced++;
    u32 clock = *(volatile u32 *)(tl_base + 0xABBEF40u) | 1;
    if (!m->noted || clock - m->noted > 1400) { m->noted = clock;
        u32 last = ((__attribute__((ms_abi)) u32 (*)(u64, u64, u64))(tl_base + 0x1466850u))(ped, *(u64 *)(wi + 0x78), opt) & 255;
        tl_note(8, id, last, 0, *(u32 *)opt, *(u32 *)(opt + 4), *(u32 *)(opt + 8)); }
    return 1;
}
static __attribute__((ms_abi)) u32 tl_hook(u32 kind, u64 a, u64 b, u64 *sp) {
    u64 ped = 0, player = tl_base ? *(volatile u64 *)(tl_base + PED_RVA) : 0;
    if (!a || !player) return 0;
    if (kind >= 3) ped = *(u64 *)(a + 0x10);
    else { u64 o = *(u64 *)(kind == 2 ? a + 0x10 : a); if (o) ped = *(u64 *)(o + 8) & ~15ull; }
    if (!ped || ped == player || *(u8 *)(ped + 0x30) != 3) return 0;
    if (kind == 3 && (u32)b != 8) return 0;
    if (!tl_want) return 0;
    u32 id = *(u32 *)(ped + 0x9C), k = 0;
    /* a gun leaving the hands: anyone in a fight; the other questions: those who have used their gun */
    volatile u32 *who = kind == 1 || kind == 5 ? tl_fighters : tl_gunmen;
    for (; k < TL_PEDS; k++) if (who[k] == id) break;
    if (k == TL_PEDS || !id) return 0;
    const float *p = *(const float **)(ped + 0xF0), *q = *(const float **)(player + 0xF0);
    if (!p || !q) return 0;
    float x = p[0] - q[0], y = p[1] - q[1], z = p[2] - q[2], d2 = x * x + y * y + z * z;
    if (!(d2 < 3600.0f)) return 0;
    if (!*(volatile u32 *)(tl_ring + 1) && !tl_in_area(id)) return 0;
    if (kind == 5) { if (tl_wanted) tl_redraw(a, id, (u32)d2); return 0; }
    if (kind >= 3 && tl_gaveup(id, *(volatile u32 *)(tl_base + 0xABBEF40u))) return 0;
    if (kind == 4) { u32 w = __atomic_fetch_add((volatile u32 *)tl_ring, 1, __ATOMIC_SEQ_CST) & TL_MASK; u32 *e = tl_ring + 16 + w * 8; e[0] = 11; e[1] = 1; e[2] = id; return 1; }
    static volatile u32 last[2][256];   /* the same refusal is written down once a second per character */
    u32 clock = *(volatile u32 *)(tl_base + 0xABBEF40u), skip = 0;
    if (kind != 1) { volatile u32 *l = &last[kind - 2][id & 255]; if (*l && clock - *l < 1000) skip = 1; else *l = clock; }
    /* kind 1, a list of moves (0x48 bytes each): +0x20 = from slot, +0x2C = to slot (-1 = none), +0x40 = 0 kept, 1 or 2 given up.
       Slots 0, 1, 14-17 are the hands. A gun leaving the hands with nothing coming in is refused while he can still fight. */
    u32 refuse = 0, from = 0xFFFFFFFF, to = 0xFFFFFFFF, how = 0;
    if (kind == 1) {
        u32 nm = *(u32 *)(b + 0x34), in = 0; u64 m = *(u64 *)(b + 0x38);
        if (!m || nm > 32) nm = 0;
        for (u32 i = 0; i < nm; i++, m += 0x48) {
            u32 f = *(u32 *)(m + 0x20), t = *(u32 *)(m + 0x2C);
            if (t < 18 && (0x3C003u >> t & 1)) in = 1;
            else if (f < 18 && (0x3C003u >> f & 1) && tl_gun_in(*(u64 *)a, f)) refuse = 1;
            if (!i || refuse) { from = f; to = t; how = *(u32 *)(m + 0x40); }
        }
        if (in || tl_hurt(id) > 2) refuse = 0;
        if (refuse) { static volatile u32 last1[256]; volatile u32 *l = &last1[id & 255]; if (*l && clock - *l < 1000) skip = 1; else *l = clock; }
    }
    if (!skip && tl_ev && tl_nev < 1024) {
        u32 w = __atomic_fetch_add(&tl_nev, 1, __ATOMIC_SEQ_CST);
        if (w < 1024) {
            TLEV *e = &tl_ev[w];
            e->kind = kind; e->id = id; e->from = from; e->to = to; e->how = how; e->hurt = tl_hurt(id); e->refused = refuse; e->dist = (u32)d2; e->n = 0;
            e->val = kind == 1 ? *(u32 *)(b + 0x34) : kind == 2 ? *(u32 *)b : (*(u32 *)(a + 0xD0) >> 18) & 127;
            u64 *end, *s = sp; __asm__ volatile("movq %%gs:8, %0" : "=r"(end));
            for (u32 i = 0; i < 1024 && s < end && e->n < 14; i++, s++) {
                u64 r = *s - tl_base;
                if (r < 0x1010 || r >= TL_TEXT_END) continue;
                const u8 *c = (const u8 *)*s;
                if (c[-5] == 0xE8 || (c[-6] == 0xFF && c[-5] == 0x90) || (c[-3] == 0xFF && (c[-2] & 0xF8) == 0x50) || (c[-2] == 0xFF && (c[-1] & 0xF8) == 0xD0)) e->rva[e->n++] = (u32)r;
            }
            __atomic_store_n(&e->ready, 1, __ATOMIC_SEQ_CST);
        }
    }
    if (kind == 1) return refuse;
    if (kind == 2) return 0;   /* 'put all away' ends in kind 1 */
    /* melee state: from a shooting state he stays there; from another state he goes on to aiming (4) */
    u32 cur = (*(u32 *)(a + 0xD0) >> 18) & 127;
    return cur == 4 || cur == 20 ? 1 : 2;
}
static void tl_tick(u64 t0, int inside) {
    static u32 evrd;
    static u32 rd, lines, lost, told; static u64 next; static int on, force;
    if (!on) {
        on = -1;
        force = GetPrivateProfileIntW(L"WeaponsAnywhere", L"cops_fire_inside", 1, g_ini) != 0;
        if (g_ntl && (force || GetPrivateProfileIntW(L"WeaponsAnywhere", L"task_log", 0, g_ini))) {
            tl_ring = VirtualAlloc(0, 64 + (TL_MASK + 1) * 32, 0x3000, 4);
            tl_p = VirtualAlloc(0, sizeof(TLPED) * TL_PEDS, 0x3000, 4);
            tl_ev = VirtualAlloc(0, sizeof(TLEV) * 1024, 0x3000, 4);
            if (tl_ring && tl_p) { *(volatile u64 *)(tl_ring + 4) = (u64)tl_hook; for (int i = 0; i < g_ntl; i++) *(volatile u64 *)g_tl[i] = (u64)tl_ring; on = 1; }
        }
        logs("  cops_fire_inside = "); logd((u64)force); logs(force && on != 1 ? " (could not start)\r\n" : "\r\n");
    }
    if (tl_force) *(volatile u32 *)(tl_force - 40) = (u32)(force && inside);
    if (g_equip) *(volatile u64 *)(g_equip - 344) = on > 0 && force ? (u64)tl_equip : 0;
    if (on < 0) return;
    *(volatile u32 *)(tl_ring + 1) = (u32)(force && inside); tl_want = (u32)force;
    u64 now = GetTickCount64();
    u32 w = *(volatile u32 *)tl_ring;
    w = w > 16 ? w - 16 : 0;   /* the newest entries may still be being written */
    if (w - rd > TL_MASK - 100) { u32 k = w - rd - (TL_MASK - 100); lost += k; rd += k; }
    for (; rd != w; rd++) {
        const u32 *e = tl_ring + 16 + (rd & TL_MASK) * 8;
        u32 c = e[0], v = e[1], id = e[2];
        TLPED *p = 0, *old = tl_p;
        for (int i = 0; i < TL_PEDS; i++) { if (tl_p[i].seen && tl_p[i].id == id) { p = &tl_p[i]; break; } if (tl_p[i].seen < old->seen) old = &tl_p[i]; }
        if (!p) { p = old; memset(p, 0, sizeof *p); p->id = id; p->ammo = 0xFFFFFFFF; }
        p->seen = now;
        if (c == TL_GUN) p->gun = now;
        else if (c == TL_COMBAT) { p->combat = now;
            u32 s = (v >> 18) & 127, k = 0;
            for (; k < p->nst; k++) if (p->st[k] == s) break;
            if (k == p->nst && k < 4) p->st[p->nst++] = s;
        }
        else if (c == 1) p->flags = v;
        else if (c == 2) p->type = v;
        else if (c == 3) p->want[v != 0]++;
        else if (c == 4) p->may[v != 0]++;
        else if (c == 5) p->trig[v != 0]++;
        else if (c == 6) p->cmd[v < 3 ? v : 0]++;
        else if (c == 7) {
            u32 k = 0;
            for (; k < p->npose; k++) if (p->pose[k] == v) break;
            if (k == p->npose) { if (k == 4) k = 3; else p->npose++; p->pose[k] = v; p->posen[k] = 0; }
            p->posen[k]++;
        }
        else if (c == 8) { p->ammot = now; if (p->ammo != 0xFFFFFFFF && v < p->ammo && p->ammo - v < 100) p->shots += p->ammo - v; p->ammo = v; }
        else if (c == 9) { if (!p->dmax || v < p->dmin) p->dmin = v; if (v > p->dmax) p->dmax = v; }
        else if (c == 10) p->anyway++;
        else if (c == 11) p->nomelee++;
        else if (c == 14) {
            u32 k = 0;
            for (; k < p->nvet; k++) if (p->vet[k] == v) break;
            if (k == p->nvet) { if (k == 6) k = 5; else p->nvet++; p->vet[k] = v; p->vetn[k] = 0; }
            p->vetn[k]++;
        }
        else if (c == 12) {
            u32 k = 0;
            for (; k < p->nrdy; k++) if (p->rdy[k] == v) break;
            if (k == p->nrdy) { if (k == 3) k = 2; else p->nrdy++; p->rdy[k] = v; p->rdyn[k] = 0; }
            p->rdyn[k]++;
        }
    }
    { u64 pl = *(volatile u64 *)(tl_base + PED_RVA), q = pl ? ((__attribute__((ms_abi)) u64 (*)(u64))(tl_base + 0x53C150u))(pl) : 0; tl_wanted = q ? *(u32 *)(q + 0x5F2C) : 0; }
    for (int i = 0; i < TL_PEDS; i++) tl_gunmen[i] = tl_p[i].seen && tl_p[i].ammot && now - tl_p[i].combat < 10000 ? tl_p[i].id : 0;
    for (int i = 0; i < TL_PEDS; i++) tl_fighters[i] = tl_p[i].seen && tl_p[i].combat && now - tl_p[i].combat < (tl_wanted ? 60000u : 10000u) ? tl_p[i].id : 0;
    for (; tl_ev && evrd < 1024 && evrd < tl_nev && tl_ev[evrd].ready; evrd++) {
        TLEV *e = &tl_ev[evrd]; tl_q = 0;
        tl_s(e->kind >= 6 ? "G " : "W "); tl_d((long long)((now - t0) / 1000)); tl_s(" "); tl_h(e->id);
        if (e->kind == 6) { tl_s(" EMPTY HANDS, asked to draw; state "); tl_d(e->val); tl_s(" may change weapon "); tl_d(e->how & 255); tl_s(" disarmed "); tl_d(e->how >> 8 & 255); tl_s(" busy "); tl_d(e->how >> 16); tl_s(" marks "); tl_h(e->from); tl_s(" weapons asked "); tl_d(e->to >> 16); tl_s(" yes "); tl_d(e->to >> 8 & 255); tl_s(" made yes "); tl_d(e->to & 255); tl_s(" injury "); tl_d(e->hurt); tl_s(" dist2 "); tl_d(e->dist); }
        else if (e->kind == 8) { tl_s(" the game said NO to his own gun, now yes; last check says "); tl_d(e->val); tl_s(" options "); tl_h(e->from); tl_s(" "); tl_h(e->to); tl_s(" "); tl_h(e->how); }
        else if (e->kind == 7) { tl_s(" HAS HIS GUN OUT again after ms "); tl_d(e->val); tl_s(" asked times "); tl_d(e->from); tl_s(" dist2 "); tl_d(e->dist); }
        if (e->kind >= 6) { tl_s("\r\n"); if (g_detail) logs(tl_line); continue; }
        tl_s(e->kind == 1 ? " weapon change, moves " : e->kind == 2 ? " put all away asked, type " : " MELEE STATE refused, was in state "); tl_d(e->val);
        if (e->kind == 1) { tl_s(" slot "); tl_d((int)e->from); tl_s(" -> "); tl_d((int)e->to); tl_s(" how "); tl_d(e->how); tl_s(e->refused ? " REFUSED" : " let go"); }
        tl_s(" injury "); tl_d(e->hurt); tl_s(" dist2 "); tl_d(e->dist); tl_s(" from:");
        for (u32 k = 0; k < e->n; k++) { tl_s(" "); tl_h(e->rva[k]); }
        tl_s("\r\n"); if (g_detail) logs(tl_line);
    }
    if (now < next) return;
    next = now + 2000;
    if (g_detail && lost != told) { told = lost; logs("fire log: entries missed "); logd(lost); logs("\r\n"); }
    for (int i = 0; i < TL_PEDS; i++) {
        TLPED *p = &tl_p[i];
        if (!p->seen) continue;
        if ((now - p->gun < 3000 || (tl_gunmen[i] && now - p->seen < 3000)) && g_detail && lines < 6000) {
            lines++; tl_q = 0;
            tl_s("F "); tl_d((long long)((now - t0) / 1000)); tl_s(inside ? " in " : " out "); tl_h(p->id);
            if (now - p->gun >= 3000) tl_s(" GUN NOT IN USE"); tl_s(" SHOTS "); tl_d(p->shots); tl_s(" distance "); if (p->dmax && p->dmin < 100000) { tl_d(p->dmin / 10); tl_s("-"); tl_d(p->dmax < 100000 ? p->dmax / 10 : 9999); } else tl_s("?");
            tl_s(" combat state");
            for (u32 k = 0; k < p->nst; k++) { tl_s(k ? "," : " "); tl_d(p->st[k]); }
            tl_s(" | told: aim "); tl_d(p->cmd[0]); tl_s(" fire "); tl_d(p->cmd[1]); tl_s(" forced "); tl_d(p->cmd[2]);
            tl_s(" | gun mode "); tl_d((int)p->type); tl_s(" flags "); tl_h(p->flags);
            tl_pair(" | yes/no: pattern wants ", p->want); tl_pair(" may fire ", p->may); tl_pair(" trigger ", p->trig);
            tl_s(" asked anyway "); tl_d(p->anyway); tl_s(" melee refused "); tl_d(p->nomelee); tl_s(" | fire step:");
            for (u32 k = 0; k < p->nrdy; k++) { tl_s(" "); tl_h(p->rdy[k]); tl_s("x"); tl_d(p->rdyn[k]); } tl_s(" | fire stopped by:");
            for (u32 k = 0; k < p->nvet; k++) { tl_s(" "); tl_h(p->vet[k]); tl_s("x"); tl_d(p->vetn[k]); } tl_s(" | pose/fire/aim:");
            for (u32 k = 0; k < p->npose; k++) { tl_s(" "); tl_d(p->pose[k] & 255); tl_s("/"); tl_d(p->pose[k] >> 8 & 255); tl_s("/"); tl_d(p->pose[k] >> 16 & 255); tl_s("x"); tl_d(p->posen[k]); }
            tl_s("\r\n"); logs(tl_line);
        }
        p->npose = 0; p->nomelee = 0; p->nrdy = 0; p->nvet = 0; p->shots = 0; p->dmin = p->dmax = 0; p->anyway = 0;
        p->nst = 0; p->cmd[0] = p->cmd[1] = p->cmd[2] = 0;
        p->want[0] = p->want[1] = p->may[0] = p->may[1] = p->trig[0] = p->trig[1] = 0;
    }
}
