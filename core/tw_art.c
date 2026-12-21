/* OLD DIGGA / 台灣之聲 (the sound of Taiwan): our own pictures for h1's instruments.
 * Every picture here is drawn from a blank screen; nothing of h1's own art is used. What is kept is how h1
 * works: the four knobs mean what they mean in the instrument that sounds, every picture has clocks of its
 * own so it moves when nobody plays, every hit goes through a spring, and something small happens when idle.
 * Built on h1 by Jake Handy (MIT). */
#include "internal.h"
#include "dsp.h"
#include "tw_art.h"

static f32 twh(uint32_t n)
{
    n ^= n >> 15; n *= 0x2c1b3c6dU; n ^= n >> 12; n *= 0x297a2d39U; n ^= n >> 15;
    return (f32)(n >> 8) * (1.0f / 16777216.0f);
}
static f32 tw_ease(f32 *x, f32 to, f32 rate, f32 dt) { *x += (to - *x) * minf(1.0f, dt * rate); return *x; }
/* a station's look drifts into the new preset over ~2 s, never snaps */
SMALL void tw_pfill(const f32 *xy, int n, f32 fill) { g_mode(G_PAINT); g_fill(xy, n, fill); g_mode(G_MAX); }   /* a painted shape */
SMALL void tw_shape(const f32 *xy, int n, int closed, f32 fill, f32 w, f32 a) { tw_pfill(xy, n, fill); g_poly(xy, n, closed, w, a); }   /* painted, then outlined */
SMALL void tw_wide(f32 y0, f32 y1, f32 w, f32 a) { g_line(-(f32)G_BASE_X, y0, 240.0f + (f32)G_BASE_X, y1, w, a); }   /* a line right across, past both edges */
SMALL void tw_prect(f32 x, f32 y, f32 w, f32 h, f32 a)
{   /* a fill that reaches an edge of the screen goes on past it, so a piece gliding in or out never shows the fill's own edge (a "block") */
    f32 L = -(f32)G_BASE_X, R = 240.0f + (f32)G_BASE_X;
    if (x <= L + 1.0f) { w += 60.0f; x -= 60.0f; }
    if (x + w >= R - 1.0f) w += 60.0f;
    if (y <= 1.0f) { h += 60.0f; y -= 60.0f; }
    if (y + h >= 239.0f) h += 60.0f;
    g_mode(G_PAINT); g_rect(x, y, w, h, a); g_mode(G_MAX);
}
static void tw_band(f32 y, f32 h, f32 a) { tw_prect(-(f32)G_BASE_X, y, 240.0f + 2.0f * (f32)G_BASE_X, h, a); }   /* a painted band right across */
SMALL void tw_pdisc(f32 x, f32 y, f32 r, f32 a) { g_mode(G_PAINT); g_disc(x, y, r, a); g_mode(G_MAX); }
SMALL void tw_pell(f32 x, f32 y, f32 rx, f32 ry, f32 a) { g_mode(G_PAINT); g_ellipse(x, y, rx, ry, 0.0f, a); g_mode(G_MAX); }
SMALL void tw_l1(f32 x0, f32 y0, f32 x1, f32 y1, f32 a) { g_line(x0, y0, x1, y1, 1.0f, a); }
SMALL void tw_hl(f32 x0, f32 x1, f32 y, f32 w, f32 a) { g_line(x0, y, x1, y, w, a); }
SMALL void tw_vl(f32 x, f32 y0, f32 y1, f32 w, f32 a) { g_line(x, y0, x, y1, w, a); }
SMALL static void tw_wave(f32 y, f32 amp, f32 ph, f32 dk, f32 w, f32 a)   /* a swell right across: twelve pieces, each a step further round */
{
    int k;
    for (k = 0; k < 12; k++) g_line(-40.0f + (f32)k * 27.0f, y + amp * sin_turns(ph + (f32)k * dk), -13.0f + (f32)k * 27.0f, y + amp * sin_turns(ph + (f32)(k + 1) * dk), w, a);
}
/* the sky as one painted plane, brightest at the top, from the top of the frame down to row y */
SMALL void tw_sky(f32 y, f32 top, f32 bot) { f32 q[8] = {-50.0f, -80.0f, 290.0f, -80.0f, 290.0f, y, -50.0f, y}; g_mode(G_PAINT); g_fillv(q, 4, 0.0f, top, y, bot); g_mode(G_MAX); }
/* hills right across as painted upright strips down to the bottom: base row y, height amp, its own shape from seed */
SMALL void tw_hills(f32 y, f32 amp, uint32_t seed, f32 fill, f32 line)
{
    int k;
    for (k = 0; k < 9; k++) {
        f32 x0 = -40.0f + (f32)k * 40.0f, y0 = y - amp * twh(seed + (uint32_t)k), y1 = y - amp * twh(seed + (uint32_t)k + 1U), q[8] = {x0, y0, x0 + 40.5f, y1, x0 + 40.5f, 260.0f, x0, 260.0f};
        if (fill > 0.0f) tw_pfill(q, 4, fill);
        tw_l1(x0, y0, x0 + 40.0f, y1, line);
    }
}
/* a ribbon of cloth from (x, y): n pieces of length l, heading ang (turns) and bending by bend per piece, a wave
 * running down it (ph), w wide at the root narrowing to the tip, painted f with a bright edge */
/* a water sleeve: a long silk that flows like water. A wave keeps running down its length (never still), the
 * cloth hardly narrows, and a band of light slides down the middle of it the way light runs down a stream. */
SMALL void tw_ribbon(f32 x, f32 y, f32 ang, f32 bend, f32 l, f32 w, f32 wave, f32 ph, f32 f)
{
    int i;
    f32 cx[13], cy[13], E0[26], E1[26];
    cx[0] = x; cy[0] = y;
    for (i = 0; i < 12; i++) {   /* the middle of the cloth, node by node */
        f32 u = (f32)(i + 1) * (1.0f / 12.0f), a = ang + bend * (f32)i + wave * (0.3f + u) * sin_turns(ph - u * 2.2f);
        cx[i + 1] = cx[i] + cos_turns(a) * l; cy[i + 1] = cy[i] + sin_turns(a) * l;
    }
    for (i = 0; i <= 12; i++) {   /* its two edges, each node's width across the averaged direction: one smooth line each side */
        int a0 = i > 0 ? i - 1 : 0, a1 = i < 12 ? i + 1 : 12;
        f32 u = (f32)i * (1.0f / 12.0f), dx = cx[a1] - cx[a0], dy = cy[a1] - cy[a0], dl = 1.0f / maxf(0.01f, sqrtfx(dx * dx + dy * dy));
        f32 ww = w * (1.0f - 0.25f * u + 0.12f * u * sin_turns(ph * 1.3f - u * 3.0f));
        E0[i * 2] = cx[i] - dy * dl * ww; E0[i * 2 + 1] = cy[i] + dx * dl * ww;
        E1[i * 2] = cx[i] + dy * dl * ww; E1[i * 2 + 1] = cy[i] - dx * dl * ww;
    }
    for (i = 0; i < 12; i++) {   /* one even tone of silk, laid along the middle: one smooth cloth, no seams; the light runs down it like water */
        f32 dx = E0[i * 2] - E1[i * 2], dy = E0[i * 2 + 1] - E1[i * 2 + 1], gl = sin_turns(ph * 0.8f - (f32)i * 0.25f);
        g_line(cx[i], cy[i], cx[i + 1], cy[i + 1], 0.8f * sqrtfx(dx * dx + dy * dy), f * 0.8f);
        if (gl > 0.25f) g_line(cx[i], cy[i], cx[i + 1], cy[i + 1], 1.4f, f * (gl - 0.25f) * 1.3f);
    }
    g_poly(E0, 13, 0, 1.0f, f); g_poly(E1, 13, 0, 1.0f, f * 0.8f);
    tw_l1(E0[24], E0[25], E1[24], E1[25], f * 0.8f);   /* the hem of the silk */
}
/* each station's 8 looks, in hundredths (every value has two decimals at most; int16 halves the tables) */
SMALL static void tw_style(f32 *cur, const int16_t *to, int n, const Vis *vis)
{
    f32 k = 1.0f - exp2fx(-vis->dt * 1.4f);
    int i;
    for (i = 0; i < n; i++) {
        f32 v = (f32)to[i] * 0.01f;
        cur[i] = vis->fresh ? v : cur[i] + (v - cur[i]) * k;
    }
}
static f32 tw_pf(f32 pitch) { return fractf((pitch - 48.0f) * (1.0f / 25.0f)); }       /* where a note sits, left to right */
static int tw_pc(const VVoice *v) { return (((int)(v->pitch + 0.5f)) % 12 + 12) % 12; }
static f32 tw_vel(const VVoice *v) { return (f32)v->vel * (1.0f / 127.0f); }
/* a ridge given as x,y pairs: its height at x */
static f32 tw_ridge(const f32 *r, int n, f32 x)
{
    int i;
    if (x <= r[0]) return r[1];
    for (i = 1; i < n; i++)
        if (x <= r[i * 2]) {
            f32 u = (x - r[i * 2 - 2]) / (r[i * 2] - r[i * 2 - 2]);
            return lerpf(r[i * 2 - 1], r[i * 2 + 1], u);
        }
    return r[n * 2 - 1];
}
/* the land under a ridge, down to yb, painted to shade a (so nothing behind shows through) */
SMALL static void tw_land(const f32 *r, int n, f32 yb, f32 a)
{
    int i;
    g_mode(G_PAINT);
    for (i = 0; i + 1 < n; i++) {
        f32 q[8];
        /* whole-pixel sides, overlapping by one: no half-covered column (a seam) where two strips meet */
        f32 xl = (f32)ifloor(r[i * 2]), xr = (f32)ifloor(r[i * 2 + 2]) + 1.0f;
        q[0] = xl; q[1] = r[i * 2 + 1]; q[2] = xr; q[3] = r[i * 2 + 3];
        q[4] = xr; q[5] = yb; q[6] = xl; q[7] = yb;
        g_fill(q, 4, a);
    }
    if (G_BASE_X > 0) {                          /* (a wider screen: the land goes on, level, past both ends) */
        f32 l = r[0], rr = r[n * 2 - 2];
        if (l > -(f32)G_BASE_X) g_rect(-(f32)G_BASE_X, r[1], l + (f32)G_BASE_X + 0.6f, yb - r[1], a);
        if (rr < 240.0f + (f32)G_BASE_X) g_rect(rr, r[n * 2 - 1], 240.0f + (f32)G_BASE_X - rr, yb - r[n * 2 - 1], a);
    }
    g_mode(G_MAX);
}
SMALL static void tw_stars(int n, uint32_t seed, f32 ymax, f32 t, f32 a)
{
    int i;
    for (i = 0; i < n; i++) {
        f32 h = twh(seed + (uint32_t)i * 7919U), x = twh(seed + (uint32_t)i * 104729U + 3U) * (240.0f + 2.0f * (f32)G_BASE_X) - (f32)G_BASE_X, y = 16.0f + h * (ymax - 16.0f);
        g_disc(x, y, 0.6f + 0.6f * h, a * (0.35f + 0.65f * (0.5f + 0.5f * sin_turns(t * (0.11f + 0.2f * h) + h * 9.0f))));
    }
}

/* =========================================================================================================
 * 平溪 PINGXI (on KNOT, the bells). Every note is a sky lantern let go over the old street.
 *   K1 BLOOM  bigger, brighter lanterns     K2 RING   how long each one stays alight
 *   K3 TWIST  the wind takes them           K4 WARP   the flames gutter
 * ========================================================================================================= */
#define PXN 33
typedef struct { f32 x, y, vx, vy, age, life, sz, ph, key; uint32_t ser; int8_t own, live; } PxL;
static PxL pxl[PXN + 1];   /* (the last one is a spare that is never drawn) */
static int px_word;        /* BOWL: a new lantern takes the first free place in 平安, never one already standing */
static uint32_t px_ser[NVOICE];
static int px_i;
static f32 px_idle, px_star, px_sx, px_sy, px_fest, px_wa;
static int px_strokes;
static f32 px_wfull, px_wrel;   /* TEMPLE: the finished wish hangs a moment; BOWL: 平安 complete, held, then let go */
static uint32_t px_wn;   /* TEMPLE: which wish this is: each one is written differently */

SMALL static int px_spawn(f32 x, f32 y, f32 sz, f32 life, f32 ph)
{
    PxL *l;
    int at = px_i;
    if (px_word) { for (at = 0; at < PXN && pxl[at].live; at++) ; }   /* (all 33 up: the spare takes it and it is never seen) */
    else px_i = (px_i + 1) % PXN;
    l = &pxl[at];
    l->x = x; l->y = y; l->vx = 0.0f; l->vy = -8.0f; l->sz = sz; l->life = life; l->age = 0.0f; l->ph = ph; l->key = ph; l->own = -1; l->live = 1;
    return at;
}
static SMALL void px_lantern(f32 x, f32 y, f32 s, f32 a, f32 fl, f32 tilt)
{
    f32 w = 6.4f * s, h = 9.0f * s, k = tilt * h, p[16];
    p[0] = x - 0.72f * w + k; p[1] = y - h; p[2] = x + 0.72f * w + k; p[3] = y - h;
    p[4] = x + w + k * 0.6f; p[5] = y - 0.45f * h; p[6] = x + 0.9f * w + k * 0.2f; p[7] = y + 0.1f * h;
    p[8] = x + 0.5f * w; p[9] = y + h; p[10] = x - 0.5f * w; p[11] = y + h;
    p[12] = x - 0.9f * w + k * 0.2f; p[13] = y + 0.1f * h; p[14] = x - w + k * 0.6f; p[15] = y - 0.45f * h;
    g_glow(x, y, 3.4f * w, a * 0.3f * fl);
    g_paint_in(a); g_fillv(p, 8, y - h, 0.16f, y + h, 0.7f * fl); g_paint_out();
    g_poly(p, 8, 1, 1.0f, a * 0.95f);
    if (s > 0.6f) {
        g_line(x + k * 0.5f - 0.3f * w, y - h, x - 0.2f * w, y + h, 0.8f, a * 0.28f);
        g_line(x + k * 0.5f + 0.3f * w, y - h, x + 0.2f * w, y + h, 0.8f, a * 0.28f);
    }
    g_disc(x, y + h * 0.8f, 1.5f * s, a * fl);
}
static SMALL void px_house(f32 x, f32 y, f32 w, f32 h, f32 lit, int flip)
{
    f32 e = flip ? -3.0f : 3.0f;
    tw_prect(x, y, w, h + 30.0f, 0.03f);
    g_line(x - 3.0f, y + 1.5f, x + w + 3.0f, y + 1.5f - e * 0.0f, 1.6f, 0.6f);          /* the eave */
    tw_hl(x - 1.0f, x + w + 1.0f, y - 3.0f, 1.0f, 0.35f);                    /* and the ridge of the tiles */
    tw_l1(x - 3.0f, y + 1.5f, x - 1.0f, y - 3.0f, 0.35f);
    tw_l1(x + w + 3.0f, y + 1.5f, x + w + 1.0f, y - 3.0f, 0.35f);
    tw_vl(x, y + 2.0f, y + h + 30.0f, 1.0f, 0.3f);
    tw_vl(x + w, y + 2.0f, y + h + 30.0f, 1.0f, 0.3f);
    g_glow(x + w * 0.5f, y + h * 0.6f, w * 0.7f, 0.12f + 0.3f * lit);
    tw_prect(x + w * 0.28f, y + h * 0.35f, w * 0.44f, h * 0.5f, 0.18f + 0.6f * lit);
    tw_vl(x + w * 0.5f, y + h * 0.35f, y + h * 0.85f, 0.8f, 0.25f);
}

/* (the eight PINGXI sounds each hang their own thing in the sky over the valley: what is rung. Drawn at alpha a,
 * so two of them cross over a change; hit is 1 at a note and falls away, lev is how loud it is.) */
static f32 px_hit, px_sw, px_swv, px_mt = 2.0f, px_ta[12], px_tv[12];
SMALL static void tw_emit(f32 x, f32 y, f32 vx, f32 vy, int kind);
SMALL static void tw_parts(f32 dt, f32 t);

/* (PINGXI's eight sounds are the same valley, the same lanterns, the same street and railway: each is one
   moment of letting lanterns go. Nothing is added.) */
typedef struct PxStyle {
    f32 size, speed, wind, wish, word, fall, train, many, lit, rain, stars;
} PxStyle;
static PxStyle PXS[8] __attribute__((section(".data"))) = {   /* in .data so boot_pack LZMA-packs it */
    /*              size  speed wind  wish  word  fall  train many  lit   rain  stars */
    /* CHIME   */ {1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f},   /* one each, up and away */
    /* TEMPLE  */ {1.0f, 0.5f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f, 0.0f, 0.7f},   /* a wish: one big lantern, each note writes on it, full and it goes */
    /* BOWL    */ {0.6f, 0.8f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.9f, 0.0f, 1.0f},   /* they stop in the sky and spell 平安 */
    /* MUYU    */ {0.9f, 0.9f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.8f, 0.0f, 1.0f},   /* every knock: a train comes at you, fills the screen, and goes up into the sky as a shooting star */
    /* GONG    */ {1.1f, 1.5f, 95.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.4f},  /* a wind down the valley takes them sideways */
    /* RAIL    */ {0.85f, 1.1f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f},  /* the train comes through the street: hold them up, let go once it is by */
    /* LANTERN */ {0.7f, 0.9f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.6f, 0.0f, 0.8f},   /* the festival: a handful for every note, the street all lit */
    /* MIST    */ {0.7f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.9f, 1.0f, 0.0f},   /* rain: they wait lit under the eaves; it stops, and they all go */
};
static const uint8_t PX_WORD[PXN * 2] = {   /* 平安 made of lanterns alone: where each one stops, along the strokes */
    60,38, 80,38, 100,38, 70,53, 90,53, 56,68, 72,68, 88,68, 104,68, 80,38, 80,55, 80,72, 80,89, 80,106, 160,34, 138,54, 144,44,
    160,44, 176,44, 182,54, 156,54, 150,69, 152,82, 165,92, 178,102, 171,56, 165,73, 156,88, 144,102, 136,74, 152,74, 168,74, 184,74 };
static PxStyle px_cur;
static PxStyle px_style(const Vis *vis)
{   /* the sky drifts into the new arrangement over ~2 s, never snaps */
    const f32 *a = &PXS[vis->algo & 7].size;
    f32 *o = &px_cur.size, k = 1.0f - exp2fx(-vis->dt * 1.4f);
    int i;
    for (i = 0; i < 11; i++) o[i] = vis->fresh ? a[i] : o[i] + (a[i] - o[i]) * k;
    return px_cur;
}
extern const uint8_t TW_SHAPE[60][2];
SMALL void tw_pingxi_draw(const Vis *vis)
{
    static const f32 RL[] = {-42, 100, 18, 80, 42, 90, 64, 116, 82, 148, 96, 176, 106, 196};
    static const f32 RR[] = {134, 196, 146, 172, 160, 144, 180, 110, 202, 86, 226, 74, 282, 96};
    static const f32 RF[] = {64, 128, 86, 106, 104, 114, 124, 96, 146, 110, 162, 100, 180, 124};
    f32 dt = vis->dt, t = vis->t, bloom = vis->k[0], ring = vis->k[1], twist = vis->k[2], warp = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), life = 3.0f + 9.0f * ring, wind = (twist - 0.12f) * 34.0f + 0.0f, glowall = 0.0f, tr;
    int i, held = 0, rainy, train, placed = 0;
    PxStyle st = px_style(vis);

    wind += st.wind;
    px_word = st.word > 0.5f; pxl[PXN].live = 0;
    if (vis->fresh) {
        for (i = 0; i < PXN; i++) pxl[i].live = 0;
        for (i = 0; i < NVOICE; i++) px_ser[i] = vis->v[i].serial;
        px_idle = 0.5f; px_star = 0.0f; px_fest = 0.0f; px_strokes = 0; px_wa = 1.0f;
    }
    for (i = 0; i < NVOICE; i++) {
        if (vis->v[i].on) held++;
        if (vis->v[i].serial != px_ser[i]) {
            px_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                f32 sx = 26.0f + 188.0f * tw_pf(vis->v[i].pitch);
                int at, k, nk = 1 + (int)(st.many * 3.99f);
                px_idle = 3.0f;
                px_hit = 1.0f;
                if (st.wish > 0.5f) {             /* TEMPLE: a stroke of the wish; the eighth and it goes */
                    if (px_strokes < 8 && ++px_strokes == 8) px_wfull = 1.4f;   /* the eighth closes Taiwan; it hangs there a moment, then goes */
                    continue;
                }
                if (st.fall > 0.5f) { int k = (int)(tw_pf(vis->v[i].pitch) * 11.99f); px_tv[k] += (rng_f(vis->rng) > 0.5f ? 1.0f : -1.0f) * (1.6f + 1.4f * tw_vel(&vis->v[i])); continue; }   /* MUYU: a knock swings that wish tube */
                if (st.word > 0.5f && (px_wfull > 0.0f || px_wrel > 0.0f)) continue;   /* BOWL: 平安 is finished: it shines, nothing new until it goes */
                if (st.word > 0.5f) nk = 2;
                if (st.rain > 0.5f) sx = (f32)(30 + (px_i % 6) * 36 + (px_i % 6 > 2 ? 18 : 0));   /* MIST: under an eave */
                at = px_spawn(sx, st.rain > 0.5f ? 196.0f : 204.0f, (0.75f + 0.5f * tw_vel(&vis->v[i])) * st.size, life, rng_f(vis->rng));
                pxl[at].own = (int8_t)i; pxl[at].ser = vis->v[i].serial; pxl[at].key = tw_pf(vis->v[i].pitch);
                for (k = 1; k < nk; k++) {       /* the festival: others go up beside it */
                    int o = px_spawn(sx + (rng_f(vis->rng) - 0.5f) * 70.0f, 206.0f + 10.0f * rng_f(vis->rng), (0.45f + 0.3f * rng_f(vis->rng)) * st.size, life, rng_f(vis->rng));
                    pxl[o].key = tw_pf(vis->v[i].pitch);
                }
                px_swv += (rng_f(vis->rng) < 0.5f ? -1.0f : 1.0f) * (40.0f + 50.0f * tw_vel(&vis->v[i]));
            }
        }
    }
    px_fest -= dt;
    if (st.wish > 0.5f && px_strokes >= 8 && (px_wfull -= dt) <= 0.0f) { int at = px_spawn(120.0f, 120.0f, 4.2f, life + 4.0f, 0.3f); pxl[at].vy = -2.0f; px_strokes = 0; px_wa = 0.0f; px_wn++; }
    if (held >= 5 && px_fest <= 0.0f && st.wish < 0.5f) {          /* a whole handful of keys: it is the lantern festival */
        px_fest = 8.0f;
        for (i = 0; i < 9; i++) px_spawn(14.0f + 212.0f * rng_f(vis->rng), 170.0f + 40.0f * rng_f(vis->rng), 0.4f + 0.4f * rng_f(vis->rng), life + 3.0f, rng_f(vis->rng));
    }
    px_idle -= dt;
    if (st.word > 0.5f && (px_wfull > 0.0f || px_wrel > 0.0f)) px_idle = 1.0f;
    if (px_idle <= 0.0f) {                       /* nobody plays: somebody up the valley lets one go, or a star falls */
        px_idle = st.word > 0.5f ? 0.8f + rng_f(vis->rng) : (2.2f + 3.0f * rng_f(vis->rng)) * (1.3f - 0.9f * ring);   /* K2: more of them up the valley the further it turns; BOWL: the village keeps sending them, so 平安 fills in on its own */
        if (rng_f(vis->rng) < 0.65f && st.wish < 0.5f && st.rain < 0.5f && st.fall < 0.5f) { int o = px_spawn(70.0f + 100.0f * rng_f(vis->rng), 128.0f + 30.0f * rng_f(vis->rng), (0.3f + 0.15f * rng_f(vis->rng)) * st.size, 7.0f, rng_f(vis->rng)); pxl[o].key = rng_f(vis->rng); }
        else { px_star = 1.0f; px_sx = 40.0f + 150.0f * rng_f(vis->rng); px_sy = 22.0f + 30.0f * rng_f(vis->rng); }
    }

    /* the night, the valley */
    tw_stars(30, 11U, 120.0f, t, 0.5f * st.stars);
    if (px_star > 0.0f) {
        f32 u = 1.0f - px_star;
        tw_l1(px_sx + u * 46.0f, px_sy + u * 20.0f, px_sx + u * 46.0f - 16.0f, px_sy + u * 20.0f - 7.0f, 0.8f * px_star);
        px_star -= dt * 1.8f;
    }
    g_poly(RF, 7, 0, 1.0f, 0.2f);
    tw_land(RL, 7, 240.0f, 0.025f);
    tw_land(RR, 7, 240.0f, 0.025f);
    g_poly(RL, 7, 0, 1.2f, 0.42f);
    g_poly(RR, 7, 0, 1.2f, 0.42f);
    g_glow(120.0f, 214.0f, 70.0f + 70.0f * bloom, 0.04f + 0.14f * bloom + 0.22f * lev);   /* K1: the village below glows brighter and wider */
    if (st.rain > 0.02f) {                       /* MIST: right under the old street's eaves, water running off the tiles */
        f32 r = st.rain;
        tw_prect(-(f32)G_BASE_X, 0.0f, 240.0f + 2.0f * (f32)G_BASE_X, 40.0f * r, 0.0f);   /* (black: the eave is drawn by its lines, not a coloured band) */
        for (i = 0; i < 17; i++) { f32 x = -14.0f + (f32)i * 16.0f; g_arc(x + 8.0f, 40.0f * r, 8.0f, 0.0f, 0.5f, 1.4f, 0.6f * r); tw_vl(x, 26.0f * r, 40.0f * r, 1.0f, 0.3f * r); }
        tw_hl(-(f32)G_BASE_X, 240.0f + (f32)G_BASE_X, 26.0f * r, 1.0f, 0.4f * r);
        for (i = 0; i < 16; i++) {               /* the drips off every tile end */
            f32 x = -6.0f + (f32)i * 16.0f, y = 46.0f + fractf(t * (0.8f + 0.3f * twh(5300U + (uint32_t)i)) + twh(5400U + (uint32_t)i)) * 190.0f;
            g_line(x, y, x, y + 6.0f, 1.0f, 0.45f * r * (1.0f - y / 240.0f));
        }
    }
    {   /* MIST: rain, then a moment it stops; RAIL: a train every ten seconds */
        f32 rc = fractf(t * (1.0f / 11.0f)), rq = st.rain * (1.0f - smooth01((rc - 0.72f) * 12.0f) + smooth01((rc - 0.97f) * 30.0f));
        rainy = st.rain > 0.5f && rc < 0.75f;
        for (i = 0; i < 36 && rq > 0.02f; i++) {
            f32 h = twh(5100U + (uint32_t)i), x = h * 260.0f - 10.0f, y = fractf(t * (0.9f + 0.4f * h) + twh(5200U + (uint32_t)i)) * 260.0f - 20.0f;
            g_line(x, y, x - 2.0f, y + 9.0f, 0.8f, 0.3f * rq);
        }
        tr = fractf(t * 0.1f);
        train = st.train > 0.5f && tr > 0.3f && tr < 0.86f;
    }

    /* what this sound rings, up in the sky: the last one goes out as the new one comes */
    px_hit *= exp2fx(-dt * 5.0f);
    spring_z(&px_sw, &px_swv, 0.0f, 9.0f, 0.18f, dt);

    /* the lanterns: far ones first */
    for (i = 0; i < PXN; i++) {
        PxL *l = &pxl[i];
        f32 hf, s, a, fl, sway, up;
        if (i == 0) placed = 0;
        int hold;
        if (!l->live) continue;
        hold = l->own >= 0 && vis->v[l->own].on && vis->v[l->own].serial == l->ser;
        if (!hold) l->own = -1;
        l->age += hold ? dt * 0.25f : dt;
        hf = sat((204.0f - l->y) / 200.0f);
        up = (hold ? 9.0f : 13.0f + 16.0f * smooth01(l->age * 0.6f)) * (0.55f + 0.45f * l->sz) * st.speed;
        {   /* each lantern has its own weight: it wants a velocity and eases into it, so nothing jerks */
            f32 wx = wind * hf * (0.5f + 0.5f * l->sz), wy = -up, pull = 0.0f, stay;
            if (st.word > 0.01f) {   /* BOWL: each stops at its place in 平安 */
                f32 tx = 120.0f + ((f32)PX_WORD[i * 2] - 120.0f) * 1.7f, ty = 86.0f + ((f32)PX_WORD[i * 2 + 1] - 66.0f) * 1.7f + 1.0f * sin_turns(t * 0.3f + l->ph);
                f32 g = px_wrel > 0.0f ? 0.0f : st.word * smooth01(l->age * 1.5f);
                if (g > 0.5f && absf(ty - l->y) < 4.0f) placed++;
                wx = lerpf(wx, (tx - l->x) * 2.2f, g);
                wy = lerpf(wy, (ty - l->y) * 2.2f, g);
                pull += g;
            }
            if ((rainy || train) && l->age < 0.5f) {   /* waiting: under the eaves out of the rain, or held up while the train goes by */
                wx = 0.0f; wy = ((rainy ? 66.0f + 10.0f * (f32)(i & 1) : 186.0f) - l->y) * 2.0f; l->age = minf(l->age, 0.3f);
                if (train) wx = (l->x < 120.0f ? 70.0f - l->x : 170.0f - l->x) * 1.5f;
            }
            stay = 1.0f - exp2fx(-dt * (1.6f + 0.5f * l->sz));
            l->vx += (wx - l->vx) * stay;
            l->vy += (wy - l->vy) * stay;
            l->x += l->vx * dt;
            l->y += l->vy * dt;
            l->age -= dt * (st.word > 0.5f ? 1.0f : 0.75f) * minf(1.0f, pull);   /* lanterns held in a figure burn a little longer; in 平安 they stay till another takes the place */
        }
        if (l->y < -24.0f || l->age > l->life || l->x < -20.0f || l->x > 260.0f) { l->live = 0; continue; }
        sway = sin_turns(t * 0.21f + l->ph) * (2.0f + 7.0f * hf) * (1.0f - 0.85f * st.word);   /* BOWL: still, so the strokes read */
        s = l->sz * lerpf(1.0f, 0.5f, hf) * (0.7f + 0.75f * bloom);
        s = lerpf(s, 0.5f + 0.25f * bloom, st.word);   /* BOWL: every lantern in 平安 the same size, whoever sent it */
        a = sat((l->life - l->age) * 0.6f) * sat(l->age * 4.0f + 0.3f) * lerpf(1.0f, 0.6f, hf);
        fl = 0.8f + 0.2f * sin_turns(t * 2.3f + l->ph * 7.0f) - warp * 0.7f * twh((uint32_t)(t * 13.0f) * 31U + (uint32_t)i * 977U);
        fl = maxf(0.08f, fl + (hold ? 0.25f : 0.0f));
        if (l->sz < 3.0f) a *= 1.0f - st.wish;   /* TEMPLE: only the wish lantern, no little ones */
        px_lantern(l->x + sway + warp * 1.5f * rng_s(vis->rng), l->y, s, a, fl, cos_turns(t * 0.21f + l->ph) * 0.12f + l->vx * 0.006f);
        glowall += a * fl * l->sz;
    }
    if (st.word > 0.5f) {                        /* BOWL: all 33 in place: it shines three seconds, then they all go up together and it starts again */
        if (px_wfull <= 0.0f && px_wrel <= 0.0f && placed >= PXN) px_wfull = 3.0f;
        if (px_wfull > 0.0f) { px_hit = maxf(px_hit, 0.6f); if ((px_wfull -= dt) <= 0.0f) px_wrel = 3.0f; }
        if (px_wrel > 0.0f && (px_wrel -= dt) <= 0.0f) { for (i = 0; i < PXN; i++) pxl[i].live = 0; px_i = 0; }
    }

    if (st.word > 0.02f)   /* BOWL: once two lanterns of one stroke are both in place, light runs between them: the strokes are drawn by the lanterns */
        for (i = 0; i < PXN - 1; i++) {
            PxL *l = &pxl[i], *m = &pxl[i + 1];
            if ((i + 1 < 32 && ((0x2210c238U >> (i + 1)) & 1U)) || !l->live || !m->live || l->age < 0.6f || m->age < 0.6f) continue;   /* (a set bit: a new stroke starts there) */
            g_line(l->x, l->y, m->x, m->y, 1.2f, 0.35f * st.word);
        }
    if (st.wish > 0.02f) {   /* TEMPLE: the wish lantern waiting in the middle, the strokes written on it so far */
        /* big, held by the temple wall; a brush writes one stroke of the wish in ink for every note, down the right column then the left */
        f32 a = st.wish * sat(px_wa * 3.0f), y = 120.0f + 2.0f * sin_turns(t * 0.2f) + 110.0f * (1.0f - smooth01(px_wa)), bx = 120.0f, by = y;   /* the next blank lantern is carried up from below */
        int k;
        px_wa = minf(1.0f, px_wa + dt * 0.7f);
        px_lantern(120.0f, y, 4.2f, a, 0.55f + 0.3f * px_hit, 0.0f);
        {   /* the brush draws Taiwan on it, a stretch of the coast for every note, in the lantern's own light */
            f32 P = ((f32)px_strokes - sat(px_hit * 1.2f)) * (60.0f / 8.0f), sc = 0.23f;
            if (px_strokes == 0) P = 0.0f;
            for (k = 0; k < 60 && (f32)k < P; k++) {
                int k2 = (k + 1) % 60; f32 u = minf(1.0f, P - (f32)k);
                f32 x0 = 120.0f + ((f32)TW_SHAPE[k][0] - 114.0f) * sc, y0 = y - 4.0f + ((f32)TW_SHAPE[k][1] - 126.0f) * sc;
                f32 x1 = 120.0f + ((f32)TW_SHAPE[k2][0] - 114.0f) * sc, y1 = y - 4.0f + ((f32)TW_SHAPE[k2][1] - 126.0f) * sc;
                bx = lerpf(x0, x1, u); by = lerpf(y0, y1, u);
                g_line(x0, y0, bx, by, 1.6f, 0.95f * a);
            }
            if (px_strokes == 0) { bx = 120.0f + ((f32)TW_SHAPE[0][0] - 114.0f) * sc; by = y - 4.0f + ((f32)TW_SHAPE[0][1] - 126.0f) * sc; }
        }
        if (px_hit > 0.05f) { f32 q = a * sat(px_hit * 3.0f); g_line(bx, by, bx + 3.0f, by - 6.0f, 3.4f, q); g_line(bx + 3.0f, by - 6.0f, bx + 16.0f, by - 34.0f, 2.2f, q); g_disc(bx + 16.0f, by - 34.0f, 1.6f, q); }   /* the brush, lifting off after the stroke */
    }
    px_mt += dt * 0.55f;
    if (st.fall > 0.02f) {   /* MUYU: 菁桐 wish tubes on a beam; a knock swings one and it knocks its neighbours */
        for (i = 0; i < 12; i++) {
            f32 f = -18.0f * px_ta[i] - 2.2f * px_tv[i];
            if (i > 0 && px_ta[i] - px_ta[i - 1] < -0.25f) f += 9.0f * (px_ta[i - 1] - px_ta[i] - 0.25f) * -1.0f + 0.0f;
            if (i < 11 && px_ta[i + 1] - px_ta[i] < -0.25f) f -= 9.0f * (px_ta[i] - px_ta[i + 1] - 0.25f);
            px_tv[i] += f * dt; px_ta[i] += px_tv[i] * dt;
            if (rng_f(vis->rng) < dt * 0.05f) px_tv[i] += 0.3f * rng_s(vis->rng);   /* the wind */
        }
        g_dim(st.fall);
        tw_hl(0.0f, 240.0f, 22.0f, 2.4f, 0.7f);
        for (i = 0; i < 12; i++) {
            f32 hx = 12.0f + (f32)i * 19.6f, ln = 34.0f + 18.0f * (f32)((i * 5) % 3), an = px_ta[i] + 0.03f * sin_turns(t * 0.2f + (f32)i * 0.3f);
            f32 sn = sin_turns(an * 0.159f), cs = cos_turns(an * 0.159f), tx = hx + sn * ln, ty = 22.0f + cs * ln, L = 46.0f, W = 6.5f, q[8];
            f32 kx = absf(px_tv[i]), lit = sat(0.35f + 0.3f * kx);
            g_line(hx, 22.0f, tx, ty, 1.0f, 0.5f);
            q[0] = tx - cs * W; q[1] = ty + sn * W; q[2] = tx + cs * W; q[3] = ty - sn * W;
            q[4] = q[2] + sn * L; q[5] = q[3] + cs * L; q[6] = q[0] + sn * L; q[7] = q[1] + cs * L;
            g_paint_in(1.0f); g_fill(q, 4, 0.05f); g_paint_out();
            g_poly(q, 4, 1, 1.4f, lit);
            g_line(tx + sn * L * 0.33f - cs * W, ty + cs * L * 0.33f + sn * W, tx + sn * L * 0.33f + cs * W, ty + cs * L * 0.33f - sn * W, 1.0f, 0.5f * lit);   /* the bamboo node */
            g_line(tx + sn * L, ty + cs * L, tx + sn * (L + 10.0f) + 3.0f * sin_turns(t * 0.7f + (f32)i * 0.4f), ty + cs * (L + 10.0f), 2.2f, 0.4f + 0.4f * sat(kx));   /* the wish tag */
            if (kx > 0.6f) g_glow(tx + sn * L * 0.5f, ty + cs * L * 0.5f, 6.0f + 6.0f * sat(kx - 0.6f), 0.4f * sat(kx - 0.6f));
        }
        g_dim(1.0f);
    }
    if (st.train > 0.02f && tr > 0.45f && tr < 0.86f) {   /* RAIL: the train coming down the line, through the street */
        /* MUYU: the same train comes at you, fills the screen, then noses up and goes off into the sky as a shooting star */
        int up = !(st.train > 0.02f && tr > 0.45f && tr < 0.86f);
        f32 u = up ? minf(1.0f, px_mt * 1.9f) : (tr - 0.45f) / 0.41f, lf = up ? sat(px_mt * 2.2f - 1.1f) : 0.0f, u2 = u * u, cx = 120.0f + 90.0f * lf * lf;
        f32 y = 200.0f + 46.0f * u2 - 214.0f * lf * (2.0f - lf), sh = (0.06f + 0.94f * (1.0f - lf) * (1.0f - lf)) * (up ? 1.0f + 0.9f * u2 : 1.0f), w = (8.0f + 100.0f * u2) * sh, h = (6.0f + 76.0f * u2) * sh;
        f32 a = (up ? st.fall : st.train * (1.0f - smooth01((u - 0.85f) * 6.6f))), q[8];
        q[0] = cx - w * 0.5f; q[1] = y - h; q[2] = cx + w * 0.5f; q[3] = y - h; q[4] = cx + w * 0.5f; q[5] = y; q[6] = cx - w * 0.5f; q[7] = y;
        g_paint_in(a); g_fill(q, 4, 0.04f); g_paint_out();
        g_poly(q, 4, 1, 1.4f, a);
        tw_hl(q[0] + w * 0.15f, q[2] - w * 0.15f, y - h * 0.7f, 1.0f + 2.0f * u2 * sh, 0.6f * a);
        g_glow(cx - w * 0.3f, y - h * 0.25f, 4.0f + 16.0f * u2 * sh, a); g_glow(cx + w * 0.3f, y - h * 0.25f, 4.0f + 16.0f * u2 * sh, a);
        if (lf > 0.0f) {   /* its tail of sparks, and at the top it is a star going over */
            tw_emit(cx + rng_s(vis->rng) * w * 0.4f, y, -20.0f * lf, 40.0f + 30.0f * rng_f(vis->rng), 3);
            if (px_mt + dt * 0.55f >= 1.0f) { px_star = 1.0f; px_sx = cx; px_sy = y; }
        }
    }
    tw_parts(dt, t);

    /* the old street at the bottom, the railway through the middle of it */
    {
        f32 lit = sat((0.25f + glowall * 0.12f + 0.4f * lev) * st.lit);
        for (i = 3 + (G_BASE_X > 0 ? 2 : 0); i >= 0; i--) {   /* (the MPC's wider screen: the street goes on out to both edges) */
            f32 fi = (f32)i, w = 20.0f + fi * 5.0f, y = 200.0f + fi * 7.0f, fk = 0.75f + 0.25f * sin_turns(t * 0.31f + fi * 0.37f);
            px_house(94.0f - fi * 27.0f - w, y, w, 12.0f + fi * 3.0f, lit * fk, 0);
            px_house(146.0f + fi * 27.0f, y, w, 12.0f + fi * 3.0f, lit * (1.5f - fk), 1);
        }
        g_line(104.0f, 240.0f, 116.5f, 200.0f, 1.2f, 0.5f);
        g_line(136.0f, 240.0f, 123.5f, 200.0f, 1.2f, 0.5f);
        for (i = 0; i < 6; i++) {
            f32 u = ((f32)i + 0.5f) / 6.0f, y = 200.0f + 40.0f * u * u, hw = 4.5f + (y - 200.0f) * 0.34f;
            tw_hl(120.0f - hw, 120.0f + hw, y, 1.0f, 0.22f);
        }
    }
}

/* =========================================================================================================
 * 綠島 GREEN ISLAND (on INK, the lead). The lighthouse: its beam is the tune.
 *   K1 SLIDE  the beam takes its time arriving   K2 SHAKE  the beam trembles
 *   K3 PRESS  a wider, harder beam               K4 DRY    the lamp sputters: the beam flickers
 * ========================================================================================================= */
#define GFN 6
typedef struct { f32 x, y, t, dir, pow; } GFish;
static GFish gfish[GFN];
static uint32_t gi_ser[NVOICE];
static int gi_fi;
static f32 gi_ang, gi_angv, gi_quiet, gi_on, gi_idle, gi_dx, gi_dir, gi_alert, gi_alertv, gi_walk;
static int gi_deer;
static const f32 GI_R[] = {30, 152, 48, 145, 66, 142, 92, 140, 120, 130, 148, 114, 174, 105, 198, 112, 220, 101, 242, 108, 300, 116, 332, 136, 356, 152};   /* (the east side is off screen until CONCH draws the whole island) */

/* GREEN ISLAND's eight sounds re-make the same night: the moon, the beam and how it moves, the sea, the fog, the deer, the fish */
enum { GI_FULL, GI_MOONA, GI_STARS, GI_BEAMA, GI_BEAMW, GI_SPIN, GI_FLASH, GI_SEA, GI_FOG, GI_DEER, GI_FISHJ, GI_MREF, GI_FAUTO, GI_HERD, GI_DAWN, GI_LHS, GI_LX, GI_LB, GI_TWIN, GI_SCHOOL, GI_BIGD, GI_ISL, GI_BRIDGE, GI_MIR, GI_NS };
static int16_t GIS[8][GI_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*            full  moona stars beama beamw spin  flash sea   fog   deer  fishj mref  fauto herd  dawn */
    /* WHISTLE: a thin moon, the lighthouse turning, a fish now and then */
    /* WHISTLE */ {0, 100, 100, 100, 0, 0, 0, 100, 0, 0, 100, 0, 0, 0, 0,  100, 6000, 14300, 0,0,0, 100, 0,0},
    /* XIAO: right at the foot of the lighthouse, the tower filling the sky */
    /* XIAO    */ {100, 100, 150, 80, 30, 0, 0, 60, 0, 0, 80, 40, 0, 0, 0,  340, 5000, 26200, 0,0,0, 100, 0,0},
    /* DIZI: flying-fish season, a whole school skipping across the sea */
    /* DIZI    */ {30, 100, 100, 70, 0, 0, 0, 100, 0, 0, 170, 0, 40, 0, 0,  100, 6000, 14300, 0,100,0, 100, 0,0},
    /* ERHU: a sika deer steps up close, the moon caught in its antlers */
    /* ERHU    */ {100, 90, 120, 50, 0, 0, 0, 80, 0, 0, 100, 0, 0, 0, 0,  100, 6000, 14300, 0,0,100, 100, 0,0},
    /* SUONA: the lighthouse on the summit, two beams going right round */
    /* SUONA   */ {0, 100, 80, 120, 20, 0, 0, 130, 0, 0, 100, 0, 0, 0, 0,  130, 12000, 13100, 100,0,0, 100, 0,0},
    /* CONCH: the whole island, tiny, alone in the sea under the stars */
    /* CONCH   */ {100, 100, 200, 80, -20, 0, 0, 50, 0, 0, 50, 70, 0, 0, 0,  100, 6000, 14300, 0,0,0, 36, 0,0},
    /* FOGHORN: the beam holds still and the deer walk up it into the sky */
    /* FOGHORN */ {0, 100, 120, 120, 20, 0, 0, 90, 0, 0, 80, 0, 0, 0, 0,  100, 6000, 14300, 0,0,0, 100, 100,0},
    /* RADIO: one big flying fish goes over, and the lamp follows it, talking in long and short */
    /* RADIO   */ {0, 100, 100, 110, 0, 0, 100, 30, 0, 0, 100, 0, 0, 0, 0,  100, 6000, 14300, 0,0,0, 100, 0,100},
};
static f32 gi_ft, gi_spot;
static f32 gi_st[GI_NS];
SMALL static void gi_school(int i, f32 t, f32 *x, f32 *y)
{
    f32 h = twh(950U + (uint32_t)i), u = fractf(t * (0.035f + 0.01f * h) + h);
    *x = -30.0f + 300.0f * u;
    *y = 176.0f + 44.0f * twh(960U + (uint32_t)i) - (22.0f + 18.0f * h) * absf(sin_turns(u * 2.5f + h));
}
SMALL static void gi_bigfish(f32 t, f32 *x, f32 *y)
{
    f32 u = fractf(t * 0.06f);
    *x = 262.0f - 290.0f * u;
    *y = 158.0f - 112.0f * absf(sin_turns(u * 1.5f));
}
SMALL static f32 gi_atan2t(f32 y, f32 x)   /* atan2 in turns, good enough to aim a lamp */
{
    f32 ax = absf(x), ay = absf(y), z, r;
    if (ax < 1e-6f && ay < 1e-6f) return 0.0f;
    z = ax > ay ? ay / ax : ax / ay;
    r = z * (0.15476f - 0.03055f * z * z);          /* atan(z) / (2 pi) */
    if (ay > ax) r = 0.25f - r;
    if (x < 0.0f) r = 0.5f - r;
    return y < 0.0f ? -r : r;
}
SMALL static void gi_fishf(f32 x, f32 y, f32 vx, f32 vy, f32 s, f32 a)
{
    vx *= s; vy *= s;
    g_line(x - vx * 6.0f, y - vy * 6.0f, x + vx * 6.0f, y + vy * 6.0f, 4.2f * s, 0.95f * a);
    g_line(x + vx * 6.0f, y + vy * 6.0f, x + vx * 9.0f, y + vy * 9.0f, 2.0f * s, 0.95f * a);
    g_line(x + vx * 1.5f, y + vy * 1.5f, x - vx * 8.0f - vy * 11.0f, y - vy * 8.0f + vx * 11.0f - 2.0f * s, 1.2f, 0.75f * a);
    g_line(x + vx * 1.5f, y + vy * 1.5f, x - vx * 8.0f + vy * 11.0f, y - vy * 8.0f - vx * 11.0f - 2.0f * s, 1.2f, 0.75f * a);
    g_line(x - vx * 5.0f, y - vy * 5.0f, x - vx * 10.5f - vy * 3.5f, y - vy * 10.5f + vx * 3.5f, 1.2f, 0.85f * a);
    g_line(x - vx * 5.0f, y - vy * 5.0f, x - vx * 10.5f + vy * 3.5f, y - vy * 10.5f - vx * 3.5f, 1.2f, 0.85f * a);
}
SMALL static void gi_deerf(f32 x, f32 y, f32 s, f32 dir, f32 graze, f32 al, f32 st, f32 a)
{
    f32 hx, hy, lw = s > 2.0f ? 0.7f : 1.0f;
    if (a < 0.01f) return;
    st *= s;
    tw_hl(x - 5.0f * s, x + 5.0f * s, y - 9.0f * s, 3.6f * s, a);
    g_line(x - 4.5f * s, y - 8.0f * s, x - 4.5f * s + st, y, 1.0f * s * lw, a * 0.95f);
    g_line(x - 2.5f * s, y - 8.0f * s, x - 2.5f * s - st, y, 1.0f * s * lw, a * 0.95f);
    g_line(x + 2.5f * s, y - 8.0f * s, x + 2.5f * s + st, y, 1.0f * s * lw, a * 0.95f);
    g_line(x + 4.5f * s, y - 8.0f * s, x + 4.5f * s - st, y, 1.0f * s * lw, a * 0.95f);
    g_disc(x - dir * 6.0f * s, y - 10.5f * s, 1.2f * s, a);
    hx = x + dir * lerpf(8.5f, 10.5f, graze) * s; hy = y - lerpf(17.0f + 2.0f * al, 2.5f, graze) * s;
    g_line(x + dir * 5.0f * s, y - 10.0f * s, hx, hy, 1.8f * s, a);
    g_line(hx, hy, hx + dir * 3.2f * s, hy + 1.0f * s, 2.0f * s, a);
    if (s > 2.0f) {   /* close up: spots on the coat, an eye, an ear */
        int i;
        g_mode(G_PAINT); for (i = 0; i < 7; i++) g_disc(x + (-3.6f + (f32)i * 1.2f) * s, y - (9.0f + 0.7f * (f32)((i * 5) % 3 - 1)) * s, 0.32f * s, 0.15f); g_disc(hx + dir * 1.2f * s, hy - 0.3f * s, 0.35f * s, 0.1f); g_mode(G_MAX);
        g_line(hx - dir * 0.6f * s, hy - 0.2f * s, hx - dir * 3.0f * s, hy + 0.6f * s, 0.7f * s, a);
    }
    if (graze < 0.5f) {
        g_line(hx - dir * 0.5f * s, hy - 1.0f * s, hx - dir * 2.5f * s, hy - 6.0f * s, 0.9f * s * lw, a * 0.95f);
        g_line(hx - dir * 1.6f * s, hy - 3.6f * s, hx + dir * 0.6f * s, hy - 6.2f * s, 0.9f * s * lw, a * 0.95f);
        if (s > 2.0f) { g_line(hx - dir * 2.0f * s, hy - 4.8f * s, hx - dir * 3.6f * s, hy - 5.6f * s, 0.6f * s, a); g_line(hx - dir * 2.5f * s, hy - 6.0f * s, hx - dir * 2.2f * s, hy - 8.0f * s, 0.6f * s, a); g_line(hx + dir * 0.6f * s, hy - 6.2f * s, hx + dir * 1.4f * s, hy - 7.6f * s, 0.6f * s, a); }
    }
}
SMALL void tw_greenisland_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, slide = vis->k[0], shake = vis->k[1], press = vis->k[2], dry = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), tgt, a, dx, dy, lx = 60.0f, ly = 96.0f, A;
    int i, any = 0, k;
    f32 GR[26], S, LS, LB;

    if (vis->fresh) {
        for (i = 0; i < GFN; i++) gfish[i].t = 9.0f;
        for (i = 0; i < NVOICE; i++) gi_ser[i] = vis->v[i].serial;
        gi_ang = -0.2f; gi_angv = 0.0f; gi_quiet = 9.0f; gi_on = 0.0f; gi_idle = 0.8f; gi_deer = 0; gi_alert = gi_alertv = 0.0f;
    }
    for (i = 0; i < NVOICE; i++) {
        if (vis->v[i].on) any = 1;
        if (vis->v[i].serial != gi_ser[i]) {
            gi_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                GFish *f = &gfish[gi_fi];
                gi_fi = (gi_fi + 1) % GFN;
                f->x = 92.0f + 130.0f * tw_pf(vis->v[i].pitch); f->y = 186.0f + 34.0f * rng_f(vis->rng);
                f->t = 0.0f; f->dir = (gi_fi & 1) ? 1.0f : -1.0f; f->pow = 0.5f + 0.5f * tw_vel(&vis->v[i]);
                gi_quiet = 0.0f; gi_idle = 3.0f; gi_alertv += 7.0f;
            }
        }
    }
    tw_style(gi_st, GIS[vis->algo & 7], GI_NS, vis);
    S = gi_st[GI_ISL];                             /* CONCH: the island seen from far off, small in the middle of the sea */
    for (i = 0; i < 13; i++) { GR[i * 2] = 140.0f + (GI_R[i * 2] - 140.0f) * S; GR[i * 2 + 1] = 152.0f - (152.0f - GI_R[i * 2 + 1]) * S; }
    LS = gi_st[GI_LHS] * S; lx = 140.0f + (gi_st[GI_LX] - 140.0f) * S; LB = 152.0f - (152.0f - gi_st[GI_LB]) * S; ly = LB - 47.0f * LS;
    gi_ft += dt * gi_st[GI_FAUTO] * 1.6f;
    if (gi_ft >= 1.0f) {   /* DIZI: the season, they jump on their own */
        GFish *f = &gfish[gi_fi];
        gi_ft -= 1.0f; gi_fi = (gi_fi + 1) % GFN;
        f->x = 20.0f + 200.0f * rng_f(vis->rng); f->y = 176.0f + 50.0f * rng_f(vis->rng); f->t = 0.0f; f->dir = rng_f(vis->rng) < 0.5f ? 1.0f : -1.0f; f->pow = 0.3f + 0.5f * rng_f(vis->rng);
    }
    if (0.0f > 0.5f && !gi_deer) { gi_deer = 1; gi_dx = 246.0f; gi_dir = -1.0f; gi_alert = 0.0f; }   /* ERHU: the deer stays out */
    gi_quiet += dt;
    tw_ease(&gi_on, any ? 1.0f : 0.0f, any ? 14.0f : 2.2f, dt);
    /* where the beam points: up the sky with the pitch; left alone it goes back to its slow round */
    tgt = gi_quiet > 3.0f ? -0.25f + 0.21f * sin_turns(t * 0.045f) : -0.035f - 0.43f * tw_pf(vis->last_pitch);
    tgt = lerpf(tgt, -0.24f + 0.2f * sin_turns(t * 0.3f), 0.0f);   /* SUONA: the lighthouse on the summit, two beams going right round */
    spring(&gi_ang, &gi_angv, tgt, lerpf(17.0f, 1.9f, slide), dt);
    a = gi_ang + shake * 0.02f * gi_on * sin_turns(t * 5.6f);
    a = lerpf(a, t * 0.06f, gi_st[GI_TWIN]);            /* SUONA: round and round */
    a = lerpf(a, -0.075f, gi_st[GI_BRIDGE]);           /* FOGHORN: held still, a road for the deer */
    if (gi_st[GI_MIR] > 0.02f) { f32 fx, fy, aa; gi_bigfish(t, &fx, &fy); aa = gi_atan2t(minf(fy, 150.0f) - ly, fx - lx); while (aa - a > 0.5f) aa -= 1.0f; while (a - aa > 0.5f) aa += 1.0f; tw_ease(&gi_spot, aa, 3.0f, dt); a = lerpf(a, gi_spot, gi_st[GI_MIR]); }   /* RADIO: following the fish */
    dx = cos_turns(a); dy = sin_turns(a);
    A = (0.16f + gi_on * (0.4f + 0.3f * press) + 0.1f * lev) * gi_st[GI_BEAMA];
    if (gi_st[GI_FLASH] > 0.02f)                   /* RADIO: the lamp talks in long and short */
        A *= 1.0f - gi_st[GI_FLASH] * 0.85f * (twh((uint32_t)(t * 3.5f) * 37U + 5U) < 0.42f ? 1.0f : 0.0f);

    tw_stars(34, 501U, 138.0f, t, minf(1.0f, 0.5f * gi_st[GI_STARS]));
    if (0.0f > 0.02f) {   /* CONCH: the sun out of the sea */
        f32 dw = 0.0f;
        g_glow(150.0f, 74.0f, 64.0f, 0.3f * dw);
        g_paint_in(dw); g_disc(150.0f, 74.0f, 14.0f, 0.7f); g_paint_out();
        for (i = 0; i < 8; i++) { f32 fi = (f32)i, w = 6.0f + 2.6f * fi; tw_hl(150.0f - w + 2.0f * sin_turns(t * 0.3f + fi * 0.3f), 196.0f + w, 156.0f + fi * 5.0f, 1.3f, 0.45f * dw * (1.0f - fi / 9.0f)); }
    }
    {   /* the moon: a thin one or a full one; ERHU puts it between the antlers */
        f32 mx = 200.0f - 42.0f * gi_st[GI_BIGD], my = 40.0f + 42.0f * gi_st[GI_BIGD], mr = 9.0f + 3.0f * gi_st[GI_BIGD];
        g_disc(mx, my, mr, 0.75f * gi_st[GI_MOONA]);
        tw_pdisc(mx + 4.5f + 16.0f * gi_st[GI_FULL], my - 2.5f - 6.0f * gi_st[GI_FULL], mr * 0.96f * (1.0f - 0.4f * gi_st[GI_FULL]), 0.0f);
    }

    /* the island, before the beam: the beam shines over the hill, not behind it */
    tw_land(GR, 13, 152.0f, 0.05f);
    g_poly(GR, 13, 0, 1.3f, 0.55f);
    /* the beam, in lengths that meet end to end */
    g_mode(G_ADD);                               /* the beam adds light over the hill and the sea */
    for (k = 0; k < 2; k++) {
    f32 bdx = k ? -dx : dx, bdy = k ? -dy : dy, BA = k ? A * gi_st[GI_TWIN] : A;
    BA *= sat(1.0f - (bdy - 0.08f) * 5.0f);      /* a beam turned down into the hill and the sea is not seen (it read as a broken dark band) */
    BA *= 1.0f - dry * 0.7f * twh((uint32_t)(t * 9.0f) * 101U);   /* DRY: the lamp sputters, the whole beam flickers (dropping lengths of it read as black cuts) */
    if (BA < 0.005f) continue;
    for (i = 0; i < 10; i++) {
        f32 f0 = (f32)i * 0.1f, f1 = f0 + 0.1f, L = 270.0f, w = maxf(8.0f, 26.0f + 60.0f * sat(press + gi_st[GI_BEAMW])) * (0.6f + 0.4f * LS);
        f32 oy = ly;
        g_beam(lx + bdx * L * f0, oy + bdy * L * f0, lx + bdx * L * f1, oy + bdy * L * f1,   /* lengths meet end to end: their end ramps add up to one, no bright line across */
                3.0f + w * f0, 3.0f + w * f1,
               BA * (1.0f - f0) * (1.0f - f0), BA * (1.0f - f1) * (1.0f - f1), 0.85f);   /* light: soft edges, fading out to nothing (it read as a dark band) */
    }
    }
    g_mode(G_MAX);
    g_glow(lx, ly, (12.0f + 8.0f * press) * (0.5f + 0.5f * LS), 0.3f + 0.6f * gi_on);

    {   /* the lighthouse: a slim white tower, a gallery, the lamp room, the keeper's house; at any size */
#define LX_(d) (lx + (d) * LS)
#define LY_(y) (LB - (143.0f - (y)) * LS)
        f32 p[8], lw = 0.6f + 0.4f * LS;
        p[0] = LX_(-3.4f); p[1] = LY_(143.0f); p[2] = LX_(3.4f); p[3] = LY_(143.0f); p[4] = LX_(2.3f); p[5] = LY_(101.0f); p[6] = LX_(-2.3f); p[7] = LY_(101.0f);
        tw_pfill(p, 4, 0.5f);
        g_poly(p, 4, 1, lw, 0.9f);
        tw_hl(LX_(-5.0f), LX_(5.0f), LY_(101.0f), 1.4f * lw, 0.9f);
        tw_prect(LX_(-2.6f), LY_(92.5f), 5.2f * LS, 8.0f * LS, 0.25f + 0.7f * (0.4f + 0.6f * gi_on));
        g_line(LX_(-3.2f), LY_(92.0f), lx, LY_(87.5f), lw, 0.85f);
        g_line(LX_(3.2f), LY_(92.0f), lx, LY_(87.5f), lw, 0.85f);
        tw_vl(lx, LY_(87.5f), LY_(84.0f), lw, 0.7f);
        tw_hl(LX_(-2.6f), LX_(2.6f), LY_(115.0f), 0.8f * lw, 0.3f);
        tw_hl(LX_(-3.0f), LX_(3.0f), LY_(129.0f), 0.8f * lw, 0.3f);
        if (LS > 1.6f) for (i = 0; i < 4; i++) tw_vl(LX_(-1.2f), LY_(104.0f + (f32)i * 4.0f), LY_(105.6f + (f32)i * 4.0f), 0.6f * lw, 0.35f);   /* close up: the windows up the tower */
        tw_prect(LX_(7.0f), LY_(136.5f), 13.0f * LS, 6.0f * LS, 0.3f);
        g_line(LX_(6.0f), LY_(136.5f), LX_(13.5f), LY_(132.5f), lw, 0.7f);
        g_line(LX_(21.0f), LY_(136.5f), LX_(13.5f), LY_(132.5f), lw, 0.7f);
        g_disc(LX_(13.5f), LY_(139.5f), 0.9f * LS, 0.9f);
#undef LX_
#undef LY_
    }
    /* the deer on the ridge: comes out when it is quiet, looks up at a note */
    gi_idle -= dt;
    if (gi_idle <= 0.0f) {
        gi_idle = 6.0f + 6.0f * rng_f(vis->rng);
        if (!gi_deer) { gi_deer = 1; gi_dx = 246.0f; gi_dir = -1.0f; gi_alert = 0.0f; }
    }
    spring_z(&gi_alert, &gi_alertv, 0.0f, 3.2f, 0.9f, dt);
    if (gi_deer) {
        f32 al = sat(gi_alert), graze = sat(0.5f + 0.9f * sin_turns(t * 0.08f)) * (1.0f - al), x, y, hx, hy, st;
        int moving = al < 0.2f && graze < 0.3f;
        if (moving) { gi_dx += gi_dir * 8.0f * dt; gi_walk += dt * 1.7f; }
        if (gi_dx < 112.0f) gi_dir = 1.0f;
        if (gi_dx > 250.0f && gi_dir > 0.0f) gi_deer = 0;
        x = 140.0f + (gi_dx - 140.0f) * S; y = tw_ridge(GR, 13, x) - 0.5f;
        st = moving ? sin_turns(gi_walk) * 2.2f : 0.0f;
        gi_deerf(x, y, S, gi_dir, graze, al, st, 0.85f * (1.0f - gi_st[GI_BIGD] - gi_st[GI_BRIDGE]));
    }

    if (0.0f > 0.02f) {   /* ERHU: the herd, spread along the ridge, heads down or up */
        static const f32 HX[] = {128.0f, 146.0f, 164.0f, 186.0f, 204.0f};
        for (i = 0; i < 5; i++) {
            f32 x = HX[i], y = tw_ridge(GR, 13, x) - 0.5f, d = (i & 1) ? 1.0f : -1.0f, gz = sat(0.5f + 0.9f * sin_turns(t * 0.07f + (f32)i * 0.29f)), a = 0.8f * 0.0f, hx, hy;
            tw_hl(x - 4.0f, x + 4.0f, y - 7.5f, 3.0f, a);
            tw_vl(x - 3.5f, y - 7.0f, y, 0.9f, a); tw_vl(x + 3.5f, y - 7.0f, y, 0.9f, a); tw_vl(x - 1.8f, y - 7.0f, y, 0.9f, a); tw_vl(x + 1.8f, y - 7.0f, y, 0.9f, a);
            hx = x + d * lerpf(7.0f, 8.5f, gz); hy = y - lerpf(14.0f, 2.0f, gz);
            g_line(x + d * 4.0f, y - 8.5f, hx, hy, 1.5f, a); g_line(hx, hy, hx + d * 2.6f, hy + 0.8f, 1.7f, a);
            if (i == 2 && gz < 0.5f) { g_line(hx, hy - 1.0f, hx - d * 2.0f, hy - 5.0f, 0.8f, a); g_line(hx - d * 1.2f, hy - 3.0f, hx + d * 0.5f, hy - 5.2f, 0.8f, a); }
        }
    }
    if (gi_st[GI_BRIDGE] > 0.02f)   /* FOGHORN: the deer go up the beam one behind the other, getting smaller */
        for (i = 0; i < 5; i++) {
            f32 u = fractf(t * 0.022f + (f32)i * 0.2f), d = 26.0f + 230.0f * u, ds = 1.3f - 0.8f * u;
            gi_deerf(lx + dx * d, ly + dy * d - 2.0f * ds, ds, 1.0f, 0.0f, 0.0f, sin_turns(t * 1.7f + (f32)i * 0.3f) * 2.2f, 0.85f * gi_st[GI_BRIDGE] * sat((1.0f - u) * 4.0f) * sat(u * 12.0f));
        }
    if (gi_st[GI_BIGD] > 0.02f) {   /* ERHU: one deer up close, head up, the moon between its antlers */
        f32 gz = sat(0.5f + 1.2f * sin_turns(t * 0.05f)) * 0.0f, al = sat(gi_alert);
        f32 B = gi_st[GI_BIGD], go = 1.0f - B;   /* it steps away down off the screen rather than fading where it stands (a dark ghost) */
        g_dim(minf(1.0f, B * 3.0f));
        gi_deerf(214.0f + 50.0f * go, 262.0f + 170.0f * go, 7.4f, -1.0f, gz, al, 0.0f, 0.85f);
        {   /* its breath in the cold night air is the bowed note: it streams out as long as the note is held, higher notes rise more */
            f32 nx = 214.0f + 50.0f * go - (8.5f + 3.2f) * 7.4f, ny = 262.0f + 170.0f * go - (16.0f + 2.0f * al) * 7.4f;
            for (i = 0; i < NVOICE; i++)
                if (vis->v[i].env > 0.02f) {
                    f32 e = sat(vis->v[i].env), pf = tw_pf(vis->v[i].pitch), kk;
                    for (kk = 0.0f; kk < 4.0f; kk += 1.0f) {
                        f32 u = fractf(t * 0.55f + kk * 0.25f + (f32)i * 0.13f);
                        g_ring(nx - 46.0f * u, ny - (6.0f + 30.0f * pf) * u + 3.0f * sin_turns(u * 1.5f + (f32)i * 0.3f), 2.0f + 9.0f * u * e, 1.0f, 0.55f * e * (1.0f - u) * B);
                    }
                }
        }
        g_dim(1.0f);
    }
    if (0.0f > 0.02f)   /* CONCH: steam off the hot spring on the rocks */
        for (i = 0; i < 3; i++) {
            f32 x0 = 70.0f + (f32)i * 12.0f, k;
            for (k = 0.0f; k < 1.0f; k += 0.25f) { f32 u = fractf(t * 0.25f + k + (f32)i * 0.3f); g_ring(x0 + 4.0f * sin_turns(u + (f32)i), 148.0f - 26.0f * u, 1.5f + 4.0f * u, 0.8f, 0.3f * 0.0f * (1.0f - u)); }
        }
    /* the sea */
    tw_wide(152.0f, 152.0f, 1.0f, 0.3f);
    for (i = 0; i < 6; i++) {
        f32 fi = (f32)i, y = 158.0f + 4.5f * fi * (fi + 1.6f) * 0.75f, xy[34];
        int j;
        for (j = 0; j < 17; j++) {
            xy[j * 2] = (f32)j * 15.0f;
            xy[j * 2 + 1] = y + (0.8f + 0.55f * fi) * sin_turns((f32)j * 0.19f + t * (0.1f + 0.03f * fi) * (0.7f + 0.3f * gi_st[GI_SEA]) + fi * 0.37f) * (1.0f + 0.6f * lev) * gi_st[GI_SEA];
        }
        g_poly(xy, 17, 0, 1.0f, 0.12f + 0.04f * fi);
    }
    if (gi_st[GI_MREF] > 0.02f)   /* XIAO: the moon's road across the water */
        for (i = 0; i < 14; i++) { f32 fi = (f32)i, y = 156.0f + fi * 6.0f, w = 4.0f + fi * 2.2f, fk = 0.5f + 0.5f * sin_turns(t * 0.5f + fi * 0.37f); tw_hl(200.0f - w + 3.0f * sin_turns(t * 0.2f + fi * 0.2f), 200.0f + w, y, 1.3f, gi_st[GI_MREF] * 0.5f * fk * (1.0f - fi / 15.0f)); }
    /* a flying fish for every note */
    for (i = 0; i < GFN; i++) {
        GFish *f = &gfish[i];
        f32 D = 0.95f, u, x, y, vx, vy, n, hgt;
        if (f->t > D + 0.9f) continue;
        f->t += dt;
        u = f->t / D; hgt = (20.0f + 34.0f * f->pow) * gi_st[GI_FISHJ];
        if (u < 1.0f) {
            x = f->x + f->dir * 50.0f * (u - 0.5f); y = f->y - hgt * 4.0f * u * (1.0f - u);
            vx = f->dir * 50.0f; vy = -hgt * 4.0f * (1.0f - 2.0f * u);
            n = 1.0f / sqrtfx(vx * vx + vy * vy + 0.01f); vx *= n; vy *= n;
            gi_fishf(x, y, vx, vy, 1.0f, 1.0f);
        }
        if (f->t < 0.8f) g_ellipse(f->x - f->dir * 25.0f, f->y, 3.0f + 16.0f * f->t, 1.0f + 4.0f * f->t, 1.0f, 0.6f * (1.0f - f->t / 0.8f));
        if (u >= 1.0f) { f32 q = f->t - D; g_ellipse(f->x + f->dir * 25.0f, f->y, 3.0f + 18.0f * q, 1.0f + 5.0f * q, 1.0f, 0.7f * (1.0f - q / 0.9f)); }
    }
    if (gi_st[GI_SCHOOL] > 0.02f)   /* DIZI: the school, skipping along in waves */
        for (i = 0; i < 18; i++) {
            f32 x, y, x2, y2, vx, vy, n, h = twh(950U + (uint32_t)i);
            gi_school(i, t, &x, &y); gi_school(i, t + 0.02f, &x2, &y2);
            vx = x2 - x; vy = y2 - y; n = 1.0f / sqrtfx(vx * vx + vy * vy + 1e-6f);
            gi_fishf(x, y, vx * n, vy * n, 0.6f + 0.3f * h, 0.9f * gi_st[GI_SCHOOL]);
        }
    if (gi_st[GI_MIR] > 0.02f) {   /* RADIO: one big flying fish, and the lighthouse keeps it in the beam */
        f32 x, y, x2, y2, vx, vy, n;
        gi_bigfish(t, &x, &y); gi_bigfish(t + 0.02f, &x2, &y2);
        vx = x2 - x; vy = y2 - y; n = 1.0f / sqrtfx(vx * vx + vy * vy + 1e-6f);
        if (y < 150.0f) gi_fishf(x, y, vx * n, vy * n, 2.4f, gi_st[GI_MIR]);
        else g_ellipse(x, 156.0f, 10.0f, 2.5f, 1.0f, 0.5f * gi_st[GI_MIR]);
    }
    if (0.0f > 0.02f)                    /* FOGHORN: the sea fog comes in over the water and the island */
        for (i = 0; i < 6; i++) {
            f32 y = 112.0f + (f32)i * 17.0f, x = -60.0f + fractf(t * 0.011f * (1.0f + 0.3f * (f32)i) + (f32)i * 0.41f) * 380.0f;
            g_line(x - 90.0f, y, x + 90.0f, y + 2.0f, 13.0f, 0.09f * 0.0f);
            g_line(x - 200.0f, y + 8.0f, x - 120.0f, y + 6.0f, 9.0f, 0.06f * 0.0f);
        }
}

/* What the places throw off (only one station is drawn at a time, so they share these): notes on the wind,
 * gold paper, steam, sparks, bubbles, paragliders. */
#define TWP 28
static struct { f32 x, y, vx, vy, life; int8_t kind; } tw_p[TWP];
static int tw_pi;
SMALL static void tw_emit(f32 x, f32 y, f32 vx, f32 vy, int kind)
{
    tw_p[tw_pi].x = x; tw_p[tw_pi].y = y; tw_p[tw_pi].vx = vx; tw_p[tw_pi].vy = vy; tw_p[tw_pi].life = 1.0f; tw_p[tw_pi].kind = (int8_t)kind;
    tw_pi = (tw_pi + 1) % TWP;
}
SMALL static void tw_parts_clear(void) { int i; for (i = 0; i < TWP; i++) tw_p[i].life = 0.0f; }
static SMALL void yl_glider(f32 x, f32 y, f32 a)   /* a paraglider: the canopy, its lines, the pilot hanging under */
{
    f32 xy[10];
    int k;
    for (k = 0; k < 5; k++) { f32 u = (f32)k * 0.25f; xy[k * 2] = x - 14.0f + 28.0f * u; xy[k * 2 + 1] = y - 18.0f - 6.0f * sin_turns(u * 0.5f); }
    { f32 c2[8] = {xy[0], xy[1], xy[4], xy[5] - 2.0f, xy[8], xy[9], xy[4], xy[5] + 4.0f}; tw_pfill(c2, 4, 0.75f * a); }
    g_poly(xy, 5, 0, 2.6f, a);
    g_line(xy[0], xy[1], x, y, 0.6f, 0.6f * a); g_line(xy[8], xy[9], x, y, 0.6f, 0.6f * a); g_line(xy[4], xy[5], x, y, 0.6f, 0.4f * a);
    g_disc(x, y + 1.5f, 1.8f, a);
}
SMALL static void tw_parts(f32 dt, f32 t)
{
    static const uint8_t LIFE[7] = {9, 20, 20, 30, 25, 14, 2};   /* how fast each kind goes, in 1/25 s */
    int i;
    for (i = 0; i < TWP; i++) {
        f32 x, y, a;
        int kd = tw_p[i].kind;
        if (tw_p[i].life <= 0.0f) continue;
        tw_p[i].life -= dt * (f32)LIFE[kd] * 0.04f;
        tw_p[i].x += tw_p[i].vx * dt;
        if (kd == 6) tw_ease(&tw_p[i].y, tw_p[i].vy + 30.0f * (1.0f - tw_p[i].life), 0.8f, dt);   /* a glider rides up to its height, then sinks slowly */
        else tw_p[i].y += tw_p[i].vy * dt;
        if (kd == 1 || kd == 3) { tw_p[i].vy += (kd == 1 ? 40.0f : 60.0f) * dt; tw_p[i].vx *= 1.0f - dt; }
        x = tw_p[i].x; y = tw_p[i].y; a = sat(tw_p[i].life * 1.5f);
        if (kd == 0) { g_ellipse(x, y, 3.0f, 2.2f, 0.0f, a); tw_vl(x + 2.8f, y, y - 11.0f, 1.0f, a); tw_l1(x + 2.8f, y - 11.0f, x + 6.0f, y - 7.0f, a); }
        else if (kd == 1) { f32 sp = absf(sin_turns(t * 2.0f + (f32)i * 0.3f)); g_rect(x - 2.0f, y - 1.5f * sp - 0.3f, 4.0f, 3.0f * sp + 0.6f, a); }
        else if (kd == 2) g_arc(x, y, 4.0f + 6.0f * (1.0f - tw_p[i].life), 0.5f, 1.0f, 1.0f, 0.5f * a);
        else if (kd == 3) g_disc(x, y, 1.4f, a);
        else if (kd == 4) g_ring(x + 2.0f * sin_turns(t * 2.0f + (f32)i), y, 1.5f + 2.0f * (1.0f - tw_p[i].life), 0.8f, a);
        else if (kd == 5) { f32 r = 6.0f + 16.0f * (1.0f - tw_p[i].life); tw_p[i].vx *= 1.0f - dt * 0.8f; g_glow(x, y, r * 1.8f, 0.35f * a); g_disc(x, y, r, 0.8f * a); g_disc(x - r * 0.5f, y + r * 0.3f, r * 0.75f, 0.7f * a); g_disc(x + r * 0.5f, y + r * 0.35f, r * 0.6f, 0.65f * a); }   /* a cloud of steam */
        else yl_glider(x, y, a);
    }
}

/* =========================================================================================================
 * 宜蘭 YILAN (on BARD). The whole county, one place for each sound: the Sanxing scallion field, Turtle Island
 * itself, the flooded paddies of the Lanyang plain holding the mountains upside down, the ghost-grabbing poles
 * of Toucheng, a dragon boat on the Dongshan River, paragliders off Wai'ao, the hot springs of Jiaoxi, the
 * little Taipingshan forest train. Every note is one thing in the place, low on the left.
 *   K1 DRONE  the water hums: ripples and swell   K2 COURSE  every note answered twice
 *   K3 BITE   sharper, brighter lines             K4 AGE     rain
 * ========================================================================================================= */
static f32 yl_a[12], yl_g[12], yl_gv[12], yl_w[8], yl_turn, yl_c[6], yl_cv[6], yl_bo, yl_bov, yl_tp, yl_tpt, yl_sink, yl_lev, yl_car[4], yl_sun = 0.5f, yl_sw[2];
static uint32_t yl_ser[NVOICE];
static f32 yl_wx[4], yl_wt[4] = {-9.0f, -9.0f, -9.0f, -9.0f}, yl_wa[4], yl_now, yl_fa = 0.08f;
static int yl_wi;
/* every note sends a swell out both ways from where it sits: whatever stands at x rises with it as it passes */
static SMALL f32 yl_P(f32 x)
{
    f32 v = 0.0f;
    int k;
    for (k = 0; k < 4; k++) {
        f32 age = yl_now - yl_wt[k], d;
        if (age > 1.6f) continue;
        d = absf(absf(x - yl_wx[k]) - 150.0f * age);
        if (d < 24.0f) v += yl_wa[k] * (1.0f - age * 0.625f) * (1.0f - d * (1.0f / 24.0f));
    }
    return v;
}
/* Turtle Island, side on, head to the left: the shell's ridge, then the head on its low neck (x right, y up) */
static const int8_t YT_SHELL[] = {0, 0, 6, -8, 17, -17, 30, -21, 43, -18, 53, -10, 59, 0};
static const int8_t YT_HEAD[] = {-22, 0, -20, -5, -14, -9, -7, -8, -2, -4, 0, 0};

static SMALL void yl_scallion(f32 x, f32 yb, f32 h, f32 sway, int nl, f32 bite, f32 a, f32 ang)
{
    f32 c = cos_turns(ang), sn = sin_turns(ang), p[6], L[6];
    int l;
#define YX(lx, ly) (x + (lx) * c - (ly) * sn)
#define YY(lx, ly) (yb + (lx) * sn + (ly) * c)
    L[0] = sway * 0.25f; L[1] = -h * 0.36f;
    g_line(x, yb, YX(L[0], L[1]), YY(L[0], L[1]), 3.4f, a * 0.95f);                         /* the white of it */
    for (l = 0; l < nl; l++) {
        f32 sp = ((f32)l - (f32)(nl - 1) * 0.5f) * (0.2f + 0.1f * bite), droop = absf(sp) * h * (0.3f - 0.18f * bite);
        L[2] = L[0] + sp * h * 0.3f + sway * 0.5f; L[3] = L[1] - h * 0.36f;
        L[4] = L[0] + sp * h * 0.62f + sway; L[5] = L[1] - h * 0.64f + droop;
        p[0] = YX(L[0], L[1]); p[1] = YY(L[0], L[1]); p[2] = YX(L[2], L[3]); p[3] = YY(L[2], L[3]); p[4] = YX(L[4], L[5]); p[5] = YY(L[4], L[5]);
        g_poly(p, 3, 0, 1.5f + 0.9f * bite, a * (0.75f + 0.25f * (f32)(l & 1)));
    }
#undef YX
#undef YY
}

/* Turtle Island at (x, y) (the shell's front foot), s times life size; flip -1 draws its reflection. Close up
 * (s > 1.5) the rock shows: its layers, the cliffs at the water, lit from the sun's side. */
static SMALL void yl_turtle(f32 x, f32 y, f32 s, f32 flip, f32 turn, f32 lw, f32 a)
{
    f32 sh[14], hd[14], c = cos_turns(turn), sn = sin_turns(turn), fs = s * flip;
    int i, k;
    for (i = 0; i < 7; i++) {   /* the shell; the head turns on its neck (its foot stays in the sea), the eye last */
        f32 hx = i < 6 ? (f32)YT_HEAD[i * 2] : -14.0f, hy = i < 6 ? (f32)YT_HEAD[i * 2 + 1] : -6.0f, dx = hx + 3.0f, dy = hy + 2.0f;
        sh[i * 2] = x + (f32)YT_SHELL[i * 2] * s; sh[i * 2 + 1] = y + (f32)YT_SHELL[i * 2 + 1] * fs;
        if (i > 0 && i != 5) { hx = -3.0f + dx * c - dy * sn; hy = -2.0f + dx * sn + dy * c; }
        hd[i * 2] = x + hx * s; hd[i * 2 + 1] = y + hy * fs;
    }
    g_paint_in(a); g_fill(sh, 7, yl_fa); g_fill(hd, 6, yl_fa); g_paint_out();
    g_poly(sh, 7, 0, lw, a); g_poly(hd, 6, 0, lw, a);
    g_disc(hd[12], hd[13], 0.35f * s + 0.4f, a);   /* its eye */
    if (s > 1.5f && flip > 0.0f) {
        for (k = 1; k < 4; k++) for (i = 0; i < 6; i++) {   /* the rock in layers, the side towards the sun brighter */
            f32 q = (f32)k * 0.22f, x0 = x + (f32)YT_SHELL[i * 2] * s, x1 = x + (f32)YT_SHELL[i * 2 + 2] * s, d = ((x0 + x1) * 0.5f - yl_sun) * (1.0f / 120.0f);
            g_line(x0 + 3.0f * q * s, y + (f32)YT_SHELL[i * 2 + 1] * s * (1.0f - q), x1 - 3.0f * q * s, y + (f32)YT_SHELL[i * 2 + 3] * s * (1.0f - q), 0.8f, a * (0.15f + 0.5f / (1.0f + d * d)));
        }
        for (i = 0; i < 15; i++) { f32 cx = x + (2.0f + (f32)i * 3.8f) * s; g_line(cx, y, cx + 0.6f * s, y - (1.0f + 2.5f * twh(5100U + (uint32_t)i)) * s, 0.9f, 0.45f * a); }   /* the cliffs at the water */
    }
}

/* A station whose eight looks are eight places: on a turn the old place comes apart, each piece of it flying off
 * its own way, and the new one flies together piece by piece, each from its own side, overshooting a touch and
 * settling (h1: things move to where they go; nothing fades, no black between, no whole picture sliding).
 * A scene marks its pieces with tw_piece(): everything drawn after the n-th call flies as piece n. */
typedef struct { f32 ta[8], tl[8]; int last, on; } TwFly;
static TwFly *tw_cf; static int tw_cj, tw_pk; static f32 tw_cnow;
static SMALL void tw_fly(TwFly *f, int p, int fresh, f32 now)
{
    int i;
    if (fresh || !f->on) { for (i = 0; i < 8; i++) { f->ta[i] = -9.0f; f->tl[i] = i == p ? 1e9f : -9.0f; } f->last = p; f->on = 1; }
    if (p != f->last) { f->tl[f->last] = now; f->ta[p] = now; f->tl[p] = 1e9f; f->last = p; }
    tw_cf = f; tw_cnow = now;
}
static int tw_fly_skip(const TwFly *f, int p, int k) { return k < 8 && (k == p || tw_cnow - f->tl[k] > 1.3f); }   /* k 0..8: 8 is p, drawn last */
static SMALL void tw_piece(void)   /* the next piece of the scene being drawn: where it is on its way in or out, and how much of it shows */
{
    /* one heading for the whole place, a little different for each piece: a wall and its outline stay together,
     * yet the pieces still come in one after another like things arriving, not a slide */
    uint32_t h = (uint32_t)tw_cj * 2654435761U + 977U, hp = (uint32_t)tw_pk * 40503U + (uint32_t)tw_cj * 7919U;
    f32 a = (f32)(h >> 8 & 1023U) * (1.0f / 1024.0f) + 0.06f * ((f32)(hp >> 8 & 255U) * (1.0f / 256.0f) - 0.5f), dx = cos_turns(a), dy = sin_turns(a), d, u, f;
    if (tw_cf->tl[tw_cj] < 1e8f) {                       /* leaving: each piece drifts a little way off and fades, one after another */
        u = sat((tw_cnow - tw_cf->tl[tw_cj] - 0.02f * (f32)tw_pk) * 1.8f); u = u * u * (3.0f - 2.0f * u); d = 24.0f * u; f = 1.0f - u;
    } else {                                             /* arriving: each glides in from a little way off and fades up as it settles */
        u = sat((tw_cnow - tw_cf->ta[tw_cj] - 0.15f - 0.03f * (f32)tw_pk) * 1.6f); f = u; u = 1.0f - (1.0f - u) * (1.0f - u) * (1.0f - u); d = 30.0f * (1.0f - u);
    }
    g_origin(dx * d, dy * d);
    g_veil(f);
    tw_pk++;
}
static void tw_scene(int j) { tw_cj = j; tw_pk = 0; tw_piece(); }

static TwFly yl_fly;
SMALL void tw_yilan_draw(const Vis *vis)
{
    static const uint8_t MTN[] = {0, 92, 30, 70, 54, 80, 80, 58, 108, 74, 138, 54, 170, 72, 200, 62, 230, 80, 255, 70};   /* (x + 20) */
    f32 dt = vis->dt, t = vis->t, drone = vis->k[0], course = vis->k[1], bite = vis->k[2], age = vis->k[3];
    f32 lw = 1.0f + 0.7f * bite, evp = 0.5f, evv = 0.0f, wind;
    int i, j, k, r, yk, ev = 0, evs = 0, p = vis->algo & 7, nl = 3 + (int)(bite * 2.99f);
    uint32_t held = 0;
    yl_now = t; yl_fa = 0.08f;

    if (vis->fresh) {
        for (i = 0; i < NVOICE; i++) yl_ser[i] = vis->v[i].serial;
        for (i = 0; i < 8; i++) yl_w[i] = i == p ? 1.0f : 0.0f;
        for (i = 0; i < 12; i++) yl_g[i] = yl_gv[i] = yl_a[i] = 0.0f;
        for (i = 0; i < 6; i++) yl_c[i] = yl_cv[i] = 0.0f;
        tw_parts_clear();
    }
    for (i = 0; i < NVOICE; i++) {
        int s = tw_pc(&vis->v[i]);
        if (vis->v[i].on && vis->v[i].gate) { held |= 1U << s; yl_a[s] = maxf(yl_a[s], 0.4f * vis->v[i].env); }
        if (vis->v[i].serial != yl_ser[i]) {
            yl_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) { ev = 1; evs = s; evp = tw_pf(vis->v[i].pitch); evv = tw_vel(&vis->v[i]); yl_a[s] = 1.0f; yl_gv[s] += 4.0f + 5.0f * evv;
                yl_wx[yl_wi] = 15.0f + (f32)s * 19.1f; yl_wt[yl_wi] = t; yl_wa[yl_wi] = 0.8f + 0.6f * evv; yl_wi = (yl_wi + 1) & 3; }
        }
    }
    for (i = 0; i < 12; i++) { yl_a[i] = maxf(0.0f, yl_a[i] - dt * 1.6f); spring_z(&yl_g[i], &yl_gv[i], (held >> i) & 1U ? 1.0f : 0.0f, 9.0f, 0.35f, dt); }
    tw_ease(&yl_lev, sat(vis->level * 3.0f), 4.0f, dt);
    for (i = 0; i < 8; i++) tw_ease(&yl_w[i], i == p ? 1.0f : 0.0f, 2.6f, dt);
    wind = 2.0f * sin_turns(t * 0.09f) + 1.2f * sin_turns(t * 0.23f) + 3.0f * age;
    if (ev) yl_bov += 30.0f + 30.0f * evv;
    spring_z(&yl_bo, &yl_bov, 0.0f, 7.0f, 0.3f, dt);

    for (i = 0; i < 5 + (int)(age * 60.0f); i++) {   /* the rain: this is Yilan */
        f32 h = twh(3000U + (uint32_t)i), y = fractf(twh(3100U + (uint32_t)i) + t * (0.9f + 0.6f * h)) * 260.0f - 12.0f, x = h * 300.0f - y * 0.2f;
        g_line(x, y, x - 2.4f, y + 11.0f, 0.9f, 0.1f + 0.16f * age);
    }
    tw_fly(&yl_fly, p, vis->fresh, t);
    for (yk = 0; yk < 9; yk++) {
        f32 w = 1.0f;
        if (tw_fly_skip(&yl_fly, p, yk)) continue;
        j = yk < 8 ? yk : p;
        tw_scene(j);
        switch (j) {
        case 0: {   /* LUTE: Yilan, home of Taiwanese opera: an outdoor stage lit up in the night, the curtain painted, the
                     * crowd dark against the light. The performer throws a water sleeve on every note: low notes the left,
                     * high the right, and the higher the note the higher it flies; a long cloth that waves down its length */
            f32 fl = 0.0f, side = 0.0f, sx0 = 120.0f, sy0 = 142.0f, bob;
            int hi = 0;
            tw_piece();
            for (i = 0; i < 12; i++) if (yl_a[i] > fl) { fl = yl_a[i]; hi = i; }
            side = hi < 6 ? -1.0f : 1.0f;
            tw_piece();
            tw_prect(34.0f, 56.0f, 172.0f, 122.0f, 0.1f + 0.08f * yl_lev);   /* the painted curtain, folds in it (one piece with the stage: it comes and goes with it) */
            for (k = 0; k < 9; k++) tw_vl(44.0f + (f32)k * 19.0f + 2.0f * sin_turns(t * 0.2f + (f32)k), 58.0f, 176.0f, 2.0f, 0.3f);
            {   /* the stage: the eave as a painted band, posts, the boards' front */
                f32 ev2[8] = {18.0f, 36.0f, 222.0f, 36.0f, 214.0f, 56.0f, 26.0f, 56.0f};
                tw_pfill(ev2, 4, 0.55f); tw_hl(16.0f, 224.0f, 36.0f, 2.2f, 1.0f);
                tw_prect(30.0f, 56.0f, 6.0f, 128.0f, 0.5f); tw_prect(204.0f, 56.0f, 6.0f, 128.0f, 0.5f);
                tw_prect(24.0f, 176.0f, 192.0f, 12.0f, 0.42f); tw_hl(24.0f, 216.0f, 176.0f, 1.6f, 1.0f);
            }
            bob = 2.0f * fl;
            tw_piece();
            for (k = 0; k < 2; k++) {   /* the water sleeves, behind the robe: both hang; the played one is thrown. How depends on the note:
                                          * low = a big slow curl that rolls down its length, high = a quick light flick straight up;
                                          * the sound's own knobs (K1, K2) make the cloth wave more */
                f32 sd = k ? 1.0f : -1.0f, own = sd == side ? fl : 0.0f, hp = (f32)(hi % 6) * (1.0f / 5.0f), lo = 1.0f - hp;
                f32 hx = sx0 + (20.0f + 8.0f * own * (0.5f + 0.5f * lo)) * sd, hy = sy0 - 12.0f + bob - own * (8.0f + 16.0f * hp);
                f32 ang = sd > 0.0f ? 0.22f - own * (0.18f + 0.3f * hp) : 0.28f + own * (0.18f + 0.3f * hp);
                f32 wv = 0.04f + own * (0.05f + 0.1f * lo) + 0.04f * (vis->k[0] + vis->k[1]);   /* always flowing a little; thrown, it pours */
                yl_sw[k] += dt * (0.9f + own * (0.8f + 2.6f * hp));
                tw_ribbon(hx, hy, ang, sd * (0.003f + own * (0.01f + 0.06f * lo)), 3.6f + own * (4.0f + 2.7f * lo), 6.5f + 2.0f * own, wv, yl_sw[k] + (f32)k * 0.3f, 0.92f);
            }
            tw_piece();
            {   /* the performer, drawn as ONE costume: robe and wide sleeves are a single garment with a single outline
                 * (no seam at the shoulder, no arm ever shows); the water sleeves pour out of the cuffs */
                f32 cx[2], cy[2], tx2[2], ty2[2], bx2[2], by2[2], ux[2], uy[2], sw2 = 3.0f * fl * side, ol[24];
                f32 hl = sx0 - 22.0f + sw2, hr = sx0 + 22.0f + sw2, ny0 = sy0 - 27.0f + bob;
                for (k = 0; k < 2; k++) {
                    f32 sd = k ? 1.0f : -1.0f, own = sd == side ? fl : 0.0f, hp = (f32)(hi % 6) * (1.0f / 5.0f), lo = 1.0f - hp;
                    f32 hx = sx0 + (20.0f + 8.0f * own * (0.5f + 0.5f * lo)) * sd, hy = sy0 - 12.0f + bob - own * (8.0f + 16.0f * hp);
                    f32 ax = sx0 + 12.0f * sd, ay = sy0 - 22.0f + bob, ex = hx - ax, ey = hy - ay, el = 1.0f / maxf(1.0f, sqrtfx(ex * ex + ey * ey)), nx = -ey * el, ny = ex * el, cw = 7.5f + 1.5f * own;
                    if (ny > 0.0f) { nx = -nx; ny = -ny; }   /* n points up: the sleeve's top edge */
                    cx[k] = hx; cy[k] = hy; tx2[k] = hx + nx * cw; ty2[k] = hy + ny * cw; bx2[k] = hx - nx * cw; by2[k] = hy - ny * cw;
                    ux[k] = sx0 + 11.0f * sd; uy[k] = sy0 - 1.0f + bob * 0.5f;   /* under the arm, where sleeve and robe are one cloth */
                }
                {   /* the fills: robe and both sleeves in the same tone, so they read as one */
                    f32 rb[8] = {sx0 - 13.0f, ny0 + 4.0f, sx0 + 13.0f, ny0 + 4.0f, hr, 176.0f, hl, 176.0f};
                    tw_pfill(rb, 4, 0.7f);
                    for (k = 0; k < 2; k++) {
                        f32 sd = k ? 1.0f : -1.0f, sl[8] = {sx0 + 4.0f * sd, ny0, tx2[k], ty2[k], bx2[k], by2[k], ux[k], uy[k] + 6.0f};
                        tw_pfill(sl, 4, 0.7f);
                    }
                }
                {   /* the front panel and the sash: darker cloth inside the one outline */
                    f32 rp[8] = {sx0 - 4.0f, ny0 + 3.0f, sx0 + 4.0f, ny0 + 3.0f, sx0 + 9.0f + sw2, 176.0f, sx0 - 9.0f + sw2, 176.0f};
                    tw_pfill(rp, 4, 0.42f);
                    tw_hl(sx0 - 12.0f, sx0 + 12.0f, sy0 + 4.0f + bob * 0.5f, 3.0f, 0.95f);   /* the sash */
                    g_line(sx0 + 2.0f, sy0 + 5.0f, sx0 + 4.0f + sw2 * 2.0f, sy0 + 22.0f, 1.4f, 0.8f);   /* its ends hang and swing */
                    g_line(sx0 - 4.0f, ny0 + 1.0f, sx0, ny0 + 9.0f, 1.2f, 1.0f); g_line(sx0 + 4.0f, ny0 + 1.0f, sx0, ny0 + 9.0f, 1.2f, 1.0f);   /* the crossed collar */
                }
                {   /* one outline round the whole costume: neck, shoulder, sleeve to cuff, under the arm, down to the hem, and back up */
                    int m = 0;
                    ol[m++] = sx0 - 4.0f; ol[m++] = ny0; ol[m++] = tx2[0]; ol[m++] = ty2[0]; ol[m++] = bx2[0]; ol[m++] = by2[0]; ol[m++] = ux[0]; ol[m++] = uy[0];
                    ol[m++] = hl; ol[m++] = 176.0f; ol[m++] = hr; ol[m++] = 176.0f;
                    ol[m++] = ux[1]; ol[m++] = uy[1]; ol[m++] = bx2[1]; ol[m++] = by2[1]; ol[m++] = tx2[1]; ol[m++] = ty2[1]; ol[m++] = sx0 + 4.0f; ol[m++] = ny0;
                    g_poly(ol, m / 2, 1, 1.3f, 1.0f);
                    for (k = 0; k < 2; k++) tw_l1(tx2[k], ty2[k], bx2[k], by2[k], 1.0f);   /* the cuff band, where the water sleeve pours out */
                    (void)cx; (void)cy;
                }
                tw_vl(sx0, ny0 - 3.0f, ny0 + 1.0f, 3.0f, 0.9f);   /* the neck */
                tw_pdisc(sx0, sy0 - 34.0f + bob, 7.0f, 0.95f);
                g_arc(sx0 - 2.6f, sy0 - 35.0f + bob, 1.4f, 0.0f, 0.5f, 0.8f, 0.0f); tw_pdisc(sx0 - 2.6f, sy0 - 35.0f + bob, 1.0f, 0.15f); tw_pdisc(sx0 + 2.6f, sy0 - 35.0f + bob, 1.0f, 0.15f);
                tw_pdisc(sx0, sy0 - 30.0f + bob, 1.2f + 1.2f * fl, 0.2f);   /* the mouth, open as she sings */
                g_arc(sx0, sy0 - 38.0f + bob, 8.5f, 0.55f, 0.95f, 2.6f, 1.0f);   /* the crown */
                g_disc(sx0 - 7.0f, sy0 - 45.0f + bob, 2.0f, 1.0f); g_disc(sx0 + 7.0f, sy0 - 45.0f + bob, 2.0f, 1.0f); g_disc(sx0, sy0 - 47.0f + bob, 2.4f, 1.0f);
            }
            tw_piece();
            g_glow(120.0f, 200.0f, 90.0f, 0.1f + 0.1f * yl_lev);   /* the light spilling off the stage onto the crowd */
            break; }
        case 1: {   /* HARP: Turtle Island, close: it turns its head to each note, the sun follows, the sea breaks along it */
            f32 tx = 52.0f, ty = 150.0f, s = 2.6f;
            tw_piece();
            tw_ease(&yl_turn, (sat((vis->last_pitch - 48.0f) * (1.0f / 30.0f)) - 0.5f) * 0.14f, 4.0f, dt);
            tw_piece();
            tw_ease(&yl_sun, 20.0f + 200.0f * sat((vis->last_pitch - 48.0f) * (1.0f / 30.0f)), 1.5f, dt);
            tw_piece();
            g_glow(yl_sun, 40.0f, 30.0f, 0.2f + 0.3f * yl_lev); g_disc(yl_sun, 40.0f, 8.0f, 0.8f);
            yl_fa = 0.12f + 0.3f * yl_lev;   /* the rock fills with light as it plays */
            tw_piece();
            tw_band(ty + 2.0f, 90.0f, 0.05f + 0.06f * yl_lev);
            tw_piece();
            for (i = 0; i < 5; i++) {   /* the sea rows, the swell from each note running along them */
                f32 sr[18], y0 = ty + 6.0f + (f32)i * 8.0f;
                for (k = 0; k < 9; k++) { f32 x = (f32)k * 30.0f; sr[k * 2] = x; sr[k * 2 + 1] = y0 + 1.5f * sin_turns(t * 0.2f + (f32)i + (f32)k * 0.15f) - (3.0f + (f32)i) * yl_P(x); }
                g_poly(sr, 9, 0, 0.8f + 0.2f * (f32)i, 0.15f + 0.05f * (f32)i + 0.2f * drone);
            }
            tw_piece();
            g_dim(smooth01(w) * 0.3f); yl_turtle(tx, ty + 1.0f, s, -1.0f, yl_turn, 1.0f, 0.8f); g_dim(smooth01(w));   /* its reflection */
            yl_turtle(tx, ty, s, 1.0f, yl_turn, lw * 1.4f, 1.0f);
            tw_piece();
            for (i = 0; i < 12; i++) if (yl_a[i] > 0.02f) {   /* the sea breaks on it where the note is */
                f32 x = tx - 50.0f + (f32)i * 17.0f, a = yl_a[i];
                g_arc(x, ty, 6.0f + 10.0f * (1.0f - a), 0.55f, 0.95f, 1.2f, a);
                tw_hl(x - 8.0f, x + 8.0f, ty + 2.0f, 1.4f, a);
            }
            tw_piece();
            if (ev && p == 1) for (k = 0; k < 3 + (int)(course * 3.0f); k++) tw_emit(tx - 50.0f + (f32)evs * 17.0f, ty - 2.0f, (rng_f(vis->rng) - 0.5f) * 40.0f, -30.0f - 40.0f * rng_f(vis->rng), 3);
            break; }
        case 2: {   /* PSALTERY: the Lanyang plain in the spring rain: the paddies step away in painted bands, young rice in
                     * rows on every bund; it rains hard. A note is a gust: it runs across the field from where the note
                     * sits (low on the left, high on the right) and every seedling it passes bows, and the rain bends */
            f32 hz = 104.0f;
            tw_piece();
            tw_hills(86.0f, 30.0f, 5600U, 0.0f, 0.45f); tw_hills(hz, 12.0f, 5620U, 0.0f, 0.7f);
            tw_piece();
            for (r = 0; r < 6; r++) {   /* the paddies, nearer and wider, each a mirror of the sky, then its row of rice */
                f32 y0 = hz + (f32)(r * r) * 4.0f + (f32)r * 2.0f, y1 = hz + (f32)((r + 1) * (r + 1)) * 4.0f + (f32)(r + 1) * 2.0f, sc = 0.4f + 0.3f * (f32)r;
                f32 q[8] = {-40.0f, y0, 280.0f, y0, 280.0f, y1, -40.0f, y1};
                g_mode(G_PAINT); g_fillv(q, 4, y0, 0.12f + 0.04f * yl_lev, y1, 0.04f); g_mode(G_MAX);
                tw_wide(y1, y1, 1.0f + 0.5f * (f32)r, 0.5f);
                for (k = 0; k < 10 + r * 3; k++) {
                    f32 x = -36.0f + (f32)k * (312.0f / (f32)(10 + r * 3)) + 6.0f * twh(5640U + (uint32_t)(k + r * 40)), bw = (2.0f * sin_turns(t * 0.25f + x * 0.004f) + 14.0f * yl_P(x)) * sc, h = 9.0f * sc;
                    f32 tf[6] = {x - 2.5f * sc, y1, x + 2.5f * sc, y1, x + bw, y1 - h};
                    tw_pfill(tf, 3, 0.55f + 0.3f * yl_P(x)); tw_l1(x, y1, x + bw, y1 - h, 0.9f); tw_l1(x, y1, x + bw * 0.6f - 3.0f * sc, y1 - h * 0.8f, 0.7f);
                }
            }
            tw_piece();
            for (i = 0; i < 34; i++) {   /* the rain, leaning with the gusts */
                f32 h = twh(5700U + (uint32_t)i), y = fractf(twh(5710U + (uint32_t)i) + t * (1.4f + 0.5f * h)) * 250.0f - 10.0f, x = h * 320.0f - 40.0f, lean = 3.0f + 10.0f * yl_P(x);
                tw_l1(x, y, x + lean, y + 14.0f, 0.35f + 0.25f * h);
                if (y > hz + 20.0f && fractf(h * 7.0f + t * 1.5f) < 0.15f) g_ellipse(x, y + 14.0f, 4.0f * (y / 240.0f) + 1.0f, 1.2f, 0.8f, 0.5f);   /* a drop lands */
            }
            break; }
        case 3: {   /* GURDY: Toucheng's ghost grabbing: six greased poles on the platform; a note sends a climber up one, held he keeps going */
            f32 deck = 160.0f, top = 34.0f, sway = (1.0f + 2.0f * yl_lev) * sin_turns(t * 0.4f);
            tw_piece();
            for (i = 0; i < 9; i++) { f32 x = 20.0f + (f32)i * 25.0f; g_line(x, deck, x + 0.3f * sway, 240.0f, 2.0f, 0.6f); }
            tw_piece();
            tw_hl(10.0f, 230.0f, deck, 3.0f, 0.9f); tw_hl(10.0f, 230.0f, deck + 6.0f, 1.2f, 0.5f);
            tw_piece();
            for (i = 0; i < 12; i++) { f32 x = 16.0f + (f32)i * 18.5f; g_disc(x, deck + 12.0f, 2.6f, 0.3f + 0.7f * yl_a[i]); }   /* the lanterns along it */
            tw_piece();
            for (i = 0; i < 20; i++) { f32 x = 6.0f + (f32)i * 12.0f, y = 226.0f - 9.0f * yl_P(x) - 3.0f * yl_lev * absf(sin_turns(t * 2.0f + (f32)i * 0.37f)); g_disc(x, y, 4.0f, 0.55f); g_line(x - 4.0f, y + 12.0f, x + (f32)((i & 1) * 2 - 1) * 6.0f, y - 6.0f * yl_P(x), 1.4f, 0.5f); }   /* the crowd below, cheering them on */
            tw_piece();
            for (i = 0; i < 6; i++) {
                f32 x = 30.0f + (f32)i * 36.0f, px = x + sway * 0.7f, cy, h = ((held >> (i * 2)) | (held >> (i * 2 + 1))) & 1U ? 1.0f : 0.0f;
                if (ev && p == 3 && evs / 2 == i) yl_cv[i] += 0.5f + 0.4f * evv;
                yl_cv[i] += (h * 0.25f - 0.12f * (1.0f - h)) * dt;   /* held: he climbs on; let go: the grease takes him down */
                yl_c[i] += yl_cv[i] * dt; yl_cv[i] *= 1.0f - dt * 2.5f;
                if (yl_c[i] < 0.0f) yl_c[i] = yl_cv[i] = 0.0f;
                if (yl_c[i] >= 1.0f) {   /* he has the flag: fireworks, and the next one starts from the bottom */
                    for (k = 0; k < 10; k++) { f32 an = (f32)k / 10.0f; tw_emit(px, top - 6.0f, cos_turns(an) * 50.0f, sin_turns(an) * 50.0f, 3); }
                    yl_c[i] = 0.0f; yl_cv[i] = 0.0f;
                }
                g_line(x, deck, px, top, 2.4f, 0.8f);
                tw_vl(px, top, top - 10.0f, 1.0f, 0.8f); { f32 f[6] = {px, top - 10.0f, px + 12.0f + 2.0f * sin_turns(t * 1.4f + (f32)i), top - 7.0f, px, top - 3.0f}; g_fill(f, 3, 0.7f); }   /* the flag at the top */
                cy = deck - (deck - top - 16.0f) * yl_c[i];
                {   /* the climber, arms up round the pole, legs gripping */
                    f32 cx = lerpf(x, px, yl_c[i]), kick = 3.0f * sin_turns(t * 2.0f + (f32)i);
                    g_disc(cx - 4.0f, cy - 12.0f, 3.2f, 1.0f);
                    tw_vl(cx - 4.0f, cy - 9.0f, cy + 2.0f, 3.0f, 1.0f);
                    g_line(cx - 4.0f, cy - 7.0f, cx + 1.0f, cy - 14.0f - kick * h, 1.4f, 1.0f);
                    g_line(cx - 4.0f, cy + 2.0f, cx + 2.0f, cy + 5.0f + kick * h, 1.6f, 1.0f); g_line(cx - 4.0f, cy + 2.0f, cx - 8.0f, cy + 8.0f, 1.6f, 1.0f);
                }
            }
            break; }
        case 4: {   /* REBEC: the Dongshan River at the races: a painted dragon boat, twelve paddlers, the crowd packed on
                     * the far bank under the dusk. Each note is that paddler's stroke (low notes at the stern) and his blade
                     * throws water; the drum at the bow beats the time and the whole boat surges */
            f32 wy = 176.0f + 1.5f * sin_turns(t * 0.3f) + 0.08f * yl_bo, flow = t * (0.1f + 0.5f * yl_lev), bx = 8.0f * sat(yl_bo * 0.04f);
            tw_piece();
            g_disc(176.0f, 54.0f, 12.0f, 0.75f); g_glow(176.0f, 54.0f, 40.0f, 0.3f);
            tw_piece();
            tw_hills(112.0f, 18.0f, 5800U, 0.0f, 0.5f);
            tw_piece();
            for (i = 0; i < 24; i++) { f32 x = -30.0f + (f32)i * 13.0f, y = 120.0f - 6.0f * yl_P(x) - 2.0f * yl_lev * absf(sin_turns(t * 1.6f + (f32)i * 0.41f)); g_arc(x, y + 6.0f, 5.5f, 0.5f, 1.0f, 0.8f, 0.4f); g_ring(x, y - 2.0f, 3.2f, 0.8f, 0.5f); }   /* the crowd */
            tw_piece();
            { f32 q[8] = {-40.0f, 126.0f, 280.0f, 126.0f, 280.0f, 250.0f, -40.0f, 250.0f}; g_mode(G_PAINT); g_fillv(q, 4, 126.0f, 0.14f, 240.0f, 0.04f); g_mode(G_MAX); }   /* the river, holding the sky */
            tw_piece();
            for (i = 0; i < 14; i++) { f32 h = twh(5300U + (uint32_t)i), x = fractf(h - flow) * 320.0f - 40.0f, y = 132.0f + h * 100.0f; tw_hl(x, x + 10.0f + 24.0f * h, y, 1.0f, 0.3f + 0.3f * h + 0.3f * drone); }
            tw_piece();
            {   /* the hull painted in scales, dragon's head at the bow (right), tail up at the stern */
                f32 hl[12] = {18.0f + bx, wy - 10.0f, 30.0f + bx, wy, 196.0f + bx, wy, 210.0f + bx, wy - 8.0f, 206.0f + bx, wy + 7.0f, 30.0f + bx, wy + 7.0f};
                f32 hd[8] = {203.0f + bx, wy - 4.0f, 211.0f + bx, wy - 26.0f, 219.0f + bx, wy - 26.0f, 213.0f + bx, wy + 2.0f}, mid[8] = {30.0f + bx, wy, 206.0f + bx, wy, 206.0f + bx, wy + 7.0f, 30.0f + bx, wy + 7.0f};
                f32 st[6] = {18.0f + bx, wy - 10.0f, 30.0f + bx, wy, 30.0f + bx, wy + 7.0f}, bw[6] = {196.0f + bx, wy, 210.0f + bx, wy - 8.0f, 206.0f + bx, wy + 7.0f};
                tw_pfill(mid, 4, 0.7f); tw_pfill(st, 3, 0.7f); tw_pfill(bw, 3, 0.7f); g_poly(hl, 6, 1, lw * 1.2f, 1.0f);
                for (k = 0; k < 16; k++) g_arc(36.0f + bx + (f32)k * 10.5f, wy + 1.0f, 4.0f, 0.0f, 0.5f, 1.0f, 0.3f);   /* scales */
                tw_shape(hd, 4, 1, 0.8f, 1.4f, 1.0f); tw_pell(224.0f + bx, wy - 27.0f, 10.0f, 5.5f, 0.85f);
                g_line(214.0f + bx, wy - 33.0f, 206.0f + bx, wy - 40.0f, 1.6f, 1.0f); g_line(218.0f + bx, wy - 32.0f, 214.0f + bx, wy - 42.0f, 1.6f, 1.0f);   /* horns */
                g_line(220.0f + bx, wy - 22.0f, 236.0f + bx, wy - 16.0f - 6.0f * yl_lev, 2.4f, 1.0f);   /* the jaw, opening as it is played */
                tw_pdisc(228.0f + bx, wy - 29.0f, 1.8f, 0.1f); g_line(18.0f + bx, wy - 10.0f, 8.0f + bx, wy - 24.0f, 2.4f, 1.0f);
            }
            tw_piece();
            for (i = 0; i < 12; i++) {   /* the paddlers, low notes at the stern: solid, leaning into the stroke */
                f32 x = 38.0f + bx + (f32)i * 13.0f, ph = sat(yl_g[i]) + 0.2f * yl_a[i], px = x + 8.0f - 18.0f * ph, py = wy + 14.0f;
                f32 bd[8] = {x - 3.5f, wy - 2.0f, x + 2.5f, wy - 2.0f, x + 1.0f - 3.0f * ph, wy - 12.0f, x - 4.0f - 3.0f * ph, wy - 12.0f};
                tw_pfill(bd, 4, 0.85f); tw_pdisc(x - 1.5f - 3.0f * ph, wy - 15.0f, 3.0f, 0.95f);
                g_line(x + 6.0f - 10.0f * ph, wy - 14.0f + 4.0f * ph, px, py, 1.6f, 1.0f);   /* the paddle, reaching forward then pulled back */
                if (yl_a[i] > 0.5f) { tw_pell(px, py + 1.0f, 4.0f, 2.0f, 0.8f * yl_a[i]); tw_l1(px - 3.0f, py, px - 8.0f, py - 8.0f * yl_a[i], yl_a[i]); tw_l1(px + 3.0f, py, px + 7.0f, py - 7.0f * yl_a[i], yl_a[i]); }
            }
            tw_piece();
            tw_pdisc(198.0f + bx, wy - 12.0f, 6.0f, 0.3f + 0.7f * sat(yl_bo * 0.05f)); g_ring(198.0f + bx, wy - 12.0f, 6.0f, 1.4f, 1.0f);   /* the drum */
            tw_piece();
            tw_pdisc(190.0f + bx, wy - 20.0f, 3.0f, 0.95f); g_line(190.0f + bx, wy - 17.0f, 196.0f + bx - 0.1f * yl_bo, wy - 22.0f + 0.15f * yl_bo, 1.6f, 1.0f);
            break; }
        case 5: {   /* SHAWM: Wai'ao: paragliders off the hill, one for each note: the higher the note, the higher it goes; Turtle Island out to sea */
            static const int8_t HILL[] = {-40, -60, 20, -54, 50, -30, 72, 10, 96, 50, 112, 76, -40, 72};   /* (y - 100): its foot comes right down to the beach line */
            f32 hh[14];
            tw_piece();
            for (i = 0; i < 7; i++) { hh[i * 2] = (f32)HILL[i * 2]; hh[i * 2 + 1] = (f32)HILL[i * 2 + 1] + 100.0f; }
            tw_piece();
            g_disc(200.0f, 40.0f, 10.0f, 0.85f); g_glow(200.0f, 40.0f, 36.0f, 0.3f + 0.2f * yl_lev);
            yl_fa = 0.12f; yl_turtle(170.0f, 130.0f, 0.9f, 1.0f, -0.04f * yl_P(170.0f), 1.2f, 0.8f); yl_fa = 0.08f;
            tw_piece();
            { f32 q[8] = {60.0f, 131.0f, 290.0f, 131.0f, 290.0f, 181.0f, 60.0f, 174.5f}; g_mode(G_PAINT); g_fillv(q, 4, 131.0f, 0.14f, 181.0f, 0.05f); g_mode(G_MAX); }   /* the sea, stopping at the beach line */
            tw_piece();
            for (i = 0; i < 12; i++) { f32 x = 100.0f + 15.0f * (f32)i, y = 140.0f + 3.0f * (f32)(i % 4) * 3.0f; tw_hl(x, x + 8.0f, y, 1.0f, 0.3f + 0.7f * yl_a[i]); }   /* the sun on the water: each note glints in its own place */
            tw_piece();
            tw_hl(60.0f, 240.0f + (f32)G_BASE_X, 130.0f, 1.0f, 0.5f);
            tw_piece();
            { f32 bq[8] = {-40.0f, 176.0f, 290.0f, 172.0f, 290.0f, 250.0f, -40.0f, 250.0f}; (void)bq; tw_wide(172.0f, 180.0f, 1.2f, 0.8f); }   /* the beach */
            tw_piece();
            tw_pfill(hh, 7, 0.1f); g_poly(hh, 6, 0, lw, 1.0f);   /* the hill they run off */
            tw_piece();
            for (i = 0; i < 10; i++) { f32 x = -30.0f + (f32)i * 9.0f, y = 46.0f + (f32)i * 1.0f + 6.0f * (f32)(i > 5) * (f32)(i - 5); tw_l1(x, y, x + 2.0f + 2.0f * sin_turns(t * 0.5f + (f32)i), y - 5.0f, 0.7f); }   /* grass on the top */
            tw_piece();
            for (i = 0; i < 4; i++) { f32 u = fractf(t * 0.15f + (f32)i * 0.25f), x = 250.0f - 150.0f * u; g_arc(x, 160.0f + 18.0f * u - 5.0f * yl_P(x), 10.0f + 10.0f * u + 6.0f * yl_P(x), 0.5f, 0.75f, 1.4f, (0.3f + 0.5f * yl_lev + 0.5f * yl_P(x)) * (1.0f - u)); }   /* waves rolling in */
            tw_piece();
            if (ev && p == 5) tw_emit(46.0f, 44.0f, 12.0f + 2.0f * wind, 70.0f - 55.0f * evp, 6);
            break; }
        case 6: {   /* BAGPIPE: Jiaoxi, close up: we are in the hot spring at night. The water lies still and pale with the
                     * heat, the mountains dark behind; a family arm in arm in the water. Every note lets a cloud of steam roll
                     * up off the water where it sits (low on the left), and the one it falls on laughs; held, the steam keeps
                     * coming. They all turn to it, and sink deeper as it plays */
            f32 py = 128.0f, look = 0.0f, lw2 = 0.0f;
            tw_piece();
            for (i = 0; i < 12; i++) if (yl_a[i] > lw2) { lw2 = yl_a[i]; look = ((f32)i - 5.5f) * (1.0f / 5.5f); }
            tw_piece();
            tw_ease(&yl_sink, yl_lev, 0.8f, dt);
            tw_piece();
            tw_ease(&yl_turn, look * sat(lw2 * 2.0f), 3.0f, dt);
            tw_piece();
            g_disc(186.0f, 30.0f, 7.0f, 0.7f); g_glow(186.0f, 30.0f, 24.0f, 0.25f);
            tw_piece();
            tw_hills(92.0f, 34.0f, 5900U, 0.0f, 0.3f); tw_hills(py, 18.0f, 5920U, 0.0f, 0.5f);
            tw_piece();
            { f32 q[8] = {-40.0f, py, 280.0f, py, 280.0f, 250.0f, -40.0f, 250.0f}; g_mode(G_PAINT); g_fillv(q, 4, py, 0.2f + 0.06f * yl_lev, 240.0f, 0.08f); g_mode(G_MAX); }   /* the pool: milky, still */
            tw_piece();
            for (i = 0; i < 3; i++) tw_hl(-20.0f + 60.0f * (f32)i, 30.0f + 60.0f * (f32)i + 20.0f * sin_turns(t * 0.05f + (f32)i), py + 14.0f + 22.0f * (f32)i, 1.0f, 0.55f);   /* a slow sheen, nothing more */
            tw_piece();
            {   /* a family in the spring together, shoulders out of the water, arms round each other's shoulders; whoever
                 * the note falls on (low on the left, high on the right) laughs and bobs up, a splash off them */
                static const uint8_t BX[5] = {30, 78, 122, 168, 214}, BY[5] = {50, 70, 58, 76, 52}, BS[5] = {18, 23, 16, 25, 18}, BT[5] = {0, 1, 2, 0, 1};
                f32 hx2[5], hy2[5], sc2[5], jy2[5];
                for (i = 0; i < 5; i++) {
                    f32 jo = 0.0f; int n;
                    for (n = (i * 12) / 5; n < ((i + 1) * 12) / 5; n++) jo = maxf(jo, yl_a[n]);
                    sc2[i] = (f32)BS[i] * 0.1f; jy2[i] = jo;
                    hx2[i] = (f32)BX[i] + 2.0f * yl_turn * sc2[i]; hy2[i] = py + (f32)BY[i] - (13.0f - 4.0f * yl_sink) * sc2[i] - 4.0f * jo * sc2[i] + 0.8f * sin_turns(t * 0.2f + (f32)i * 0.37f);
                }
                for (i = 0; i < 5; i++) {   /* shoulders first, the water line across them */
                    f32 x = hx2[i], y = hy2[i], sc = sc2[i], wl = py + (f32)BY[i];
                    f32 sh[12] = {x - 3.5f * sc, y + 5.5f * sc, x - 9.5f * sc, y + 8.5f * sc, x - 12.5f * sc, wl, x + 12.5f * sc, wl, x + 9.5f * sc, y + 8.5f * sc, x + 3.5f * sc, y + 5.5f * sc};
                    tw_shape(sh, 6, 0, 0.55f, 1.1f * sc, 0.9f);   /* round shoulders */
                }
                for (i = 0; i < 4; i++) {   /* arm in arm: each one's arm over the next one's shoulder */
                    f32 x0 = hx2[i] + 9.0f * sc2[i], y0 = hy2[i] + 8.5f * sc2[i], x1 = hx2[i + 1] - 9.0f * sc2[i + 1], y1 = hy2[i + 1] + 8.5f * sc2[i + 1];
                    g_line(x0, y0, x1, y1, 1.4f * sc2[i], 0.85f); g_disc(x1, y1, 1.2f * sc2[i], 0.9f);   /* the hand resting on the shoulder */
                }
                for (i = 0; i < 5; i++) {   /* the faces: content, eyes shut, cheeks pink; the one the note is on laughs out loud */
                    f32 x = hx2[i], y = hy2[i], sc = sc2[i], jo = jy2[i], ex = 1.2f * yl_turn * sc, wl = py + (f32)BY[i];
                    tw_pdisc(x, y, 6.5f * sc, 0.8f); g_ring(x, y, 6.5f * sc, 1.0f * sc, 0.95f);
                    if (BT[i] == 0) { f32 tw3[8] = {x - 6.5f * sc, y - 4.0f * sc, x + 6.5f * sc, y - 4.0f * sc, x + 5.0f * sc, y - 8.5f * sc, x - 5.0f * sc, y - 8.5f * sc}; tw_shape(tw3, 4, 1, 0.9f, 0.9f * sc, 1.0f); }   /* a folded towel on the head */
                    else if (BT[i] == 1) { tw_pell(x, y - 4.0f * sc, 6.6f * sc, 3.2f * sc, 0.35f); tw_pdisc(x + 3.0f * sc, y - 7.5f * sc, 2.6f * sc, 0.35f); }   /* hair up in a bun */
                    else { int f; for (f = -1; f <= 1; f++) g_line(x + (f32)f * 2.0f * sc, y - 6.0f * sc, x + (f32)f * 3.0f * sc, y - 8.5f * sc, 0.9f * sc, 0.6f); }   /* a child's tufts */
                    g_arc(x - 2.4f * sc + ex, y + 0.2f * sc, 1.3f * sc, 0.0f, 0.5f, 0.6f * sc, 0.2f); g_arc(x + 2.4f * sc + ex, y + 0.2f * sc, 1.3f * sc, 0.0f, 0.5f, 0.6f * sc, 0.2f);
                    tw_pell(x - 3.8f * sc, y + 2.2f * sc, 1.4f * sc, 0.9f * sc, 0.95f); tw_pell(x + 3.8f * sc, y + 2.2f * sc, 1.4f * sc, 0.9f * sc, 0.95f);
                    if (jo > 0.15f) tw_pell(x + ex, y + 3.2f * sc, 1.8f * sc, (0.6f + 1.4f * jo) * sc, 0.15f);   /* laughing */
                    else g_arc(x + ex, y + 2.6f * sc, 1.6f * sc, 0.0f, 0.5f, 0.6f * sc, 0.2f);   /* a content smile */
                    g_ellipse(x, wl, 13.5f * sc, 1.8f * sc, 0.8f * sc, 0.5f);   /* the water ringing them */
                    if (jo > 0.05f) { int d; for (d = -1; d <= 1; d += 2) g_arc(x + (f32)d * 10.0f * sc, wl - 2.0f * sc, (3.0f + 5.0f * (1.0f - jo)) * sc, d > 0 ? 0.55f : 0.7f, d > 0 ? 0.8f : 0.95f, 1.0f, jo); }   /* the splash */
                }
            }
            tw_piece();
            for (i = 0; i < 12; i++) if ((held >> i) & 1U && fractf(t * 2.5f + (f32)i * 0.3f) < dt * 2.5f) tw_emit(10.0f + (f32)i * 20.0f, py + 30.0f, 4.0f, -22.0f, 5);   /* held: it keeps rolling up */
            tw_piece();
            if (ev && p == 6) for (k = 0; k < 2 + (int)(course * 2.0f); k++) tw_emit(10.0f + (f32)evs * 20.0f + 6.0f * (f32)k, py + 40.0f - 8.0f * (f32)k, 6.0f * (f32)k - 3.0f, -30.0f - 10.0f * evv, 5);
            tw_piece();
            for (i = 0; i < 6; i++) { f32 h = twh(5420U + (uint32_t)i), u = fractf(t * (0.05f + 0.05f * h) + h), x = -20.0f + 280.0f * h + 16.0f * sin_turns(u + h * 3.0f); g_glow(x, py - 60.0f * u, 14.0f + 20.0f * u, 0.12f * (1.0f - u)); }   /* the steam always there, thin */
            break; }
        default: {   /* ORGAN: Taipingshan: the little forest train rattles round the mountain in painted layers: sky, two
                      * ridges, a forest of solid firs, the track bed. Each note takes it round one more bend: the pitch picks
                      * the car whose riders jump (low at the back, high at the engine) and the low notes puff the most smoke */
            f32 b = maxf(0.0f, yl_bo * 0.12f), sky[8] = {-40.0f, 0.0f, 280.0f, 0.0f, 280.0f, 120.0f, -40.0f, 120.0f};
            tw_piece();
            if (ev && p == 7) { yl_tpt += 22.0f; yl_car[(int)(evp * 3.99f)] = 1.0f; tw_emit(yl_tp + 6.0f, 150.0f + 18.0f * sin_turns(yl_tp * (1.0f / 160.0f)), -14.0f, -28.0f, 2 + (int)((1.0f - evp) * 4.0f)); }
            tw_piece();
            tw_ease(&yl_tp, yl_tpt, 3.0f, dt);
            tw_piece();
            if (yl_tp > 300.0f) { yl_tp -= 330.0f; yl_tpt -= 330.0f; }
            tw_piece();
            for (k = 0; k < 4; k++) yl_car[k] = maxf(0.0f, yl_car[k] - dt * 2.5f);
            (void)sky;
            tw_piece();
            g_disc(52.0f, 34.0f, 9.0f, 0.7f); g_glow(52.0f, 34.0f, 26.0f, 0.2f + 0.2f * yl_lev);
            tw_piece();
            for (r = 0; r < 2; r++)   /* two ridges, far pale and near darker-solid; each a row of upright strips */
                for (k = 0; k < 9; k++) {
                    f32 x0 = -40.0f + (f32)k * 40.0f, x1 = x0 + 40.0f, y0, y1, q[8];
                    y0 = (r ? 104.0f : 76.0f) + 22.0f * absf(sin_turns(x0 * (1.0f / 260.0f) + 0.3f * (f32)r)) + 8.0f * twh(5530U + (uint32_t)(k + r * 9)) - 5.0f * yl_P(x0);
                    y1 = (r ? 104.0f : 76.0f) + 22.0f * absf(sin_turns(x1 * (1.0f / 260.0f) + 0.3f * (f32)r)) + 8.0f * twh(5531U + (uint32_t)(k + r * 9)) - 5.0f * yl_P(x1);
                    q[0] = x0; q[1] = y0; q[2] = x1; q[3] = y1; q[4] = x1; q[5] = 240.0f; q[6] = x0; q[7] = 240.0f;
                    tw_l1(x0, y0, x1, y1, r ? 0.6f : 0.35f);
                }
            tw_piece();
            for (i = 0; i < 14; i++) {   /* the forest: solid firs, the trees nearest the note shake */
                f32 x = (f32)i * 18.0f + 6.0f * twh(5500U + (uint32_t)i), y = 168.0f - 22.0f * twh(5510U + (uint32_t)i), h = 30.0f + 18.0f * twh(5520U + (uint32_t)i), sh = 3.0f * yl_a[(i * 12) / 14];
                for (k = 0; k < 3; k++) {
                    f32 yy = y - h * (0.25f + 0.25f * (f32)k), wd = h * (0.34f - 0.08f * (f32)k), tri[6] = {x + sh * (f32)(k + 1) * 0.5f, yy - h * 0.34f, x - wd, yy, x + wd, yy};
                    tw_pfill(tri, 3, 0.08f + 0.3f * yl_a[(i * 12) / 14]); g_poly(tri, 3, 1, 0.9f, 0.55f + 0.4f * yl_a[(i * 12) / 14]);
                }
                tw_vl(x, y - h * 0.25f, y + 4.0f, 1.0f, 0.4f);
            }
            tw_piece();
            {   /* the track bed, the rails and ties, then the train: engine and three open cars */
                f32 tr[34];
                for (k = 0; k <= 16; k++) { f32 x = -40.0f + (f32)k * 20.0f; tr[k * 2] = x; tr[k * 2 + 1] = 176.0f + 18.0f * sin_turns(x * (1.0f / 160.0f)); }
                for (k = 0; k < 16; k++) { f32 q[8] = {tr[k * 2], tr[k * 2 + 1], tr[k * 2 + 2], tr[k * 2 + 3], tr[k * 2 + 2], 250.0f, tr[k * 2], 250.0f}; tw_pfill(q, 4, 0.06f); }
                for (k = 0; k < 46; k++) { f32 x = -40.0f + (f32)k * 7.0f, y = 176.0f + 18.0f * sin_turns(x * (1.0f / 160.0f)); tw_l1(x, y + 1.0f, x + 2.0f, y + 4.0f, 0.5f); }   /* the sleepers */
                g_poly(tr, 17, 0, lw, 0.9f);
                for (k = 0; k < 4; k++) {
                    f32 x = yl_tp - (f32)k * 28.0f, y = 176.0f + 18.0f * sin_turns(x * (1.0f / 160.0f)) - 3.0f - b * (1.0f + 0.4f * (f32)k) * absf(sin_turns(t * 6.0f + (f32)k * 0.3f)), jm = yl_car[3 - k] * 10.0f;
                    tw_prect(x - 11.0f, y - (k ? 9.0f : 14.0f), 22.0f, k ? 7.0f : 12.0f, k ? 0.62f : 0.85f);   /* the body, solid */
                    g_rect(x - 12.0f, y - 2.0f, 24.0f, 1.8f, 1.0f); g_disc(x - 6.0f, y + 1.0f, 2.6f, 1.0f); g_disc(x + 6.0f, y + 1.0f, 2.6f, 1.0f);
                    if (k) {   /* riders, the pitch's car hops them up */
                        tw_pdisc(x - 4.5f, y - 12.0f - b * 0.5f - jm, 2.6f, 0.95f); tw_pdisc(x + 4.5f, y - 13.0f - b * 0.7f - jm * 0.8f, 2.6f, 0.95f);
                        if (jm > 1.0f) { tw_l1(x - 4.5f, y - 10.0f - jm, x - 8.0f, y - 15.0f - jm, 0.9f); tw_l1(x + 4.5f, y - 11.0f - jm, x + 8.0f, y - 16.0f - jm, 0.9f); }   /* arms up */
                    } else {   /* the engine: dark cab window, its stack */
                        tw_prect(x - 8.0f, y - 12.0f, 7.0f, 5.0f, 0.2f);
                        tw_prect(x + 4.0f, y - 20.0f - jm * 0.3f, 4.0f, 7.0f, 0.9f);
                        if (held && fractf(t * 4.0f) < dt * 4.0f) tw_emit(x + 6.0f, y - 22.0f, -10.0f, -20.0f, 2);
                    }
                }
            }
            break; }
        }
        g_origin(0.0f, 0.0f);
    }
    g_veil(1.0f);
    tw_parts(dt, t);
}

/* =========================================================================================================
 * 新竹 HSINCHU (on TILT, the drum machine). A wafer: every drum is a set of chips on it.
 *   K1 TUNE   the wafer bigger or smaller      K2 DECAY  how long a chip glows
 *   K3 BOUNCE how far a chip jumps             K4 BITS   coarser chips
 * ========================================================================================================= */
static f32 hc_gl[12], hc_hop[12], hc_hopv[12], hc_kick, hc_kickv, hc_scan, hc_sheen, hc_ring[3], hc_idle, hc_bt, hc_flash, hc_R, hc_arm, hc_armv;
static uint32_t hc_ser[NVOICE];
static int hc_ri, hc_bx, hc_by;

/* HSINCHU's eight kits play with the windy city's pieces: the wafer and its dies, the fab, the wafer cassette, the
 * rice noodles drying on their racks in the 九降風 wind. The wafer up close, tipped, stacked twelve high, zoomed in
 * till a die fills the frame; or small as a sun over the noodle racks, or over the fab working all night. */
enum { HS_CELL, HS_RAD, HS_SHEEN, HS_SCAN, HS_ETCH, HS_DEFECT, HS_PROBE, HS_WIND, HS_TILT, HS_NIGHT, HS_STACK, HS_FAB, HS_NOOD, HS_CX, HS_CY, HS_NS };
static int16_t HSS[8][HS_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*           cell   rad    sheen scan  etch  defect probe wind  tilt  night stack fab   nood  cx      cy */
    /* CHIP: big dies, the wafer held up to look at */
    /* CHIP   */ {800,  100,  0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 12000, 12200},
    /* CLEAN: in the clean room it lies flat in the tool, light sliding over it */
    /* CLEAN  */ {0,  100,  250, 0, 0, 0, 0, -60, 65, 0, 0, 0, 0, 12000, 12200},
    /* WAFER: twelve of them stacked in their cassette, edge on, one lit per note */
    /* WAFER  */ {0,  100,  50, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0, 12000, 12200},
    /* LASER: tipped back under the scanner */
    /* LASER  */ {0,  85, 0, 100, 0, 0, 0, 0, 55, 0, 0, 0, 0, 12000, 13600},
    /* ETCH: so close the wafer runs off every edge, rings going out across it */
    /* ETCH   */ {0,  185, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0, 12000, 13200},
    /* DEFECT: under the microscope: a handful of dies fill the frame, a bad one flickering */
    /* DEFECT */ {5800, 190,  0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 12000, 12000},
    /* PROBE: the fab, big, every floor lit for the night shift; the wafer a moon over it */
    /* PROBE  */ {400,  36, 0, 0, 0, 0, 100, 0, 0, 100, 0, 100, 0, 18600, 4600},
    /* WIND: the 九降風: rack after rack of rice noodles blowing out sideways, the wafer a sun over them */
    /* WIND   */ {0,  30,  0, 0, 0, 0, 0, 300, 0, 0, 0, 0, 100, 5000, 4000},
};
static f32 hs_st[HS_NS], hs_wt;
SMALL void tw_hsinchu_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, tune = vis->k[0], decay = vis->k[1], bounce = vis->k[2], bits = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), cx, cy, kt, R, c, fall = 1.0f / (0.12f + 1.3f * decay), sy;
    int i, ix, iy, n;

    if (vis->fresh) {
        for (i = 0; i < 12; i++) hc_gl[i] = hc_hop[i] = hc_hopv[i] = 0.0f;
        for (i = 0; i < 3; i++) hc_ring[i] = 9.0f;
        for (i = 0; i < NVOICE; i++) hc_ser[i] = vis->v[i].serial;
        hc_kick = hc_kickv = 0.0f; hc_idle = 0.8f; hc_bt = 0.0f; hc_flash = 0.0f; hc_R = 62.0f + 36.0f * tune; hc_arm = hc_armv = 0.0f;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != hc_ser[i]) {
            hc_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                int d = vis->v[i].note % 12;
                f32 hard = tw_vel(&vis->v[i]);
                hc_gl[d] = 1.0f;
                hc_hopv[d] -= (18.0f + 80.0f * bounce) * (0.5f + 0.5f * hard);
                hc_idle = 3.0f; hc_armv += 5.0f * hard;
                if (d == 0) hc_kickv += 70.0f * hard;
                if (d == 2 || d == 3) hc_flash = 1.0f;
                if (d == 11 || d == 10) { hc_ring[hc_ri] = 0.0f; hc_ri = (hc_ri + 1) % 3; }
            }
        }
    tw_style(hs_st, HSS[vis->algo & 7], HS_NS, vis);
    cx = hs_st[HS_CX]; cy = hs_st[HS_CY];
    hc_idle -= dt;
    if (hc_idle <= 0.0f) {                       /* quiet: the tester finds one chip to look at (PROBE: it never stops) */
        hc_idle = lerpf(1.4f + 2.4f * rng_f(vis->rng), 0.3f + 0.3f * rng_f(vis->rng), sat(hs_st[HS_PROBE]));
        hc_bx = (int)(rng_s(vis->rng) * 4.5f); hc_by = (int)(rng_s(vis->rng) * 4.5f); hc_bt = 1.0f;
    }
    tw_ease(&hc_R, 62.0f + 36.0f * tune, 6.0f, dt);
    spring_z(&hc_kick, &hc_kickv, 0.0f, 16.0f, 0.3f, dt);
    spring_z(&hc_arm, &hc_armv, 0.0f, 7.0f, 0.4f, dt);
    for (i = 0; i < 12; i++) {
        hc_gl[i] = maxf(0.0f, hc_gl[i] - dt * fall);
        spring_z(&hc_hop[i], &hc_hopv[i], 0.0f, 17.0f, 0.28f, dt);
    }
    hc_scan = fractf(hc_scan + dt * (0.1f + 0.35f * lev) * (1.0f + 4.0f * hs_st[HS_SCAN]));
    hc_sheen = fractf(hc_sheen + dt * (0.07f + 0.2f * lev) * (1.0f + 0.6f * hs_st[HS_SHEEN]));
    hc_flash = maxf(0.0f, hc_flash - dt * 5.0f);
    hc_bt = maxf(0.0f, hc_bt - dt * (0.9f + 2.0f * hs_st[HS_PROBE]));
    R = (hc_R + hc_kick) * hs_st[HS_RAD];
    c = maxf(5.0f, 9.0f + 4.0f * (f32)(int)(bits * 4.99f) + (f32)(int)(hs_st[HS_CELL] + (hs_st[HS_CELL] < 0.0f ? -0.5f : 0.5f)));

    /* the wind city: wind across the whole picture, the fab along the bottom */
    hs_wt += dt * (1.0f + 1.2f * hs_st[HS_WIND]);
    for (i = 0; i < 9 + (int)(10.0f * maxf(0.0f, hs_st[HS_WIND])); i++) {
        f32 h = twh(700U + (uint32_t)i), y = 22.0f + twh(720U + (uint32_t)i) * 196.0f, x = 270.0f - fractf(h + hs_wt * (0.22f + 0.25f * h)) * 330.0f, len = (12.0f + 26.0f * h) * (1.0f + 0.4f * hs_st[HS_WIND]);
        tw_l1(x, y, x + len, y - 1.5f * sin_turns(t * 0.2f + h), 0.2f * sat(1.0f + 0.5f * hs_st[HS_WIND]));
    }
    g_dim(1.0f - hs_st[HS_NOOD]);   /* (WIND: out among the noodle racks, no fab) */
    tw_wide(234.0f, 234.0f, 1.0f, 0.35f);
    tw_vl(14.0f, 234.0f, 214.0f, 1.0f, 0.4f); tw_hl(14.0f, 226.0f, 214.0f, 1.2f, 0.5f); tw_vl(226.0f, 214.0f, 234.0f, 1.0f, 0.4f);
    for (i = 0; i < 20; i++) tw_vl(20.0f + (f32)i * 10.6f, 218.0f, 232.0f, 1.0f, 0.1f + 0.3f * hc_gl[i % 12]);
    tw_vl(30.0f, 214.0f, 206.0f, 1.0f, 0.4f); tw_hl(30.0f, 70.0f, 206.0f, 1.0f, 0.4f); tw_vl(70.0f, 206.0f, 214.0f, 1.0f, 0.4f);
    g_dim(1.0f);

    if (hs_st[HS_FAB] > 0.02f) {         /* PROBE: the fab itself, big, floor on floor lit, the tester's light running along */
        f32 fq = hs_st[HS_FAB], top = 96.0f;
        int r, k;
        { f32 d0 = g_dim_now(); g_dim(d0 * fq); tw_prect(10.0f, top, 220.0f, 234.0f - top, 0.03f); g_dim(d0); }
        tw_hl(10.0f, 230.0f, top, 1.6f, 0.8f * fq); tw_vl(10.0f, top, 234.0f, 1.4f, 0.7f * fq); tw_vl(230.0f, top, 234.0f, 1.4f, 0.7f * fq);
        tw_vl(60.0f, top, top - 16.0f, 1.2f, 0.6f * fq); tw_hl(60.0f, 120.0f, top - 16.0f, 1.2f, 0.6f * fq); tw_vl(120.0f, top - 16.0f, top, 1.2f, 0.6f * fq);
        for (k = 0; k < 3; k++) { f32 x = 150.0f + (f32)k * 18.0f; tw_vl(x, top, top - 26.0f, 3.0f, 0.5f * fq); g_ring(x, top - 30.0f - 6.0f * fractf(t * 0.3f + (f32)k * 0.3f), 2.0f + 3.0f * fractf(t * 0.3f + (f32)k * 0.3f), 1.0f, 0.4f * fq * (1.0f - fractf(t * 0.3f + (f32)k * 0.3f))); }
        for (r = 0; r < 6; r++)
            for (k = 0; k < 12; k++) {
                f32 x = 18.0f + (f32)k * 17.6f, y = top + 10.0f + (f32)r * 21.0f, run = sat(1.0f - absf(fractf(t * 0.18f + (f32)r * 0.13f) * 14.0f - 1.0f - (f32)k) * 0.7f);
                f32 a = fq * minf(1.0f, 0.12f + 0.25f * twh(780U + (uint32_t)(r * 12 + k)) * (0.6f + 0.4f * sin_turns(t * 0.1f + (f32)(r + k) * 0.37f)) + 0.85f * hc_gl[k] + 0.5f * run);
                tw_prect(x, y, 11.0f, 12.0f, a);
            }
    }
    if (hs_st[HS_NOOD] > 0.02f) {        /* WIND: rice noodles drying on racks in the 九降風, blown out sideways */
        f32 nq = hs_st[HS_NOOD];
        int r, k, m;
        for (r = 0; r < 3; r++) {
            f32 y = 92.0f + (f32)r * 46.0f, x0 = 8.0f + (f32)r * 10.0f;
            tw_hl(x0, 232.0f, y, 2.0f, 0.75f * nq);
            for (k = 0; k < 2; k++) g_line(x0 + 10.0f + (f32)k * 200.0f, y, x0 + 10.0f + (f32)k * 200.0f + 4.0f, y + 44.0f, 1.4f, 0.5f * nq);
            for (k = 0; k < 26; k++) {           /* each hank of noodles: fine strands, the wind bending them */
                f32 hx = x0 + 6.0f + (f32)k * 8.4f, gust = (0.55f + 0.45f * sin_turns(t * 0.21f - (f32)k * 0.04f - (f32)r * 0.1f)) * (0.6f + 0.4f * maxf(0.0f, hs_st[HS_WIND] - 2.0f)) + 0.15f * lev;
                f32 sw = 2.0f * sin_turns(t * 0.9f + (f32)k * 0.37f + (f32)r), xy[10];
                for (m = 0; m < 5; m++) { f32 u = (f32)m / 4.0f; xy[m * 2] = hx + 10.0f - (u * u * 26.0f * gust) + sw * u;   /* (blown the way the wind goes, right to left) */ xy[m * 2 + 1] = y + u * (34.0f - 16.0f * gust * u); }
                g_poly(xy, 5, 0, 1.1f, nq * (0.5f + 0.4f * hc_gl[k % 12]));
                xy[0] += 2.0f; for (m = 1; m < 5; m++) xy[m * 2] += 2.0f - (f32)m * 0.6f;
                g_poly(xy, 5, 0, 0.9f, nq * 0.35f);
            }
        }
    }
    if (hs_st[HS_STACK] < 0.97f) {
    g_dim(1.0f - hs_st[HS_STACK]);
    /* the wafer; CLEAN, LASER: it tips back and lies flat, seen at an angle */
    kt = 1.0f - 0.62f * hs_st[HS_TILT]; cy += 30.0f * hs_st[HS_TILT];
    g_mode(G_PAINT); g_ellipse(cx, cy, R + 3.0f, (R + 3.0f) * kt, 0.0f, 0.0f); g_ellipse(cx, cy, R, R * kt, 0.0f, 0.035f); g_mode(G_MAX);
    n = (int)(R / c) + 1;
    for (iy = -n; iy <= n; iy++)
        for (ix = -n; ix <= n; ix++) {
            f32 ex = (absf((f32)ix) + 0.5f) * c, ey = (absf((f32)iy) + 0.5f) * c, u, sv, g, a, x, y, s = c - 2.0f;
            int d;
            if (ex * ex + ey * ey > (R - 1.5f) * (R - 1.5f)) continue;
            d = (int)(twh((uint32_t)(ix + 40) * 73U + (uint32_t)(iy + 40) * 151U) * 11.99f);
            g = hc_gl[d];
            u = ((f32)ix + (f32)iy) * c / (4.0f * R) + 0.5f;
            sv = sat(1.0f - absf(u - (hc_sheen * 1.6f - 0.3f)) * 6.0f) * 0.2f;
            sv *= 1.0f + hs_st[HS_SHEEN];
            a = 0.07f + sv + 0.85f * g;
            if (hs_st[HS_ETCH] > 0.02f) {        /* ETCH: rings of it going out from the middle */
                f32 dd = sqrtfx(ex * ex + ey * ey) / R;
                a += hs_st[HS_ETCH] * 0.55f * sat(1.0f - absf(dd - fractf(t * 0.35f)) * 7.0f);
            }
            if (hs_st[HS_DEFECT] > 0.02f && twh((uint32_t)(ix + 40) * 31U + (uint32_t)(iy + 40) * 17U + (uint32_t)(t * 1.5f) * 977U) < 0.13f * hs_st[HS_DEFECT])
                a = maxf(a, 0.9f * (0.5f + 0.5f * sin_turns(t * 4.0f)));   /* DEFECT: bad dies light up and go */
            if (hc_bt > 0.0f && ix == hc_bx && iy == hc_by) a = maxf(a, hc_bt * (0.5f + 0.5f * sin_turns(t * 3.0f)));
            x = cx + (f32)ix * c - s * 0.5f; y = cy + ((f32)iy * c - s * 0.5f) * kt + hc_hop[d] * (0.4f + 0.6f * g);
            tw_prect(x, y, s, s * kt, sat(a));
            if (s > 36.0f) {                     /* DEFECT: under the microscope each die shows its wiring */
                int w;
                for (w = 1; w < 8; w++) {
                    f32 q = (f32)w / 8.0f, hh = twh((uint32_t)(ix * 7 + iy * 13 + w) * 97U);
                    tw_hl(x + s * 0.08f, x + s * (0.3f + 0.6f * hh), y + s * q * kt, 0.8f, 0.25f + 0.4f * g);
                    tw_vl(x + s * q, y + s * 0.1f * kt, y + s * (0.2f + 0.5f * hh) * kt, 0.8f, 0.2f + 0.3f * g);
                }
                g_rect(x + s * 0.62f, y + s * 0.6f * kt, s * 0.26f, s * 0.26f * kt, 0.3f + 0.5f * g);
                tw_hl(x, x + s, y, 1.0f, 0.5f); tw_vl(x, y, y + s * kt, 1.0f, 0.5f);
            }
            if (g > 0.05f && s >= 9.0f) {        /* a lit chip shows what is on it */
                tw_prect(x + s * 0.25f, y + s * 0.25f * kt, s * 0.5f, s * 0.5f * kt, sat(a) * 0.35f);
            }
        }
    g_ellipse(cx, cy, R, R * kt, 1.5f, 0.6f + 0.4f * sat(absf(hc_kick) * 0.3f));
    {   /* the notch every real wafer has at its edge, to line it up: a small V cut in, not a hole */
        f32 ny = cy + R * kt, nq[6] = {cx - 3.5f, ny + 1.5f, cx + 3.5f, ny + 1.5f, cx, ny - 4.0f * kt};
        tw_pfill(nq, 3, 0.0f); 
        g_line(cx - 3.2f, ny + 0.3f, cx, ny - 4.0f * kt, 1.1f, 0.6f); g_line(cx + 3.2f, ny + 0.3f, cx, ny - 4.0f * kt, 1.1f, 0.6f);
    }
    /* the scan line going down it; the snare is a flash of the whole line */
    sy = cy - R * kt + 2.0f * R * kt * hc_scan;
    {
        f32 dy2 = (sy - cy) / kt, hw = sqrtfx(maxf(0.0f, R * R - dy2 * dy2));
        tw_hl(cx - hw, cx + hw, sy, 1.0f + 1.0f * hs_st[HS_SCAN], minf(1.0f, 0.25f + 0.7f * hc_flash + 0.6f * hs_st[HS_SCAN]));
        g_glow(cx, sy, hw * 0.9f, 0.25f * hc_flash + 0.2f * hs_st[HS_SCAN]);
        if (hs_st[HS_SCAN] > 0.02f) {    /* LASER: the scanner head above, throwing its fan of light down onto the line */
            f32 hx = cx + 60.0f * sin_turns(t * 0.13f), hq = hs_st[HS_SCAN];
            { f32 d0 = g_dim_now(); g_dim(d0 * hq); tw_prect(hx - 22.0f, 6.0f, 44.0f, 16.0f, 0.12f); g_dim(d0); }
            tw_hl(hx - 22.0f, hx + 22.0f, 6.0f, 1.2f, 0.7f * hq); tw_hl(hx - 22.0f, hx + 22.0f, 22.0f, 1.2f, 0.7f * hq);
            tw_vl(hx - 22.0f, 6.0f, 22.0f, 1.2f, 0.7f * hq); tw_vl(hx + 22.0f, 6.0f, 22.0f, 1.2f, 0.7f * hq);
            { f32 q[6] = {hx - 3.0f, 22.0f, cx - hw, sy, cx + hw, sy}; g_fillv(q, 3, 22.0f, 0.35f * hq, sy, 0.08f * hq); }
            tw_l1(hx, 22.0f, cx - hw, sy, 0.6f * hq); tw_l1(hx, 22.0f, cx + hw, sy, 0.6f * hq);
        }
    }
    for (i = 0; i < 3; i++)
        if (hc_ring[i] < 1.0f) {
            g_ring(cx, cy, R + 4.0f + 90.0f * ease_out(hc_ring[i]), 1.5f, 0.8f * (1.0f - hc_ring[i]));
            hc_ring[i] += dt / (0.5f + 1.4f * decay);
        }
    g_dim(1.0f);
    }
    if (hs_st[HS_STACK] > 0.02f) {       /* WAFER: twelve wafers in their cassette, edge on, one per drum */
        f32 sq = hs_st[HS_STACK];
        tw_vl(40.0f, 34.0f, 214.0f, 1.6f, 0.6f * sq); tw_vl(200.0f, 34.0f, 214.0f, 1.6f, 0.6f * sq);
        tw_hl(40.0f, 200.0f, 214.0f, 1.6f, 0.6f * sq); tw_hl(78.0f, 162.0f, 26.0f, 2.4f, 0.6f * sq);
        tw_vl(78.0f, 26.0f, 34.0f, 1.4f, 0.5f * sq); tw_vl(162.0f, 26.0f, 34.0f, 1.4f, 0.5f * sq); tw_hl(40.0f, 200.0f, 34.0f, 1.2f, 0.5f * sq);
        for (i = 0; i < 12; i++) {
            f32 y = 48.0f + (f32)i * 14.5f + hc_hop[i] * 0.3f, g = hc_gl[i], sh = sat(1.0f - absf(fractf(hc_sheen) * 14.0f - 1.0f - (f32)i) * 0.6f) * 0.3f, slide = 22.0f * g;
            { f32 d0 = g_dim_now(); g_dim(d0 * sq); tw_pell(120.0f + slide, y, 72.0f, 5.5f, 0.06f + 0.6f * g + sh); g_dim(d0); }
            g_ellipse(120.0f + slide, y, 72.0f, 5.5f, 1.1f, (0.55f + 0.45f * g) * sq);
            tw_hl(42.0f, 50.0f, y + 2.0f, 1.0f, 0.4f * sq); tw_hl(190.0f, 198.0f, y + 2.0f, 1.0f, 0.4f * sq);
        }
    }
}

/* =========================================================================================================
 * 阿里山 ALISHAN (on ORBIT, the wide pad). Sunrise over the sea of cloud, from between the cypresses.
 *   K1 SWEEP    the sun comes up                 K2 SPIN    the clouds and the rays move faster
 *   K3 SHIMMER  stars still out, glitter         K4 GRAVITY the cloud sea sags in the middle
 * ========================================================================================================= */
static f32 al_sun, al_spin, al_cl, al_ring[4], al_idle, al_trx, al_grav;
static uint32_t al_ser[NVOICE];
static int al_ri, al_train;
static f32 al_px[20], al_py[20], al_pv[20], al_pl[20], al_pt, al_zu;

/* ALISHAN's eight sounds re-make the same morning: where the sun is, how high the cloud sea, the wind, the trees */
enum { AL_LIFT, AL_SIZE, AL_SUNA, AL_RAYS, AL_STARS, AL_CY, AL_CR, AL_CS, AL_SWAY, AL_RING, AL_GIANT, AL_TRAIN, AL_SX, AL_FOG, AL_PETAL, AL_BAND, AL_TREEA, AL_ZIG, AL_FOREST, AL_SWIRL, AL_NS };
static int16_t ALS[8][AL_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*           lift   size  suna  rays  stars cloudy cloudr cspd  sway  ring  giant train  sx    fog   petal band  treea zig   forest swirl */
    /* MIST: the fog comes up the valley and swallows the forest; the sun is a pale coin */
    /* MIST   */ { 15, 80, 30, 0, 0, -7000, 145, 35, 60, 60, 0, 0, 15000, 100, 0, 0, 55, 0, 0, 0},
    /* CLOUDSEA: high above a flat white sea, the far ranges are islands */
    /* CLOUD  */ { 35, 85,100, 80, 30, -2400, 100, 70, 80, 100, 0, 0, 9600, 0, 0, 0, 100, 0, 0, 0},
    /* TRAIN: the forest railway's famous zigzag: the little train climbs the switchbacks, forward, back, forward */
    /* TRAIN  */ { 45, 42, 70, 20, 20, 7000, 85, 100, 80, 50, 0, 0, 19600, 0, 0, 0, 0, 100, 0, 0},
    /* LEAF: cherry season: the petals go round and round the sun in a great slow whirl */
    /* LEAF   */ { 25, 90, 90, 30, 0, 2400, 80, 120, 200, 100, 0, 0, 12000, 0, 0, 0, 80, 0, 0, 100},
    /* BELL: the forest: a whole row of the old red cypresses, tall and short, the sun low between them */
    /* BELL   */ {-20, 60, 80, 20, 40, 4000, 100, 50, 60, 90, 0, 0, 12600, 0, 0, 0, 0, 0, 100, 0},
    /* BIRDS: sunset, the sun drops to the west and the sky goes in bands */
    /* BIRDS  */ {-5, 125,100, 50, 50, 400, 70, 140, 130, 100, 0, 0, 20400, 0, 0, 100, 100, 0, 0, 0},
    /* SUNRISE: it breaks right over Yushan's peak, rays everywhere */
    /* SUNRISE*/ { 5, 145,100, 200, 10, 800, 100, 100, 100, 130, 0, 0, 12600, 0, 0, 35, 100, 0, 0, 0},
    /* GIANT: the old sacred tree stands over everything */
    /* GIANT  */ { 30, 50, 80, 30, 60, 1000, 100, 80, 50, 60, 100, 0, 17600, 0, 0, 0, 100, 0, 0, 0},
};
static f32 al_st[AL_NS], al_wsx, al_wsy, al_wr0;
static SMALL f32 al_wave(f32 x, f32 y)   /* how hard the light of a struck note is passing this spot right now: every note is a wave of light out of the sun, over the clouds and through the trees */
{
    f32 dx = x - al_wsx, dy = y - al_wsy, d = sqrtfx(dx * dx + dy * dy), w = 0.0f;
    int i;
    for (i = 0; i < 4; i++)
        if (al_ring[i] < 1.0f) { f32 R = al_wr0 + 180.0f * al_st[AL_RING] * ease_out(al_ring[i]), q = 1.0f - absf(d - R) * (1.0f / 18.0f); if (q > 0.0f) w += q * (1.0f - al_ring[i]); }
    return minf(w, 1.0f);
}
static SMALL void al_cypress(f32 x, f32 top, f32 base, f32 lean, f32 a, f32 wide, f32 step)
{
    f32 y;
    int j = 0;
    g_line(x, base, x + lean, top, 2.2f * wide, a);
    for (y = top + 6.0f; y < base - 8.0f; y += step, j++) {
        f32 u = (y - top) / (base - top), hw = (4.0f + 22.0f * u) * wide, xx = x + lean * (1.0f - u), d = 3.0f + 5.0f * u + (f32)(j & 1) * 1.5f;
        g_line(xx, y, xx - hw * 0.55f, y + d * 0.4f, 1.3f, a * 0.9f); g_line(xx - hw * 0.55f, y + d * 0.4f, xx - hw, y + d * 1.3f, 1.1f, a * 0.8f);
        g_line(xx, y, xx + hw * 0.55f, y + d * 0.4f, 1.3f, a * 0.9f); g_line(xx + hw * 0.55f, y + d * 0.4f, xx + hw, y + d * 1.3f, 1.1f, a * 0.8f);
    }
}

SMALL void tw_alishan_draw(const Vis *vis)
{
    static const f32 FAR[] = {-2, 152, 22, 140, 48, 148, 76, 128, 98, 140, 126, 116, 150, 136, 176, 128, 206, 146, 242, 134};
    static const f32 FG[] = {-2, 232, 50, 225, 110, 229, 170, 222, 242, 228};
    f32 dt = vis->dt, t = vis->t, sweep = vis->k[0], spin = vis->k[1], shim = vis->k[2], grav = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), sx, sy, r;
    int i, row;

    if (vis->fresh) {
        for (i = 0; i < 4; i++) al_ring[i] = 9.0f;
        for (i = 0; i < NVOICE; i++) al_ser[i] = vis->v[i].serial;
        al_sun = sweep; al_grav = grav; al_idle = 0.6f; al_train = 0;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != al_ser[i]) {
            al_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) { al_ring[al_ri] = 0.0f; al_ri = (al_ri + 1) % 4; al_idle = 3.0f; }
        }
    al_idle -= dt;
    if (al_idle <= 0.0f) { al_idle = 5.0f + 4.0f * rng_f(vis->rng); if (!al_train) { al_train = 1; al_trx = 262.0f; } }   /* quiet: the forest train goes by */
    tw_style(al_st, ALS[vis->algo & 7], AL_NS, vis);
    tw_ease(&al_sun, sweep, 2.5f, dt);
    tw_ease(&al_grav, grav, 3.0f, dt);
    al_spin += dt * (0.015f + 0.22f * spin + 0.12f * lev);
    al_cl += dt * (0.25f + 2.2f * spin + 0.8f * lev) * al_st[AL_CS];
    sx = al_st[AL_SX];
    sy = 150.0f - 76.0f * smooth01(sat(al_sun + al_st[AL_LIFT])) + 22.0f * minf(0.0f, al_sun + al_st[AL_LIFT]); r = (12.0f + 11.0f * al_sun + 2.0f * lev) * al_st[AL_SIZE];

    if (al_st[AL_BAND] > 0.02f)   /* dusk / before-dawn: the sky lies in long bands over the ranges */
        for (i = 0; i < 13; i++) { f32 u = (f32)i / 18.0f; g_rect(-(f32)G_BASE_X, 135.7f - (f32)i * 4.5f, 240.0f + 2.0f * (f32)G_BASE_X, 4.6f, al_st[AL_BAND] * 0.32f * (1.0f - u) * (1.0f - u)); }   /* (bands as rects: the same light, a third of the work) */
    tw_stars(6 + (int)(shim * 44.0f), 4001U, 118.0f, t * (1.0f + 3.0f * shim), minf(1.0f, 0.6f * (1.0f - 0.5f * al_sun) * al_st[AL_STARS]));
    /* the sun: its own rays turning, a long one for every note held, a ring for every note struck */
    for (i = 0; i < 18; i++) {
        f32 a = (f32)i / 18.0f + al_spin, l = r + 5.0f + (6.0f + 12.0f * al_sun) * al_st[AL_RAYS] * (0.6f + 0.4f * sin_turns(al_spin * 3.0f + (f32)i * 0.31f));
        tw_l1(sx + cos_turns(a) * (r + 3.0f), sy + sin_turns(a) * (r + 3.0f), sx + cos_turns(a) * l, sy + sin_turns(a) * l, 0.4f * al_st[AL_SUNA]);
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].env > 0.02f) {
            f32 a = -0.03f - 0.44f * tw_pf(vis->v[i].pitch), e = sat(vis->v[i].env), l = 55.0f + 115.0f * e;
            g_beam(sx + cos_turns(a) * r, sy + sin_turns(a) * r, sx + cos_turns(a) * l, sy + sin_turns(a) * l, 2.0f, 8.0f, 0.7f * e, 0.0f, 0.0f);
        }
    al_wsx = sx; al_wsy = sy; al_wr0 = r + 4.0f;
    for (i = 0; i < 4; i++)
        if (al_ring[i] < 1.0f) g_ring(sx, sy, al_wr0 + 180.0f * al_st[AL_RING] * ease_out(al_ring[i]), 1.2f, 0.6f * (1.0f - al_ring[i]) * (1.0f - al_ring[i]));
    g_glow(sx, sy, minf(r * 3.2f, 72.0f), (0.3f + 0.4f * lev) * al_st[AL_SUNA]);
    { f32 d0 = g_dim_now(); g_dim(d0 * al_st[AL_SUNA]); tw_pdisc(sx, sy, r, 0.72f + 0.28f * lev); g_dim(d0); }
    g_ring(sx, sy, r, 1.2f, al_st[AL_SUNA]);
    /* Yushan and the far ranges */
    tw_land(FAR, 10, minf(240.0f, 167.0f + al_st[AL_CY]), 0.03f);   /* (the sea of cloud paints over everything below its first row) */
    g_poly(FAR, 10, 0, 1.2f, 0.5f);
    /* the sea of cloud: rows of it, each going its own speed, sagging in the middle with GRAVITY */
    for (row = 0; row < 3; row++) {   /* (three rows, bigger: four was still the heaviest thing on the mountain) */
        f32 fr = (f32)row, R = (17.0f + 8.0f * fr) * al_st[AL_CR], W = R * 1.6f, y0 = 166.0f + fr * 22.0f + al_st[AL_CY] * (1.0f - 0.15f * fr), sc = fractf(al_cl * (0.02f + 0.012f * fr) + fr * 0.37f) * W, shade = 0.03f + 0.016f * fr;
        int b, nb = (int)(260.0f / W) + 3;
        f32 bot = row < 2 ? 166.0f + (fr + 1.0f) * 22.0f + al_st[AL_CY] * (1.0f - 0.15f * (fr + 1.0f)) + maxf(0.0f, al_grav) * 26.0f + 4.0f : 240.0f;   /* the row below paints over the rest */
        for (b = 0; b < nb; b++) {
            f32 cx = (f32)b * W - sc - W, q = (cx - 120.0f) * (1.0f / 70.0f), dip = al_grav * 26.0f / (1.0f + q * q);
            f32 rr = R * (0.8f + 0.4f * twh(4100U + (uint32_t)(b + row * 31)));
            f32 wv = al_wave(cx, y0 + dip), y = y0 + dip + 1.5f * sin_turns(t * 0.05f + (f32)b * 0.21f + fr * 0.3f) - 5.0f * wv;   /* the light rolls over the cloud sea and lifts it */
            {   /* one dome down to where the next row starts: only the top of each puff shows (a whole disc under a box cost twice) */
                f32 p[12]; int k;   /* (four points on the dome: two fewer edges for every pixel along it) */
                for (k = 0; k < 4; k++) { p[k * 2] = cx + rr * cos_turns((f32)k * (0.5f / 3.0f)); p[k * 2 + 1] = y - rr * sin_turns((f32)k * (0.5f / 3.0f)); }
                p[8] = cx - minf(rr, W * 0.55f); p[9] = row < 2 ? minf(bot, y + 28.0f) : bot; p[10] = cx + minf(rr, W * 0.55f); p[11] = p[9];   /* (down to the next row, or 22 px: below that it only hid black) */   /* (the bottoms just meet: no pixel painted twice below the domes) */
                tw_pfill(p, 6, shade);
            }
            g_arc(cx, y, rr, 0.54f, 0.96f, 1.1f + wv, 0.3f + 0.1f * fr + 0.25f * shim * twh((uint32_t)(t * 5.0f) + (uint32_t)(b * 7 + row)) + 0.6f * wv);
        }
    }
    /* our side: the ridge, the railway along it, the red cypresses either side */
    g_dim(1.0f - 0.85f * al_st[AL_ZIG]);
    tw_land(FG, 5, 240.0f, 0.02f);
    g_poly(FG, 5, 0, 1.4f, 0.6f);
    for (i = 0; i < 16; i++) { f32 x = 4.0f + (f32)i * 15.5f, y = tw_ridge(FG, 5, x); tw_vl(x, y - 1.0f, y - 3.5f, 1.0f, 0.4f); }
    if (al_train) {
        int c;
        al_trx -= dt * 26.0f;
        if (al_trx < -70.0f) al_train = 0;
        for (c = 0; c < 3; c++) {
            f32 x = al_trx + (f32)c * 19.0f, y = tw_ridge(FG, 5, x + 7.0f) - 4.5f;
            tw_prect(x, y - 8.0f, 16.0f, 8.0f, c == 0 ? 0.7f : 0.3f);
            tw_hl(x, x + 16.0f, y - 8.0f, 1.2f, 0.95f);
            g_disc(x + 3.5f, y + 1.0f, 2.0f, 0.95f); g_disc(x + 12.5f, y + 1.0f, 2.0f, 0.95f);
            if (c == 0) {
                f32 p;
                tw_vl(x + 3.0f, y - 8.0f, y - 13.0f, 2.2f, 0.95f);
                for (p = 0.0f; p < 3.0f; p += 1.0f) {
                    f32 u = fractf(t * 0.9f + p / 3.0f);
                    g_ring(x + 3.0f + u * 16.0f, y - 15.0f - u * 16.0f, 2.0f + u * 5.0f, 1.0f, 0.7f * (1.0f - u));
                }
            } else { g_disc(x + 5.0f, y - 4.0f, 1.0f, 0.9f); g_disc(x + 11.0f, y - 4.0f, 1.0f, 0.9f); }
        }
    }
    {   /* the red cypresses; GIANT: the old one on the left is the sacred tree, towering */
        f32 g = al_st[AL_GIANT], sw = al_st[AL_SWAY], gust = 1.0f + 0.6f * sin_turns(t * 0.37f);
        f32 ta = al_st[AL_TREEA] * (1.0f - 0.35f * al_st[AL_FOG] * (0.5f + 0.5f * sin_turns(t * 0.05f)));
        f32 w1 = al_wave(lerpf(26.0f, 40.0f, g), 120.0f), w2 = al_wave(216.0f, 160.0f);   /* the wave of light leans the trees as it goes by, and lights them */
        al_cypress(lerpf(26.0f, 40.0f, g), lerpf(58.0f, 6.0f, g), 244.0f, (2.0f * sin_turns(t * 0.06f) + (sw - 1.0f) * 1.4f * gust - 7.0f * w1) * lerpf(1.0f, 0.4f, g), minf(1.0f, (0.85f + 0.5f * w1) * ta), lerpf(1.0f, 1.8f, g), 9.0f);
        al_cypress(216.0f, lerpf(96.0f, 120.0f, g), 244.0f, -1.5f * sin_turns(t * 0.07f + 0.3f) + (sw - 1.0f) * 1.8f * gust + 7.0f * w2, minf(1.0f, (0.8f + 0.5f * w2) * ta), lerpf(1.0f, 0.8f, g), 9.0f);
    }
    g_dim(1.0f);
    if (al_st[AL_FOREST] > 0.02f) {     /* BELL: a whole row of the old cypresses, tall and short */
        f32 fq = al_st[AL_FOREST];
        for (i = 0; i < 8; i++) {
            f32 h = twh(4300U + (uint32_t)i), x = 14.0f + (f32)i * 30.0f + 6.0f * h, top = 34.0f + 90.0f * twh(4310U + (uint32_t)i) * (i == 3 || i == 4 ? 0.0f : 1.0f) + (i == 3 || i == 4 ? 70.0f : 0.0f);
            f32 wv = al_wave(x, 150.0f);
            al_cypress(x, top, 244.0f, 1.5f * sin_turns(t * (0.05f + 0.02f * h) + h * 3.0f) * al_st[AL_SWAY] + (x < al_wsx ? -6.0f : 6.0f) * wv, minf(1.0f, 0.75f * fq * (0.7f + 0.3f * h) + 0.45f * wv), 0.75f + 0.4f * h, 15.0f);   /* (the row behind with fewer tiers: it was the heaviest thing here) */
        }
    }
    for (i = 0; i < 4; i++) if (al_ring[i] < 1.0f) al_ring[i] += dt * 0.42f / al_st[AL_RING];   /* (moved on after everything it passes has seen it) */
    if (al_st[AL_ZIG] > 0.02f) {         /* TRAIN: the zigzag: four legs up the mountainside, the train reversing at each end */
        static const f32 ZZ[] = {-10.0f, 228.0f, 206.0f, 200.0f, 30.0f, 168.0f, 214.0f, 136.0f, 46.0f, 106.0f, 250.0f, 84.0f};
        f32 zq = al_st[AL_ZIG], L[6], tot = 0.0f, pos;
        int k, c;
        for (k = 0; k < 5; k++) { f32 dx = ZZ[k * 2 + 2] - ZZ[k * 2], dy = ZZ[k * 2 + 3] - ZZ[k * 2 + 1]; L[k] = sqrtfx(dx * dx + dy * dy); tot += L[k]; }
        for (k = 0; k < 5; k++) {
            f32 x0 = ZZ[k * 2], y0 = ZZ[k * 2 + 1], x1 = ZZ[k * 2 + 2], y1 = ZZ[k * 2 + 3], nx = -(y1 - y0) / L[k], ny = (x1 - x0) / L[k];
            int m, nt = (int)(L[k] / 9.0f);
            tw_l1(x0 - nx * 2.5f, y0 - ny * 2.5f, x1 - nx * 2.5f, y1 - ny * 2.5f, 0.7f * zq); tw_l1(x0 + nx * 2.5f, y0 + ny * 2.5f, x1 + nx * 2.5f, y1 + ny * 2.5f, 0.7f * zq);
            for (m = 0; m < nt; m++) { f32 u = ((f32)m + 0.5f) / (f32)nt, x = lerpf(x0, x1, u), y = lerpf(y0, y1, u); f32 wv = al_wave(x, y); tw_l1(x - nx * (4.0f + 3.0f * wv), y - ny * (4.0f + 3.0f * wv), x + nx * (4.0f + 3.0f * wv), y + ny * (4.0f + 3.0f * wv), (0.3f + 0.7f * wv) * zq); }   /* the light runs down the sleepers */
        }
        al_zu += dt * (14.0f + 22.0f * lev);
        pos = fractf(al_zu / (tot + 60.0f)) * (tot + 60.0f) - 30.0f;
        for (c = 0; c < 3; c++) {                /* three little cars, pushed up the hill, the engine always at the bottom */
            f32 p = pos - (f32)c * 18.0f, x, y, dx, dy;
            for (k = 0; k < 4 && p > L[k]; k++) p -= L[k];
            p = clampf(p, 0.0f, L[k]);
            dx = (ZZ[k * 2 + 2] - ZZ[k * 2]) / L[k]; dy = (ZZ[k * 2 + 3] - ZZ[k * 2 + 1]) / L[k];
            x = ZZ[k * 2] + dx * p; y = ZZ[k * 2 + 1] + dy * p;
            {
                f32 nx = dy, ny = -dx, q[8];
                if (ny > 0.0f) { nx = -nx; ny = -ny; }
                q[0] = x - dx * 8.0f; q[1] = y - dy * 8.0f; q[2] = x + dx * 8.0f; q[3] = y + dy * 8.0f; q[4] = q[2] + nx * 10.0f; q[5] = q[3] + ny * 10.0f; q[6] = q[0] + nx * 10.0f; q[7] = q[1] + ny * 10.0f;
                { f32 d0 = g_dim_now(); g_dim(d0 * zq); tw_pfill(q, 4, c == 2 ? 0.7f : 0.3f); g_dim(d0); } g_poly(q, 4, 1, 1.2f, 0.95f * zq);
                g_disc(x - dx * 4.5f, y - dy * 4.5f, 2.0f, zq); g_disc(x + dx * 4.5f, y + dy * 4.5f, 2.0f, zq);
            }
        }
    }
    if (al_st[AL_SWIRL] > 0.02f)          /* LEAF: cherry petals whirling round the sun */
        for (i = 0; i < 64; i++) {
            f32 h = twh(4400U + (uint32_t)i), u = fractf(h + t * (0.025f + 0.02f * lev)), a = h * 3.0f + u * 1.6f + t * 0.03f, rr = r + 8.0f + 120.0f * u;
            f32 x = sx + cos_turns(a) * rr, y = sy + sin_turns(a) * rr * 0.75f, sp = t * 1.3f + (f32)i * 0.29f, q = al_st[AL_SWIRL] * sat(u * 6.0f) * sat((1.0f - u) * 3.0f);
            g_line(x - 2.2f * cos_turns(sp), y - 2.2f * sin_turns(sp), x + 2.2f * cos_turns(sp), y + 2.2f * sin_turns(sp), 2.2f, 0.85f * q);
        }
    if (al_st[AL_FOG] > 0.02f)   /* MIST: banks of fog drift across in front of everything */
        for (row = 0; row < 3; row++) {
            f32 y = 120.0f + (f32)row * 38.0f + 6.0f * sin_turns(t * 0.03f + (f32)row * 0.4f), x = -60.0f + fractf(t * (0.012f + 0.006f * (f32)row) + (f32)row * 0.33f) * 360.0f;
            g_glow(x, y, 38.0f, 0.24f * al_st[AL_FOG]); g_glow(x - 120.0f, y + 10.0f, 32.0f, 0.2f * al_st[AL_FOG]);   /* (smaller banks, a touch brighter: these were a fifth of the station's time) */
            g_arc(x, y + 8.0f, 40.0f, 0.55f, 0.95f, 1.0f, 0.18f * al_st[AL_FOG]);
        }
    al_pt += dt * 0.0f * (7.0f + 8.0f * lev);   /* LEAF: cherry petals off the trees, carried by the wind */
    while (al_pt >= 1.0f) {
        al_pt -= 1.0f;
        for (i = 0; i < 20; i++) if (al_pl[i] <= 0.0f) { al_px[i] = rng_f(vis->rng) < 0.5f ? 30.0f : 216.0f; al_py[i] = 80.0f + 120.0f * rng_f(vis->rng); al_pv[i] = 0.0f; al_pl[i] = 1.0f; break; }
    }
    for (i = 0; i < 20; i++)
        if (al_pl[i] > 0.0f) {
            al_pv[i] += (24.0f + 30.0f * al_st[AL_SWAY] - al_pv[i]) * minf(1.0f, dt * 1.5f);
            al_px[i] += dt * al_pv[i]; al_py[i] += dt * (9.0f + 6.0f * sin_turns(t * 0.7f + (f32)i * 0.37f));
            al_pl[i] -= dt * 0.12f;
            if (al_px[i] > 250.0f) al_pl[i] = 0.0f;
            { f32 a = t * 1.3f + (f32)i * 0.29f; g_line(al_px[i] - 2.0f * cos_turns(a), al_py[i] - 2.0f * sin_turns(a), al_px[i] + 2.0f * cos_turns(a), al_py[i] + 2.0f * sin_turns(a), 2.0f, 0.8f * sat(al_pl[i] * 3.0f)); }
        }
}

/* =========================================================================================================
 * 小琉球 LIUQIU (on TIDE, the ocean pad). Under the water with a green sea turtle; Vase Rock up on the shore.
 *   K1 GLOW   sunlight comes down through the water    K2 HALO   rings around the turtle
 *   K3 DRIFT  chop on top, weed and coral sway         K4 SURGE  the whole sea heaves
 * ========================================================================================================= */
#define LQB 40
typedef struct { f32 x, y, r, ph; int8_t live; } LqB;
static LqB lqb[LQB];
static f32 lq_x, lq_dir, lq_y, lq_yv, lq_str, lq_strv, lq_sw, lq_idle, lq_breath, lq_halo[3];
static uint32_t lq_ser[NVOICE];
static f32 lq_cg[9];   /* each coral's glow: the note that woke it */
static int lq_bi, lq_hi;

SMALL static void lq_bub(f32 x, f32 y, f32 r, uint32_t *rng)
{
    LqB *b = &lqb[lq_bi];
    lq_bi = (lq_bi + 1) % LQB;
    b->x = x; b->y = y; b->r = r; b->ph = rng_f(rng); b->live = 1;
}

/* LIUQIU's eight sounds are eight different dives round the same island: where the camera sits (above, at, under, far
 * under the surface), how big the turtle is in frame, how bright the water, how tall the reef, how many fish. */
enum { LQ_WL, LQ_CHOP, LQ_LIGHT, LQ_CORAL, LQ_FISH, LQ_FSPD, LQ_SWAY, LQ_TY, LQ_TSPD, LQ_BUB, LQ_SUN, LQ_SCHOOL, LQ_SX, LQ_SY,
       LQ_SLANT, LQ_VORT, LQ_PLANK, LQ_TS, LQ_TX, LQ_SAND, LQ_WATER, LQ_SKY, LQ_RS, LQ_RX, LQ_SUNR, LQ_ROAD, LQ_NT, LQ_CARRY, LQ_BOUT, LQ_SIL, LQ_NS };
static int16_t LQS[8][LQ_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
/*             wl      chop  light coral fish  fspd sway  ty      tspd bub   sun   school sx      sy     slant  vort plank  ts    tx      sand    water  sky   rs    rx      sunr  road  nt    carry bout */
/* LAGOON: the shallows. Bright water, sand close under her, she grazes small on the bottom */
/* LAGOON  */ { 3400, 40, 220, 70, 500, 80, 60, 15600, 70, 0, 120, 0, 12000, 1000,  0, 0, 0, 62, 12000, 18200, 20, 10, 0, 18600,  700, 0, 0, 0, 0, 0},
/* CORAL: right down in the reef, the coral towers up to the surface, she is far off between it */
/* CORAL   */ { 2200, 60, 90, 340, 1200, 100, 140, 8400, 50, 10, 80, 0,  6000, 1000, 2600, 0, 0, 42, 13000, 23600, 6, 0, 0, 18600,  600, 0, 0, 0, 0, 0},
/* CURRENT: the whole school wheels round her */
/* CURRENT */ { 4400, 150, 80, 60, 3000, 260, 300, 13600, 15, 0, 100, 0,  5200, 1000, 4000, 100, 0, 95, 12000, 23200, 5, 0, 0, 18600,  600, 0, 0, 0, 0, 0},
/* TURTLE: she swims right up to you and fills the frame */
/* TURTLE  */ { 3000, 60, 120, 40, 0, 100, 80, 13800, 50, 0, 100, 0,  9000, 1000, 1000, 0, 0, 210, 12000, 25000, 8, 0, 0, 18600,  600, 0, 0, 0, 0, 0},
/* SURF: a whole family of turtles riding one long swell across the screen, big to small */
/* SURF    */ { 2600, 100, 80, 50, 0, 130, 160, 13000, 60, 0, 90, 0,  4000, 1000, 3000, 0, 0, 0, 12000, 23600, 6, 0, 0, 18600,  600, 0, 600, 0, 0, 0},
/* SPRAY: she swims with Vase Rock on her back, its grass waving, spray coming off its top */
/* SPRAY   */ { 3000, 60, 120, 60, 300, 100, 100, 15800, 50, 0, 100, 0,  6000, 1000, 1000, 0, 0, 125, 12000, 23600, 8, 0, 0, 18600,  600, 0, 0, 100, 0, 0},
/* BUBBLE: her bubbles gather into the outline of one huge turtle round her */
/* BUBBLE  */ { 2400, 60, 40, 50, 0, 60, 60, 13200, 25, 0, 80, 0,  7000, 1000,  0, 0, 0, 45, 12000, 24000, 4, 0, 0, 18600,  500, 0, 0, 0, 100, 0},
/* TRENCH: from far below, looking up: she passes over you, a huge dark shape against the bright surface */
/* TRENCH  */ {-7000, 60, 160, 0, 400, 60, 50, 6400, 40, 0, 0, 0,  5200, 3000,  0, 0, 0, 240, 12000, 29000, 34, 0, 0, 18600,  600, 0, 0, 0, 0, 100},
};
static f32 lq_st[LQ_NS], lq_bt, lq_fc, lq_ct;

/* the turtle at any size: s = 1 is 66 px nose to tail */
SMALL static void lq_turtle(f32 cx, f32 cy, f32 d, f32 fl, f32 s)
{
    f32 p[8];
    int i;
#define Q(v) ((v) * s)
    p[0] = cx + d * Q(8.0f); p[1] = cy - Q(10.0f); p[2] = cx + d * Q(20.0f); p[3] = cy - Q(9.0f); p[4] = cx + d * Q(19.0f - fl * 3.0f); p[5] = cy - Q(22.0f + fl * 7.0f); p[6] = cx + d * Q(6.0f - fl * 6.0f); p[7] = cy - Q(33.0f + fl * 9.0f);
    tw_shape(p, 4, 1, 0.2f, maxf(0.8f, Q(1.0f)), 0.5f);
    g_line(cx - d * Q(22.0f), cy - Q(6.0f), cx - d * Q(33.0f), cy - Q(11.0f + fl * 3.0f), maxf(1.0f, Q(3.0f)), 0.5f);
    g_line(cx - d * Q(25.0f), cy + Q(1.0f), cx - d * Q(33.0f), cy + Q(3.0f), maxf(0.8f, Q(1.6f)), 0.8f);
    g_line(cx + d * Q(22.0f), cy - Q(1.0f), cx + d * Q(30.0f), cy - Q(3.0f), maxf(1.2f, Q(6.0f)), 0.75f);
    g_mode(G_PAINT); g_ellipse(cx + d * Q(33.0f), cy - Q(4.0f), Q(7.5f), Q(5.5f), 0.0f, 0.5f); g_ellipse(cx, cy, Q(27.0f), Q(17.0f), 0.0f, 0.13f); g_mode(G_MAX);
    g_ellipse(cx + d * Q(33.0f), cy - Q(4.0f), Q(7.5f), Q(5.5f), maxf(0.8f, Q(1.2f)), 1.0f);
    tw_pdisc(cx + d * Q(35.5f), cy - Q(5.5f), maxf(0.5f, Q(1.4f)), 0.0f);
    if (s > 1.4f) g_disc(cx + d * Q(35.8f), cy - Q(5.8f), Q(0.45f), 0.9f);        /* close up: the shine in her eye */
    g_line(cx + d * Q(37.0f), cy - Q(1.5f), cx + d * Q(40.0f), cy - Q(2.2f), maxf(0.7f, Q(0.9f)), 0.9f);
    g_ellipse(cx, cy, Q(27.0f), Q(17.0f), maxf(1.0f, Q(1.6f)), 1.0f);
    g_ellipse(cx, cy - Q(1.0f), Q(17.0f), Q(9.5f), maxf(0.7f, Q(1.0f)), 0.5f);
    for (i = 0; i < 8; i++) {
        f32 a = ((f32)i + 0.5f) / 8.0f;
        g_line(cx + cos_turns(a) * Q(17.0f), cy - Q(1.0f) + sin_turns(a) * Q(9.5f), cx + cos_turns(a) * Q(26.0f), cy + sin_turns(a) * Q(16.2f), maxf(0.7f, Q(1.0f)), 0.45f);
    }
    tw_hl(cx - Q(9.0f), cx + Q(9.0f), cy - Q(1.0f), maxf(0.7f, Q(1.0f)), 0.4f);
    tw_vl(cx - Q(4.5f), cy - Q(9.0f), cy + Q(7.0f), maxf(0.7f, Q(1.0f)), 0.3f); tw_vl(cx + Q(4.5f), cy - Q(9.0f), cy + Q(7.0f), maxf(0.7f, Q(1.0f)), 0.3f);
    if (s > 1.4f)                                   /* close up: the plates on her head */
        for (i = 0; i < 3; i++) g_line(cx + d * Q(30.0f + (f32)i * 2.5f), cy - Q(8.0f), cx + d * Q(31.0f + (f32)i * 2.5f), cy - Q(1.5f), Q(0.5f), 0.4f);
    p[0] = cx + d * Q(8.0f); p[1] = cy + Q(11.0f); p[2] = cx + d * Q(22.0f); p[3] = cy + Q(8.0f); p[4] = cx + d * Q(21.0f - fl * 4.0f); p[5] = cy + Q(24.0f + fl * 8.0f); p[6] = cx + d * Q(4.0f - fl * 8.0f); p[7] = cy + Q(38.0f + fl * 10.0f);
    tw_shape(p, 4, 1, 0.55f, maxf(0.9f, Q(1.3f)), 1.0f);
    g_line(cx - d * Q(20.0f), cy + Q(9.0f), cx - d * Q(31.0f), cy + Q(17.0f + fl * 4.0f), maxf(1.0f, Q(3.6f)), 0.9f);
#undef Q
}

SMALL void tw_liuqiu_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, glow = vis->k[0], halo = vis->k[1], drift = vis->k[2], surge = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), wl, chop, cx, cy, d, fl, xy[34], ts, sb, rng_x;
    int i, j, held = 0;

    tw_style(lq_st, LQS[vis->algo & 7], LQ_NS, vis);
    ts = lq_st[LQ_TS]; sb = lq_st[LQ_SAND];
    wl = lq_st[LQ_WL] + 2.0f * sin_turns(t * 0.075f);   /* SURGE no longer lifts the sea: it whips up the surface */
    chop = (1.0f + 7.0f * drift + 9.0f * surge) * lq_st[LQ_CHOP] + 5.0f * surge;
    if (vis->fresh) {
        for (i = 0; i < LQB; i++) lqb[i].live = 0;
        for (i = 0; i < 3; i++) lq_halo[i] = 9.0f;
        for (i = 0; i < NVOICE; i++) lq_ser[i] = vis->v[i].serial;
        lq_x = lq_st[LQ_TX]; lq_dir = 1.0f; lq_y = lq_st[LQ_TY]; lq_yv = 0.0f; lq_str = lq_strv = 0.0f; lq_idle = 1.0f; lq_breath = 0.0f;
    }
    for (i = 0; i < NVOICE; i++) {
        if (vis->v[i].on) held++;
        if (vis->v[i].serial != lq_ser[i]) {
            lq_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                lq_strv += 5.0f + 5.0f * tw_vel(&vis->v[i]);
                lq_halo[lq_hi] = 0.0f; lq_hi = (lq_hi + 1) % 3;
                for (j = 0; j < 3; j++) lq_bub(lq_x + lq_dir * 34.0f * ts + rng_s(vis->rng) * 4.0f * ts, lq_y - 4.0f * ts + rng_s(vis->rng) * 4.0f, (1.5f + 2.5f * rng_f(vis->rng)) * (0.6f + 0.4f * ts), vis->rng);
                lq_bub(30.0f + 180.0f * tw_pf(vis->v[i].pitch), minf(sb - 4.0f, 236.0f), 2.0f + 2.0f * rng_f(vis->rng), vis->rng);
                { int nc = lq_st[LQ_CORAL] > 2.0f ? 9 : 6, c = (int)(tw_pf(vis->v[i].pitch) * (f32)nc * 0.999f); if (c < 0) c = 0; if (c >= nc) c = nc - 1; lq_cg[c] = 1.0f; }   /* low notes wake the coral on the left, high on the right */
                lq_idle = 3.0f;
            }
        }
    }
    lq_idle -= dt;
    if (lq_idle <= 0.0f) { lq_idle = 7.0f + 4.0f * rng_f(vis->rng); lq_breath = 3.4f; }       /* quiet: she goes up for air */
    lq_breath = maxf(0.0f, lq_breath - dt);
    spring(&lq_y, &lq_yv, (lq_breath > 0.6f && wl > 0.0f) ? wl + 13.0f * ts : lq_st[LQ_TY] + 6.0f * ts * sin_turns(t * 0.06f), 1.7f, dt);
    spring_z(&lq_str, &lq_strv, 0.0f, 6.0f, 0.4f, dt);
    rng_x = clampf(53.0f / maxf(0.5f, ts), 10.0f, 80.0f) * (ts > 1.6f ? 0.35f : 1.0f);   /* close up she barely leaves the frame */
    lq_x += lq_dir * (5.0f + 12.0f * lev + 8.0f * absf(lq_str)) * lq_st[LQ_TSPD] * dt;
    lq_x += (clampf(lq_x, lq_st[LQ_TX] - rng_x, lq_st[LQ_TX] + rng_x) - lq_x) * minf(1.0f, dt * 2.0f);
    if (lq_x > lq_st[LQ_TX] + rng_x - 1.0f) lq_dir = -1.0f;
    if (lq_x < lq_st[LQ_TX] - rng_x + 1.0f) lq_dir = 1.0f;
    lq_sw += dt * (0.22f + 0.5f * lev) * (0.6f + 0.4f * lq_st[LQ_TSPD]);
    lq_bt += dt * lq_st[LQ_BUB] * 7.0f;
    while (lq_bt >= 1.0f) { lq_bt -= 1.0f; lq_bub(14.0f + 212.0f * rng_f(vis->rng), minf(sb - 2.0f, 238.0f), 1.0f + 2.5f * rng_f(vis->rng), vis->rng); }   /* the sand breathes */

    /* the light: sky above the line, water below it, each with its own brightness */
    if (wl > 1.0f && lq_st[LQ_SKY] > 0.004f) {
        f32 q[8] = {-(f32)G_BASE_X, 0.0f, 240.0f + (f32)G_BASE_X, 0.0f, 240.0f + (f32)G_BASE_X, wl, -(f32)G_BASE_X, wl};
        g_fillv(q, 4, 0.0f, lq_st[LQ_SKY] * 0.25f, wl, lq_st[LQ_SKY]);
    }
    {
        f32 top = maxf(0.0f, wl + 2.0f), q[8] = {-(f32)G_BASE_X, top, 240.0f + (f32)G_BASE_X, top, 240.0f + (f32)G_BASE_X, 240.0f, -(f32)G_BASE_X, 240.0f};
        f32 w = lq_st[LQ_WATER] * (0.75f + 0.25f * glow);
        if (w > 0.004f) g_fillv(q, 4, top, w, 240.0f, w * (wl < 0.0f ? 0.05f : 0.35f));
    }
    /* above the water: the sun, Vase Rock, the shore */
    if (wl > 4.0f) {
        f32 sx = lq_st[LQ_SX], sy = minf(lq_st[LQ_SY] - 12.0f * glow, wl - 2.0f), sr = lq_st[LQ_SUNR] + 4.0f * glow;
        g_glow(sx, sy, (30.0f + 20.0f * glow + sr * 2.0f) * (0.7f + 0.3f * lq_st[LQ_SUN]), minf(1.0f, (0.2f + 0.4f * glow) * lq_st[LQ_SUN]));
        g_disc(sx, sy, sr, minf(1.0f, 0.85f * lq_st[LQ_SUN]));
        if (0.0f > 0.01f)          /* SPRAY: the sun's road on the water */
            for (j = 0; j < 9; j++) {
                f32 y = wl + 4.0f + (f32)j * (f32)j * 1.4f, hw = (sr * 0.9f) * (1.0f - (f32)j * 0.07f) * (0.7f + 0.3f * sin_turns(t * 0.4f + (f32)j * 0.31f));
                if (y < 236.0f) tw_hl(sx - hw, sx + hw, y, 1.4f, 0.0f * (0.75f - (f32)j * 0.06f));
            }
    }
    if (wl > 30.0f && 0.0f > 0.3f) {   /* Vase Rock: a mushroom of coral rock with a head of grass */
        static const f32 VR[] = {168, 80, 171, 62, 164, 50, 162, 38, 170, 30, 186, 27, 200, 31, 205, 40, 200, 52, 192, 62, 194, 80};
        static const f32 SH[] = {206, 80, 216, 66, 230, 60, 242, 58};
        f32 rs = 0.0f, rx = lq_st[LQ_RX], ry = wl + 6.0f, v[22], sh[8];
        for (j = 0; j < 11; j++) { v[j * 2] = rx + (VR[j * 2] - 186.0f) * rs; v[j * 2 + 1] = ry + (VR[j * 2 + 1] - 80.0f) * rs; }
        for (j = 0; j < 4; j++) { sh[j * 2] = rx + (SH[j * 2] - 186.0f) * rs; sh[j * 2 + 1] = ry + (SH[j * 2 + 1] - 80.0f) * rs; }
        g_mode(G_PAINT); g_rect(rx - 16.0f * rs, ry - 30.0f * rs, 23.0f * rs, 30.0f * rs, 0.05f); g_rect(rx - 23.0f * rs, ry - 50.0f * rs, 41.0f * rs, 22.0f * rs, 0.05f); g_mode(G_MAX);
        g_poly(v, 11, 0, 1.0f + 0.4f * rs, 0.8f * minf(1.0f, 0.4f + 0.6f * lq_st[LQ_SUN]));
        for (i = 0; i < 6; i++) {
            f32 x = rx + (-19.0f + (f32)i * 6.5f) * rs, y = ry - 51.0f * rs, sw = 1.5f * rs * sin_turns(t * 0.15f + (f32)i * 0.2f);
            tw_l1(x, y, x + sw - 2.0f * rs, y - 7.0f * rs, 0.7f); tw_l1(x, y, x + sw + 2.0f * rs, y - 8.0f * rs, 0.7f);
        }
        g_line(rx - 10.0f * rs, ry - 36.0f * rs, rx - 4.0f * rs, ry - 22.0f * rs, 0.9f, 0.3f); g_line(rx + 4.0f * rs, ry - 40.0f * rs, rx, ry - 26.0f * rs, 0.9f, 0.3f);
        g_poly(sh, 4, 0, 1.2f, 0.5f);
        if (lq_st[LQ_CHOP] > 2.0f)   /* SURF: the swell breaks white against the foot of the rock */
            for (i = 0; i < 26; i++) {
                f32 h = twh(5700U + (uint32_t)i), u = fractf(t * (0.45f + 0.3f * h) + h);
                g_disc(rx - 26.0f * rs + 52.0f * rs * h + 14.0f * rs * u * (h - 0.5f), wl - 4.0f - 34.0f * rs * u * (1.0f - u) * 4.0f * (0.5f + h), (1.0f + 1.4f * (1.0f - u)) * (0.6f + 0.4f * rs), sat(lq_st[LQ_CHOP] - 2.0f) * 0.8f * (1.0f - u));
            }
    }
    /* the surface */
    if (wl > -4.0f) {
        tw_prect(-(f32)G_BASE_X, wl + 2.0f, 240.0f + 2.0f * (f32)G_BASE_X, 2.0f, 0.0f);
        for (j = 0; j < 17; j++) {
            xy[j * 2] = (f32)j * 15.0f;
            xy[j * 2 + 1] = wl + chop * 0.6f * (sin_turns((f32)j * 0.21f + t * 0.31f) + 0.6f * sin_turns((f32)j * 0.47f - t * 0.5f));
        }
        g_poly(xy, 17, 0, 1.6f, 0.8f);
        if (lq_st[LQ_CHOP] > 2.0f)     /* SURF: rows of breakers rolling in under the rock */
            for (i = 0; i < 4; i++) {
                f32 y = wl + 12.0f + (f32)i * 17.0f + 6.0f * fractf(t * 0.12f), a = sat(lq_st[LQ_CHOP] - 2.0f) * (0.55f - (f32)i * 0.1f);
                for (j = 0; j < 17; j++) { xy[j * 2] = (f32)j * 15.0f; xy[j * 2 + 1] = y + 3.0f * sin_turns((f32)j * 0.3f + t * 0.2f + (f32)i); }
                g_poly(xy, 17, 0, 1.2f, a);
            }
    }
    /* the bottom: sand, coral that sways, weed */
    if (sb < 240.0f) {
        for (j = 0; j < 17; j++) { xy[j * 2] = (f32)j * 15.0f; xy[j * 2 + 1] = sb + 3.0f * sin_turns((f32)j * 0.13f) + 2.0f * sin_turns((f32)j * 0.31f); }
        g_poly(xy, 17, 0, 1.2f, 0.45f);
    }
    {
        int nc = lq_st[LQ_CORAL] > 2.0f ? 9 : 6;
        for (i = 0; i < nc; i++) {
            f32 x = 16.0f + (f32)i * (252.0f / (f32)nc) + 10.0f * twh(5200U + (uint32_t)i), sw = (1.0f + 5.0f * drift) * lq_st[LQ_SWAY] * sin_turns(t * (0.13f + 0.05f * lq_st[LQ_SWAY]) + (f32)i * 0.23f), h = (16.0f + 16.0f * twh(5300U + (uint32_t)i)) * lq_st[LQ_CORAL] * (i & 2 ? 1.0f : 0.75f), b = minf(sb, 236.0f);
            f32 cw = 1.0f + 0.35f * lq_st[LQ_CORAL], cg = lq_cg[i];
            lq_cg[i] = maxf(0.0f, cg - dt * 0.5f);
            if (h < 3.0f) continue;
            sw += 4.0f * cg * sin_turns(cg * 3.0f);   /* it shivers as it wakes */
            if (cg > 0.02f) {   /* and spawns: a little cloud of eggs goes up from its tips towards the light, the way the reef does it */
                int e;
                g_glow(x + sw, b - h, 12.0f + 12.0f * cg, 0.8f * cg);
                for (e = 0; e < 7; e++) { f32 hh = twh(5400U + (uint32_t)(i * 7 + e)), u = 1.0f - cg; g_disc(x + sw + (hh - 0.5f) * (10.0f + 30.0f * u) + 4.0f * sin_turns(u * 2.0f + hh * 5.0f), b - h - 4.0f - (50.0f + 40.0f * hh) * u, 1.7f, cg); }
            }
            if (i & 1) {                             /* branching coral */
                g_line(x, b, x + sw * 0.3f, b - h * 0.5f, 2.0f * cw, 0.6f);
                g_line(x + sw * 0.3f, b - h * 0.5f, x - 7.0f * cw + sw, b - h, 1.6f * cw, 0.6f);
                g_line(x + sw * 0.3f, b - h * 0.5f, x + 7.0f * cw + sw, b - h * 0.95f, 1.6f * cw, 0.6f);
                g_line(x - 3.5f * cw + sw * 0.6f, b - h * 0.75f, x - 10.0f * cw + sw, b - h * 0.8f, 1.2f * cw, 0.5f);
                g_line(x + 3.5f * cw + sw * 0.6f, b - h * 0.72f, x + 12.0f * cw + sw, b - h * 0.7f, 1.2f * cw, 0.5f);
                g_disc(x - 7.0f * cw + sw, b - h, 1.4f * cw, 0.7f); g_disc(x + 7.0f * cw + sw, b - h * 0.95f, 1.4f * cw, 0.7f);
            } else {                                 /* weed */
                int s;
                for (s = -1; s <= 1; s++) {
                    f32 p[6];
                    p[0] = x + (f32)s * 4.0f * cw; p[1] = b; p[2] = x + (f32)s * 6.0f * cw + sw; p[3] = b - h * 0.55f; p[4] = x + (f32)s * 5.0f * cw + sw * 2.2f; p[5] = b - h * 1.1f;
                    g_poly(p, 3, 0, 1.3f * cw, 0.45f);
                }
            }
        }
    }
    /* small fish */
    lq_fc += dt * lq_st[LQ_FSPD];
    lq_ct += dt * lq_st[LQ_FSPD] * (0.6f + lev);
    for (i = 0; i < 30; i++) {
        f32 h = twh(5400U + (uint32_t)i), ph = lq_fc * (0.035f + 0.02f * h * (1.0f - 0.0f)) + h * 5.0f * (1.0f - 0.9f * 0.0f) + (f32)i * 0.012f * 0.0f;
        f32 x = 120.0f + 105.0f * sin_turns(ph), y = lerpf(maxf(wl, 0.0f) + 26.0f + (sb - maxf(wl, 0.0f) - 50.0f) * h, 124.0f + 26.0f * h, 0.0f) + 8.0f * sin_turns(ph * 2.3f), dd = cos_turns(ph) > 0.0f ? 1.0f : -1.0f, fs = 1.0f;
        if (lq_st[LQ_VORT] > 0.01f) {   /* CURRENT: they wheel round her in a ring that breathes */
            f32 va = lq_ct * 0.12f + (f32)i / 30.0f + 0.03f * sin_turns(t * 0.3f + (f32)i * 0.7f), vr = 50.0f + 8.0f * twh(5450U + (uint32_t)i) + 8.0f * sin_turns(t * 0.2f + (f32)i * 0.37f);
            x = lerpf(x, lq_x + cos_turns(va) * vr * 1.35f, lq_st[LQ_VORT]); y = lerpf(y, lq_y + sin_turns(va) * vr * 0.85f, lq_st[LQ_VORT]);
            dd = lerpf(dd, -sin_turns(va) > 0.0f ? 1.0f : -1.0f, lq_st[LQ_VORT]);
            fs = 1.0f + 0.3f * lq_st[LQ_VORT];
        }
        f32 on = sat(3.0f + (f32)held * 2.0f + lq_st[LQ_FISH] - (f32)i);   /* fish come and go one by one */
        if (on <= 0.01f) continue;
        tw_hl(x - dd * 3.5f * fs, x + dd * 3.5f * fs, y, 2.4f * fs, 0.7f * on);
        tw_l1(x - dd * 3.5f * fs, y, x - dd * 6.5f * fs, y - 2.5f * fs, 0.7f * on); tw_l1(x - dd * 3.5f * fs, y, x - dd * 6.5f * fs, y + 2.5f * fs, 0.7f * on);
    }
    if (0.0f > 0.01f)   /* night: plankton glows where the water moves */
        for (i = 0; i < 40; i++) {
            f32 h = twh(5600U + (uint32_t)i), top = maxf(wl, 0.0f) + 10.0f, x = fractf(h * 7.0f + t * 0.004f) * 240.0f, y = top + fractf(h * 13.0f) * (220.0f - top), dx = x - lq_x, dy = y - lq_y;
            f32 near = 1.0f / (1.0f + (dx * dx + dy * dy) * (1.0f / (1600.0f * ts * ts))), tw = 0.5f + 0.5f * sin_turns(t * (0.3f + h) + h * 9.0f);
            g_disc(x, y, 1.0f + 1.4f * near, 0.0f * (0.35f * tw + near * (0.6f + lev)));
        }
    /* the turtle */
    cx = lq_x; cy = lq_y; d = lq_dir; fl = sin_turns(lq_sw) * 0.7f + lq_str;
    for (i = 0; i < 3; i++)
        if (lq_halo[i] < 1.0f) {
            int k, nk = 1 + (int)(halo * 3.99f);
            for (k = 0; k < nk; k++) { f32 rr = (30.0f + (30.0f + 60.0f * halo) * lq_halo[i] + (f32)k * 7.0f) * (0.5f + 0.5f * ts); g_ellipse(cx, cy, rr * 1.25f, rr * 0.8f, 1.0f, 0.55f * (1.0f - lq_halo[i]) / (1.0f + (f32)k * 0.6f)); }
            lq_halo[i] += dt * 0.9f;
        }
    if (ts > 0.15f && lq_st[LQ_SIL] < 0.98f) lq_turtle(cx, cy, d, fl, ts);   /* (TRENCH paints her over solid: no need to draw her under it) */
    if (lq_st[LQ_SIL] > 0.02f && ts > 0.15f) {   /* TRENCH: seen from under her, a dark shape cut out of the light */
        f32 p[8], k = lq_st[LQ_SIL], s2 = ts;
        g_mode(G_PAINT);
        g_ellipse(cx, cy, 27.5f * s2, 17.5f * s2, 0.0f, 0.02f);
        g_ellipse(cx + d * 33.0f * s2, cy - 4.0f * s2, 8.0f * s2, 6.0f * s2, 0.0f, 0.02f);
        g_line(cx + d * 20.0f * s2, cy - 1.0f * s2, cx + d * 30.0f * s2, cy - 3.0f * s2, 6.5f * s2, 0.02f);
        p[0] = cx + d * 8.0f * s2; p[1] = cy - 10.0f * s2; p[2] = cx + d * 20.0f * s2; p[3] = cy - 9.0f * s2; p[4] = cx + d * (19.0f - fl * 3.0f) * s2; p[5] = cy - (22.0f + fl * 7.0f) * s2; p[6] = cx + d * (6.0f - fl * 6.0f) * s2; p[7] = cy - (33.0f + fl * 9.0f) * s2;
        g_fill(p, 4, 0.02f);
        p[0] = cx + d * 8.0f * s2; p[1] = cy + 11.0f * s2; p[2] = cx + d * 22.0f * s2; p[3] = cy + 8.0f * s2; p[4] = cx + d * (21.0f - fl * 4.0f) * s2; p[5] = cy + (24.0f + fl * 8.0f) * s2; p[6] = cx + d * (4.0f - fl * 8.0f) * s2; p[7] = cy + (38.0f + fl * 10.0f) * s2;
        g_fill(p, 4, 0.02f);
        g_line(cx - d * 22.0f * s2, cy - 6.0f * s2, cx - d * 33.0f * s2, cy - (11.0f + fl * 3.0f) * s2, 3.0f * s2, 0.02f);
        g_line(cx - d * 20.0f * s2, cy + 9.0f * s2, cx - d * 31.0f * s2, cy + (17.0f + fl * 4.0f) * s2, 3.6f * s2, 0.02f);
        g_mode(G_MAX);
        g_ellipse(cx, cy, 27.5f * s2, 17.5f * s2, 1.2f, 0.5f * k);                  /* only a rim of light round her */
        g_ellipse(cx + d * 33.0f * s2, cy - 4.0f * s2, 8.0f * s2, 6.0f * s2, 1.0f, 0.4f * k);
    }
    if (lq_st[LQ_CARRY] > 0.02f && ts > 0.15f) {   /* SPRAY: Vase Rock rides on her back */
        static const f32 VR[] = {168, 80, 171, 62, 164, 50, 162, 38, 170, 30, 186, 27, 200, 31, 205, 40, 200, 52, 192, 62, 194, 80};
        f32 v[22], rs = 0.75f * ts * lq_st[LQ_CARRY], rx = cx - d * 2.0f * ts, ry = cy - 13.0f * ts + 2.0f * fl;
        for (j = 0; j < 11; j++) { v[j * 2] = rx + (VR[j * 2] - 186.0f) * rs; v[j * 2 + 1] = ry + (VR[j * 2 + 1] - 80.0f) * rs; }
        g_mode(G_PAINT); g_rect(rx - 16.0f * rs, ry - 30.0f * rs, 23.0f * rs, 30.0f * rs, 0.06f); g_rect(rx - 23.0f * rs, ry - 50.0f * rs, 41.0f * rs, 22.0f * rs, 0.06f); g_mode(G_MAX);
        g_poly(v, 11, 0, 1.3f, 0.9f * lq_st[LQ_CARRY]);
        for (i = 0; i < 6; i++) {
            f32 x = rx + (-19.0f + (f32)i * 6.5f) * rs, y = ry - 51.0f * rs, sw = 2.5f * rs * sin_turns(t * 0.3f + (f32)i * 0.2f) - d * 3.0f * rs;
            tw_l1(x, y, x + sw - 2.0f * rs, y - 8.0f * rs, 0.8f * lq_st[LQ_CARRY]); tw_l1(x, y, x + sw + 2.0f * rs, y - 9.0f * rs, 0.8f * lq_st[LQ_CARRY]);
        }
    }
    if (lq_st[LQ_NT] > 0.05f) {                 /* SURF: the family riding one swell, biggest first */
        f32 sp = 0.035f * (0.7f + lev), ph = t * sp;
        for (j = 0; j < 3; j++) {                    /* the swell itself */
            for (i = 0; i < 17; i++) { f32 x = (f32)i * 15.0f; xy[i * 2] = x; xy[i * 2 + 1] = 126.0f + 34.0f * sin_turns(x / 240.0f * 1.3f - ph * 2.0f) + (f32)j * 10.0f + 26.0f * (f32)j * (f32)j * 0.0f; }
            g_poly(xy, 17, 0, 1.2f, (0.45f - 0.13f * (f32)j) * sat(lq_st[LQ_NT] * 0.3f));
        }
        for (i = 0; i < 6; i++) {
            f32 on = sat(lq_st[LQ_NT] - (f32)i), u = fractf(ph * 1.0f - (f32)i * 0.15f), x = -40.0f + 320.0f * u;
            f32 y = 126.0f + 34.0f * sin_turns(x / 240.0f * 1.3f - ph * 2.0f) - 6.0f, sz = (0.75f - 0.08f * (f32)i) * on;
            f32 slope = cos_turns(x / 240.0f * 1.3f - ph * 2.0f);
            if (sz > 0.05f) lq_turtle(x, y - 8.0f * sz, 1.0f, sin_turns(lq_sw + (f32)i * 0.21f) * 0.7f + lq_str * (i == 0 ? 1.0f : 0.4f) + 0.2f * slope, sz);
        }
    }
    if (lq_st[LQ_BOUT] > 0.02f) {               /* BUBBLE: bubbles hold the outline of one big turtle around her */
        f32 bs = 3.2f, ox = 120.0f, oy = 130.0f, ba = lq_st[LQ_BOUT];
        for (i = 0; i < 84; i++) {
            f32 x, y, q = (f32)i;
            if (i < 44) { f32 a = q / 44.0f; x = ox + cos_turns(a) * 27.0f * bs; y = oy + sin_turns(a) * 17.0f * bs; }
            else if (i < 56) { f32 a = (q - 44.0f) / 12.0f; x = ox + (33.0f + 7.5f * cos_turns(a)) * bs; y = oy + (-4.0f + 5.5f * sin_turns(a)) * bs; }
            else { int f = (i - 56) / 7; f32 u = (f32)((i - 56) % 7) / 6.0f, fl2 = 0.5f * sin_turns(lq_sw);
                   f32 x0 = (f == 0 || f == 1) ? 14.0f : -21.0f, y0 = (f == 0 || f == 2) ? -12.0f : 10.0f;
                   f32 x1 = (f == 0 || f == 1) ? 6.0f - fl2 * 6.0f : -33.0f, y1 = (f == 0) ? -33.0f - fl2 * 9.0f : (f == 1) ? 38.0f + fl2 * 10.0f : (f == 2) ? -11.0f : 17.0f;
                   x = ox + lerpf(x0, x1, u) * bs; y = oy + lerpf(y0, y1, u) * bs; }
            x += 2.0f * sin_turns(t * 0.4f + q * 0.37f); y += 2.0f * sin_turns(t * 0.33f + q * 0.21f);
            { f32 r = 1.4f + 1.6f * twh(5800U + (uint32_t)i) + 1.2f * lev * sin_turns(t * 2.0f + q * 0.5f) * 0.5f; g_ring(x, y, maxf(1.0f, r + 0.6f), 1.1f, ba * (0.8f + 0.2f * sin_turns(t * 0.5f + q * 0.13f))); }
        }
    }
    if (lq_breath > 0.6f && wl > 0.0f && lq_y < wl + 22.0f * ts) g_ellipse(cx + d * 33.0f * ts, wl, 9.0f * ts, 2.2f, 1.0f, 0.7f);
    if (wl < 0.0f)                  /* TRENCH: her own bubbles rise in one long column, all the way up out of sight */
        for (i = 0; i < 16; i++) {
            f32 u = fractf(t * 0.07f + (f32)i / 16.0f), y = lq_y - 10.0f - u * (lq_y + 10.0f), x = lq_x + d * 12.0f + 5.0f * sin_turns(t * 0.5f + (f32)i * 0.4f) * u;
            g_ring(x, y, 0.8f + 2.6f * u, 0.9f, 0.7f * (1.0f - u * 0.6f));
        }
    /* bubbles */
    for (i = 0; i < LQB; i++) {
        LqB *b = &lqb[i];
        if (!b->live) continue;
        b->y -= dt * (16.0f + 6.0f * b->r);
        if (b->y < maxf(wl, -10.0f) + 2.0f) { b->live = 0; continue; }
        g_ring(b->x + 2.5f * sin_turns(t * 0.7f + b->ph), b->y, b->r, 1.0f, 0.8f);
    }
}

/* =========================================================================================================
 * 台東 TAITUNG (on URCHIN, the FM one). The sun out of the Pacific, people hand in hand, singing.
 * No pattern belonging to any one people is used here: plain figures only.
 *   K1 RATIO  how many waves run along the joined hands   K2 DEPTH  how high they run, how high a jump
 *   K3 FUZZ   the sun bristles                            K4 TAIL   the voice rings on: more rings, longer
 * ========================================================================================================= */
#define TDN 9
static f32 td_j[TDN], td_jv[TDN], td_m[TDN], td_mo[TDN], td_ring[5], td_idle, td_step, td_bal;
static uint32_t td_ser[NVOICE];
static int td_ri;

/* TAITUNG's eight sounds re-make the same shore: the sun, its rays, how the singers stand, step and lift their hands */
enum { TD_SUNY, TD_SUNR, TD_RAYS, TD_NRAY, TD_SPIN, TD_STEP, TD_JUMP, TD_ARMS, TD_ARC, TD_SPACE, TD_BAL, TD_FUZZ, TD_RING, TD_MOON, TD_NBAL, TD_DIAG, TD_BIG, TD_SRING, TD_PYR, TD_RIDE, TD_RIM, TD_NS };
static int16_t TDS[8][TD_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*           suny   sunr  rays  nray  spin  step  jump  arms  arc   space bal   fuzz  ring  moon  nbal  diag  big */
    /* HO: first light on the Pacific, everybody on the shore hand in hand */
    /* HO     */ {  600, 100, 100, 0, 100, 100, 0, 0, 0, 100, 100, 0, 0, 0, 0, 0, 0, 0,0,0,0},
    /* AH: harvest festival, the dancing ring goes right round the sun */
    /* AH     */ {  0, 110, 130, 200, 60, 80, 30, 60, 0, 100, 0, 0, 0, 0, 0, 0, 0, 100,0,0,0},
    /* HEY: they climb on each other's shoulders, four, three, two */
    /* HEY    */ {-4000, 80, 110, 0, 150, 160, 60, 30, 0, 100, 60, 10, 0, 0, 0, 0, 0, 0,100,0,0},
    /* HUM: the sun as big as the sky, half in the sea, the singers black against it */
    /* HUM    */ { 3400, 400, 25, -300, 20, 40, 0, -40, 0, 92, 0, 0, 0, 0, 0, 0, 0, 0,0,0,0},
    /* CHOIR: the sun comes up so big they stand along the top of it */
    /* CHOIR  */ { 4000, 260, 60, 200, 50, 60, 0, 40, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0,0,0,100},
    /* FLUTE: Luye balloon festival, each of them goes up under a balloon, still holding hands */
    /* FLUTE  */ { 2000, 80, 60, -300, 40, 70, 0, 0, 0, 86, 0, 0, 0, 0, 0, 0, 0, 0,0,100,0},
    /* BAMBOO: a long line of them walking up from the sea towards the mountain */
    /* BAMBOO */ {  0, 90, 100, 400, 120, 140, 0, 0, 0, 100, 70, 0, 0, 0, 0, 100, 0, 0,0,0,0},
    /* SHOUT: three of them step right up to you, big, hands joined, singing out */
    /* SHOUT  */ {-3000, 120, 160, 400, 160, 120, 40, 40, 0, 100, 40, 40, 0, 0, 0, 0, 100, 0,0,0,0},
};
static f32 td_st[TD_NS], td_spin, td_sc[TDN], td_al[TDN], td_silh;
SMALL void tw_taitung_draw(const Vis *vis)
{
    static const f32 DULAN[] = {-2, 104, 12, 90, 30, 76, 48, 82, 64, 94, 80, 104};
    static const f32 LUDAO[] = {196, 104, 204, 99, 214, 97, 224, 100, 230, 104};
    f32 dt = vis->dt, t = vis->t, ratio = vis->k[0], depth = vis->k[1], fuzz = vis->k[2], tail = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), sx = 122.0f, sy, r, hx[TDN], hy[TDN], waves = 1.0f + 5.0f * ratio;
    int i, nr;

    tw_style(td_st, TDS[vis->algo & 7], TD_NS, vis);
    sy = 96.0f + td_st[TD_SUNY]; r = (21.0f + 5.0f * lev) * td_st[TD_SUNR];
    nr = 6 + (int)(ratio * 12.0f + td_st[TD_NRAY]);
    fuzz = sat(fuzz + td_st[TD_FUZZ]);
    td_spin = fractf(td_spin + dt * 0.03f * td_st[TD_SPIN]);

    if (vis->fresh) {
        for (i = 0; i < TDN; i++) td_j[i] = td_jv[i] = td_m[i] = td_mo[i] = 0.0f;
        for (i = 0; i < 5; i++) td_ring[i] = 9.0f;
        for (i = 0; i < NVOICE; i++) td_ser[i] = vis->v[i].serial;
        td_idle = 0.8f;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != td_ser[i]) {
            td_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                int n = tw_pc(&vis->v[i]) * TDN / 12;
                td_jv[n] -= (40.0f + 90.0f * depth) * (0.5f + 0.5f * tw_vel(&vis->v[i]));
                td_m[n] = 1.0f;
                td_ring[td_ri] = 0.0f; td_ri = (td_ri + 1) % 5;
                td_idle = 3.0f;
            }
        }
    td_idle -= dt;
    if (td_idle <= 0.0f) {                       /* quiet: one of them cannot keep still */
        int n = (int)(rng_f(vis->rng) * ((f32)TDN - 0.01f));
        td_idle = 1.6f + 2.4f * rng_f(vis->rng);
        td_jv[n] -= 30.0f; td_m[n] = 0.5f;
    }
    td_step += dt * (0.16f + 0.5f * lev) * td_st[TD_STEP];
    td_bal = fractf(td_bal + dt * 0.012f);

    /* the sun: rays that turn, an edge that bristles with FUZZ, the voice going out from it in rings */
    for (i = 0; i < nr; i++) {
        f32 a = -0.5f * ((f32)i + 0.5f + td_spin) / (f32)nr, l = r + 8.0f + (10.0f + 34.0f * depth) * td_st[TD_RAYS] * (0.55f + 0.45f * sin_turns(t * 0.17f + (f32)i * 0.37f));
        g_line(sx + cos_turns(a) * (r + 5.0f), sy + sin_turns(a) * (r + 5.0f), sx + cos_turns(a) * l, sy + sin_turns(a) * l, 1.3f, 0.5f * (1.0f - 0.0f));
    }
    for (i = 0; i < 5; i++)
        if (td_ring[i] < 1.0f) {
            f32 rr = r + 6.0f + 120.0f * td_ring[i], a = 0.75f * (1.0f - td_ring[i]);
            g_arc(sx, sy, rr, 0.5f, 1.0f, 1.3f, a);
            td_ring[i] += dt / (0.7f + 3.0f * tail);
        }
    if (0.0f > 0.02f) tw_stars(50, 6200U, 100.0f, t, 0.7f * 0.0f);
    g_clip_bottom(104.0f);   /* (the sea is painted over everything below the horizon just after) */
    g_glow(sx, sy, minf(r * 3.0f, r + 48.0f), (0.34f + 0.4f * lev) * (1.0f - 0.6f * 0.0f));
    tw_pdisc(sx, sy, r, 0.8f - 0.55f * 0.0f);
    g_clip_bottom(-1.0f);
    if (0.0f > 0.02f) { g_ring(sx, sy, r, 1.3f, 0.0f); tw_pdisc(sx + r * 0.45f, sy - r * 0.2f, r * 0.85f, 0.0f); g_arc(sx + r * 0.45f, sy - r * 0.2f, r * 0.85f, 0.25f, 0.75f, 0.0f, 0.0f); }
    for (i = 0; i < 40; i++) {
        f32 a = -0.5f * (f32)i / 39.0f, j = fuzz * 9.0f * twh((uint32_t)i * 13U + (uint32_t)(t * 12.0f) * 7U);
        tw_l1(sx + cos_turns(a) * r, sy + sin_turns(a) * r, sx + cos_turns(a) * (r + 1.0f + j), sy + sin_turns(a) * (r + 1.0f + j), 0.9f);
    }
    /* the Pacific, Dulan mountain, Green Island far out */
    tw_prect(-(f32)G_BASE_X, 104.0f, 240.0f + 2.0f * (f32)G_BASE_X, 136.0f, 0.0f);
    tw_wide(104.0f, 104.0f, 1.0f, 0.5f);
    tw_land(DULAN, 6, 104.0f, 0.04f); g_poly(DULAN, 6, 0, 1.3f, 0.6f);
    g_poly(LUDAO, 5, 0, 1.0f, 0.35f);
    for (i = 0; i < 5; i++)
        if (td_ring[i] < 1.0f) { f32 rr = r + 6.0f + 120.0f * td_ring[i]; g_ellipse(sx, 104.0f, rr, rr * 0.16f, 1.0f, 0.35f * (1.0f - td_ring[i])); }
    for (i = 0; i < 34; i++) {
        f32 h = twh(6000U + (uint32_t)i), y = 108.0f + 58.0f * h * h + 0.0f, w = 3.0f + 10.0f * h, x = i < 12 ? sx + (twh(6100U + (uint32_t)i) - 0.5f) * (10.0f + 60.0f * h) : (twh(6200U + (uint32_t)i) * (240.0f + 2.0f * (f32)G_BASE_X) - (f32)G_BASE_X);
        tw_hl(x - w, x + w, y, 1.0f, (i < 12 ? 0.6f : 0.25f) * (0.4f + 0.6f * sin_turns(t * (0.3f + 0.4f * h) + h * 7.0f)));
    }
    /* a hot-air balloon from Luye, always somewhere in the sky */
    {
      int b, nb = 1 + (int)(0.0f + 0.5f);
      for (b = 0; b < nb; b++) {
        f32 hb = twh(6300U + (uint32_t)b), bx = -20.0f + 280.0f * fractf(td_bal * (1.0f + 0.4f * hb) + (f32)b * 0.19f + 0.3f * hb), by = 40.0f + 8.0f * sin_turns(t * 0.05f + hb) + (f32)(b % 3) * 16.0f - 10.0f * (f32)(b > 0);
        f32 bs = td_st[TD_BAL] * (b ? 0.55f + 0.7f * hb : 1.0f) * sat(0.0f + 1.0f - (f32)b);
        if (bs < 0.05f) continue;
        g_ellipse(bx, by, 8.0f * bs, 9.0f * bs, 1.2f, 0.6f); g_ellipse(bx, by, 3.5f * bs, 9.0f * bs, 0.9f, 0.4f);
        g_line(bx - 5.0f * bs, by + 7.0f * bs, bx - 2.0f * bs, by + 14.0f * bs, 0.8f, 0.5f); g_line(bx + 5.0f * bs, by + 7.0f * bs, bx + 2.0f * bs, by + 14.0f * bs, 0.8f, 0.5f);
        g_rect(bx - 2.5f * bs, by + 14.0f * bs, 5.0f * bs, 3.5f * bs, 0.6f);
      }
    }
    /* the shore, and everybody on it */
    {
        f32 xy[34];
        int j;
        for (j = 0; j < 17; j++) { xy[j * 2] = (f32)j * 15.0f; xy[j * 2 + 1] = 170.0f + 2.0f * sin_turns((f32)j * 0.11f + t * 0.1f); }
        g_poly(xy, 17, 0, 1.2f, 0.4f);
    }
    for (i = 0; i < TDN; i++) {
        spring_z(&td_j[i], &td_jv[i], 0.0f, 13.0f, 0.3f, dt);
        td_m[i] = maxf(0.0f, td_m[i] - dt / (0.4f + 2.0f * tail));
        td_mo[i] += (td_m[i] - td_mo[i]) * minf(1.0f, dt * (td_m[i] > td_mo[i] ? 16.0f : 6.0f));   /* the jaw: opens fast, closes softly */
        {   f32 u = ((f32)i + 0.5f) / (f32)TDN;
            hx[i] = 120.0f + ((f32)i - 4.0f) * 24.0f * td_st[TD_SPACE] + 4.0f * sin_turns(td_step);
            hy[i] = 186.0f - 6.0f * sin_turns(0.5f * u) - 0.0f * 22.0f * sin_turns(0.5f * u) + minf(0.0f, td_j[i])
                  - td_st[TD_JUMP] * 7.0f * maxf(0.0f, sin_turns(td_step * 2.0f + (f32)i * 0.5f));   /* the circle dance */
            if (0.0f > 0.01f) {   /* AH: the ring closes and turns */
                f32 a = u + td_step * 0.08f;
                hx[i] = lerpf(hx[i], 120.0f + 92.0f * cos_turns(a), 0.0f); hy[i] = lerpf(hy[i], 172.0f + 26.0f * sin_turns(a) + minf(0.0f, td_j[i]), 0.0f);
            }
            if (td_st[TD_DIAG] > 0.01f) {   /* BAMBOO: the long walk up the beach */
                hx[i] = lerpf(hx[i], 214.0f - (f32)i * 23.0f + 4.0f * sin_turns(td_step), td_st[TD_DIAG]); hy[i] = lerpf(hy[i], 200.0f - (f32)i * 7.0f + minf(0.0f, td_j[i]), td_st[TD_DIAG]);
            }
        }
    }
    {   /* the nine are the pieces: a ring round the sun, a shoulder pyramid, balloon riders, a line along the sun's rim */
        f32 wa = td_st[TD_SRING], wp = td_st[TD_PYR], wr = td_st[TD_RIDE], wm = td_st[TD_RIM];
        for (i = 0; i < TDN; i++) {
            f32 X = hx[i], Y = hy[i], jy = minf(0.0f, td_j[i]), k;
            int row = i < 4 ? 0 : i < 7 ? 1 : 2, col = i < 4 ? i : i < 7 ? i - 4 : i - 7;
            f32 a = (f32)i / (f32)TDN + td_step * 0.03f, ma = 0.56f + 0.38f * (f32)i / (f32)(TDN - 1), R = r + 1.0f;
            X = lerpf(X, sx + cos_turns(a) * (r + 46.0f), wa); Y = lerpf(Y, sy - 14.0f + sin_turns(a) * (r + 46.0f) + jy, wa);
            X = lerpf(X, 120.0f + ((f32)col - 0.5f * (f32)(3 - row)) * 30.0f, wp); Y = lerpf(Y, 186.0f - (f32)row * 37.0f + jy * (row == 2 ? 1.0f : 0.3f), wp);
            k = (f32)i - 4.0f;
            X = lerpf(X, 120.0f + k * 25.0f + 6.0f * sin_turns(t * 0.04f + (f32)i * 0.3f), wr); Y = lerpf(Y, 116.0f - 22.0f * cos_turns(k / 10.0f) * 1.6f + 6.0f * sin_turns(t * 0.06f + (f32)i * 0.21f) + jy, wr);
            X = lerpf(X, sx + cos_turns(ma) * R, wm); Y = lerpf(Y, sy + sin_turns(ma) * R - 29.0f + jy, wm);
            hx[i] = X; hy[i] = Y;
        }
    }
    {   /* SHOUT: three of them right up at you, faces filling the frame, singing; the rest step aside */
        f32 bq = td_st[TD_BIG], sil = sat((td_st[TD_SUNR] - 2.0f) * 0.6f);
        for (i = 0; i < TDN; i++) {
            f32 k = (f32)(i - 4);
            td_sc[i] = (1.0f + bq * (absf(k) <= 1.0f ? 4.4f : 0.0f)) * (1.0f - 0.25f * td_st[TD_SRING] - 0.25f * td_st[TD_RIDE] - 0.3f * td_st[TD_RIM] - 0.1f * td_st[TD_PYR]);
            td_al[i] = 1.0f - bq * (absf(k) <= 1.0f ? 0.0f : 1.0f);
            hx[i] = lerpf(hx[i], 120.0f + k * 82.0f, bq * (absf(k) <= 1.0f ? 1.0f : 0.0f));
            hy[i] = lerpf(hy[i], 112.0f + 6.0f * (f32)(i & 1) + minf(0.0f, td_j[i]) * 1.5f - td_st[TD_JUMP] * 10.0f * maxf(0.0f, sin_turns(td_step * 2.0f + (f32)i * 0.5f)), bq * (absf(k) <= 1.0f ? 1.0f : 0.0f));
        }
        td_silh = sil;
    }
    for (i = 0; i < TDN; i++) {                  /* the joined hands: a wave runs along them */
        f32 x = hx[i], y = hy[i], st = sin_turns(td_step + (f32)i * 0.5f), m = td_m[i], S = td_sc[i], A = td_al[i], fillk = 1.0f - td_silh;
        if (A < 0.02f) continue;
        g_dim(A);
        if (td_st[TD_RIDE] > 0.02f) {   /* FLUTE: the balloon over each head */
            f32 bs = 1.25f * S, by = y - 30.0f * S, q = td_st[TD_RIDE];
            { f32 d0 = g_dim_now(); g_dim(d0 * q); tw_pell(x, by, 9.0f * bs, 10.0f * bs, 0.08f); g_dim(d0); }
            g_ellipse(x, by, 9.0f * bs, 10.0f * bs, 1.2f, 0.75f * q); g_ellipse(x, by, 3.8f * bs, 10.0f * bs, 0.9f, 0.45f * q);
            g_line(x - 5.5f * bs, by + 8.0f * bs, x - 7.0f * S, y + 12.0f * S, 0.8f, 0.6f * q); g_line(x + 5.5f * bs, by + 8.0f * bs, x + 7.0f * S, y + 12.0f * S, 0.8f, 0.6f * q);   /* the ropes go down past them to the basket */
        }
        if (i + 1 < TDN && td_al[i + 1] > 0.02f && !(td_st[TD_PYR] > 0.5f && (i == 3 || i == 6))) {
            f32 S2 = td_sc[i + 1], mx = (hx[i] + hx[i + 1]) * 0.5f, my = (hy[i] + hy[i + 1]) * 0.5f + (17.0f - ((2.0f + 9.0f * depth) * sin_turns(t * 0.5f + (f32)i * waves / (f32)TDN) + 6.0f * (td_m[i] + td_m[i + 1]) + td_st[TD_ARMS] * 16.0f) * (1.0f - 0.9f * td_st[TD_BIG] * ((i == 3 || i == 4) ? 1.0f : 0.0f))) * (S + S2) * 0.5f;   /* (SHOUT: the three up close keep their joined hands low, else an arm stands up like a stick) */
            g_line(x + 5.0f * S, y + 9.0f * S, mx, my, 1.6f * S, 0.9f);
            g_line(hx[i + 1] - 5.0f * S2, hy[i + 1] + 9.0f * S2, mx, my, 1.6f * S2, 0.9f);
        }
        if (i == TDN - 1 && td_st[TD_SRING] > 0.02f && td_al[0] > 0.02f) {   /* AH: the ring closes: the last takes the first one's hand */
            f32 S2 = td_sc[0], mx = (x + hx[0]) * 0.5f, my = (y + hy[0]) * 0.5f + 14.0f * (S + S2) * 0.5f;
            g_line(x + 5.0f * S, y + 9.0f * S, mx, my, 1.6f * S, 0.9f * td_st[TD_SRING]);
            g_line(hx[0] - 5.0f * S2, hy[0] + 9.0f * S2, mx, my, 1.6f * S2, 0.9f * td_st[TD_SRING]);
        }
        if (td_st[TD_BIG] > 0.3f && (i == 3 || i == 5)) {   /* SHOUT up close: the outer arm, free, rising with the voice */
            f32 sd = i == 3 ? -1.0f : 1.0f, up = sat(0.3f + 1.2f * m), hx2 = x + sd * (11.0f + 3.0f * up) * S, hy2 = y + (22.0f - 30.0f * up) * S;
            f32 ex = x + sd * 10.0f * S, ey = y + (14.0f - 6.0f * up) * S;
            g_dim(A * sat((td_st[TD_BIG] - 0.3f) * 3.0f));
            g_line(x + sd * 5.0f * S, y + 9.0f * S, ex, ey, 1.6f * S, 0.9f); g_line(ex, ey, hx2, hy2, 1.6f * S, 0.9f);
            g_disc(hx2, hy2, 1.3f * S, 0.9f);
            g_dim(A);
        }
        tw_pdisc(x, y, 5.5f * S, (0.12f + 0.5f * m) * fillk);
        g_ring(x, y, 5.5f * S, 1.4f * maxf(1.0f, S * 0.8f), 1.0f);
        if (td_st[TD_BIG] > 0.3f && m > 0.04f) {   /* SHOUT: the song goes out of each of them as rings up to the sun; the louder, the further */
            f32 pp;
            for (pp = 0.0f; pp < 3.0f; pp += 1.0f) { f32 u = fractf(t * 0.9f + pp / 3.0f + (f32)i * 0.21f); g_arc(x, y + 2.0f * S - 40.0f * u * m * S, (6.0f + 30.0f * u) * S * (0.5f + 0.5f * m), 0.62f, 0.88f, 1.2f, m * td_st[TD_BIG] * (1.0f - u)); }
        }
        if (td_silh < 0.5f) {
            g_disc(x - 2.0f * S, y - 1.0f * S, 0.8f * S, 1.0f); g_disc(x + 2.0f * S, y - 1.0f * S, 0.8f * S, 1.0f);
            {   /* the mouth sings: low voices (left) open wide "ah", high voices (right) round "oo"; a little vibrato while held */
                f32 pq = (f32)i / (f32)(TDN - 1), mo = maxf(td_mo[i], 0.3f * td_st[TD_BIG] * (0.5f + 0.5f * sin_turns(t * 1.3f + (f32)i)));
                mo *= 1.0f + 0.12f * sin_turns(t * 5.5f + (f32)i * 0.37f) * (mo > 0.2f ? 1.0f : 0.0f);
                if (mo > 0.06f) g_ellipse(x, y + (2.2f + 0.5f * mo) * S, (2.1f - 0.9f * pq) * (0.7f + 0.3f * mo) * S, (0.4f + 2.6f * mo * (0.8f + 0.4f * pq) * (1.0f + 0.4f * td_st[TD_BIG])) * S, 1.0f, 1.0f);
                else tw_hl(x - 1.5f * S, x + 1.5f * S, y + 2.5f * S, 1.0f, 0.9f);
            }
        }
        {   /* festival dress, outline only (no pattern of any people): men a short skirt, women a long one and long hair;
             * on the heads in turn a tall feather crown, a flower garland, a headband. Feathers and hems swing as they dance. */
            f32 q[8], hem = lerpf((i & 1) ? 34.0f : 22.0f, 22.0f, td_st[TD_RIDE]), sw = (st * 1.5f + 3.0f * m) * S, fw = (i & 1) ? 8.0f : 7.0f;
            int hd = i % 3;
            q[0] = x - 5.0f * S; q[1] = y + 8.0f * S; q[2] = x + 5.0f * S; q[3] = y + 8.0f * S; q[4] = x + fw * S + sw; q[5] = y + hem * S; q[6] = x - fw * S + sw; q[7] = y + hem * S;
            tw_shape(q, 4, 1, (0.22f + 0.5f * m) * fillk, 1.3f * maxf(1.0f, S * 0.8f), 0.95f); tw_hl(x - 5.4f * S, x + 5.4f * S, y + 14.0f * S, 1.0f * S, 0.6f);
            if ((i & 1) && !(td_st[TD_BIG] > 0.3f && i >= 3 && i <= 5)) g_line(x + 5.8f * S, y - 1.5f * S, x + 6.8f * S - 0.5f * sw, y + 10.0f * S, 1.6f * S, 0.8f);   /* her hair down her back (not up close: it read as a pole) */
            if (hd == 0) { int f; for (f = -2; f <= 2; f++) g_line(x + (f32)f * 2.2f * S, y - 4.5f * S, x + (f32)f * 4.0f * S + 0.4f * sw, y - (13.0f - absf((f32)f) * 1.8f + 3.0f * m) * S, 1.3f * S, 0.85f); }   /* feather crown (sw is already scaled) */
            else if (hd == 1) { int f; for (f = 0; f < 5; f++) g_disc(x + (-4.4f + (f32)f * 2.2f) * S, y - (4.6f + 1.2f * (1.0f - absf((f32)f - 2.0f) * 0.5f)) * S, 1.3f * S, 0.9f); }   /* flower garland */
            else { tw_hl(x - 5.4f * S, x + 5.4f * S, y - 3.0f * S, 1.4f * S, 0.9f); { f32 dr = (td_st[TD_BIG] > 0.5f && i > 4) ? 1.0f : -1.0f; g_line(x + dr * 5.0f * S, y - 3.0f * S, x + dr * (9.0f * S + 0.5f * sw), y + 2.0f * S, 1.0f * S, 0.7f); } }   /* headband, its tail behind (SHOUT: away from the one beside her) */
            tw_vl(x, y + 5.5f * S, y + 8.0f * S, 2.0f * S, 0.95f);
            {   /* legs bare; a man wears the Amis half-chaps: a panel down the front of each leg, tied on, the back of the thigh open (no trousers) */
                f32 la = 0.9f * (1.0f - td_st[TD_RIDE]), fx0 = x - (4.0f + st * 3.0f) * S, fy0 = y + (40.0f - maxf(0.0f, st) * 3.0f) * S, fx1 = x + (4.0f - st * 3.0f) * S, fy1 = y + (40.0f - maxf(0.0f, -st) * 3.0f) * S;
                g_line(x - 3.0f * S, y + hem * S, fx0, fy0, 1.8f * S, la);
                g_line(x + 3.0f * S, y + hem * S, fx1, fy1, 1.8f * S, la);
                if (!(i & 1) && la > 0.02f) {
                    int j;
                    for (j = 0; j < 2; j++) {
                        f32 lx0 = j ? x + 3.0f * S : x - 3.0f * S, lx1 = j ? fx1 : fx0, ly1 = j ? fy1 : fy0, u0 = 0.2f, u1 = 0.85f, ax = lerpf(lx0, lx1, u0), ay = lerpf(y + hem * S, ly1, u0), bx = lerpf(lx0, lx1, u1), by = lerpf(y + hem * S, ly1, u1), pw = 2.4f * S, cp[8];
                        cp[0] = ax - pw; cp[1] = ay; cp[2] = ax + pw; cp[3] = ay; cp[4] = bx + pw * 0.8f; cp[5] = by; cp[6] = bx - pw * 0.8f; cp[7] = by;
                        tw_shape(cp, 4, 1, (0.25f + 0.4f * m) * fillk, 1.0f * S, la);
                        tw_hl(lerpf(ax, bx, 0.3f) - pw, lerpf(ax, bx, 0.3f) + pw, lerpf(ay, by, 0.3f), 0.8f * S, 0.6f * la);   /* the ties */
                        tw_hl(lerpf(ax, bx, 0.7f) - pw, lerpf(ax, bx, 0.7f) + pw, lerpf(ay, by, 0.7f), 0.8f * S, 0.6f * la);
                    }
                    for (j = 0; j < 3; j++) g_disc(x + (j - 1) * 3.0f * S + 0.6f * sw, y + (hem + 2.0f + (f32)(j & 1)) * S, 0.9f * S, 0.8f * la);   /* the hip bells */
                    g_line(x - 5.0f * S, y + 9.0f * S, x + 5.0f * S, y + 15.0f * S, 1.6f * S, 0.7f);   /* the cloth knotted over one shoulder */
                }
            }
        }
        if (m > 0.2f) { g_arc(x, y - 4.0f * S, (9.0f + 6.0f * (1.0f - m)) * S, 0.62f, 0.88f, 1.0f, 0.7f * m); }
        if (td_st[TD_RIDE] > 0.02f) {   /* FLUTE: each stands in a balloon's basket, waist-deep */
            f32 q = td_st[TD_RIDE], d0 = g_dim_now();
            g_dim(d0 * q);
            tw_prect(x - 7.5f * S, y + 12.0f * S, 15.0f * S, 13.0f * S, 0.22f);
            tw_hl(x - 7.5f * S, x + 7.5f * S, y + 12.0f * S, 1.4f * S, 0.95f); tw_hl(x - 7.5f * S, x + 7.5f * S, y + 25.0f * S, 1.2f * S, 0.8f);
            tw_vl(x - 7.5f * S, y + 12.0f * S, y + 25.0f * S, 1.2f * S, 0.8f); tw_vl(x + 7.5f * S, y + 12.0f * S, y + 25.0f * S, 1.2f * S, 0.8f);
            tw_hl(x - 7.0f * S, x + 7.0f * S, y + 18.5f * S, 0.8f * S, 0.4f);   /* the weave */
            g_dim(d0);
        }
        g_dim(1.0f);
    }
}

/* =========================================================================================================
 * 九份 JIUFEN (on COZY, the electric piano). Looking up Shuqi Road in the drizzle: twelve lanterns, twelve notes.
 *   K1 DUST    drizzle in the lantern light      K2 WOW   the lanterns wobble out of step
 *   K3 MUFFLE  the mountain fog comes down       K4 SWAY  they all swing together
 * ========================================================================================================= */
static f32 jf_l[12], jf_sw[12], jf_swv[12], jf_idle, jf_cx, jf_cto, jf_tail, jf_tailv, jf_fog, jf_walk;
static uint32_t jf_ser[NVOICE];

static SMALL void jf_lantern(f32 x, f32 y, f32 s, f32 ang, f32 lit)
{
    f32 lx = x + ang * 14.0f * s, ly = y + 12.0f * s;
    g_line(x, y, lx, ly - 6.0f * s, 0.9f, 0.5f);
    g_glow(lx, ly, 20.0f * s, 0.1f + 0.5f * lit);
    tw_pell(lx, ly, 5.6f * s, 6.6f * s, 0.14f + 0.8f * lit);
    g_ellipse(lx, ly, 5.6f * s, 6.6f * s, 1.1f, 0.95f);
    if (s > 0.7f) { g_ellipse(lx, ly, 2.4f * s, 6.6f * s, 0.8f, 0.35f); }
    tw_hl(lx - 2.6f * s, lx + 2.6f * s, ly - 6.4f * s, 1.4f, 0.9f);
    tw_hl(lx - 2.6f * s, lx + 2.6f * s, ly + 6.4f * s, 1.4f, 0.9f);
    g_line(lx, ly + 6.6f * s, lx + ang * 4.0f * s, ly + 12.0f * s, 0.9f, 0.6f);
}

/* JIUFEN's eight sounds play with the same twelve red lanterns, the tea houses, the stair and its cats:
 * the lanterns leave the eaves and hang in other shapes - one long garland, a turning ring, a single huge
 * one, rows strung across the street, a line coming down the stair at you, a staircase they hop along. */
enum { JF_WIN, JF_FLICK, JF_RAIN, JF_FOG, JF_LSW, JF_LGLOW, JF_CHASE, JF_STARS, JF_CAT, JF_MTN, JF_REFL, JF_DUSK, JF_CATS,
       JF_GAR, JF_RING, JF_BIG, JF_ROWS, JF_COL, JF_HOP, JF_LOW, JF_BLD, JF_STAIR, JF_SEA, JF_BCAT, JF_NS };
static int16_t JFS[8][JF_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*             win   flick rain  fog   lsw   lglow chase stars cat   mtn   refl  dusk  cats  gar   ring  big   rows  col   hop   low   bld */
    /* TEAHOUSE: the lanterns on the tea-house eaves up the stair, the cat on the step */
    /* TEAHOUSE */ {100, 0, 0, 0, 0, 20, 0, 100, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100,0,0},
    /* RADIO: all twelve on one long string draped across the sky, swinging like a dial needle */
    /* RADIO    */ {80, 100, 0, 0, 50, 10, 0, 100, 0, 60, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 70, 100,0,0},
    /* RAIN: the street goes; one lantern, huge, alone in the rain, the others sparks round the top */
    /* RAIN     */ {40, 0, 100, 0, 10, 20, 0, 0, 0, 30, 0, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0,0,0},
    /* GRAMO: the stair cat sits right up close, the lanterns going round its head like a record */
    /* GRAMO    */ {50, 0, 0, 0, 0, 15, 0, 100, 0, 40, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 12, 10,0,100},
    /* LANTERN: from far off: the whole hillside town over the sea, Keelung mountain, the lanterns a thread of light up the slope */
    /* LANTERN  */ {80, 0, 0, 0, 10, 85, 0, 80, 0, 100, 30, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,100,0},
    /* FOG: one line of them down the middle of the stair, coming at you out of the mountain fog */
    /* FOG      */ {60, 0, 20, 55, 0, 20, 0, 0, 0, 40, 0, 0, 0, 0, 0, 0, 0, 100, 0, 0, 60, 100,0,0},
    /* MUSICBOX: they line up as a staircase of their own and hop it one after another, like a music box drum */
    /* MUSICBOX */ {50, 0, 0, 0, 15, 0, 100, 160, 0, 60, 0, 0, 0, 0, 0, 0, 0, 0, 100, 0, 8, 0,0,0},
    /* OLDTOWN: they come down low in a row and the cats of the old mining town sit under every one */
    /* OLDTOWN  */ {60, 0, 0, 0, 0, 20, 0, 40, 100, 50, 0, 0, 0, 0, 0, 0, 0, 0, 0, 100, 70, 100,0,0},
};
static f32 jf_st[JF_NS], jf_ring, jf_hop;
SMALL void tw_jiufen_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, dust = vis->k[0], wow = vis->k[1], muffle = vis->k[2], sway = vis->k[3];
    f32 lev, all, fogy;
    int i, nd;

    tw_style(jf_st, JFS[vis->algo & 7], JF_NS, vis);
    lev = sat(vis->level * 3.0f);
    all = (sway + jf_st[JF_LSW]) * 0.5f * sin_turns(t * 0.33f);
    dust = sat(dust + jf_st[JF_RAIN]);
    muffle = sat((muffle - 0.5f) * 2.0f + jf_st[JF_FOG]);   /* the fog bands only in FOG, or with MUFFLE past half */
    nd = 4 + (int)(dust * 60.0f);
#define JF_EX(y, side) (120.0f + (side) * (10.0f + ((y) - 62.0f) * 0.27f))     /* the edge of the stair at height y */

    if (vis->fresh) {
        for (i = 0; i < 12; i++) jf_l[i] = jf_sw[i] = jf_swv[i] = 0.0f;
        for (i = 0; i < NVOICE; i++) jf_ser[i] = vis->v[i].serial;
        jf_idle = 0.8f; jf_cx = 128.0f; jf_cto = 128.0f; jf_tail = jf_tailv = 0.0f; jf_fog = muffle;
        tw_parts_clear();
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != jf_ser[i]) {
            jf_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                int n = tw_pc(&vis->v[i]);
                jf_l[n] = 1.0f; jf_swv[n] += (n & 1 ? 2.2f : -2.2f) * (0.4f + tw_vel(&vis->v[i]));
                if (jf_st[JF_BIG] > 0.5f) { jf_l[11] = maxf(jf_l[11], 0.6f); jf_swv[11] += (n < 6 ? -6.0f : 6.0f) * (0.4f + tw_vel(&vis->v[i])); tw_emit(26.0f + 188.0f * tw_pf(vis->v[i].pitch), 206.0f + 20.0f * rng_f(vis->rng), 0.0f, 0.0f, 2); }   /* RAIN: every note swings the big lantern its way, lights the rain round it, rings a puddle on the stair */
                jf_tailv += 6.0f; jf_idle = 3.0f;
            }
        }
    jf_idle -= dt;
    if (jf_idle <= 0.0f) {                       /* quiet: the cat crosses the step, or one lantern stirs */
        jf_idle = 2.4f + 3.0f * rng_f(vis->rng);
        if (rng_f(vis->rng) < 0.6f + 0.4f * jf_st[JF_CAT]) jf_cto = jf_cto > 120.0f ? 100.0f - 50.0f * jf_st[JF_CAT] : 140.0f + 30.0f * jf_st[JF_CAT];
        else jf_swv[(int)(rng_f(vis->rng) * 11.99f)] += 1.6f;
    }
    tw_ease(&jf_fog, muffle, 2.0f, dt);
    spring_z(&jf_tail, &jf_tailv, 0.0f, 5.0f, 0.3f, dt);

    /* Keelung mountain over the roofs, a few stars */
    tw_stars(12 + (int)(10.0f * jf_st[JF_STARS]), 7001U, 50.0f, t, minf(1.0f, 0.4f * (1.0f - jf_fog) * jf_st[JF_STARS]));
    if (0.0f > 0.02f) {   /* OLDTOWN: at the top of the stair the sun goes down into the sea */
        f32 dk = 0.0f;
        g_glow(120.0f, 58.0f, 60.0f, 0.35f * dk);
        g_paint_in(dk); g_disc(120.0f, 56.0f, 12.0f, 0.75f); g_paint_out();
        tw_hl(40.0f, 200.0f, 62.0f, 1.0f, 0.6f * dk);
        for (i = 0; i < 5; i++) tw_hl(120.0f - 10.0f + (f32)i * 1.5f, 120.0f + 10.0f - (f32)i * 1.5f, 65.0f + (f32)i * 3.0f, 1.0f, 0.5f * dk * (1.0f - 0.15f * (f32)i));
    }
    g_arc(150.0f, 96.0f, 70.0f, 0.56f, 0.94f, 1.2f, 0.3f * jf_st[JF_MTN] * (1.0f - jf_st[JF_SEA]));
    if (jf_st[JF_SEA] > 0.02f) {   /* LANTERN: the whole town from far off: Keelung mountain, the sea, the houses down the hill */
        static const f32 KM[] = {-4, 150, 26, 124, 52, 92, 64, 82, 76, 90, 104, 128, 132, 150};
        f32 q = jf_st[JF_SEA];
        g_dim(q);
        tw_land(KM, 7, 150.0f, 0.05f); g_poly(KM, 7, 0, 1.3f, 0.6f);
        tw_wide(150.0f, 150.0f, 1.0f, 0.5f);
        for (i = 0; i < 10; i++) { f32 y = 156.0f + (f32)i * 8.0f, x = fractf(twh(7400U + (uint32_t)i) + t * 0.01f) * 200.0f; tw_hl(x, x + 10.0f + 20.0f * twh(7410U + (uint32_t)i), y, 1.0f, 0.2f); }
        g_line(96.0f, 240.0f, 297.0f, 0.0f, 1.2f, 0.5f);   /* the hillside runs on out of the top of the frame (on a wide screen too) */
        for (i = 0; i < 46 + G_BASE_X / 2; i++) {   /* the houses stacked up the hill, windows lit, right out to the edge */
            f32 h = twh(7420U + (uint32_t)i), v = twh(7430U + (uint32_t)i), y = 86.0f + 150.0f * v, xl = 96.0f + (240.0f - y) * 0.84f, x = xl + 6.0f + (244.0f + (f32)G_BASE_X - xl) * h, w = 7.0f + 6.0f * twh(7440U + (uint32_t)i), hh = 5.0f + 4.0f * h;
            if (x + w > 244.0f + (f32)G_BASE_X) x = 244.0f + (f32)G_BASE_X - w;
            tw_prect(x, y - hh, w, hh, 0.05f);
            g_line(x - 1.0f, y - hh, x + w * 0.5f, y - hh - 3.0f, 0.8f, 0.5f); g_line(x + w + 1.0f, y - hh, x + w * 0.5f, y - hh - 3.0f, 0.8f, 0.5f);
            { f32 jl = jf_l[(int)(v * 11.99f)]; g_disc(x + w * 0.5f, y - hh * 0.5f, 0.9f + 1.2f * jl, minf(1.0f, 0.3f + 0.5f * twh((uint32_t)(t * 0.3f) + (uint32_t)i * 7U) + 0.8f * jl)); if (jl > 0.05f) g_glow(x + w * 0.5f, y - hh * 0.5f, 8.0f, 0.4f * jl); }   /* the houses at the height of the lantern that sounds light up with it */
        }
        g_dim(1.0f);
    }
    /* the tea houses, storey on storey, either side */
    for (i = 0; i < 4; i++) {
        f32 fi = (f32)i, yt = 58.0f + fi * fi * 9.0f + fi * 18.0f, h = 30.0f + fi * 14.0f, side;
        for (side = -1.0f; side <= 1.0f; side += 2.0f) {
            f32 xe = JF_EX(yt + h, side) + side * 4.0f, xo = side < 0.0f ? -4.0f - (f32)G_BASE_X : 244.0f + (f32)G_BASE_X, fk = (0.7f + 0.3f * sin_turns(t * 0.23f + fi * 0.3f + side * 0.2f)) * jf_st[JF_WIN];
            g_dim(jf_st[JF_BLD]);
            f32 w = absf(xo - xe), x0 = minf(xo, xe);
            int k, nw = 2 + i / 2;
            if (jf_st[JF_BLD] > 0.05f) { tw_prect(x0, yt, w, h + 200.0f, 0.022f); }
            g_line(xe - side * 2.0f, yt, xo, yt - 2.0f - fi, 1.8f, 0.75f);                     /* the eave, turned up at the stair end */
            g_line(xe - side * 2.0f, yt, xe - side * 9.0f, yt - 5.0f - fi, 1.4f, 0.75f);
            tw_vl(xe, yt + 2.0f, yt + h, 1.0f, 0.35f);
            tw_l1(xe, yt + h * 0.62f, xo, yt + h * 0.62f - 1.0f, 0.4f);                 /* the balcony rail */
            for (k = 0; k < nw; k++) {
                f32 wx = xe + side * (10.0f + (f32)k * (w - 14.0f) / (f32)nw), ww = (w - 20.0f) / (f32)nw * 0.6f * side;
                if (jf_st[JF_BLD] > 0.05f) { tw_prect(minf(wx, wx + ww), yt + h * 0.16f, absf(ww), h * 0.36f, minf(1.0f, (0.12f + 0.3f * lev + 0.55f * maxf(jf_l[(i * 3 + k) % 12], jf_l[(i * 3 + k + (side > 0.0f ? 6 : 0)) % 12])) * fk * (1.0f + jf_st[JF_FLICK] * (1.6f * twh((uint32_t)(t * 9.0f) * 13U + (uint32_t)(k + i * 5) * 7U + (side > 0.0f ? 3U : 0U)) - 0.6f)))); }
                tw_vl(wx + ww * 0.5f, yt + h * 0.16f, yt + h * 0.52f, 0.8f, 0.3f);
            }
            g_dim(1.0f);
        }
    }
    /* the stair */
    g_dim(jf_st[JF_STAIR]);
    g_mode(G_PAINT);
    if (jf_st[JF_STAIR] > 0.05f) { f32 q[8]; q[0] = JF_EX(62.0f, -1.0f); q[1] = 62.0f; q[2] = JF_EX(62.0f, 1.0f); q[3] = 62.0f; q[4] = JF_EX(240.0f, 1.0f); q[5] = 240.0f; q[6] = JF_EX(240.0f, -1.0f); q[7] = 240.0f; g_fill(q, 4, 0.012f); }
    g_mode(G_MAX);
    g_line(JF_EX(62.0f, -1.0f), 62.0f, JF_EX(240.0f, -1.0f), 240.0f, 1.2f, 0.5f);
    g_line(JF_EX(62.0f, 1.0f), 62.0f, JF_EX(240.0f, 1.0f), 240.0f, 1.2f, 0.5f);
    for (i = 0; i < 15; i++) {
        f32 u = (f32)i / 14.0f, y = 62.0f + 178.0f * u * (0.35f + 0.65f * u);
        tw_hl(JF_EX(y, -1.0f), JF_EX(y, 1.0f), y, 1.0f, 0.16f + 0.3f * u);
    }
    if (0.0f > 0.02f) {   /* OLDTOWN: more cats, each on its own step, a tail going now and then */
        static const f32 CP[] = {104.0f, 120.0f, 1.0f, 136.0f, 150.0f, -1.0f, 92.0f, 176.0f, 1.0f, 150.0f, 222.0f, -1.0f, 112.0f, 96.0f, -1.0f};
        for (i = 0; i < 5; i++) {
            f32 x = CP[i * 3], y = CP[i * 3 + 1], d = CP[i * 3 + 2], sc = 0.55f + 0.45f * (y - 96.0f) / 126.0f, a = 0.0f * 0.85f, sw = 2.5f * sin_turns(t * 0.15f + (f32)i * 0.37f);
            g_mode(G_PAINT); g_ellipse(x, y - 6.0f * sc, 6.0f * sc, 6.0f * sc, 0.0f, a); g_disc(x + d * 3.5f * sc, y - 13.5f * sc, 3.8f * sc, a); g_mode(G_MAX);
            g_line(x + d * 0.3f * sc, y - 15.5f * sc, x + d * 1.3f * sc, y - 19.5f * sc, 1.1f, a); g_line(x + d * 6.7f * sc, y - 15.5f * sc, x + d * 5.7f * sc, y - 19.5f * sc, 1.1f, a);
            g_line(x - d * 5.5f * sc, y - 4.0f * sc, x - d * 10.0f * sc, y - 9.0f * sc + sw, 1.3f, a);
        }
    }
    /* the cat that owns the stair */
    {
        f32 y = 199.0f, mv = jf_cto - jf_cx, d = mv > 0.0f ? 1.0f : -1.0f, x;
        int walking = absf(mv) > 0.6f;
        if (walking) { jf_cx += d * 13.0f * dt; jf_walk += dt * 2.4f; }
        x = jf_cx;
        g_mode(G_PAINT); g_ellipse(x, y - 6.0f, walking ? 8.0f : 6.0f, walking ? 4.0f : 6.0f, 0.0f, 0.85f); g_disc(x + d * (walking ? 8.0f : 3.5f), y - (walking ? 9.5f : 13.5f), 3.6f, 0.85f); g_mode(G_MAX);
        { f32 hx = x + d * (walking ? 8.0f : 3.5f), hy = y - (walking ? 9.5f : 13.5f);
          g_line(hx - 3.2f, hy - 2.0f, hx - 2.2f, hy - 6.0f, 1.2f, 0.9f); g_line(hx - 2.2f, hy - 6.0f, hx - 0.6f, hy - 3.2f, 1.2f, 0.9f);
          g_line(hx + 3.2f, hy - 2.0f, hx + 2.2f, hy - 6.0f, 1.2f, 0.9f); g_line(hx + 2.2f, hy - 6.0f, hx + 0.6f, hy - 3.2f, 1.2f, 0.9f); }
        if (walking) { f32 st = sin_turns(jf_walk) * 2.5f; g_line(x - 5.0f, y - 4.0f, x - 5.0f + st, y, 1.3f, 0.85f); g_line(x + 5.0f, y - 4.0f, x + 5.0f - st, y, 1.3f, 0.85f); }
        { f32 tx = x - d * (walking ? 8.0f : 5.5f), sw = sin_turns(t * 0.2f) * 2.0f + jf_tail * 5.0f;
          g_line(tx, y - 4.0f, tx - d * 5.0f, y - 9.0f, 1.5f, 0.85f); g_line(tx - d * 5.0f, y - 9.0f, tx - d * 4.0f + sw, y - 16.0f, 1.5f, 0.85f); }
    }
    g_dim(1.0f);
    if (jf_st[JF_BCAT] > 0.02f) {   /* GRAMO: the stair cat sits right up close, lanterns reflected in its eyes */
        f32 q = jf_st[JF_BCAT], x = 120.0f, y = 206.0f, S = 6.4f, hy = y - 15.0f * S, sw = 3.0f * sin_turns(t * 0.15f) + jf_tail * 6.0f, eo = 1.0f - sin_turns(sat(jf_idle < 0.25f ? 1.0f - jf_idle * 4.0f : 0.0f) * 0.5f);
        f32 xy[24];
        int k;
        g_dim(q);
        g_mode(G_PAINT); g_ellipse(x, y - 6.0f * S, 6.4f * S, 6.5f * S, 0.0f, 0.08f); g_disc(x, hy, 4.0f * S, 0.08f); g_mode(G_MAX);
        for (k = 0; k < 12; k++) { f32 a = 0.87f + 0.76f * (f32)k / 11.0f; xy[k * 2] = x + cos_turns(a) * 6.4f * S;   /* (open at the top, under the head) */ xy[k * 2 + 1] = y - 6.0f * S + sin_turns(a) * 6.5f * S; }
        g_poly(xy, 12, 0, 1.6f, 0.85f);
        g_ring(x, hy, 4.0f * S, 1.6f, 0.9f);
        g_line(x - 3.4f * S, hy - 2.0f * S, x - 2.6f * S, hy - 6.4f * S, 1.6f, 0.9f); g_line(x - 2.6f * S, hy - 6.4f * S, x - 0.8f * S, hy - 3.6f * S, 1.6f, 0.9f);
        g_line(x + 3.4f * S, hy - 2.0f * S, x + 2.6f * S, hy - 6.4f * S, 1.6f, 0.9f); g_line(x + 2.6f * S, hy - 6.4f * S, x + 0.8f * S, hy - 3.6f * S, 1.6f, 0.9f);
        for (k = -1; k <= 1; k += 2) {
            g_ellipse(x + (f32)k * 1.6f * S, hy - 0.3f * S, 0.95f * S, 1.1f * S * eo + 0.1f, 1.2f, 0.95f);
            tw_pell(x + (f32)k * 1.6f * S, hy - 0.3f * S, 0.25f * S, 0.9f * S * eo, 0.1f);
            g_glow(x + (f32)k * 1.6f * S, hy - 0.3f * S, 2.0f * S, 0.25f * (0.3f + lev));
            g_line(x + (f32)k * 1.2f * S, hy + 1.6f * S, x + (f32)k * 5.4f * S, hy + 1.0f * S, 0.9f, 0.5f); g_line(x + (f32)k * 1.2f * S, hy + 2.0f * S, x + (f32)k * 5.2f * S, hy + 2.6f * S, 0.9f, 0.5f);
        }
        g_line(x - 0.5f * S, hy + 1.2f * S, x, hy + 1.6f * S, 1.2f, 0.8f); g_line(x + 0.5f * S, hy + 1.2f * S, x, hy + 1.6f * S, 1.2f, 0.8f);
        g_line(x + 6.0f * S, y - 1.0f * S, x + 10.0f * S, y - 4.0f * S + sw, 2.0f, 0.85f); g_line(x + 10.0f * S, y - 4.0f * S + sw, x + 9.0f * S + sw, y - 9.0f * S, 2.0f, 0.85f);
        g_dim(1.0f);
    }
    /* the twelve lanterns: low notes at the bottom of the stair, or wherever the sound has hung them */
    {
        f32 wsum = jf_st[JF_GAR] + jf_st[JF_RING] + jf_st[JF_BIG] + 0.0f + jf_st[JF_COL] + jf_st[JF_HOP] + jf_st[JF_LOW] + jf_st[JF_SEA], ws = minf(1.0f, wsum), wn = wsum > 0.001f ? ws / wsum : 0.0f;
        f32 hx[12], hy[12], hs[12];
        jf_ring += dt * (0.03f + 0.05f * lev);
        jf_hop += dt * (0.45f + 0.6f * lev);
        for (i = 0; i < 12; i++) {
            f32 side = (i & 1) ? 1.0f : -1.0f, u = 1.0f - (f32)(i / 2) / 5.0f, y = 72.0f + 118.0f * u * (0.35f + 0.65f * u), sc = 0.5f + 0.75f * u;
            f32 k = (f32)(11 - i), px = 0.0f, py = 0.0f, ps = 0.0f, w;
            /* where it is in each shape (k = 0 the highest note's lantern .. 11 the lowest's) */
            w = jf_st[JF_GAR] * wn;  if (w > 0.0f) { f32 x = 10.0f + k * 20.0f; px += w * x; py += w * (34.0f + 30.0f * sin_turns(fractf(x / 120.0f) * 0.5f) + 4.0f * sin_turns(t * 0.21f)); ps += w * 0.72f; }
            w = jf_st[JF_RING] * wn; if (w > 0.0f) { f32 a = k / 12.0f + jf_ring; px += w * (120.0f + 72.0f * cos_turns(a)); py += w * (104.0f + 66.0f * sin_turns(a)); ps += w * (0.62f + 0.12f * sin_turns(a)); }
            w = jf_st[JF_BIG] * wn;  if (w > 0.0f) { if (i == 11) { px += w * 120.0f; py += w * 44.0f; ps += w * 4.4f; } else { f32 a = 0.62f + 0.26f * (k - 1.0f) / 10.0f; px += w * (120.0f + 108.0f * cos_turns(a)); py += w * (150.0f + 132.0f * sin_turns(a)); ps += w * 0.4f; } }
            w = 0.0f * wn; if (w > 0.0f) { int r = i >= 7 ? 0 : i >= 3 ? 1 : 2, n = r == 0 ? 5 : r == 1 ? 4 : 3, c = r == 0 ? 11 - i : r == 1 ? 6 - i : 2 - i;
                                       px += w * (120.0f + ((f32)c - (f32)(n - 1) * 0.5f) * (46.0f + 8.0f * (f32)r)); py += w * (48.0f + (f32)r * 46.0f + (f32)(r * r) * 6.0f); ps += w * (0.7f + 0.25f * (f32)r); }
            w = jf_st[JF_COL] * wn;  if (w > 0.0f) { f32 v = k / 11.0f; px += w * (120.0f + 3.0f * sin_turns(t * 0.2f + k * 0.2f)); py += w * (60.0f + 150.0f * v * v); ps += w * (0.32f + 1.25f * v * v); }
            w = jf_st[JF_HOP] * wn;  if (w > 0.0f) { f32 ph = fractf(jf_hop / 12.0f) * 12.0f - k, b = (ph > 0.0f && ph < 1.0f) ? sin_turns(ph * 0.5f) : 0.0f;
                                       px += w * (24.0f + k * 17.5f); py += w * (178.0f - k * 11.0f - 22.0f * b); ps += w * 0.62f; }
            w = jf_st[JF_SEA] * wn;  if (w > 0.0f) { { f32 yy = 226.0f - (11.0f - k) * 11.0f; px += w * (96.0f + (240.0f - yy) * 0.84f + 12.0f + 7.0f * sin_turns(k * 0.23f)); py += w * yy; } ps += w * 0.34f; }
            w = jf_st[JF_LOW] * wn;  if (w > 0.0f) { px += w * (21.0f + k * 18.0f); py += w * (140.0f + 3.0f * sin_turns(k * 0.37f)); ps += w * 0.55f; }
            hx[i] = lerpf(JF_EX(y + 14.0f * sc, side) + side * 13.0f * sc, px / maxf(ws, 0.001f), ws);
            hy[i] = lerpf(y - 4.0f, py / maxf(ws, 0.001f), ws);
            hs[i] = lerpf(sc, ps / maxf(ws, 0.001f), ws);
        }
        /* the strings they hang from */
        if (jf_st[JF_GAR] > 0.02f) for (i = 11; i > 0; i--) { f32 mx = (hx[i] + hx[i - 1]) * 0.5f, my = maxf(hy[i], hy[i - 1]) + 5.0f; g_line(hx[i], hy[i], mx, my, 0.8f, 0.4f * jf_st[JF_GAR]); g_line(mx, my, hx[i - 1], hy[i - 1], 0.8f, 0.4f * jf_st[JF_GAR]); }
        if (0.0f > 0.02f) {
            static const int R0[] = {11, 7, 6, 3, 2, 0};
            int r;
            for (r = 0; r < 3; r++) {
                int a0 = R0[r * 2], a1 = R0[r * 2 + 1];
                g_line(0.0f, hy[a0] - 6.0f, hx[a0], hy[a0], 0.8f, 0.4f * 0.0f);
                for (i = a0; i > a1; i--) { f32 mx = (hx[i] + hx[i - 1]) * 0.5f; g_line(hx[i], hy[i], mx, hy[i] + 5.0f, 0.8f, 0.4f * 0.0f); g_line(mx, hy[i] + 5.0f, hx[i - 1], hy[i - 1], 0.8f, 0.4f * 0.0f); }
                g_line(hx[a1], hy[a1], 240.0f, hy[a1] - 6.0f, 0.8f, 0.4f * 0.0f);
            }
        }
        if (jf_st[JF_COL] > 0.02f) tw_vl(120.0f, 0.0f, hy[0], 0.8f, 0.3f * jf_st[JF_COL]);
        if (jf_st[JF_RING] > 0.02f) g_ellipse(120.0f, 104.0f, 72.0f, 66.0f, 0.8f, 0.25f * jf_st[JF_RING] * (1.0f - jf_st[JF_BCAT]));
        if (jf_st[JF_LOW] > 0.02f) {   /* OLDTOWN: a cat under each lantern, all looking up, a tail going now and then */
            tw_wide(136.0f, 136.0f, 0.8f, 0.3f * jf_st[JF_LOW]);
            for (i = 0; i < 12; i++) {
                f32 x = 21.0f + (f32)i * 18.0f + 1.5f * sin_turns(t * 0.1f + (f32)i), yb = 206.0f + 6.0f * twh(7300U + (uint32_t)i), sc = 0.8f + 0.3f * twh(7310U + (uint32_t)i), a = jf_st[JF_LOW] * 0.85f;
                f32 d = (i & 1) ? 1.0f : -1.0f, sw = 3.0f * sin_turns(t * (0.13f + 0.05f * twh(7320U + (uint32_t)i)) + (f32)i * 0.37f) + jf_tail * 4.0f * (f32)((i * 5) % 3 == 0);
                g_mode(G_PAINT); g_ellipse(x, yb - 6.0f * sc, 6.0f * sc, 6.5f * sc, 0.0f, a); g_disc(x + d * 1.5f * sc, yb - 14.5f * sc, 3.8f * sc, a); g_mode(G_MAX);
                g_line(x + d * 1.5f * sc - 3.0f * sc, yb - 16.5f * sc, x + d * 1.5f * sc - 2.2f * sc, yb - 21.0f * sc, 1.1f, a); g_line(x + d * 1.5f * sc + 3.0f * sc, yb - 16.5f * sc, x + d * 1.5f * sc + 2.2f * sc, yb - 21.0f * sc, 1.1f, a);
                g_line(x - d * 5.5f * sc, yb - 2.0f * sc, x - d * 10.0f * sc, yb - 8.0f * sc + sw, 1.3f, a);
                g_glow(x, yb - 14.0f * sc, 10.0f, 0.12f * a * (0.3f + jf_l[11 - i]));
            }
        }
        for (i = 11; i >= 0; i--) {
            f32 u = 1.0f - (f32)(i / 2) / 5.0f, dim = 1.0f - 0.8f * sat(jf_fog * 1.5f - lerpf(u, hs[i] / 1.6f, sat(jf_st[JF_COL]))), side = (i & 1) ? 1.0f : -1.0f;
            spring_z(&jf_sw[i], &jf_swv[i], 0.0f, 5.0f + 2.0f * (1.0f - u), 0.12f, dt);
            jf_l[i] = maxf(0.0f, jf_l[i] - dt * 1.1f);
            if (jf_st[JF_REFL] > 0.02f) {   /* each lantern shines again on the wet stone below it */
                f32 lx = hx[i] - side * 3.0f * hs[i], ly = hy[i] + 34.0f * hs[i] + 8.0f, b = jf_st[JF_REFL] * (0.35f + 0.6f * jf_l[i] + 0.3f * jf_st[JF_LGLOW]) * dim;
                tw_hl(lx - 4.0f * hs[i], lx + 4.0f * hs[i], ly, 2.0f * hs[i], b); g_glow(lx, ly + 2.0f, 9.0f * hs[i], b * 0.4f);
            }
            jf_lantern(hx[i], hy[i], hs[i], jf_sw[i] * 0.4f / (0.6f + 0.4f * hs[i]) + all * (1.0f + jf_st[JF_GAR]) + wow * 0.5f * sin_turns(t * (0.37f + 0.11f * (f32)i) + (f32)i * 0.41f),
                       minf(1.0f, 0.16f + 0.84f * jf_l[i] + jf_st[JF_LGLOW] * (0.75f + 0.25f * sin_turns(t * 0.4f + (f32)i * 0.3f)) + jf_st[JF_CHASE] * 0.8f * sat(1.0f - absf(fractf(jf_hop / 12.0f) * 12.0f - (f32)(11 - i)) * 0.9f)) * dim);
        }
    }
    /* drizzle, and the fog off the mountain */
    for (i = 0; i < nd; i++) {
        f32 h = twh(7100U + (uint32_t)i), y = fractf(twh(7200U + (uint32_t)i) + t * (0.35f + 0.3f * h)) * 250.0f - 6.0f, x = h * 260.0f - y * 0.1f;
        f32 bl = jf_st[JF_BIG] * jf_l[11] * sat(1.0f - (absf(x - 120.0f) + absf(y - 96.0f)) * (1.0f / 90.0f));
        g_line(x, y, x - 0.8f, y + 5.0f, 0.9f + bl, minf(1.0f, 0.14f + 0.2f * dust + 0.8f * bl));
    }
    fogy = 40.0f + 170.0f * sat(jf_fog * 2.5f);
    for (i = 0; i < 7; i++) {
        f32 y = fogy - (f32)i * 24.0f, x = -40.0f + fractf(t * 0.012f * (1.0f + 0.3f * (f32)i) + (f32)i * 0.37f) * 320.0f;
        if (y < 16.0f || jf_fog < 0.03f) continue;
        {   /* a thick soft bank of mountain mist rolling through the street (it was too faint to read) */
            f32 fa = 0.34f * sat(jf_fog * 3.0f), fw = 16.0f + 12.0f * jf_fog;
            g_mode(G_ADD);
            g_beam(x - 110.0f, y, x - 40.0f, y + 2.0f, fw, fw, 0.0f, fa, 1.0f);
            g_beam(x - 40.0f, y + 2.0f, x + 50.0f, y + 3.0f, fw, fw, fa, fa, 1.0f);
            g_beam(x + 50.0f, y + 3.0f, x + 120.0f, y + 1.0f, fw, fw, fa, 0.0f, 1.0f);
            g_beam(x - 220.0f, y + 10.0f, x - 150.0f, y + 8.0f, fw * 0.8f, fw * 0.8f, 0.0f, fa * 0.8f, 1.0f);
            g_beam(x - 150.0f, y + 8.0f, x - 90.0f, y + 9.0f, fw * 0.8f, fw * 0.8f, fa * 0.8f, 0.0f, 1.0f);
            g_mode(G_MAX);
        }
    }
    tw_parts(dt, t);
#undef JF_EX
}

/* =========================================================================================================
 * 基隆 KEELUNG (on HAUNT). Ghost month in the rain port: every note is a water lantern set on the harbour.
 *   K1 FOG     fog across the harbour, cutting it     K2 DREAD  the lanterns loom, each with a second self
 *   K3 SHIVER  the flames and reflections tremble     K4 DEPTH  the cranes lower their boxes deeper
 * ========================================================================================================= */
#define KLN 14
typedef struct { f32 x, y, age, ph; uint32_t ser; int8_t own, live; } KlL;
static KlL kll[KLN];
static f32 kl_idle, kl_ship, kl_tide, kl_sign, kl_let[7];
static uint32_t kl_ser[NVOICE];
static int kl_i;

/* KEELUNG's eight sounds play with the port's own pieces: the KEELUNG sign, the cranes, the ferry, the black
 * kites, the paper water lanterns, the rain. One fills the frame, or there are many of it, or it turns over in the water. */
enum { KL_RAIN, KL_FOG, KL_KITE, KL_SHIP, KL_SSPD, KL_TIDE, KL_BOB, KL_RIP, KL_LSZ, KL_CRANE, KL_NKITE, KL_LINE, KL_NIGHT,
       KL_SHS, KL_WHEEL, KL_SIGNZ, KL_GRID, KL_BIGL, KL_CRN, KL_MIR, KL_GRAB, KL_STOP, KL_NS };
static int16_t KLS[8][KL_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*            rain  fog   kite  ship  sspd  tide   bob   rip   lsz   crane nkite line  night shs   wheel signz grid  bigl  crn   mir   grab  stop */
    /* HARBOR: the rain port, as it mostly is */
    /* HARBOR  */ {100, 0, 0, 0, 100,   0, 0, 100, 100, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 0, 0},
    /* FOGHORN: the ferry so close it fills the harbour, sliding past with its horn going */
    /* FOGHORN */ {30, 20, 0, 100, 22, -800, 0, 70, 100, 0, 0, 0, 0, 330, 0, 0, 0, 0, 0, 0, 0, 0},
    /* KITE: a black kite dives for each water lantern and carries it up onto the KEELUNG sign */
    /* KITE    */ {40, 0, 0, 0, 100,  -600, 0, 100, 100, 0, 0, 0, 0, 100, 0, 0, 0, 0, 0, 0, 100, 0},
    /* RAIN: the sign itself, huge, the rain of the rain port running down its letters */
    /* RAIN    */ {260, 0, 0, 0, 100,   0, 0, 160, 90, 0, 0, 0, 0, 100, 0, 100, 0, 0, 0, 0, 0, 0},
    /* CHANT: Ghost Festival: the whole harbour covered in water lanterns, row behind row */
    /* CHANT   */ {20, 0, 0, 0, 100,   600, 0, 80, 120, 0, 0, 0, 60, 100, 0, 0, 100, 0, 0, 0, 0, 0},
    /* BUOY: one water lantern, as big as a house, riding the swell */
    /* BUOY    */ {60, 0, 0, 0, 100,  -600, 500, 150, 100, 0, 0, 0, 0, 100, 0, 0, 0, 100, 0, 0, 0, 0},
    /* HULL: the port's claw machine, big: each note sends the claw down for the lantern under it; win or lose */
    /* HULL    */ {0, 0, 0, 0, 35,-1400, 0, 100, 100, 100, 0, 0, 0, 100, 0, 0, 0, 0, 100, 0, 0, 0},
    /* TIDE: the rain port in the rain; each note the rain stops, the sign lights and the port stands upside down in the water, then the rain comes back */
    /* TIDE    */ {160, 0, 0, 0, 100,  0, 0, 40, 85, 0, 0, 0, 50, 100, 0, 0, 0, 0, 0, 100, 0, 100},
};
/* a crane, at any place and size; flipped about the line ax when ax > 0 */
SMALL static void kl_crane(f32 x, f32 base, f32 s, f32 hook, f32 box, f32 ax, f32 a)
{
#define KY(v) (ax > 0.0f ? 2.0f * ax - (v) : (v))
    f32 top = base - 34.0f * s;
    g_line(x, KY(base), x + 3.0f * s, KY(top), 1.3f, 0.7f * a); g_line(x + 16.0f * s, KY(base), x + 13.0f * s, KY(top), 1.3f, 0.7f * a);
    tw_hl(x + 2.0f * s, x + 14.0f * s, KY(base - 20.0f * s), 1.0f, 0.5f * a); g_line(x + 2.0f * s, KY(base - 10.0f * s), x + 15.0f * s, KY(top + 2.0f * s), 0.9f, 0.35f * a);
    tw_hl(x - 16.0f * s, x + 24.0f * s, KY(top), 1.6f, 0.75f * a);
    tw_vl(x + 8.0f * s, KY(top), KY(top - 10.0f * s), 1.2f, 0.7f * a); g_line(x + 8.0f * s, KY(top - 10.0f * s), x - 16.0f * s, KY(top), 0.9f, 0.5f * a); g_line(x + 8.0f * s, KY(top - 10.0f * s), x + 24.0f * s, KY(top), 0.9f, 0.5f * a);
    tw_vl(x - 10.0f * s, KY(top), KY(top + hook * s), 0.9f, 0.5f * a);
    if (box > 0.02f) {
        f32 y0 = KY(top + hook * s), y1 = KY(top + (hook + 7.0f) * s);
        g_paint_in(box * a); g_rect(x - 17.0f * s, minf(y0, y1), 14.0f * s, absf(y1 - y0), 0.2f); g_paint_out();
        tw_hl(x - 17.0f * s, x - 3.0f * s, y0, 1.0f, 0.7f * box * a); tw_hl(x - 17.0f * s, x - 3.0f * s, y1, 1.0f, 0.7f * box * a);
        tw_vl(x - 17.0f * s, y0, y1, 1.0f, 0.7f * box * a); tw_vl(x - 3.0f * s, y0, y1, 1.0f, 0.7f * box * a);
    }
#undef KY
}
/* a water lantern: a paper house with a flame inside, standing on the water at (x, y) */
SMALL static void kl_box(f32 x, f32 y, f32 w, f32 v)   /* a shipping container standing on (x, y) */
{
    f32 h = w * 0.75f;
    tw_prect(x - w, y - h, w * 2.0f, h, v);
    tw_hl(x - w, x + w, y - h, 1.0f, 0.85f); tw_hl(x - w, x + w, y, 1.0f, 0.85f); tw_vl(x - w, y - h, y, 1.0f, 0.85f); tw_vl(x + w, y - h, y, 1.0f, 0.85f);
    { int k; for (k = 1; k < 5; k++) tw_vl(x - w + (f32)k * w * 0.4f, y - h + 1.5f, y - 1.5f, 0.8f, 0.4f); }   /* the ribs */
}
SMALL static void kl_house(f32 x, f32 y, f32 s, f32 a, f32 fl, f32 sh)
{
    f32 hh = 10.0f * s, w = 7.0f * s;
    g_glow(x, y - hh * 0.5f, 12.0f * s, 0.5f * a * fl);   /* (a tighter glow: twenty lanterns of it was the slowest thing in the port) */
    g_paint_in(a); g_rect(x - w, y - hh, w * 2.0f, hh, 0.5f * fl); g_paint_out();
    tw_vl(x - w, y - hh, y, 1.0f, a); tw_vl(x + w, y - hh, y, 1.0f, a);
    g_line(x - w - 2.0f * s, y - hh, x, y - hh - 6.0f * s, 1.2f, a); g_line(x + w + 2.0f * s, y - hh, x, y - hh - 6.0f * s, 1.2f, a);
    tw_hl(x - w - 3.0f * s, x + w + 3.0f * s, y, 1.6f, a);
}
static f32 kl_st[KL_NS], kl_calm, kl_cx = 120.0f, kl_tx = 120.0f, kl_ct = 9.0f;
static int kl_win, kl_tb;
static f32 kl_mq, kl_sq, kl_gh, kl_gx, kl_gxt;   /* BUOY: the ghost in the big lantern: how startled, where it leans */                     /* TIDE: how still the water is now, how stopped the rain */
/* a black kite, wings out, at (kx, ky) */
SMALL static void kl_kite(f32 kx, f32 ky, f32 ks, f32 bank, f32 dd, f32 tail)
{
    g_line(kx, ky, kx - 9.0f * ks, ky - 3.0f * ks + bank, 1.4f, 0.8f); g_line(kx - 9.0f * ks, ky - 3.0f * ks + bank, kx - 15.0f * ks, ky + bank * 1.5f, 1.2f, 0.8f);
    g_line(kx, ky, kx + 9.0f * ks, ky - 3.0f * ks - bank, 1.4f, 0.8f); g_line(kx + 9.0f * ks, ky - 3.0f * ks - bank, kx + 15.0f * ks, ky - bank * 1.5f, 1.2f, 0.8f);
    g_line(kx, ky, kx - dd * 1.0f * ks, ky + 4.0f * ks, 1.6f, 0.8f);
    if (tail > 0.02f) g_line(kx - dd * 1.0f * ks, ky + 4.0f * ks, kx - dd * 3.0f * ks, ky + 8.0f * ks, 2.0f * ks, 0.6f * tail);   /* the forked tail */
}
SMALL void tw_keelung_draw(const Vis *vis)
{
    static const f32 HILL[] = {-2, 92, 14, 78, 34, 64, 60, 58, 86, 66, 108, 82, 128, 94, 150, 100};
    f32 dt = vis->dt, t = vis->t, fog = vis->k[0], dread = vis->k[1], shiver = vis->k[2], depth = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), wl;
    int i, j;

    if (vis->fresh) {
        for (i = 0; i < KLN; i++) kll[i].live = 0;
        for (i = 0; i < NVOICE; i++) kl_ser[i] = vis->v[i].serial;
        kl_idle = 0.8f; kl_ship = -1.0f; kl_tide = depth; kl_sign = 0.0f;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != kl_ser[i]) {
            kl_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                KlL *l = &kll[kl_i];
                kl_i = (kl_i + 1) % KLN;
                l->x = 22.0f + 196.0f * tw_pf(vis->v[i].pitch); l->y = 226.0f - 14.0f * rng_f(vis->rng); l->age = 0.0f; l->ph = rng_f(vis->rng); l->own = (int8_t)i; l->ser = vis->v[i].serial; l->live = 1;
                kl_idle = 3.0f; kl_sign = 1.0f; kl_calm = 1.0f; kl_gh = 1.0f; kl_gxt = tw_pf(vis->v[i].pitch) - 0.5f;
                kl_let[(tw_pc(&vis->v[i]) * 7) / 12] = 1.0f;   /* RAIN: each note lights its own letter of the sign */
                if (kl_ct > (kl_win ? 2.6f : 1.6f)) { kl_tx = 80.0f - (f32)G_BASE_X + (125.0f + 2.0f * (f32)G_BASE_X) * tw_pf(vis->v[i].pitch); kl_ct = 0.0f; kl_win = twh(vis->v[i].serial * 2654435761U) < 0.55f; }   /* HULL: the claw goes for the prize under that note */
            }
        }
    kl_idle -= dt;
    if (kl_idle <= 0.0f) { kl_idle = 6.0f + 5.0f * rng_f(vis->rng); if (kl_ship < 0.0f) kl_ship = 0.0f; }   /* quiet: the ferry sounds and crosses */
    tw_ease(&kl_tide, depth, 2.0f, dt);
    kl_sign = maxf(0.0f, kl_sign - dt * 1.2f); kl_gh = maxf(0.0f, kl_gh - dt * 1.4f); tw_ease(&kl_gx, kl_gxt, 3.0f, dt);
    for (i = 0; i < 7; i++) kl_let[i] = maxf(0.0f, kl_let[i] - dt * 0.9f);
    kl_calm = maxf(0.0f, kl_calm - dt * 0.42f);
    tw_style(kl_st, KLS[vis->algo & 7], KL_NS, vis);
    fog = sat(fog + kl_st[KL_FOG]);
    if (kl_st[KL_SHIP] > 0.5f && kl_ship < 0.0f) kl_ship = 0.0f;           /* FOGHORN, HULL: there is always a ship in */
    wl = 106.0f - kl_st[KL_TIDE] + kl_st[KL_BOB] * sin_turns(t * 0.37f);
    { f32 sq = kl_st[KL_STOP] * smooth01(sat(kl_calm * 1.6f)); kl_mq = kl_st[KL_MIR] * (1.0f - kl_st[KL_STOP] + sq); kl_sq = sq; }   /* TIDE: a note stops the rain a while */
    fog = sat(fog + 0.75f * kl_st[KL_STOP] * (1.0f - kl_sq));   /* TIDE: in the rain the fog shuts the port; a note clears it */
    kl_ct += dt;

    if (kl_st[KL_NIGHT] > 0.02f) tw_stars(40, 7300U, 96.0f, t, 0.6f * kl_st[KL_NIGHT] * (1.0f - sat(kl_st[KL_RAIN])));
    /* the hill with its sign, the cranes, the quay */
    { f32 sa = 1.0f - 0.85f * kl_st[KL_SIGNZ], cr = kl_st[KL_CRN];
      g_dim(sa);
      tw_land(HILL, 8, 110.0f, 0.035f);
      g_poly(HILL, 8, 0, 1.2f, 0.5f);
      for (j = 0; j < 2; j++) {
          f32 x = 172.0f + (f32)j * 36.0f;
          if (cr > 0.5f) continue;
          kl_crane(x, 106.0f, 1.0f - cr, 10.0f + 3.0f * sin_turns(t * 0.05f + (f32)j * 0.4f) + kl_st[KL_CRANE] * (12.0f + 9.0f * sin_turns(t * 0.11f + (f32)j * 0.5f)) + 60.0f * kl_tide * (0.6f + 0.4f * (f32)(j & 1)), maxf(kl_st[KL_CRANE], sat(kl_tide * 4.0f)), 0.0f, 1.0f);   /* DEPTH: the cranes lower their boxes into the hold */
          g_disc(x + 8.0f, 61.0f, 1.2f, 0.5f + 0.5f * sin_turns(t * 0.5f + (f32)j * 0.5f));
      }
      for (j = 0; j < 5; j++) { g_paint_in(1.0f - cr); g_rect(118.0f + (f32)j * 10.0f, 98.0f - (f32)((j * 7) % 3) * 4.0f, 9.0f, 8.0f + (f32)((j * 7) % 3) * 4.0f, 0.12f); g_paint_out(); }
      g_dim(1.0f);
    }
    tw_wide(106.0f, 106.0f, 1.2f, 0.5f);
    /* the black water, as high as DEPTH puts it */
    tw_prect(-(f32)G_BASE_X, wl, 240.0f + 2.0f * (f32)G_BASE_X, 240.0f - wl, 0.0f);
    tw_wide(wl, wl, 1.0f, 0.55f);
    if (kl_mq > 0.02f) {                  /* TIDE: the hill, the sign and the cranes upside down in the still water */
        f32 m = kl_mq, ax = wl, rp[16], wob = 1.5f * sin_turns(t * 0.3f);
        for (j = 0; j < 8; j++) { rp[j * 2] = HILL[j * 2] + wob * sin_turns((f32)j * 0.4f + t * 0.2f); rp[j * 2 + 1] = 2.0f * ax - HILL[j * 2 + 1] + (wl - 106.0f) * 0.0f; }
        g_poly(rp, 8, 0, 1.0f, 0.35f * m);
        for (j = 0; j < 2; j++) kl_crane(172.0f + (f32)j * 36.0f + wob, 106.0f, 1.0f, 10.0f, 0.0f, ax, 0.45f * m);
        for (j = 0; j < 9; j++) {          /* the sign, letters standing on their heads, broken by the ripples */
            f32 y = 2.0f * ax - 74.0f + (f32)(j - 4) * 0.0f, x0 = 17.0f + (f32)j * 6.4f;
            if (j > 6) break;
            g_line(x0 + wob * (f32)(j & 1), y - 4.0f, x0 + 4.5f + wob * (f32)(j & 1), y + 4.0f, 1.2f, 0.0f);
        }
        g_text(17.0f, 2.0f * ax - 80.0f, "KEELUNG", 8.0f, 1.2f, 0.0f, 0);
        for (i = 0; i < 7; i++) {
            f32 y = 2.0f * ax - 76.0f + (f32)i * 1.6f, x = 46.0f + 3.0f * sin_turns(t * 0.4f + (f32)i * 0.5f);
            tw_hl(x - 29.0f, x + 29.0f * (0.7f + 0.3f * twh((uint32_t)(t * 2.0f) + (uint32_t)i)), y, 1.3f, 0.45f * m * (0.6f + 0.4f * sin_turns(t * 0.5f + (f32)i * 0.3f)));
        }
        tw_stars(30, 7350U, 96.0f, t, 0.5f * m);
        for (i = 0; i < 30; i++) {          /* and the stars again, below */
            f32 h = twh(7350U + (uint32_t)i * 7919U), x = (twh(7350U + (uint32_t)i * 104729U + 3U) * (240.0f + 2.0f * (f32)G_BASE_X) - (f32)G_BASE_X), y = 16.0f + h * 80.0f;
            if (2.0f * ax - y < 238.0f) g_disc(x + wob, 2.0f * ax - y, 0.7f, 0.25f * m);
        }
    }
    for (i = 0; i < 26; i++) {
        f32 h = twh(8000U + (uint32_t)i), y = wl + 4.0f + (236.0f - wl) * h * h, w = 3.0f + 12.0f * h, x = fractf(twh(8100U + (uint32_t)i) + t * 0.004f * (1.0f + h)) * 260.0f - 10.0f;
        tw_hl(x - w, x + w, y, 1.0f, minf(0.6f, 0.22f * kl_st[KL_RIP] * (1.0f - 0.7f * kl_sq) * (0.4f + 0.6f * sin_turns(t * (0.2f + 0.3f * h) + h * 9.0f))));
    }
    if (kl_ship >= 0.0f) {                      /* the ferry */
        f32 q = kl_st[KL_SHS], x = -40.0f * q - 10.0f + (240.0f + 80.0f * q) * kl_ship, y = wl + 9.0f + 22.0f * (q - 1.0f), p[10];
        kl_ship += dt * 0.045f * kl_st[KL_SSPD];
        if (kl_ship > 1.0f) kl_ship = kl_st[KL_SHIP] > 0.5f ? 0.0f : -1.0f;
        p[0] = x - 22.0f * q; p[1] = y - 5.0f * q; p[2] = x + 24.0f * q; p[3] = y - 5.0f * q; p[4] = x + 18.0f * q; p[5] = y + 1.0f * q; p[6] = x - 19.0f * q; p[7] = y + 1.0f * q;
        g_mode(G_PAINT); g_fill(p, 4, 0.3f); g_rect(x - 12.0f * q, y - 11.0f * q, 24.0f * q, 6.0f * q, 0.2f); g_mode(G_MAX);
        g_poly(p, 4, 1, 1.0f, 0.8f); tw_hl(x - 12.0f * q, x + 12.0f * q, y - 11.0f * q, 1.0f, 0.8f);
        tw_vl(x - 2.0f * q, y - 11.0f * q, y - 16.0f * q, 2.4f * q, 0.8f);
        for (j = 0; j < 4; j++) g_disc(x - 8.0f * q + (f32)j * 5.5f * q, y - 8.0f * q, 1.0f * q, 0.95f);
        if (q > 2.0f) for (j = 0; j < 12; j++) g_disc(x - 19.0f * q + (f32)j * 3.4f * q, y - 2.2f * q, 0.6f * q, 0.7f);   /* close: the row of portholes */
        for (j = 0; j < 3; j++) { f32 u = fractf(t * 0.5f + (f32)j / 3.0f); g_ring(x - 2.0f * q - u * 10.0f * q, y - 18.0f * q - u * 9.0f * q, (1.5f + u * 3.0f) * q, 0.9f, 0.5f * (1.0f - u)); }
        if (q > 2.0f) for (j = 0; j < 3; j++) { f32 u = fractf(t * 0.35f + (f32)j / 3.0f); g_arc(x - 2.0f * q, y - 16.0f * q, 10.0f + 50.0f * u, 0.55f, 0.95f, 1.2f, 0.5f * (1.0f - u) * (q - 2.0f)); }   /* the horn */
    }
    /* the water lanterns: paper houses with a flame in them, going out on the tide */
    for (i = 0; i < KLN; i++) {
        KlL *l = &kll[i];
        f32 u, x, y, s, a, sh, hh, fl;
        int hold, g;
        f32 gq;
        if (!l->live) continue;
        hold = l->own >= 0 && vis->v[l->own].on && vis->v[l->own].serial == l->ser;
        if (!hold) l->own = -1;
        l->age += hold ? dt * 0.22f : dt;
        if (l->age > 6.5f) { l->live = 0; continue; }
        u = l->age / 6.5f;
        y = lerpf(l->y, wl + 10.0f, ease_out(u));
        s = lerpf(0.95f, 0.3f, ease_out(u)) * kl_st[KL_LSZ];
        x = lerpf(l->x, 120.0f + (l->x - 120.0f) * 0.45f, u) + 5.0f * s * sin_turns(t * 0.13f + l->ph);
        x = lerpf(x, 120.0f + 8.0f * sin_turns(u * 1.5f + 0.2f), 0.0f * smooth01(sat(u * 3.0f)));   /* CHANT: into one line */
        a = sat((1.0f - u) * 4.0f) * sat(0.5f + l->age * 4.0f + (hold ? 1.0f : 0.0f)) * (1.0f - kl_st[KL_BIGL]);   /* BUOY: only the one big lantern */
        if (a < 0.01f) continue;
        gq = 0.0f;
        if (kl_st[KL_GRAB] > 0.02f) {        /* KITE: a kite takes it up off the water and sets it on top of the sign */
            f32 tx = 20.0f + (f32)(i % 7) * 9.0f, ty = 66.0f - (f32)(i / 7) * 8.0f;
            gq = kl_st[KL_GRAB] * smooth01(sat((l->age - 0.35f) / 1.6f));
            x = lerpf(x, tx, gq); y = lerpf(y, ty, gq) - 34.0f * sin_turns(gq * 0.5f); s = lerpf(s, 0.42f, gq);
            if (kl_st[KL_GRAB] > 0.5f && gq > 0.0f && gq < kl_st[KL_GRAB] * 0.99f) kl_kite(x, y - 10.0f * s - 8.0f, 1.0f, 3.0f * sin_turns(t * 6.0f + l->ph), x > tx ? 1.0f : -1.0f, 1.0f);
            else if (l->age < 0.35f && kl_st[KL_GRAB] > 0.5f) kl_kite(x + (0.35f - l->age) * 90.0f, y - 10.0f * s - 8.0f - (0.35f - l->age) * 120.0f, 1.0f, -2.0f, 1.0f, 1.0f);   /* (diving in) */
        }
        sh = shiver * 2.2f * s * sin_turns(t * 6.0f + l->ph * 3.0f);
        hh = 10.0f * s * (1.0f + 1.0f * dread);
        fl = 0.75f + 0.25f * sin_turns(t * 1.9f + l->ph * 5.0f) + (hold ? 0.25f : 0.0f);
        for (g = dread > 0.05f ? 1 : 0; g >= 0; g--) {
            f32 gx = x + (g ? 7.0f * dread * s + sh : 0.0f), ga = a * (g ? 0.35f * dread : 1.0f), w = 7.0f * s;
            g_glow(gx, y - hh * 0.5f, minf(12.0f * s, 22.0f), 0.5f * ga * fl);
            g_paint_in(ga); g_rect(gx - w, y - hh, w * 2.0f, hh, 0.5f * fl); g_paint_out();
            tw_vl(gx - w, y - hh, y, 1.0f, ga); tw_vl(gx + w, y - hh, y, 1.0f, ga);
            g_line(gx - w - 2.0f * s, y - hh, gx, y - hh - 6.0f * s, 1.2f, ga); g_line(gx + w + 2.0f * s, y - hh, gx, y - hh - 6.0f * s, 1.2f, ga);
            tw_hl(gx - w - 3.0f * s, gx + w + 3.0f * s, y, 1.6f, ga);
            g_disc(gx + sh * 0.5f, y - hh * 0.45f, 1.6f * s, ga);
        }
    }
    if (kl_st[KL_GRID] > 0.02f) {        /* CHANT: the harbour covered with them, row behind row out to the line */
        f32 gq = kl_st[KL_GRID];
        for (j = 5; j >= 0; j--) {
            f32 v = (f32)j / 5.0f, y = wl + 8.0f + (232.0f - wl - 8.0f) * v * v, s = 0.35f + 0.85f * v, n = 4.0f + (5.0f - (f32)j) * 1.5f;
            int k, nn = (int)n;
            for (k = 0; k < nn; k++) {
                f32 u = ((f32)k + 0.5f + 0.4f * (f32)(j & 1)) / n, x = 120.0f + (u - 0.5f) * (120.0f + 140.0f * v) + 3.0f * sin_turns(t * 0.11f + (f32)(k + j * 7) * 0.31f);
                f32 lit = 0.0f; int vv;
                for (vv = 0; vv < KLN; vv++) if (kll[vv].live) { f32 ul = (kll[vv].x - 22.0f) * (1.0f / 196.0f), d = absf((f32)(5 - j) - kll[vv].age * 3.0f);   /* CHANT: each note's column lights up, row after row, out to the horizon */
                    if (absf(ul - u) < 0.9f / n && d < 1.0f) lit = maxf(lit, 1.4f * (1.0f - d)); }
                kl_house(x, y + 1.5f * s * sin_turns(t * 0.3f + (f32)k * 0.4f), s, gq * (0.55f + 0.45f * v), 0.6f + 0.4f * sin_turns(t * 1.7f + (f32)(k * 3 + j)) + lit, 0.0f);
            }
        }
    }
    if (kl_st[KL_BIGL] > 0.02f) {        /* BUOY: one, as big as a house, riding the swell */
        f32 bq = kl_st[KL_BIGL], y = wl + 70.0f + 6.0f * sin_turns(t * 0.37f), x = 120.0f + 8.0f * sin_turns(t * 0.11f), fl = 0.8f + 0.2f * sin_turns(t * 1.9f) + 0.5f * lev;
        kl_house(x, y, 5.0f * bq, bq, fl, 2.0f * sin_turns(t * 2.3f));
        {   /* the ghost inside, its shadow on the paper: it drifts while it waits, jumps at a note and leans toward the pitch */
            f32 gx = x + 22.0f * kl_gx + 3.0f * sin_turns(t * 0.23f), gy = y - 30.0f - 9.0f * kl_gh + 2.5f * sin_turns(t * 0.5f), d = 0.1f * fl, arm = 4.0f + 8.0f * kl_gh;
            g_dim(bq);
            tw_pdisc(gx, gy - 6.0f, 8.0f, d);
            tw_prect(gx - 8.0f, gy - 6.0f, 16.0f, 16.0f, d);
            for (j = 0; j < 3; j++) tw_pdisc(gx - 5.3f + (f32)j * 5.3f, gy + 10.0f + 1.5f * sin_turns(t * 1.2f + (f32)j * 0.33f), 2.8f, d);   /* the hem flutters */
            g_mode(G_PAINT); for (j = -1; j <= 1; j += 2) g_line(gx + 7.0f * (f32)j, gy + 1.0f, gx + (7.0f + arm) * (f32)j, gy - 2.0f - arm * 0.6f, 3.0f, d); g_mode(G_MAX);
            for (j = -1; j <= 1; j += 2) g_disc(gx + 3.2f * (f32)j + 2.0f * kl_gx, gy - 7.0f, 1.6f + 0.8f * kl_gh, 0.6f + 0.4f * kl_gh);   /* eyes: the flame shows through */
            g_dim(1.0f);
        }
        for (j = 1; j < 9; j++) { f32 yy = y + (f32)j * 6.0f, w = (36.0f - (f32)j * 3.5f); tw_hl(x - w, x + w, yy, 1.4f, bq * fl * 0.4f * (1.0f - (f32)j * 0.1f) * (0.6f + 0.4f * sin_turns(t * 0.8f + (f32)j * 0.3f))); }
    }
    if (kl_st[KL_CRN] > 0.02f) {          /* HULL: the claw machine is the whole picture: no harbour behind it, just the cabinet, the glass and the claw */
        f32 ct = kl_ct, cy, op, gx, ly = maxf(lev, 0.25f), L = -(f32)G_BASE_X, R = 240.0f + (f32)G_BASE_X, bxx, byy2;
        int win = kl_win, held;
        g_dim(kl_st[KL_CRN]);
        tw_prect(L, 0.0f, R - L, 240.0f, 0.0f);                 /* (the port goes black behind it as it comes in) */
        {   /* (the cabinet fills the screen: on the MPC's wider screen the whole machine is wider, not black at the sides) */
        f32 A = L + 4.0f, B = R - 4.0f, GA = A + 10.0f, GB = B - 10.0f, CH = GA + 22.0f, PX0 = GA + 66.0f;
        int np = 1 + (int)((GB - 10.0f - PX0) / 25.0f);
        tw_prect(A, 4.0f, B - A, 236.0f, 0.03f);
        tw_vl(A, 4.0f, 240.0f, 1.6f, 0.9f); tw_vl(B, 4.0f, 240.0f, 1.6f, 0.9f); tw_hl(A, B, 4.0f, 1.6f, 0.9f);
        {   /* the marquee: the name big and lit, a ring of bulbs chasing round it while it plays */
            f32 w = g_text_w("KEELUNG", 18.0f);
            g_glow(120.0f, 22.0f, 56.0f, 0.18f + 0.2f * kl_sign);
            g_text(120.0f - w * 0.5f, 12.0f, "KEELUNG", 18.0f, 2.2f, 0.8f + 0.2f * kl_sign, 0);
            for (j = 0; j < 26; j++) { f32 u = (f32)j / 26.0f, bx = j < 13 ? GA + u * 2.0f * (GB - GA) : GB - (u - 0.5f) * 2.0f * (GB - GA), byy = j < 13 ? 8.0f : 38.0f;
                g_disc(bx, byy, 1.6f, 0.25f + 0.75f * ly * (fractf(t * 1.5f + u * 3.0f) < 0.5f ? 1.0f : 0.2f)); }
        }
        tw_hl(GA, GB, 46.0f, 1.2f, 0.7f); tw_vl(GA, 46.0f, 212.0f, 1.0f, 0.5f); tw_vl(GB, 46.0f, 212.0f, 1.0f, 0.5f); tw_hl(GA, GB, 212.0f, 1.6f, 0.8f);
        tw_prect(70.0f, 222.0f, 100.0f, 10.0f, 0.12f); tw_hl(70.0f, 170.0f, 222.0f, 1.0f, 0.6f);   /* the prize flap */
        {   /* the claw goes for the box under the note: the nearest on top of the pile */
            int c = (int)((kl_tx - PX0 - 12.5f) * (1.0f / 25.0f) + 0.5f);
            if (ct < 0.3f) kl_tb = np + (c < 0 ? 0 : c > np - 2 ? np - 2 : c);
        }
        bxx = PX0 + (f32)(kl_tb - np) * 25.0f + 12.5f; byy2 = 197.0f;
        if (ct < 0.3f) kl_tx = bxx;
        held = ct > 0.85f && (win ? ct < 2.3f : ct < 1.1f);
        for (j = 0; j < 2 * np - 1; j++) {   /* the pile: containers off the quay, one under every note; the one taken is gone from it */
            int top = j >= np, c = top ? j - np : j;
            f32 x = PX0 + (f32)c * 25.0f + (top ? 12.5f : 0.0f), y = 211.0f - (top ? 14.0f : 0.0f);
            if (j == kl_tb && ct > 0.85f && (win ? ct < 3.2f : ct < 1.45f)) continue;
            kl_box(x, y, 11.0f, 0.12f + 0.1f * (f32)((j * 5) % 3));
        }
        cy = ct < 0.3f ? 62.0f : ct < 0.7f ? lerpf(62.0f, byy2 - 30.0f, smooth01((ct - 0.3f) * 2.5f)) : ct < 0.85f ? byy2 - 30.0f : ct < 1.3f ? lerpf(byy2 - 30.0f, 62.0f, smooth01((ct - 0.85f) * 2.2f)) : 62.0f;
        op = ct < 0.7f ? 1.0f : ct < 0.85f ? 1.0f - (ct - 0.7f) * 6.6f : (ct > 1.8f && win) || (ct > 1.3f && !win) ? 1.0f : 0.0f;
        gx = ct < 1.3f ? kl_tx : (win && ct < 2.4f ? CH : (ct > 3.5f ? 130.0f + 60.0f * sin_turns(t * 0.07f) : kl_tx));
        tw_ease(&kl_cx, gx, ct < 1.3f ? 9.0f : 4.0f, dt);
        tw_hl(GA + 2.0f, GB - 2.0f, 50.0f, 1.0f, 0.5f);           /* the gantry rail */
        tw_prect(kl_cx - 10.0f, 46.0f, 20.0f, 8.0f, 0.6f);
        tw_vl(kl_cx, 54.0f, cy, 1.2f, 0.8f);
        g_disc(kl_cx, cy, 4.2f, 0.9f);
        for (j = -1; j <= 1; j += 2) { f32 o = (f32)j; g_line(kl_cx, cy, kl_cx + o * (6.0f + 10.0f * op), cy + 13.0f, 2.2f, 0.95f); g_line(kl_cx + o * (6.0f + 10.0f * op), cy + 13.0f, kl_cx + o * (2.0f + 6.0f * op), cy + 23.0f, 2.2f, 0.95f); }
        if (held && ct < 1.8f) kl_box(kl_cx, cy + 25.0f, 11.0f, 0.45f);   /* it really has one: up it comes in the claw */
        if (!win && ct >= 1.1f && ct < 1.45f) {   /* ... and slips: it falls back where it was, with a bump */
            f32 u = (ct - 1.1f) * (1.0f / 0.35f);
            kl_box(bxx, lerpf(lerpf(byy2 - 30.0f, 62.0f, smooth01(0.55f)) + 25.0f, byy2, u * u), 11.0f, 0.45f);
            if (ct > 1.4f) tw_emit(bxx, byy2 + 8.0f, 0.0f, -10.0f, 2);
        }
        {   /* the prize chute: a box in the corner with an open top, seen from the front and a little above, so it is a hole you
             * look down into, not a door. The prize drops in over the rim and is gone below it */
            f32 X0 = GA + 3.0f, X1 = GA + 43.0f, rim = 162.0f, q[8] = {X0, rim, X1, rim, X1 - 5.0f, rim - 9.0f, X0 + 5.0f, rim - 9.0f};
            if (win && ct >= 1.8f && ct < 2.3f) kl_box(CH, lerpf(cy + 25.0f, 200.0f, smooth01((ct - 1.8f) * 2.0f)), 11.0f, 0.45f);
            tw_shape(q, 4, 1, 0.0f, 1.2f, 0.9f);   /* the opening: black inside, its rim */
            tw_l1(X0 + 5.0f, rim - 9.0f, X0 + 7.0f, rim - 1.0f, 0.4f); tw_l1(X1 - 5.0f, rim - 9.0f, X1 - 7.0f, rim - 1.0f, 0.4f);   /* the inside walls going down */
            tw_prect(X0, rim, X1 - X0, 212.0f - rim, 0.16f); tw_vl(X0, rim, 212.0f, 1.2f, 0.8f); tw_vl(X1, rim, 212.0f, 1.2f, 0.8f);   /* its front, in front of the prize */
            tw_hl(X0 + 4.0f, X1 - 4.0f, rim + 10.0f, 0.8f, 0.4f);
            if (win && ct > 2.0f && ct < 3.2f) g_glow(CH, rim - 4.0f, 36.0f, 0.7f * (1.0f - (ct - 2.0f) / 1.2f));   /* the chute flashes: a winner */
        }
        }
        g_dim(1.0f);
    }
    /* rain, always; fog drifting across in soft bands */
    for (i = 0; i < 84; i++) {
        f32 h = twh(8200U + (uint32_t)i), y = fractf(twh(8300U + (uint32_t)i) + t * (1.2f + 0.7f * h)) * 262.0f - 12.0f, x = h * 290.0f - y * 0.22f, on = sat(30.0f * kl_st[KL_RAIN] * (1.0f - kl_sq) - (f32)i);
        if (on <= 0.01f) break;
        g_line(x, y, x - 2.6f, y + 11.0f, 0.9f, (0.16f + 0.1f * lev) * on);
    }
    for (i = 0; i < 5; i++) {
        f32 y = 44.0f + (f32)i * 40.0f + 8.0f * sin_turns(t * 0.03f + (f32)i * 0.3f), x = -80.0f + fractf(t * 0.02f * (1.0f + 0.25f * (f32)i) + (f32)i * 0.29f) * 400.0f;
        if (fog < 0.03f) break;
    }
    /* the sign on the hill goes on last: neither fog, rain nor tide may hide it */
    if (kl_sq > 0.02f) g_glow(46.0f, 74.0f, 38.0f, 0.3f * kl_sq);   /* TIDE: the rain stops and the sign shines out */
    if (kl_st[KL_NIGHT] > 0.02f)   /* TIDE: the sign again, broken up in the water */
        for (i = 0; i < 14; i++) {
            f32 y = wl + 4.0f + (f32)i * 2.6f, w = 30.0f * (1.0f - (f32)i / 16.0f), x = 48.0f + 5.0f * sin_turns(t * 0.3f + (f32)i * 0.21f);
            tw_hl(x - w, x + w * (0.6f + 0.4f * twh((uint32_t)(t * 3.0f) + (uint32_t)i)), y, 1.2f, 0.35f * kl_st[KL_NIGHT] * (1.0f - kl_st[KL_STOP] + kl_sq) * (1.0f - (f32)i / 15.0f));
        }
    {   /* the little sign on the hill only where it plays: KITE carries the lanterns to it, TIDE lights it */
        f32 sq = sat(kl_st[KL_GRAB] + kl_st[KL_STOP]) * (1.0f - kl_st[KL_SIGNZ]);
        if (sq > 0.02f) {
            if (sq > 0.3f) tw_prect(15.0f, 68.0f, 62.0f, 12.0f, 0.035f);   /* the sign's dark board, only while the sign is there (else it was a black hole in the hill) */
            g_text(17.0f, 70.0f, "KEELUNG", 8.0f, 1.3f, (0.6f + 0.4f * maxf(kl_sign, kl_sq) + 0.1f * sin_turns(t * 0.21f)) * sq, 0);
            tw_vl(22.0f, 80.0f, 84.0f, 1.0f, 0.5f * sq); tw_vl(70.0f, 80.0f, 84.0f, 1.0f, 0.5f * sq);
        }
    }
    if (kl_st[KL_SIGNZ] > 0.02f) {       /* RAIN: the sign, huge, on its two legs, rain running down the letters */
        f32 z = kl_st[KL_SIGNZ], sz = 31.0f, w = g_text_w("KEELUNG", sz), x0 = 120.0f - w * 0.5f, y0 = 58.0f;
        g_paint_in(z); g_rect(x0 - 6.0f, y0 - 6.0f, w + 12.0f, sz + 12.0f, 0.03f); g_paint_out();
        {   /* letter by letter: the played one lights up and glows, the rest wait dim */
            static const char *KL_W = "KEELUNG";
            f32 lx = x0;
            for (i = 0; i < 7; i++) {
                char c[2] = {KL_W[i], 0};
                f32 cw = g_text_w(c, sz), la = kl_let[i];
                if (la > 0.02f) g_glow(lx + cw * 0.5f, y0 + sz * 0.5f, 18.0f + 14.0f * la, 0.5f * la * z);
                g_text(lx, y0 - 3.0f * la, c, sz, 3.0f, z * (0.35f + 0.65f * la + 0.06f * sin_turns(t * 0.21f + (f32)i * 0.1f)), 0);
                lx += cw;
            }
        }
        tw_vl(x0 + 10.0f, y0 + sz + 6.0f, y0 + sz + 40.0f, 2.2f, 0.6f * z); tw_vl(x0 + w - 10.0f, y0 + sz + 6.0f, y0 + sz + 40.0f, 2.2f, 0.6f * z);
    }
}

/* =========================================================================================================
 * 台中 TAICHUNG (on LAVA, the bass). Tetrapods on the Gaomei shore: every bass note throws one up.
 *   K1 FOLD  more lines of swell          K2 HEAT  it boils: the sea squirms, the turbines race
 *   K3 LEAN  the wind leans on everything K4 SUB   one great slow swell from the deep
 * ========================================================================================================= */
#define TCN 9
static f32 tc_y[TCN], tc_v[TCN], tc_rot[TCN], tc_spl[TCN], tc_blade, tc_idle, tc_crab, tc_swell, tc_ca[12];
static uint32_t tc_ser[NVOICE];

static inline f32 tc_sq(f32 a) { return a * a; }
static f32 tc_sp;   /* GRAVEL: how far apart its three legs have flown */
static SMALL void tc_tetrapod(f32 x, f32 y, f32 s, f32 rot, f32 a)
{
    int k;
    for (k = 0; k < 3; k++) {
        f32 an = rot + (f32)k / 3.0f - 0.25f, d = tc_sp * (16.0f + 6.0f * (f32)k) * s, tw = tc_sp * 0.12f * (f32)(k - 1);
        f32 sx = x + cos_turns(an) * d, sy = y + sin_turns(an) * d, ex = sx + cos_turns(an + tw) * 13.0f * s, ey = sy + sin_turns(an + tw) * 13.0f * s;
        g_line(sx, sy, ex, ey, 9.0f * s, a);
        g_paint_in(a); g_line(sx, sy, ex, ey, 9.0f * s - 2.6f, 0.1f); g_paint_out();
        g_ring(ex, ey, 2.4f * s, 1.0f, a * 0.6f);
        if (tc_sp > 0.05f) g_ring(sx, sy, 2.0f * s, 1.0f, a * 0.6f);   /* (each leg a whole piece on its own) */
    }
    g_ring(x, y, 4.2f * s * (1.0f - 0.6f * tc_sp), 1.2f, a * (1.0f - 0.7f * tc_sp));
}

/* TAICHUNG: the shore's own pieces (sun, turbines, tetrapods, crabs, swell) put together eight ways */
enum { TC_SUNY, TC_SUNR, TC_BLADE, TC_WIND, TC_SWELL, TC_SUB, TC_LINE, TC_CRAB, TC_HOP, TC_RATTLE, TC_MIRROR, TC_NIGHT, TC_SPRAY, TC_SUNX,
       TC_PILE, TC_RING, TC_BIGT, TC_FARM, TC_GCRAB, TC_ARMY, TC_SPLIT, TC_TS, TC_NS };
static int16_t TCS[9][TC_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*  suny   sunr  blade wind  swell sub   line  crab  hop   rattle mirror night spray sunx    pile ring bigt farm gcrab army split ts */
    /* TETRAPOD: the breakwater, tetrapods hopping */
    {-4000, 60, 100, 0, 100, 0, 100, 0, 160, 0, 0, 0, 0, 15000, 0,0,0,0,0,0, 0, 100},
    /* CRAB: one fiddler crab fills the shore, waving its big claw */
    {-3400, 80, 60, 0, 30, 0, 40, 0, 80, 0, 60, 0, 0, 5200,  0,0,0,0,100,0, 0, 80},
    /* TURBINE: the offshore wind farm, rows of them out to sea */
    {-5000, 45, 260, 30, 80, 0, 80, 0, 100, 0, 0, 0, 0, 19600, 0,0,0,100,0,0, 0, 100},
    /* SEAWIND: the tetrapods heaped into a pile, the sea smashing over */
    {-1000, 80, 220, 160, 170, 20, 120, 0, 60, 30, 0, 0, 0, 19600, 100,0,0,0,0,0, 0, 100},
    /* SUNSET: one giant turbine sweeping across a giant sun */
    {  600, 190, 50, 0, 30, 0, 40, 0, 90, 0, 80, 0, 0, 12000, 0,0,100,0,0,0, 0, 100},
    /* MUD: twelve fiddler crabs at their burrows on the Gaomei mud, one for each note */
    {  400, 100, 40, 0, 10, 0, 25, 0, 70, 0, 50, 0, 0, 10000, 0,0,0,0,0,100, 0, 80},
    /* GRAVEL: the tetrapods along the shore; struck, one flies apart into its three legs and comes back together */
    { -800, 120, 80, 20, 60, 0, 60, 0, 120, 0, 0, 0, 0, 12000, 0,0,0,0,0,0, 100, 100},
    /* WAVE: giant tetrapods riding a storm swell */
    {  0, 80, 140, 40, 180, 50, 120, 0, 100, 0, 0, 0, 60, 15000, 0,0,0,0,0,0, 0, 170},
    /* TYPHOON: night, the turbine farm spinning flat out, the tetrapod ring thrown round by the storm */
    {-6000, 40, 340, 200, 200, 40, 100, 0, 140, 60, 0, 100, 90, 19600, 0,100,0,100,0,0, 0, 130},
};
SMALL static void tc_crabf(f32 x, f32 y, f32 s, f32 st, f32 claw, f32 a)
{
    int j;
    tw_pell(x, y, 5.0f * s, 3.2f * s, s > 1.5f ? 0.1f : 0.9f);
    if (s > 1.5f) { f32 xy[24]; g_disc(x - 1.5f * s, y + 0.5f * s, 0.5f * s, 0.25f * a); g_disc(x + 1.5f * s, y + 0.5f * s, 0.5f * s, 0.25f * a); for (j = 0; j < 12; j++) { xy[j * 2] = x + cos_turns((f32)j / 12.0f) * 5.0f * s; xy[j * 2 + 1] = y + sin_turns((f32)j / 12.0f) * 3.2f * s; } g_poly(xy, 12, 1, 0.5f * s, a); }
    for (j = -1; j <= 1; j += 2) {
        g_line(x + (f32)j * 4.0f * s, y + 1.0f * s, x + (f32)j * 8.0f * s, y + (4.0f + st * (f32)j) * s, 0.5f + 0.5f * s, a);
        g_line(x + (f32)j * 3.0f * s, y + 2.0f * s, x + (f32)j * 6.0f * s, y + (6.0f - st * (f32)j) * s, 0.5f + 0.5f * s, a);
    }
    tw_vl(x - 2.0f * s, y - 3.0f * s, y - 6.0f * s, 0.4f + 0.5f * s, a); tw_vl(x + 2.0f * s, y - 3.0f * s, y - 6.0f * s, 0.4f + 0.5f * s, a);
    g_disc(x - 2.0f * s, y - 6.5f * s, 0.9f * s, a); g_disc(x + 2.0f * s, y - 6.5f * s, 0.9f * s, a);
    g_line(x + 4.0f * s, y - 1.0f * s, x + 6.5f * s, y - 3.5f * s, 0.6f + 0.5f * s, a); g_disc(x + 7.0f * s, y - 4.0f * s, 0.9f * s, a);
    {   /* the big claw, held up with claw */
        f32 cx = x - 8.5f * s, cy = y - (3.5f + 0.4f * st + 5.0f * claw) * s, rr = s > 1.5f ? 1.0f : 0.6f, xy[28];
        g_line(x - 4.0f * s, y - 0.5f * s, cx + 2.5f * s * rr, cy + 1.2f * s, 0.8f + 0.5f * s, a);
        if (s <= 1.5f) { g_disc(cx, cy, 2.4f * s, a); return; }
        for (j = 0; j < 14; j++) {           /* the claw: a fat ellipse with the pincer cut in */
            f32 u = (f32)j / 13.0f, an = 0.56f + 0.88f * u;
            xy[j * 2] = cx + cos_turns(an) * 4.6f * s; xy[j * 2 + 1] = cy + sin_turns(an) * 2.8f * s;
        }
        tw_pell(cx, cy, 4.6f * s, 2.8f * s, 0.1f);
        g_poly(xy, 14, 0, 0.5f * s, a);
        g_line(xy[0], xy[1], cx + 0.5f * s, cy + 0.3f * s, 0.5f * s, a);
        g_line(xy[26], xy[27], cx + 0.5f * s, cy + 0.3f * s, 0.5f * s, a);
        g_line(cx + 0.5f * s, cy + 0.3f * s, cx - 6.0f * s, cy + (1.6f + 1.2f * claw) * s, 0.5f * s, a);   /* the finger */
    }
}
SMALL static void tc_turbine(f32 x, f32 base, f32 h, f32 bl, f32 lean, f32 rot, f32 w, f32 a)
{
    int j; f32 hy = base - h, hx = x + lean;
    g_line(x, base, hx, hy, w, a * 0.85f);
    for (j = 0; j < 3; j++) { f32 an = rot + (f32)j / 3.0f; g_line(hx, hy, hx + cos_turns(an) * bl, hy + sin_turns(an) * bl, w * 0.9f, a); }
    g_disc(hx, hy, w * 1.2f, a);
}
static f32 tc_st[TC_NS], tc_crabk, tc_kick, tc_kx, tc_kv, tc_snap, tc_bdx = 150.0f, tc_bdy;   /* every bass note goes through the whole shore: from where it landed (kx), out */
SMALL void tw_taichung_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, fold = vis->k[0], heat = vis->k[1], lean = vis->k[2], sub = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), wind, sw, xy[34], sunx = 150.0f, suny, sunr;
    int i, j, hs = 0, nf = 2 + (int)(fold * 7.99f);
    uint32_t heldm = 0;

    if (vis->fresh) {
        for (i = 0; i < TCN; i++) { tc_y[i] = tc_v[i] = 0.0f; tc_rot[i] = twh(9000U + (uint32_t)i); tc_spl[i] = 9.0f; }
        for (i = 0; i < NVOICE; i++) tc_ser[i] = vis->v[i].serial;
        tc_idle = 0.8f; tc_crab = -1.0f;
    }
    for (i = 0; i < NVOICE; i++) {
        int n = tw_pc(&vis->v[i]) * TCN / 12;
        if (vis->v[i].on) heldm |= 1U << n;
        if (vis->v[i].serial != tc_ser[i]) {
            tc_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) { tc_v[n] -= (150.0f + 110.0f * tw_vel(&vis->v[i])) * (0.6f + 0.4f * tc_st[TC_HOP]); tc_spl[n] = 0.0f; tc_idle = 3.0f;
                                tc_kick = 1.0f; tc_kv = 0.5f + 0.5f * tw_vel(&vis->v[i]); tc_kx = 120.0f + ((f32)n - 4.0f) * 26.5f; tc_snap = 1.0f; tc_ca[tw_pc(&vis->v[i])] = 1.0f; }
        }
    }
    tw_style(tc_st, TCS[vis->algo < 9 ? vis->algo : 0], TC_NS, vis);
    wind = (lean - 0.3f) * 1.4f + tc_st[TC_WIND];
    heat = sat(heat * tc_st[TC_SWELL]) + 0.5f * maxf(0.0f, tc_st[TC_SWELL] - 1.0f);
    sunx = tc_st[TC_SUNX];
    suny = 104.0f + tc_st[TC_SUNY]; sunr = 30.0f * tc_st[TC_SUNR];
    { f32 kv = sub; sub = sat(tc_st[TC_SUB]); suny += 34.0f * kv; sunr *= 1.0f + 0.45f * kv; }   /* SUB: the Gaomei sun sinks lower and bigger, the sea stays */
    if (0.0f > 0.4f && tc_crab < 0.0f) tc_crab = 0.0f;   /* CRAB, MUD: somebody is always crossing */
    tc_idle -= dt;
    if (tc_idle <= 0.0f) { tc_idle = 4.0f + 4.0f * rng_f(vis->rng); if (tc_crab < 0.0f) tc_crab = 0.0f; else tc_v[(int)(rng_f(vis->rng) * 8.99f)] -= 60.0f; }
    tc_kick = maxf(0.0f, tc_kick - dt * 0.9f); tc_snap = maxf(0.0f, tc_snap - dt * 5.0f);
    for (i = 0; i < 12; i++) tc_ca[i] = maxf(0.0f, tc_ca[i] - dt * 1.8f);
    tc_blade += dt * (0.08f + 0.9f * vis->k[1] + 0.3f * lev + 1.6f * tc_kick * tc_kv) * tc_st[TC_BLADE];   /* the bass gust turns every blade on the coast */
    tc_swell += dt * 0.05f;
    sw = sub * 20.0f * (0.5f + 0.5f * sin_turns(tc_swell));

    /* the sun going down over the strait */
    if (tc_st[TC_NIGHT] > 0.02f) tw_stars(40, 9400U, 110.0f, t, 0.6f * tc_st[TC_NIGHT]);
    g_glow(sunx, suny + 4.0f, minf(80.0f * tc_st[TC_SUNR], 40.0f + 40.0f * tc_st[TC_SUNR]), (0.24f + 0.25f * lev) * (1.0f - 0.6f * tc_st[TC_NIGHT]));
    sunr *= 1.0f + 0.05f * tc_kick * tc_kick * tc_kv;   /* the sun swells with each note */
    tw_pdisc(sunx, suny, sunr, (0.5f + 0.2f * lev) * (1.0f - 0.5f * tc_st[TC_NIGHT]));
    g_ring(sunx, suny, sunr, 1.2f, 0.9f);
    tw_prect(-(f32)G_BASE_X, 118.0f, 240.0f + 2.0f * (f32)G_BASE_X, 122.0f, 0.0f);
    tw_wide(118.0f, 118.0f, 1.0f, 0.5f);
    /* the turbines of the coast, out along the shore */
    {
        f32 fm = tc_st[TC_FARM], bg = tc_st[TC_BIGT];
        if (fm > 0.02f)                         /* TURBINE: the offshore farm, three rows deep */
            for (i = 0; i < 3; i++) for (j = 0; j < 6; j++) {
                f32 r = (f32)i, x = 10.0f + (f32)j * 44.0f + r * 15.0f - 8.0f * (f32)(i == 1), base = 108.0f + r * 14.0f, sc = 0.55f + 0.45f * r;
                tc_turbine(x, base, 44.0f * sc, 20.0f * sc, wind * 1.5f * sc, tc_blade * (1.0f + 0.05f * (f32)j) + r * 0.21f + (f32)j * 0.13f, 0.8f + 0.9f * sc, fm * (0.5f + 0.25f * r));
            }
        if (bg > 0.02f) {                        /* SUNSET: one giant turbine right across the sun */
            g_line(120.0f, 240.0f, 120.0f + wind * 3.0f, suny - 4.0f, 6.0f, bg * 0.9f);
            g_paint_in(bg); g_line(120.0f, 240.0f, 120.0f + wind * 3.0f, suny - 4.0f, 3.4f, 0.12f); g_paint_out();
            for (j = 0; j < 3; j++) {
                f32 an = tc_blade * 0.6f + (f32)j / 3.0f, ex = 120.0f + cos_turns(an) * 104.0f * bg, ey = suny - 4.0f + sin_turns(an) * 104.0f * bg;
                g_line(120.0f, suny - 4.0f, ex, ey, 5.0f, bg * 0.95f);
                g_paint_in(bg); g_line(120.0f + cos_turns(an) * 8.0f, suny - 4.0f + sin_turns(an) * 8.0f, ex, ey, 2.4f, 0.12f); g_paint_out();
            }
            g_disc(120.0f, suny - 4.0f, 7.0f * bg, bg);
        }
    }
    for (i = 0; i < 5; i++) {
        f32 fi = (f32)i, x = 22.0f + fi * 22.0f + fi * fi * 6.0f, h = 30.0f + fi * 9.0f, hy = 118.0f - h, bl = 11.0f + fi * 3.4f;
        f32 ka = 1.0f - sat(tc_st[TC_FARM] + tc_st[TC_BIGT]);
        if (i == 4) x = 214.0f;
        if (ka < 0.02f) continue;
        g_dim(ka);
        g_line(x, 118.0f, x + wind * 1.5f, hy, 1.4f + 0.2f * fi, 0.75f);
        for (j = 0; j < 3; j++) {
            f32 an = tc_blade * (1.0f + 0.07f * fi) + (f32)j / 3.0f + fi * 0.13f;
            g_line(x + wind * 1.5f, hy, x + wind * 1.5f + cos_turns(an) * bl, hy + sin_turns(an) * bl, 1.3f, 0.85f);
        }
        g_disc(x + wind * 1.5f, hy, 1.6f, 0.95f);
        if (tc_st[TC_MIRROR] > 0.02f) {   /* CRAB, SUNSET: the wet flat holds a second turbine upside down */
            f32 m = tc_st[TC_MIRROR] * 0.4f, wob = 1.2f * sin_turns(t * 0.3f + fi);
            g_line(x + wob, 118.0f, x + wind * 1.5f + wob, 118.0f + h, 1.2f, m);
            for (j = 0; j < 3; j++) {
                f32 an = tc_blade * (1.0f + 0.07f * fi) + (f32)j / 3.0f + fi * 0.13f;
                g_line(x + wind * 1.5f + wob, 118.0f + h, x + wind * 1.5f + wob + cos_turns(an) * bl, 118.0f + h - sin_turns(an) * bl, 1.1f, m);
            }
        }
        g_dim(1.0f);
    }
    if (tc_st[TC_MIRROR] > 0.02f && suny + sunr > 118.0f - 2.0f * sunr) {   /* ... and the sun under the line */
        f32 ry = 118.0f + (118.0f - suny);
        for (j = 0; j < 10; j++) { f32 yy = ry - sunr + (f32)j * sunr * 0.2f, q = (yy - ry) / sunr, w = sunr * (q * q < 1.0f ? sqrtfx(1.0f - q * q) : 0.0f); if (yy > 119.0f) tw_hl(sunx - w, sunx + w, yy, 2.4f, 0.4f * tc_st[TC_MIRROR]); }
    }
    /* the swell: FOLD lines of it, leaning with the wind, one big one from under with SUB */
    for (i = 0; i < nf; i++) {
        f32 u = ((f32)i + 0.5f) / (f32)nf, y = 124.0f + 62.0f * u * (0.4f + 0.6f * u), amp = (1.0f + 4.0f * u) * (0.6f + 1.6f * heat);
        for (j = 0; j < 17; j++) {
            f32 x = (f32)j * 15.0f, q = (x - 120.0f) * (1.0f / 80.0f), ph = (f32)j * 0.17f - t * (0.1f + 0.5f * heat) * (0.6f + 0.4f * u) + u * 1.7f, s1 = sin_turns(ph);
            xy[j * 2] = x + wind * 3.0f * (s1 + 1.0f) * u;
            f32 rr = (1.0f - tc_kick) * 220.0f * (0.7f + 0.3f * u), dd = (absf(x - tc_kx) - rr) * (1.0f / 14.0f);   /* the note's ring running out along the swell */
            xy[j * 2 + 1] = y - amp * (s1 + 0.4f * sin_turns(ph * 2.7f + 0.3f)) - sw * u / (1.0f + q * q) - 14.0f * u * tc_kick * tc_kv / (1.0f + dd * dd);
        }
        g_poly(xy, 17, 0, 1.0f + 0.6f * u, minf(0.8f, (0.2f + 0.3f * u) * tc_st[TC_LINE]));
    }
    /* the tetrapods: the back row lies there, the front nine are the notes */
    if (tc_st[TC_ARMY] < 0.5f) for (i = 0; i < 8; i++) tc_tetrapod(16.0f + (f32)i * 30.0f, 204.0f - sw * 0.25f + 3.0f * twh(9200U + (uint32_t)i) - 5.0f * tc_kick * tc_kv / (1.0f + tc_sq((absf(16.0f + (f32)i * 30.0f - tc_kx) - (1.0f - tc_kick) * 200.0f) * (1.0f / 16.0f))), 0.78f, twh(9300U + (uint32_t)i), 0.45f * (1.0f - sat(tc_st[TC_PILE] + tc_st[TC_RING] + tc_st[TC_GCRAB] * 0.2f + tc_st[TC_ARMY] * 0.6f + (tc_st[TC_TS] - 1.0f))));
    while (hs < TCN && !((heldm >> hs) & 1U)) hs++;
    for (i = 0; i < TCN; i++) {
        f32 wp = tc_st[TC_PILE], wr = tc_st[TC_RING], w0 = maxf(0.0f, 1.0f - wp - wr), ts = tc_st[TC_TS];
        int row = i < 4 ? 0 : i < 7 ? 1 : 2, col = i < 4 ? i : i < 7 ? i - 4 : i - 7;
        f32 ra = (f32)i / (f32)TCN + t * 0.015f, ss = ts * w0 + 1.3f * wp + 0.95f * wr;
        f32 x = (120.0f + ((f32)i - 4.0f) * 26.5f * ts) * w0 + (120.0f + ((f32)col - 0.5f * (f32)(3 - row)) * 36.0f) * wp + (sunx + cos_turns(ra) * 82.0f) * wr;
        f32 by = (224.0f - sw * 0.35f - 14.0f * (ts - 1.0f)) * w0 + (218.0f - (f32)row * 30.0f - sw * 0.2f) * wp + (suny + sin_turns(ra) * 82.0f) * wr, hover = (heldm >> i) & 1U ? (-34.0f - 5.0f * sin_turns(t * 0.6f + (f32)i * 0.2f)) * tc_st[TC_HOP] : 0.0f;
        f32 was = tc_y[i];
        spring_z(&tc_y[i], &tc_v[i], hover, 9.0f, hover < 0.0f ? 0.45f : 0.3f, dt);
        if (tc_y[i] > 0.0f) { tc_y[i] = 0.0f; if (tc_v[i] > 30.0f && was < -4.0f) tc_spl[i] = 0.0f; tc_v[i] = -tc_v[i] * 0.35f; }
        tc_rot[i] += dt * (tc_v[i] * 0.004f + ((heldm >> i) & 1U ? 0.12f : 0.0f) + tc_st[TC_RATTLE] * 0.5f * sin_turns(t * 1.7f + (f32)i * 0.37f));
        if (tc_spl[i] < 1.0f) {
            f32 q = tc_spl[i];
            for (j = -2; j <= 2; j++) g_line(x + (f32)j * 5.0f, by + 8.0f, x + (f32)j * (9.0f + 14.0f * q) + wind * 10.0f * q, by + 8.0f - (22.0f - absf((f32)j) * 5.0f) * sin_turns(q * 0.5f), 1.2f, 0.8f * (1.0f - q) * (1.0f - tc_st[TC_ARMY]));
            tc_spl[i] += dt * 1.8f;
        }
        tc_sp = tc_st[TC_SPLIT] * sat(-tc_y[i] * (1.0f / 14.0f) + 0.06f + 0.06f * sin_turns(t * 0.2f + (f32)i * 0.11f));   /* GRAVEL: struck, it flies apart into its three legs; they come back together as it settles */
        if (tc_st[TC_ARMY] < 0.5f) tc_tetrapod(x, by + tc_y[i] - tc_st[TC_RATTLE] * 1.6f * absf(sin_turns(t * 2.3f + (f32)i * 0.61f)), ss, tc_rot[i], (0.6f + 0.4f * sat(-tc_y[i] * 0.1f)) * (1.0f - 0.2f * tc_st[TC_GCRAB] - tc_st[TC_ARMY]));
    }
    if (tc_st[TC_GCRAB] > 0.02f) {              /* CRAB: a fiddler crab on the shore in front of the tetrapods: it scuttles over to the one that sounds and waves its big claw, slow and wide for a low note, quick and small for a high one */
        f32 g = tc_st[TC_GCRAB], sc = 2.8f * g, tx = hs < TCN ? 120.0f + ((f32)hs - 4.0f) * 26.5f * tc_st[TC_TS] + 26.0f : 130.0f + 40.0f * sin_turns(t * 0.05f), hi = hs < TCN ? (f32)hs / (f32)(TCN - 1) : 0.5f, ck, wv;
        tc_crabk += dt * ((heldm ? 1.0f : 0.1f) - tc_crabk) * 12.0f;
        ck = sat(tc_crabk);
        tw_ease(&tc_bdx, tx, 3.0f, dt);           /* where it stands: it scuttles sideways, as crabs do */
        tc_bdy += dt * (0.5f + 2.5f * hi) * (0.3f + ck);   /* the wave's phase: quicker for a high note */
        wv = ck * (1.0f - 0.6f * hi) * sin_turns(tc_bdy);
        tc_crabf(tc_bdx, 226.0f, sc, 0.5f * sin_turns(t * 2.0f) * sat(absf(tx - tc_bdx) * 0.1f) + 0.8f * tc_snap, sat(0.25f + 0.75f * ck + 0.5f * wv), 0.95f * g);
    }
    tc_sp = 0.0f;
    if (tc_st[TC_SPRAY] > 0.02f)   /* SEAWIND: the sea comes over the tetrapods in white */
        for (i = 0; i < 26; i++) {
            f32 h = twh(9500U + (uint32_t)i), u = fractf(t * (0.45f + 0.3f * h) + h * 3.0f), x = 8.0f + 224.0f * h + 20.0f * u * (wind + 0.3f);
            g_disc(x, 200.0f - 60.0f * u * (1.0f - u) * 4.0f * (0.4f + 0.6f * twh(9600U + (uint32_t)i)), 1.0f + 1.6f * (1.0f - u), tc_st[TC_SPRAY] * 0.8f * (1.0f - u));
        }
    if (tc_crab >= 0.0f) {                      /* a fiddler crab has business on the other side */
        f32 x = 250.0f - 270.0f * tc_crab;
        tc_crab += dt * 0.07f;
        if (tc_crab > 1.0f) tc_crab = -1.0f;
        tc_crabf(x, 196.0f - sw * 0.25f, 1.0f, sin_turns(t * 2.5f), 0.0f, 0.95f * (1.0f - sat(tc_st[TC_GCRAB] + tc_st[TC_ARMY])));
    }
    if (tc_st[TC_ARMY] > 0.02f) {               /* MUD: out on the Gaomei mud at low tide, twelve fiddler crabs at their burrows: each note is one of them, up out of its hole waving its big claw at the tide */
        f32 g = tc_st[TC_ARMY];
        g_dim(g);
        for (i = 0; i < 5; i++) tw_hl(-(f32)G_BASE_X, 240.0f + (f32)G_BASE_X, 172.0f + (f32)(i * i) * 3.5f, 1.0f, 0.12f * g);   /* the wet flat */
        for (i = 0; i < 12; i++) {
            int row = i < 6;   /* six far, six near */
            f32 a = tc_ca[i], wv = 0.5f + 0.5f * sin_turns(t * 0.23f + (f32)i * 0.37f), s2 = row ? 1.3f : 1.8f;
            f32 hx = row ? 28.0f + (f32)i * 40.0f : 14.0f + (f32)(i - 6) * 42.0f, hy = row ? 182.0f : 216.0f + 3.0f * (f32)(i & 1);
            f32 up = sat(a * 1.6f), cx = hx + 4.0f * s2, cy = hy - 3.0f * s2 * up;
            tw_pell(hx - 4.0f * s2, hy + 1.0f * s2, 3.0f * s2, 1.0f * s2, 0.0f);   /* the burrow */
            g_ring(hx - 4.0f * s2, hy + 1.0f * s2, 3.0f * s2, 0.6f, 0.35f);
            tc_crabf(cx, cy, s2, sin_turns(t * 2.0f + (f32)i * 0.7f) * (0.3f + up), sat(a * 1.3f + 0.25f * wv * wv * wv), 0.55f + 0.45f * up);
        }
        g_dim(1.0f);
    }
}

/* =========================================================================================================
 * 屏東 PINGTUNG (on TWANG, the plucked strings). The whole county is strung: an old man's yueqin by the
 * Hengchun gate, the line along the old wall, a tuna line at Donggang, the Wang Ye boat's rigging, the
 * Sandimen bridge's hangers, the Dapeng Bay sailboats' stays, the string the Wanluan trotters hang from,
 * the fronds of a palm on the Kenting shore. Every note is one of those strings, low on the left; it
 * shakes, and what hangs on it answers.
 *   K1 DAMP  how soon a string stops shaking   K2 PICK  where along the string it is plucked
 *   K3 TONE  fat strings .. hair-thin ones     K4 BUZZ  the downslope wind: everything leans and rattles
 * ========================================================================================================= */
#define PSN 12
static TwFly ps_fly;
static f32 ps_a[PSN], ps_ph[PSN], ps_w[8], ps_pk = 0.5f, ps_nod, ps_nodv, ps_sw, ps_swv, ps_lev, ps_idle;
static f32 ps_tm = 1.0f, ps_tuna, ps_tpos, ps_tsz, ps_boat[3], ps_boatv[3], ps_hang[4], ps_hangv[4], ps_deck, ps_deckv, ps_coco = -1.0f, ps_cx;
static uint32_t ps_ser[NVOICE];

SMALL static f32 ps_amp(int j, int n)            /* string j of n: the loudest of the notes that fall on it */
{
    int k; f32 m = 0.0f;
    for (k = 0; k < PSN; k++) if (k * n / PSN == j) m = maxf(m, ps_a[k]);
    return m;
}
SMALL static f32 ps_phase(int j, int n) { return ps_ph[(j * PSN + PSN / 2) / n % PSN]; }
SMALL static void ps_str(f32 x0, f32 y0, f32 x1, f32 y1, f32 amp, f32 ph, f32 w, f32 a)   /* a string, shaking: its blur either side, widest where it was plucked */
{
    f32 dx = x1 - x0, dy = y1 - y0, l = sqrtfx(dx * dx + dy * dy) + 0.001f, nx = -dy / l, ny = dx / l, xy[18];
    int k, j;
    if (amp < 0.3f) { g_line(x0, y0, x1, y1, w, a); return; }
    amp *= 2.2f;   /* played big: the blur either side, and the string itself whipping through it, with its overtone */
    g_glow(x0 + dx * ps_pk, y0 + dy * ps_pk, 6.0f + amp * 1.5f, minf(0.5f, 0.05f * amp) * a);
    for (j = -1; j <= 1; j++) {
        for (k = 0; k < 9; k++) {
            f32 u = (f32)k * 0.125f, e = u < ps_pk ? u / ps_pk : (1.0f - u) / (1.0f - ps_pk), d = amp * e * (j ? (f32)j * (0.75f + 0.25f * sin_turns(ph)) : sin_turns(ph) + 0.3f * sin_turns(ph * 2.0f + u));
            xy[k * 2] = x0 + dx * u + nx * d; xy[k * 2 + 1] = y0 + dy * u + ny * d;
        }
        g_poly(xy, 9, 0, j ? w * 0.7f : w * 1.3f, j ? a * 0.45f : a);
    }
}
SMALL static void ps_tunaf(f32 x, f32 y, f32 s, f32 ang, f32 a)   /* a bluefin: the torpedo, the sickle tail, the finlets */
{
    f32 c = cos_turns(ang), sn = sin_turns(ang), b[16];
    int k;
    static const int8_t P[16] = {-22, 0, -12, -6, 4, -7, 16, -3, 20, 0, 16, 4, 4, 7, -12, 5};
#define TU(px, py) (x + ((f32)(px) * ps_tm * c - (f32)(py) * sn) * s), (y + ((f32)(px) * ps_tm * sn + (f32)(py) * c) * s)   /* ps_tm -1: it swims the other way */
    for (k = 0; k < 8; k++) { b[k * 2] = x + ((f32)P[k * 2] * ps_tm * c - (f32)P[k * 2 + 1] * sn) * s; b[k * 2 + 1] = y + ((f32)P[k * 2] * ps_tm * sn + (f32)P[k * 2 + 1] * c) * s; }
    tw_pfill(b, 8, 0.55f * a);
    g_poly(b, 8, 1, 1.2f, a);
    g_line(TU(-22, 0), TU(-31, -9), 1.4f, a); g_line(TU(-22, 0), TU(-31, 9), 1.4f, a); g_line(TU(-31, -9), TU(-27, 0), 1.0f, a); g_line(TU(-31, 9), TU(-27, 0), 1.0f, a);
    g_line(TU(0, -7), TU(-6, -13), 1.2f, a); g_disc(TU(12, -1), 1.2f * s, 0.0f); g_ring(TU(12, -1), 1.4f * s, 0.8f, a);
    for (k = 0; k < 4; k++) { g_disc(TU(-8 - k * 3, -5), 0.8f * s, a); g_disc(TU(-8 - k * 3, 5), 0.8f * s, a); }
#undef TU
}
SMALL static void ps_man(f32 x, f32 y, f32 nod, f32 strum, f32 tone, f32 a)   /* the old man on his stool, cap on, his yueqin across his lap */
{
    f32 xy[10], hx = x + 2.0f, hy = y - 62.0f + nod * 2.0f;
    int j;
    tw_vl(x - 12.0f, y, y - 22.0f, 1.4f, 0.6f * a); tw_vl(x + 12.0f, y, y - 22.0f, 1.4f, 0.6f * a); tw_hl(x - 15.0f, x + 15.0f, y - 22.0f, 2.0f, 0.7f * a);   /* stool */
    g_line(x + 6.0f, y - 26.0f, x + 22.0f, y - 22.0f, 5.0f, a); g_line(x + 22.0f, y - 22.0f, x + 22.0f + 2.0f * strum, y, 4.0f, a);   /* knee, shin, foot tapping */
    tw_hl(x + 18.0f + 2.0f * strum, x + 30.0f + 2.0f * strum, y, 3.0f, a);
    xy[0] = x - 10.0f; xy[1] = y - 26.0f; xy[2] = x + 8.0f; xy[3] = y - 26.0f; xy[4] = x + 10.0f; xy[5] = y - 52.0f; xy[6] = x - 1.0f; xy[7] = y - 56.0f; xy[8] = x - 11.0f; xy[9] = y - 50.0f;
    tw_shape(xy, 5, 1, 0.6f * a, 1.2f, a);   /* body in a loose shirt */
    g_disc(hx, hy, 7.5f, 0.85f * a);
    tw_hl(hx - 9.0f, hx + 11.0f, hy - 5.0f, 2.0f, a); g_arc(hx, hy - 5.0f, 7.0f, 0.5f, 1.0f, 2.0f, a);   /* cap */
    tw_pdisc(hx + 3.5f, hy - 0.5f, 1.1f, 0.0f);
    g_arc(hx + 2.0f, hy + 3.0f, 3.0f, 0.05f, 0.45f, 0.8f, 0.5f * a);   /* he smiles */
    {   /* the yueqin: round body on his lap, neck up to his left, four strings */
        f32 bx = x + 14.0f, by = y - 36.0f, ex = x - 26.0f, ey = y - 78.0f, lx = ex - bx, ly = ey - by, l = sqrtfx(lx * lx + ly * ly), ux = lx / l, uy = ly / l, nx = -uy, ny = ux;
        tw_pdisc(bx, by, 15.0f, 0.15f * a);
        g_ring(bx, by, 15.0f, 1.6f, a); g_ring(bx, by, 11.0f, 0.8f, 0.3f * a);
        g_line(bx + ux * 15.0f + nx * 2.5f, by + uy * 15.0f + ny * 2.5f, ex + nx * 2.5f, ey + ny * 2.5f, 1.2f, 0.8f * a);
        g_line(bx + ux * 15.0f - nx * 2.5f, by + uy * 15.0f - ny * 2.5f, ex - nx * 2.5f, ey - ny * 2.5f, 1.2f, 0.8f * a);
        for (j = 0; j < 4; j++) { f32 d = l - 6.0f + (f32)(j >> 1) * 4.0f, sd = (j & 1) ? 1.0f : -1.0f; g_line(bx + ux * d + nx * 2.0f * sd, by + uy * d + ny * 2.0f * sd, bx + ux * d + nx * 7.0f * sd, by + uy * d + ny * 7.0f * sd, 1.8f, a); }
        for (j = 0; j < 4; j++) {
            f32 o = ((f32)j - 1.5f) * 1.3f, sx = bx - ux * 6.0f + nx * o, sy = by - uy * 6.0f + ny * o;
            ps_str(sx, sy, ex + nx * o * 0.6f, ey + ny * o * 0.6f, ps_amp(j, 4) * 5.0f, ps_phase(j, 4), 0.6f + 0.8f * (1.0f - tone), a);
        }
        g_line(x + 6.0f, y - 50.0f, bx - 2.0f - 3.0f * strum, by + 2.0f, 4.0f, a);           /* the right arm, strumming */
        g_line(x - 6.0f, y - 50.0f, x - 16.0f, y - 60.0f, 4.0f, a);                          /* the left hand up the neck */
    }
}

static f32 ps_st[1];
SMALL void tw_hengchun_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, damp = vis->k[0], tone = vis->k[2], wind = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), G = 214.0f, gust, sw = 0.0f, tw = 0.6f + 1.2f * (1.0f - tone);
    int i, j, k, pk, ev = 0, evs = 0, p = vis->algo & 7;
    f32 evp = 0.5f, evv = 0.0f;
    (void)ps_st;

    if (vis->fresh) {
        for (i = 0; i < NVOICE; i++) ps_ser[i] = vis->v[i].serial;
        for (i = 0; i < 8; i++) ps_w[i] = i == p ? 1.0f : 0.0f;
        tw_parts_clear();
        ps_idle = 1.0f; ps_coco = -1.0f;
    }
    for (i = 0; i < NVOICE; i++) {
        int s = tw_pc(&vis->v[i]);
        if (vis->v[i].serial != ps_ser[i]) {
            ps_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) { ps_a[s] = maxf(ps_a[s], 0.6f + 0.4f * tw_vel(&vis->v[i])); ev = 1; evs = s; evp = tw_pf(vis->v[i].pitch); evv = tw_vel(&vis->v[i]); ps_idle = 3.0f; }
        }
        if (vis->v[i].on && vis->v[i].gate) ps_a[s] = maxf(ps_a[s], 0.35f * vis->v[i].env);   /* held: it keeps shaking */
    }
    for (k = 0; k < PSN; k++) { ps_a[k] = maxf(0.0f, ps_a[k] - ps_a[k] * dt * (1.0f + 6.0f * damp)); ps_ph[k] += dt * (11.0f + 0.9f * (f32)k); }
    tw_ease(&ps_pk, 0.15f + 0.7f * vis->k[1], 6.0f, dt);
    tw_ease(&ps_lev, lev, 5.0f, dt);
    for (i = 0; i < 8; i++) tw_ease(&ps_w[i], i == p ? 1.0f : 0.0f, 2.6f, dt);
    gust = wind * 1.6f + 0.4f * sin_turns(t * 0.07f) + 0.25f * sin_turns(t * 0.19f);
    if (ev) { ps_nodv += 40.0f; ps_swv += (evp - 0.5f) * 2.0f * (0.6f + 0.4f * evv) * 45.0f; }   /* SONG: low notes push the palm left, high ones right */
    spring_z(&ps_nod, &ps_nodv, 0.0f, 12.0f, 0.3f, dt);
    spring_z(&ps_sw, &ps_swv, 0.0f, 5.0f, 0.25f, dt);
    ps_idle -= dt;

    tw_stars(26, 9601U, 140.0f, t, 0.35f * (ps_w[0] + ps_w[1] + ps_w[4] + ps_w[6]));
    tw_fly(&ps_fly, p, vis->fresh, t);
    for (pk = 0; pk < 9; pk++) {
        f32 w = 1.0f, dy = 0.0f;
        if (tw_fly_skip(&ps_fly, p, pk)) continue;
        j = pk < 8 ? pk : p;
        tw_scene(j);   /* the old place drifts apart and fades while the new one glides together: a crossfade, never black */
        switch (j) {
        case 0: {   /* MOON: the old man by the south gate of Hengchun plays his yueqin; the notes go off on the wind, each at its own height */
            f32 gx = 132.0f;
            tw_piece();
            tw_wide(G, G, 1.0f, 0.5f);
            tw_piece();
            tw_prect(gx, G - 70.0f, 104.0f, 70.0f, 0.05f);   /* the gate, behind him: wall, arch, the tower on top */
            tw_piece();
            tw_hl(gx, gx + 104.0f, G - 70.0f, 1.2f, 0.5f); tw_vl(gx, G - 70.0f, G, 1.0f, 0.4f); tw_vl(gx + 104.0f, G - 70.0f, G, 1.0f, 0.4f);
            tw_piece();
            for (i = 0; i < 9; i++) g_rect(gx + 2.0f + (f32)i * 11.5f, G - 76.0f, 6.0f, 6.0f, 0.0f), tw_hl(gx + 2.0f + (f32)i * 11.5f, gx + 8.0f + (f32)i * 11.5f, G - 76.0f, 1.0f, 0.45f);
            tw_piece();
            g_arc(gx + 52.0f, G - 22.0f, 18.0f, 0.5f, 1.0f, 1.2f, 0.5f); tw_vl(gx + 34.0f, G - 22.0f, G, 1.2f, 0.5f); tw_vl(gx + 70.0f, G - 22.0f, G, 1.2f, 0.5f);
            tw_piece();
            g_glow(gx + 52.0f, G - 14.0f, 22.0f, 0.18f + 0.3f * ps_lev);           /* the lamp in the arch: brighter as he plays */
            tw_piece();
            {   /* the moon over the gate is the body of a yueqin as well: its four strings shake with his, and it swells and glows as he plays */
                f32 mx = 186.0f, my = 62.0f, mr = 30.0f + 2.0f * ps_lev + 0.08f * ps_nod;
                tw_pdisc(mx, my, mr, 0.12f + 0.25f * ps_lev);
                g_glow(mx, my, mr * 2.4f, 0.12f + 0.35f * ps_lev);
                g_ring(mx, my, mr, 1.4f, 0.9f);
                for (k = 0; k < 4; k++) { f32 o = ((f32)k - 1.5f) * 9.0f, h = mr * 0.95f - absf(o) * 0.4f; ps_str(mx + o, my - h, mx + o, my + h, ps_amp(k, 4) * 4.0f, ps_phase(k, 4), 1.0f, 0.75f); }
                for (k = 0; k < 4; k++) if (ps_amp(k, 4) > 0.05f) g_ring(mx, my, mr + 6.0f + 10.0f * (1.0f - ps_amp(k, 4)) + (f32)k * 5.0f, 0.8f, 0.5f * ps_amp(k, 4));   /* rings of sound off its rim */
            }
            ps_man(76.0f, G, ps_nod * 0.1f, sat(ps_nod * 0.05f), tone, 1.0f);
            tw_piece();
            if (ev && p == 0) tw_emit(62.0f, G - 60.0f - 90.0f * evp, 18.0f + 30.0f * (wind + 0.4f), -6.0f, 0);
            break; }
        case 1: {   /* SOFT: the old wall of Hengchun is the neck: its merlons are the frets, one long string runs along its top */
            f32 x0 = -14.0f, x1 = 254.0f, wy = 150.0f;
            tw_piece();
            tw_prect(-(f32)G_BASE_X, wy, 240.0f + 2.0f * (f32)G_BASE_X, G - wy, 0.07f);
            tw_piece();
            tw_wide(wy, wy, 1.4f, 0.7f);
            f32 gm = 0.0f;
            tw_piece();
            for (k = 0; k < PSN; k++) gm = maxf(gm, ps_a[k]);
            tw_piece();
            for (k = 0; k < 6; k++) {   /* the courses of coral stone ripple right through the wall and the gate as it plays */
                f32 cx2[26];
                for (i = 0; i < 13; i++) { cx2[i * 2] = -(f32)G_BASE_X + (f32)i * (240.0f + 2.0f * (f32)G_BASE_X) / 12.0f; cx2[i * 2 + 1] = G - 6.0f - (f32)k * 9.0f + 3.5f * gm * sin_turns((f32)i * 0.21f - t * 1.4f + (f32)k * 0.15f); }
                g_poly(cx2, 13, 0, 0.8f, 0.18f + 0.3f * gm);
            }
            tw_piece();
#if G_BASE_X > 0
            for (i = -(G_BASE_X / 20 + 1); i < 0 || (i >= 12 && 4.0f + (f32)i * 20.0f < 240.0f + (f32)G_BASE_X); i += (i == -1 ? 13 : 1)) {   /* (the MPC's wider screen: the wall goes on to both edges, merlons that are not frets) */
                f32 x = 4.0f + (f32)i * 20.0f;
                tw_prect(x, wy - 14.0f, 11.0f, 14.0f, 0.06f); tw_hl(x, x + 11.0f, wy - 14.0f, 1.2f, 0.7f); tw_vl(x, wy - 14.0f, wy, 1.0f, 0.6f); tw_vl(x + 11.0f, wy - 14.0f, wy, 1.0f, 0.6f);
            }
#endif
            for (i = 0; i < 12; i++) {
                f32 x = 4.0f + (f32)i * 20.0f, lit = ps_a[i], my2 = wy - 6.0f * (lit + 0.45f * (ps_a[(i + 11) % 12] + ps_a[(i + 1) % 12])) * absf(sin_turns(ps_ph[i] * 0.2f));
                tw_prect(x, my2 - 14.0f, 11.0f, wy - my2 + 14.0f, 0.06f + 0.8f * lit);   /* the merlon jumps, its neighbours with it */
                tw_hl(x, x + 11.0f, my2 - 14.0f, 1.2f, 0.7f); tw_vl(x, my2 - 14.0f, wy, 1.0f, 0.6f); tw_vl(x + 11.0f, my2 - 14.0f, wy, 1.0f, 0.6f);
                if (lit > 0.05f) g_glow(x + 5.5f, my2 - 7.0f, 14.0f, 0.4f * lit);
            }
            tw_piece();
            {   /* the string from the nut at the left to the bridge at the right; it sounds from the lit fret on */
                int top = 0; f32 m = 0.0f;
                for (k = 0; k < PSN; k++) if (ps_a[k] > m) { m = ps_a[k]; top = k; }
                tw_hl(x0, 4.0f + (f32)top * 20.0f + 5.5f, wy - 20.0f, tw, 0.75f);
                ps_str(4.0f + (f32)top * 20.0f + 5.5f, wy - 20.0f, x1, wy - 20.0f, m * 8.0f, ps_ph[top], tw * 1.3f, 1.0f);
                tw_vl(x0, wy - 26.0f, wy - 14.0f, 2.0f, 0.8f); tw_vl(x1, wy - 26.0f, wy - 14.0f, 2.0f, 0.8f);   /* nut and bridge */
            }
            tw_piece();
            {   /* the south gate: an arch through the wall, a plaque over it, the old doors open */
                f32 gx = 120.0f, gy = G, hw = 17.0f + 2.5f * gm, ht = 40.0f + 6.0f * gm * sin_turns(t * 2.2f), xy[22];
                for (k = 0; k <= 10; k++) { f32 an = 0.5f + 0.5f * (f32)k / 10.0f; xy[k * 2] = gx + cos_turns(an) * hw; xy[k * 2 + 1] = gy - ht + hw + sin_turns(an) * hw; }
                xy[0] = gx - hw; xy[1] = gy; xy[20] = gx + hw; xy[21] = gy;
                tw_prect(gx - hw, gy - ht + hw, 2.0f * hw, ht - hw, 0.0f); tw_pdisc(gx, gy - ht + hw, hw, 0.0f);   /* the opening, cut right through the wall (a fill takes 8 corners at most: the 11-point arch never filled) */
                g_poly(xy, 11, 0, 1.6f, 0.85f);
                g_arc(gx, gy - ht + hw, hw + 5.0f, 0.5f, 1.0f, 1.0f, 0.5f);
                tw_prect(gx - 12.0f, gy - ht - 4.0f, 24.0f, 8.0f, 0.15f + 0.5f * ps_lev);
                g_poly((f32[]){gx - 12.0f, gy - ht - 4.0f, gx + 12.0f, gy - ht - 4.0f, gx + 12.0f, gy - ht + 4.0f, gx - 12.0f, gy - ht + 4.0f}, 4, 1, 1.0f, 0.8f);
                tw_l1(gx - hw, gy, gx - hw - 9.0f, gy - 3.0f, 0.6f); tw_l1(gx + hw, gy, gx + hw + 9.0f, gy - 3.0f, 0.6f);   /* the doors, swung open */
            }
            tw_piece();
            tw_wide(G, G, 1.0f, 0.5f);
            break; }
        case 2: {   /* DOUBLE: Donggang: a fishing line off a little boat; every note shakes it, and a bluefin jumps where the line goes in */
            f32 sea = 150.0f, rx = 62.0f, ry = 104.0f, lx = 168.0f, ly = sea + 2.0f, bob = 2.0f * sin_turns(t * 0.3f);
            tw_piece();
            for (i = 0; i < 6; i++) { f32 y = sea + (f32)i * (6.0f + (f32)i * 2.0f), amp = (1.0f + (f32)i * 0.6f) * (1.0f + 1.5f * ps_lev); tw_wave(y, amp, t * 0.2f + (f32)i, 0.3f, 0.9f, 0.18f + 0.06f * (f32)i); }
            tw_piece();
            {   /* the boat and the fisherman */
                f32 b[8] = {6.0f, sea - 6.0f + bob, 86.0f, sea - 10.0f + bob, 76.0f, sea + 6.0f + bob, 16.0f, sea + 6.0f + bob};
                tw_shape(b, 4, 1, 0.3f, 1.3f, 0.9f);
                tw_vl(40.0f, sea - 8.0f + bob, sea - 30.0f + bob, 4.0f, 0.9f); g_disc(40.0f, sea - 36.0f + bob, 5.0f, 0.9f); tw_hl(34.0f, 46.0f, sea - 41.0f + bob, 1.6f, 0.9f);
                g_line(40.0f, sea - 24.0f + bob, rx - 8.0f, ry + 20.0f + bob, 2.5f, 0.9f);
                g_line(rx - 18.0f, ry + 28.0f + bob, rx, ry + bob - 3.0f * ps_amp(0, 1), 1.6f, 0.9f);   /* the rod, bending as the line shakes */
            }
            ps_str(rx, ry + bob, lx, ly, ps_amp(0, 1) * 7.0f, ps_ph[evs], tw * 0.7f, 0.9f);
            tw_piece();
            g_ring(lx, ly + 1.0f, 3.0f + 4.0f * ps_amp(0, 1), 0.8f, 0.5f);
            tw_piece();
            if (ev && p == 2) { ps_tuna = 1.0f; ps_tm = rng_f(vis->rng) < 0.5f ? -1.0f : 1.0f; ps_tpos = lx + (ps_tm > 0.0f ? -30.0f : 30.0f) + 30.0f * rng_s(vis->rng); ps_tsz = 1.6f - 0.8f * evp; }   /* it comes up either way, fighting the line */
            tw_piece();
            if (ps_tuna > 0.0f) {   /* up out of the sea in an arc and back in: the lower the note, the bigger the fish */
                f32 u = 1.0f - ps_tuna, x = ps_tpos + 46.0f * u * ps_tm, y = sea + 6.0f - 64.0f * ps_tsz * 4.0f * u * (1.0f - u);
                ps_tunaf(x, y, ps_tsz, (-0.12f + 0.24f * u) * ps_tm + 0.05f * sin_turns(t * 7.0f), 1.0f);   /* (and it thrashes) */
                if (u > 0.1f && u < 0.9f) g_line(lx, ly, x - 20.0f * ps_tsz * ps_tm, y, 0.8f, 0.6f);   /* the line on it */
                if (u < 0.12f || u > 0.88f) for (k = 0; k < 5; k++) tw_l1(x + (f32)(k - 2) * 5.0f, sea + 2.0f, x + (f32)(k - 2) * 9.0f, sea - 10.0f * (1.0f - absf((f32)(k - 2)) * 0.3f), 0.7f);
                ps_tuna -= dt * 1.1f;
            }
            break; }
        case 3: {   /* BUZZ: the Wang Ye boat of Donggang on the beach, ready to burn: its rigging are the strings, each sends up a burst of gold paper */
            f32 hb = 168.0f, xy[16];
            static const uint8_t MT[3] = {64, 120, 172}, MH[3] = {70, 96, 64};
            xy[0] = 18.0f; xy[1] = hb - 22.0f; xy[2] = 44.0f; xy[3] = hb; xy[4] = 196.0f; xy[5] = hb; xy[6] = 224.0f; xy[7] = hb - 26.0f;
            xy[8] = 214.0f; xy[9] = hb + 26.0f; xy[10] = 30.0f; xy[11] = hb + 26.0f;
            tw_piece();
            for (k = 0; k < 4; k++) tw_wide(hb - 50.0f + (f32)k * 9.0f, hb - 50.0f + (f32)k * 9.0f + 2.0f * sin_turns(t * 0.15f + (f32)k), 0.8f, 0.12f + 0.05f * (f32)k);   /* the sea behind the beach */
            tw_piece();
            for (k = 0; k < 9; k++) {   /* the gold paper stacked under the hull */
                f32 px = 24.0f + (f32)k * 24.0f, ph = 8.0f + 5.0f * twh(9100U + (uint32_t)k);
                tw_prect(px, hb + 26.0f, 18.0f, ph, 0.25f); tw_hl(px, px + 18.0f, hb + 26.0f, 1.0f, 0.7f);
            }
            tw_piece();
            {   /* the fire: it catches as it is played, louder = higher */
                f32 burn = sat(0.15f + 1.4f * ps_lev);
                for (k = 0; k < 11; k++) {
                    f32 fx = 30.0f + (f32)k * 19.0f, am = ps_amp(k % 6, 6), h = (10.0f + 46.0f * burn + 30.0f * am) * (0.6f + 0.4f * twh((uint32_t)(t * 9.0f) * 13U + (uint32_t)k * 7U)), sw = 4.0f * sin_turns(t * 1.7f + (f32)k * 0.6f) + gust * 8.0f;
                    f32 fl[6] = {fx - 7.0f, hb + 30.0f, fx + sw, hb + 30.0f - h, fx + 7.0f, hb + 30.0f};
                    tw_shape(fl, 3, 1, 0.25f + 0.3f * burn, 1.0f, 0.5f + 0.5f * burn);
                }
                g_glow(120.0f, hb + 10.0f, 70.0f + 40.0f * burn, 0.2f + 0.35f * burn);
            }
            tw_piece();
            tw_shape(xy, 6, 1, 0.4f, 1.6f, 1.0f);
            tw_piece();
            g_ring(52.0f, hb + 10.0f, 7.0f, 1.2f, 0.9f); g_disc(52.0f, hb + 10.0f, 2.5f, 0.9f);   /* the eye on the bow */
            tw_piece();
            for (i = 0; i < 3; i++) {
                f32 mx = (f32)MT[i], top = hb - (f32)MH[i];
                tw_vl(mx, hb, top, 2.2f, 0.9f);
                { f32 fl = 6.0f * sin_turns(t * 1.3f + (f32)i) + gust * 6.0f; f32 f[6] = {mx, top, mx + 16.0f + fl, top + 4.0f, mx, top + 9.0f}; tw_shape(f, 3, 1, 0.6f, 1.0f, 0.9f); }
            }
            tw_piece();
            for (i = 0; i < 6; i++) {   /* the stays: masthead to bow, to stern, to each other */
                int m0 = i / 2, side = i & 1; f32 mx = (f32)MT[m0], top = hb - (f32)MH[m0], ex = side ? (m0 == 2 ? 224.0f : (f32)MT[m0 + 1]) : (m0 == 0 ? 18.0f : (f32)MT[m0 - 1]), ey = side ? (m0 == 2 ? hb - 26.0f : hb) : (m0 == 0 ? hb - 22.0f : hb);
                f32 am = ps_amp(i, 6);
                ps_str(mx, top + 4.0f, ex, ey, am * 5.0f, ps_phase(i, 6), tw * 0.8f, 0.85f);
                if (ev && p == 3 && evs * 6 / PSN == i) for (k = 0; k < 4; k++) tw_emit(lerpf(mx, ex, 0.5f), lerpf(top, ey, 0.5f), (rng_f(vis->rng) - 0.5f) * 50.0f + gust * 20.0f, -50.0f - 40.0f * rng_f(vis->rng), 1);
            }
            tw_piece();
            tw_wide(G, G, 1.0f, 0.5f);
            break; }
        case 4: {   /* BRIGHT: Sandimen: the suspension bridge between two ridges, its hangers are the strings; the deck dips where one is struck */
            f32 L0 = 28.0f, L1 = 212.0f, top = 92.0f, dk = 142.0f;
            tw_piece();
            if (ev && p == 4) { ps_deckv += 50.0f * (0.5f + 0.5f * evv); ps_cx = L0 + (L1 - L0) * ((f32)(evs * 8 / PSN) + 0.5f) / 8.0f; }
            spring_z(&ps_deck, &ps_deckv, 0.0f, 7.0f, 0.2f, dt);
            tw_piece();
            for (k = 0; k < 3; k++) { f32 y = 212.0f + (f32)k * 7.0f; g_line(30.0f, y, 210.0f, y + 2.0f * sin_turns(t * 0.3f + (f32)k), 1.0f, 0.25f + 0.1f * (f32)k); }   /* the river far down */
            tw_piece();
            { f32 r1[10] = {-40.0f, 60.0f, -10.0f, 70.0f, 20.0f, 92.0f, 34.0f, 160.0f, -40.0f, 240.0f}, r2[10] = {280.0f, 56.0f, 250.0f, 64.0f, 222.0f, 90.0f, 206.0f, 160.0f, 280.0f, 240.0f};
              g_mode(G_PAINT); g_fill(r1, 5, 0.2f); g_fill(r2, 5, 0.2f); g_mode(G_MAX); g_poly(r1, 4, 0, 1.2f, 0.6f); g_poly(r2, 4, 0, 1.2f, 0.6f); }
            tw_piece();
            {
                f32 cy[17], dy2[17];
                for (k = 0; k <= 16; k++) {
                    f32 u = (f32)k / 16.0f, x = lerpf(L0, L1, u), sag = 4.0f * u * (1.0f - u), d = (x - ps_cx) * (1.0f / 40.0f);
                    cy[k] = top + 34.0f * sag; dy2[k] = dk + 12.0f * sag + ps_deck * 0.25f / (1.0f + d * d) + gust * 2.0f * sag;
                    if (k) { g_line(lerpf(L0, L1, u - 0.0625f), cy[k - 1], x, cy[k], 1.6f, 0.95f); g_line(lerpf(L0, L1, u - 0.0625f), dy2[k - 1], x, dy2[k], 2.4f, 0.95f); tw_l1(lerpf(L0, L1, u - 0.0625f), dy2[k - 1] + 4.0f, x, dy2[k] + 4.0f, 0.5f); }
                }
                for (i = 0; i < 8; i++) {   /* the hangers */
                    int kk = 1 + i * 2; f32 x = lerpf(L0, L1, (f32)kk / 16.0f);
                    ps_str(x, cy[kk], x, dy2[kk], ps_amp(i, 8) * 4.0f, ps_phase(i, 8), tw * 0.8f, 0.9f);
                    g_disc(x, dy2[kk] + 2.0f, 1.4f, 0.4f + 0.6f * ps_amp(i, 8));   /* its lamp on the deck */
                }
                tw_vl(L0, top - 10.0f, dk + 20.0f, 3.0f, 0.9f); tw_vl(L1, top - 10.0f, dk + 20.0f, 3.0f, 0.9f);
            }
            tw_piece();
            tw_wide(G, G, 1.0f, 0.3f);
            break; }
        case 5: {   /* ZHENG: Dapeng Bay: three sailboats, each with two stays; a note fills that boat's sail and it runs */
            f32 sea = 168.0f;
            tw_piece();
            {   /* the bay bridge: one leaning pylon, its fan of cables */
                f32 bx0 = 40.0f, by = sea - 12.0f, px = 70.0f, py = sea - 46.0f;
                tw_hl(-(f32)G_BASE_X, 140.0f, by, 1.6f, 0.55f);
                g_line(px - 6.0f, by, px, py, 2.2f, 0.6f);
                for (k = 0; k < 5; k++) { tw_l1(px - 1.0f * (f32)k, py + 4.0f * (f32)k, bx0 + 50.0f + (f32)k * 14.0f, by, 0.35f); tw_l1(px - 1.0f * (f32)k, py + 4.0f * (f32)k, bx0 - (f32)k * 8.0f, by, 0.3f); }
            }
            tw_piece();
            for (i = 0; i < 4; i++) tw_wide(sea + 8.0f + (f32)i * 12.0f, sea + 8.0f + (f32)i * 12.0f + 2.0f * sin_turns(t * 0.2f + (f32)i), 0.8f, 0.2f + 0.08f * (f32)i + 0.2f * ps_lev);
            tw_piece();
            for (i = 0; i < 3; i++) {
                f32 x, mx, top, am0 = ps_amp(i * 2, 6), am1 = ps_amp(i * 2 + 1, 6), sail = sat(maxf(am0, am1) * 1.4f), hl[8];
                if (ev && p == 5 && evs * 3 / PSN == i) ps_boatv[i] += 40.0f + 30.0f * evv;
                spring_z(&ps_boat[i], &ps_boatv[i], 0.0f, 2.0f, 0.6f, dt);
                x = fractf(((f32)i * 0.33f + t * 0.006f + ps_boat[i] * 0.004f)) * 320.0f - 40.0f;
                mx = x + 4.0f; top = sea - 62.0f + (f32)i * 6.0f;
                hl[0] = x - 22.0f; hl[1] = sea; hl[2] = x + 24.0f; hl[3] = sea; hl[4] = x + 18.0f; hl[5] = sea + 8.0f; hl[6] = x - 16.0f; hl[7] = sea + 8.0f;
                tw_shape(hl, 4, 1, 0.4f, 1.2f, 0.9f);
                tw_vl(mx, sea, top, 1.6f, 0.9f);
                { f32 s[6] = {mx - 2.0f, top + 4.0f, mx - 2.0f, sea - 4.0f, mx - 20.0f - 10.0f * sail, sea - 4.0f}, bel = 8.0f * sail; tw_pfill(s, 3, 0.25f + 0.5f * sail); g_line(s[0], s[1], s[4] - bel * 0.3f, s[5] - bel, 1.2f, 0.9f); g_line(s[4] - bel * 0.3f, s[5] - bel, s[4], s[5], 1.2f, 0.9f); g_line(s[2], s[3], s[4], s[5], 1.2f, 0.9f); }
                ps_str(mx, top, x + 22.0f, sea, am0 * 4.0f, ps_phase(i * 2, 6), tw * 0.7f, 0.85f);
                ps_str(mx, top, x - 22.0f, sea, am1 * 4.0f, ps_phase(i * 2 + 1, 6), tw * 0.7f, 0.6f);
            }
            break; }
        case 6: {   /* BASS: Wanluan: a pig dancing on the lid of the big trotter pot, the fire roaring under it; every note it jumps, the pot boils up */
            f32 px = 120.0f, py = 172.0f, h, sq;
            tw_piece();
            if (ev && p == 6) { ps_hangv[0] = ps_hang[0] < 4.0f ? 90.0f + 70.0f * evv : ps_hangv[0] + 30.0f; ps_hangv[1] = (rng_f(vis->rng) - 0.5f) * 3.0f; for (k = 0; k < 3; k++) tw_emit(px - 40.0f + 80.0f * rng_f(vis->rng), py - 26.0f, (rng_f(vis->rng) - 0.5f) * 20.0f, -30.0f - 20.0f * rng_f(vis->rng), 2); }
            ps_hangv[0] -= 320.0f * dt; ps_hang[0] += ps_hangv[0] * dt;
            tw_piece();
            if (ps_hang[0] < 0.0f) { if (ps_hangv[0] < -40.0f) ps_hang[2] = 1.0f; ps_hang[0] = 0.0f; ps_hangv[0] = 0.0f; }
            ps_hang[2] = maxf(0.0f, ps_hang[2] - dt * 5.0f);
            ps_hang[1] += (ps_hangv[1] - ps_hang[1]) * minf(1.0f, dt * 4.0f) * (ps_hang[0] > 0.0f ? 1.0f : 0.0f) - ps_hang[1] * minf(1.0f, dt * 6.0f) * (ps_hang[0] > 0.0f ? 0.0f : 1.0f);
            h = ps_hang[0]; sq = ps_hang[2];
            tw_piece();
            {   /* the fire under the pot, on its brick stove */
                f32 burn = sat(0.3f + 1.3f * ps_lev);
                for (k = 0; k < 4; k++) tw_prect(px - 70.0f + (f32)k * 36.0f, py + 30.0f, 32.0f, 10.0f, 0.12f);
                tw_hl(px - 72.0f, px + 72.0f, py + 30.0f, 1.2f, 0.6f);
                for (k = 0; k < 9; k++) {
                    f32 fx = px - 52.0f + (f32)k * 13.0f, fh = (8.0f + 16.0f * burn) * (0.6f + 0.4f * twh((uint32_t)(t * 10.0f) * 7U + (uint32_t)k * 3U)), sw2 = 2.0f * sin_turns(t * 2.1f + (f32)k);
                    f32 fl[6] = {fx - 5.0f, py + 30.0f, fx + sw2, py + 30.0f - fh, fx + 5.0f, py + 30.0f};
                    tw_shape(fl, 3, 1, 0.3f + 0.3f * burn, 1.0f, 0.6f + 0.4f * burn);
                }
                g_glow(px, py + 24.0f, 50.0f, 0.25f + 0.3f * burn);
            }
            tw_piece();
            {   /* the pig: round, pink-in-one-colour, a snout, flappy ears, a curly tail; it lands squashed */
                f32 bx = px + 4.0f * ps_hang[1], by = py - 43.0f - h + 3.0f * sq, rx = 22.0f * (1.0f + 0.15f * sq), ry = 14.0f * (1.0f - 0.2f * sq), air = sat(h / 20.0f), ang = ps_hang[1] * 0.02f;
                f32 hx = bx + 22.0f, hy = by - 6.0f - 2.0f * air;
                for (k = 0; k < 4; k++) {   /* legs: tucked in the air, planted on the lid */
                    f32 lx = bx - 13.0f + (f32)k * 8.5f, kick = air * (k & 1 ? 5.0f : -5.0f);
                    g_line(lx, by + ry - 3.0f, lx + kick, by + ry + 6.0f - 3.0f * air, 3.2f, 0.95f);
                    g_disc(lx + kick, by + ry + 7.0f - 3.0f * air, 2.0f, 0.95f);
                }
                tw_pell(bx, by, rx, ry, 0.35f); g_ellipse(bx, by, rx, ry, 1.6f, 1.0f);
                g_arc(bx - rx - 3.0f, by - 6.0f, 4.0f, 0.1f, 0.95f + 0.1f * sin_turns(t * 3.0f), 1.2f, 0.9f);   /* the tail */
                tw_pdisc(hx, hy, 11.0f, 0.38f); g_ring(hx, hy, 11.0f, 1.6f, 1.0f);
                { f32 e1[6] = {hx - 7.0f, hy - 8.0f, hx - 2.0f, hy - 18.0f - 4.0f * air, hx + 1.0f, hy - 9.0f}, e2[6] = {hx + 2.0f, hy - 9.0f, hx + 9.0f, hy - 17.0f - 4.0f * air, hx + 9.0f, hy - 6.0f}; tw_shape(e1, 3, 1, 0.3f, 1.2f, 0.95f); tw_shape(e2, 3, 1, 0.3f, 1.2f, 0.95f); }
                tw_pell(hx + 9.0f, hy + 2.0f, 5.0f, 4.0f, 0.5f); g_ellipse(hx + 9.0f, hy + 2.0f, 5.0f, 4.0f, 1.2f, 1.0f);   /* the snout */
                g_disc(hx + 7.5f, hy + 2.0f, 0.9f, 0.0f); g_disc(hx + 10.5f, hy + 2.0f, 0.9f, 0.0f);
                g_disc(hx + 2.0f, hy - 3.0f, 1.4f, 1.0f);   /* the eye */
                if (air > 0.3f) g_arc(hx + 4.0f, hy + 6.0f, 3.0f, 0.05f, 0.45f, 1.0f, 0.9f);   /* it grins in the air */
                (void)ang;
            }
            tw_piece();
            {   /* the pot, steaming more as it is played */
                /* a deep straight-sided stockpot with two ear handles */
                tw_prect(px - 58.0f, py - 22.0f, 116.0f, 40.0f, 0.3f);
                g_ellipse(px, py - 22.0f, 58.0f, 7.0f, 1.8f, 1.0f);
                tw_vl(px - 58.0f, py - 22.0f, py + 18.0f, 1.8f, 1.0f); tw_vl(px + 58.0f, py - 22.0f, py + 18.0f, 1.8f, 1.0f); tw_hl(px - 58.0f, px + 58.0f, py + 18.0f, 1.8f, 1.0f);
                tw_hl(px - 58.0f, px + 58.0f, py - 10.0f, 1.0f, 0.4f);
                g_ring(px - 64.0f, py - 12.0f, 5.0f, 1.6f, 0.9f); g_ring(px + 64.0f, py - 12.0f, 5.0f, 1.6f, 0.9f);
                for (i = 0; i < 6; i++) { f32 h = twh(9680U + (uint32_t)i), u = fractf(t * (0.15f + 0.1f * h + 0.3f * ps_lev) + h), x = px - 40.0f + 80.0f * h + 8.0f * sin_turns(u + h * 3.0f) + gust * 10.0f * u; g_arc(x, py - 30.0f - 50.0f * u, 5.0f + 6.0f * u, 0.5f, 1.0f, 1.0f, 0.5f * (1.0f - u) * (0.5f + ps_lev)); }
                for (i = 0; i < 8; i++) g_ring(px - 44.0f + (f32)i * 12.5f, py - 22.0f + 2.0f * sin_turns(t * 0.7f + (f32)i * 0.4f), 1.5f + 2.5f * ps_lev * twh(9690U + (uint32_t)i), 0.8f, 0.6f);   /* it bubbles */
            }
            tw_piece();
            tw_wide(G, G, 1.0f, 0.5f);
            break; }
        default: {   /* SONG: a coconut palm on the Kenting shore: its fronds are the strings; a hard one brings a coconut down */
            f32 bx = 96.0f, sea = 176.0f, hx, hy, lean = 0.015f + 0.03f * gust + 0.008f * ps_sw;
            tw_piece();
            for (i = 0; i < 4; i++) { f32 y = sea + (f32)i * 9.0f; tw_wave(y, 1.5f, t * 0.25f + (f32)i, 0.5f, 0.8f, 0.2f + 0.07f * (f32)i + 0.15f * ps_lev); }
            tw_piece();
            {   /* the trunk, a slow curve, rings up it */
                f32 px0 = bx, py0 = G, ang = -0.25f + lean;
                for (k = 0; k < 10; k++) { f32 nx2 = px0 + cos_turns(ang) * 15.0f, ny2 = py0 + sin_turns(ang) * 15.0f; g_line(px0, py0, nx2, ny2, 7.0f - (f32)k * 0.35f, 0.9f); g_paint_in(1.0f); g_line(px0, py0, nx2, ny2, 4.0f - (f32)k * 0.25f, 0.15f); g_paint_out(); px0 = nx2; py0 = ny2; ang += 0.006f + 0.3f * lean * 0.1f; }
                hx = px0; hy = py0;
            }
            tw_piece();
            for (i = 0; i < 8; i++) {   /* the fronds: each a string drooping from the crown */
                f32 a0 = -0.5f + ((f32)i + 0.5f) / 8.0f * 1.0f, am = ps_amp(i, 8), dx2 = cos_turns(a0 - 0.25f + 0.25f), len = 56.0f + 10.0f * twh(9700U + (uint32_t)i);
                f32 ex = hx + sin_turns(a0) * len + gust * 6.0f + ps_sw * 4.0f, ey = hy - cos_turns(a0) * len * 0.35f + 30.0f * absf(sin_turns(a0));
                (void)dx2;
                ps_str(hx, hy, ex, ey, am * 5.0f, ps_phase(i, 8), tw, 0.95f);
                for (k = 1; k < 7; k++) { f32 u = (f32)k / 7.0f, x = lerpf(hx, ex, u), y = lerpf(hy, ey, u); g_line(x, y, x + 3.0f + gust, y + 7.0f * (1.0f - u * 0.5f), 0.8f, 0.6f); }   /* its leaflets */
            }
            tw_piece();
            if (ev && p == 7 && evv > 0.7f && ps_coco < 0.0f) { ps_coco = 0.0f; ps_cx = hx - 6.0f + 12.0f * evp; }
            tw_piece();
            for (i = 0; i < 3; i++) g_disc(hx - 5.0f + (f32)i * 5.0f, hy + 5.0f, 3.2f, ps_coco >= 0.0f && i == 1 ? 0.0f : 0.9f);
            tw_piece();
            if (ps_coco >= 0.0f) {   /* it drops, bounces once on the sand, rolls off */
                f32 u = ps_coco, y = u < 0.5f ? hy + 5.0f + (G - hy - 8.0f) * 4.0f * u * u : G - 3.0f - 20.0f * 4.0f * (u - 0.5f) * (1.0f - (u - 0.5f) * 2.0f) * 0.5f;
                g_disc(ps_cx + 70.0f * maxf(0.0f, u - 0.5f), minf(y, G - 3.0f), 3.2f, 1.0f);
                ps_coco += dt * 0.9f;
                if (ps_coco > 1.0f) ps_coco = -1.0f;
            }
            tw_piece();
            tw_wide(G, G, 1.0f, 0.5f);
            break; }
        }
        g_origin(0.0f, 0.0f);
    }
    g_veil(1.0f);
    tw_parts(dt, t);
    (void)sw;
}

/* =========================================================================================================
 * 高雄 KAOHSIUNG (on TURBO, the eighties synth). The harbour at dusk: the honeycomb towers of the music
 * centre, the 85 tower, the light rail along the quay.
 *   K1 CHORUS  more lines of light on the water   K2 TAPE   the picture slips and tears like worn tape
 *   K3 GLARE   the low sun grows                  K4 DRIVE  the tram goes faster
 * ========================================================================================================= */
static f32 kh_bob, kh_bobv, kh_puff, kh_cell[12], kh_tram, kh_idle, kh_ferry, kh_slip, kh_slipt, kh_tgt = -1.0f, kh_stop[12], kh_spd;
static uint32_t kh_ser[NVOICE];

static SMALL void kh_hex(f32 cx, f32 cy, f32 r, f32 lit)
{
    f32 p[12];
    int k;
    for (k = 0; k < 6; k++) { p[k * 2] = cx + cos_turns((f32)k / 6.0f) * r; p[k * 2 + 1] = cy + sin_turns((f32)k / 6.0f) * r; }
    tw_pfill(p, 6, 0.06f + 0.86f * lit);
    g_poly(p, 6, 1, 1.2f, 0.9f);
    if (lit > 0.05f) g_glow(cx, cy, minf(r * 2.4f, r + 16.0f), 0.45f * lit);   /* (a rim of light round the cell, not a sky of it: big cells were the slowest thing here) */
}

/* KAOHSIUNG's eight sounds play with the harbour's pieces: the twelve honeycomb cells of the music centre, the 85
 * tower, the light rail, the Cijin ferry. The cells come off the towers into a wall, a ring, a karaoke bar, a
 * river of lights; the tower or the ferry steps up close; the tram runs its whole circle line. */
enum { KH_SUNY, KH_SUNA, KH_CELLS, KH_CHASE, KH_TRAM, KH_FERRY, KH_REFL, KH_ROWS, KH_TOWER, KH_WAVE, KH_SX, KH_SPREAD, KH_SWEEP, KH_LANT,
       KH_Q, KH_WALL, KH_RING, KH_ROW, KH_RIV, KH_T85, KH_LOOP, KH_FZ, KH_MKT, KH_NS };
static int16_t KHS[8][KH_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*              suny  suna  cells chase tram  ferry refl  rows  tower wave  sx     spread sweep lant  q       wall  ring  row   riv   t85   loop  fz */
    /* PORT: the harbour, the sun going down behind the music centre */
    /* PORT      */ { 0, 100, 0, 0, 100, 0, 100, 0, 0, 100, 15000, 0, 0, 0, 15800, 0, 0, 0, 0, 100, 0, 100, 0},
    /* PIER: right up against the music centre: its honeycomb fills the sky */
    /* PIER      */ {4000, 40, 20, 0, 60, 0, 120, 0, 0, 50, 12000, 0, 60, 0, 19600, 100, 0, 0, 0, 0, 0, 100, 0},
    /* LIGHTRAIL: the circle line: the tram runs right round the whole picture */
    /* LIGHTRAIL */ {-1400, 0, 0, 0, 160, 0, 100, 0, 0, 100, 12000, 40, 0, 0, 13200, 0, 0, 0, 0, 0, 100, 100, 0},
    /* FERRY: down at the water: the Cijin ferry is the hero, its cabin windows are the twelve notes */
    /* FERRY     */ {-4000, 100, 0, 0, 50, 100, 100, 300, 0, 160, 7000, 0, 0, 0, 9600, 0, 0, 0, 0, 50, 0, 300, 0},
    /* NEON: the light show: the cells lift off and turn in one great ring */
    /* NEON      */ {6200, 0, 20, 0, 100, 0, 130, 0, 60, 100, 15000, 0, 100, 0, 19600, 0, 100, 0, 0, 60, 0, 100, 0},
    /* KARAOKE: the cells in one row like a lyric bar, a ball hopping along them */
    /* KARAOKE   */ {6200, 0, 12, 0, 70, 0, 120, 0, 40, 80, 15000, 0, 0, 0, 15800, 0, 0, 100, 0, 60, 0, 100, 0},
    /* NIGHTMKT: Liuhe night market under the 85 tower: the honeycomb cells hang over the stalls as their signs */
    /* NIGHTMKT  */ {6200, 0, 35, 0, 60, 0, 60, 0, 60, 60, 15000, 0, 0, 0, 19600, 0, 0, 0, 0, 100, 0, 100, 100},
    /* LOVERIVER: the cells come down onto the Love River and float off as lanterns */
    /* LOVERIVER */ {6200, 0, 20, 0, 60, 0, 220, 200, 60, 60, 15000, 0, 0, 0, 10600, 0, 0, 0, 100, 70, 0, 100, 0},
};
static f32 kh_st[KH_NS], kh_show[12], kh_rot, kh_ball, kh_r[12];
SMALL void tw_kaohsiung_draw(const Vis *vis)
{
    static const int8_t CNT[5] = {2, 3, 2, 3, 2};
    f32 dt = vis->dt, t = vis->t, chorus = vis->k[0], tape = vis->k[1], glare = vis->k[2], drive = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), Q, sx = 150.0f, sy, sr = 15.0f + 17.0f * glare, cxs[12], cys[12], suna;
    int i, j, n = 0, rows;

    tw_style(kh_st, KHS[vis->algo & 7], KH_NS, vis);
    Q = kh_st[KH_Q];
    sx = kh_st[KH_SX];
    sy = Q - 8.0f - 30.0f * glare + kh_st[KH_SUNY]; suna = kh_st[KH_SUNA];
    rows = 3 + (int)(chorus * 7.99f + kh_st[KH_ROWS]);
    if (kh_st[KH_FERRY] > 0.5f && kh_ferry < 0.0f) kh_ferry = 0.0f;   /* FERRY: there is always one crossing */

    if (vis->fresh) {
        for (i = 0; i < 12; i++) kh_cell[i] = 0.0f;
        for (i = 0; i < NVOICE; i++) kh_ser[i] = vis->v[i].serial;
        kh_idle = 0.8f; kh_ferry = -1.0f; kh_slip = 0.0f; kh_slipt = 0.0f;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != kh_ser[i]) {
            kh_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) { int pc = tw_pc(&vis->v[i]); kh_cell[pc] = 1.0f; kh_bobv += 26.0f + 30.0f * (1.0f - (f32)pc / 12.0f);   /* FERRY: every note rocks her, low ones most */
                if (kh_st[KH_MKT] > 0.5f) tw_emit(14.0f + (f32)(pc >> 1) * 41.0f + 18.0f, 160.0f, 6.0f * rng_s(vis->rng), -26.0f, 5);   /* NIGHTMKT: that stall's pot steams */
                if (pc < 5) kh_puff = 1.0f;   /* FERRY: a low note, a puff from her funnel */ kh_idle = 3.0f; kh_stop[pc] = 1.0f; kh_tgt = (f32)pc / 12.0f; }   /* LIGHTRAIL: twelve stops round the circle line, the tram runs to the one played */
        }
    kh_idle -= dt;
    if (kh_idle <= 0.0f) { kh_idle = 5.0f + 4.0f * rng_f(vis->rng); if (kh_ferry < 0.0f) kh_ferry = 0.0f; else kh_cell[(int)(rng_f(vis->rng) * 11.99f)] = 0.5f; }
    {
        f32 sp = (0.05f + 0.5f * drive + 0.1f * lev) * kh_st[KH_TRAM], lp = kh_st[KH_LOOP];
        if (lp > 0.5f && kh_tgt >= 0.0f) {   /* it runs to the stop, brakes in, waits for the next note */
            f32 d = fractf(kh_tgt - kh_tram);
            sp = lerpf(sp, minf(d / maxf(dt, 0.001f), 0.12f + 1.6f * d), lp);
            if (d < 0.002f) kh_tgt = -1.0f;
        } else if (lp > 0.5f) sp *= 0.25f;   /* (no one waiting: it creeps) */
        tw_ease(&kh_spd, sp, 6.0f, dt);
        kh_tram = fractf(kh_tram + dt * kh_spd);
        for (i = 0; i < 12; i++) kh_stop[i] = maxf(0.0f, kh_stop[i] - dt * 0.6f);
    }
    kh_slipt -= dt;
    if (kh_slipt <= 0.0f) { kh_slipt = 0.08f + 0.7f * rng_f(vis->rng) * (1.2f - tape); kh_slip = tape > 0.03f ? rng_s(vis->rng) * tape * 8.0f * (rng_f(vis->rng) < 0.4f ? 1.0f : 0.15f) : 0.0f; }
    g_origin(kh_slip, 0.0f);

    /* the sun low over the strait */
    if (suna > 0.02f) {
        g_glow(sx, sy, sr * 3.0f, (0.2f + 0.3f * glare + 0.15f * lev) * suna);
        g_paint_in(suna); g_disc(sx, sy, sr, 0.45f + 0.4f * glare); g_paint_out();
        g_ring(sx, sy, sr, 1.2f, 0.9f * suna);
    }
    if (suna < 0.98f) tw_stars(22, 9900U, Q - 30.0f, t, 0.5f * (1.0f - suna) * (1.0f - kh_st[KH_LOOP]));   /* after dark */
    tw_prect(-(f32)G_BASE_X - 10.0f, Q, 260.0f + 2.0f * (f32)G_BASE_X, 90.0f, 0.0f);
    /* the 85 tower; NIGHTMKT: huge, in the middle */
    if (kh_st[KH_T85] > 0.05f) {
        f32 ts = kh_st[KH_T85], x = lerpf(204.0f, 128.0f, sat((ts - 1.0f) * 1.6f));
#define TX(v) (x + ((v) - x) * ts)
#define TY(v) (Q - (158.0f - (v)) * ts)
        g_mode(G_PAINT); g_rect(TX(x - 13.0f), TY(118.0f), 9.0f * ts, 40.0f * ts, 0.05f); g_rect(TX(x + 4.0f), TY(118.0f), 9.0f * ts, 40.0f * ts, 0.05f); g_rect(TX(x - 13.0f), TY(98.0f), 26.0f * ts, 20.0f * ts, 0.05f); g_rect(TX(x - 5.0f), TY(60.0f), 10.0f * ts, 38.0f * ts, 0.05f); g_mode(G_MAX);
        tw_vl(TX(x - 13.0f), Q, TY(98.0f), 1.2f, 0.85f); tw_vl(TX(x + 13.0f), Q, TY(98.0f), 1.2f, 0.85f);
        tw_vl(TX(x - 4.0f), Q, TY(118.0f), 1.0f, 0.7f); tw_vl(TX(x + 4.0f), Q, TY(118.0f), 1.0f, 0.7f); tw_hl(TX(x - 4.0f), TX(x + 4.0f), TY(118.0f), 1.0f, 0.7f);
        tw_hl(TX(x - 13.0f), TX(x - 5.0f), TY(98.0f), 1.2f, 0.85f); tw_hl(TX(x + 13.0f), TX(x + 5.0f), TY(98.0f), 1.2f, 0.85f);
        tw_vl(TX(x - 5.0f), TY(98.0f), TY(60.0f), 1.2f, 0.85f); tw_vl(TX(x + 5.0f), TY(98.0f), TY(60.0f), 1.2f, 0.85f);
        g_line(TX(x - 5.0f), TY(60.0f), TX(x), TY(52.0f), 1.2f, 0.85f); g_line(TX(x + 5.0f), TY(60.0f), TX(x), TY(52.0f), 1.2f, 0.85f); tw_vl(TX(x), TY(52.0f), TY(38.0f), 1.0f, 0.8f);
        g_disc(TX(x), TY(38.0f), 1.2f * ts, 0.5f + 0.5f * sin_turns(t * 0.6f));
        for (i = 0; i < 9; i++) tw_hl(TX(x - 3.0f), TX(x + 3.0f), TY(64.0f + (f32)i * 4.0f), 0.8f * maxf(1.0f, ts * 0.8f), minf(1.0f, 0.2f + 0.2f * sin_turns(t * 0.1f + (f32)i * 0.3f) + kh_st[KH_TOWER] * (0.45f + 0.15f * sin_turns(t * 0.7f + (f32)i * 0.9f))));
#undef TX
#undef TY
    }
    /* the music centre: five towers of honeycomb, twelve cells, twelve notes; and its wave of a roof */
    for (j = 0; j < 5; j++) {
        int k;
        for (k = 0; k < CNT[j]; k++, n++) {
            cxs[n] = 26.0f - 8.0f * kh_st[KH_SPREAD] + (f32)j * (18.5f + 7.0f * kh_st[KH_SPREAD]); cys[n] = Q - 11.0f - (f32)k * 20.0f - ((j & 1) ? 0.0f : 6.0f);
            kh_r[n] = 10.5f;
            kh_cell[n] = maxf(0.0f, kh_cell[n] - dt * 1.3f);
        }
    }
    kh_rot += dt * (0.035f + 0.06f * lev);
    kh_ball += dt * (1.6f + 1.5f * lev);
    {   /* where the cells go: a wall, a ring, a row, the river */
        f32 ww = kh_st[KH_WALL], wr = kh_st[KH_RING], wo = kh_st[KH_ROW], wv = kh_st[KH_RIV], wl = kh_st[KH_LOOP], wm = kh_st[KH_MKT], sum = ww + wr + wo + wv + wl + wm, k0 = minf(1.0f, sum), kn = sum > 0.001f ? 1.0f / sum : 0.0f;
        for (i = 0; i < 12; i++) {
            f32 px = 0.0f, py = 0.0f, pr = 0.0f;
            if (ww > 0.0f) { int c = i % 4, r = i / 4; px += ww * (61.0f + (f32)c * 39.5f); py += ww * (44.0f + (f32)r * 45.6f + ((c & 1) ? 22.8f : 0.0f)); pr += ww * 25.5f; }
            if (wr > 0.0f) { f32 a = (f32)i / 12.0f + kh_rot; px += wr * (120.0f + 82.0f * cos_turns(a)); py += wr * (92.0f + 64.0f * sin_turns(a)); pr += wr * (11.0f + 2.0f * sin_turns(a)); }
            if (wo > 0.0f) { px += wo * (11.0f + (f32)i * 19.8f); py += wo * 84.0f; pr += wo * 9.6f; }
            if (wl > 0.0f) { int c = i & 3, r = i >> 2; px += wl * (114.75f + ((f32)c - 1.5f) * 21.0f + ((r & 1) ? 10.5f : 0.0f)); py += wl * (150.0f + (f32)(r - 1) * 18.0f); pr += wl * 10.0f; }   /* LIGHTRAIL: the honeycomb in the middle of the circle line */
            if (wm > 0.0f) { px += wm * (23.0f + (f32)(i >> 1) * 41.0f + ((i & 1) ? 18.0f : 0.0f)); py += wm * (110.0f - ((i & 1) ? 6.0f : 0.0f)); pr += wm * 9.0f; }   /* NIGHTMKT: two signs over every stall */
            if (wv > 0.0f) { f32 h = twh(9970U + (uint32_t)i), u = fractf(h + t * (0.012f + 0.008f * h)); px += wv * (-20.0f + 280.0f * u); py += wv * (Q + 22.0f + 96.0f * twh(9980U + (uint32_t)i) * (0.5f + 0.5f * u) + 2.0f * sin_turns(t * 0.3f + h * 6.0f)); pr += wv * (5.0f + 5.0f * u); }
            if (k0 > 0.0f) { cxs[i] = lerpf(cxs[i], px * kn, k0); cys[i] = lerpf(cys[i], py * kn, k0); kh_r[i] = lerpf(kh_r[i], pr * kn, k0); }
        }
        if (wo > 0.02f) {                    /* KARAOKE: the ball hops along the bar, lighting each cell it lands on */
            f32 pos = fractf(kh_ball / 12.0f) * 12.0f; int c = (int)pos; f32 u = pos - (f32)c;
            f32 x0 = cxs[c], x1 = cxs[(c + 1) % 12], bx = c == 11 ? x0 : lerpf(x0, x1, u), by = 84.0f - 14.0f - 24.0f * sin_turns(u * 0.5f) * (c == 11 ? 0.0f : 1.0f);
            g_disc(bx, by, 4.0f, wo); g_glow(bx, by, 14.0f, 0.4f * wo);
            kh_cell[c] = maxf(kh_cell[c], wo * (1.0f - u));
            for (j = 0; j < 12; j++) tw_hl(cxs[j] - 6.0f, cxs[j] + 6.0f, 84.0f + 18.0f, 2.0f, wo * (0.25f + 0.5f * kh_show[j]));   /* the words, as bars */
        }
    }
    if (kh_st[KH_MKT] > 0.02f) {               /* NIGHTMKT: six stalls under their signs, a crowd strolling past */
        f32 m = kh_st[KH_MKT];
        g_dim(m);
        for (j = 0; j < 6; j++) {
            f32 x0 = 14.0f + (f32)j * 41.0f, lit = maxf(kh_show[j * 2], kh_show[j * 2 + 1]);
            tw_vl(x0 + 1.0f, 132.0f, Q, 1.0f, 0.5f); tw_vl(x0 + 35.0f, 132.0f, Q, 1.0f, 0.5f);
            tw_prect(x0 - 2.0f, 128.0f, 40.0f, 5.0f, 0.22f + 0.3f * lit); tw_hl(x0 - 2.0f, x0 + 38.0f, 133.0f, 1.2f, 0.7f + 0.3f * lit);
            g_glow(x0 + 18.0f, 140.0f, 14.0f + 8.0f * lit, 0.2f + 0.5f * lit);   /* the bare bulb under the awning */
            tw_prect(x0 + 2.0f, Q - 24.0f, 32.0f, 24.0f, 0.07f);
        }
        for (i = 0; i < 9; i++) {                /* the crowd, dark against the stalls, a step on every beat */
            f32 h = twh(9930U + (uint32_t)i), x = fractf(h + t * (0.01f + 0.012f * h) * ((i & 1) ? 1.0f : -1.0f)) * 280.0f - 20.0f, y = Q + 4.0f - 2.0f * absf(sin_turns(t * 0.9f + h * 5.0f)) * (0.4f + lev);
            g_paint_in(1.0f); g_ellipse(x, y - 11.0f, 8.0f, 13.0f, 0.0f, 0.0f); g_disc(x, y - 29.0f, 5.0f, 0.0f); g_paint_out();
            g_arc(x, y - 11.0f, 8.0f, 0.5f, 1.0f, 1.0f, 0.5f); g_ring(x, y - 29.0f, 5.0f, 1.0f, 0.5f);
        }
        g_dim(1.0f);
    }
    for (i = 0; i < 12; i++) {                   /* what each cell shows: its note, the city's own lights, a lyric running along */
        f32 run = fractf(t * 0.3f) * 13.0f - 0.5f, ch = sat(1.0f - absf((f32)i - run) * 0.8f);
        kh_show[i] = maxf(kh_cell[i] * (1.0f - 0.55f * kh_st[KH_LOOP]), kh_st[KH_CELLS] * (0.6f + 0.4f * sin_turns(t * (0.2f + 0.05f * (f32)(i % 5)) + (f32)i * 0.71f)) + 0.0f * 0.8f * ch + kh_st[KH_SWEEP] * 0.9f * sat(1.0f - absf(cxs[i] + (cys[i] - 120.0f) * 0.5f - (fractf(t * 0.22f) * 220.0f - 20.0f)) * (1.0f / 16.0f)));
        kh_hex(cxs[i], cys[i], kh_r[i], sat(kh_show[i]));
    }
    g_dim(1.0f - kh_st[KH_LOOP]);   /* LIGHTRAIL: only the cells and the circle line, no shore */
    if (kh_st[KH_MKT] < 0.5f) for (i = 0; i < 3; i++) g_arc(126.0f + (f32)i * 15.0f, Q, 9.0f - (f32)i, 0.5f, 1.0f, 1.3f, 0.8f);
    /* the quay and the light rail */
    tw_hl(-(f32)G_BASE_X - 10.0f, 250.0f + (f32)G_BASE_X, Q, 1.3f, 0.8f);
    tw_hl(-(f32)G_BASE_X - 10.0f, 250.0f + (f32)G_BASE_X, Q + 7.0f, 1.0f, 0.4f);
    g_dim(1.0f);
    if (kh_st[KH_LOOP] < 0.98f && kh_st[KH_MKT] < 0.98f) { g_dim((1.0f - kh_st[KH_LOOP]) * (1.0f - kh_st[KH_MKT]));
    {
        f32 x = -70.0f + 380.0f * kh_tram, y = Q + 6.0f;
        for (j = 0; j < 2; j++) {
            f32 cx = x + (f32)j * 31.0f;
            tw_prect(cx, y - 10.0f, 29.0f, 9.0f, 0.3f);
            tw_hl(cx + 2.0f, cx + 27.0f, y - 10.0f, 1.2f, 1.0f); tw_hl(cx, cx + 29.0f, y - 1.0f, 1.2f, 1.0f);
            tw_vl(cx, y - 8.0f, y - 1.0f, 1.2f, 1.0f); tw_vl(cx + 29.0f, y - 8.0f, y - 1.0f, 1.2f, 1.0f);
            for (i = 0; i < 4; i++) { tw_prect(cx + 3.0f + (f32)i * 6.4f, y - 8.5f, 4.6f, 3.6f, 0.9f); }
        }
        tw_l1(x + 44.0f, y - 10.0f, x + 40.0f, y - 15.0f, 0.8f); tw_hl(x + 40.0f, x + 46.0f, y - 15.0f, 1.0f, 0.8f);
        g_glow(x + 62.0f, y - 4.0f, 9.0f, 0.6f);
    }
    g_dim(1.0f); }
    if (kh_st[KH_LOOP] > 0.02f) {          /* LIGHTRAIL: the circle line, the tram going right round it */
        f32 lp = kh_st[KH_LOOP], rx = 104.0f, ry = 62.0f, cx = 120.0f, cy = 150.0f;
        f32 mv = sat(kh_spd * 3.0f);
        g_ellipse(cx, cy, rx, ry, 1.2f, (0.5f + 0.4f * mv) * lp); g_ellipse(cx, cy, rx - 6.0f, ry - 5.0f, 1.0f, (0.35f + 0.4f * mv) * lp);
        for (j = 0; j < 12; j++) {             /* the twelve stops, a platform and a lamp; the one played lights and waits */
            f32 a = (f32)j / 12.0f, px = cx + cos_turns(a) * (rx + 9.0f), py = cy + sin_turns(a) * (ry + 8.0f), sl = kh_stop[j];
            g_line(cx + cos_turns(a - 0.012f) * (rx + 5.0f), cy + sin_turns(a - 0.012f) * (ry + 4.5f), cx + cos_turns(a + 0.012f) * (rx + 5.0f), cy + sin_turns(a + 0.012f) * (ry + 4.5f), 2.0f, (0.4f + 0.6f * sl) * lp);
            if (sl > 0.02f) g_glow(px, py, 10.0f + 10.0f * sl, 0.5f * sl * lp);
            g_disc(px, py, 1.4f + 1.6f * sl, (0.35f + 0.65f * sl) * lp);
        }
        for (j = 0; j < 40; j++) { f32 a = (f32)j / 40.0f; g_line(cx + cos_turns(a) * (rx - 7.0f), cy + sin_turns(a) * (ry - 6.0f), cx + cos_turns(a) * (rx + 1.0f), cy + sin_turns(a) * (ry + 1.0f), 0.8f, 0.25f * lp); }
        for (j = 0; j < 5; j++) {             /* five cars, nose to tail */
            f32 a = kh_tram - (f32)j * 0.034f, a2 = a - 0.03f, x0 = cx + cos_turns(a) * (rx - 3.0f), y0 = cy + sin_turns(a) * (ry - 2.5f), x1 = cx + cos_turns(a2) * (rx - 3.0f), y1 = cy + sin_turns(a2) * (ry - 2.5f);
            f32 dx = x1 - x0, dy = y1 - y0, l = sqrtfx(dx * dx + dy * dy) + 0.001f, nx = -dy / l, ny = dx / l;
            f32 q[8] = {x0 + nx * 5.0f, y0 + ny * 5.0f, x1 + nx * 5.0f, y1 + ny * 5.0f, x1 - nx * 5.0f, y1 - ny * 5.0f, x0 - nx * 5.0f, y0 - ny * 5.0f};
            g_paint_in(lp); g_fill(q, 4, 0.3f); g_paint_out(); g_poly(q, 4, 1, 1.1f, lp);
            for (i = 1; i < 4; i++) g_disc(lerpf(x0, x1, (f32)i / 4.0f), lerpf(y0, y1, (f32)i / 4.0f), 1.3f, (0.5f + 0.5f * mv) * lp);
            if (j == 0) { g_glow(x0, y0, 12.0f + 10.0f * mv, (0.4f + 0.5f * mv) * lp); if (mv > 0.5f && fractf(t * 7.0f) < dt * 7.0f) tw_emit(x0, y0 - 6.0f, -nx * 30.0f, -ny * 30.0f - 20.0f, 3); }   /* sparks off the wire at speed */
        }
    }
    g_dim(1.0f - kh_st[KH_LOOP]);
    /* the water: CHORUS lines of it; every lit cell and the sun stand in it too */
    for (i = 0; i < rows; i++) {
        f32 u = ((f32)i + 0.5f) / (f32)rows, y = Q + 14.0f + 64.0f * u, xy[34];
        for (j = 0; j < 17; j++) { xy[j * 2] = (f32)j * 15.5f - 4.0f; xy[j * 2 + 1] = y + (0.8f + 2.0f * u) * kh_st[KH_WAVE] * sin_turns((f32)j * 0.23f + t * (0.12f + 0.1f * u) + u * 3.0f); }
        g_poly(xy, 17, 0, 1.0f, 0.14f + 0.2f * u);
    }
    for (i = 0; i < 12; i++)
        if (kh_show[i] > 0.03f)
            for (j = 0; j < 6 + (int)(kh_st[KH_REFL] * 3.0f) - 3; j++) {
                f32 y = Q + 13.0f + (f32)j * 9.0f * (0.7f + 0.3f * kh_st[KH_REFL]), w = 4.0f + (f32)j * 1.2f;
                if (y > 236.0f) break;
                tw_hl(cxs[i] - w, cxs[i] + w, y, 1.4f, minf(1.0f, kh_show[i] * 0.7f * (0.5f + 0.5f * sin_turns(t * 0.9f + (f32)j * 0.3f + (f32)i))));
            }
    for (j = 0; j < 7; j++) {
        f32 y = Q + 13.0f + (f32)j * 8.0f, w = sr * (0.5f + 0.12f * (f32)j);
        tw_hl(sx - w, sx + w, y, 1.3f, (0.25f + 0.4f * glare) * suna * (0.5f + 0.5f * sin_turns(t * 0.5f + (f32)j * 0.37f)));
    }
    if (0.0f > 0.02f)   /* LOVERIVER: little lights drifting down the river, each with its own reflection */
        for (i = 0; i < 18; i++) {
            f32 h = twh(9950U + (uint32_t)i), u = fractf(t * (0.012f + 0.01f * h) + h * 3.0f), x = -(f32)G_BASE_X - 10.0f + (260.0f + 2.0f * (f32)G_BASE_X) * u, y = Q + 14.0f + 60.0f * twh(9960U + (uint32_t)i) + 1.5f * sin_turns(t * 0.3f + h * 6.0f);
            f32 a = 0.0f * (0.6f + 0.4f * sin_turns(t * (0.5f + h) + h * 9.0f));
            g_glow(x, y - 2.0f, 10.0f, 0.45f * a); g_paint_in(a); g_rect(x - 3.0f, y - 6.0f, 6.0f, 6.0f, 0.5f); g_paint_out(); g_poly((f32[]){x - 3.5f, y, x - 3.5f, y - 6.0f, x, y - 9.0f, x + 3.5f, y - 6.0f, x + 3.5f, y}, 5, 0, 1.0f, a); tw_vl(x, y + 3.0f, y + 10.0f, 1.2f, 0.4f * a);
        }
    g_dim(1.0f);
    spring_z(&kh_bob, &kh_bobv, 0.0f, 3.0f, 0.3f, dt);
    if (kh_st[KH_FZ] > 1.5f) {                 /* FERRY: the Cijin ferry, the hero: windows = notes, she rocks with them */
        f32 fx = 116.0f - 26.0f * sin_turns(t * 0.035f), fy = kh_st[KH_Q] + 92.0f + 1.5f * sin_turns(t * 0.3f) + 0.08f * kh_bob;
        for (j = 0; j < 5; j++) tw_l1(fx + 56.0f, fy + 2.0f, fx + 110.0f + (f32)j * 8.0f, fy + 4.0f + (f32)j * 7.0f, (0.15f + 0.35f * lev) * (1.0f - 0.15f * (f32)j));   /* the wake */
        for (i = 0; i < 12; i++) if (kh_show[i] > 0.05f) for (j = 0; j < 4; j++) tw_hl(fx - 43.0f + (f32)i * 7.2f, fx - 39.0f + (f32)i * 7.2f, fy + 10.0f + (f32)j * 7.0f, 1.2f, kh_show[i] * (0.45f - 0.1f * (f32)j));
        {   /* one boat, not boxes: the hull with its sheer rising to the bow, the long passenger cabin running almost
             * stem to stern on posts over the open scooter deck, the wheelhouse growing out of its roof */
            f32 hu[10] = {fx - 66.0f, fy - 15.0f, fx + 69.0f, fy - 20.0f, fx + 53.0f, fy + 3.0f, fx - 56.0f, fy + 4.0f, fx - 67.0f, fy - 5.0f};
            f32 cb[16] = {fx - 58.0f, fy - 31.0f, fx - 60.0f, fy - 42.0f, fx - 54.0f, fy - 47.0f, fx - 4.0f, fy - 47.0f, fx + 1.0f, fy - 59.0f, fx + 23.0f, fy - 59.0f, fx + 30.0f, fy - 46.0f, fx + 55.0f, fy - 31.0f};
            tw_pfill(hu, 5, 0.5f); g_poly(hu, 5, 1, 1.3f, 1.0f);
            g_mode(G_PAINT); g_line(fx - 66.0f, fy - 8.0f, fx + 63.0f, fy - 11.0f, 2.2f, 0.15f); g_mode(G_MAX);   /* the rubbing strake, following the sheer */
            for (j = 0; j < 7; j++) tw_vl(fx - 54.0f + (f32)j * 17.0f, fy - 31.0f, fy - 15.0f - 0.6f * (f32)j * 0.5f, 1.0f, 0.6f);   /* the posts */
            for (j = 0; j < 5; j++) { f32 sx2 = fx - 48.0f + (f32)j * 21.0f, hop = 1.5f * kh_show[j * 2]; g_ring(sx2, fy - 19.0f - hop, 2.2f, 1.0f, 0.7f); g_ring(sx2 + 9.0f, fy - 19.0f - hop, 2.2f, 1.0f, 0.7f); tw_l1(sx2, fy - 21.0f - hop, sx2 + 9.0f, fy - 22.0f - hop, 0.7f); tw_l1(sx2 + 7.0f, fy - 22.0f - hop, sx2 + 6.0f, fy - 27.0f - hop, 0.7f); }
            tw_pfill(cb, 8, 0.3f); g_poly(cb, 8, 1, 1.2f, 0.95f);
            for (i = 0; i < 12; i++) {         /* twelve cabin windows, low notes at the stern */
                f32 wx = fx - 52.0f + (f32)i * 8.4f, l = kh_show[i];
                tw_prect(wx, fy - 43.0f, 5.0f, 8.0f, 0.1f + 0.85f * l);
                if (l > 0.3f) g_glow(wx + 2.5f, fy - 39.0f, 9.0f, 0.4f * l);
            }
            tw_prect(fx + 4.0f, fy - 56.0f, 19.0f, 4.0f, 0.1f);   /* the wheelhouse's windows */
            tw_vl(fx + 12.0f, fy - 59.0f, fy - 75.0f, 1.0f, 0.8f);
            { f32 fw = sin_turns(t * 1.3f) * 2.0f; g_line(fx + 12.0f, fy - 75.0f, fx + 23.0f, fy - 72.0f + fw, 1.0f, 0.8f); g_line(fx + 23.0f, fy - 72.0f + fw, fx + 12.0f, fy - 69.0f, 1.0f, 0.8f); }
        }
        if (kh_puff > 0.5f) { kh_puff = 0.0f; tw_emit(fx - 50.0f, fy - 49.0f, 10.0f, -22.0f, 5); }   /* (exhaust off the stern roof) */
    } else if (kh_ferry >= 0.0f && kh_st[KH_LOOP] < 0.5f && kh_st[KH_MKT] < 0.5f) {   /* the Cijin ferry, small, crossing */
        f32 fz = kh_st[KH_FZ], x = lerpf(240.0f + 40.0f * fz - (240.0f + 80.0f * fz) * kh_ferry, 120.0f - 64.0f * sin_turns(t * 0.035f), sat(fz - 1.5f)), y = lerpf(210.0f, Q + 92.0f + 3.0f * sin_turns(t * 0.3f), sat(fz - 1.5f)), p[8];
        kh_ferry += dt * 0.06f / fz;
        if (kh_ferry > 1.0f) kh_ferry = -1.0f;
        p[0] = x - (20.0f) * fz; p[1] = y - (6.0f) * fz; p[2] = x + (18.0f) * fz; p[3] = y - (6.0f) * fz; p[4] = x + (14.0f) * fz; p[5] = y; p[6] = x - (15.0f) * fz; p[7] = y;
        g_mode(G_PAINT); g_fill(p, 4, 0.3f); g_rect(x - (10.0f) * fz, y - (13.0f) * fz, 22.0f, 7.0f, 0.2f); g_mode(G_MAX);
        g_poly(p, 4, 1, 1.1f, 0.9f); tw_hl(x - (10.0f) * fz, x + (12.0f) * fz, y - (13.0f) * fz, 1.1f, 0.9f); tw_vl(x - (10.0f) * fz, y - (13.0f) * fz, y - (6.0f) * fz, 1.0f, 0.9f); tw_vl(x + (12.0f) * fz, y - (13.0f) * fz, y - (6.0f) * fz, 1.0f, 0.9f);
        for (j = 0; j < 4; j++) g_disc(x - (6.0f) * fz + (f32)j * 5.0f, y - (9.5f) * fz, 1.0f, 1.0f);
        for (j = 1; j < 4; j++) tw_l1(x + (16.0f) * fz + (f32)j * 7.0f, y + ((f32)j * 1.5f) * fz, x + (22.0f) * fz + (f32)j * 12.0f, y + ((f32)j * 2.5f) * fz, 0.5f / (f32)j);
    }
    /* (the black tear running down a worn tape: gone, TRUE 12/22 took it for a fault; TAPE still slips the picture) */
    g_origin(0.0f, 0.0f);
    tw_parts(dt, t);
}

/* =========================================================================================================
 * 垃圾車 TRUCK (on PIP, the chip voice). The yellow garbage truck playing its tune down the street,
 * the neighbours running after it with their bags.
 *   K1 SHAPE   the hopper at the back opens wider    K2 WOBBLE  the truck sways like jelly
 *   K3 ZAP     how hard it hops on a note            K4 CRUNCH  it is drawn in fewer, fatter steps
 * ========================================================================================================= */
#define GTN 12
#define GTR 4
typedef struct { f32 x, y, vx, vy, age; int8_t live; } GtN;
typedef struct { f32 x, toss; int8_t live; } GtR;
static GtN gtn[GTN];
static GtR gtr[GTR];
static f32 gt_hop, gt_hopv, gt_scroll, gt_idle, gt_dog, gt_wh, gt_wob, gt_q, gt_y;
static uint32_t gt_ser[NVOICE];
static int gt_ni, gt_ri;

static f32 gt_ts = 1.0f, gt_tx, gt_ty;
#define GX(v) (gt_tx + ((v) - 120.0f) * gt_ts)
#define GY(v) (gt_ty + ((v) - 196.0f) * gt_ts)
static void gt_l(f32 x0, f32 y0, f32 x1, f32 y1, f32 w, f32 a)
{
    f32 q = gt_q;
    x0 += gt_wob * (206.0f - y0) * (1.0f / 60.0f); x1 += gt_wob * (206.0f - y1) * (1.0f / 60.0f);
    y0 += gt_y; y1 += gt_y;
    x0 = GX(x0); x1 = GX(x1); y0 = GY(y0); y1 = GY(y1); w *= maxf(0.7f, gt_ts);
    if (q > 1.0f) { x0 = (f32)ifloor(x0 / q + 0.5f) * q; x1 = (f32)ifloor(x1 / q + 0.5f) * q; y0 = (f32)ifloor(y0 / q + 0.5f) * q; y1 = (f32)ifloor(y1 / q + 0.5f) * q; }
    g_line(x0, y0, x1, y1, w + (q - 1.0f) * 0.35f, a);
}

/* ================================================================================================================== */

/* TRUCK's eight sounds play with the lane's own cast: the yellow truck, its tune, the neighbours and their bags,
 * the black dog, the beacon. One of them steps up big; or there is a queue, a convoy, a staff of notes. */
enum { GT_SPEED, GT_BEACON, GT_SIGNS, GT_RUN, GT_DOG, GT_PIX, GT_WOB, GT_TX, GT_RAIN, GT_NIGHT, GT_TS, GT_TOX, GT_TOY, GT_NTR, GT_QUEUE, GT_DOGS, GT_STAFF, GT_BEAMS, GT_HOPS, GT_NS };
static int16_t GTS[8][GT_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*              speed beacon signs run   dog   pix   wob   tx     rain  night ts    tox     toy     ntr   queue dogs  staff beams hops */
    /* TRUCK: seven in the evening, here it comes down the lane */
    /* TRUCK     */ {100, 0, 0, 0, 0, 0, 0, 0, 0, 30, 100, 12000, 19600, 0, 0, 100, 0, 0, 0},
    /* BEEPER: dark, and its beacon throws great turning beams right across the lane */
    /* BEEPER    */ {50, 100, 0, 0, 0, 0, 0, 0, 40, 80, 100, 12000, 19600, 0, 0, 100, 0, 100, 0},
    /* BAPU: the lane's black dog, huge in front, trotting; the truck small behind */
    /* BAPU      */ {50, 20, 0, 0, 100, 0, 0, 0, 0, 40, 55, 16800, 19600, 0, 0, 300, 0, 0, 0},
    /* RINGTONE: the tune itself, written out on a staff across the sky as it plays */
    /* RINGTONE  */ {80, 0, 60, 0, 0, 0, 0, 0, 0, 60, 100, 12000, 19600, 0, 0, 100, 100, 0, 0},
    /* DOORBELL: it stops, and the whole lane stands in a queue with its bags, throwing them in one by one */
    /* DOORBELL  */ {0, 30, 20, 0, 0, 0, 0, 0, 0, 60, 80, 17800, 19600, 0, 100, 100, 0, 0, 0},
    /* GAMEBOY: an 8-bit game: rubbish bags come along the road and the truck jumps them */
    /* GAMEBOY   */ {120, 0, 0, 0, 0, 400, 30, 0, 0, 50, 70, 7600, 19600, 0, 0, 100, 0, 0, 100},
    /* SCOOTER: late for it: the truck roars past right in your face */
    /* SCOOTER   */ {300, 30, 0, 0, 0, 0, 100, 0, 0, 30, 190, 10400, 23600, 0, 0, 100, 0, 0, 0},
    /* CROSSWALK: three of them in a row, a parade of trucks */
    /* CROSSWALK */ {60, 60, 40, 0, 0, 0, 0, 0, 0, 70, 52, 21000, 19600, 200, 0, 100, 0, 0, 0},
};
static f32 gt_st[GT_NS], gt_runt, gt_qt, gt_bag[3], gt_stf;
#define GSN 16
static struct { f32 x, hit; int8_t step, sharp, live; } gsn[GSN];   /* RINGTONE: the notes as they are played, on the staff */
static int gsn_i;
/* the truck itself, drawn about its own pivot (120, 196) placed at (x, y) and scaled by s */
SMALL static void gt_truck(f32 x, f32 y, f32 s, f32 shape, f32 lev, f32 t)
{
    int i, j;
    gt_tx = x; gt_ty = y; gt_ts = s;
    {
        f32 hop = 14.0f * shape;
        {   /* the body filled to its outline, the slanted corner at the hopper end too (a plain box left a gap there) */
            static const uint8_t BD[10] = {60, 150, 140, 150, 140, 196, 52, 196, 52, 168};
            f32 q[10]; int k;
            for (k = 0; k < 5; k++) { f32 yy = (f32)BD[k * 2 + 1]; q[k * 2] = GX((f32)BD[k * 2] + gt_wob * (206.0f - yy) * (1.0f / 60.0f)); q[k * 2 + 1] = GY(yy + gt_y); }
            g_mode(G_PAINT); g_fill(q, 5, 0.1f); g_mode(G_MAX);
        }
        g_mode(G_PAINT); g_rect(GX(143.0f + gt_wob * 0.5f), GY(160.0f + gt_y), 43.0f * gt_ts, 36.0f * gt_ts, 0.1f); g_mode(G_MAX);
        gt_l(60.0f, 150.0f, 140.0f, 150.0f, 1.8f, 1.0f); gt_l(140.0f, 150.0f, 140.0f, 196.0f, 1.6f, 1.0f); gt_l(140.0f, 196.0f, 52.0f, 196.0f, 1.8f, 1.0f);
        gt_l(60.0f, 150.0f, 52.0f, 168.0f, 1.8f, 1.0f); gt_l(52.0f, 168.0f, 52.0f, 196.0f, 1.8f, 1.0f);
        gt_l(52.0f, 168.0f, 40.0f - hop * 0.5f, 164.0f - hop, 2.2f, 1.0f);                                 /* the blade of the hopper: SHAPE */
        gt_l(52.0f, 190.0f, 42.0f, 192.0f, 2.0f, 0.9f);
        gt_l(80.0f, 154.0f, 80.0f, 192.0f, 1.0f, 0.45f); gt_l(100.0f, 154.0f, 100.0f, 192.0f, 1.0f, 0.45f); gt_l(120.0f, 154.0f, 120.0f, 192.0f, 1.0f, 0.45f);
        for (i = 0; i < 6; i++) gt_l(62.0f + (f32)i * 13.0f, 196.0f, 70.0f + (f32)i * 13.0f, 186.0f, 1.6f, 0.6f);
        gt_l(60.0f, 186.0f, 140.0f, 186.0f, 1.0f, 0.6f);
        gt_l(143.0f, 196.0f, 143.0f, 158.0f, 1.6f, 1.0f); gt_l(143.0f, 158.0f, 150.0f, 142.0f, 1.6f, 1.0f); gt_l(150.0f, 142.0f, 175.0f, 142.0f, 1.8f, 1.0f);
        gt_l(175.0f, 142.0f, 186.0f, 166.0f, 1.6f, 1.0f); gt_l(186.0f, 166.0f, 188.0f, 196.0f, 1.6f, 1.0f); gt_l(188.0f, 196.0f, 143.0f, 196.0f, 1.8f, 1.0f);
        gt_l(153.0f, 147.0f, 173.0f, 147.0f, 1.0f, 0.8f); gt_l(173.0f, 147.0f, 181.0f, 165.0f, 1.0f, 0.8f); gt_l(181.0f, 165.0f, 153.0f, 165.0f, 1.0f, 0.8f); gt_l(153.0f, 165.0f, 153.0f, 147.0f, 1.0f, 0.8f);
        gt_l(186.0f, 160.0f, 192.0f, 156.0f, 1.2f, 0.9f); gt_l(192.0f, 152.0f, 192.0f, 161.0f, 2.2f, 0.9f);
        gt_l(182.0f, 190.0f, 192.0f, 190.0f, 2.4f, 0.9f);
        g_glow(GX(196.0f + gt_wob * 0.2f), GY(184.0f + gt_y), 16.0f * gt_ts, 0.5f); g_disc(GX(186.0f + gt_wob * 0.3f), GY(184.0f + gt_y), 2.4f * gt_ts, 1.0f);
        g_glow(GX(162.0f + gt_wob), GY(138.0f + gt_y), (12.0f + 16.0f * gt_st[GT_BEACON]) * gt_ts, minf(1.0f, (0.6f + 0.3f * gt_st[GT_BEACON]) * (0.5f + 0.5f * sin_turns(t * (1.3f + 4.0f * gt_st[GT_BEACON]))))); gt_l(159.0f, 142.0f, 159.0f, 137.0f, 1.2f, 1.0f); gt_l(165.0f, 142.0f, 165.0f, 137.0f, 1.2f, 1.0f); gt_l(159.0f, 137.0f, 165.0f, 137.0f, 1.2f, 1.0f);
        {   /* the loudspeaker on the roof that plays the truck's tune: a filled horn on a post, the music rings out of its mouth */
            f32 hq[8] = {GX(119.0f), GY(141.0f + gt_y), GX(121.0f), GY(145.0f + gt_y), GX(109.0f + gt_wob * 0.8f), GY(149.0f + 2.0f * lev + gt_y), GX(107.0f + gt_wob * 0.8f), GY(133.0f - 3.0f * lev + gt_y)};
            gt_l(120.0f, 150.0f, 120.0f, 144.0f, 1.4f, 1.0f); tw_shape(hq, 4, 1, 0.5f, 1.2f, 1.0f);
            for (i = 1; i <= 2; i++) g_arc(hq[6], (hq[5] + hq[7]) * 0.5f, (5.0f + 5.0f * (f32)i + 4.0f * lev) * gt_ts, 0.38f, 0.62f, 1.0f, 0.3f + 0.6f * lev);
        }
        for (i = 0; i < 3; i++) {
            f32 wx = (i == 0 ? 78.0f : i == 1 ? 102.0f : 166.0f), wy = 198.0f + minf(0.0f, gt_hop) * 0.3f;
            wx = GX(wx); wy = GY(wy);
            tw_pdisc(wx, wy, 11.0f * gt_ts, 0.12f);
            g_ring(wx, wy, 11.0f * gt_ts, 2.2f * maxf(0.7f, gt_ts), 1.0f); g_ring(wx, wy, 4.0f * gt_ts, 1.2f, 0.8f);
            for (j = 0; j < 4; j++) { f32 a = gt_wh + (f32)j * 0.25f; tw_l1(wx + cos_turns(a) * 4.0f * gt_ts, wy + sin_turns(a) * 4.0f * gt_ts, wx + cos_turns(a) * 9.5f * gt_ts, wy + sin_turns(a) * 9.5f * gt_ts, 0.6f); }
        }
    }
    gt_tx = 120.0f; gt_ty = 196.0f; gt_ts = 1.0f;
}

SMALL void tw_truck_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, shape = vis->k[0], wobble = vis->k[1], zap = vis->k[2], crunch = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), G = 206.0f, sc;
    int i, j;

    if (vis->fresh) {
        for (i = 0; i < GTN; i++) gtn[i].live = 0;
        for (i = 0; i < GTR; i++) gtr[i].live = 0;
        for (i = 0; i < NVOICE; i++) gt_ser[i] = vis->v[i].serial;
        gt_hop = gt_hopv = 0.0f; gt_idle = 0.8f; gt_dog = -1.0f;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != gt_ser[i]) {
            gt_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                GtN *n = &gtn[gt_ni];
                gt_ni = (gt_ni + 1) % GTN;
                n->x = gt_st[GT_TOX]; n->y = gt_st[GT_TOY] - 72.0f * gt_st[GT_TS]; n->vx = -(36.0f + 30.0f * rng_f(vis->rng)); n->vy = -(10.0f + 60.0f * tw_pf(vis->v[i].pitch)); n->age = 0.0f; n->live = 1;
                gt_hopv -= (30.0f + 120.0f * zap) * (0.5f + 0.5f * tw_vel(&vis->v[i]));
                if (!gtr[gt_ri].live) { gtr[gt_ri].live = 1; gtr[gt_ri].x = -12.0f; gtr[gt_ri].toss = -1.0f; }
                gt_ri = (gt_ri + 1) % GTR;
                gt_idle = 3.0f;
                {   /* written where it sounds: the line or space of that pitch (treble staff, E4 = bottom line; folded by octaves to fit) */
                    static const int8_t DEG[12] = {0, 0, 1, 1, 2, 3, 3, 4, 4, 5, 5, 6}, SH[12] = {0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0};
                    int nt = vis->v[i].note, st = (nt / 12 - 5) * 7 + DEG[nt % 12] - 2;
                    while (st > 11) st -= 7;
                    while (st < -3) st += 7;
                    gsn[gsn_i].x = 200.0f; gsn[gsn_i].hit = 1.0f; gsn[gsn_i].step = (int8_t)st; gsn[gsn_i].sharp = SH[nt % 12]; gsn[gsn_i].live = 1;
                    gsn_i = (gsn_i + 1) % GSN;
                }
            }
        }
    tw_style(gt_st, GTS[vis->algo & 7], GT_NS, vis);
    if (gt_st[GT_DOG] > 0.5f && gt_dog < 0.0f) gt_dog = 0.0f;           /* BAPU: the dog of the lane keeps up with it */
    gt_runt += dt * 0.0f * 0.55f;
    if (gt_runt >= 1.0f) {                       /* DOORBELL, CROSSWALK: the neighbours keep coming out with their bags */
        gt_runt -= 1.0f;
        if (!gtr[gt_ri].live) { gtr[gt_ri].live = 1; gtr[gt_ri].x = -12.0f; gtr[gt_ri].toss = -1.0f; }
        gt_ri = (gt_ri + 1) % GTR;
    }
    gt_idle -= dt;
    if (gt_idle <= 0.0f) { gt_idle = 6.0f + 4.0f * rng_f(vis->rng); if (gt_dog < 0.0f) gt_dog = 0.0f; }   /* quiet: the black dog of the lane comes along behind */
    spring_z(&gt_hop, &gt_hopv, 0.0f, 15.0f, 0.3f, dt);
    sc = (26.0f + 40.0f * lev) * gt_st[GT_SPEED];
    gt_scroll += dt * sc;
    gt_wh += dt * (0.5f + 1.0f * lev) * gt_st[GT_SPEED];
    gt_wob = (wobble + gt_st[GT_WOB]) * 6.0f * sin_turns(t * 0.9f * (1.0f + 2.5f * gt_st[GT_WOB]));
    gt_q = 1.0f + (f32)(int)(crunch * 6.99f + gt_st[GT_PIX]);
    gt_y = minf(0.0f, gt_hop);

    if (gt_st[GT_NIGHT] > 0.02f)   /* the windows of the floor above, lit one by one as it gets late */
        for (i = -1; i < 6; i++) {
            f32 x = (f32)i * 52.0f + 52.0f - fractf(gt_scroll * 0.5f / 52.0f) * 52.0f;
            int id = (int)ifloor(gt_scroll * 0.5f / 52.0f) + i;
            if (twh(11100U + (uint32_t)(id & 255)) < gt_st[GT_NIGHT]) { { f32 d0 = g_dim_now(); g_dim(d0 * gt_st[GT_NIGHT]); tw_prect(x + 26.0f, 66.0f, 18.0f, 22.0f, 0.3f); g_dim(d0); } tw_vl(x + 35.0f, 66.0f, 88.0f, 1.0f, 0.3f); }
        }
    /* the street going by: arcade pillars, shop signs, the floor above */
    tw_wide(98.0f, 98.0f, 1.0f, 0.25f);
    tw_wide(112.0f, 112.0f, 1.0f, 0.2f);
    for (i = -1; i < 6; i++) {
        f32 x = (f32)i * 52.0f + 52.0f - fractf(gt_scroll * 0.5f / 52.0f) * 52.0f;
        int id = (int)ifloor(gt_scroll * 0.5f / 52.0f) + i, kind = (int)(twh(11000U + (uint32_t)(id & 255)) * 2.99f);
        tw_vl(x, 112.0f, G, 2.0f, 0.3f);
        if (gt_st[GT_SIGNS] > 0.02f) {   /* the shop signs only in RINGTONE, where they light up */
            f32 d0 = g_dim_now(); g_dim(d0 * gt_st[GT_SIGNS]);
            g_rect(x + 5.0f, 60.0f + 8.0f * (f32)kind, 1.0f, 38.0f - 8.0f * (f32)kind, 0.2f);
            tw_hl(x + 5.0f, x + 17.0f, 62.0f + 8.0f * (f32)kind, 1.0f, 0.35f); tw_vl(x + 17.0f, 62.0f + 8.0f * (f32)kind, 96.0f, 1.0f, 0.35f); tw_hl(x + 5.0f, x + 17.0f, 96.0f, 1.0f, 0.35f);
            for (j = 0; j < 3 - kind / 2; j++) { f32 yy = 68.0f + 8.0f * (f32)kind + (f32)j * 9.0f; tw_hl(x + 8.0f, x + 14.0f, yy, 1.4f, 0.4f); tw_vl(x + 11.0f, yy - 2.5f, yy + 3.0f, 1.2f, 0.4f); }
            g_dim(d0);
        }
        tw_hl(x + 24.0f, x + 46.0f, 120.0f, 1.0f, 0.2f);
        if (gt_st[GT_SIGNS] > 0.02f) g_glow(x + 11.0f, 79.0f + 4.0f * (f32)kind, 13.0f, 0.45f * gt_st[GT_SIGNS] * sat(sin_turns(t * 1.1f - (f32)(id & 7) * 0.17f) * 3.0f));   /* RINGTONE: the signs light up one after another */ tw_vl(x + 24.0f, 120.0f, G, 1.0f, 0.12f); tw_vl(x + 46.0f, 120.0f, G, 1.0f, 0.12f);
    }
    tw_wide(G + 6.0f, G + 6.0f, 1.2f, 0.5f);
    for (i = 0; i < 6; i++) { f32 x = (f32)i * 48.0f + 48.0f - fractf(gt_scroll / 48.0f) * 48.0f; tw_hl(x, x + 20.0f, G + 20.0f, 1.6f, 0.3f); }

    /* the truck first, so the neighbours and the dog run in front of it; facing the way it is going; CROSSWALK: a whole convoy of them */
    {
        int k, nt = 1 + (int)(gt_st[GT_NTR] + 0.5f);
        for (k = nt - 1; k >= 0; k--) {
            f32 on = k ? sat(gt_st[GT_NTR] - (f32)(k - 1)) : 1.0f, ts = gt_st[GT_TS] * (k ? on : 1.0f);
            if (on < 0.05f) continue;
            gt_truck(gt_st[GT_TOX] + 0.0f - (f32)k * 152.0f * gt_st[GT_TS] + 3.0f * sin_turns(t * 0.4f + (f32)k), gt_st[GT_TOY], ts, shape, lev, t + (f32)k * 0.3f);
        }
    }
    /* the neighbours, running */
    for (i = 0; i < GTR; i++) {
        GtR *r = &gtr[i];
        f32 x, y = G + 4.0f, run;
        if (!r->live) continue;
        if (r->toss < 0.0f) { r->x += dt * 62.0f; if (r->x >= 30.0f) r->toss = 0.0f; }
        else { r->toss += dt * 1.3f; r->x -= dt * sc * 0.6f * sat(r->toss - 0.5f); if (r->x < -14.0f) r->live = 0; }
        x = r->x; run = r->toss < 0.0f ? sin_turns(t * 2.6f + (f32)i * 0.3f) : 0.0f;
        g_ring(x, y - 31.0f, 4.0f, 1.3f, 0.95f);
        g_line(x, y - 27.0f, x - 1.0f, y - 13.0f, 1.8f, 0.95f);
        g_line(x - 1.0f, y - 13.0f, x - 1.0f + run * 7.0f, y, 1.6f, 0.95f); g_line(x - 1.0f, y - 13.0f, x - 1.0f - run * 7.0f, y, 1.6f, 0.95f);
        if (r->toss < 0.0f) { g_line(x, y - 24.0f, x + 8.0f, y - 20.0f, 1.4f, 0.95f); g_disc(x + 10.0f, y - 15.0f, 4.2f, 0.9f); tw_l1(x + 10.0f, y - 19.0f, x + 11.5f, y - 22.0f, 0.9f); }
        else {
            f32 u = sat(r->toss * 1.6f);
            g_line(x, y - 24.0f, x + 7.0f, y - 30.0f + 6.0f * u, 1.4f, 0.95f);                         /* the arm that threw it; then a wave */
            if (u < 1.0f) g_disc(lerpf(x + 10.0f, gt_st[GT_TOX] - 71.0f * gt_st[GT_TS], u), lerpf(y - 15.0f, gt_st[GT_TOY] - 30.0f * gt_st[GT_TS], u) - 34.0f * u * (1.0f - u), 4.2f, 0.9f);
            else g_line(x, y - 24.0f, x - 6.0f, y - 31.0f + 2.0f * sin_turns(t * 2.0f), 1.4f, 0.95f);
        }
    }
    if (gt_dog >= 0.0f || gt_st[GT_DOGS] > 1.5f) {   /* the black dog; BAPU: right in front, big as the truck */
        f32 ds = gt_st[GT_DOGS], big = sat(ds - 1.5f), x = lerpf(-20.0f + 46.0f * sat(gt_dog * 3.0f) - 60.0f * sat(gt_dog * 3.0f - 2.0f), 92.0f + 10.0f * sin_turns(t * 0.07f), big), y = lerpf(G + 5.0f, 234.0f, big);
        f32 st = (gt_dog < 0.34f || big > 0.5f) ? sin_turns(t * (3.0f - 1.6f * big)) * 3.0f : 0.0f, bob = big * 1.5f * absf(sin_turns(t * 1.4f));
        if (gt_dog >= 0.0f) { gt_dog += dt * 0.12f; if (gt_dog > 1.0f) gt_dog = -1.0f; }
        y -= bob * ds;
        tw_hl(x - 6.0f * ds, x + 6.0f * ds, y - 9.0f * ds, 4.6f * ds, 0.95f);
        g_line(x - 5.0f * ds, y - 8.0f * ds, x - 5.0f * ds + st * ds, y, 1.4f * ds, 0.95f); g_line(x + 5.0f * ds, y - 8.0f * ds, x + 5.0f * ds - st * ds, y, 1.4f * ds, 0.95f);
        g_disc(x + 9.5f * ds, y - 13.0f * ds, 3.2f * ds, 0.95f); g_line(x + 11.0f * ds, y - 12.0f * ds, x + 15.0f * ds, y - 11.0f * ds, 2.0f * ds, 0.95f);
        g_line(x + 8.0f * ds, y - 15.5f * ds, x + 6.5f * ds, y - 19.0f * ds, 1.4f * ds, 0.95f);
        g_line(x - 7.0f * ds, y - 10.0f * ds, x - 11.0f * ds, y - (15.0f - 2.5f * sin_turns(t * 2.8f)) * ds, 1.3f * ds, 0.95f);
        if (big > 0.3f) {                    /* close up: an eye, a tongue out with the trot */
            tw_pdisc(x + 10.5f * ds, y - 14.0f * ds, 0.7f * ds, 0.0f); g_disc(x + 10.7f * ds, y - 14.2f * ds, 0.25f * ds, big);
            g_line(x + 13.0f * ds, y - 10.5f * ds, x + 13.5f * ds, y - (8.0f - 0.5f * sin_turns(t * 2.8f)) * ds, 1.2f * ds, 0.7f * big);
        }
    }
    if (gt_st[GT_QUEUE] > 0.02f) {      /* DOORBELL: the queue, bags in hand, the one at the front throwing */
        f32 qa = gt_st[GT_QUEUE];
        gt_qt += dt * (0.5f + 0.5f * lev);
        if (gt_qt > 1.0f) gt_qt -= 1.0f;
        for (i = 0; i < 7; i++) {
            f32 u = gt_qt, x = 108.0f - (f32)i * 15.0f + 15.0f * smooth01(sat(u * 2.0f - 1.0f)) * (i ? 1.0f : 0.0f), y = G + 4.0f, sz = 1.0f - 0.04f * (f32)i, a = qa * 0.95f;
            if (i == 0) {                    /* the front one throws, then a new front steps up */
                f32 th = sat(u * 2.0f);
                g_ring(x, y - 31.0f * sz, 4.0f * sz, 1.3f, a); g_line(x, y - 27.0f * sz, x - 1.0f, y - 13.0f * sz, 1.8f, a);
                g_line(x - 1.0f, y - 13.0f * sz, x - 4.0f, y, 1.6f, a); g_line(x - 1.0f, y - 13.0f * sz, x + 3.0f, y, 1.6f, a);
                g_line(x, y - 24.0f * sz, x + 7.0f, y - 30.0f + 6.0f * th, 1.4f, a);
                if (th < 1.0f) g_disc(lerpf(x + 10.0f, gt_st[GT_TOX] - 72.0f * gt_st[GT_TS], th), lerpf(y - 15.0f, 166.0f, th) - 30.0f * th * (1.0f - th), 4.2f, 0.9f * qa);
                continue;
            }
            g_ring(x, y - 31.0f * sz, 4.0f * sz, 1.3f, a); g_line(x, y - 27.0f * sz, x - 1.0f, y - 13.0f * sz, 1.8f, a);
            g_line(x - 1.0f, y - 13.0f * sz, x - 3.0f, y, 1.6f, a); g_line(x - 1.0f, y - 13.0f * sz, x + 2.0f, y, 1.6f, a);
            g_line(x, y - 24.0f * sz, x + 6.0f, y - 19.0f * sz, 1.4f, a); g_disc(x + 7.0f, y - 14.0f * sz, 4.0f * sz, 0.9f * qa); tw_l1(x + 7.0f, y - 18.0f * sz, x + 8.0f, y - 21.0f * sz, 0.9f * qa);
            tw_hl(x + 1.5f, x + 1.5f + 2.5f * sin_turns(t * 0.3f + (f32)i * 0.4f), y - 33.0f * sz, 0.8f, 0.0f);
        }
    }
    if (gt_st[GT_HOPS] > 0.02f) {        /* GAMEBOY: bags coming along the road; the truck jumps each one */
        f32 ha = gt_st[GT_HOPS];
        for (i = 0; i < 3; i++) {
            gt_bag[i] -= dt * sc * 1.6f;
            if (gt_bag[i] < -20.0f) gt_bag[i] = 260.0f + 90.0f * (f32)i + 60.0f * rng_f(vis->rng);
            if (gt_bag[i] > 128.0f && gt_bag[i] < 134.0f && gt_hop > -2.0f) gt_hopv -= 150.0f * ha;
            { f32 x = gt_q > 1.0f ? (f32)ifloor(gt_bag[i] / gt_q) * gt_q : gt_bag[i];
              g_rect(x - 7.0f, G - 8.0f, 14.0f, 13.0f, 0.85f * ha); g_rect(x - 2.0f, G - 13.0f, 4.0f, 5.0f, 0.85f * ha); }
        }
        g_text(8.0f, 20.0f, "1UP", 9.0f, 1.4f, 0.7f * ha, 0);
        { char sc_[8]; int v = (int)(t * 10.0f) % 100000, k; for (k = 5; k >= 0; k--) { sc_[k] = (char)('0' + v % 10); v /= 10; } sc_[6] = 0; g_text(232.0f, 20.0f, sc_, 9.0f, 1.4f, 0.7f * ha, 2); }
    }
    for (i = 0; i < GSN; i++) if (gsn[i].live) {   /* the written notes move on along the staff, shown or not */
        gsn[i].x -= dt * (22.0f + 20.0f * lev);
        gsn[i].hit = maxf(0.0f, gsn[i].hit - dt * 2.5f);
        if (gsn[i].x < 22.0f) gsn[i].live = 0;
    }
    if (gt_st[GT_STAFF] > 0.02f) {       /* RINGTONE: the tune (the one every lane knows) written out on a staff */
        f32 sa = gt_st[GT_STAFF], y0 = 26.0f, dy = 7.0f;
        for (i = 0; i < 5; i++) tw_wide(y0 + (f32)i * dy, y0 + (f32)i * dy, 1.0f, 0.45f * sa);
        tw_vl(16.0f, y0 - 6.0f, y0 + 4.0f * dy + 6.0f, 1.0f, 0.4f * sa);
        tw_vl(204.0f, y0 - 8.0f, y0 + 4.0f * dy + 8.0f, 1.0f, 0.25f * sa);   /* where a note is written as it is played */
        for (i = 0; i < GSN; i++) {
            f32 x, y, hit;
            if (!gsn[i].live) continue;
            x = gsn[i].x; hit = gsn[i].hit;
            y = y0 + 4.0f * dy - (f32)gsn[i].step * dy * 0.5f;
            g_paint_in(sa); g_ellipse(x, y, 4.2f, 3.0f, 0.0f, 0.3f + 0.7f * hit); g_paint_out(); g_ellipse(x, y, 4.2f, 3.0f, 1.0f, sa);
            if (gsn[i].step < 4) tw_vl(x + 3.8f, y, y - 20.0f, 1.0f, sa); else tw_vl(x - 3.8f, y, y + 20.0f, 1.0f, sa);   /* stems up low, down high */
            { int k; for (k = (gsn[i].step < 0 ? -2 : 10); gsn[i].step < 0 ? k >= gsn[i].step : k <= gsn[i].step; k += gsn[i].step < 0 ? -2 : 2) { f32 ly = y0 + 4.0f * dy - (f32)k * dy * 0.5f; tw_hl(x - 7.0f, x + 7.0f, ly, 1.0f, 0.6f * sa); } }   /* ledger lines */
            if (gsn[i].sharp) { tw_vl(x - 11.0f, y - 4.0f, y + 4.0f, 0.9f, 0.8f * sa); tw_vl(x - 8.5f, y - 4.5f, y + 3.5f, 0.9f, 0.8f * sa); g_line(x - 13.0f, y - 1.0f, x - 6.5f, y - 2.0f, 0.9f, 0.8f * sa); g_line(x - 13.0f, y + 2.0f, x - 6.5f, y + 1.0f, 0.9f, 0.8f * sa); }
            if (hit > 0.3f) g_glow(x, y, 12.0f, 0.4f * hit * sa);
        }
    }
    if (gt_st[GT_BEAMS] > 0.02f) {       /* BEEPER: the beacon, turning, throwing two beams across everything */
        f32 bx = gt_st[GT_TOX] + 42.0f * gt_st[GT_TS], by = gt_st[GT_TOY] - 58.0f * gt_st[GT_TS] + gt_y, ba = gt_st[GT_BEAMS], ang = t * (0.32f + 0.3f * lev);
        for (i = 0; i < 2; i++) {
            f32 a = ang + (f32)i * 0.5f, c = cos_turns(a), sn = sin_turns(a) * 0.45f, f = 0.4f + 0.6f * absf(cos_turns(a));
            g_beam(bx, by, bx + c * 300.0f, by + sn * 300.0f, 3.0f, 70.0f, 0.4f * ba * f, 0.0f, 0.0f);
        }
    }
    if (gt_st[GT_TS] > 1.4f)               /* SCOOTER: the wind of it going by */
        for (i = 0; i < 12; i++) {
            f32 h = twh(11400U + (uint32_t)i), y = 40.0f + 190.0f * h, x = fractf(twh(11410U + (uint32_t)i) - t * (1.2f + h)) * 320.0f - 40.0f;
            tw_hl(x, x + 30.0f + 40.0f * h, y, 1.2f, 0.4f * sat(gt_st[GT_TS] - 1.4f));
        }
    if (gt_st[GT_RAIN] > 0.02f) {   /* BEEPER: rain, and the beacon again in the wet road */
        f32 bk = 0.5f + 0.5f * sin_turns(t * 5.3f);
        for (i = 0; i < 60; i++) { f32 h = twh(11200U + (uint32_t)i), y = fractf(twh(11300U + (uint32_t)i) + t * (0.7f + 0.3f * h)) * 250.0f - 8.0f, x = h * 260.0f - y * 0.15f; g_line(x, y, x - 1.2f, y + 7.0f, 0.9f, 0.3f * gt_st[GT_RAIN]); }
        for (i = 0; i < 6; i++) tw_hl(gt_st[GT_TOX] + 42.0f + 0.0f - 10.0f + (f32)i, gt_st[GT_TOX] + 42.0f + 0.0f + 10.0f - (f32)i, G + 10.0f + (f32)i * 3.0f, 1.4f, 0.5f * gt_st[GT_RAIN] * bk * (1.0f - (f32)i / 7.0f));
        for (i = 0; i < 4; i++) tw_hl(gt_st[GT_TOX] + 66.0f + 0.0f - 8.0f, gt_st[GT_TOX] + 66.0f + 0.0f + 12.0f, G + 12.0f + (f32)i * 4.0f, 1.2f, 0.35f * gt_st[GT_RAIN] * (1.0f - (f32)i / 5.0f));
    }
    /* the tune, left behind in the air: square notes, squarer with CRUNCH */
    for (i = 0; i < GTN; i++) {
        GtN *n = &gtn[i];
        f32 a, s = 4.0f + 5.0f * crunch, q = gt_q, x, y;
        if (!n->live) continue;
        n->age += dt; n->x += (n->vx - sc * 0.4f) * dt; n->y += n->vy * dt; n->vy *= 1.0f - minf(1.0f, dt * 1.6f);
        if (n->age > 2.4f || n->x < -12.0f) { n->live = 0; continue; }
        a = sat((2.4f - n->age) * 1.2f);
        x = n->x; y = n->y + 3.0f * sin_turns(n->age * 0.9f + (f32)i * 0.3f);
        if (q > 1.0f) { x = (f32)ifloor(x / q) * q; y = (f32)ifloor(y / q) * q; }
        g_rect(x - s, y - s * 0.5f, s, s, a);
        tw_vl(x, y, y - 13.0f - s, 1.4f, a); g_line(x, y - 13.0f - s, x + 6.0f, y - 9.0f - s, 1.6f, a);
    }
}

/* =========================================================================================================
 * REAL TALK (on BONK, the drum kit). Taipei 101 is the kit: the podium is the kick, the eight tiers are
 * eight drums, the crash is the new-year fireworks off its sides; our own seal is the moon behind it.
 *   K1 TUNE   the tower bigger or smaller     K2 DECAY  how long a tier glows, how long the fireworks hang
 *   K3 PUNCH  how far a tier jumps, how heavy the line   K4 DIRT  grain, and the edges shake
 * ========================================================================================================= */
#define TPF 110
typedef struct { f32 x, y, vx, vy, life; } TpF;
static TpF tpf[TPF];
static f32 tp_t[8], tp_tv[8], tp_gl[12], tp_bob, tp_bobv, tp_idle, tp_look, tp_lookv, tp_blink, tp_zap, tp_cl, tp_S, tp_ring;
static uint32_t tp_ser[NVOICE];
static int tp_fi;

SMALL static void tp_fire(f32 x, f32 y, f32 dir, int n, uint32_t *rng)
{
    int k;
    for (k = 0; k < n; k++) {
        TpF *f = &tpf[tp_fi];
        tp_fi = (tp_fi + 1) % TPF;
        f->x = x; f->y = y; f->vx = dir * (30.0f + 70.0f * rng_f(rng)); f->vy = -70.0f * rng_f(rng) + 10.0f; f->life = 0.7f + 0.5f * rng_f(rng);
    }
}

/* REAL TALK's eight kits re-make the same skyline: where our seal hangs and how big, how the tiers stack, haze, city lights, wear */
enum { TP_SX, TP_SY, TP_SR, TP_SCALE, TP_STACK, TP_CLOUD, TP_CITY, TP_DIRT, TP_WOW, TP_STARS, TP_FW, TP_BLOOM, TP_CHU, TP_CHD, TP_HILL, TP_BANK, TP_BOUNCE, TP_SKY, TP_PADS, TP_RING, TP_BEND, TP_EQ, TP_NS };
static int16_t TPS[8][TP_NS] = {   /* plain data, not const: boot_pack LZMA-packs it */
    /*            sx      sy      sr    scale stack cloud city  dirt  wow   stars fw    bloom chu   chd   hill  bank  bounce sky */
    /* BOOMBAP */ {19200,  5600, 100, 100, 100, 0, 0, 0, 0, 100, 0, 0, 0, 0, 100, 0, 0, 0, 0,0,0,0},   /* a night in Xinyi */
    /* DUSTY   */ {20400,  3600, 60, 100, 100, 0, 30, 40, 0, 60, 0, 0, 0, 0, 100, 0, 0, 0, 100,0,0,0},   /* the eight tiers come off and lie down as a 4x2 pad grid */
    /* DIGGA   */ {10000,  9800, 230, 100, 100, 0, 20, 0, 0, 130, 0, 0, 0, 0, 100, 0, 0, 0, 0,0,0,0},   /* the seal rises right behind it */
    /* HAZE    */ {12000, 10000, 120, 100, 100, 0, 20, 5, 0, 60, 0, 20, 60, 0, 100, 0, 0, 0, 0,100,0,0},   /* the tiers go round our seal like the hours of a clock */
    /* VINYL   */ {20400,  4000, 70, 96, 100, 0, 50, 0, 0, 60, 100, 160, 100, 0, 100, 0, 0, 0, 0,0,0,0},   /* New Year's Eve: tier after tier fires */
    /* TAPE    */ {19000,  5800, 100, 100, 100, 0, 0, 15, 0, 80, 0, 0, 0, 100, 100, 0, 0, 0, 0,0,100,0},  /* the tower goes rubbery and dances, the lights run down */
    /* CRATE   */ {20600,  4200, 65, 84, 95, 0, 100, 0, 0, 100, 0, 25, 0, 0, 190, 0, 0, 0, 0,0,0,0}, /* from Elephant Mountain: the hill in front, the city below */
    /* BAP     */ {20400,  3800, 60, 100, 100, 0, 30, 0, 0, 100, 0, 0, 0, 0, 100, 0, 0, 0, 0,0,0,100},  /* the tiers stand in a row as an equaliser, jumping with the beat */
};
static f32 tp_st[TP_NS], tp_fwt, tp_blt, tp_bt, tp_topx;
static f32 tp_sd[8][4], tp_tip[2], tp_bl[14];   /* (tp_bl: each building along the bottom, lit by its drum) */   /* where each tier's two sides were last drawn (x, y left; x, y right), and the mast tip: fireworks go off where the tier IS */
static int tp_fwk;
SMALL static void tp_bloom(f32 x, f32 y, int n, uint32_t *rng)   /* a shell bursting in the sky: everything goes out round */
{
    int k;
    for (k = 0; k < n; k++) {
        TpF *f = &tpf[tp_fi];
        f32 a = (f32)k / (f32)n + 0.03f * rng_f(rng), v = 46.0f + 14.0f * rng_f(rng);
        tp_fi = (tp_fi + 1) % TPF;
        f->x = x; f->y = y; f->vx = cos_turns(a) * v; f->vy = sin_turns(a) * v - 8.0f; f->life = 0.9f + 0.3f * rng_f(rng);
    }
}
SMALL static void tp_side(int k, int n, uint32_t *rng)   /* tier k fires off both its sides, wherever it has gone */
{
    tp_fire(tp_sd[k][0], tp_sd[k][1], -1.0f, n, rng); tp_fire(tp_sd[k][2], tp_sd[k][3], 1.0f, n, rng);
}
SMALL void tw_realtalk_draw(const Vis *vis)
{
    static const int8_t TIER[12] = {-1, 0, 1, 2, 3, 4, 5, 6, 7, -1, -1, -1};     /* which tier a drum is: rim .. shaker */
    f32 dt = vis->dt, t = vis->t, tune = vis->k[0], decay = vis->k[1], punch = vis->k[2], dirt = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), cx = 100.0f, G = 224.0f, S, fall = 1.0f / (0.12f + 1.4f * decay), lw = 1.1f + 1.3f * punch, y, ex = 192.0f, ey = 56.0f;
    int i, k;

    if (vis->fresh) {
        for (i = 0; i < 8; i++) tp_t[i] = tp_tv[i] = 0.0f;
        for (i = 0; i < 12; i++) tp_gl[i] = 0.0f;
        for (i = 0; i < TPF; i++) tpf[i].life = 0.0f;
        for (i = 0; i < NVOICE; i++) tp_ser[i] = vis->v[i].serial;
        tp_bob = tp_bobv = 0.0f; tp_idle = 0.8f; tp_look = tp_lookv = 0.0f; tp_blink = 0.0f; tp_zap = 0.0f; tp_S = 0.8f + 0.35f * (1.0f - tune); tp_ring = 9.0f;
    }
    tw_style(tp_st, TPS[vis->algo & 7], TP_NS, vis);
    tw_ease(&tp_S, 0.78f + 0.36f * (1.0f - tune), 6.0f, dt);
    S = tp_S * tp_st[TP_SCALE];
    ex = tp_st[TP_SX]; ey = tp_st[TP_SY];
    dirt = sat(dirt + tp_st[TP_DIRT]);
    cx = 100.0f + 0.0f * 5.0f * sin_turns(t * 0.37f);   /* TAPE: the whole print wows */
    tp_fwt += dt * tp_st[TP_FW] * 7.0f;
    while (tp_fwt >= 1.0f) {                     /* New Year's Eve: the tiers fire one after another, bottom to top, then the top goes */
        int q = tp_fwk % 10;
        tp_fwt -= 1.0f; tp_fwk++;
        if (q < 8) tp_side(q, 3, vis->rng);
        else if (q == 8) tp_bloom(tp_tip[0], tp_tip[1] - 6.0f, 18, vis->rng);
    }
    tp_blt += dt * tp_st[TP_BLOOM] * 0.9f;
    if (tp_blt >= 1.0f) { tp_blt -= 1.0f; tp_bloom(24.0f + 192.0f * rng_f(vis->rng), 26.0f + 70.0f * rng_f(vis->rng), 14, vis->rng); }
    tp_bt += dt * 0.0f * 1.5f;
    if (tp_bt >= 1.0f) { tp_bt -= 1.0f; tp_tv[tp_fwk & 7] += 70.0f; tp_fwk++; }   /* BAP: one tier nods on every beat */
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != tp_ser[i]) {
            tp_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                int d = vis->v[i].note % 12;
                f32 hard = (f32)vis->v[i].vel * (1.0f / 127.0f);
                tp_gl[d] = 1.0f; tp_idle = 3.0f;
                tp_bl[(d * 13) / 11] = 1.0f;   /* the building standing at that drum lights up, window by window from the street */
                if (TIER[d] >= 0) { tp_tv[TIER[d]] += (40.0f + 130.0f * punch) * (0.4f + 0.6f * hard); tp_lookv += ((f32)TIER[d] - 3.5f) * -2.0f; }
                if (d == 0) { tp_bobv -= 60.0f * hard + 50.0f * punch; tp_ring = 0.0f; }
                if (d == 10) tp_zap = 1.0f;
                if (d == 11) {   /* the crash: a few tiers, picked fresh each time, fire; one shell bursts over the side the hand is on */
                    for (k = 0; k < 3; k++) tp_side((int)(rng_f(vis->rng) * 7.99f), 4, vis->rng);
                    tp_bloom(30.0f + 180.0f * rng_f(vis->rng), 22.0f + 50.0f * rng_f(vis->rng), 12, vis->rng);
                }
            }
        }
    tp_idle -= dt;
    if (tp_idle <= 0.0f) {                       /* quiet: the eye blinks, or somebody lets one firework off early */
        tp_idle = 1.8f + 2.6f * rng_f(vis->rng);
        if (rng_f(vis->rng) < 0.6f) tp_blink = 1.0f; else { int sd = rng_f(vis->rng) < 0.5f ? 0 : 2, tk = (int)(rng_f(vis->rng) * 7.99f); tp_fire(tp_sd[tk][sd], tp_sd[tk][sd + 1], sd ? 1.0f : -1.0f, 4, vis->rng); }
    }
    spring_z(&tp_bob, &tp_bobv, 0.0f, 14.0f, 0.3f, dt);
    spring_z(&tp_look, &tp_lookv, 0.0f, 5.0f, 0.5f, dt);
    for (i = 0; i < 8; i++) spring_z(&tp_t[i], &tp_tv[i], 0.0f, 18.0f, 0.25f, dt);
    for (i = 0; i < 12; i++) tp_gl[i] = maxf(0.0f, tp_gl[i] - dt * fall);
    tp_blink = maxf(0.0f, tp_blink - dt * 4.0f);
    tp_zap = maxf(0.0f, tp_zap - dt * (3.0f - 2.2f * decay));
    tp_cl += dt * (0.01f + 0.03f * lev);

    /* our seal, where the moon would be: the ring, the pyramid, the eye that watches the tier that was hit */
    {
        f32 q = tp_st[TP_SR], p[6], op = 1.0f - sin_turns(sat(tp_blink) * 0.5f), hub = tp_st[TP_RING] * sat(1.0f - absf(fractf(t * 0.55f) * 10.0f - 9.5f));   /* HAZE: once the light has gone round the clock, the seal lights */
        g_glow(ex, ey, 44.0f * q, 0.14f + 0.2f * lev + 0.7f * hub);
        f32 lx = clampf(-tp_look * 0.3f + 2.6f * sin_turns(t * 0.07f) * sin_turns(t * 0.023f + 0.2f), -3.2f, 3.2f), ly = clampf(tp_look, -1.6f, 1.6f) + 0.8f * sin_turns(t * 0.05f);   /* idle, it looks about */
        g_ring(ex, ey, 25.0f * q, 1.6f, 0.9f);
        tw_pdisc(ex, ey, 15.5f * q, 0.3f + 0.5f * hub);   /* the solid disc behind, as on the real seal */
        p[0] = ex; p[1] = ey - 21.0f * q; p[2] = ex + 20.0f * q; p[3] = ey + 13.0f * q; p[4] = ex - 20.0f * q; p[5] = ey + 13.0f * q;
        tw_pfill(p, 3, 0.0f);
        for (i = 1; i < 8; i++) if (i < 4 || i > 6) {   /* the pyramid engraved in rows, the eye left clear */
            f32 y = ey - 21.0f * q + (f32)i * 4.25f * q, hw = (f32)i * 2.5f * q - 1.5f;
            tw_hl(ex - hw, ex + hw, y, 0.8f, 0.45f);
        }
        g_poly(p, 3, 1, 1.4f, 0.95f);
        g_ellipse(ex, ey + 1.0f * q, 10.0f * q, (0.6f + 4.6f * op) * q, 1.2f, 1.0f);
        if (op > 0.3f) { f32 ix = ex + (lx - 1.0f) * q, iy = ey + (1.0f + ly) * q; g_ring(ix, iy, 3.4f * q, 0.9f, 0.8f); g_disc(ix, iy, 1.8f * q, 1.0f); }
    }
    tw_stars(14, 12001U, 120.0f, t, minf(1.0f, 0.4f * tp_st[TP_STARS]));
    /* the hills behind, the city along the bottom */
    {   /* the hills; CRATE stands on Elephant Mountain, so one of them is right in front */
        f32 hl = tp_st[TP_HILL];
        if (hl > 1.05f) {   /* only CRATE, which stands on Elephant Mountain, has the hills */
            f32 hq = sat((hl - 1.05f) * 2.0f);
            g_arc(30.0f - 20.0f * (hl - 1.0f), 250.0f + 30.0f * (hl - 1.0f), 90.0f * hl, 0.55f, 0.95f, 1.0f + 0.4f * (hl - 1.0f), (0.25f + 0.3f * (hl - 1.0f)) * hq);
            g_arc(200.0f, 262.0f, 84.0f, 0.55f, 0.95f, 1.0f, 0.25f * hq);
        }
        if (hl > 1.05f) { g_paint_in(sat((hl - 1.05f) * 2.0f)); g_disc(30.0f - 20.0f * (hl - 1.0f), 250.0f + 30.0f * (hl - 1.0f), 90.0f * hl - 1.5f, 0.03f * (hl - 1.0f)); g_paint_out(); }
    }
    for (i = -(G_BASE_X > 0 ? G_BASE_X / 17 + 1 : 0); i < 14 + (G_BASE_X > 0 ? G_BASE_X / 17 + 1 : 0); i++) {   /* (on the MPC's wider screen the city goes on out to both edges) */
        f32 x = 2.0f + (f32)i * 17.2f, h = 8.0f + 26.0f * twh(12100U + (uint32_t)i), w = 12.0f + 4.0f * twh(12200U + (uint32_t)i);
        if (x > cx - 30.0f && x < cx + 18.0f) continue;
#if G_BASE_X > 0
        if (i < 0 || i >= 14) { tw_prect(x, G - h, w, h, 0.04f); tw_vl(x, G, G - h, 1.0f, 0.4f); tw_hl(x, x + w, G - h, 1.0f, 0.4f); tw_vl(x + w, G - h, G, 1.0f, 0.4f); continue; }
#endif
        tw_prect(x, G - h, w, h, 0.04f);
        tw_vl(x, G, G - h, 1.0f, 0.4f); tw_hl(x, x + w, G - h, 1.0f, 0.4f); tw_vl(x + w, G - h, G, 1.0f, 0.4f);
        { f32 bl = tp_bl[i]; tp_bl[i] = maxf(0.0f, bl - dt * 1.4f);
        for (k = 0; k < (int)(h / 7.0f); k++) { f32 up = sat(bl * 4.0f - (f32)k * 0.5f) * bl;   /* lit from the street up */
            g_disc(x + 3.5f + (f32)((i + k) & 1) * 5.0f, G - 4.0f - (f32)k * 7.0f, 0.8f + 0.6f * up, minf(1.0f, 0.3f + 0.5f * twh((uint32_t)(t * (0.3f + 2.5f * tp_st[TP_CITY])) + (uint32_t)(i * 13 + k)) + 0.2f * tp_st[TP_CITY] + up)); } }
    }
    tw_wide(G, G, 1.2f, 0.6f);
    if (tp_ring < 1.0f) { g_ellipse(cx, G + 2.0f, 24.0f + 110.0f * tp_ring, 3.0f + 9.0f * tp_ring, 1.3f, 0.8f * (1.0f - tp_ring)); tp_ring += dt * 1.8f; }
    /* a cloud or two going past the top of it */
    for (i = 0; i < (int)(0.0f * 6.0f + 0.5f); i++) {   /* clouds only in HAZE: a whole bank of it */
        f32 x = -50.0f + fractf(tp_cl * (1.0f + 0.15f * (f32)(i & 3)) + (f32)i * 0.37f) * 340.0f, yy = G - (128.0f - (f32)(i % 4) * 30.0f) * S;
        g_arc(x, yy, 9.0f, 0.5f, 1.0f, 1.0f, 0.3f); g_arc(x + 13.0f, yy - 2.0f, 11.0f, 0.5f, 1.0f, 1.0f, 0.3f); g_arc(x + 27.0f, yy, 8.0f, 0.5f, 1.0f, 1.0f, 0.3f); tw_hl(x - 9.0f, x + 35.0f, yy, 1.0f, 0.3f);
    }
    /* the tower */
    y = G + minf(0.0f, tp_bob) * 0.0f + tp_bob * 0.35f;
    {
        f32 p[8], j1 = dirt * 1.6f;
        p[0] = cx - 22.0f * S; p[1] = y; p[2] = cx + 22.0f * S; p[3] = y; p[4] = cx + 15.0f * S; p[5] = y - 34.0f * S; p[6] = cx - 15.0f * S; p[7] = y - 34.0f * S;
        tw_pfill(p, 4, 0.06f + 0.7f * tp_gl[0]);
        g_poly(p, 4, 1, lw, 1.0f);
        g_ring(cx, y - 15.0f * S, 5.5f * S, 1.2f, 0.5f + 0.5f * tp_gl[9]);                                  /* the coin on the podium: the cowbell */
        g_rect(cx - 1.8f * S, y - 16.8f * S, 3.6f * S, 3.6f * S, 0.4f + 0.6f * tp_gl[9]);
        if (tp_gl[9] > 0.05f) g_glow(cx, y - 15.0f * S, 16.0f * S, 0.6f * tp_gl[9]);
        for (k = 0; k < 8; k++) {
            f32 yb = y - (34.0f + (f32)k * 14.0f * tp_st[TP_STACK]) * S + tp_bob * 0.08f * (f32)(k + 1), pop = maxf(-3.0f, tp_t[k]) * 0.6f, wb = (10.5f + pop * 0.5f) * S, wt = (15.0f + pop) * S, g = 0.0f, jx = j1 * rng_s(vis->rng);
            f32 wP = tp_st[TP_PADS], wR = tp_st[TP_RING], wB = tp_st[TP_BEND], wE = tp_st[TP_EQ], w0 = maxf(0.0f, 1.0f - wP - wR - wE), X, Y, RR, SC, c, sn, u[4], v[4], kq = (f32)k / 7.0f;
            for (i = 1; i < 9; i++) if (TIER[i] == k) g = tp_gl[i];
            g = maxf(g, tp_st[TP_CHU] * 0.6f * sat(1.0f - absf(fractf(t * 0.55f) * 10.0f - 1.0f - (f32)k)));   /* the lights run up */
            g = maxf(g, tp_st[TP_CHD] * 0.6f * sat(1.0f - absf(fractf(t * 0.4f) * 10.0f - 1.0f - (f32)(7 - k))));   /* or down */
            {   /* the eight tiers are the pieces: a tower, a pad grid, a clock round the seal, a rubber tower, an equaliser */
                f32 ra = (f32)k / 8.0f, eq = maxf(g, 0.3f + 0.25f * sin_turns(t * 0.7f + (f32)k * 0.37f) + 0.3f * lev);
                X = cx * w0 + (48.0f + (f32)(k & 3) * 48.0f) * wP + (ex + sin_turns(ra) * (62.0f - 6.5f * S)) * wR + (22.0f + (f32)k * 28.0f) * wE;
                Y = yb * w0 + (128.0f - (f32)(k >> 2) * 46.0f - pop * 0.3f) * wP + (ey - cos_turns(ra) * (62.0f - 6.5f * S)) * wR + (G - 14.0f - 110.0f * eq) * wE;
                RR = ra * wR;
                SC = w0 + 1.25f * wP + 0.95f * wR + 0.8f * wE;
                X += wB * kq * kq * 72.0f * sin_turns(t * 0.21f + kq * 0.2f);           /* TAPE: rubber */
                RR += wB * kq * 0.06f * cos_turns(t * 0.21f + kq * 0.2f);
                if (wE > 0.02f) for (i = 0; i < 14; i++) { f32 yy = G - 4.0f - (f32)i * 8.0f; if (yy > Y + 4.0f) g_disc(X, yy, 1.4f, 0.5f * wE * (0.4f + 0.6f * eq)); }   /* BAP: the column under each bar */
                if (wP > 0.02f) g_rect(X - 21.0f, Y - 30.0f, 42.0f, 38.0f, 0.06f * wP);   /* DIGGA: a faint pad under each tier, added light (a dark pad read as a black square over the moon) */
            }
            c = cos_turns(RR) * SC; sn = sin_turns(RR) * SC;
            u[0] = -wb; v[0] = 0.0f; u[1] = wb; v[1] = 0.0f; u[2] = wt; v[2] = -13.0f * S - pop * 0.3f; u[3] = -wt; v[3] = v[2];
#define TPX(uu, vv) (X + jx + (uu) * c - (vv) * sn)
#define TPY(uu, vv) (Y + (uu) * sn + (vv) * c)
            for (i = 0; i < 4; i++) { p[i * 2] = TPX(u[i], v[i]); p[i * 2 + 1] = TPY(u[i], v[i]); }
            tw_pfill(p, 4, 0.05f + 0.85f * g);
            g_poly(p, 4, 1, lw, 1.0f);
            tw_l1(p[6], p[7], TPX(-wt - 3.0f * S, v[2] - 2.5f * S), TPY(-wt - 3.0f * S, v[2] - 2.5f * S), 0.9f); tw_l1(p[4], p[5], TPX(wt + 3.0f * S, v[2] - 2.5f * S), TPY(wt + 3.0f * S, v[2] - 2.5f * S), 0.9f);
            g_disc(TPX(0.0f, -6.5f * S), TPY(0.0f, -6.5f * S), 1.3f * S * SC, g > 0.3f ? 0.0f : 0.7f);
            if (g > 0.05f) g_glow(TPX(0.0f, -6.5f * S), TPY(0.0f, -6.5f * S), 30.0f * S * SC, 0.35f * g);
            tp_sd[k][0] = TPX(-wt - 1.0f, -6.5f * S); tp_sd[k][1] = TPY(-wt - 1.0f, -6.5f * S);
            tp_sd[k][2] = TPX(wt + 1.0f, -6.5f * S); tp_sd[k][3] = TPY(wt + 1.0f, -6.5f * S);
            if (k == 7) { tp_topx = TPX(0.0f, v[2]) - cx; }
#undef TPX
#undef TPY
        }
        {
            f32 yt = y - (34.0f + 112.0f * tp_st[TP_STACK]) * S + tp_bob * 0.7f, tip, ocx = cx, sa = 1.0f - sat(tp_st[TP_RING] + tp_st[TP_EQ] + tp_st[TP_PADS] * 0.6f);
            cx += tp_st[TP_BEND] * tp_topx;
            g_dim(sa);
            tw_hl(cx - 9.0f * S, cx + 9.0f * S, yt, lw, 1.0f); g_line(cx - 9.0f * S, yt, cx - 7.0f * S, yt - 7.0f * S, lw, 1.0f); g_line(cx + 9.0f * S, yt, cx + 7.0f * S, yt - 7.0f * S, lw, 1.0f);
            tw_hl(cx - 7.0f * S, cx + 7.0f * S, yt - 7.0f * S, lw, 1.0f); g_line(cx - 4.0f * S, yt - 7.0f * S, cx - 3.0f * S, yt - 13.0f * S, lw, 1.0f); g_line(cx + 4.0f * S, yt - 7.0f * S, cx + 3.0f * S, yt - 13.0f * S, lw, 1.0f);
            tw_hl(cx - 3.0f * S, cx + 3.0f * S, yt - 13.0f * S, lw, 1.0f);
            tip = yt - 40.0f * S;
            tw_vl(cx, yt - 13.0f * S, tip, 1.6f, 1.0f);
            g_disc(cx, tip, 1.6f, 0.4f + 0.6f * sin_turns(t * 0.5f));
            tp_tip[0] = cx; tp_tip[1] = tip;
            if (tp_zap > 0.02f) {                 /* the open hat: the mast takes a spark */
                g_glow(cx, tip, 26.0f, 0.8f * tp_zap);
                for (i = 0; i < 6; i++) { f32 a = (f32)i / 6.0f + t * 0.3f, r0 = 5.0f, r1 = 9.0f + 12.0f * (1.0f - tp_zap); g_line(cx + cos_turns(a) * r0, tip + sin_turns(a) * r0, cx + cos_turns(a + 0.04f) * r1, tip + sin_turns(a + 0.04f) * r1, 1.2f, tp_zap); }
            }
            g_dim(1.0f); cx = ocx;
        }
    }
    if (0.0f > 0.02f)                    /* HAZE: plum-rain cloud lies across its middle and the top comes and goes */
        for (i = 0; i < 7; i++) {
            f32 x = -40.0f + fractf(tp_cl * 0.6f + (f32)i * 0.19f) * 320.0f, yy = G - (88.0f + (f32)(i % 3) * 13.0f) * S + 3.0f * sin_turns(t * 0.05f + (f32)i);
            { f32 d0 = g_dim_now(); g_dim(d0 * 0.0f); tw_pell(x, yy, 34.0f, 9.0f, 0.05f); g_dim(d0); }
            g_arc(x - 12.0f, yy, 11.0f, 0.5f, 1.0f, 1.0f, 0.3f * 0.0f); g_arc(x + 4.0f, yy - 3.0f, 14.0f, 0.5f, 1.0f, 1.0f, 0.3f * 0.0f); g_arc(x + 21.0f, yy, 10.0f, 0.5f, 1.0f, 1.0f, 0.3f * 0.0f);
        }
    /* the fireworks off its sides */
    for (i = 0; i < TPF; i++) {
        TpF *f = &tpf[i];
        if (f->life <= 0.0f) continue;
        f->life -= dt / (0.5f + 1.2f * decay);
        f->x += f->vx * dt; f->y += f->vy * dt; f->vy += 60.0f * dt; f->vx *= 1.0f - minf(1.0f, dt * 1.5f);
        g_line(f->x, f->y, f->x - f->vx * 0.07f, f->y - f->vy * 0.07f, 1.4f, sat(f->life * 1.6f));
        g_disc(f->x, f->y, 1.3f, sat(f->life * 1.6f));
    }
    /* DIRT: grain over the print */
    for (i = 0; i < (int)(dirt * 80.0f); i++) g_disc(rng_f(vis->rng) * 240.0f, rng_f(vis->rng) * 240.0f, 0.7f, 0.5f * rng_f(vis->rng));
}
