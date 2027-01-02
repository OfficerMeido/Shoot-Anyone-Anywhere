/* Fix 25: the player character and the partner. The hooks (asm) share g_focus, times of the game's clock in ms (0 = never):
   0 the player character has the partner as target, 1 the last blow or taunt between the two, 2 the partner stands close, 3 the last taunt,
   4 (thread) a line for a taunt at the partner is being chosen, 5 the last taunt at the partner, 6 who was taunted last, 7 the partner began to fight,
   8 9 10 somebody busy in a club was provoked: who, when, how often, 11 who may get up to fight,
   12 the player character aimed or fired, 13 14 'Break Open' was pressed: when, at which door. */
static u64 partner_ped(void) {
    u64 m, t, r, x; u32 h;
    if (!peek(base_g + 0xA94B7A8u, &m, 8) || !m || !peek(m + 0x138, &h, 4) || !h || !peek(base_g + 0xA9EC8E8u, &t, 8) || !t) return 0;
    r = ((u64 (*)(u32))(base_g + 0x5168730u))(h);
    if (!r || !peek(r + 0x38, &x, 8) || !x) return 0;
    return ((u64 (*)(u64))(base_g + 0x4FDEC90u))(x);
}
static u64 pf_foe;     /* somebody from a scene who counts as the partner now (ka.h), 0 = nobody */
static u32 partner_clock(void) { u32 c = *(volatile u32 *)(base_g + 0xABBEF40u); return c ? c : 1; }
/* Somebody a script has put in a club plays its animation as his main task (task 0x1 in place 3 of the first manager) and gets no messages.
   A taunt at him is counted here; the second one within 60 s makes him fight (asm/partnerfight, asm/animstop). */
static void script_tick(void) {
    static u32 f, busy; static u64 at; u64 now = GetTickCount64();
    if (g_focus[3] != f) { f = g_focus[3]; at = now; busy = f != 0; }
    if (!busy || now - at < 30) return;
    busy = 0; u32 id = g_focus[6], act = 0, ty = 0, pid = 0; u64 m = 0, t = 0;
    if (!id || !g_animin || !*(volatile u32 *)g_animin) return;
    if (ht_partner > 1 && peek(ht_partner + 0x9C, &pid, 4) && pid == id) return;
    if (pf_foe > 1 && peek(pf_foe + 0x9C, &pid, 4) && pid == id) return;
    u64 c = ((__attribute__((ms_abi)) u64 (*)(u32))(base_g + 0x4DA10F0u))(id);
    if (!c || !peek(c + 0x650, &m, 8) || m < 0x10000 || !peek(m + 0x10, &act, 4) || act != 3 || !peek(m + 0x38, &t, 8) || t < 0x10000 || !peek(t + 0xD0, &ty, 4) || (ty & 0x7FF) != 1) return;
    u32 k = *(volatile u32 *)(base_g + 0xABBEF40u) | 1, n = g_focus[8] == id && k - g_focus[9] < 60000u ? g_focus[10] + 1 : 1;
    g_focus[8] = id; g_focus[9] = k; g_focus[10] = n;
}
static void partner_tick(void) {
    static u64 t1, t2, who; u64 now = GetTickCount64();
    if (!g_npp) return;
    static u64 shots; if (g_shot) { u64 c = *(volatile u64 *)(g_shot - 64); if (c != shots) { shots = c; g_focus[12] = partner_clock() | 1; } }
    script_tick();
    u64 foe = ka_foe; if (foe < 0x10000 || (int)((u32)now - ka_foe_at) > 1000) foe = 0;
    if (foe != pf_foe) {    /* the times were about the other one */
        for (int i = 0; i < g_npp; i++) *g_pp[i] = 1;
        g_focus[0] = g_focus[1] = g_focus[2] = g_focus[5] = g_focus[7] = 0; pf_foe = foe; t1 = 0;
    }
    if (now - t1 > 500) { t1 = now; who = partner_ped(); ht_partner = who; if (pf_foe) who = pf_foe; for (int i = 0; i < g_npp; i++) *g_pp[i] = who ? who : 1; }
    u32 fight = ka_fight;
    if (fight) {            /* partnerfight sees to it in the next frame */
        u32 c = partner_clock(), id = 0; if (pf_foe && peek(pf_foe + 0x9C, &id, 4) && id == fight) g_focus[1] = g_focus[7] = (c - 1u) | 1;
        g_focus[8] = fight; g_focus[9] = (c - 1600u) | 1; __sync_synchronize(); g_focus[10] = 2; ka_fight = 0;
    }
    if (now - t2 > 50) {   /* does the partner stand within 2.5 m */
        t2 = now; float a[3], c[3]; u64 me = 0;
        if (who > 0x10000 && peek(base_g + PED_RVA, &me, 8) && me && me != who && peek(me + 0x70, a, 12) && peek(who + 0x70, c, 12)) {
            float x = a[0] - c[0], y = a[1] - c[1], z = a[2] - c[2];
            if (x * x + y * y < 6.25f && z * z < 2.25f) g_focus[2] = partner_clock();
        }
    }
    if (g_focus[7]) { u32 c = partner_clock(); if (c - g_focus[7] < 60000u) g_focus[1] = c; else g_focus[7] = 0; }   /* the fight lasts 60 s; no friends until then */
}
