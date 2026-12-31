/* 2.3, fix 24: tough mission characters. Only hits by the player on a mission character are touched.
   Protected ones: 0x128F700 marks a hit 'show it, but no damage' (result + 0xA bit 4, hit + 0x18 bit 30: the calculator then answers 0);
   ht_calc takes both marks off for the player's bullets on a mission character (kill_protected).
   Mission character: origin (ped + 0xE8 bits 18-21) 6 or 7 (1-5 = made by the game itself: street, traffic, patrol, scenario), or his
   worst allowed injury is below death. mission_only = 0 in the ini: every character.
   The game's calculator 0x3BA4E60 turns the weapon's damage (hit + 0x70 before, kept by asm/hitbase) into the final one with the body
   part, the victim's own resistance table and a factor that makes quick follow-up bullets weaker (0x19D47A0).
   hit + 0x40 = distance in m. Kind of damage 0x52F70D0: 2 = melee, 4 = bullet (5 = other bullets).
   result + 9 bit 3 = head hit.
   Health block = *(component + 0x20) + 0x68: +0x38 most, +0x40 now. *(component + 0x20) + 0xB4 = worst injury allowed (6 = death). */
typedef struct { u32 id, clock, hits, down, seen; float sum; } HTPED;
typedef struct { volatile u32 ready; u32 id, hits, limit, hurt, clock, origin, touched, down, gate, kind, head, weapon, flags; float dist, base, raw, dealt, soaked, before, most, sum, after; } HTEV;
#define HT_EV 256
static u64 ht_base; static float ht_normal = 150.0f; static int ht_log, ht_head = 1, ht_mission = 1, ht_prot;   /* ht_prot 1: check 3 only (2.3-test27: refused 24 of 24 bullets on a mission character), 2: all three */
static struct { volatile u64 key; volatile float dmg; u32 pad; } __attribute__((aligned(16))) ht_tab[64];
static volatile u64 ht_partner; static HTPED ht_ped[256]; static HTEV ht_ev[HT_EV]; static volatile u32 ht_n;
static u64 ht_health(u64 ped) {   /* the data of the health component, or 0 */
    u64 c = ((__attribute__((ms_abi)) u64 (*)(u32))(ht_base + 0x4DB7B80u))(*(u32 *)(ped + 0x9C));
    return c ? *(u64 *)(c + 0x20) : 0;
}
static u32 ht_hurt(u32 id) { const u8 *t = *(const u8 **)(ht_base + 0x7C331D8u); return !t || (id & 0x1FFFF) == 0x1FFFF ? 6 : t[id & 0x1FFFF]; }
/* returns 0, or what post needs: bit 0 set, bits 1-3 the old limit, bits 8.. log entry + 1 */
static __attribute__((ms_abi)) u64 ht_pre(u64 hit, u64 victim, u64 attacker, u64 result) {
    u64 player = *(volatile u64 *)(ht_base + PED_RVA);
    if (!player || attacker != player || !victim || victim == player || *(u8 *)(victim + 0x30) != 3) return 0;
    float raw = *(float *)(hit + 0x70);
    if (raw == 0.0f && !ht_prot && !ht_log) return 0;
    if (!(raw >= 0.0f) || !(raw < 100000.0f)) return 0;
    u32 id = *(u32 *)(victim + 0x9C), clock = *(volatile u32 *)(ht_base + 0xABBEF40u), hurt = ht_hurt(id);
    u64 h = ht_health(victim), hb = h ? *(u64 *)(h + 0x68) : 0;
    if (!hb || hurt >= 6) return 0;
    float most = *(float *)(hb + 0x38), now = *(float *)(hb + 0x40), soaked = result ? *(float *)(result + 0x14) : 0.0f, dealt = raw;
    if (!(soaked > 0.0f) || !(soaked < 100000.0f)) soaked = 0.0f;
    u64 flags = *(u64 *)(hit + 0x10);
    u32 kind = ((__attribute__((ms_abi)) u32 (*)(u32, u32, u32, u64))(ht_base + 0x52F70D0u))(*(u32 *)(hit + 0x78), *(u32 *)(hit + 0x7C), 0, flags);
    u32 head = result ? *(u8 *)(result + 9) >> 3 & 1 : 0;
    float base = 0.0f; u32 slot = (u32)hit >> 4 & 63;
    if (ht_tab[slot].key == hit) { base = ht_tab[slot].dmg; ht_tab[slot].key = 0; }
    if (!(base > 0.0f) || !(base < 2000.0f)) base = 0.0f;
    u32 limit = *(u32 *)(h + 0xB4), origin = *(u32 *)(victim + 0xE8) >> 18 & 15; u64 r = 0;
    u32 touch = !ht_mission || origin == 6 || origin == 7 || (limit > 0 && limit < 6);
    if (raw == 0.0f && !(touch && kind == 4 && base > 0.0f) && !ht_log) return 0;
    if (raw == 0.0f && kind != 4) touch = 0;   /* only written down */
    HTPED *p = &ht_ped[id & 255];
    if (p->id != id || clock - p->clock > 120000) { p->id = 0; p->sum = 0.0f; p->hits = 0; p->down = 0; p->seen = hurt; p->id = id; }
    if (hurt >= 3) p->down = 1;
    if (touch && kind == 4 && base > dealt) dealt = base;   /* a bullet does at least what the weapon does */
    float full = dealt, normal = most > 1.0f && most < ht_normal ? most : ht_normal;
    p->clock = clock; p->hits++;
    if (touch && most > ht_normal * 1.1f && most < 1000000.0f) dealt = full * (most / ht_normal);
    /* a normal character is dead after his health in damage, healing or not; allow a third more for hits on arms and legs, then this hit is the last one */
    if (touch && ((kind == 4 && head && ht_head) || p->sum + full >= normal) && now > 0.0f && now < 1000000.0f && dealt < now + soaked + 1.0f) dealt = now + soaked + 1.0f;
    p->sum += full;
    if (limit > 0 && limit < 6) { *(u32 *)(h + 0xB4) = 6; r = 1 | (u64)limit << 1; }
    if (dealt != raw) *(float *)(hit + 0x70) = dealt;
    if (ht_log && ht_n < 100000) {
        u32 k = __atomic_fetch_add(&ht_n, 1, __ATOMIC_SEQ_CST); HTEV *e = &ht_ev[k & (HT_EV - 1)];
        e->ready = 0; e->id = id; e->hits = p->hits; e->limit = limit; e->origin = origin; e->touched = touch; e->down = p->down; e->gate = 0; e->hurt = hurt; e->clock = clock;
        e->kind = kind; e->head = head; e->weapon = *(u32 *)(hit + 0x7C); e->flags = (u32)flags; e->base = base; e->dist = *(float *)(hit + 0x40);
        e->raw = raw; e->dealt = dealt; e->soaked = soaked; e->before = now; e->most = most; e->sum = p->sum; e->after = now;
        r |= (u64)(k + 1) << 8;
    }
    return r;
}
/* the checks that throw a hit away: 0x5415F0 'can be damaged' (no = 0), 0xFAFFE0 'does not feel this kind' (no = 1), 0x26CF4A0 'may this one be hurt' (no = 0) */
static __attribute__((ms_abi)) u32 ht_gate(u64 hit, u64 back, u32 ans) {
    u32 at = (u32)(back - ht_base), which = at == 0x172B7CC ? 1 : at == 0x172B81A ? 2 : 3, no = which == 2 ? ans != 0 : ans == 0;
    if (!no) return ans;
    u64 victim = *(u64 *)(hit + 0x20), player = *(volatile u64 *)(ht_base + PED_RVA);
    if (!player || !victim || victim == player || *(u8 *)(victim + 0x30) != 3) return ans;
    if (((__attribute__((ms_abi)) u64 (*)(u32))(ht_base + 0x167EE90u))(*(u32 *)(hit + 0x64)) != player) return ans;
    u32 id = *(u32 *)(victim + 0x9C), origin = *(u32 *)(victim + 0xE8) >> 18 & 15, hurt = ht_hurt(id), lift = 0;
    if (hurt >= 6) return ans;
    u32 kind = ((__attribute__((ms_abi)) u32 (*)(u32, u32, u32, u64))(ht_base + 0x52F70D0u))(*(u32 *)(hit + 0x78), *(u32 *)(hit + 0x7C), 0, *(u64 *)(hit + 0x10));
    if ((ht_prot >= 2 || (ht_prot == 1 && which == 3)) && kind == 4 && (!ht_mission || origin == 6 || origin == 7)) { lift = 1; ans = which == 2 ? 0 : 1; }
    if (which == 3 && kind != 4 && ht_partner > 1 && victim == ht_partner) { lift = 1; ans = 1; }   /* 1.5: the player character's blows count on the partner too */
    if (ht_log && ht_n < 100000) {
        u32 k = __atomic_fetch_add(&ht_n, 1, __ATOMIC_SEQ_CST); HTEV *e = &ht_ev[k & (HT_EV - 1)];
        e->ready = 0; e->id = id; e->origin = origin; e->hurt = hurt; e->gate = which; e->touched = lift; e->kind = kind; e->weapon = *(u32 *)(hit + 0x7C);
        __atomic_store_n(&e->ready, 1, __ATOMIC_SEQ_CST);
    }
    return ans;
}
/* right before the damage calculator */
static __attribute__((ms_abi)) void ht_calc(u64 hit, u64 victim, u64 attacker, u64 result) {
    u64 player = *(volatile u64 *)(ht_base + PED_RVA);
    if (ht_prot < 1 || !result || !player || attacker != player || !victim || victim == player || *(u8 *)(victim + 0x30) != 3) return;
    u32 id = *(u32 *)(victim + 0x9C), origin = *(u32 *)(victim + 0xE8) >> 18 & 15, hurt = ht_hurt(id);
    int mate = ht_partner > 1 && victim == ht_partner;
    if (hurt >= 6 || (ht_mission && origin != 6 && origin != 7 && !mate)) return;
    u32 marks = (*(u8 *)(result + 0xA) >> 4 & 1) | (*(u32 *)(hit + 0x18) >> 30 & 1) << 1;
    if (!marks) return;
    if (((__attribute__((ms_abi)) u32 (*)(u32, u32, u32, u64))(ht_base + 0x52F70D0u))(*(u32 *)(hit + 0x78), *(u32 *)(hit + 0x7C), 0, *(u64 *)(hit + 0x10)) != 4 && !mate) return;
    *(u8 *)(result + 0xA) &= (u8)~0x10u; *(u32 *)(hit + 0x18) &= ~0x40000000u;
    if (ht_log && ht_n < 100000) {
        u32 k = __atomic_fetch_add(&ht_n, 1, __ATOMIC_SEQ_CST); HTEV *e = &ht_ev[k & (HT_EV - 1)];
        e->ready = 0; e->id = id; e->origin = origin; e->hurt = hurt; e->gate = 3 + marks; e->touched = 1; e->kind = 4; e->weapon = *(u32 *)(hit + 0x7C);
        __atomic_store_n(&e->ready, 1, __ATOMIC_SEQ_CST);
    }
}
static __attribute__((ms_abi)) void ht_post(u64 hit, u64 r) {
    if (!r) return;
    u64 victim = *(u64 *)(hit + 0x20), h = victim ? ht_health(victim) : 0;
    if ((r & 1) && h && *(u32 *)(h + 0xB4) == 6 && ht_hurt(*(u32 *)(victim + 0x9C)) < 5 && *(u64 *)(h + 0x68) && *(float *)(*(u64 *)(h + 0x68) + 0x40) > 0.0f) *(u32 *)(h + 0xB4) = (u32)(r >> 1) & 7;
    if (r >> 8) {
        HTEV *e = &ht_ev[((u32)(r >> 8) - 1) & (HT_EV - 1)];
        if (h && *(u64 *)(h + 0x68)) e->after = *(float *)(*(u64 *)(h + 0x68) + 0x40);
        __atomic_store_n(&e->ready, 1, __ATOMIC_SEQ_CST);
    }
}
static void ht_f(const char *n, float v) { logs(n); if (v < 0) { logs("-"); v = -v; } if (!(v < 1000000.0f)) { logs("?"); return; } logd((u64)(v + 0.5f)); }
static void ht_tick(void) {
    static u32 rd, lines;
    for (u32 i = 0; i < 256; i++) {   /* what becomes of everyone you hit, for 2 minutes */
        HTPED *p = &ht_ped[i]; u32 id = p->id;
        if (!id || *(volatile u32 *)(ht_base + 0xABBEF40u) - p->clock > 120000) continue;
        u32 now = ht_hurt(id), was = p->seen;
        if (now == was) continue;
        p->seen = now; if (now >= 3 && now < 6) p->down = 1;
        if (lines++ < 3000) { logs("NPC "); logx(id); logs(" injury "); logd(was); logs(" -> "); logd(now); logs(now >= 6 ? " (dead)\r\n" : was >= 3 && now < 3 ? " (got back up)\r\n" : now >= 3 && was < 3 ? " (on the ground)\r\n" : "\r\n"); }
    }
    u32 n = ht_n;
    if (n - rd > HT_EV - 32) rd = n - (HT_EV - 32);
    for (; rd != n; rd++) {
        HTEV *e = &ht_ev[rd & (HT_EV - 1)];
        if (!e->ready) { if (n - rd < 64) break; continue; }
        if (lines++ > 3000) continue;
        if (e->gate) {
            logs("REFUSED "); logx(e->id); logs(" (origin "); logd(e->origin); if (e->gate > 3) logs(") marked no damage "); else logs(") by check "); logd(e->gate > 3 ? e->gate - 3 : e->gate); logs(e->touched ? " (lifted)" : ""); logs(" kind "); logd(e->kind); logs(" weapon "); logx(e->weapon); logs(" injury "); logd(e->hurt); logs("\r\n");
            e->ready = 0; continue;
        }
        logs("HIT "); logx(e->id); logs(e->origin == 6 || e->origin == 7 ? " MISSION" : " other"); logs(" (origin "); logd(e->origin); logs(e->touched ? ") changed" : ") as the game"); logs(e->down ? " was-down no " : " no "); logd(e->hits); logs(e->kind == 4 ? " bullet" : e->kind == 2 ? " melee" : " kind "); if (e->kind != 4 && e->kind != 2) logd(e->kind); logs(e->head ? " HEAD" : " body"); logs(" weapon "); logx(e->weapon); logs(" flags "); logx(e->flags); ht_f(" distance ", e->dist); ht_f(" weapon damage ", e->base); ht_f(" game made it ", e->raw); ht_f(" mod made it ", e->dealt); ht_f(" soaked up ", e->soaked);
        ht_f(" | health ", e->before); ht_f(" of ", e->most); ht_f(" -> ", e->after); ht_f(" | total so far ", e->sum); logs(" worst injury allowed "); logd(e->limit); logs(" injury "); logd(e->hurt); logs("\r\n");
        e->ready = 0;
    }
}
