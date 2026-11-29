/* TOTO - native-wide widescreen (Rally de Africa / Rally de Europe).
 * The player-facing switch lives in the mod catalog
 * (mods/preloaded/packages/toto.enhancement.widescreen).
 *
 * Rally de Africa (SLPS-01601) notes
 *  - 3D world: native-wide reveals it; the road mesh's screen-X cull is
 *    widened in game.toml ([[widescreen.cull.keep]] at 80062AD8/80062B0C).
 *  - Sky/backdrop: a 2D sprite map drawn by func 80058F7C (called once per
 *    frame from 80012688 at OT depth 0xFFE). Each sprite is a 0x28-byte
 *    POLY_FT4 built by 800597CC. We tag every one as an authored background
 *    so the renderer stretches the composite over the widened view. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpu_state.h"
#include "gpu.h"
#include "mod_plugins.h"

#define PKG "toto.enhancement.widescreen"
#define FEATURE "widescreen"
#define PLUGIN "toto.widescreen"

#define AFRICA_BG_SITE_A 0x800594C8u   /* lw t6,0xa8(sp): packet was t0, saved at sp+0x90 (+0x28) */
#define AFRICA_BG_SITE_B 0x80059684u   /* lw t6,0xa8(sp): packet was s4 (+0x28)                   */
#define AFRICA_BG_EXPECT 0x8FAE00A8u
/* Rally de Europe (SLPS-02679): same backdrop renderer (func 800580A0). */
#define EUROPE_BG_SITE_A 0x800585ECu
#define EUROPE_BG_SITE_B 0x800587A8u

static uint32_t s_diag_built, s_diag_tagged, s_diag_last_a0[16], s_diag_last_tag[16];

static void tag_background_packet(uint32_t packet) {
    if (s_diag_tagged < 16) s_diag_last_tag[s_diag_tagged] = packet;
    s_diag_tagged++;
    /* The sprite builder writes the command at `packet` (rgb+code, then xy).
     * gpu_ws_tag_background_prim() takes the address 4 bytes before it. */
    uint8_t code = psx_mod_read_byte(packet + 3u);
    if ((code & 0xFCu) == 0x2Cu) {
        gpu_ws_tag_background_prim(packet - 4u);
        return;
    }
    code = psx_mod_read_byte(packet + 7u);       /* packet with its OT tag word */
    if ((code & 0xFCu) == 0x2Cu) {
        gpu_ws_tag_background_prim(packet);
    }
}

/* Diagnostic: every sprite the backdrop renderer builds (800597CC entry). */
static void africa_sprite_entry(CPUState* cpu, uint32_t address) {
    (void)address;
    if (s_diag_built < 16) s_diag_last_a0[s_diag_built] = cpu->gpr[4] | ((cpu->gpr[31] & 0xFFFFu) << 0);
    s_diag_built++;
    if (s_diag_built <= 16) s_diag_last_a0[s_diag_built - 1] = cpu->gpr[4];
    (void)s_diag_last_tag;
}

static void africa_bg_site_a(CPUState* cpu, uint32_t address) {
    (void)address;
    tag_background_packet(psx_mod_read_word(cpu->gpr[29] + 0x90u) - 0x28u);
}
static void africa_bg_site_b(CPUState* cpu, uint32_t address) {
    (void)address;
    tag_background_packet(cpu->gpr[20] - 0x28u);
}

/* TOTO_WS_DIAG=1: per-vblank background tag statistics on stderr. */
static int s_diag = -1;
static void toto_widescreen_vblank(void) {
    if (s_diag < 0) { const char* e = getenv("TOTO_WS_DIAG"); s_diag = e && *e == '1'; }
    if (!s_diag) return;
    static GpuWsTagStats prev;
    GpuWsTagStats hud, bg;
    gpu_ws_get_tag_stats(&hud, &bg);
    if (s_diag_built || s_diag_tagged) {
        fprintf(stderr, "TOTO_SPR built=%u tagged=%u |", s_diag_built, s_diag_tagged);
        for (unsigned i = 0; i < s_diag_built && i < 16; i++) {
            uint32_t a = s_diag_last_a0[i];
            fprintf(stderr, " a0=%06x code=%02x xy=%d,%d", a & 0xFFFFFFu, psx_mod_read_byte(a + 3u),
                (int16_t)psx_mod_read_half(a + 4u), (int16_t)psx_mod_read_half(a + 6u));
        }
        fprintf(stderr, " | tags:");
        for (unsigned i = 0; i < s_diag_tagged && i < 16; i++) fprintf(stderr, " %06x", s_diag_last_tag[i] & 0xFFFFFFu);
        fprintf(stderr, "\n");
        s_diag_built = s_diag_tagged = 0;
    }
    fprintf(stderr, "TOTO_WS tags=%llu rej=%llu hit=%llu stale=%llu guard=%llu active=%d\n",
        (unsigned long long)(bg.tag_calls - prev.tag_calls),
        (unsigned long long)(bg.tag_rejected - prev.tag_rejected),
        (unsigned long long)(bg.hit - prev.hit),
        (unsigned long long)(bg.stale - prev.stale),
        (unsigned long long)(bg.guard_mismatch - prev.guard_mismatch),
        gpu_ws_background_stretch_active());
    prev = bg;
}

static void toto_widescreen_activate(void) {
    char aspect[16];
    /* Faces crossing the camera plane at the widened edges: recover the
     * horizontal projection and clip them at depth 1 (PGXP provenance). */
    if (!getenv("TOTO_WS_NO_PROJ"))
        (void)psx_mod_set_native_wide_projection_correction(1);
    if (!psx_mod_option_value(PKG, FEATURE, "aspect", aspect, sizeof aspect))
        strcpy(aspect, "Fit");
    if (strcmp(aspect, "16:10") == 0) {
        (void)psx_mod_set_fixed_display_aspect(16, 10);
    } else if (strcmp(aspect, "21:9") == 0) {
        (void)psx_mod_set_fixed_display_aspect(21, 9);
    } else {
        (void)psx_mod_set_fixed_display_aspect(16, 9);
        if (strcmp(aspect, "Fit") == 0)
            (void)psx_mod_set_adaptive_display_aspect(21, 9);
    }
}

PSX_MOD_CONSTRUCTOR(toto_register_widescreen_plugin) {
    (void)psx_mod_register_activation_plugin(PLUGIN, toto_widescreen_activate);
    (void)psx_mod_register_vblank_plugin(PLUGIN, toto_widescreen_vblank);
    if (getenv("TOTO_WS_DIAG"))
        (void)psx_mod_register_instruction_plugin(PLUGIN, 0x800597CCu, 0x27BDFFE8u, africa_sprite_entry),
        (void)psx_mod_register_instruction_plugin(PLUGIN, 0x800588F0u, 0x27BDFFE8u, africa_sprite_entry);
    (void)psx_mod_register_instruction_plugin(PLUGIN, AFRICA_BG_SITE_A,
                                              AFRICA_BG_EXPECT, africa_bg_site_a);
    (void)psx_mod_register_instruction_plugin(PLUGIN, AFRICA_BG_SITE_B,
                                              AFRICA_BG_EXPECT, africa_bg_site_b);
    (void)psx_mod_register_instruction_plugin(PLUGIN, EUROPE_BG_SITE_A,
                                              AFRICA_BG_EXPECT, africa_bg_site_a);
    (void)psx_mod_register_instruction_plugin(PLUGIN, EUROPE_BG_SITE_B,
                                              AFRICA_BG_EXPECT, africa_bg_site_b);
}
