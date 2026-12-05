/* WEAPON WHEEL (maintainer 2026-12-05: "Weapon wheel weapon selection"): while its own button is held (CUSTOM
 * MAPPING > WEAPON WHEEL, beside NEXT / PREVIOUS WEAPON; on foot and in a car) the weapons lie on a ring around the
 * screen's centre, in categories (maintainer: "unterteile es in getrennte Kategorien"): MELEE, PISTOLS, SMGS,
 * SHOTGUN, HEAVY, THROWN, each a box of its own. The right stick points at a category; NEXT / PREVIOUS WEAPON page
 * through the weapons in it; letting go of the button takes the shown one. In a car each car weapon is a box.
 * While the wheel is up single player runs in slow motion (a quarter of the speed, "Zeitlupe (Empfohlen)"); a
 * network game keeps its speed. The choice reaches the game as NEXT / PREVIOUS WEAPON presses, as the player's own
 * would: lockstep-safe.
 *
 * The weapons: player+0x718 is a slot per weapon type (0..14 on foot, 15..27 a car's), each a weapon object or 0,
 * its ammo the u16 at +0 (0 = empty, skipped by the game's NEXT, sub_004A5460 / sub_004A4F80; shown / 10 as the
 * HUD); player+0x788 the current one, 0xFFFF none (fists). The HUD's weapon picture is sprite type 6 frame
 * 85 + type (measured: WR_ICON_LOG run with every weapon, 2026-12-05); fists have none: the port's own (k_fist). */
#include "wr.h"
#include "platform/wr_platform.h"
#include "gta2_state.h"
#include "gta2_menu.h"
#include "gta2_input.h"
#include "gta2_wheel.h"
#include "render/gta2_render.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

#define W_NONE 0xFFFF
#define SLOW 4u     /* the slow motion: a tick lasts four times as long */
#define NCAT_MAX 16
#define NW_MAX 8

typedef struct {
    const char *name;
    uint16_t w[NW_MAX];   /* the weapons the category can hold, W_NONE ends */
} wcat;

static const wcat k_foot[] = {
    { "MELEE",   { W_NONE, 7, W_NONE } },   /* fists, electro baton (first entry W_NONE = fists) */
    { "PISTOLS", { 0, 10, W_NONE } },
    { "SMGS",    { 1, 9, W_NONE } },
    { "SHOTGUN", { 6, W_NONE } },
    { "HEAVY",   { 2, 3, 8, W_NONE } },
    { "THROWN",  { 4, 5, W_NONE } },
};
#define NFOOT ((int)(sizeof k_foot / sizeof k_foot[0]))

static const char *weapon_name(uint16_t w)
{
    static const char *const n[15] = { "PISTOL", "S-UZI", "ROCKET LAUNCHER", "ELECTRO GUN", "MOLOTOV", "GRENADE",
                                       "SHOTGUN", "ELECTRO BATON", "FLAMETHROWER", "SILENCED S-UZI", "DUAL PISTOL" };
    if (w == W_NONE)
        return "FISTS";
    return w < 15 && n[w] ? n[w] : "CAR WEAPON";
}

/* the wheel's boxes this frame: per box the weapons the player has (with ammo), in the category's order */
typedef struct {
    const char *name;
    uint16_t have[NW_MAX];
    int n, shown;   /* the shown one: index into have */
} wbox;

static wbox g_box[NCAT_MAX];
static int g_nbox;
static int g_open;          /* the wheel is up */
static int g_sel = -1;      /* the pointed box, -1 none */
static int g_driving;
static int g_step_next, g_step_prev;   /* NEXT / PREVIOUS held last frame (edges page) */
/* after letting go: the weapon wanted, reached by NEXT / PREVIOUS presses */
static int g_switching;
static uint16_t g_target;
static int g_dir;           /* +1 NEXT, -1 PREVIOUS */
static int g_phase, g_steps;

static int net_game(void) { return wr_rd32(0x00673E2Cu) != 0; }

int gta2_wheel_open(void) { return g_open; }
int gta2_wheel_slow(void) { return g_open && !net_game(); }

uint32_t gta2_wheel_tick_ms(uint32_t ms)
{
    return gta2_wheel_slow() ? ms * SLOW : ms;
}

static uint16_t cur_weapon(uint32_t pl) { return wr_rd16(pl + 0x788); }

static int has_weapon(uint32_t pl, uint16_t w)
{
    if (w == W_NONE)
        return 1;
    if (w >= 0x1C)
        return 0;
    uint32_t wo = wr_rd32(pl + 0x718 + 4u * w);
    return wo && wr_mem_valid(wo, 4) && wr_rd16(wo) != 0;
}

static unsigned ammo(uint32_t pl, uint16_t w)
{
    uint32_t wo = w < 0x1C ? wr_rd32(pl + 0x718 + 4u * w) : 0;
    return wo && wr_mem_valid(wo, 4) ? (wr_rd16(wo) + 9u) / 10u : 0;
}

/* the boxes again (ammo can run out meanwhile); keeps each box's shown weapon where it can */
static void collect(uint32_t pl)
{
    wbox old[NCAT_MAX];
    int nold = g_nbox;
    memcpy(old, g_box, sizeof old);
    g_nbox = 0;
    if (!g_driving) {
        for (int c = 0; c < NFOOT; c++) {
            wbox *b = &g_box[g_nbox++];
            memset(b, 0, sizeof *b);
            b->name = k_foot[c].name;
            for (int i = 0; i < NW_MAX; i++) {
                uint16_t w = k_foot[c].w[i];
                if (w == W_NONE && i > 0)
                    break;
                if (has_weapon(pl, w))
                    b->have[b->n++] = w;
            }
        }
    } else {
        wbox *b = &g_box[g_nbox++];
        memset(b, 0, sizeof *b);
        b->name = "NONE";
        b->have[b->n++] = W_NONE;
        for (int w = 0x0F; w < 0x1C && g_nbox < NCAT_MAX; w++)
            if (has_weapon(pl, (uint16_t)w)) {
                b = &g_box[g_nbox++];
                memset(b, 0, sizeof *b);
                b->name = "CAR WEAPON";
                b->have[b->n++] = (uint16_t)w;
            }
    }
    for (int i = 0; i < g_nbox && i < nold; i++)
        if (old[i].name == g_box[i].name && old[i].n > 0 && g_box[i].n > 0)
            for (int k = 0; k < g_box[i].n; k++)
                if (g_box[i].have[k] == old[i].have[old[i].shown])
                    g_box[i].shown = k;
}

/* the box and place of weapon w: the box's shown weapon becomes w */
static int box_of(uint16_t w)
{
    for (int i = 0; i < g_nbox; i++)
        for (int k = 0; k < g_box[i].n; k++)
            if (g_box[i].have[k] == w) {
                g_box[i].shown = k;
                return i;
            }
    return -1;
}

static int usable(void)
{
    return gta2_player_ped() && !gta2_pause_open() && !gta2_pause_map_open();
}

/* the game's NEXT order: none, then the slots upward; the shorter way round decides NEXT or PREVIOUS */
static void start_switch(uint32_t pl, uint16_t want)
{
    uint16_t order[0x1D];
    int n = 0, from = -1, to = -1;
    order[n++] = W_NONE;
    for (int w = g_driving ? 0x0F : 0; w < (g_driving ? 0x1C : 0x0F); w++)
        if (has_weapon(pl, (uint16_t)w))
            order[n++] = (uint16_t)w;
    for (int i = 0; i < n; i++) {
        if (order[i] == cur_weapon(pl))
            from = i;
        if (order[i] == want)
            to = i;
    }
    if (to < 0)
        return;
    int fwd = from < 0 ? 1 : (to - from + n) % n;
    g_target = want;
    g_dir = from < 0 || fwd <= n - fwd ? 1 : -1;
    g_switching = 1;
    g_phase = g_steps = 0;
}

/* once a frame in play, before the wheel is drawn */
static void update(void)
{
    uint32_t pl = gta2_player();
    int held = pl && wr_mem_valid(pl, 0x790) && usable() && gta2_wheel_held();
    if (held && !g_open) {
        g_open = 1;
        g_switching = 0;
        g_driving = gta2_player_driving();
        g_nbox = 0;
        collect(pl);
        g_sel = box_of(cur_weapon(pl));
        gta2_wheel_step_keys(&g_step_next, &g_step_prev);
        return;
    }
    if (!g_open)
        return;
    if (!held) {
        g_open = 0;
        if (pl && g_sel >= 0 && g_sel < g_nbox && g_box[g_sel].n > 0) {
            uint16_t w = g_box[g_sel].have[g_box[g_sel].shown];
            if (w != cur_weapon(pl))
                start_switch(pl, w);
        }
        return;
    }
    if (gta2_player_driving() != g_driving) {
        g_driving = !g_driving;
        g_nbox = 0;
        collect(pl);
        g_sel = box_of(cur_weapon(pl));
    }
    collect(pl);
    /* the right stick points at a box (box 0 at the top, then clockwise); an empty one is not taken */
    float x = 0, y = 0;
    wr_pad_stick_right(&x, &y);
    if (x * x + y * y > 0.45f * 0.45f && g_nbox > 0) {
        float a = atan2f(x, -y);
        if (a < 0)
            a += 6.2831853f;
        int s = (int)floorf(a / (6.2831853f / (float)g_nbox) + 0.5f) % g_nbox;
        if (g_box[s].n > 0)
            g_sel = s;
    }
    /* NEXT / PREVIOUS page through the pointed box */
    int nx, pv;
    gta2_wheel_step_keys(&nx, &pv);
    if (g_sel >= 0 && g_sel < g_nbox && g_box[g_sel].n > 1) {
        wbox *b = &g_box[g_sel];
        if (nx && !g_step_next)
            b->shown = (b->shown + 1) % b->n;
        if (pv && !g_step_prev)
            b->shown = (b->shown + b->n - 1) % b->n;
    }
    g_step_next = nx;
    g_step_prev = pv;
}

/* the input step (dik hook, before every game tick): while open the game sees neither weapon key nor attack;
 * after letting go the presses that reach the chosen weapon (held 2 reads, free 1, then look again) */
void gta2_wheel_keys(uint8_t st[256], uint8_t knext, uint8_t kprev, uint8_t katt)
{
    if (g_open) {
        if (knext) st[knext] = 0;
        if (kprev) st[kprev] = 0;
        if (katt) st[katt] = 0;
        return;
    }
    if (!g_switching)
        return;
    uint32_t pl = gta2_player();
    if (!pl || !wr_mem_valid(pl, 0x790) || !gta2_player_ped() || g_steps > 0x1D) {
        g_switching = 0;
        return;
    }
    uint8_t k = g_dir > 0 ? knext : kprev;
    if (knext) st[knext] = 0;
    if (kprev) st[kprev] = 0;
    if (g_phase == 0 && cur_weapon(pl) == g_target) {
        g_switching = 0;
        return;
    }
    if (g_phase < 2 && k)
        st[k] = 0x80;
    if (++g_phase >= 3) {
        g_phase = 0;
        g_steps++;
    }
}

/* ---- drawing ---- */

/* the fists' picture (the HUD has none): a fist in skin tones, no dark rim (maintainer 2026-12-05: "hautfarben ohne
 * schwarzen Rand"); 'k' a darker skin line (fingers, edge), 'g' skin, 'h' light skin, '.' clear */
static const char *const k_fist[] = {
    "....................",
    ".....kkkkkkkkkk.....",
    "....khhhhhhhhhhkk...",
    "...khhghhghhghhgkk..",
    "...khgkhgkhgkhgkgk..",
    "...kggkggkggkggkgk..",
    "...kkkkkkkkkkkkgkk..",
    "..khhhhhhkgggggggk..",
    "..khgggggggkggggggk.",
    "..kggggggggkgggggk..",
    "..kkkkkkkkgggggggk..",
    "....kggggggggggk....",
    "....kkgggggggggk....",
    ".....kkkkkkkkkk.....",
    "....................",
};
#define FIST_W 20
#define FIST_H 15

static const uint32_t *fist_rgba(void)
{
    static uint32_t px[FIST_W * FIST_H];
    static int made;
    if (!made) {
        made = 1;
        for (int y = 0; y < FIST_H; y++)
            for (int x = 0; x < FIST_W; x++) {
                char c = k_fist[y][x];
                /* R in the low byte */
                px[y * FIST_W + x] = c == 'k' ? 0xFF4A70A8u : c == 'g' ? 0xFF6C9CD8u : c == 'h' ? 0xFF9CC8F0u : 0;
            }
        /* a green rim around it as the HUD's weapon pictures have (maintainer 2026-12-05): every clear pixel
         * touching the fist */
        static uint32_t rim[FIST_W * FIST_H];
        for (int y = 0; y < FIST_H; y++)
            for (int x = 0; x < FIST_W; x++) {
                if (px[y * FIST_W + x])
                    continue;
                for (int dy = -1; dy <= 1 && !rim[y * FIST_W + x]; dy++)
                    for (int dx = -1; dx <= 1; dx++) {
                        int nx = x + dx, ny = y + dy;
                        if (nx >= 0 && ny >= 0 && nx < FIST_W && ny < FIST_H && px[ny * FIST_W + nx] &&
                            (px[ny * FIST_W + nx] >> 24) == 0xFF) {
                            rim[y * FIST_W + x] = 0xFE3CE03Cu;   /* alpha FE: a rim pixel, not a fist one */
                            break;
                        }
                    }
            }
        for (int i = 0; i < FIST_W * FIST_H; i++)
            if (rim[i])
                px[i] = rim[i];
    }
    return px;
}

#define TAU 6.2831853f

/* a ring piece: radius r0..r1, angles a0..a1 (0 at the top, clockwise), its centre moved by (ox, oy) */
static void sector(float cx, float cy, float r0, float r1, float a0, float a1, uint32_t rgba)
{
    int n = (int)ceilf((a1 - a0) / (TAU / 96.0f));
    if (n < 1)
        n = 1;
    for (int k = 0; k < n; k++) {
        float b0 = a0 + (a1 - a0) * (float)k / (float)n, b1 = a0 + (a1 - a0) * (float)(k + 1) / (float)n;
        float s0 = sinf(b0), c0 = cosf(b0), s1 = sinf(b1), c1 = cosf(b1);
        float xy[8] = { cx + s0 * r0, cy - c0 * r0, cx + s0 * r1, cy - c0 * r1,
                        cx + s1 * r1, cy - c1 * r1, cx + s1 * r0, cy - c1 * r0 };
        if (!gbh_port_atlas_quad4(NULL, xy, 0, 0, 0, 0, rgba))
            return;   /* a renderer mod: no pie (the pictures and names still show) */
    }
}

void gta2_wheel_draw(X86Ctx *ctx)
{
    update();
    if (!g_open || !g_gfx.h)
        return;
    uint32_t pl = gta2_player();
    float sw = (float)g_gfx.w, sh = (float)g_gfx.h, p = sh / 480.0f;
    float cx = sw * 0.5f, cy = sh * 0.5f;
    gbh_port_rect(0, 0, sw, sh, 0x60000000u);   /* the picture dimmed */
    /* a pie (maintainer 2026-12-05: "eine Torte", closed - no gap between the pieces): a piece per box; the pointed
     * one lighter, a little larger, with a yellow edge; a plate in the middle for the name */
    float R = 150.0f * p, hub = 40.0f * p, gap = 0.0f, half = TAU / (float)g_nbox / 2.0f;
    uint32_t isc = (uint32_t)((float)wr_rd16(0x00672F98u) * 0.55f);   /* the HUD's sprite scale, smaller */
    for (int i = 0; i < g_nbox; i++) {
        wbox *b = &g_box[i];
        float a = TAU * (float)i / (float)g_nbox, ox = sinf(a) * gap, oy = -cosf(a) * gap;
        int on = i == g_sel;
        uint32_t fill = on ? 0xE8383838u : b->n ? 0xD0141414u : 0xA0101010u;
        float r1 = on ? R + 6.0f * p : R;
        sector(cx + ox, cy + oy, 0, r1, a - half, a + half, fill);
        if (on)
            sector(cx + ox, cy + oy, r1, r1 + 4.0f * p, a - half, a + half, 0xF015CCFAu);
        float rm = (hub + R) * 0.5f - 4.0f * p, x = cx + sinf(a) * rm, y = cy - cosf(a) * rm;
        /* an empty category: its piece only - no name, no picture (maintainer 2026-12-05: nothing is given away
         * about weapons the player has not found) */
        if (b->n == 0)
            continue;
        /* the category's name at the outer edge, the picture and ammo in the middle of the piece */
        float rn = R - 16.0f * p, nx = cx + sinf(a) * rn, ny = cy - cosf(a) * rn;
        uint32_t lsc = 0x2200u;
        gta2_menu_put_text(ctx, b->name, (int)(nx - (float)gta2_menu_text_w(ctx, b->name, 0, lsc) / 2),
                           (int)(ny - 6 * p), 0, lsc);
        uint16_t w = b->have[b->shown];
        if (w == W_NONE) {
            float fw = FIST_W * 1.5f * p, fh = FIST_H * 1.5f * p;
            /* pixel by pixel: the image draw shows clear pixels black (maintainer: "der schwarze Rand") */
            const uint32_t *px = fist_rgba();
            float cw = fw / FIST_W, ch = fh / FIST_H, x0 = x - fw / 2, y0 = y - fh / 2 - 2 * p;
            for (int fy = 0; fy < FIST_H; fy++)
                for (int fx = 0; fx < FIST_W; fx++)
                    if (px[fy * FIST_W + fx])
                        gbh_port_rect(x0 + (float)fx * cw, y0 + (float)fy * ch, cw + 0.5f, ch + 0.5f, px[fy * FIST_W + fx]);
        } else {
            gta2_hud_sprite(ctx, 6, 85u + w, x, y - 4 * p, isc);
            char t[16];
            snprintf(t, sizeof t, "%u", ammo(pl, w));
            gta2_menu_put_text(ctx, t, (int)(x - (float)gta2_menu_text_w(ctx, t, 0, 0x2200u) / 2),
                               (int)(y + 11 * p), 0, 0x2200u);
        }
        if (b->n > 1)   /* more than one: a dot per weapon, the shown one yellow */
            for (int k = 0; k < b->n; k++) {
                float dx = x + ((float)k - (float)(b->n - 1) / 2) * 6 * p;
                gbh_port_rect(dx - 1.5f * p, y + 24 * p, 3 * p, 3 * p, k == b->shown ? 0xFF15CCFAu : 0xFF707070u);
            }
    }
    gbh_port_atlas_disc(NULL, cx, cy, hub, 0, 0, 0, 0xF0101010u);   /* the plate */
    if (g_sel >= 0 && g_sel < g_nbox && g_box[g_sel].n > 0) {
        const char *t = weapon_name(g_box[g_sel].have[g_box[g_sel].shown]);
        uint32_t sc = 0x2400u;
        int tw = gta2_menu_text_w(ctx, t, 0, sc);
        if ((float)tw > hub * 1.9f)
            sc = (uint32_t)((float)sc * hub * 1.9f / (float)tw), tw = gta2_menu_text_w(ctx, t, 0, sc);
        gta2_menu_put_text(ctx, t, (int)(cx - (float)tw / 2), (int)(cy - 6 * p), 0, sc);
    }
}
