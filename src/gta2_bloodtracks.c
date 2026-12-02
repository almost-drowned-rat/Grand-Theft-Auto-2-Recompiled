/*
 * GTA 2 Recompiled - MORE BLOOD: bloody tyre tracks (maintainer 2026-12-02). Now and then a pedestrian run over by the
 * player leaves blood on the tyres: from where the person was hit (where the game puts the blood pool) the four
 * wheels print the game's own skid mark (sprites 1067..1070, render/gbh.c gbh_ground_strip) in blood red, solid at
 * first, worn out as the blood on the tyres runs out after a few blocks. The tracks last as long as the blood pool
 * and dry with it (gta2_gameplay.c MORE BLOOD: ~33 s fresh, 20 s drying, 40 s pale). Drawn under the first sprite of
 * the world draw; the game's simulation is not touched.
 *
 * Run over = the splat sample (gta2_rumble.c, 12156 bytes) at a near volume while the player drives - the same test
 * as the rumble's bump. Time runs on the game's tick counter (a paused game keeps its tracks).
 */
#include "wr.h"
#include "gta2_options.h"
#include "gta2_state.h"

#include <math.h>
#include <stddef.h>
#include <stdint.h>

void gbh_ground_strip(float ax, float ay, float az, float bx, float by, float bz, float w, float v0, float v1,
                      int stage, uint32_t rgba);
uint32_t gbh_blood_rgba(void);   /* render/gbh.c: the blood pool's colour (RGBA bytes), 0 = unknown */

#define TICK_PTR 0x005E5BF8u   /* u16, +1 per game tick (docs/re/framerate.md), 30 per second */
#define NPTS 4096              /* track points kept (4 wheels) */
/* the blood pool's MORE BLOOD life (gta2_gameplay.c): fresh, drying (darker, thinner), pale, gone */
#define FRESH_TICKS 1000
#define DRY_TICKS 600
#define PALE_TICKS 1200
#define GONE_TICKS 60
#define SPRITE_LEN (24.0f / 64.0f)   /* the skid sprite's length in blocks (4 x 24 texels, 64 texels per block) */
#define STEP (SPRITE_LEN / 6.0f)     /* a point every sixth of the sprite */
#define WIDTH (4.0f / 64.0f)         /* the sprite's width */
/* the blood on the tyres is used up after a random length per person run over (maintainer 2026-12-02) */
#define LEN_MIN 1.2f
#define LEN_MAX 5.0f

typedef struct pt { float x, y, z, a; uint32_t tick, track; uint8_t row, stage; } pt;

static pt g_pts[NPTS];
static int g_head, g_count;           /* ring: oldest at (g_head - g_count) */
static uint32_t g_ticks;              /* the game's tick counter widened to 32 bits */
static uint16_t g_last_tick16;
static int g_tick_init;

static uint32_t g_car;                /* the bloody car, 0 = none */
static float g_blood, g_blood0;       /* blood left on its tyres / at the start */
static float g_len;                   /* blocks until it is used up, this time */
static float g_hit[3];                /* where the person was hit */
static float g_hit_f[2];              /* the car's forward then */
static uint32_t g_track_base = 1;     /* track ids: base + wheel */
static float g_last[4][3];            /* each wheel's last point */
static int g_have_last[4];
static uint8_t g_row[4];
static uint32_t g_rng = 0x2545F491u;

static float rnd01(void)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return (float)(g_rng >> 8) / 16777216.0f;
}

static float q14(uint32_t v) { return (float)(int32_t)v / 16384.0f; }

typedef struct car_pose { float cx, cy, cz, fx, fy, sx, sy, half_len, half_w; } car_pose;

static int car_pose_of(uint32_t c, car_pose *p)
{
    if (!c || !wr_mem_valid(c, 0xBC))
        return 0;
    uint32_t spr = wr_rd32(c + 0x50);
    if (!spr || !wr_mem_valid(spr, 0x40))
        return 0;
    p->cx = q14(wr_rd32(spr + 0x14));
    p->cy = q14(wr_rd32(spr + 0x18));
    p->cz = q14(wr_rd32(spr + 0x1C));
    float a = (float)(wr_rd16(spr) % 1440u) * (6.28318531f / 1440.0f);
    p->fx = sinf(a);   /* forward on the map (gta2_lights.c forward) */
    p->fy = cosf(a);
    p->sx = p->fy;
    p->sy = -p->fx;
    /* the car's size from its sprite's corner cache (as gta2_lights.c), a typical car without it */
    p->half_len = 0.44f;
    p->half_w = 0.22f;
    uint32_t cc = wr_rd32(spr + 4);
    if (cc && wr_mem_valid(cc, 0x2C)) {
        float x0 = q14(wr_rd32(cc + 0x0C)), y0 = q14(wr_rd32(cc + 0x10)), x1 = q14(wr_rd32(cc + 0x14));
        float y1 = q14(wr_rd32(cc + 0x18)), x2 = q14(wr_rd32(cc + 0x1C)), y2 = q14(wr_rd32(cc + 0x20));
        float w = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)) * 0.5f;
        float l = sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1)) * 0.5f;
        if (w > 0.1f && w < 1.5f && l > 0.1f && l < 3.0f) {
            p->half_w = w;
            p->half_len = l;
        }
    }
    return 1;
}

static void wheel_at(const car_pose *p, int i, float *x, float *y)
{
    float along = (i < 2 ? 0.62f : -0.62f) * p->half_len, side = (i & 1 ? 0.75f : -0.75f) * p->half_w;
    *x = p->cx + p->fx * along + p->sx * side;
    *y = p->cy + p->fy * along + p->sy * side;
}

static void add_point(float x, float y, float z, float a, uint32_t track, uint8_t row, uint8_t stage)
{
    g_pts[g_head] = (pt){ x, y, z, a, g_ticks, track, row, stage };
    g_head = (g_head + 1) % NPTS;
    if (g_count < NPTS)
        g_count++;
}

/* the splat sample started (gta2_rumble.c): now and then the player's tyres take blood */
void gta2_bloodtracks_splat(float vol)
{
    if (!opt_get(OPT_MORE_BLOOD) || vol < 0.3f || !gta2_player_driving())
        return;
    g_rng ^= wr_time_ms() * 2654435761u;
    if (rnd01() > 0.55f)
        return;   /* "ab und zu": about every second person run over */
    uint32_t car = wr_rd32(gta2_player_ped() + 0x16C);
    car_pose p;
    if (!car_pose_of(car, &p))
        return;
    /* the person is hit by the front of the car: there the pool and the tracks begin */
    g_hit[0] = p.cx + p.fx * p.half_len * 0.8f;
    g_hit[1] = p.cy + p.fy * p.half_len * 0.8f;
    g_hit[2] = p.cz;
    g_car = car;
    g_blood = g_blood0 = 0.6f + 0.4f * rnd01();
    g_len = LEN_MIN + (LEN_MAX - LEN_MIN) * rnd01();
    g_track_base += 4;
    for (int i = 0; i < 4; i++) {
        /* each wheel's track starts at the hit, at its own side; the first strip runs from there to the wheel */
        float side = (i & 1 ? 0.75f : -0.75f) * p.half_w;
        g_last[i][0] = g_hit[0] + p.sx * side;
        g_last[i][1] = g_hit[1] + p.sy * side;
        g_last[i][2] = g_hit[2];
        g_row[i] = (uint8_t)(rnd01() * 6.0f);
        /* the front wheels are on the person now; the rear ones start when they get there (wheels_update) */
        g_have_last[i] = i < 2;
        if (i < 2)
            add_point(g_last[i][0], g_last[i][1], g_last[i][2], 0.0f, g_track_base + (uint32_t)i, g_row[i], 0);
    }
    g_hit_f[0] = p.fx;
    g_hit_f[1] = p.fy;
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

/* the bloody car's wheels: new points where they moved on */
static void wheels_update(void)
{
    car_pose p;
    if (!g_car || g_blood <= 0.0f || !car_pose_of(g_car, &p)) {
        g_car = 0;
        return;
    }
    float moved = 0;
    for (int i = 0; i < 4; i++) {
        float x, y;
        wheel_at(&p, i, &x, &y);
        if (!g_have_last[i] && i >= 2 && g_car) {
            /* a rear wheel reaches the place of the hit: its track starts there */
            if ((x - g_last[i][0]) * g_hit_f[0] + (y - g_last[i][1]) * g_hit_f[1] < 0.0f)
                continue;
            if ((x - g_last[i][0]) * (x - g_last[i][0]) + (y - g_last[i][1]) * (y - g_last[i][1]) > 4.0f)
                continue;   /* never got there (reversed away) */
            g_have_last[i] = 1;
            add_point(g_last[i][0], g_last[i][1], g_last[i][2], 0.0f, g_track_base + (uint32_t)i, g_row[i], 0);
        }
        float dx = x - g_last[i][0], dy = y - g_last[i][1], d = sqrtf(dx * dx + dy * dy);
        if (d > 2.5f || fabsf(p.cz - g_last[i][2]) > 0.5f) {   /* a jump (respawn, ramp): this wheel stops */
            g_have_last[i] = 0;
            continue;
        }
        if (!g_have_last[i] || d < STEP)
            continue;
        /* long moves (fast cars) are cut into sprite-sixths, so the skid's texture runs along the track */
        int n = (int)(d / STEP);
        if (n > 40)
            n = 40;
        for (int k = 1; k <= n; k++) {
            float f = (float)k / (float)n;
            float s = g_blood / g_blood0;   /* 1 = fresh blood on the tyre .. 0 = used up */
            /* the sprite's stage: solid while there is plenty, then worn out (the game's own four stages) */
            uint8_t stage = s > 0.7f ? 0 : s > 0.45f ? 1 : s > 0.2f ? 2 : 3;
            g_row[i] = (uint8_t)((g_row[i] + 1) % 6);
            add_point(g_last[i][0] + dx * f, g_last[i][1] + dy * f, p.cz, 0.55f + 0.45f * s,
                      g_track_base + (uint32_t)i, g_row[i], stage);
        }
        g_last[i][0] = x;
        g_last[i][1] = y;
        g_last[i][2] = p.cz;
        if (i == 2)
            moved = d;   /* a rear wheel: the distance the blood is worn off */
    }
    g_blood -= moved / g_len * g_blood0;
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
    while (g_count > 0) {   /* gone with their blood */
        const pt *o = &g_pts[(g_head - g_count + NPTS) % NPTS];
        if (g_ticks - o->tick < FRESH_TICKS + DRY_TICKS + PALE_TICKS + GONE_TICKS)
            break;
        g_count--;
    }
    for (int k = g_count - 1; k > 0; k--) {
        const pt *b = &g_pts[(g_head - k + NPTS) % NPTS];
        /* the same wheel's previous point: the four wheels' points are interleaved in runs of up to 40 */
        const pt *a = NULL;
        for (int j = 1; j <= 160 && k + j <= g_count; j++) {
            const pt *p = &g_pts[(g_head - k - j + 2 * NPTS) % NPTS];
            if (p->track == b->track) {
                a = p;
                break;
            }
        }
        if (!a)
            continue;
        /* as the blood pool: fresh, then darker and thinner while drying, then a pale stain, then gone */
        uint32_t age = g_ticks - b->tick;
        float tint = 1.0f, al = 1.0f;
        if (age >= FRESH_TICKS) {
            float t = (float)(age - FRESH_TICKS) / (float)DRY_TICKS;
            if (t > 1.0f) t = 1.0f;
            tint = 1.0f - 0.45f * t;
            al = 1.0f - 0.6f * t;
        }
        if (age >= FRESH_TICKS + DRY_TICKS + PALE_TICKS)
            al *= 1.0f - (float)(age - FRESH_TICKS - DRY_TICKS - PALE_TICKS) / (float)GONE_TICKS;
        al *= b->a;
        if (al <= 0.01f)
            continue;
        /* (maintainer 2026-12-02) the blood pool's own colour, a little darker */
        uint32_t c = gbh_blood_rgba();
        if (!c)
            c = 0xFF0A0C8Cu;   /* until a pool was drawn: a dark blood red */
        float k = 0.78f * tint;
        uint32_t r = (uint32_t)((float)(c & 0xFF) * k), g = (uint32_t)((float)(c >> 8 & 0xFF) * k),
                 bl = (uint32_t)((float)(c >> 16 & 0xFF) * k);
        float v0 = (float)b->row / 6.0f;
        gbh_ground_strip(a->x, a->y, a->z, b->x, b->y, b->z, WIDTH, v0, v0 + 1.0f / 6.0f, b->stage,
                         (uint32_t)(al * 255.0f) << 24 | bl << 16 | g << 8 | r);
    }
}
