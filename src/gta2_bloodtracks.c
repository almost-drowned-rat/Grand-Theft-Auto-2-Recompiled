/*
 * GTA 2 Recompiled - MORE BLOOD: bloody tyre tracks (maintainer 2026-12-02: "wenn man über Fußgänger fährt, sollen ab
 * und zu rote Bremsspuren entstehen"). Now and then a pedestrian run over by the player leaves blood on the tyres:
 * the car's four wheels print dark red tread marks on the ground that thin out over the next few blocks driven, stay
 * a while and fade. The port's own ground decals (render/gbh.c gbh_ground_strip, drawn under the first sprite of the
 * world draw); the game's simulation is not touched.
 *
 * Run over = the splat sample (gta2_rumble.c, 12156 bytes) at a near volume while the player drives - the same test
 * as the rumble's bump. Time runs on the game's tick counter (a paused game keeps its tracks).
 */
#include "wr.h"
#include "gta2_options.h"
#include "gta2_state.h"

#include <math.h>
#include <stdint.h>

void gbh_ground_strip(float ax, float ay, float az, float bx, float by, float bz, float w, uint32_t rgba);

#define TICK_PTR 0x005E5BF8u   /* u16, +1 per game tick (docs/re/framerate.md) */
#define NPTS 4096              /* track points kept (4 wheels) */
#define KEEP_TICKS (30 * 30)   /* 30 s at full strength ... */
#define FADE_TICKS (15 * 30)   /* ... then 15 s fading */
#define STEP 0.07f             /* a point every 7 % of a block a wheel moves */
#define BLOOD_BLOCKS 7.0f      /* the blood on the tyres is used up after about this many blocks */
#define WIDTH 0.075f           /* a tyre's print, blocks */

typedef struct pt { float x, y, z, a; uint32_t tick; uint32_t track; } pt;

static pt g_pts[NPTS];
static int g_head, g_count;           /* ring: oldest at (g_head - g_count) */
static uint32_t g_ticks;              /* the game's tick counter widened to 32 bits */
static uint16_t g_last_tick16;
static int g_tick_init;

static uint32_t g_car;                /* the bloody car, 0 = none */
static float g_blood;                 /* blood left on its tyres, 1 = fresh */
static uint32_t g_track_base = 1;     /* track ids: base + wheel */
static float g_last[4][3];            /* each wheel's last point */
static int g_have_last[4];
static uint32_t g_rng = 0x2545F491u;

static float rnd01(void)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return (float)(g_rng >> 8) / 16777216.0f;
}

static float q14(uint32_t v) { return (float)(int32_t)v / 16384.0f; }

/* the splat sample started (gta2_rumble.c): now and then the player's tyres take blood */
void gta2_bloodtracks_splat(float vol)
{
    if (!opt_get(OPT_MORE_BLOOD) || vol < 0.3f || !gta2_player_driving())
        return;
    g_rng ^= wr_time_ms() * 2654435761u;
    if (rnd01() > 0.55f)
        return;   /* "ab und zu": about every second person run over */
    uint32_t car = wr_rd32(gta2_player_ped() + 0x16C);
    if (!car)
        return;
    float b = 0.55f + 0.45f * rnd01();
    if (car != g_car) {
        g_car = car;
        g_blood = 0;
    }
    if (g_blood < b)
        g_blood = b;
    g_track_base += 4;   /* fresh tracks: no strip back to the last ones */
    for (int i = 0; i < 4; i++)
        g_have_last[i] = 0;
}

static void ticks_update(void)
{
    uint16_t t = wr_rd16(TICK_PTR);
    if (!g_tick_init) {
        g_tick_init = 1;
        g_last_tick16 = t;
    }
    g_ticks += (uint16_t)(t - g_last_tick16);
    g_last_tick16 = t;
}

static void add_point(float x, float y, float z, float a, uint32_t track)
{
    g_pts[g_head] = (pt){ x, y, z, a, g_ticks, track };
    g_head = (g_head + 1) % NPTS;
    if (g_count < NPTS)
        g_count++;
}

/* the bloody car's wheels: new points where they moved on */
static void wheels_update(void)
{
    if (!g_car)
        return;
    uint32_t c = g_car;
    if (!wr_mem_valid(c, 0xBC) || g_blood <= 0.0f) {
        g_car = 0;
        return;
    }
    uint32_t spr = wr_rd32(c + 0x50);
    if (!spr || !wr_mem_valid(spr, 0x40)) {
        g_car = 0;
        return;
    }
    float cx = q14(wr_rd32(spr + 0x14)), cy = q14(wr_rd32(spr + 0x18)), cz = q14(wr_rd32(spr + 0x1C));
    float a = (float)(wr_rd16(spr) % 1440u) * (6.28318531f / 1440.0f);
    float fx = sinf(a), fy = cosf(a);   /* forward on the map (gta2_lights.c forward) */
    float sx = fy, sy = -fx;
    /* the car's size from its sprite's corner cache (as gta2_lights.c), a typical car without it */
    float half_len = 0.44f, half_w = 0.22f;
    uint32_t cc = wr_rd32(spr + 4);
    if (cc && wr_mem_valid(cc, 0x2C)) {
        float x0 = q14(wr_rd32(cc + 0x0C)), y0 = q14(wr_rd32(cc + 0x10)), x1 = q14(wr_rd32(cc + 0x14));
        float y1 = q14(wr_rd32(cc + 0x18)), x2 = q14(wr_rd32(cc + 0x1C)), y2 = q14(wr_rd32(cc + 0x20));
        float w = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)) * 0.5f;
        float l = sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1)) * 0.5f;
        if (w > 0.1f && w < 1.5f && l > 0.1f && l < 3.0f) {
            half_w = w;
            half_len = l;
        }
    }
    float moved = 0;
    for (int i = 0; i < 4; i++) {
        float along = (i < 2 ? 0.62f : -0.62f) * half_len, side = (i & 1 ? 0.78f : -0.78f) * half_w;
        float x = cx + fx * along + sx * side, y = cy + fy * along + sy * side;
        if (g_have_last[i]) {
            float dx = x - g_last[i][0], dy = y - g_last[i][1], d = sqrtf(dx * dx + dy * dy);
            if (d > 1.5f || fabsf(cz - g_last[i][2]) > 0.5f) {   /* a jump (respawn, ramp): a new track */
                g_have_last[i] = 0;
            } else if (d < STEP) {
                continue;
            } else if (i == 0) {
                moved = d;
            }
        }
        /* the strength: what is left on the tyre, a little uneven */
        float s = g_blood * (0.8f + 0.2f * rnd01());
        add_point(x, y, cz, g_have_last[i] ? s : 0.0f, g_track_base + (uint32_t)i);
        g_last[i][0] = x;
        g_last[i][1] = y;
        g_last[i][2] = cz;
        g_have_last[i] = 1;
    }
    g_blood -= moved / BLOOD_BLOCKS;
    if (g_blood <= 0.0f)
        g_car = 0;
}

/* per world draw, under the first sprite (render/gbh.c decals_before_sprite) */
void gta2_bloodtracks_draw(void)
{
    if (!opt_get(OPT_MORE_BLOOD)) {
        g_count = 0;
        g_car = 0;
        return;
    }
    ticks_update();
    wheels_update();
    /* drop what has faded out */
    while (g_count > 0) {
        const pt *o = &g_pts[(g_head - g_count + NPTS) % NPTS];
        if (g_ticks - o->tick < KEEP_TICKS + FADE_TICKS)
            break;
        g_count--;
    }
    for (int k = g_count - 1; k > 0; k--) {
        const pt *b = &g_pts[(g_head - k + NPTS) % NPTS];
        /* the same wheel's previous point: the points of the four wheels are interleaved, up to 3 apart */
        const pt *a = NULL;
        for (int j = 1; j <= 4 && k + j <= g_count; j++) {
            const pt *p = &g_pts[(g_head - k - j + 2 * NPTS) % NPTS];
            if (p->track == b->track) {
                a = p;
                break;
            }
        }
        if (!a || b->a <= 0.0f)
            continue;
        uint32_t age = g_ticks - b->tick;
        float f = age < KEEP_TICKS ? 1.0f : 1.0f - (float)(age - KEEP_TICKS) / (float)FADE_TICKS;
        float al = b->a * f * 0.85f;
        if (al <= 0.01f)
            continue;
        /* dark, a little brown (blood on asphalt), darker as it dries */
        float dry = age < KEEP_TICKS ? (float)age / (float)KEEP_TICKS : 1.0f;
        uint32_t r = (uint32_t)(120.0f - 45.0f * dry), g = (uint32_t)(8.0f + 6.0f * dry), bl = (uint32_t)(8.0f + 4.0f * dry);
        gbh_ground_strip(a->x, a->y, a->z, b->x, b->y, b->z, WIDTH, (uint32_t)(al * 255.0f) << 24 | bl << 16 | g << 8 | r);
    }
}
