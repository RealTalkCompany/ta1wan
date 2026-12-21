/* h1 - PLUNK: a drum machine of recordings. Twelve hits, one on every note of the octave as on BONK (the
 * octave you play it in tunes it), each a real thing struck once (plunk_data.c, docs/SAMPLES.md). The
 * picture is one steel tongue drum sat in the grass of a small garden in the rain, a stone lantern and a
 * bamboo fence behind it: a note is a fat drop landing on one of its twelve tongues, which lights, throws
 * a crown of water and sends rings over the steel. The algorithm is the kit, and it changes the weather:
 * in CHIME's snow a note is a puff of powder, and in DICE, where the rain falls upward, the water leaves
 * the drum with it.
 *
 *   C kick  C# rim  D snare  D# clap  E low tom  F mid tom  F# hat  G high tom
 *   G# shaker  A bell  A# open hat  B crash
 *
 *   K1 TUNE    every hit up or down                    the drum shrinks or grows
 *   K2 DECAY   how long they ring                      how far the rings go, how long a tongue glows
 *   K3 WIND    each hit a little off its pitch, and    the rain slants, the garden leans
 *              wavering; further apart, left to right
 *   K4 STORM   every hit lands with a splash, harder   more rain, bigger crowns, and at the top lightning
 */
#include "internal.h"
#include "dsp.h"
#include "plunk_data.h"
#include "tw_art.h"

/* ---- sound ------------------------------------------------------------------------------ */
enum { KICK, RIM, SNARE, CLAP, TOML, TOMM, HAT, TOMH, SHAKE, COW, OHAT, CRASH, NDRUM };

typedef struct Slot {
    uint8_t zone;
    int8_t semis5;                               /* fifths of a semitone */
    uint8_t level, dec;                          /* percent */
} Slot;

#define TW_DICE 0                                /* (台灣之聲) all eight algorithms are whole kits of our own: h1's
                                                  * TAPE, TINY and DICE tricks on top of other kits are not here */
#define NKIT 8
static const Slot KITS[NKIT][NDRUM] = {
    {   /* TEMPLE: the band that walks with the palanquin; our own hits (see tools/samples/sources.py "mazu") */
        {VZ_MZDRUM, 0, 125, 100}, {VZ_MZBAN, 0, 100, 100}, {VZ_MZPOP1, 0, 90, 100}, {VZ_MZPOP2, 0, 115, 100},
        {VZ_MZTONGL, 0, 125, 100}, {VZ_MZTONGM, 0, 150, 100}, {VZ_MZCYMM, 0, 80, 35}, {VZ_MZTONGH, 0, 115, 100},
        {VZ_MZBELL, 0, 80, 100}, {VZ_MZGONGS, 0, 230, 100}, {VZ_MZCYMO, 0, 200, 100}, {VZ_MZGONGB, 0, 110, 100},
    },
    {   /* the band heard from down the road */
        {VZ_MFAR01, 0, 125, 100}, {VZ_MFAR02, 0, 100, 100}, {VZ_MFAR03, 0, 90, 100}, {VZ_MFAR04, 0, 115, 100},
        {VZ_MFAR05, 0, 125, 100}, {VZ_MFAR06, 0, 150, 100}, {VZ_MFAR07, 0, 80, 35}, {VZ_MFAR08, 0, 115, 100},
        {VZ_MFAR09, 0, 80, 100}, {VZ_MFAR10, 0, 230, 100}, {VZ_MFAR11, 0, 200, 100}, {VZ_MFAR12, 0, 110, 100},
    },
    {   /* close and dry, no room at all */
        {VZ_MDRY01, 0, 125, 100}, {VZ_MDRY02, 0, 100, 100}, {VZ_MDRY03, 0, 90, 100}, {VZ_MDRY04, 0, 115, 100},
        {VZ_MDRY05, 0, 125, 100}, {VZ_MDRY06, 0, 150, 100}, {VZ_MDRY07, 0, 80, 35}, {VZ_MDRY08, 0, 115, 100},
        {VZ_MDRY09, 0, 80, 100}, {VZ_MDRY10, 0, 230, 100}, {VZ_MDRY11, 0, 200, 100}, {VZ_MDRY12, 0, 110, 100},
    },
    {   /* the big drum leads */
        {VZ_MBIG01, 0, 125, 100}, {VZ_MBIG02, 0, 100, 100}, {VZ_MBIG03, 0, 90, 100}, {VZ_MBIG04, 0, 115, 100},
        {VZ_MBIG05, 0, 125, 100}, {VZ_MBIG06, 0, 150, 100}, {VZ_MBIG07, 0, 80, 35}, {VZ_MBIG08, 0, 115, 100},
        {VZ_MBIG09, 0, 80, 100}, {VZ_MBIG10, 0, 230, 100}, {VZ_MBIG11, 0, 200, 100}, {VZ_MBIG12, 0, 110, 100},
    },
    {   /* the cymbals and gongs lead */
        {VZ_MCYM01, 0, 125, 100}, {VZ_MCYM02, 0, 100, 100}, {VZ_MCYM03, 0, 90, 100}, {VZ_MCYM04, 0, 115, 100},
        {VZ_MCYM05, 0, 125, 100}, {VZ_MCYM06, 0, 150, 100}, {VZ_MCYM07, 0, 80, 35}, {VZ_MCYM08, 0, 115, 100},
        {VZ_MCYM09, 0, 80, 100}, {VZ_MCYM10, 0, 230, 100}, {VZ_MCYM11, 0, 200, 100}, {VZ_MCYM12, 0, 110, 100},
    },
    {   /* firecrackers going off with it */
        {VZ_MFIRE01, 0, 125, 100}, {VZ_MFIRE02, 0, 100, 100}, {VZ_MFIRE03, 0, 90, 100}, {VZ_MFIRE04, 0, 115, 100},
        {VZ_MFIRE05, 0, 125, 100}, {VZ_MFIRE06, 0, 150, 100}, {VZ_MFIRE07, 0, 80, 35}, {VZ_MFIRE08, 0, 115, 100},
        {VZ_MFIRE09, 0, 80, 100}, {VZ_MFIRE10, 0, 230, 100}, {VZ_MFIRE11, 0, 200, 100}, {VZ_MFIRE12, 0, 110, 100},
    },
    {   /* the electric-organ truck band */
        {VZ_MELEC01, 0, 125, 100}, {VZ_MELEC02, 0, 100, 100}, {VZ_MELEC03, 0, 90, 100}, {VZ_MELEC04, 0, 115, 100},
        {VZ_MELEC05, 0, 125, 100}, {VZ_MELEC06, 0, 150, 100}, {VZ_MELEC07, 0, 80, 35}, {VZ_MELEC08, 0, 115, 100},
        {VZ_MELEC09, 0, 80, 100}, {VZ_MELEC10, 0, 230, 100}, {VZ_MELEC11, 0, 200, 100}, {VZ_MELEC12, 0, 110, 100},
    },
    {   /* a night procession, long tails */
        {VZ_MNIGHT01, 0, 125, 100}, {VZ_MNIGHT02, 0, 100, 100}, {VZ_MNIGHT03, 0, 90, 100}, {VZ_MNIGHT04, 0, 115, 100},
        {VZ_MNIGHT05, 0, 125, 100}, {VZ_MNIGHT06, 0, 150, 100}, {VZ_MNIGHT07, 0, 80, 35}, {VZ_MNIGHT08, 0, 115, 100},
        {VZ_MNIGHT09, 0, 80, 100}, {VZ_MNIGHT10, 0, 230, 100}, {VZ_MNIGHT11, 0, 200, 100}, {VZ_MNIGHT12, 0, 110, 100},
    },
};

/* (台灣之聲) each kit's level against h1's own kits, set by ear-less measurement: RMS of the same phrase */
static const f32 KGAIN[NKIT] = {0.5f, 0.45f, 0.55f, 0.35f, 0.45f, 0.55f, 0.3f, 0.45f};

static struct {
    int algo;
    f32 tune, dec, wind, storm, wow;
} K;
static uint32_t dice = 0x51D1CEu;

static void plunk_block(const Blk *b)
{
    K.algo = b->algo & 7;
    K.tune = (b->k[0] - 0.5f) * 24.0f;
    K.dec = exp2fx((b->k[1] - 0.5f) * 5.0f);
    K.wind = b->k[2];
    K.storm = b->k[3];
    K.wow = tsin(b->time * 0.7f) + 0.5f * tsin(b->time * 2.3f);
}

static void plunk_note(Voice *v, const Blk *b)
{
    int type = v->note % 12, kit = K.algo < NKIT ? K.algo : 0;
    const Slot *sl = &KITS[kit][type];
    uint32_t zone = sl->zone;
    f32 semis = (f32)sl->semis5 * 0.2f;
    (void)b;
    if (!v->u[0]) v->u[0] = 0x71BE0DEu + v->idx * 977u;
    if (TW_DICE && K.algo == 7) {                /* DICE: any hit of them all, and where it lands is its own business */
        zone = (rng_next(&dice) >> 8) % VZ_N;
        semis = (f32)((int)((rng_next(&dice) >> 8) % 15u) - 7);
    }
    v->q[0] = 0;                                 /* the next stored sample */
    v->q[1] = 0;                                 /* the decoder: its value (a signed number in here) */
    v->q[2] = plunk_zones[zone].idx0;             /* and its step */
    v->q[3] = zone;
    v->u[1] = 0;                                 /* how far between two stored samples, in 1/65536 */
    v->u[2] = 0;                                 /* samples since the hit */
    v->s[0] = v->s[1] = v->s[2] = v->s[3] = 0.0f;        /* the last four decoded */
    v->s[4] = 1.0f;                              /* its dying away */
    v->s[5] = semis + (v->r1 - 0.5f) * 5.0f * K.wind * K.wind;
    v->s[6] = (f32)sl->level * 0.01f * KGAIN[kit];
    v->s[7] = (f32)sl->dec * 0.01f;
    v->s[8] = v->s[9] = 0.0f;                    /* the splash's filter */
    v->s[10] = 1.0f;                             /* and its loudness */
    v->s[11] = 0.0f;                             /* TAPE's dullness */
    v->pan = clampf(((f32)type - 5.5f) * (0.06f + 0.14f * K.wind), -0.85f, 0.85f);
}

static void plunk_render(Voice *v, const Blk *b, f32 *out, int n)
{
    const PlunkZone *z = &plunk_zones[v->q[3] < VZ_N ? v->q[3] : 0];
    const uint8_t *d = plunk_data + z->off;
    int type = v->note % 12, i;
    f32 oct = ((f32)v->note - 60.0f - (f32)type) * (1.0f / 12.0f);
    f32 semis = v->s[5] + K.tune + oct * 5.0f + b->bend + K.wow * K.wind * 0.35f;
    f32 ratio = exp2fx(clampf(semis * (1.0f / 12.0f), -4.0f, 3.0f));
    uint32_t inc = (uint32_t)(ratio * (f32)z->rate * b->isr * 65536.0f), frac = v->u[1] & 0xFFFFu, idx = v->q[0];
    uint32_t len = z->len, loop = z->loop;
    int32_t pred = (int32_t)v->q[1];
    uint32_t step = v->q[2] > 88u ? 88u : v->q[2];
    f32 dec = K.dec * v->s[7];
    f32 kd = 1.0f - onepole_k(maxf(z->tau * dec, 0.004f), b->sr), env = v->s[4];
    f32 a = v->s[0], bb = v->s[1], c = v->s[2], e = v->s[3], gain = z->gain * v->s[6];
    f32 sp = v->s[10], ksp = 1.0f - onepole_k(0.012f + 0.05f * K.storm, b->sr), splash = K.storm * K.storm * 0.5f;
    f32 drive = 1.0f + 3.0f * K.storm, dull = v->s[11], kdull = 1.0f;
    Svf fs;
    if (inc > (6u << 16))
        inc = 6u << 16;
    if (pred > 32767 || pred < -32768)
        pred = 0;
    svf_set(&fs, 5200.0f + 2500.0f * v->r2, 0.9f, b->isr);
    for (i = 0; i < n; i++) {
        f32 t, x;
        frac += inc;
        while (frac >= 65536u) {                 /* take up the next stored sample (six at most) */
            frac -= 65536u;
            a = bb;
            bb = c;
            c = e;
            if (idx >= len && loop < len) {      /* a ringing hit goes round, the decoder as it was there */
                idx = loop;
                pred = z->lpred;
                step = z->lidx > 88u ? 88u : z->lidx;
            }
            if (idx < len) {
                uint32_t nib = (d[idx >> 1] >> ((idx & 1u) << 2)) & 15u, sz = plunk_steps[step];
                int32_t q = (int32_t)(sz >> 3);
                if (nib & 4u) q += (int32_t)sz;
                if (nib & 2u) q += (int32_t)(sz >> 1);
                if (nib & 1u) q += (int32_t)(sz >> 2);
                pred = iclamp(nib & 8u ? pred - q : pred + q, -32768, 32767);
                step = (uint32_t)iclamp((int32_t)step + ((nib & 4u) ? (int32_t)((nib & 3u) * 2u + 2u) : -1), 0, 88);
                idx++;
                e = (f32)pred * (1.0f / 32768.0f);
            } else
                e = 0.0f;
        }
        t = (f32)frac * (1.0f / 65536.0f);
        x = bb + 0.5f * t * (c - a + t * (2.0f * a - 5.0f * bb + 4.0f * c - e + t * (3.0f * (bb - c) + e - a)));
        x *= env * gain;
        env *= kd;
        if (splash > 0.002f && sp > 0.001f) {    /* STORM: the water it lands in */
            f32 lo, bp, nz = noise_s(&v->u[0]);
            SVF_TICK(fs, &v->s[8], nz, lo, bp);
            x += (nz - lo - bp * fs.k) * sp * splash;
            sp *= ksp;
        }
        dull += kdull * (x - dull);              /* TAPE: the top is gone */
        out[i] = softclip(dull * drive) * (1.0f / (0.6f + 0.4f * drive));
    }
    v->u[1] = frac; v->q[0] = idx; v->q[1] = (uint32_t)pred; v->q[2] = step;
    v->s[0] = a; v->s[1] = bb; v->s[2] = c; v->s[3] = e; v->s[4] = env; v->s[10] = sp; v->s[11] = dull;
}

/* ---- picture ---------------------------------------------------------------------------- */
typedef struct Sky {
    uint8_t n, len;                              /* streaks, and how long each is */
    int16_t speed;                               /* pixels a second; negative: it rains upward */
    int8_t slant;                                /* in 1/100 of its fall */
    uint8_t flake, moon, bolt;                   /* snow instead; 1 a full moon, 2 a thin one; lightning */
} Sky;
static const Sky SKIES[NALGO] = {
    {40, 13, 300, 12, 0, 1, 0},                  /* WORLD: steady rain under a full moon */
    {24, 6, 210, -8, 0, 2, 0},                   /* HANDS: a drizzle */
    {76, 22, 430, 4, 0, 0, 1},                   /* HALL: a downpour */
    {50, 9, 340, 55, 0, 0, 0},                   /* SHOP: sleet, sideways */
    {46, 1, 46, 6, 1, 2, 0},                     /* CHIME: snow */
    {28, 30, 120, 10, 0, 1, 0},                  /* TAPE: slowed down */
    {90, 3, 250, 16, 0, 2, 0},                   /* TINY: a mist */
    {40, 12, -260, -14, 0, 1, 1},                /* DICE: it rains upward */
};

#define NDROP 36
#define NRING 10
#define CX 120.0f
#define BASE 211.0f                              /* where the drum's underside meets the lawn */
static struct { f32 x, y, vx, vy, life; } drop[NDROP];
static struct { f32 x, y, t; } ring[NRING];
static f32 glow[NDRUM], nod[3], nod_v[3], bolt_t;
static uint32_t seen_serial[NVOICE], bolt_seed;
static int next_drop, next_ring;

static f32 hashf(uint32_t i)
{
    i = i * 747796405u + 2891336453u;
    i = ((i >> ((i >> 28) + 4u)) ^ i) * 277803737u;
    return (f32)((i ^ (i >> 22)) >> 8) * (1.0f / 16777216.0f);
}

/* a leaf or a stem: from its foot, len long, leaning by lean (turns from straight up), bending over as it
 * goes, in seg pieces; thick at the foot and a point at the tip. Leaves where the tip is. */
static APART void blade(f32 x, f32 y, f32 len, f32 lean, f32 bend, f32 w, f32 a, int seg, f32 *tx, f32 *ty)
{
    int i;
    f32 step = len / (f32)seg, taper = 0.88f / (f32)seg;
    for (i = 0; i < seg; i++) {
        f32 an = -0.25f + lean + bend * (f32)i * 4.0f / (f32)seg, nx = x + cos_turns(an) * step, ny = y + sin_turns(an) * step;
        g_beam(x, y, nx, ny, w * (1.0f - taper * (f32)i), w * (1.0f - taper * (f32)(i + 1)), a, a * 0.85f, 0.0f);
        x = nx; y = ny;
    }
    if (tx) { *tx = x; *ty = y; }
}

/* a tuft of lawn: three short blades from one foot */
static APART void tuft(f32 x, f32 y, f32 h, f32 sway, f32 a)
{
    int k;
    for (k = -1; k <= 1; k++)
        g_line(x + (f32)k * 1.5f, y, x + ((f32)k * 0.34f + sway) * h, y - h * (k ? 0.78f : 1.0f), 1.3f, a);
}

static SMALL void plunk_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, tune = vis->k[0], decay = vis->k[1], wind = vis->k[2], storm = vis->k[3];
    int algo = vis->algo & 7, i, n, half;
    const Sky *sky = &SKIES[algo];
    int snow = sky->flake, up = sky->speed < 0;
    f32 scale = 1.16f - 0.32f * tune, slant = (f32)sky->slant * 0.01f + (wind - 0.2f) * 0.9f;
    f32 gust = sin_turns(t * 0.11f) * 0.6f + sin_turns(t * 0.29f) * 0.4f, flash = 0.0f;
    f32 sway = gust * (0.012f + 0.07f * wind) + slant * 0.03f, lit = sat(vis->level * 3.0f);
    f32 rx = 60.0f * scale, ry = 22.0f * scale, depth = 13.0f * scale, cy = BASE - ry - depth, xy[24], sx[NDRUM], sy[NDRUM];

    if (vis->fresh) {
        for (i = 0; i < NDROP; i++) drop[i].life = 0.0f;
        for (i = 0; i < NRING; i++) ring[i].t = 1.0f;
        for (i = 0; i < NDRUM; i++) glow[i] = 0.0f;
        for (i = 0; i < 3; i++) nod[i] = nod_v[i] = 0.0f;
        for (i = 0; i < NVOICE; i++) seen_serial[i] = vis->v[i].serial;
        bolt_t = 1.0f;
    }

    /* lightning, when the storm is up (and now and then where the sky has it) */
    bolt_t += dt * 2.6f;
    if (bolt_t >= 1.0f && storm + (sky->bolt ? 0.35f : 0.0f) > 0.62f && rng_f(vis->rng) < dt * (0.25f + 1.2f * storm)) {
        bolt_t = 0.0f;
        bolt_seed = rng_next(vis->rng);
    }
    if (bolt_t < 1.0f) {
        f32 bx = 30.0f + hashf(bolt_seed) * 180.0f, by = 0.0f;
        flash = (1.0f - bolt_t) * (1.0f - bolt_t);
        for (i = 0; i < 6 && flash > 0.15f; i++) {
            f32 nx = bx + (hashf(bolt_seed + (uint32_t)i * 7u + 1u) - 0.5f) * 44.0f, ny = by + 8.0f + hashf(bolt_seed + (uint32_t)i * 7u + 2u) * 13.0f;
            g_line(bx, by, nx, ny, 1.0f + 2.0f * flash, flash);
            bx = nx; by = ny;
        }
    }

    /* the moon, behind everything */
    if (sky->moon) {
        g_glow(192.0f, 36.0f, 36.0f, 0.24f * (1.0f - 0.7f * storm));
        g_disc(192.0f, 36.0f, 13.0f, 0.8f - 0.45f * storm);
        if (sky->moon == 2) {
            g_mode(G_PAINT);
            g_disc(198.0f, 33.0f, 12.0f, 0.0f);
            g_mode(G_MAX);
        }
    }

    /* the back of the garden: a bamboo fence, its canes of uneven height, tied to two rails */
    for (i = 0; i < 17; i++) {
        f32 fx = 3.0f + (f32)i * 14.6f;
        tw_vl(fx, 150.0f + 9.0f * hashf((uint32_t)i + 40u), 190.0f, 2.2f, 0.14f + 0.05f * hashf((uint32_t)i + 70u) + 0.15f * flash);
    }
    tw_hl(-(f32)G_BASE_X, 240.0f + (f32)G_BASE_X, 163.0f, 1.4f, 0.17f + 0.15f * flash);
    tw_hl(-(f32)G_BASE_X, 240.0f + (f32)G_BASE_X, 181.0f, 1.4f, 0.13f + 0.15f * flash);

    /* a stone lantern to the left, lit; a fern at its foot */
    {
        static const f32 ROOF[8] = {19.0f, 153.0f, 57.0f, 153.0f, 45.0f, 142.0f, 31.0f, 142.0f};
        f32 flick = 0.5f + 0.1f * sin_turns(t * 1.7f) + 0.06f * sin_turns(t * 4.3f) + 0.3f * lit;
        g_mode(G_PAINT);
        g_rect(30.0f, 142.0f, 16.0f, 62.0f, 0.0f);                       /* (the fence does not show through the stone) */
        g_fill(ROOF, 4, 0.0f);
        g_mode(G_MAX);
        g_glow(38.0f, 161.0f, 30.0f, 0.3f * flick);
        g_rect(24.0f, 200.0f, 28.0f, 5.0f, 0.3f + 0.2f * flash);
        g_rect(34.0f, 174.0f, 8.0f, 26.0f, 0.24f + 0.2f * flash);
        g_rect(28.0f, 169.0f, 20.0f, 5.0f, 0.34f + 0.2f * flash);
        g_rect(31.0f, 153.0f, 14.0f, 16.0f, 0.2f);
        g_rect(34.0f, 156.0f, 8.0f, 10.0f, sat(0.55f + 0.5f * flick));    /* its window */
        tw_vl(38.0f, 156.0f, 166.0f, 1.0f, 0.0f);
        g_fill(ROOF, 4, 0.4f + 0.2f * flash);
        g_disc(38.0f, 139.0f, 2.6f, 0.45f);
        if (snow)
            tw_hl(22.0f, 54.0f, 151.5f, 2.6f, 0.85f);           /* (snow lies on its roof) */
    }
    for (i = 0; i < 6; i++) {
        f32 h = hashf((uint32_t)i + 11u), lean = ((f32)i - 2.5f) * 0.05f + sway * (0.6f + h);
        blade(10.0f + (f32)i * 1.6f, 212.0f, 26.0f + 30.0f * h, lean, ((f32)i - 2.5f) * 0.014f + sway * 0.5f, 5.0f, 0.38f + 0.3f * h + 0.2f * flash, 3, 0, 0);
    }

    /* to the right two reeds, and three flowers that nod when a note lands */
    for (i = 0; i < 2; i++) {
        f32 tx, ty, a = 0.3f + 0.1f * (f32)i + 0.2f * flash;
        blade(228.0f + (f32)i * 7.0f, 214.0f, 84.0f - 22.0f * (f32)i, -0.02f + sway * 1.2f, -0.004f + sway * 0.7f, 2.0f, a, 3, &tx, &ty);
        g_line(tx, ty, tx + sway * 30.0f, ty - 11.0f, 4.0f, a + 0.1f);
    }
    for (i = 0; i < 3; i++) {
        static const uint8_t FX[3] = {196, 212, 222}, FL[3] = {66, 40, 54};
        f32 fx = (f32)FX[i], tx, ty, r = 6.5f - 0.8f * (f32)i;
        int p;
        spring_z(&nod[i], &nod_v[i], 0.0f, 6.0f, 0.45f, dt);
        blade(fx, 216.0f, (f32)FL[i], -0.015f * (f32)i + sway * 1.4f + nod[i] * 0.04f, -0.006f + sway * 0.8f + nod[i] * 0.03f, 2.2f, 0.5f, 4, &tx, &ty);
        blade(fx, 204.0f, 14.0f, (i & 1 ? 0.14f : -0.14f) + sway, i & 1 ? 0.05f : -0.05f, 4.5f, 0.45f, 2, 0, 0);
        for (p = 0; p < 5; p++) {
            f32 an = (f32)p * 0.2f + t * 0.02f + nod[i] * 0.1f;
            g_disc(tx + cos_turns(an) * r, ty + sin_turns(an) * r * 0.85f, r * 0.62f, 0.62f + 0.25f * flash);
        }
        g_mode(G_PAINT);
        g_disc(tx, ty, r * 0.5f, 0.0f);
        g_mode(G_MAX);
        g_disc(tx, ty, r * 0.3f, 1.0f);
    }

    /* the lawn behind the drum, in rows that get taller toward the front */
    for (i = 0; i < 22; i++) {
        f32 h = hashf((uint32_t)i + 130u), row = (f32)(i % 3);
        tuft((f32)i * 11.3f + h * 7.0f - 3.0f, 195.0f + row * 5.0f + h * 3.0f, 4.0f + row * 1.5f + 3.0f * h, sway * 2.0f, 0.16f + 0.05f * row + 0.2f * flash);
    }

    /* the drum: a round steel shell sat down in the grass, its top face seen from above the rim. Nothing
     * moves it: only its tongues answer a note. */
    g_glow(CX, BASE - 2.0f, rx * 1.25f, 0.07f + 0.1f * lit);            /* (the wet lawn round it, lit) */
    for (half = 0; half < 4; half++) {           /* its side, round under the rim, in two halves (a fill takes eight corners): first cleared, then inked */
        n = half & 1 ? 1 : -1;
        xy[0] = CX + (f32)n * rx; xy[1] = cy;
        xy[2] = CX - (f32)n; xy[3] = cy;
        xy[4] = CX - (f32)n; xy[5] = BASE;
        for (i = 1; i < 6; i++) {
            f32 an = (f32)i * (0.25f / 6.0f);
            xy[16 - 2 * i] = CX + (f32)n * cos_turns(an) * rx;
            xy[17 - 2 * i] = cy + sin_turns(an) * (ry + depth);
        }
        g_mode(half < 2 ? G_PAINT : G_MAX);
        if (half < 2)
            g_fill(xy, 8, 0.0f);
        else
            g_fillv(xy, 8, cy, 0.6f + 0.3f * flash, BASE, 0.12f);
    }
    for (i = 0; i <= 10; i++) {                  /* the seam where its two halves were joined */
        f32 an = (f32)i * 0.05f;
        xy[2 * i] = CX + cos_turns(an) * rx * 0.985f;
        xy[2 * i + 1] = cy + depth * 0.55f + sin_turns(an) * ry;
    }
    g_poly(xy, 11, 0, 1.0f, 0.3f);
    g_mode(G_PAINT);
    g_ellipse(CX, cy, rx, ry, 0.0f, 0.0f);
    g_mode(G_MAX);
    g_ellipse(CX, cy, rx, ry, 0.0f, 0.2f + 0.14f * flash);
    g_ellipse(CX, cy, rx, ry, 2.0f, 0.95f);
    if (snow)                                    /* (and on its far rim) */
        for (i = 0; i < 7; i++) {
            f32 an = 0.59f + (f32)i * 0.053f;
            g_disc(CX + cos_turns(an) * rx * 0.97f, cy + sin_turns(an) * ry * 0.97f - 1.0f, 2.4f, 0.8f);
        }

    /* its twelve tongues: one in the middle, eleven round it, each cut out of the steel on three sides with
     * its round tip toward the middle */
    for (i = 0; i < NDRUM; i++) {
        static const int8_t TA[6] = {-10, -10, -5, 5, 10, 10}, TR[6] = {84, 50, 36, 36, 50, 84};
        f32 an = ((f32)i - 0.5f) * (1.0f / 11.0f) + 0.02f, e;
        int j;
        e = glow[i] = maxf(0.0f, glow[i] - dt * (0.3f + glow[i]) / (0.15f + 1.1f * decay * decay));
        if (i == KICK) {
            sx[i] = CX; sy[i] = cy;
            g_ellipse(CX, cy, rx * 0.22f, ry * 0.22f, e > 0.02f ? 0.0f : 1.4f, 0.55f + 0.45f * e);
            g_ellipse(CX, cy, rx * 0.22f, ry * 0.22f, 1.4f, 0.6f + 0.4f * e);
            continue;
        }
        sx[i] = CX + cos_turns(an) * rx * 0.6f;
        sy[i] = cy + sin_turns(an) * ry * 0.6f;
        for (j = 0; j < 6; j++) {
            f32 pa = an + (f32)TA[j] * 0.003f, pr = (f32)TR[j] * 0.01f;
            xy[2 * j] = CX + cos_turns(pa) * rx * pr;
            xy[2 * j + 1] = cy + sin_turns(pa) * ry * pr;
        }
        if (e > 0.03f) {
            g_fill(xy + 2, 4, e * 0.7f);
            g_glow(sx[i], sy[i], 9.0f + 12.0f * e, e * 0.8f);
        }
        g_poly(xy, 6, 0, 1.2f + 1.2f * e, 0.55f + 0.45f * sat(e * 2.5f));
    }

    /* a note: the weather lands on its tongue. Rain throws a crown of water; snow a puff that drifts; and
     * where the rain falls upward, the water leaves the steel and goes with it. */
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != seen_serial[i]) {
            int ty = vis->v[i].note % 12, k, crown = snow ? 6 : 4 + (int)(storm * 5.0f);
            seen_serial[i] = vis->v[i].serial;
            glow[ty] = 1.0f;
            nod_v[vis->v[i].serial % 3u] += 1.6f;
            ring[next_ring].x = sx[ty];
            ring[next_ring].y = sy[ty];
            ring[next_ring].t = 0.0f;
            next_ring = (next_ring + 1) % NRING;
            for (k = 0; k < crown; k++) {
                f32 an = 0.5f + ((f32)k + 0.5f) / (f32)crown * 0.5f, sp = 60.0f + 70.0f * storm + 30.0f * rng_f(vis->rng);
                if (snow)
                    sp = 16.0f + 22.0f * rng_f(vis->rng);
                else if (up)
                    an = 0.68f + ((f32)k + 0.5f) / (f32)crown * 0.14f;   /* (a narrow spray, straight up) */
                drop[next_drop].x = sx[ty];
                drop[next_drop].y = sy[ty];
                drop[next_drop].vx = cos_turns(an) * sp * 0.7f + slant * 30.0f;
                drop[next_drop].vy = sin_turns(an) * sp;
                drop[next_drop].life = 1.0f;
                next_drop = (next_drop + 1) % NDROP;
            }
        }

    /* what goes out over the steel from where it landed, and what made it */
    for (i = 0; i < NRING; i++) {
        f32 u, reach, er, x, y;
        if (ring[i].t >= 1.0f)
            continue;
        u = ring[i].t;
        x = ring[i].x; y = ring[i].y;
        reach = 10.0f + 30.0f * decay;
        er = ease_out(u);
        if (snow) {                              /* a flake's worth of powder, lifting and thinning */
            g_glow(x, y - 2.0f - 7.0f * er, 7.0f + 13.0f * er, 0.75f * (1.0f - u));
            g_ellipse(x, y, 3.0f + reach * 0.6f * er, 1.0f + reach * 0.24f * er, 1.0f, 0.35f * (1.0f - u));
        } else {
            if (up && u < 0.4f) {                /* the drop, on its way up and out */
                f32 head = 230.0f * u, tail = maxf(0.0f, head - 36.0f);
                g_beam(x - slant * tail, y - tail, x - slant * head, y - head, 3.2f, 1.0f, 1.0f - u * 2.5f, 0.0f, 0.0f);
            } else if (!up && u < 0.2f)          /* the drop, coming down */
                g_beam(x - slant * 60.0f, y - 60.0f, x, y, 1.0f, 3.4f, 0.0f, 1.0f - u * 5.0f, 0.0f);
            g_ellipse(x, y, 3.0f + reach * er, 1.0f + reach * 0.4f * er, 1.6f * (1.0f - u) + 0.4f, 1.0f - u);
            if (u > 0.25f)
                g_ellipse(x, y, 3.0f + reach * ease_out(u - 0.25f), 1.0f + reach * 0.4f * ease_out(u - 0.25f), 1.0f, 0.6f * (1.0f - u));
        }
        ring[i].t = u + dt / (0.35f + 0.9f * decay);
    }
    for (i = 0; i < NDROP; i++) {
        if (drop[i].life <= 0.0f)
            continue;
        if (snow) {                              /* (powder: it slows in the air and sinks) */
            drop[i].vx -= drop[i].vx * 2.2f * dt;
            drop[i].vy += (26.0f - drop[i].vy * 2.2f) * dt;
        } else
            drop[i].vy += (up ? -260.0f : 420.0f) * dt;
        drop[i].x += drop[i].vx * dt;
        drop[i].y += drop[i].vy * dt;
        drop[i].life -= dt * (snow ? 0.9f : up ? 1.1f : 1.8f);
        if (drop[i].y > BASE + 6.0f || drop[i].y < -4.0f)
            drop[i].life = 0.0f;
        else if (snow)
            g_glow(drop[i].x, drop[i].y, 2.5f + 3.0f * drop[i].life, sat(drop[i].life * 1.3f));
        else
            g_disc(drop[i].x, drop[i].y, 0.8f + 1.4f * drop[i].life, sat(drop[i].life * 1.6f));
    }

    /* in front: stepping stones up to the drum, a puddle the rain rings, and the lawn's nearest grass,
     * some of it over the drum's foot */
    g_ellipse(104.0f, 224.0f, 17.0f, 3.6f, 0.0f, 0.2f + 0.2f * flash);
    g_ellipse(74.0f, 233.0f, 21.0f, 4.4f, 0.0f, 0.24f + 0.2f * flash);
    g_ellipse(172.0f, 229.0f, 26.0f, 5.0f, 1.0f, 0.3f + 0.2f * flash);
    if (!snow)
        for (i = 0; i < 3; i++) {
            f32 turn = t * (0.7f + 0.9f * storm) + (f32)i * 0.37f, p = fractf(turn);
            uint32_t k = (uint32_t)ifloor(turn) * 3u + (uint32_t)i;
            f32 r = 2.0f + 9.0f * p;
            g_ellipse(156.0f + 32.0f * hashf(k + 200u), 228.0f + 2.0f * hashf(k + 300u), r, r * 0.3f, 1.0f, 0.55f * (1.0f - p));
        }
    for (i = 0; i < 28; i++) {
        f32 h = hashf((uint32_t)i + 60u);
        if ((i & 7) == 0)
            G_POLL();
        tuft((f32)i * 8.9f + h * 5.0f - 2.0f, (i & 3) == 1 ? BASE + 3.0f + h * 3.0f : 240.0f - h * 14.0f, 7.0f + 9.0f * hashf((uint32_t)i + 90u),
             (h - 0.5f) * 0.5f + sway * 2.5f * (1.0f + h), 0.3f + 0.35f * h + 0.2f * flash);
    }

    /* the weather */
    n = (int)((f32)sky->n * (0.45f + 1.3f * storm));
    if (n > 140)
        n = 140;
    for (i = 0; i < n; i++) {
        f32 h = hashf((uint32_t)i * 3u + 1u), sp = (f32)sky->speed * (0.75f + 0.5f * hashf((uint32_t)i * 3u + 2u));
        f32 turn = h * 7.0f + t * sp * (1.0f / 250.0f), ph = fractf(turn), y = ph * 250.0f - 10.0f, len = (f32)sky->len * (0.6f + 0.8f * h);
        f32 x = fractf(hashf((uint32_t)i * 3u + 3u) + ph * slant + (f32)ifloor(turn) * 0.37f) * 260.0f - 10.0f;
        f32 a = 0.2f + 0.4f * h + 0.3f * flash;
        if ((i & 7) == 0)
            G_POLL();
        if (snow)
            g_disc(x + sin_turns(t * 0.3f + h * 9.0f) * 6.0f, y, 0.8f + 1.1f * h, a + 0.2f);
        else
            tw_l1(x - slant * len, y - len, x, y, a);
    }
}


/* ---- OLD DIGGA / 台灣之聲: 媽祖 (MAZU). The same twelve recordings, another picture: the goddess out on her
 * rounds, at night, in her sedan chair. The low drums are the bearers' shoulders, so the chair rocks on
 * them; the sharp ones are firecrackers; the metal ones are the lanterns over the street. Nobody plays and
 * the procession still stands there breathing: lanterns swing, incense goes up, somebody shifts his feet. ---- */
#define NSPK 40
typedef struct Spk { f32 x, y, vx, vy, life; } Spk;
static Spk spk[NSPK];
static int spk_i;
static uint32_t mz_serial[NVOICE];
static f32 mz_pb[8];   /* each person along the road: a bow when their drum sounds */
static f32 mz_hp[2] = {1.0f, 1.0f}, mz_ko, mz_hpd[2];   /* TAPE: the two chairs' life bars, fighting-game style */
static f32 mz_bob, mz_bobv, mz_tilt, mz_tiltv, mz_bead, mz_beadv, mz_bow, mz_bowv, mz_lan[6], mz_walk, mz_idle, mz_halo;

SMALL static void mz_burst(f32 x, f32 y, int n, f32 hard, uint32_t *rng)
{
    int i;
    for (i = 0; i < n; i++) {
        Spk *p = &spk[spk_i];
        f32 an = rng_f(rng), sp = (20.0f + 70.0f * rng_f(rng)) * (0.6f + hard);
        spk_i = (spk_i + 1) % NSPK;
        p->x = x; p->y = y; p->vx = cos_turns(an) * sp; p->vy = sin_turns(an) * sp - 20.0f; p->life = 0.5f + 0.5f * rng_f(rng);
    }
}

static SMALL void mz_bearer(f32 x, f32 sh, f32 ph, f32 a)
{
    /* a bearer with some body to him: a vest, a towel round the neck, knees that bend as he trots, both hands on the pole */
    f32 st = sin_turns(ph), co = cos_turns(ph), hip = sh + 18.0f, q[8], hat[6];
    f32 k1x = x + st * 4.5f, k1y = hip + 8.0f - maxf(0.0f, co) * 2.5f, k2x = x - st * 4.5f, k2y = hip + 8.0f - maxf(0.0f, -co) * 2.5f;
    g_line(x - 2.0f, hip, k1x, k1y, 2.4f, a); g_line(k1x, k1y, k1x - 1.5f + st * 2.0f, sh + 33.0f - maxf(0.0f, co) * 3.0f, 2.0f, a);
    g_line(x + 2.0f, hip, k2x, k2y, 2.4f, a); g_line(k2x, k2y, k2x - 1.5f - st * 2.0f, sh + 33.0f - maxf(0.0f, -co) * 3.0f, 2.0f, a);
    q[0] = x - 6.0f; q[1] = sh + 1.0f; q[2] = x + 6.0f; q[3] = sh + 1.0f; q[4] = x + 4.5f; q[5] = hip + 1.0f; q[6] = x - 4.5f; q[7] = hip + 1.0f;
    tw_pfill(q, 4, 0.34f * a);
    g_poly(q, 4, 1, 1.4f, a);
    tw_vl(x, sh + 1.0f, hip, 0.9f, a * 0.6f);                                 /* the vest, open down the front */
    g_line(x - 6.0f, sh + 2.0f, x - 8.0f, sh - 4.0f, 1.8f, a); g_line(x + 6.0f, sh + 2.0f, x + 8.0f, sh - 4.0f, 1.8f, a);   /* both hands up on the pole */
    tw_pdisc(x, sh - 6.5f, 3.8f, 0.3f * a);
    g_ring(x, sh - 6.5f, 3.8f, 1.3f, a);
    tw_hl(x - 3.2f, x + 3.2f, sh - 1.5f, 2.0f, a);                     /* the towel */
    g_line(x + 3.0f, sh - 1.0f, x + 3.6f, sh + 5.0f, 1.6f, a);
    hat[0] = x - 9.5f; hat[1] = sh - 9.0f; hat[2] = x; hat[3] = sh - 17.0f; hat[4] = x + 9.5f; hat[5] = sh - 9.0f;
    tw_pfill(hat, 3, 0.4f * a);
    g_poly(hat, 3, 1, 1.3f, a);                                                    /* the bamboo hat */
}

/* MAZU's eight kits play with the procession's own pieces: the chair and her face, the four bearers, the lanterns,
 * the incense, the flags, the people along the road, the crackers. Her face fills the frame; the chair races off
 * with the whole town running after it; the lanterns make a tunnel; the road fills with pilgrims; the street
 * lies down for her to pass over; the chair smears like a worn tape. */
enum { MZ_SC, MZ_OY, MZ_WALK, MZ_LANT, MZ_CHASE, MZ_SMOKE, MZ_CROWD, MZ_CRACK, MZ_WIND, MZ_WOW, MZ_DAWN, MZ_KNEEL, MZ_ROPE,
       MZ_RUN, MZ_GHOST, MZ_LINE, MZ_TUNNEL, MZ_CRAWL, MZ_FLAG, MZ_TRIO, MZ_TOP, MZ_NS };
static int16_t MZS[8][MZ_NS] __attribute__((section(".data"))) = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*            sc    oy      walk  lant  chase smoke crowd crack wind  wow   dawn  kneel rope  run   ghost line  tunnel crawl flag */
    /* TEMPLE: midnight, she sets out from the temple, lanterns and incense */
    /* TEMPLE */ {100,  0,  100, 40, 0, 120, 60, 30, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 100, 0,0},
    /* HANDS: the pink supercar: no chair, no crowd; she drives it herself, straight at you and out past the frame */
    /* HANDS  */ {55, 5000, 300, 0, 0, 30, 0, 20, 50, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0,0},
    /* HALL: right up close: her face fills the frame, the bead curtain swaying before it */
    /* HALL   */ {310, -1200, 30, 0, 0, 160, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,0},
    /* SHOP: from high above: the whole procession winding through the fields, she a pink spark at the head of it */
    /* SHOP   */ {60, 4000, 60, 90, 0, 40, 0, 10, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,100},
    /* CHIME: the flags and lanterns go ahead in one long line out of the distance, she comes last */
    /* CHIME  */ {50, 5600, 90, 0, 100, 30, 0, 0, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,0},
    /* TAPE: 會香: three chairs from three temples meet in the street and bow to each other */
    /* TAPE   */ {100,  0,  70, 15, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100,0},
    /* TINY: dawn on the coast road, the chair far off and the road behind it full of pilgrims */
    /* TINY   */ {40, 3200, 130, 0, 0, 20, 0, 0, 30, 0, 100, 0, 0, 0, 0, 100, 0, 0, 0, 0,0},
    /* DICE: 鑽轎腳: the street lies down in rows and she is carried over them, crackers going */
    /* DICE   */ {80, -2200, 50, 20, 0, 60, 0, 140, 10, 0, 0, 100, 0, 0, 0, 0, 0, 100, 0, 0,0},
};
static f32 mz_h(uint32_t n) { n ^= n >> 16; n *= 0x7feb352dU; n ^= n >> 15; n *= 0x846ca68bU; n ^= n >> 16; return (f32)(n & 0xffffff) * (1.0f / 16777216.0f); }
static int mz_look;
static f32 mz_eye, mz_push, mz_pushv;
static f32 mz_st[MZ_NS], mz_chline, mz_car, mz_carv, mz_horn, mz_road, mz_flash, mz_carb, mz_carbv;
/* where each look's firecrackers go off: centre x, y, and how far either way (x), up and down (y) */
static const uint8_t MZB[8][4] = {
    {120, 200, 100, 14},   /* TEMPLE: the street in front of the temple */
    {120, 200, 0, 0},      /* HANDS: (the horn instead) */
    {120, 40, 110, 30},    /* HALL: up close, over her head and out to the corners */
    {150, 120, 70, 50},    /* SHOP: from above, small, along the winding road */
    {120, 150, 30, 40},    /* CHIME: up the line, into the distance */
    {120, 210, 110, 10},   /* TAPE: between the two crowds, along the front */
    {90, 170, 70, 12},     /* TINY: on the coast road behind her */
    {120, 226, 110, 8},    /* DICE: right down among the people lying in the street */
};
static SMALL void mz_zone(int n, f32 hard, f32 u, uint32_t *rng)   /* a burst in this look's own place; u (0..1) picks along it */
{
    const uint8_t *z = MZB[mz_look];
    if (z[2] == 0) return;
    mz_burst((f32)z[0] + ((u * 2.0f - 1.0f) * (f32)z[2]), (f32)z[1] + (rng_f(rng) * 2.0f - 1.0f) * (f32)z[3], n, hard, rng);
}
static SMALL void mazu_draw(const Vis *vis)
{
    static const f32 RIDGE[] = {-62, -64, -47, -51, -30, -47, 30, -47, 47, -51, 62, -64};
    static const f32 EAVE[] = {-56, -30, 56, -30, 40, -47, -40, -47};
    static const f32 BODY[] = {-36, -30, 36, -30, 36, 46, -36, 46};
    static const f32 WIN[] = {-25, -24, 25, -24, 25, 30, -25, 30};
    static const f32 CROWN[] = {-11, -9, 11, -9, 9, -17, -9, -17};
    f32 dt = vis->dt, t = vis->t, tune = vis->k[0], decay = vis->k[1], wind, storm = vis->k[3];
    f32 lit, gust = sin_turns(t * 0.11f) * 0.6f + sin_turns(t * 0.29f) * 0.4f;
    f32 lean, sc, ox = 120.0f, oy, xy[16];
    int i, j;

    {   /* the street drifts into the new arrangement over ~2 s, never snaps */
        f32 k = 1.0f - exp2fx(-dt * 1.4f);
        for (i = 0; i < MZ_NS; i++) mz_st[i] = vis->fresh ? ((f32)MZS[vis->algo & 7][i] * 0.01f) : mz_st[i] + (((f32)MZS[vis->algo & 7][i] * 0.01f) - mz_st[i]) * k;
    }
    mz_look = vis->algo & 7;
    wind = sat(vis->k[2] + mz_st[MZ_WIND]);
    lit = sat(vis->level * 3.0f);
    gust = sin_turns(t * 0.11f) * 0.6f + sin_turns(t * 0.29f) * 0.4f;
    lean = gust * (1.5f + 6.0f * wind) + (wind - 0.2f) * 5.0f;
    sc = (1.1f - 0.22f * tune) * mz_st[MZ_SC];
    if (vis->fresh) {
        for (i = 0; i < NSPK; i++) spk[i].life = 0.0f;
        for (i = 0; i < 6; i++) mz_lan[i] = 0.0f;
        for (i = 0; i < NVOICE; i++) mz_serial[i] = vis->v[i].serial;
        mz_bob = mz_bobv = mz_tilt = mz_tiltv = mz_bead = mz_beadv = mz_bow = mz_bowv = mz_walk = mz_halo = 0.0f;
        mz_idle = 2.0f;
    }
    /* what was hit, and what it does to the procession */
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != mz_serial[i]) {
            mz_serial[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                int d = ((int)(vis->v[i].pitch + 0.5f) % 12 + 12) % 12;
                f32 hard = (f32)vis->v[i].vel * (1.0f / 127.0f);
                mz_idle = 3.0f; mz_eye = 1.0f;
                if (mz_st[MZ_SC] > 2.0f) mz_tiltv += (d < 6 ? -1.0f : 1.0f) * 1.6f * hard;   /* HALL: she sways to it, low notes one way, high the other */
                mz_beadv += 20.0f * hard * (d & 1 ? 1.0f : -1.0f);
                if (mz_st[MZ_TRIO] > 0.5f && mz_ko <= 0.0f) {   /* TAPE: 搶轎: low notes the left crowd shoves, high notes the right; the side driven back loses life */
                    int sd = d < 6 ? 1 : 0;
                    mz_pushv += (sd ? 1.0f : -1.0f) * (60.0f + 80.0f * hard);
                    mz_hp[sd] -= 0.05f + 0.1f * hard; mz_hpd[sd] = 1.0f; if (mz_hp[sd] <= 0.0f) { mz_hp[sd] = 0.0f; mz_ko = 1.0f; mz_pushv += (sd ? 1.0f : -1.0f) * 200.0f; } }
                mz_pb[(d * 7) / 11] = maxf(mz_pb[(d * 7) / 11], 0.5f + 0.5f * hard);   /* the one standing at that drum bows; the bow passes to the neighbours below */
                mz_flash = 1.0f; if (d == 0) { mz_carbv -= 60.0f * hard; mz_road += 0.5f * hard; mz_carv += 2.5f * hard; }   /* the supercar: lights on every hit, the kick puts the foot down */
                if (mz_st[MZ_RUN] > 0.5f && (d == 2 || d == 3 || d == 1 || d == 11)) { mz_horn = 1.0f; d = 99; }   /* HANDS: no crackers, she sounds the horn */
                switch (d) {
                case 0: mz_bobv -= 90.0f * hard; mz_walk += 0.5f; break;                       /* kick: every shoulder at once */
                case 4: case 5: case 7: mz_tiltv += (d == 5 ? -1.0f : 1.0f) * 1.4f * hard; mz_bobv -= 40.0f * hard; break;   /* toms: one side, then the other */
                case 2: case 3: mz_zone(9 + (int)(storm * 10.0f), hard, rng_f(vis->rng), vis->rng); break;      /* snare, clap: firecrackers, in this look's own place */
                case 1: mz_zone(3, hard * 0.5f, rng_f(vis->rng), vis->rng); break;
                case 11: mz_bowv += 9.0f; mz_halo = 1.0f; mz_zone(8, hard, 0.0f, vis->rng); mz_zone(8, hard, 1.0f, vis->rng); break;   /* crash: she is passing. Everybody down. */
                default: mz_lan[(d * 5) % 6] = 1.0f; break;                                    /* hats, shaker, bell: the lanterns */
                }
            }
        }
    mz_idle -= dt;
    if (mz_idle <= 0.0f) {                       /* nobody is playing: a lantern gutters, or a late cracker goes off by itself */
        mz_idle = 1.8f + 2.6f * rng_f(vis->rng);
        if (rng_f(vis->rng) < 0.6f) mz_lan[(int)(rng_f(vis->rng) * 5.99f)] = 0.7f;
        else mz_zone(3, 0.3f, rng_f(vis->rng) < 0.5f ? 0.1f : 0.9f, vis->rng);
    }
    if (storm > 0.75f && rng_f(vis->rng) < dt * 14.0f * (storm - 0.7f))                        /* STORM at the top: the whole string is lit */
        mz_zone(2, 0.5f, rng_f(vis->rng), vis->rng);
    spring_z(&mz_bob, &mz_bobv, 0.0f, 13.0f, 0.28f, dt);
    spring_z(&mz_tilt, &mz_tiltv, 0.0f * 0.9f * sin_turns(t * 0.33f), 9.0f, 0.3f, dt);   /* TAPE: the chair rocks, slow, like a stretched tape */
    if (mz_st[MZ_CRACK] > 0.02f && rng_f(vis->rng) < dt * 1.6f * mz_st[MZ_CRACK])   /* DICE, TEMPLE: crackers go off along the street on their own */
        mz_zone(4, 0.45f, rng_f(vis->rng), vis->rng);
    spring_z(&mz_bead, &mz_beadv, 0.0f, 11.0f, 0.16f, dt);
    for (i = 0; i < 8; i++) mz_pb[i] = maxf(0.0f, mz_pb[i] - dt * 2.2f);
    spring_z(&mz_bow, &mz_bowv, 0.0f, 5.0f, 0.75f, dt);
    mz_walk += dt * (0.12f + 0.9f * lit) * mz_st[MZ_WALK];
    mz_halo = maxf(0.0f, mz_halo - dt * (1.6f - 1.2f * decay));
    mz_eye = maxf(0.0f, mz_eye - dt * 0.9f);
    spring_z(&mz_push, &mz_pushv, 0.0f, 3.0f, 0.35f, dt);
    for (i = 0; i < 6; i++) mz_lan[i] = maxf(0.0f, mz_lan[i] - dt * (2.4f - 1.9f * decay));

    if (mz_st[MZ_DAWN] > 0.02f) {   /* TINY: the coast road at first light, the sea and the sun coming up */
        f32 dw = mz_st[MZ_DAWN];
        g_glow(178.0f, 150.0f, 46.0f, 0.38f * dw);
        tw_pdisc(178.0f, 150.0f, 16.0f, 0.6f * dw);
        tw_prect(-(f32)G_BASE_X, 152.0f, 240.0f + 2.0f * (f32)G_BASE_X, 64.0f, 0.0f);
        tw_hl(-(f32)G_BASE_X, 240.0f + (f32)G_BASE_X, 152.0f, 1.0f, 0.6f * dw);
        for (i = 0; i < 10; i++) { f32 h = (f32)i, w = 18.0f - 1.6f * h; tw_hl(178.0f - w + 3.0f * sin_turns(t * 0.3f + h * 0.2f), 178.0f + w, 157.0f + h * 5.0f, 1.2f, 0.45f * dw * (1.0f - h / 11.0f)); }
    }
    /* the lanterns over the street, on a rope that sags */
    if (mz_st[MZ_ROPE] > 0.02f) for (i = 0; i < 6; i++) {
        f32 x = 20.0f + (f32)i * 40.0f, y = 14.0f - 30.0f * (1.0f - mz_st[MZ_ROPE]) + 9.0f * sin_turns(0.5f * ((f32)i + 0.5f) / 6.0f), sw = lean * 0.5f + 1.2f * sin_turns(t * 0.21f + (f32)i * 0.17f);
        if (i < 5) tw_l1(x, y - 9.0f, x + 40.0f, 14.0f + 9.0f * sin_turns(0.5f * ((f32)i + 1.5f) / 6.0f) - 9.0f, 0.3f * mz_st[MZ_ROPE]);
        f32 lv = sat(maxf(mz_lan[i], mz_st[MZ_LANT] * (0.75f + 0.25f * sin_turns(t * 0.37f + (f32)i * 0.3f)) + mz_st[MZ_CHASE] * 0.85f * sat(1.0f - absf(fractf(t * 0.3f) * 7.0f - 0.5f - (f32)i) * 1.1f)));
        g_glow(x + sw, y, 16.0f, 0.16f + 0.5f * lv);
        g_mode(G_PAINT); g_ellipse(x + sw, y, 6.5f, 7.5f, 0.0f, 0.12f + 0.8f * lv); g_mode(G_MAX);
        g_ellipse(x + sw, y, 6.5f, 7.5f, 1.3f, 0.9f);
        tw_hl(x + sw - 3.0f, x + sw + 3.0f, y - 7.5f, 1.6f, 0.9f);
        tw_hl(x + sw - 3.0f, x + sw + 3.0f, y + 7.5f, 1.6f, 0.9f);
        g_ellipse(x + sw, y, 2.6f, 7.5f, 1.0f, 0.4f);
        tw_l1(x + sw, y + 8.0f, x + sw * 2.2f, y + 16.0f, 0.7f);
    }
    /* incense, going up either side and leaning where the wind does */
    for (j = 0; j < 2; j++) {
        f32 sm[2 * 12], x0 = j ? 196.0f : 44.0f;
        for (i = 0; i < 12; i++) {
            f32 u = (f32)i / 11.0f;
            sm[2 * i] = x0 + (4.0f + 9.0f * u) * sin_turns(t * 0.12f + u * 1.3f + (f32)j * 0.4f) + lean * 3.0f * u * u;
            sm[2 * i + 1] = 214.0f - 150.0f * u;
        }
        g_poly(sm, 12, 0, 1.0f + 0.8f * mz_st[MZ_SMOKE], minf(0.6f, 0.22f * mz_st[MZ_SMOKE]));
    }
    /* the two flags that go ahead of her */
    if (mz_st[MZ_FLAG] > 0.02f) for (j = -1; j <= 1; j += 2) {
        f32 fx = 120.0f + (f32)j * 112.0f, fl = lean * 1.2f + 2.5f * sin_turns(t * 0.4f + (f32)j * 0.2f);
        tw_vl(fx, 214.0f, 64.0f, 1.4f, 0.7f * mz_st[MZ_FLAG]);
        xy[0] = fx; xy[1] = 66.0f; xy[2] = fx - (f32)j * 30.0f + fl; xy[3] = 78.0f + fl * 0.4f; xy[4] = fx; xy[5] = 92.0f;
        g_poly(xy, 3, 1, 1.3f, 0.85f * mz_st[MZ_FLAG]);
        tw_l1(fx - (f32)j * 5.0f, 74.0f, fx - (f32)j * 18.0f + fl * 0.6f, 78.5f, 0.5f);
        tw_l1(fx - (f32)j * 5.0f, 83.0f, fx - (f32)j * 14.0f + fl * 0.5f, 80.0f, 0.5f);
    }

    if (0.0f > 0.02f) {     /* SHOP: a tunnel of lanterns down the street into the distance */
        f32 tq = 0.0f, vx = 120.0f, vy = 96.0f;
        for (j = 0; j < 2; j++) tw_l1(vx, vy, j ? 250.0f : -10.0f, 216.0f, 0.3f * tq);
        for (i = 6; i >= 0; i--) {
            f32 d = fractf(((f32)i + mz_chline) / 7.0f), z = d * d, y = vy - 8.0f - 80.0f * z, s = 0.25f + 1.4f * z, lv;
            int k;
            tw_hl(vx - (10.0f + 130.0f * z), vx + (10.0f + 130.0f * z), y - 8.0f * s, 0.9f, 0.25f * tq * sat(d * 4.0f));
            for (k = -2; k <= 2; k++) {
                f32 x = vx + (f32)k * (6.0f + 58.0f * z), sw = 0.8f * sin_turns(t * 0.3f + (f32)(i + k) * 0.4f) * s;
                lv = sat(maxf(mz_lan[(i * 5 + k + 10) % 6], mz_st[MZ_LANT] * (0.7f + 0.3f * sin_turns(t * 0.37f + (f32)(i + k) * 0.3f)))) * tq * sat(d * 4.0f) * sat((1.0f - d) * 6.0f);
                g_glow(x + sw, y, 14.0f * s, 0.3f * lv);
                g_mode(G_PAINT); g_ellipse(x + sw, y, 5.5f * s, 6.5f * s, 0.0f, 0.1f + 0.7f * lv); g_mode(G_MAX);
                g_ellipse(x + sw, y, 5.5f * s, 6.5f * s, 1.0f, 0.9f * lv + 0.1f);
            }
        }
        mz_chline += dt * (0.12f + 0.25f * lit);
    }
    if (mz_st[MZ_CHASE] > 0.02f) {      /* CHIME: the procession in one line, flags and lanterns first, out of the distance */
        f32 cq = mz_st[MZ_CHASE];
        for (i = 9; i >= 0; i--) {
            f32 u = fractf(((f32)i + mz_chline) / 10.0f), z = u * u, x = 214.0f - 190.0f * u, y = 92.0f + 92.0f * u, s = 0.3f + 1.1f * z, a = cq * sat(u * 5.0f) * sat((1.0f - u) * 5.0f) * (0.3f + 0.7f * z), sw_ = sin_turns(t * 1.2f + (f32)i * 0.37f);   /* far = small and dim, near = big and bright: the line reads as a line going away */
            g_ring(x, y - 31.0f * s, 3.8f * s, 1.0f, a); tw_vl(x, y - 27.0f * s, y - 13.0f * s, 1.6f, a);
            g_line(x, y - 13.0f * s, x + sw_ * 4.0f * s, y, 1.4f, a); g_line(x, y - 13.0f * s, x - sw_ * 4.0f * s, y, 1.4f, a);
            if (i & 1) {                         /* a flag */
                f32 fl = 2.0f * sin_turns(t * 0.5f + (f32)i);
                tw_vl(x + 3.0f * s, y - 20.0f * s, y - 64.0f * s, 1.2f, a);
                xy[0] = x + 3.0f * s; xy[1] = y - 63.0f * s; xy[2] = x + (24.0f + fl) * s; xy[3] = y - 56.0f * s; xy[4] = x + 3.0f * s; xy[5] = y - 48.0f * s;
                g_poly(xy, 3, 1, 1.1f, a);
            } else {                             /* a lantern on a pole */
                f32 lv = maxf(0.3f + 0.7f * sat(1.0f - absf(fractf(t * 0.3f) * 10.0f - (f32)i) * 0.8f), mz_lan[(i * 5) % 6]);   /* the cymbals light the lanterns along the line */
                tw_vl(x + 3.0f * s, y - 20.0f * s, y - 48.0f * s, 1.2f, a); tw_hl(x + 3.0f * s, x + 12.0f * s, y - 48.0f * s, 1.2f, a);
                g_glow(x + 12.0f * s, y - 40.0f * s, 12.0f * s, 0.4f * lv * a);
                g_mode(G_PAINT); g_ellipse(x + 12.0f * s, y - 40.0f * s, 4.5f * s, 5.5f * s, 0.0f, (0.1f + 0.7f * lv) * a); g_mode(G_MAX); g_ellipse(x + 12.0f * s, y - 40.0f * s, 4.5f * s, 5.5f * s, 1.0f, a);
            }
        }
        mz_chline += dt * 0.06f * (1.0f + lit);
        tw_l1(214.0f, 92.0f, 0.0f, 210.0f, 0.25f * cq);
    }
    if (mz_st[MZ_LINE] > 0.02f) {       /* TINY: the coast road full of pilgrims walking behind her */
        f32 lq = mz_st[MZ_LINE];
        for (i = 0; i < 30; i++) {
            f32 u = fractf((f32)i / 30.0f + t * 0.006f), x = 140.0f - 150.0f * u + 6.0f * mz_h(12000U + (uint32_t)i), y = 196.0f + 18.0f * mz_h(12010U + (uint32_t)i) - 4.0f * u, s = 0.55f + 0.25f * mz_h(12020U + (uint32_t)i), sw_ = sin_turns(t * 1.1f + (f32)i * 0.37f);
            f32 a = lq * 0.85f * sat(u * 10.0f);
            g_disc(x, y - 18.0f * s, 2.3f * s, a); tw_vl(x, y - 15.0f * s, y - 7.0f * s, 1.4f, a);
            g_line(x, y - 7.0f * s, x + sw_ * 3.0f * s, y, 1.2f, a); g_line(x, y - 7.0f * s, x - sw_ * 3.0f * s, y, 1.2f, a);
            if (i % 4 == 0) { tw_l1(x + 2.0f * s, y - 14.0f * s, x + 3.0f * s, y - 30.0f * s, a); g_disc(x + 3.0f * s, y - 31.0f * s, 1.6f * s, a); }   /* the incense sticks they carry */
        }
    }
    if (mz_st[MZ_TOP] > 0.02f) {        /* SHOP: seen from high above, the road winding through the fields, packed with people */
        f32 tq = mz_st[MZ_TOP], rd[2 * 24];
        for (i = 0; i < 24; i++) { f32 u = (f32)i / 23.0f; rd[2 * i] = 120.0f + 50.0f * sin_turns(u * 1.25f + 0.08f); rd[2 * i + 1] = 44.0f + 160.0f * u; }
        for (i = 0; i < 10; i++) { f32 y = 52.0f + (f32)i * 16.0f, rx = 120.0f + 50.0f * sin_turns((y - 44.0f) * (1.25f / 160.0f) + 0.08f);   /* the paddies either side, row on row, the road between */
            g_line(-(f32)G_BASE_X, y, rx - 14.0f, y, 1.0f, 0.2f * tq); g_line(rx + 14.0f, y, 240.0f + (f32)G_BASE_X, y, 1.0f, 0.2f * tq); }
        g_poly(rd, 24, 0, 13.0f, 0.09f * tq);
        g_poly(rd, 24, 0, 1.0f, 0.25f * tq);
        for (i = 0; i < 150; i++) {
            f32 u = fractf(0.1f + mz_h(12300U + (uint32_t)i) * 0.9f - t * 0.004f), x = 120.0f + 50.0f * sin_turns(u * 1.25f + 0.08f) + (mz_h(12310U + (uint32_t)i) - 0.5f) * 13.0f, y = 44.0f + 160.0f * u + (mz_h(12320U + (uint32_t)i) - 0.5f) * 6.0f;
            if (u < 0.1f) continue;
            g_disc(x, y, 1.1f, tq * (0.45f + 0.4f * mz_h(12330U + (uint32_t)i)));
        }
    }
    ox = 120.0f;
    mz_flash = maxf(0.0f, mz_flash - dt * 3.0f);
    spring_z(&mz_carb, &mz_carbv, 0.0f, 12.0f, 0.3f, dt);
    if (mz_st[MZ_RUN] > 0.02f) {        /* HANDS: the pink supercar, head on, out of the far end of the road and past us */
        f32 rq = mz_st[MZ_RUN], vy = 96.0f, u, z, S, cx, cy, xy2[16];
        int k;
        spring_z(&mz_car, &mz_carv, 0.0f, 4.0f, 0.5f, dt);   /* she sits up the road; each kick brings her surging at us, then she eases back */
        mz_road += dt * (0.25f + 1.2f * lit); mz_horn = maxf(0.0f, mz_horn - dt * 3.0f);
        mz_flash = maxf(0.0f, mz_flash - dt * 4.0f);
        u = 0.66f + 0.16f * sat(mz_car); z = u * u; S = 0.08f + 3.6f * z * z * (3.0f - 2.0f * z) * 0.5f + 1.8f * z * z;
        cx = 120.0f + 26.0f * mz_tilt + 1.5f * sin_turns(t * 0.15f); cy = vy + 6.0f + 150.0f * z + mz_carb * 0.15f * S;
        g_dim(rq);
        {   /* the night sky over the city, the road a dark plane running to it */
            f32 sk[8] = {-50.0f, 0.0f, 290.0f, 0.0f, 290.0f, vy, -50.0f, vy}, rd[8] = {116.0f, vy, 124.0f, vy, 330.0f, 250.0f, -90.0f, 250.0f};
            (void)sk;
            for (k = 0; k < 16; k++) { f32 x = -36.0f + (f32)k * 20.0f, h = 8.0f + 26.0f * mz_h(12600U + (uint32_t)k); tw_l1(x, vy - h, x + 16.0f, vy - h, 0.25f); if (mz_h(12700U + (uint32_t)k) < 0.6f) g_rect(x + 5.0f, vy - h + 4.0f, 3.0f, 3.0f, 0.3f + 0.5f * mz_flash * mz_h(12800U + (uint32_t)k)); }   /* the city, its windows flick on the hits */
            tw_pfill(rd, 4, 0.07f);
        }
        tw_l1(116.0f, vy, -90.0f, 240.0f, 0.6f); tw_l1(124.0f, vy, 330.0f, 240.0f, 0.6f);   /* the road */
        tw_hl(-(f32)G_BASE_X, 240.0f + (f32)G_BASE_X, vy, 1.0f, 0.45f);
        for (k = 0; k < 7; k++) {              /* the centre line rushing at us */
            f32 d0 = fractf((f32)k / 7.0f + mz_road * 0.35f), d1 = minf(1.0f, d0 + 0.06f), y0 = vy + 144.0f * d0 * d0, y1 = vy + 144.0f * d1 * d1;
            g_line(120.0f, y0, 120.0f, y1, 0.8f + 4.0f * d0, 0.8f);
        }
        for (k = 0; k < 10; k++) {             /* the lamp posts going by */
            f32 d = fractf((f32)(k >> 1) / 5.0f + mz_road * 0.35f + 0.1f), sd = (k & 1) ? 1.0f : -1.0f, x = 120.0f + sd * (10.0f + 300.0f * d * d), y = vy + 144.0f * d * d, h = 8.0f + 160.0f * d * d;
            tw_vl(x, y, y - h, 0.8f + 2.0f * d, 0.6f); g_disc(x - sd * h * 0.12f, y - h, 1.0f + 4.0f * d, 0.4f + 0.5f * mz_flash);
        }
        {   /* the car, front on: low and wide, solid pink, the dark windscreen, her in it */
            static const f32 CAR[16] = {-60, 0, 60, 0, 58, -15, 42, -22, 26, -38, -26, -38, -42, -22, -58, -15};
            static const f32 GLS[8] = {-23, -36, 23, -36, 35, -23, -35, -23};
            for (k = 0; k < 8; k++) { xy2[2 * k] = cx + CAR[2 * k] * S; xy2[2 * k + 1] = cy + CAR[2 * k + 1] * S; }
            g_glow(cx, cy + 2.0f * S, 70.0f * S, 0.25f);   /* its shadow-light on the road */
            tw_shape(xy2, 8, 1, 0.78f, 1.0f + 0.9f * S, 1.0f);
            tw_prect(cx - 58.0f * S, cy - 15.0f * S, 116.0f * S, 4.0f * S, 0.95f);   /* the shoulder line catching the light */
            for (k = 0; k < 4; k++) { xy2[2 * k] = cx + GLS[2 * k] * S; xy2[2 * k + 1] = cy + GLS[2 * k + 1] * S; }
            tw_shape(xy2, 4, 1, 0.15f, 0.8f + 0.6f * S, 1.0f);
            tw_pell(cx, cy - 28.5f * S, 4.2f * S, 5.0f * S, 0.95f); g_ellipse(cx, cy - 28.5f * S, 4.2f * S, 5.0f * S, 0.5f + 0.4f * S, 1.0f);   /* her face */
            tw_prect(cx - 6.0f * S, cy - 36.0f * S, 12.0f * S, 3.0f * S, 1.0f);                    /* the crown */
            for (k = -2; k <= 2; k++) tw_vl(cx + (f32)k * 2.4f * S, cy - 33.0f * S, cy - 30.5f * S + 0.8f * S * sin_turns(t * 0.7f + (f32)k * 0.2f), 0.4f + 0.3f * S, 0.9f);   /* its beads */
            g_arc(cx, cy - 22.0f * S, 6.0f * S, 0.55f, 0.95f, 0.6f + 0.5f * S, 1.0f);                       /* the wheel */
            for (k = -1; k <= 1; k += 2) {
                f32 hx = cx + (f32)k * 45.0f * S, hy = cy - 9.0f * S;
                g_glow(hx, hy, (10.0f + 18.0f * mz_flash) * S + 4.0f, 0.25f + 0.6f * mz_flash);
                tw_pell(hx, hy, 8.0f * S, 3.5f * S, 0.6f + 0.4f * mz_flash); g_ellipse(hx, hy, 8.0f * S, 3.5f * S, 0.7f + 0.5f * S, 1.0f);
                tw_prect(cx + (f32)k * 50.0f * S - 6.0f * S, cy - 1.0f * S, 12.0f * S, 7.0f * S, 0.12f);      /* the tyres */
            }
            for (k = -3; k <= 3; k++) tw_vl(cx + (f32)k * 5.0f * S, cy - 9.0f * S, cy - 4.0f * S, 0.6f + 0.5f * S, 0.35f);   /* the grille */
            if (mz_horn > 0.02f) for (k = 1; k <= 3; k++) g_arc(cx, cy - 6.0f * S, (14.0f + 12.0f * (f32)k + 30.0f * (1.0f - mz_horn)) * S, 0.6f, 0.9f, 1.4f, mz_horn * (1.0f - 0.25f * (f32)k));   /* the horn: rings off the bonnet */
        }
        g_dim(1.0f);
    }
    /* the chair. Everything from here to the poles hangs off the bearers' shoulders. */
  { int gk, ngh = 0; f32 ox0 = ox, sc0 = sc, tr = mz_st[MZ_TRIO], tp = mz_st[MZ_TOP];
   for (gk = ngh; gk >= 0; gk--) {
    f32 oyx = 0.0f;
    ox = ox0 + (f32)gk * 16.0f * 0.0f * sin_turns(t * 0.33f - 0.06f * (f32)gk);
    sc = sc0;
    if (tr > 0.02f) {   /* TAPE: 搶轎: one chair, a crowd on each end of the poles, shoving it back and forth */
        ox = lerpf(ox, 120.0f + 0.4f * clampf(mz_push, -80.0f, 80.0f), tr);
        sc = sc0 * lerpf(1.0f, 0.62f, tr);
        oyx = tr * 30.0f;
    }
    if (tp > 0.02f) { ox = lerpf(ox, 120.0f + 50.0f * sin_turns(0.03f * 1.25f + 0.08f), tp); sc = sc0 * (1.0f - 0.68f * tp); oyx = tp * (36.0f - 124.0f - mz_st[MZ_OY]); }   /* SHOP: shrinks to the spark at the head of the line */
    if (mz_st[MZ_RUN] > 0.98f) break;   /* HANDS: she is in the car */
    g_dim((gk && tr < 0.02f ? 0.22f + 0.12f * (f32)(3 - gk) : 1.0f) * (1.0f - mz_st[MZ_RUN]));
    oy = 124.0f + mz_st[MZ_OY] + oyx + mz_bob * 0.16f + (1.2f + 1.2f * maxf(0.0f, mz_st[MZ_WALK] - 1.0f)) * sin_turns(mz_walk);
    if (!gk || tr > 0.02f)   /* (the ghost chairs behind go without: four big glows a frame were the heaviest thing here) */
        g_glow(ox, oy, 40.0f * maxf(0.2f, sc / maxf(sc0, 0.01f)), 0.1f + 0.16f * lit + 0.3f * mz_halo + 0.3f * tp);
    if (mz_halo > 0.02f)
        for (j = 0; j < 2; j++)
            g_ring(ox, oy, 66.0f + (1.0f - mz_halo + (f32)j * 0.25f) * 70.0f, 1.4f, mz_halo * (0.7f - 0.25f * (f32)j));
#define TX(px, py) (ox + ((px) - (py) * mz_tilt * 0.06f) * sc)
#define TY(px, py) (oy + ((py) + (px) * mz_tilt * 0.06f) * sc)
#define TPOLY(src, n, closed, w, a) do { int q_; for (q_ = 0; q_ < (n); q_++) { xy[2 * q_] = TX((src)[2 * q_], (src)[2 * q_ + 1]); xy[2 * q_ + 1] = TY((src)[2 * q_], (src)[2 * q_ + 1]); } g_poly(xy, (n), (closed), (w), (a)); } while (0)
    g_line(TX(-124.0f, 38.0f), TY(-124.0f, 38.0f), TX(124.0f, 38.0f), TY(124.0f, 38.0f), 2.6f, 0.85f);     /* the poles */
    g_line(TX(-124.0f, 43.0f), TY(-124.0f, 43.0f), TX(124.0f, 43.0f), TY(124.0f, 43.0f), 1.2f, 0.4f);
    {
        int q_;
        for (q_ = 0; q_ < 4; q_++) { xy[2 * q_] = TX(BODY[2 * q_], BODY[2 * q_ + 1]); xy[2 * q_ + 1] = TY(BODY[2 * q_], BODY[2 * q_ + 1]); }
        tw_pfill(xy, 4, 0.0f);
    }
    TPOLY(BODY, 4, 1, 1.8f, 0.95f);
    TPOLY(WIN, 4, 1, 1.2f, 0.7f);
    g_line(TX(-36.0f, 32.0f), TY(-36.0f, 32.0f), TX(36.0f, 32.0f), TY(36.0f, 32.0f), 1.2f, 0.7f);
    for (i = 0; i < 7; i++) g_ring(TX(-27.0f + (f32)i * 9.0f, 39.0f), TY(-27.0f + (f32)i * 9.0f, 39.0f), 2.2f * sc, 1.0f, 0.75f);
    for (j = -1; j <= 1; j += 2)
        tw_l1(TX((f32)j * 31.0f, -30.0f), TY((f32)j * 31.0f, -30.0f), TX((f32)j * 31.0f, 32.0f), TY((f32)j * 31.0f, 32.0f), 0.5f);
    TPOLY(EAVE, 4, 1, 1.5f, 0.9f);               /* the roof: tiles, and a ridge that turns up at both ends like a swallow's tail */
    for (i = 0; i < 9; i++)
        tw_l1(TX(-36.0f + (f32)i * 9.0f, -46.0f), TY(-36.0f + (f32)i * 9.0f, -46.0f), TX(-48.0f + (f32)i * 12.0f, -31.0f), TY(-48.0f + (f32)i * 12.0f, -31.0f), 0.4f);
    TPOLY(RIDGE, 6, 0, 2.4f, 1.0f);
    g_ring(TX(0.0f, -53.0f), TY(0.0f, -53.0f), 4.0f * sc, 1.4f, 1.0f);
    g_disc(TX(0.0f, -53.0f), TY(0.0f, -53.0f), 1.4f * sc, 0.6f + 0.4f * lit);
    for (j = -1; j <= 1; j += 2)                 /* a string of beads off each corner */
        for (i = 0; i < 5; i++)
            g_disc(TX((f32)j * 56.0f, -30.0f) - mz_bead * 0.05f * (f32)(i * i) + lean * 0.12f * (f32)i, TY((f32)j * 56.0f, -30.0f) + 4.0f + (f32)i * 5.0f, 1.5f, 0.85f);
    /* and her, in it: the flat-topped crown, the curtain of beads before her face, eyes lowered */
    g_arc(TX(0.0f, 34.0f), TY(0.0f, 34.0f), 21.0f * sc, 0.56f, 0.94f, 1.5f, 0.8f);                      /* shoulders */
    g_arc(TX(0.0f, 20.0f), TY(0.0f, 20.0f), 13.0f * sc, 0.1f, 0.4f, 1.2f, 0.7f);                        /* the collar */
    {   /* HALL, close: her robe and the niche painted, her face the brightest thing */
        f32 hq2 = sat(mz_st[MZ_SC] - 2.0f);
        if (hq2 > 0.02f) { int q_; for (q_ = 0; q_ < 4; q_++) { xy[2 * q_] = TX(WIN[2 * q_], WIN[2 * q_ + 1]); xy[2 * q_ + 1] = TY(WIN[2 * q_], WIN[2 * q_ + 1]); } tw_pfill(xy, 4, 0.22f * hq2); {   /* the statue's upper body: the robe from the neck down past the frame, cloud collar, her hands holding the tablet */
                static const f32 ROBE[12] = {-5.0f, 11.0f, 5.0f, 11.0f, 19.0f, 20.0f, 27.0f, 60.0f, -27.0f, 60.0f, -19.0f, 20.0f};
                static const f32 CLD[12] = {-15.0f, 17.0f, -8.0f, 13.0f, 8.0f, 13.0f, 15.0f, 17.0f, 9.0f, 27.0f, -9.0f, 27.0f};
                for (q_ = 0; q_ < 6; q_++) { xy[2 * q_] = TX(ROBE[2 * q_], ROBE[2 * q_ + 1]); xy[2 * q_ + 1] = TY(ROBE[2 * q_], ROBE[2 * q_ + 1]); }
                tw_pfill(xy, 6, 0.42f * hq2); g_poly(xy, 6, 1, 1.2f, 0.8f * hq2);
                for (q_ = 0; q_ < 6; q_++) { xy[2 * q_] = TX(CLD[2 * q_], CLD[2 * q_ + 1]); xy[2 * q_ + 1] = TY(CLD[2 * q_], CLD[2 * q_ + 1]); }
                tw_pfill(xy, 6, 0.62f * hq2); g_poly(xy, 6, 1, 1.1f, 0.9f * hq2);
                xy[0] = TX(-2.2f, 26.0f); xy[1] = TY(-2.2f, 26.0f); xy[2] = TX(2.2f, 26.0f); xy[3] = TY(2.2f, 26.0f);
                xy[4] = TX(2.8f, 46.0f); xy[5] = TY(2.8f, 46.0f); xy[6] = TX(-2.8f, 46.0f); xy[7] = TY(-2.8f, 46.0f);
                tw_pfill(xy, 4, 0.85f * hq2); g_poly(xy, 4, 1, 1.0f, hq2);   /* the tablet */
                tw_pell(TX(0.0f, 41.0f), TY(0.0f, 41.0f), 6.5f * sc, 3.5f * sc, 0.6f * hq2); g_ellipse(TX(0.0f, 41.0f), TY(0.0f, 41.0f), 6.5f * sc, 3.5f * sc, 1.1f, 0.85f * hq2);   /* the hands round it, sleeves falling */
            } }
        g_mode(G_PAINT); g_ellipse(TX(0.0f, 2.0f), TY(0.0f, 2.0f), 9.0f * sc, 10.5f * sc, 0.0f, 0.1f + 0.7f * hq2); g_mode(G_MAX);
    }
    g_ellipse(TX(0.0f, 2.0f), TY(0.0f, 2.0f), 9.0f * sc, 10.5f * sc, 1.4f, 0.95f);
    for (j = -1; j <= 1; j += 2) {
        if (mz_st[MZ_SC] > 2.0f) {   /* HALL, close: a statue's eyes, long and narrow, dark on the painted face; on the beat they open a little wider */
            f32 ex = TX((f32)j * 4.0f, 0.8f), ey = TY((f32)j * 4.0f, 0.8f), op = 0.35f + 0.65f * sat(mz_eye * 1.4f);
            g_mode(G_PAINT); tw_pell(ex, ey, 2.6f * sc, 0.75f * sc * op, 0.12f); g_mode(G_MAX);
            g_arc(ex, ey + 1.2f * sc, 2.9f * sc, 0.58f, 0.92f, 1.1f, 0.85f);   /* the upper lid */
            g_disc(ex + (f32)j * -0.6f * sc, ey - 0.15f * sc * op, 0.35f * sc * op, 0.8f);   /* a glint */
        } else if (mz_eye > 0.3f) { tw_pell(TX((f32)j * 4.0f, 0.5f), TY((f32)j * 4.0f, 0.5f), 2.2f * sc, 1.4f * sc * sat(mz_eye * 1.6f), 1.0f); tw_pdisc(TX((f32)j * 4.0f, 0.5f), TY((f32)j * 4.0f, 0.5f), 0.9f * sc, 0.08f); }   /* on the beat her eyes open */
        else g_arc(TX((f32)j * 4.0f, 0.5f), TY((f32)j * 4.0f, 0.5f), 2.8f * sc, 0.06f, 0.44f, 1.2f, 1.0f);   /* eyes, closed */
        if (mz_st[MZ_SC] > 2.0f) g_mode(G_PAINT);   /* on her painted face the features go in dark */
        g_arc(TX((f32)j * 4.0f, -1.5f), TY((f32)j * 4.0f, -1.5f), 4.2f * sc, 0.58f, 0.92f, 1.0f, mz_st[MZ_SC] > 2.0f ? 0.15f : 0.6f); /* brows */
        g_mode(G_MAX);
        g_disc(TX((f32)j * 10.0f, 9.0f), TY((f32)j * 10.0f, 9.0f), 1.3f, 0.9f);                         /* earrings */
    }
    if (mz_st[MZ_SC] > 2.0f) { g_mode(G_PAINT); tw_pell(TX(0.0f, 6.6f), TY(0.0f, 6.6f), 1.7f * sc, (0.35f + 0.35f * mz_eye) * sc, 0.18f); g_mode(G_MAX); }   /* small closed lips; on the beat they part a little */
    else g_arc(TX(0.0f, 6.0f), TY(0.0f, 6.0f), 2.6f * sc, 0.1f, 0.4f, 1.1f, 0.9f);                           /* and the least of smiles */
    if (mz_st[MZ_SC] <= 2.0f) g_disc(TX(0.0f, -5.0f), TY(0.0f, -5.0f), 0.9f, 0.9f);
    TPOLY(CROWN, 4, 1, 1.4f, 0.95f);
    g_line(TX(-15.0f, -19.0f), TY(-15.0f, -19.0f), TX(15.0f, -19.0f), TY(15.0f, -19.0f), 2.4f, 1.0f);
    for (i = 0; i < 7; i++)
        for (j = 0; j < (mz_st[MZ_SC] > 2.0f ? 5 : 3); j++)   /* HALL: the bead strings hang down in front of her eyes */
            g_disc(TX(-13.5f + (f32)i * 4.5f, -16.0f) + mz_bead * 0.07f * (f32)(j + 1) * (i & 1 ? 1.0f : -1.0f), TY(-13.5f + (f32)i * 4.5f, -16.0f) + 0.5f + (f32)j * 3.3f, 0.95f, 1.0f);
    /* the four who carry her */
    for (i = 0; i < 4; i++) {
        static const f32 BX[4] = {-104.0f, -74.0f, 74.0f, 104.0f};
        if (tp < 0.6f) mz_bearer(TX(BX[i], 38.0f), TY(BX[i], 38.0f) + 1.0f, mz_walk * 0.5f + (f32)i * 0.27f, 0.95f * (1.0f - tp / 0.6f));
    }
    if (tr > 0.02f)   /* TAPE: the two crowds piled on behind the bearers, every one leaning into it */
        for (i = 0; i < 6; i++) {
            f32 sd = i < 3 ? -1.0f : 1.0f, k2 = (f32)(i % 3), x = TX(sd * (128.0f + 20.0f * k2), 38.0f) + sd * 4.0f * k2, y = TY(sd * 128.0f, 38.0f) + 2.0f + 3.0f * k2, sh = 8.0f * clampf(mz_pushv * 0.02f, -1.0f, 1.0f);
            g_dim(tr * (1.0f - 0.18f * k2));
            mz_bearer(x - sh, y, t * 1.5f + (f32)i * 0.37f, 0.9f);
            g_line(x - sh + 3.0f * -sd, y + 4.0f, x - sh - 14.0f * sd, y + 2.0f, 1.6f, 0.9f);   /* both arms into the back in front */
        }
   }
   g_dim(1.0f); ox = ox0; sc = sc0; }
    if (mz_st[MZ_SC] > 2.0f) {          /* HALL: up close she gives off light, ten thousand rays, in front of the shrine and out past every edge of the frame */
        f32 hq = sat(mz_st[MZ_SC] - 2.0f), fy = 124.0f + mz_st[MZ_OY] + 2.0f * sc;
        for (i = 0; i < 20; i++) {
            f32 an = ((f32)i + 0.5f * (f32)(i & 1)) / 20.0f + t * 0.01f, l = (0.5f + 0.5f * (f32)(i & 1)) * (1.0f + 0.6f * lit + mz_halo);
            g_line(120.0f + cos_turns(an) * 30.0f * sc, fy + sin_turns(an) * 30.0f * sc, 120.0f + cos_turns(an) * 300.0f * l, fy + sin_turns(an) * 300.0f * l, 1.0f + 3.0f * (f32)(i & 1) * (0.5f + mz_halo), hq * (0.3f + 0.3f * lit + 0.6f * mz_halo + 0.3f * mz_flash));
        }
    }
#undef TX
#undef TY
#undef TPOLY
    /* the street, and those along it who go down on their knees as she comes over them */
    tw_hl(-(f32)G_BASE_X, 240.0f + (f32)G_BASE_X, 216.0f, 1.0f, 0.3f);
    if (mz_st[MZ_CRAWL] > 0.02f)          /* DICE: 鑽轎腳: two rows of people on their knees right under her path */
        for (j = 0; j < 2; j++)
            for (i = 0; i < 9; i++) {
                f32 cq = mz_st[MZ_CRAWL], x = 12.0f + (f32)i * 27.0f + (f32)j * 13.0f, y = 186.0f + (f32)j * 22.0f, s = 1.3f + 0.2f * (f32)j, bw = 0.5f + 0.5f * sin_turns(t * 0.25f - (f32)i * 0.09f);
                g_arc(x, y, 9.0f * s, 0.5f, 1.0f, 1.4f, 0.75f * cq);
                g_ring(x + 10.0f * s, y - 2.0f * s + 2.0f * bw, 3.0f * s, 1.2f, 0.75f * cq);
                g_line(x + 7.0f * s, y - 3.0f * s, x + 13.0f * s, y + 1.0f, 1.2f, 0.6f * cq);
            }
    for (i = -(G_BASE_X > 0 ? 2 : 0); i < 8 + (G_BASE_X > 0 ? 2 : 0); i++) {   /* (the MPC's wider screen: the people go on out to both edges) */
        f32 pb = (i >= 0 && i < 8) ? maxf(mz_pb[i], 0.6f * maxf(i > 0 ? mz_pb[i - 1] : 0.0f, i < 7 ? mz_pb[i + 1] : 0.0f) - 0.25f) : 0.0f;
        f32 x = 18.0f + (f32)i * 29.0f, b = sat(mz_bow * (1.0f - 0.1f * (f32)(i % 3)) + pb + mz_st[MZ_CROWD] * smooth01(sat(sin_turns(t * 0.12f - (f32)i * 0.07f) * 1.6f)) + mz_st[MZ_KNEEL]), hx = x + 9.0f - 2.0f * b, hy = 219.0f + 9.0f * b;
        g_arc(x, 233.0f, 9.0f, 0.5f, 1.0f, 1.4f, 0.6f * (1.0f - mz_st[MZ_RUN]));
        g_ring(hx, hy, 3.2f, 1.2f, 0.6f * (1.0f - mz_st[MZ_RUN]));
    }
    /* firecrackers: what flies, and the smoke each leaves */
    for (i = 0; i < NSPK; i++) {
        Spk *p = &spk[i];
        if (p->life <= 0.0f) continue;
        p->life -= dt * 1.0f;
        p->vy += 120.0f * dt;
        p->x += (p->vx + lean * 4.0f) * dt; p->y += p->vy * dt;
        g_line(p->x, p->y, p->x - p->vx * 0.1f, p->y - p->vy * 0.1f, 1.8f, sat(p->life * 2.5f));
        g_disc(p->x, p->y, 2.3f, sat(p->life * 3.0f));
        if (p->life > 0.75f) g_glow(p->x, p->y, 13.0f, (p->life - 0.75f) * 3.0f);
        if (p->life < 0.35f) g_ring(p->x, p->y, 1.0f + (0.35f - p->life) * (8.0f + 10.0f * storm), 1.0f, p->life * 1.2f);
    }
    if (mz_st[MZ_TRIO] > 0.02f) {   /* TAPE: 會香 as a fighting game: two life bars along the top; every drum hits one side; one runs out, it flashes, and both fill back up */
        f32 q = mz_st[MZ_TRIO];
        for (i = 0; i < 2; i++) {
            f32 x0 = i ? 132.0f : 8.0f - (f32)G_BASE_X, w = 100.0f + (f32)G_BASE_X, f = mz_hp[i] * w;   /* (MPC: out to both edges) */
            mz_hpd[i] = maxf(0.0f, mz_hpd[i] - dt * 4.0f);
            tw_prect(i ? x0 + w - f : x0, 10.0f, f, 7.0f, (0.55f + 0.45f * mz_hpd[i]) * q * (mz_ko > 0.0f && mz_hp[i] <= 0.0f ? 0.0f : 1.0f));
            g_poly((f32[]){x0 - 1.5f, 8.5f, x0 + w + 1.5f, 8.5f, x0 + w + 1.5f, 18.5f, x0 - 1.5f, 18.5f}, 4, 1, 1.0f, q);
        }
        g_ring(120.0f, 13.5f, 7.0f, 1.2f, q); g_disc(120.0f, 13.5f, 2.0f + 3.0f * mz_ko, q);
        if (mz_ko > 0.0f) { mz_ko -= dt * 0.6f; if (sin_turns(mz_ko * 6.0f) > 0.0f) g_glow(120.0f, 13.5f, 40.0f, 0.6f * q); if (mz_ko <= 0.0f) mz_hp[0] = mz_hp[1] = 1.0f; }
    }
}

const InstDef inst_plunk = {
    "MAZU",
    {255, 120, 180},
    {"TUNE", "DECAY", "WIND", "STORM"},
    {"TEMPLE", "FAR", "DRY", "BIGDRUM", "CYMBALS", "FIRE", "ELECTRO", "NIGHT"},
    {{50, 50, 20, 15}, 0, {0, 50, 100, 80}, {0, 55, 0, 0}, {0, 3, 18, 50}, {0, 3, 1, 60}, {0, 0, 0}},
    0.7f,
    plunk_block, plunk_note, plunk_render, 0, mazu_draw,
};
