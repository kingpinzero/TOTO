/* toto_cheats_plugin.c - classic PlayStation cheat codes as TOTO mods.
 *
 * Each cheat is a feature (a checkbox in the Mods screen, off by default) of
 * the game's cheats package: toto.cheats.africa (SLPS-01601) and
 * toto.cheats.europe (SLPS-02679). While a feature is on, its codes are
 * written every VBlank, the way a GameShark / Action Replay applied them:
 *   80aaaaaa vvvv  16-bit write
 *   30aaaaaa 00vv   8-bit write
 * Codes that patch game INSTRUCTIONS (Rally de Africa's "Max Speed") are left
 * out: in a recompilation the game no longer runs those bytes from RAM.
 *
 * Sources: CodeBreaker codes for Rally de Africa (NTSC-J), almarsguides.com;
 * Action Replay codes for Rally de Europe (NTSC-J), psxdatacenter.com.
 */
#include <stdint.h>
#include <string.h>

#include "mod_plugins.h"

typedef struct { uint32_t code; uint16_t value; } Code;   /* GameShark line */

static void apply(const Code* c, unsigned n) {
    for (unsigned i = 0; i < n; i++) {
        const uint32_t type = c[i].code >> 24;
        const uint32_t addr = 0x80000000u | (c[i].code & 0x00FFFFFFu);
        if (type == 0x80u)      psx_mod_write_half(addr, c[i].value);
        else if (type == 0x30u) psx_mod_write_byte(addr, (uint8_t)c[i].value);
    }
}
#define N(a) (unsigned)(sizeof(a) / sizeof((a)[0]))

/* ---- Rally de Africa (SLPS-01601) ------------------------------------- */

static const Code af_points[] = { {0x800CBC30u, 0x03E7u} };
static const Code af_routes[] = {
    {0x300EF9B0u, 1}, {0x300EF9B2u, 1}, {0x300EF9B4u, 1},
};
static const Code af_cars[] = {
    /* route K */ {0x300EFB2Au, 1}, {0x300EFB2Cu, 1}, {0x300EFB2Eu, 1},
                  {0x300EFB30u, 1}, {0x300EFB32u, 1}, {0x300EFB34u, 1},
    /* route A */ {0x300EFB42u, 1}, {0x300EFB44u, 1}, {0x300EFB46u, 1},
                  {0x300EFB48u, 1}, {0x300EFB4Au, 1}, {0x300EFB4Cu, 1},
    /* route S */ {0x300EFB5Au, 1}, {0x300EFB5Cu, 1}, {0x300EFB5Eu, 1},
                  {0x300EFB60u, 1}, {0x300EFB62u, 1}, {0x300EFB64u, 1},
};
static void af_points_vbl(void) { apply(af_points, N(af_points)); }
static void af_routes_vbl(void) { apply(af_routes, N(af_routes)); }
static void af_cars_vbl(void)   { apply(af_cars, N(af_cars)); }

/* ---- Rally de Europe (SLPS-02679) ------------------------------------- */

static const Code eu_africa[]  = { {0x801114B0u, 1} };
static const Code eu_tracks[]  = { {0x8011096Cu, 1}, {0x8011096Eu, 1} };
static const Code eu_classes[] = { {0x80110960u, 1}, {0x80110962u, 1}, {0x80110964u, 1} };
/* Race time held at 00:00:00 (first place): one code per manufacturer, for
 * the car being driven. The option picks which one. */
static const Code eu_time_rossini[]  = { {0x800C51ECu, 0} };
static const Code eu_time_tylor[]    = { {0x800C5B70u, 0} };
static const Code eu_time_verlaine[] = { {0x800C64F4u, 0} };
static const Code* s_eu_time = eu_time_rossini;

static void eu_africa_vbl(void)  { apply(eu_africa, N(eu_africa)); }
static void eu_tracks_vbl(void)  { apply(eu_tracks, N(eu_tracks)); }
static void eu_classes_vbl(void) { apply(eu_classes, N(eu_classes)); }
static void eu_time_vbl(void)    { apply(s_eu_time, 1); }
static void eu_time_activate(void) {
    char v[16];
    s_eu_time = eu_time_rossini;
    if (psx_mod_option_value("toto.cheats.europe", "time-zero", "car", v, sizeof v)) {
        if (strcmp(v, "tylor") == 0)         s_eu_time = eu_time_tylor;
        else if (strcmp(v, "verlaine") == 0) s_eu_time = eu_time_verlaine;
    }
}

PSX_MOD_CONSTRUCTOR(toto_register_cheats_plugin) {
    (void)psx_mod_register_vblank_plugin("toto.cheat.africa.points", af_points_vbl);
    (void)psx_mod_register_vblank_plugin("toto.cheat.africa.routes", af_routes_vbl);
    (void)psx_mod_register_vblank_plugin("toto.cheat.africa.cars", af_cars_vbl);
    (void)psx_mod_register_vblank_plugin("toto.cheat.europe.africa", eu_africa_vbl);
    (void)psx_mod_register_vblank_plugin("toto.cheat.europe.tracks", eu_tracks_vbl);
    (void)psx_mod_register_vblank_plugin("toto.cheat.europe.classes", eu_classes_vbl);
    (void)psx_mod_register_activation_plugin("toto.cheat.europe.time", eu_time_activate);
    (void)psx_mod_register_vblank_plugin("toto.cheat.europe.time", eu_time_vbl);
}
