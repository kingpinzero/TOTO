/* TOTO - extended draw distance (Rally de Africa, SLPS-01601).
 *
 * The track renderer (func 80022FEC) asks 80022098(a0, pos, dir, i, &obj,
 * &flag, &first, &last) for the i-th visibility entry of the camera's track
 * position. The precomputed lists (PVS) name ranges of polygons of the
 * course TMD objects; every position only lists what the PS1 could afford,
 * so distant scenery builds up piece by piece while you approach it.
 *
 * This override returns the original list unchanged first, then appends the
 * polygon ranges of the positions ahead that are not already listed. The
 * caller stops on its own when the packet buffer is nearly full, so the
 * appended entries are the first to go and nothing near is ever lost.
 *
 * PVS layout (RAM, per track), per game profile below:
 *   base table   int16 per sub-list, two sub-lists per position block
 *                (pos/4); index 2*blk+1 is the forward view
 *   entry lists  *list_ptr int16: [header] then {obj, flag, first, last}...
 *                terminated by obj == -1
 *   object base  int16 added to obj (direct, or through a pointer + 6)
 * Other tables (a0 != 0, dir == 0) are passed to the original unchanged.
 * Rally de Europe (SLPS-02679) has the same enumerator at another address.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpu_state.h"
#include "mod_plugins.h"

#define PKG     "toto.enhancement.draw-distance"
#define FEATURE "draw-distance"
#define PLUGIN  "toto.drawdistance"

typedef struct PvsProfile {
    uint32_t func, base_tab, list_ptr;
    uint32_t obj_base;       /* int16 address, or pointer when obj_base_ptr */
    int obj_base_ptr;        /* 1: obj base = *(int16*)(*(u32*)obj_base + 6) */
    uint32_t guard[16];
} PvsProfile;

static const PvsProfile kProfiles[2] = {
    { /* Rally de Africa (SLPS-01601) */
      0x80022098u, 0x800A485Cu, 0x800C7818u, 0x800CEEB4u, 0,
      { 0x8FA90010u, 0x8FAA0014u, 0x8FAB0018u, 0x8FAC001Cu, 0x10C0005Bu, 0x00000000u, 0x04A10002u, 0x00A01021u,
        0x24A20003u, 0x00021083u, 0x1480002Bu, 0x00022840u, 0x2408FFFFu, 0x14C80003u, 0x00051040u, 0x24A50001u } },
    { /* Rally de Europe (SLPS-02679) */
      0x80021994u, 0x800A1C40u, 0x8010EAA8u, 0x8011053Cu, 1,
      { 0x8FA90010u, 0x8FAA0014u, 0x8FAB0018u, 0x8FAC001Cu, 0x10C00057u, 0x00000000u, 0x04A10002u, 0x00A01021u,
        0x24A20003u, 0x00021083u, 0x14800029u, 0x00022840u, 0x2408FFFFu, 0x14C80002u, 0x3C03800Au, 0x24A50001u } },
};
static const PvsProfile* P = &kProfiles[0];   /* set by the override that fires */
#define PVS_BASE_TAB  (P->base_tab)
#define PVS_LIST_PTR  (P->list_ptr)

#define MAX_ENTRIES   2048
#define MAX_SUBLISTS  4096

typedef struct { int16_t obj, flag, first, last; } PvsEntry;

static int s_ahead;                    /* position blocks added ahead, 0 = stock */
static int s_behind;
static PvsEntry s_out[MAX_ENTRIES];
static int s_stock_n;
static int s_out_n;
static uint32_t s_key_list; static int s_key_pos = -1, s_key_valid;
static uint32_t s_tab_list; static int s_tab_sublists;   /* cached table length */

static int16_t rd16(uint32_t a) { return (int16_t)psx_mod_read_half(a); }
static int16_t obj_base(void) {
    if (!P->obj_base_ptr) return rd16(P->obj_base);
    uint32_t p = psx_mod_read_word(P->obj_base);
    return (p >= 0x80000000u && p < 0x80200000u) ? rd16(p + 6u) : 0;
}

/* Number of sub-lists in the base table: offsets grow monotonically. */
static int table_sublists(uint32_t list) {
    /* Recomputed on every build (a few hundred reads): the next track may
     * load its tables at the same addresses. */
    int prev = -1, n = 0;
    for (n = 0; n < MAX_SUBLISTS; n++) {
        int v = rd16(PVS_BASE_TAB + 2u * (uint32_t)n);
        if (v < prev || v < 0) break;
        prev = v;
    }
    s_tab_list = list; s_tab_sublists = n & ~1;
    return s_tab_sublists;
}

/* Remove [first,last] parts already covered for obj, append the rest. */
static void add_range(int16_t obj, int16_t flag, int first, int last, int orig_n) {
    /* work list of pending sub-ranges (small, polygon ranges rarely split) */
    int lo[64], hi[64], n = 1;
    lo[0] = first; hi[0] = last;
    for (int e = 0; e < s_out_n && n > 0; e++) {
        if (s_out[e].obj != obj) continue;
        int a = s_out[e].first, b = s_out[e].last;
        int m = 0, nlo[64], nhi[64];
        for (int k = 0; k < n; k++) {
            if (hi[k] < a || lo[k] > b) { if (m < 64) { nlo[m] = lo[k]; nhi[m] = hi[k]; m++; } continue; }
            if (lo[k] < a && m < 64) { nlo[m] = lo[k]; nhi[m] = a - 1; m++; }
            if (hi[k] > b && m < 64) { nlo[m] = b + 1; nhi[m] = hi[k]; m++; }
        }
        n = m; memcpy(lo, nlo, sizeof(int) * (size_t)m); memcpy(hi, nhi, sizeof(int) * (size_t)m);
    }
    (void)orig_n;
    for (int k = 0; k < n && s_out_n < MAX_ENTRIES; k++) {
        PvsEntry* o = &s_out[s_out_n++];
        o->obj = obj; o->flag = flag; o->first = (int16_t)lo[k]; o->last = (int16_t)hi[k];
    }
}

static void append_sublist(uint32_t list, int sub, int original) {
    int base = rd16(PVS_BASE_TAB + 2u * (uint32_t)sub);
    if (base < 0) return;
    for (int k = 0; k < MAX_ENTRIES; k++) {
        uint32_t i = (uint32_t)(base + 1 + 4 * k);
        int16_t obj = rd16(list + 2u * i);
        if (obj == -1) break;
        int16_t flag = rd16(list + 2u * (i + 1u));
        int16_t first = rd16(list + 2u * (i + 2u));
        int16_t last = rd16(list + 2u * (i + 3u));
        if (original) {
            if (s_out_n < MAX_ENTRIES) { PvsEntry* o = &s_out[s_out_n++];
                o->obj = obj; o->flag = flag; o->first = first; o->last = last; }
        } else if (first <= last) {
            add_range(obj, flag, first, last, 0);
        }
    }
}

static void build(uint32_t list, int pos) {
    int blk = (pos < 0 ? pos + 3 : pos) / 4;     /* the game's rounding */
    int nsub = table_sublists(list);
    int nblk = nsub / 2;
    s_out_n = 0;
    append_sublist(list, 2 * blk + 1, 1);        /* stock entries, stock order */
    s_stock_n = s_out_n;
    if (nblk <= 0) return;
    for (int d = 1; d <= s_ahead; d++)
        append_sublist(list, 2 * ((blk + d) % nblk) + 1, 0);
    for (int d = 1; d <= s_behind; d++)
        append_sublist(list, 2 * (((blk - d) % nblk + nblk) % nblk) + 1, 0);
}

static int s_diag = -1, s_max_idx;
static unsigned s_builds;
static int pvs_override_impl(CPUState* cpu) {
    if (s_diag < 0) { const char* d = getenv("TOTO_DD_DIAG"); s_diag = d && *d == '1'; }
    if (s_diag) { static unsigned raw; if (raw++ < 4) fprintf(stderr, "TOTO_DD raw a0=%d pos=%d dir=%d idx=%d prof=%d\n",
        (int)cpu->gpr[4], (int)cpu->gpr[5], (int)cpu->gpr[6], (int)cpu->gpr[7], (int)(P - kProfiles)); }
    int a0 = (int)cpu->gpr[4], pos = (int)cpu->gpr[5], dir = (int)cpu->gpr[6];
    int idx = (int)cpu->gpr[7];
    /* Only the forward view of the a0 == 0 table (the race camera). */
    if (s_ahead <= 0 || a0 != 0 || dir != -1 || idx < 0) return 0;
    uint32_t list = psx_mod_read_word(PVS_LIST_PTR);
    if (list < 0x80000000u || list >= 0x80200000u) return 0;
    if (idx == 0 || !s_key_valid || list != s_key_list || pos != s_key_pos) {
        if (s_diag && idx == 0 && (++s_builds % 60) == 0)
            fprintf(stderr, "TOTO_DD pos=%d stock=%d total=%d consumed=%d\n", s_key_pos, s_stock_n, s_out_n, s_max_idx);
        s_max_idx = 0;
        build(list, pos);
        s_key_list = list; s_key_pos = pos; s_key_valid = 1;
    }
    uint32_t sp = cpu->gpr[29];
    if (idx + 1 > s_max_idx) s_max_idx = idx + 1;
    if (idx >= s_out_n) { cpu->gpr[2] = 0; return 1; }
    const PvsEntry* e = &s_out[idx];
    psx_mod_write_word(psx_mod_read_word(sp + 0x10u), (uint32_t)(int32_t)(e->obj + obj_base()));
    psx_mod_write_word(psx_mod_read_word(sp + 0x14u), (uint32_t)(int32_t)e->flag);
    psx_mod_write_word(psx_mod_read_word(sp + 0x18u), (uint32_t)(int32_t)e->first);
    psx_mod_write_word(psx_mod_read_word(sp + 0x1Cu), (uint32_t)(int32_t)e->last);
    cpu->gpr[2] = 1;
    return 1;
}

/* The framework guards at most 4 words (identical in both games), so each
 * override also checks the rest of its signature before taking over. */
static int profile_matches(const PvsProfile* pr) {
    for (int i = 4; i < 16; i++)
        if (psx_mod_read_word(pr->func + 4u * (uint32_t)i) != pr->guard[i]) return 0;
    return 1;
}
static int pvs_override_for(CPUState* cpu, const PvsProfile* pr) {
    static const PvsProfile* checked; static int ok;
    if (checked != pr) { checked = pr; ok = profile_matches(pr); s_key_valid = 0; }
    if (!ok) return 0;
    P = pr;
    return pvs_override_impl(cpu);
}
static int pvs_override_africa(CPUState* cpu) { return pvs_override_for(cpu, &kProfiles[0]); }
static int pvs_override_europe(CPUState* cpu) { return pvs_override_for(cpu, &kProfiles[1]); }

static void activate(void) {
    char range[16];
    if (!psx_mod_option_value(PKG, FEATURE, "range", range, sizeof range))
        strcpy(range, "Extended");
    if (strcmp(range, "Stock") == 0)        { s_ahead = 0;  s_behind = 0; }
    else if (strcmp(range, "Maximum") == 0) { s_ahead = 24; s_behind = 2; }
    else                                    { s_ahead = 10; s_behind = 1; }
    const char* e = getenv("TOTO_DD_AHEAD");
    if (e && *e) s_ahead = atoi(e);
    s_key_valid = 0; s_tab_sublists = 0;
}

static void reset(void) { s_key_valid = 0; s_tab_sublists = 0; }

PSX_MOD_CONSTRUCTOR(toto_register_draw_distance_plugin) {
    (void)psx_mod_register_activation_plugin(PLUGIN, activate);
    (void)psx_mod_register_savestate_plugin(PLUGIN, reset);
    (void)psx_mod_register_function_override(PLUGIN, kProfiles[0].func, pvs_override_africa,
                                             kProfiles[0].guard, 4, 0);
    (void)psx_mod_register_function_override(PLUGIN, kProfiles[1].func, pvs_override_europe,
                                             kProfiles[1].guard, 4, 0);
}
