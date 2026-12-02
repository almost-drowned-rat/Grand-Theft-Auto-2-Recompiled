/*
 * GTA 2 Recompiled - ENHANCED LIGHTING: smoke from burning cars (maintainer 2026-12-02). A car on fire shows the
 * game's small flames (sprites 953..958 - the same as a gun's muzzle flash - and 821..828) on its body; the game draws
 * no smoke for them. Each stage of a fire (light, big) decides by chance whether it smokes ("einmal mit, einmal ohne
 * Rauch"; a smoking stage may be followed by one without, and the other way round); a smoking fire sends dark puffs up from its flames that drift, grow and thin out, more for
 * more flames. The puffs are the port's own (render/gbh.c gbh_puff), lit like the ground (the fire lights them from
 * below at night).
 *
 * A flame belongs to a car when it lies on the car's body for a few frames in a row: a muzzle flash next to a car
 * blinks once. render/gbh.c asks gta2_carfire_on_car, so a burning car's flames get the fire's light, not the
 * muzzle flash's glow. Time runs on the game's ticks (a paused game keeps its smoke still).
 */
#include "wr.h"

#include <math.h>
#include <stdint.h>

int gta2_car_pose(uint32_t c, float o[7]);   /* gta2_bloodtracks.c: centre xyz, forward xy, half length, half width */
void gbh_puff(float x, float y, float z, float size, float rot, uint32_t rgba);   /* render/gbh.c */
void gta2_fx_embers(float x, float y, float z, int n, int big);                    /* gta2_fx.c */
void gta2_fx_sparks(float x, float y, float z, int n, float dirx, float diry);

#define TICK_PTR 0x005E5BF8u       /* u16, +1 per game tick, 30 per second */
#define CAR_POOL_PTR 0x005E4CA0u   /* +4 active list head, link car+0x4C, +8 the 306 cars x 0xBC */
#define CAR_N 306
#define NNOTE 256
#define NPUFF 480
#define BURN_ON 4                  /* frames with flames on it: the car burns */
#define BURN_OFF 20                /* frames without: the fire is out */

typedef struct note { float x, y, z; int big; } note;   /* big: 821..828, else the small flames 953..958 */
static note g_note[NNOTE];
static int g_nnote;

typedef struct carfire {
    uint16_t burn, miss;
    uint8_t smoke;                 /* this stage smokes (chance, per stage) */
    int8_t stage;                  /* 0 light (small flames), 1 big, -1 not yet decided */
    uint16_t stage_frames;         /* frames the flames have looked like the other stage */
    float lx, ly;                  /* the flames' centre on the car (along, across) */
    float flames;                  /* how many flames (smoothed): a light or a big fire */
    float acc;                     /* puffs due */
    float eacc;                    /* embers due */
    float px, py, vx, vy;          /* a moment ago: position, speed per tick (a crash = a sudden stop: sparks) */
    uint32_t vtick, crash_tick;
    uint8_t vok;
} carfire;
static carfire g_car[CAR_N];

typedef struct burn { float cx, cy, cz, fx, fy, hl, hw; } burn;
static burn g_burn[64];
static int g_nburn;

typedef struct puff { float x, y, z, vx, vy, size0, size1, rot, spin; uint32_t born, life; } puff;
static puff g_puff[NPUFF];
static int g_npuff;

static uint32_t g_ticks;
static uint16_t g_last16;
static int g_tinit;
static uint32_t g_rng = 0x6C8E9CF5u;

static float rnd01(void)
{
    g_rng ^= g_rng << 13;
    g_rng ^= g_rng >> 17;
    g_rng ^= g_rng << 5;
    return (float)(g_rng >> 8) / 16777216.0f;
}

void gta2_carfire_note(float x, float y, float z, int big)
{
    if (g_nnote < NNOTE)
        g_note[g_nnote++] = (note){ x, y, z, big };
}

int gta2_carfire_on_car(float x, float y, float z)
{
    for (int i = 0; i < g_nburn; i++) {
        const burn *b = &g_burn[i];
        float dx = x - b->cx, dy = y - b->cy;
        float al = dx * b->fx + dy * b->fy, ac = dx * b->fy - dy * b->fx;
        if (fabsf(al) < b->hl + 0.15f && fabsf(ac) < b->hw + 0.15f && fabsf(z - b->cz) < 1.0f)
            return 1;
    }
    return 0;
}

static void spawn(const float o[7], const carfire *f)
{
    if (g_npuff >= NPUFF)
        return;
    puff *p = &g_puff[g_npuff++];
    float sx = o[4], sy = -o[3];   /* across */
    float al = f->lx + (rnd01() - 0.5f) * 0.25f, ac = f->ly + (rnd01() - 0.5f) * 0.2f;
    p->x = o[0] + o[3] * al + sx * ac;
    p->y = o[1] + o[4] * al + sy * ac;
    p->z = o[2] + 0.25f;
    /* a light wind, a little different for each puff */
    p->vx = 0.006f + (rnd01() - 0.5f) * 0.008f;
    p->vy = -0.004f + (rnd01() - 0.5f) * 0.008f;
    float big = f->flames > 6.0f ? 1.0f : f->flames / 6.0f;   /* a big fire: bigger puffs */
    p->size0 = 0.14f + 0.08f * big;
    p->size1 = 0.6f + 0.45f * big + 0.2f * rnd01();
    p->rot = rnd01() * 6.2832f;
    p->spin = (rnd01() - 0.5f) * 0.04f;
    p->born = g_ticks;
    p->life = (uint32_t)(55.0f + 35.0f * rnd01() + 25.0f * big);
}

/* world end (render/gbh.c gbh_daynight_world_end): this frame's flames onto the cars, then the smoke */
void gta2_carfire_draw(void)
{
    uint16_t t16 = wr_rd16(TICK_PTR);
    if (!g_tinit) {
        g_tinit = 1;
        g_last16 = t16;
    }
    uint32_t dt = (uint16_t)(t16 - g_last16);
    if (dt > 30)
        dt = 30;   /* a load or a long pause: no burst */
    g_last16 = t16;
    g_ticks += dt;

    g_nburn = 0;
    uint32_t cars = wr_rd32(CAR_POOL_PTR);
    if (cars && wr_mem_valid(cars, 8)) {
        uint32_t c = wr_rd32(cars + 4);
        for (int n = 0; c && n < CAR_N; n++, c = wr_rd32(c + 0x4C)) {
            if (!wr_mem_valid(c, 0xBC))
                break;
            uint32_t o8 = c - (cars + 8);
            if (o8 % 0xBCu || o8 / 0xBCu >= CAR_N)
                continue;
            carfire *f = &g_car[o8 / 0xBCu];
            float o[7];
            if (!gta2_car_pose(c, o)) {
                f->burn = 0;
                continue;
            }
            /* a crash: fast a moment ago, nearly stopped now (no normal brake does that in a tick or two) */
            if (dt) {
                float vx = (o[0] - f->px) / (float)dt, vy = (o[1] - f->py) / (float)dt;
                float v0 = sqrtf(f->vx * f->vx + f->vy * f->vy), v1 = sqrtf(vx * vx + vy * vy);
                if (f->vok && v0 > 0.06f && v0 < 0.6f && v1 < v0 * 0.35f && g_ticks - f->crash_tick > 15) {
                    f->crash_tick = g_ticks;
                    float dx = f->vx / v0, dy = f->vy / v0;
                    /* where it hit: the end it was driving to */
                    float sgn = dx * o[3] + dy * o[4] >= 0 ? 1.0f : -1.0f;
                    gta2_fx_sparks(o[0] + o[3] * o[5] * sgn, o[1] + o[4] * o[5] * sgn, o[2],
                                   6 + (int)(v0 * 80.0f), dx, dy);
                }
                f->vok = v1 < 0.6f;   /* a jump (respawn, warp) is no speed */
                f->vx = vx;
                f->vy = vy;
                f->px = o[0];
                f->py = o[1];
            }
            float sx = o[4], sy = -o[3], sal = 0, sac = 0;
            int k = 0, kbig = 0;
            for (int i = 0; i < g_nnote; i++) {
                float dx = g_note[i].x - o[0], dy = g_note[i].y - o[1];
                float al = dx * o[3] + dy * o[4], ac = dx * sx + dy * sy;
                if (fabsf(al) < o[5] + 0.1f && fabsf(ac) < o[6] + 0.1f && fabsf(g_note[i].z - o[2]) < 1.0f) {
                    sal += al;
                    sac += ac;
                    k++;
                    kbig += g_note[i].big;
                }
            }
            if (k) {
                if (f->burn < 1000)
                    f->burn++;
                f->miss = 0;
                if (f->burn == 1) {
                    f->lx = sal / (float)k;
                    f->ly = sac / (float)k;
                    f->flames = (float)k;
                    f->acc = 0;
                }
                f->lx += (sal / (float)k - f->lx) * 0.1f;
                f->ly += (sac / (float)k - f->ly) * 0.1f;
                f->flames += ((float)k - f->flames) * 0.1f;
                if (f->burn == 1)
                    f->stage = -1;
                /* the stage it shows: light or big; every stage decides anew whether it smokes (maintainer
                 * 2026-12-02: a smoking car may burn on without smoke, and the other way round) */
                int st = kbig * 2 >= k ? 1 : 0;
                if (f->stage >= 0 && st != f->stage)
                    f->stage_frames++;
                else
                    f->stage_frames = 0;
                if (f->burn >= BURN_ON && (f->stage < 0 || f->stage_frames >= 10)) {
                    f->stage = (int8_t)st;
                    f->stage_frames = 0;
                    g_rng ^= wr_time_ms() * 2654435761u ^ c;
                    f->smoke = rnd01() < 0.5f;
                }
            } else if (f->burn && ++f->miss > BURN_OFF) {
                f->burn = 0;
            }
            if (f->burn < BURN_ON)
                continue;
            if (g_nburn < 64)
                g_burn[g_nburn++] = (burn){ o[0], o[1], o[2], o[3], o[4], o[5], o[6] };
            {   /* embers: a few from a light fire, more from a big one */
                float al = f->lx, ac = f->ly;
                f->eacc += (float)dt * (f->stage == 1 ? 3.0f : 1.0f);   /* (maintainer 2026-12-02: 10x the embers) */
                int ne = (int)f->eacc;
                f->eacc -= (float)ne;
                if (ne)
                    gta2_fx_embers(o[0] + o[3] * al + o[4] * ac, o[1] + o[4] * al - o[3] * ac, o[2] + 0.2f, ne,
                                   f->stage == 1);
            }
            if (!f->smoke)
                continue;
            /* puffs per tick: a light fire a thin trail, a big one a thick column */
            f->acc += (float)dt * (0.18f + 0.06f * (f->flames > 8.0f ? 8.0f : f->flames));
            while (f->acc >= 1.0f) {
                f->acc -= 1.0f;
                spawn(o, f);
            }
        }
    }
    /* burning people (the big flames, not on a burning car): now and then an ember */
    for (int i = 0; i < g_nnote; i++)
        if (g_note[i].big && dt && !gta2_carfire_on_car(g_note[i].x, g_note[i].y, g_note[i].z)) {
            int ne = (int)(0.6f * (float)dt + rnd01());   /* (maintainer 2026-12-02: 10x the embers) */
            if (ne)
                gta2_fx_embers(g_note[i].x, g_note[i].y, g_note[i].z, ne, 0);
        }
    g_nnote = 0;

    /* the puffs: drift, rise, grow, thin out; oldest first (the newest on top) */
    int w = 0;
    for (int i = 0; i < g_npuff; i++) {
        puff *p = &g_puff[i];
        uint32_t age = g_ticks - p->born;
        if (age >= p->life)
            continue;
        p->x += p->vx * (float)dt;
        p->y += p->vy * (float)dt;
        p->z += 0.01f * (float)dt;
        p->rot += p->spin * (float)dt;
        g_puff[w++] = *p;
    }
    g_npuff = w;
    for (int i = 0; i < g_npuff; i++) {
        const puff *p = &g_puff[i];
        float a = (float)(g_ticks - p->born) / (float)p->life;
        float size = p->size0 + (p->size1 - p->size0) * sqrtf(a);
        float dens = (a < 0.08f ? a / 0.08f : 1.0f) * (1.0f - a) * (1.0f - a) * 0.62f;
        /* dark at the fire, greyer as it thins */
        float g = 40.0f + 55.0f * a;
        uint32_t gr = (uint32_t)g, al = (uint32_t)(dens * 255.0f);
        gbh_puff(p->x, p->y, p->z, size, p->rot, al << 24 | (gr - 3) << 16 | (gr - 1) << 8 | gr);
    }
}
