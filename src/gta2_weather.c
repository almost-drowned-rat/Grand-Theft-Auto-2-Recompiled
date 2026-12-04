/*
 * GTA 2 Recompiled - WEATHER (ENHANCEMENTS > WEATHER; maintainer 2026-12-04). The original game has none.
 *
 * Kinds: CLEAR, OVERCAST, FOG, SHOWERS, RAIN, STORM (rain with lightning). MODE:
 *   RANDOM          the weather changes by itself, always logically (no jump from clear to a storm): the chain
 *                   clear -> overcast -> showers / rain -> storm -> rain -> overcast -> clear; fog only from clear or
 *                   overcast at night or in the morning. Shares about clear 55 / overcast 20 / fog 5 / showers 8 /
 *                   rain 8 / storm 3 %. Lengths in game hours (the DAY / NIGHT clock's speed), rain may last a day
 *                   or more but never more than 2 days in a row; real-time minimums (storm >= 3 min, fog and showers
 *                   >= 5 min), because a 12-minute day makes game hours short. (Agreed with the maintainer 12-04.)
 *   ONE FOR ALL     one kind all the time.
 *   BY TIME OF DAY  one kind each for DAY, SUNSET, NIGHT and SUNRISE.
 * A change fades over a minute (fog a little longer). Snow is not here yet (a feasibility check comes first).
 *
 * What it does, all after the world is drawn and before the glow and the HUD (render/gbh.c):
 *   - light: clouds take some of the ambient and most of the sun, a little cooler; a lightning adds light
 *   - rain: drops fall in map space around the camera and are drawn as streaks - the camera looks down, so they
 *     point toward the middle of the screen like real rain seen from above; they land on the top of each column
 *     (roofs, the street) from the level's .gmp and leave a short splash
 *   - fog: a veil, thin around the player, thick toward the screen's edges
 * Time runs on the game's ticks: a paused game holds the drops and the weather still.
 * Dev: GTA2_WEATHER=<clear|overcast|fog|showers|rain|storm> forces a kind at once (also with the option OFF).
 */
#include "gta2_weather.h"
#include "gta2_daynight.h"
#include "gta2_options.h"
#include "gta2_radar_map.h"
#include "gta2_state.h"
#include "wr.h"

#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32_t gta2_game_ticks(void);
const char *gta2_radar_level_gmp(void);
int gbh_view_rect(float z, float r[4]);
void gbh_streak(float ax, float ay, float az, float bx, float by, float bz, float width, uint32_t rgba);
void gbh_puff(float x, float y, float z, float size, float rot, uint32_t rgba);
void gbh_screen_veil(float a_mid, float a_edge, uint32_t rgb);
float gbh_screen_scale(void);
void gbh_map_sprite(void *tex, float x, float y, float z, float w, float h, float rot, uint32_t rgba, int lit);
void *gbh_port_atlas_create(const uint32_t *rgba, uint32_t w, uint32_t h);
float gbh_world_dark(void);

static const char *const k_name[WEATHER_KINDS] = { "CLEAR", "OVERCAST", "FOG", "SHOWERS", "RAIN", "STORM" };

/* what each kind looks like; between two kinds every number is blended */
typedef struct {
    float amb, tr, tg, tb;   /* the ambient's factor and its tint */
    float sun;               /* the sun's strength factor */
    float rain;              /* drops, 0..1 of the most */
    float fall, wind;        /* blocks per tick down, sideways */
    float fog_mid, fog_edge; /* the veil's alpha */
    float bolts;             /* lightnings per real minute */
} look;

static const look k_look[WEATHER_KINDS] = {
    /*            amb   tint r g b            sun   rain  fall  wind   fog mid edge   bolts */
    /* wind = the rain's slant sideways (blocks per block of fall) */
    [WEATHER_CLEAR]    = { 1.00f, 1.00f, 1.00f, 1.00f, 1.00f, 0.00f, 0.30f, 0.00f, 0.00f, 0.00f, 0.0f },
    [WEATHER_OVERCAST] = { 0.82f, 0.96f, 0.98f, 1.04f, 0.25f, 0.00f, 0.30f, 0.10f, 0.00f, 0.06f, 0.0f },
    [WEATHER_FOG]      = { 0.86f, 0.98f, 1.00f, 1.03f, 0.15f, 0.00f, 0.30f, 0.00f, 0.22f, 0.80f, 0.0f },
    [WEATHER_SHOWERS]  = { 0.76f, 0.95f, 0.97f, 1.04f, 0.30f, 0.40f, 0.30f, 0.22f, 0.03f, 0.18f, 0.0f },
    [WEATHER_RAIN]     = { 0.66f, 0.92f, 0.96f, 1.05f, 0.05f, 0.80f, 0.32f, 0.32f, 0.06f, 0.28f, 0.0f },
    [WEATHER_STORM]    = { 0.52f, 0.88f, 0.92f, 1.06f, 0.00f, 1.00f, 0.38f, 0.75f, 0.10f, 0.38f, 4.0f },
};

/* ---- the weather's state ------------------------------------------------------------------------------------- */
static int g_cur = WEATHER_CLEAR, g_prev = WEATHER_CLEAR;
static float g_fade = 1.0f;          /* 0 = g_prev .. 1 = g_cur */
static double g_left;                /* RANDOM: real seconds until the next change */
static double g_rain_secs;           /* RANDOM: real seconds of rain (showers / rain / storm) in a row */
static uint32_t g_rng = 0x9E3779B9u;
static look g_now;                   /* the blended look of this frame */
static int g_active;                 /* the weather draws / lights this frame */
static int g_forced = -2;            /* GTA2_WEATHER: -1 none */
static float g_flash;                /* the lightning, 0..1 */
static double g_bolt_in = 10.0;      /* real seconds to the next lightning */
static double g_bolt_t = -1.0;       /* real seconds since the last one started (-1: none running) */
static uint32_t g_last_ms, g_last_tick, g_tick_ms;

static float rnd01(void)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return (float)(g_rng >> 8) / 16777216.0f;
}
static double rnd_range(double a, double b) { return a + (b - a) * rnd01(); }

static int kind_of(const char *s)
{
    for (int i = 0; s && i < WEATHER_KINDS; i++) {
        const char *n = k_name[i];
        size_t k = 0;
        while (n[k] && s[k] && (s[k] | 0x20) == (n[k] | 0x20))
            k++;
        if (!n[k] && !s[k])
            return i;
    }
    return -1;
}

/* real seconds per game hour now (the DAY / NIGHT clock: a day of PRESET / CUSTOM length; 12 min if all OFF) */
static double secs_per_hour(void)
{
    double s = 0;
    for (int i = 0; i < 4; i++) {
        int c = opt_get(OPT_DAY_SECS + i);
        s += c > 1 ? c - 1 : 0;
    }
    if (s <= 0)
        s = 720.0;
    return s / 24.0;
}

static int rainy(int k) { return k == WEATHER_SHOWERS || k == WEATHER_RAIN || k == WEATHER_STORM; }

/* RANDOM: how long a kind lasts (real seconds) - game hours by the clock, at least the real minimum */
static double kind_secs(int k)
{
    static const float hours[WEATHER_KINDS][2] = { { 3, 12 }, { 1, 5 }, { 2, 9 }, { 0.5f, 2 }, { 3, 24 }, { 0.5f, 2 } };
    static const float min_real[WEATHER_KINDS] = { 120, 90, 300, 300, 240, 180 };
    double s = rnd_range(hours[k][0], hours[k][1]) * secs_per_hour();
    return s < min_real[k] ? min_real[k] : s;
}

/* RANDOM: the next kind from this one, only to a neighbour in the chain */
static int next_kind(int k, double hour)
{
    int morning_night = hour >= 21.0 || hour < 10.0;
    float r = rnd01();
    switch (k) {
    case WEATHER_CLEAR:    return morning_night && r < 0.12f ? WEATHER_FOG : r < 0.75f ? WEATHER_OVERCAST : WEATHER_CLEAR;
    case WEATHER_OVERCAST:
        if (morning_night && r < 0.10f)
            return WEATHER_FOG;
        return r < 0.50f ? WEATHER_CLEAR : r < 0.78f ? WEATHER_SHOWERS : WEATHER_RAIN;
    case WEATHER_FOG:      return r < 0.65f ? WEATHER_CLEAR : WEATHER_OVERCAST;
    case WEATHER_SHOWERS:  return r < 0.55f ? WEATHER_OVERCAST : WEATHER_RAIN;
    case WEATHER_RAIN:     return r < 0.40f ? WEATHER_OVERCAST : r < 0.72f ? WEATHER_SHOWERS : WEATHER_STORM;
    case WEATHER_STORM:    return WEATHER_RAIN;
    }
    return WEATHER_CLEAR;
}

static int daytime_kind(double h)
{
    int opt = h >= 8.0 && h < 17.0 ? OPT_WEATHER_DAY : h >= 17.0 && h < 21.0 ? OPT_WEATHER_SUNSET
            : h >= 21.0 || h < 4.5 ? OPT_WEATHER_NIGHT : OPT_WEATHER_SUNRISE;
    return opt_get(opt);
}

static void go_to(int k, int at_once)
{
    if (k == g_cur && g_fade >= 1.0f)
        return;
    if (k != g_cur) {
        g_prev = at_once ? k : g_cur;
        g_cur = k;
        g_fade = at_once ? 1.0f : 0.0f;
        wr_log("weather: %s%s", k_name[k], at_once ? " (at once)" : "");
    }
}

/* one step of the weather's clock: dt real seconds of play */
static void step(double dt)
{
    if (g_forced == -2) {
        g_forced = kind_of(getenv("GTA2_WEATHER"));
        if (g_forced >= 0) {
            go_to(g_forced, 1);
            g_prev = g_cur;
        }
    }
    if (g_forced >= 0)
        g_active = 1;
    else {
        g_active = opt_get(OPT_WEATHER) != 0;
        if (!g_active) {
            g_cur = g_prev = WEATHER_CLEAR;
            g_fade = 1.0f;
            g_left = 0;
            g_rain_secs = 0;
            return;
        }
        double h = gta2_daynight_hour();
        int mode = opt_get(OPT_WEATHER_MODE);
        if (mode == WMODE_FIXED)
            go_to(opt_get(OPT_WEATHER_FIXED), 0);
        else if (mode == WMODE_DAYTIME)
            go_to(daytime_kind(h), 0);
        else {
            g_left -= dt;
            g_rain_secs = rainy(g_cur) ? g_rain_secs + dt : 0;
            int cap = g_rain_secs > 48.0 * secs_per_hour();   /* rain never longer than two days in a row */
            if (g_left <= 0 || (cap && g_cur != WEATHER_OVERCAST)) {
                int k = cap ? WEATHER_OVERCAST : next_kind(g_cur, h);
                if (cap)
                    g_rain_secs = 0;
                go_to(k, 0);
                g_left = kind_secs(g_cur);
            }
        }
    }
    float fade_secs = g_cur == WEATHER_FOG || g_prev == WEATHER_FOG ? 90.0f : 60.0f;
    g_fade += (float)(dt / fade_secs);
    if (g_fade > 1.0f) {
        g_fade = 1.0f;
        g_prev = g_cur;
    }
    /* the blended look */
    const float *a = (const float *)&k_look[g_prev], *b = (const float *)&k_look[g_cur];
    float *o = (float *)&g_now;
    float t = g_fade * g_fade * (3.0f - 2.0f * g_fade);   /* smooth in and out */
    for (size_t i = 0; i < sizeof g_now / sizeof(float); i++)
        o[i] = a[i] + (b[i] - a[i]) * t;
    /* steady rain is never quite even: its strength drifts slowly, now and then almost a pause */
    if (g_now.rain > 0) {
        static double ph;
        ph += dt;
        float drift = 0.78f + 0.22f * sinf((float)(ph / 47.0)) * sinf((float)(ph / 131.0) + 1.3f);
        g_now.rain *= drift;
    }
    /* lightning: a few quick flashes, then dark */
    if (g_now.bolts > 0.05f) {
        g_bolt_in -= dt;
        if (g_bolt_in <= 0 && g_bolt_t < 0) {
            g_bolt_t = 0;
            g_bolt_in = rnd_range(0.4, 1.6) * 60.0 / g_now.bolts;
            wr_log("weather: lightning");
        }
    }
    g_flash = 0;
    if (g_bolt_t >= 0) {
        g_bolt_t += dt;
        double t2 = g_bolt_t;   /* three pulses: 0, 0.12 and 0.30 s, each decaying */
        static const double at[3] = { 0.0, 0.12, 0.30 };
        static const float pk[3] = { 0.55f, 0.30f, 0.45f };
        for (int i = 0; i < 3; i++)
            if (t2 >= at[i]) {
                float f = pk[i] * expf(-(float)(t2 - at[i]) * 14.0f);
                if (f > g_flash)
                    g_flash = f;
            }
        if (t2 > 1.0)
            g_bolt_t = -1;
    }
}

/* the real seconds of play since the last call: 0 while the game's ticks stand (pause, menus) */
static double play_dt(void)
{
    uint32_t now = wr_time_ms(), tick = gta2_game_ticks();
    if (!g_last_ms) {
        g_last_ms = now;
        g_last_tick = tick;
        g_tick_ms = now;
        return 0;
    }
    double dt = (now - g_last_ms) / 1000.0;
    g_last_ms = now;
    if (tick != g_last_tick) {
        g_last_tick = tick;
        g_tick_ms = now;
    }
    if (now - g_tick_ms > 150)   /* no game tick for a while: paused */
        return 0;
    return dt > 0.1 ? 0.1 : dt;
}

/* ---- rain ----------------------------------------------------------------------------------------------------- */
#define MAX_DROPS 20800   /* the fine drops: doubled, then four times that (maintainer 2026-12-04) */
#define MAX_SPLASH 8000
typedef struct { float x, y, z, ground, speed, len; uint32_t col; uint8_t streak; } drop;
typedef struct { float x, y, z, age, size; uint8_t rings; } splash;
static drop g_drop[MAX_DROPS];
static int g_ndrop;
static splash g_splash[MAX_SPLASH];
static int g_nsplash;
static uint8_t *g_heights;
static char g_heights_of[256];

/* the top of the column at x, y (blocks): roofs and the street from the level's .gmp; else fallback */
static float ground_at(float x, float y, float fallback)
{
    const char *gmp = gta2_radar_level_gmp();
    if (gmp && gmp[0] && strcmp(gmp, g_heights_of)) {
        snprintf(g_heights_of, sizeof g_heights_of, "%s", gmp);
        free(g_heights);
        g_heights = NULL;
        char host[1200];
        if (wr_path_resolve_read(gmp, host, sizeof host))
            g_heights = gta2_radar_build_heights(host);
        wr_log("weather: heights of %s %s", gmp, g_heights ? "read" : "missing");
    }
    int ix = (int)x, iy = (int)y;
    if (!g_heights || ix < 0 || iy < 0 || ix > 255 || iy > 255 || !g_heights[iy * 256 + ix])
        return fallback;
    return (float)g_heights[iy * 256 + ix];
}

/* (maintainer 2026-12-04: "rain has wind and drops that land on the ground" - the first try, true perspective, made
 * every streak point at the screen's middle and looked odd.) Now each drop has its landing point on the ground (a
 * roof or the street) and a height above it; it is drawn on the ground's plane, shifted against its fall by the
 * height along one slant for all drops - up the screen and toward the wind - so all streaks run parallel, fall onto
 * their spot and splash there. */
/* (maintainer 2026-12-04, second look: "they fly at 45 degrees through the air - they should pelt onto the ground")
 * seen from above a drop is only a short, steep streak right before it hits: a low start, a small slant, a short
 * streak that ends on its landing spot, and every drop splashes */
#define RAIN_TOP 1.2f   /* blocks: the height a drop is seen from */
static void drop_new(drop *d, const float r[4], float player_z, int anywhere_high)
{
    d->x = r[0] + (r[2] - r[0]) * rnd01();
    d->y = r[1] + (r[3] - r[1]) * rnd01();
    d->ground = ground_at(d->x, d->y, player_z);
    d->z = anywhere_high ? RAIN_TOP * rnd01() : RAIN_TOP * (1.0f + 0.15f * rnd01());   /* z = height above ground */
    d->speed = 0.85f + 0.3f * rnd01();
    /* (maintainer 2026-12-04, an idea from a reference pack - drawn here, nothing taken) not all drops alike: lengths
     * vary, most are a dim blue-grey, some bright, nearly white - the ones that catch the light */
    d->len = 0.6f + 0.8f * rnd01();
    float b = rnd01();   /* RGBA (R low byte), alpha = how much it shows */
    d->col = b < 0.22f ? 0xD0F0ECE8u : b < 0.6f ? 0x96D8CCC0u : 0x6CC0B0A0u;
    /* (maintainer 2026-12-04) mixed: one streak (the port's own first look) to two teardrops */
    d->streak = rnd01() < 1.0f / 3.0f;
}

/* (maintainer 2026-12-04: "rain is drop-shaped, but everything very fine and small") a drop: a round head at the bottom
 * (v = 1), a thin tail tapering upward; made once */
static void *drop_tex(void)
{
    static void *t;
    static int tried;
    if (t || tried)
        return t;
    tried = 1;
    enum { W = 16, H = 48 };
    static uint32_t img[W * H];
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            float u = ((float)x + 0.5f) / W * 2 - 1, v = ((float)y + 0.5f) / H;   /* v 0 top .. 1 bottom */
            float hr = 1.0f, hc = 1.0f - hr * W / H;   /* the head: a circle at the bottom */
            float dy = (v - hc) * H / W, dh = sqrtf(u * u + dy * dy);
            float head = dh < hr ? 1.0f : expf(-(dh - hr) * (dh - hr) * 30.0f);
            float width = v < hc ? v / hc * 0.75f : 0.0f;   /* the tail: wider toward the head */
            float tail = width > 0 ? expf(-(u * u) / (width * width * 0.25f + 1e-4f)) * (0.3f + 0.7f * v / hc) : 0.0f;
            float a = head > tail ? head : tail;
            img[y * W + x] = (uint32_t)(a * 255.0f) << 24 | 0xFFFFFFu;
        }
    t = gbh_port_atlas_create(img, W, H);
    return t;
}

/* the puddle ring: a thin soft ring, made once (an own picture; mods\weather\ring.png replaces it - later) */
static void *ring_tex(void)
{
    static void *t;
    static int tried;
    if (t || tried)
        return t;
    tried = 1;
    enum { S = 64 };
    static uint32_t img[S * S];
    for (int y = 0; y < S; y++)
        for (int x = 0; x < S; x++) {
            float u = ((float)x + 0.5f) / S * 2 - 1, v = ((float)y + 0.5f) / S * 2 - 1, d = sqrtf(u * u + v * v);
            float e = (d - 0.78f) / 0.09f, a = expf(-e * e);   /* the ring at 0.78 of the radius */
            img[y * S + x] = (uint32_t)(a * 255.0f) << 24 | 0xFFFFFFu;
        }
    t = gbh_port_atlas_create(img, S, S);
    return t;
}

static void rain_draw(double dt, float player_z)
{
    float r[4];
    /* (maintainer 2026-12-04: empty corners) lower ground lies farther from the camera and fills more of the screen:
     * the drops' area is the screen's at the lowest ground there can be (a few blocks under the player) */
    float low = player_z - 3.0f;
    if (low < 0.0f)
        low = 0.0f;
    if (!gbh_view_rect(low, r) && !gbh_view_rect(player_z, r))
        return;
    float ticks = (float)(dt * 30.0);
    /* the slant: x by the wind (gusts sway it slowly), y = up the screen (smaller map y) */
    static double gt;
    gt += dt;
    float gust = 1.0f + 0.35f * sinf((float)(gt / 6.8)) * sinf((float)(gt / 2.3) + 0.7f);
    float sx = 0.5f * g_now.wind * gust, sy = -0.30f;
    /* a margin: the drops come in from up-wind and from above the screen */
    float mx = (r[2] - r[0]) * 0.08f, my = (r[3] - r[1]) * 0.08f;
    r[0] -= mx + (sx > 0 ? 0 : -sx * RAIN_TOP);
    r[2] += mx + (sx > 0 ? sx * RAIN_TOP : 0);
    r[1] -= my;
    r[3] += my - sy * RAIN_TOP;
    int want = (int)(g_now.rain * MAX_DROPS);
    while (g_ndrop < want)
        drop_new(&g_drop[g_ndrop++], r, player_z, 1);
    if (g_ndrop > want)
        g_ndrop = want;
    float scale = gbh_screen_scale();
    void *dtex = drop_tex();
    float rot = atan2f(sx, -sy);   /* the picture's v axis (tail -> head) along the fall */
    /* daylight: thin grey-blue streaks, added - by night the lamps make them shine more (the glow) */
    uint32_t col = 0x00645850u;   /* R 0x50 G 0x58 B 0x64 */
    for (int i = 0; i < g_ndrop; i++) {
        drop *d = &g_drop[i];
        float fall = g_now.fall * d->speed;
        d->z -= fall * ticks;
        if (d->z <= 0) {
            if (g_nsplash < MAX_SPLASH && rnd01() < 0.5f)   /* half of the drops splash (maintainer 2026-12-04) */
                g_splash[g_nsplash++] = (splash){ d->x, d->y, d->ground + 0.02f, 0, 0.7f + 0.6f * rnd01(),
                                                  (uint8_t)(rnd01() < 0.4f ? (rnd01() < 0.25f ? 2 : 1) : 0) };
            drop_new(d, r, player_z, 0);
            continue;
        }
        if (d->x < r[0] || d->x > r[2] || d->y < r[1] || d->y > r[3]) {   /* the camera moved on */
            drop_new(d, r, player_z, 1);
            continue;
        }
        /* the streak: the drop now and a moment ago (higher up the slant), about 2 ticks of fall */
        /* the drop: its head where it is now, its tail up the slant, small and fine */
        float h = d->z + 0.05f * d->len, sl = sqrtf(sx * sx + sy * sy);
        if (d->streak) {   /* a steep thin streak ending on its spot, added (as b869770) */
            float h0 = d->z, h1 = d->z + fall * 1.3f;
            gbh_streak(d->x + sx * h0, d->y + sy * h0, d->ground, d->x + sx * h1, d->y + sy * h1, d->ground,
                       1.1f * scale, col);
        } else if (dtex)
            gbh_map_sprite(dtex, d->x + sx * h, d->y + sy * h, d->ground, 0.009f, 0.045f * d->len * sl / 0.30f, rot,
                           d->col, 0);
    }
    /* the impact: a short bright spot (maintainer: better than spray lines), then a thin ring that spreads and fades -
     * now and then a second, smaller one behind it */
    void *ring = ring_tex();
    static int first = -1;   /* dev GTA2_SPLASH_FIRST=1: the very first impact (a soft spot, 5 ticks) to compare */
    if (first < 0)
        first = getenv("GTA2_SPLASH_FIRST") != NULL;
    int k = 0;
    for (int i = 0; i < g_nsplash; i++) {
        splash *s = &g_splash[i];
        s->age += ticks;
        if (first) {
            if (s->age > 5.0f)
                continue;
            float f = 1.0f - s->age / 5.0f;
            /* lit by the world: by night the spots went grey blots - fewer there (maintainer 2026-12-04) */
            float na = 1.0f - 0.85f * gbh_world_dark();
            gbh_puff(s->x, s->y, s->z, 0.06f + 0.04f * s->age, 0, (uint32_t)(f * 220.0f * na) << 24 | 0xF4F0ECu);
            g_splash[k++] = *s;
            continue;
        }
        if (s->age > 14.0f)
            continue;
        if (s->age < 4.0f) {
            float f = 1.0f - s->age / 4.0f;
            gbh_puff(s->x, s->y, s->z, 0.035f + 0.01f * s->age, s->x * 7.0f, (uint32_t)(f * f * 170.0f) << 24 | 0xF4F0ECu);
        }
        for (int j = 0; j < s->rings && ring; j++) {
            float t = (s->age - 1.0f - 3.5f * (float)j) / 12.0f;   /* 0..1 over the ring's life */
            if (t <= 0 || t >= 1)
                continue;
            float sz = s->size * (0.02f + 0.07f * sqrtf(t)) * (j ? 0.7f : 1.0f);   /* fine and small */
            uint32_t a = (uint32_t)((1.0f - t) * (j ? 90.0f : 140.0f));
            gbh_map_sprite(ring, s->x, s->y, s->z, sz, sz, 0, a << 24 | 0xDCD4CCu, 0);   /* unlit: the dark roofs hid it */
        }
        g_splash[k++] = *s;
    }
    g_nsplash = k;
}

/* ---- the frame -------------------------------------------------------------------------------------------------- */
void gta2_weather_draw(void)
{
    double dt = play_dt();
    step(dt);
    if (!g_active)
        return;
    uint32_t ped = gta2_player_ped();
    if (!ped || !wr_mem_valid(ped + 0x1AC, 12))
        return;
    float pz = (float)((int32_t)wr_rd32(ped + 0x1B4) / 16384.0);
    {   /* dev: the height map against the player's own z, once a level */
        static char logged[256];
        const char *gmp = gta2_radar_level_gmp();
        if (getenv("WR_MENU_LOG") && gmp && strcmp(gmp, logged)) {
            float px = (float)((int32_t)wr_rd32(ped + 0x1AC) / 16384.0), py = (float)((int32_t)wr_rd32(ped + 0x1B0) / 16384.0);
            wr_log("weather: player %.2f %.2f z %.2f, column top %.2f", px, py, pz, ground_at(px, py, -1));
            snprintf(logged, sizeof logged, "%s", gmp);
        }
    }
    if (g_now.rain > 0.01f)
        rain_draw(dt, pz);
    else
        g_ndrop = g_nsplash = 0;
    if (g_now.fog_edge > 0.01f) {   /* the veil takes the time of day's brightness: light grey by day, dark blue-grey by night (maintainer
         * 2026-12-04: a light veil over the night city looked like frosted glass) */
        float b = 1.0f - 0.8f * gbh_world_dark();
        uint32_t r = (uint32_t)(0xA8 * b), g = (uint32_t)(0xAE * b), bl = (uint32_t)(0xB4 * (0.15f + 0.85f * b));
        gbh_screen_veil(g_now.fog_mid, g_now.fog_edge, r | g << 8 | bl << 16);   /* R low byte */
    }
}

int gta2_weather_light(float k[3], float *sun)
{
    if (!g_active)
        return 0;
    float boost = 1.0f + 1.6f * g_flash;
    k[0] = g_now.amb * g_now.tr * boost;
    k[1] = g_now.amb * g_now.tg * boost;
    k[2] = g_now.amb * g_now.tb * boost;
    *sun = g_now.sun;
    return k[0] != 1.0f || k[1] != 1.0f || k[2] != 1.0f || *sun != 1.0f;
}

float gta2_weather_flash(void) { return g_active ? g_flash * 0.35f : 0.0f; }

const char *gta2_weather_now_text(void)
{
    static char b[48];
    if (!g_active && g_forced < 0)
        return "";
    if (g_fade < 1.0f && g_prev != g_cur)
        snprintf(b, sizeof b, "NOW: %s TO %s", k_name[g_prev], k_name[g_cur]);
    else
        snprintf(b, sizeof b, "NOW: %s", k_name[g_cur]);
    return b;
}
