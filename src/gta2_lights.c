/*
 * GTA 2 Recompiled - ENHANCED LIGHTING: the port's own lights for each world draw (render/gbh.c gbh_synth_add,
 * docs/re/lighting.md). The game's own lights (street lamps, neon, traffic signals) come through gbh_AddLight;
 * here: car headlights as spot lights and brake lights, from the car list and the cars' light deltas
 * (docs/re/car_lights.md: car+8 bit 6 / 23 headlights, 5 / 22 brake lights - so damage and DAY / NIGHT, which
 * switch those bits, switch these lights too). Glows (fire, explosions, muzzle flashes) are made in gbh.c.
 */
#include "wr.h"
#include "gta2_options.h"

#include <math.h>
#include <stdlib.h>

void gbh_synth_add(float x, float y, float z, float r, float g, float b, float intensity, float radius, float dx,
                   float dy, float dz, float cosc);

#define CAR_POOL_PTR 0x005E4CA0u   /* +4 active list head, link car+0x4C (docs/re/minimap.md 9) */
#define CAR_N 306

static float q14(uint32_t v) { return (float)(int32_t)v / 16384.0f; }

static int car_wrecked(uint32_t c)
{
    uint32_t st = wr_rd32(c + 0x88);
    return (int16_t)wr_rd16(c + 0x74) >= 0x7D00 || st == 5 || st == 6;
}

/* Ang16 heading (0..1439) -> the car's forward direction on the map (x right, y down): (sin, cos) - measured
 * 2026-12-02 against 315 moves of driven cars (every one forward; heading 0 drives +y) */
static void forward(uint32_t ang, float *fx, float *fy)
{
    float a = (float)(ang % 1440u) * (6.28318531f / 1440.0f);
    *fx = sinf(a);
    *fy = cosf(a);
}


/* Where the game draws a car's light deltas (docs/re/car_lights.md): the delta index [style+0x54] (u16 count, then per
 * sprite a pointer to {.., u8 count @+2, count x {u32 data, u16 size, pad} @+4}); a delta's data are runs of
 * {u16 skip, u8 length, pixels} in a 256-wide page (sub_004C0290). The sprite index [style+0x20] has 8 bytes per
 * sprite, +4 / +5 width / height [I]. Result: the centre of the delta's pixels in sprite pixels, -1 if none. */
#define STYLE_PTR 0x00670684u
typedef struct { int ok; float hx, hy, bx, by, w, h; } lamp_pos;
static lamp_pos g_lamps[4096];

static int delta_centre(uint32_t table, uint32_t sprite, int delta, float *cx, float *cy)
{
    if (sprite >= wr_rd16(table))
        return 0;
    uint32_t e = wr_rd32(table + 4 + sprite * 4);
    if (!e || !wr_mem_valid(e, 4) || delta >= (int)wr_rd8(e + 2))
        return 0;
    uint32_t d = wr_rd32(e + 4 + (uint32_t)delta * 8), size = wr_rd16(e + 8 + (uint32_t)delta * 8);
    if (!d || !size || size > 8192 || !wr_mem_valid(d, size))
        return 0;
    double sx = 0, sy = 0;
    uint32_t pos = 0, i = 0, n = 0;
    while (i + 3 <= size) {
        pos += wr_rd16(d + i);
        uint32_t len = wr_rd8(d + i + 2);
        for (uint32_t k = 0; k < len; k++, pos++) {
            sx += (double)(pos % 256u) + 0.5;
            sy += (double)(pos / 256u) + 0.5;
            n++;
        }
        i += 3 + len;
    }
    if (!n)
        return 0;
    *cx = (float)(sx / n);
    *cy = (float)(sy / n);
    return 1;
}

static const lamp_pos *car_lamps(uint32_t sprite)
{
    if (sprite >= 4096)
        return NULL;
    lamp_pos *L = &g_lamps[sprite];
    if (L->ok)
        return L->ok > 0 ? L : NULL;
    L->ok = -1;
    uint32_t st = wr_rd32(STYLE_PTR);
    if (!st || !wr_mem_valid(st, 0x58))
        return NULL;
    uint32_t table = wr_rd32(st + 0x54), idx = wr_rd32(st + 0x20);
    if (!table || !idx || !wr_mem_valid(table, 4) || !wr_mem_valid(idx + sprite * 8, 8))
        return NULL;
    L->w = (float)wr_rd8(idx + sprite * 8 + 4);
    L->h = (float)wr_rd8(idx + sprite * 8 + 5);
    int hb = delta_centre(table, sprite, 6, &L->hx, &L->hy);
    int bb = delta_centre(table, sprite, 5, &L->bx, &L->by);
    if (!bb)
        L->bx = L->by = -1;
    if (hb && L->w > 0 && L->h > 0)
        L->ok = 1;
    if (getenv("GTA2_CAR_LOG"))
        wr_log("lamps: sprite %u %.0fx%.0f head %d %.1f %.1f brake %d %.1f %.1f", sprite, L->w, L->h, hb, L->hx, L->hy,
               bb, L->bx, L->by);
    return L->ok > 0 ? L : NULL;
}

void gta2_lights_world(void)
{
    uint32_t cars = wr_rd32(CAR_POOL_PTR);
    if (!cars || !wr_mem_valid(cars, 8))
        return;
    static int logn = -1;
    if (logn < 0)
        logn = getenv("GTA2_CAR_LOG") ? 400 : 0;
    uint32_t c = wr_rd32(cars + 4);
    for (int k = 0; c && k < CAR_N; k++, c = wr_rd32(c + 0x4C)) {
        if (!wr_mem_valid(c, 0xBC))
            break;
        if (car_wrecked(c))
            continue;
        uint32_t spr = wr_rd32(c + 0x50);
        if (!spr || !wr_mem_valid(spr, 0x40))
            continue;
        float x = q14(wr_rd32(spr + 0x14)), y = q14(wr_rd32(spr + 0x18)), z = q14(wr_rd32(spr + 0x1C));
        uint32_t ang = wr_rd16(spr);
        uint32_t mask = wr_rd32(c + 8);
        if (logn > 0 && wr_rd32(c + 0x54)) {
            uint32_t cc = wr_rd32(spr + 4);
            if (cc && wr_mem_valid(cc, 0x4C)) {
                logn--;
                wr_log("car: %08X model %u ang %u pos %.3f %.3f %.3f mask %08X corners %.3f %.3f | %.3f %.3f | %.3f %.3f | %.3f %.3f",
                       c, wr_rd32(c + 0x84), ang, x, y, z, mask, q14(wr_rd32(cc + 0x0C)), q14(wr_rd32(cc + 0x10)),
                       q14(wr_rd32(cc + 0x14)), q14(wr_rd32(cc + 0x18)), q14(wr_rd32(cc + 0x1C)),
                       q14(wr_rd32(cc + 0x20)), q14(wr_rd32(cc + 0x24)), q14(wr_rd32(cc + 0x28)));
            }
        }
        int head_l = (mask >> 6) & 1, head_r = (mask >> 23) & 1, brake_l = (mask >> 5) & 1, brake_r = (mask >> 22) & 1;
        if (!head_l && !head_r && !brake_l && !brake_r)
            continue;
        float fx, fy;
        forward(ang, &fx, &fy);
        float sxv = fy, syv = -fx;   /* sprite +x on the map (heading 0: +x) */
        /* the car's size from its sprite's corner cache ([spr+4] +0x0C.. four corners, Q14; corner 0 -> 1 is the
         * width, 1 -> 2 the length - e.g. 0.59 x 0.88 blocks); a typical car while the cache is not there */
        float half_len = 0.44f, half_w = 0.3f;
        uint32_t cc = wr_rd32(spr + 4);
        if (cc && wr_mem_valid(cc, 0x2C)) {
            float x0 = q14(wr_rd32(cc + 0x0C)), y0 = q14(wr_rd32(cc + 0x10)), x1 = q14(wr_rd32(cc + 0x14));
            float y1 = q14(wr_rd32(cc + 0x18)), x2 = q14(wr_rd32(cc + 0x1C)), y2 = q14(wr_rd32(cc + 0x20));
            float w = sqrtf((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0)) * 0.5f;
            float l = sqrtf((x2 - x1) * (x2 - x1) + (y2 - y1) * (y2 - y1)) * 0.5f;
            if (w > 0.1f && w < 1.5f && l > 0.1f && l < 3.0f) {
                half_w = w * 0.72f;   /* the lamps sit a little in from the sides */
                half_len = l;
            }
        }
        /* the lamps where the game draws their deltas (cars face down in the sprite: sprite +y = forward, the
         * right-hand lamp is the left one mirrored); the sprite's pixels scaled to the car's size in blocks */
        const lamp_pos *lp = car_lamps(wr_rd16(spr + 0x22));
        for (int side = -1; side <= 1; side += 2) {
            int head = side < 0 ? head_l : head_r, brake = side < 0 ? brake_l : brake_r;
            float hf = half_len, hs = half_w * (float)side, bf = -half_len, bs = hs;
            if (lp) {
                float k = half_len * 2.0f / lp->h;   /* blocks per sprite pixel */
                float hx = side < 0 ? lp->hx : lp->w - lp->hx;
                hf = (lp->hy - lp->h * 0.5f) * k;
                hs = (hx - lp->w * 0.5f) * k;
                if (lp->bx >= 0) {
                    float bx = side < 0 ? lp->bx : lp->w - lp->bx;
                    bf = (lp->by - lp->h * 0.5f) * k;
                    bs = (bx - lp->w * 0.5f) * k;
                }
            }
            if (head) {
                /* a short beam from the lamp onto the street just ahead (maintainer 2026-12-02: much smaller - one
                 * car must not light the whole street) */
                float lx = x + fx * hf + sxv * hs, ly = y + fy * hf + syv * hs;
                /* the beam: soft, wide (+-35 degrees), the two lamps' beams overlap a little ahead of the car */
                gbh_synth_add(lx, ly, z + 0.04f, 1.0f, 0.94f, 0.82f, 0.42f, 1.25f, fx, fy, -0.04f, 0.82f - 10.0f);
                /* the lamp itself glows a little (a tiny soft point, only the lamp's surroundings) */
                gbh_synth_add(lx + fx * 0.03f, ly + fy * 0.03f, z + 0.1f, 1.0f, 0.95f, 0.85f, 0.5f, 0.16f, 0, 0, 0, -3.0f);
            }
            if (brake) {   /* only while the game shows the brake light (bits 5 / 22: braking) */
                float bx = x + fx * bf + sxv * bs, by = y + fy * bf + syv * bs;
                gbh_synth_add(bx, by, z + 0.03f, 1.0f, 0.1f, 0.06f, 0.4f, 0.4f, -fx, -fy, -0.05f, 0.75f - 10.0f);
            }
        }
    }
}
