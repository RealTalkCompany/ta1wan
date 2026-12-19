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
static void tw_style(f32 *cur, const f32 *to, int n, const Vis *vis)
{
    f32 k = 1.0f - exp2fx(-vis->dt * 1.4f);
    int i;
    for (i = 0; i < n; i++) cur[i] = vis->fresh ? to[i] : cur[i] + (to[i] - cur[i]) * k;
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
static void tw_land(const f32 *r, int n, f32 yb, f32 a)
{
    int i;
    g_mode(G_PAINT);
    for (i = 0; i + 1 < n; i++) {
        f32 q[8];
        q[0] = r[i * 2]; q[1] = r[i * 2 + 1]; q[2] = r[i * 2 + 2] + 0.6f; q[3] = r[i * 2 + 3];
        q[4] = r[i * 2 + 2] + 0.6f; q[5] = yb; q[6] = r[i * 2]; q[7] = yb;
        g_fill(q, 4, a);
    }
    g_mode(G_MAX);
}
static void tw_stars(int n, uint32_t seed, f32 ymax, f32 t, f32 a)
{
    int i;
    for (i = 0; i < n; i++) {
        f32 h = twh(seed + (uint32_t)i * 7919U), x = twh(seed + (uint32_t)i * 104729U + 3U) * 240.0f, y = 16.0f + h * (ymax - 16.0f);
        g_disc(x, y, 0.6f + 0.6f * h, a * (0.35f + 0.65f * (0.5f + 0.5f * sin_turns(t * (0.11f + 0.2f * h) + h * 9.0f))));
    }
}

/* =========================================================================================================
 * 平溪 PINGXI (on KNOT, the bells). Every note is a sky lantern let go over the old street.
 *   K1 BLOOM  bigger, brighter lanterns     K2 RING   how long each one stays alight
 *   K3 TWIST  the wind takes them           K4 WARP   the flames gutter
 * ========================================================================================================= */
#define PXN 18
typedef struct { f32 x, y, vx, vy, age, life, sz, ph, key; uint32_t ser; int8_t own, live; } PxL;
static PxL pxl[PXN];
static uint32_t px_ser[NVOICE];
static int px_i;
static f32 px_idle, px_star, px_sx, px_sy, px_fest;

static int px_spawn(f32 x, f32 y, f32 sz, f32 life, f32 ph)
{
    PxL *l = &pxl[px_i];
    int at = px_i;
    px_i = (px_i + 1) % PXN;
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
    g_mode(G_PAINT); g_fillv(p, 8, y - h, a * 0.16f, y + h, a * 0.7f * fl); g_mode(G_MAX);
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
    g_mode(G_PAINT); g_rect(x, y, w, h + 30.0f, 0.03f); g_mode(G_MAX);
    g_line(x - 3.0f, y + 1.5f, x + w + 3.0f, y + 1.5f - e * 0.0f, 1.6f, 0.6f);          /* the eave */
    g_line(x - 1.0f, y - 3.0f, x + w + 1.0f, y - 3.0f, 1.0f, 0.35f);                    /* and the ridge of the tiles */
    g_line(x - 3.0f, y + 1.5f, x - 1.0f, y - 3.0f, 1.0f, 0.35f);
    g_line(x + w + 3.0f, y + 1.5f, x + w + 1.0f, y - 3.0f, 1.0f, 0.35f);
    g_line(x, y + 2.0f, x, y + h + 30.0f, 1.0f, 0.3f);
    g_line(x + w, y + 2.0f, x + w, y + h + 30.0f, 1.0f, 0.3f);
    g_glow(x + w * 0.5f, y + h * 0.6f, w * 0.7f, 0.12f + 0.3f * lit);
    g_mode(G_PAINT); g_rect(x + w * 0.28f, y + h * 0.35f, w * 0.44f, h * 0.5f, 0.18f + 0.6f * lit); g_mode(G_MAX);
    g_line(x + w * 0.5f, y + h * 0.35f, x + w * 0.5f, y + h * 0.85f, 0.8f, 0.25f);
}

/* (the eight PINGXI sounds each hang their own thing in the sky over the valley: what is rung. Drawn at alpha a,
 * so two of them cross over a change; hit is 1 at a note and falls away, lev is how loud it is.) */
static f32 px_hit, px_sw, px_swv;

/* (PINGXI's eight sounds are the same valley, the same lanterns, the same street: what changes is how the
   lanterns go up and what the night is like. Nothing is added.) */
typedef struct PxStyle {
    f32 size, speed, wind, gather, ring, row, col, many, lit, mist, stars;
} PxStyle;
static const PxStyle PXS[8] = {
    /*              size  speed wind gather ring  row   col   many  lit   mist  stars */
    /* CHIME   */ {1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f},   /* one each, up and away */
    /* TEMPLE  */ {1.7f, 0.45f, 0.0f, 0.8f, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f, 0.0f, 0.6f},   /* big and slow, up the middle */
    /* BOWL    */ {0.9f, 0.6f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.9f, 0.0f, 1.0f},   /* they go round in a ring over the valley */
    /* MUYU    */ {0.8f, 0.8f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f},   /* they stop in a row across the sky, each at its note */
    /* GONG    */ {1.1f, 1.5f, 95.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.4f},  /* a wind down the valley takes them sideways */
    /* RAIL    */ {0.85f, 1.1f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f},  /* single file, straight up off the railway */
    /* LANTERN */ {0.7f, 0.9f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.6f, 0.0f, 0.8f},   /* the festival: a handful for every note, the street all lit */
    /* MIST    */ {1.0f, 0.55f, 6.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 1.0f, 0.2f},   /* the valley full of cloud, lanterns glowing through it */
};
static PxStyle px_cur;
static PxStyle px_style(const Vis *vis)
{   /* the sky drifts into the new arrangement over ~2 s, never snaps */
    const f32 *a = &PXS[vis->algo & 7].size;
    f32 *o = &px_cur.size, k = 1.0f - exp2fx(-vis->dt * 1.4f);
    int i;
    for (i = 0; i < 11; i++) o[i] = vis->fresh ? a[i] : o[i] + (a[i] - o[i]) * k;
    return px_cur;
}
SMALL void tw_pingxi_draw(const Vis *vis)
{
    static const f32 RL[] = {-2, 92, 18, 80, 42, 90, 64, 116, 82, 148, 96, 176, 106, 196};
    static const f32 RR[] = {134, 196, 146, 172, 160, 144, 180, 110, 202, 86, 226, 74, 242, 84};
    static const f32 RF[] = {64, 128, 86, 106, 104, 114, 124, 96, 146, 110, 162, 100, 180, 124};
    f32 dt = vis->dt, t = vis->t, bloom = vis->k[0], ring = vis->k[1], twist = vis->k[2], warp = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), life = 3.0f + 9.0f * ring, wind = (twist - 0.12f) * 34.0f + 0.0f, glowall = 0.0f;
    int i, held = 0;
    PxStyle st = px_style(vis);

    wind += st.wind;
    if (vis->fresh) {
        for (i = 0; i < PXN; i++) pxl[i].live = 0;
        for (i = 0; i < NVOICE; i++) px_ser[i] = vis->v[i].serial;
        px_idle = 0.5f; px_star = 0.0f; px_fest = 0.0f;
    }
    for (i = 0; i < NVOICE; i++) {
        if (vis->v[i].on) held++;
        if (vis->v[i].serial != px_ser[i]) {
            px_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                f32 sx = 26.0f + 188.0f * tw_pf(vis->v[i].pitch);
                int at, k, nk = 1 + (int)(st.many * 3.99f);
                sx = lerpf(sx, 120.0f + (sx - 120.0f) * 0.25f, st.gather);
                sx = lerpf(sx, 120.0f, st.col);
                at = px_spawn(sx, 204.0f, (0.75f + 0.5f * tw_vel(&vis->v[i])) * st.size, life, rng_f(vis->rng));
                pxl[at].own = (int8_t)i; pxl[at].ser = vis->v[i].serial; pxl[at].key = tw_pf(vis->v[i].pitch);
                for (k = 1; k < nk; k++) {       /* the festival: others go up beside it */
                    int o = px_spawn(sx + (rng_f(vis->rng) - 0.5f) * 70.0f, 206.0f + 10.0f * rng_f(vis->rng), (0.45f + 0.3f * rng_f(vis->rng)) * st.size, life, rng_f(vis->rng));
                    pxl[o].key = tw_pf(vis->v[i].pitch);
                }
                px_idle = 3.0f;
                px_hit = 1.0f;
                px_swv += (rng_f(vis->rng) < 0.5f ? -1.0f : 1.0f) * (40.0f + 50.0f * tw_vel(&vis->v[i]));
            }
        }
    }
    px_fest -= dt;
    if (held >= 5 && px_fest <= 0.0f) {          /* a whole handful of keys: it is the lantern festival */
        px_fest = 8.0f;
        for (i = 0; i < 9; i++) px_spawn(14.0f + 212.0f * rng_f(vis->rng), 170.0f + 40.0f * rng_f(vis->rng), 0.4f + 0.4f * rng_f(vis->rng), life + 3.0f, rng_f(vis->rng));
    }
    px_idle -= dt;
    if (px_idle <= 0.0f) {                       /* nobody plays: somebody up the valley lets one go, or a star falls */
        px_idle = 2.2f + 3.0f * rng_f(vis->rng);
        if (rng_f(vis->rng) < 0.65f) { int o = px_spawn(lerpf(70.0f + 100.0f * rng_f(vis->rng), 120.0f, st.col), 128.0f + 30.0f * rng_f(vis->rng), (0.3f + 0.15f * rng_f(vis->rng)) * st.size, 7.0f, rng_f(vis->rng)); pxl[o].key = rng_f(vis->rng); }
        else { px_star = 1.0f; px_sx = 40.0f + 150.0f * rng_f(vis->rng); px_sy = 22.0f + 30.0f * rng_f(vis->rng); }
    }

    /* the night, the valley */
    tw_stars(30, 11U, 120.0f, t, 0.5f * st.stars);
    if (px_star > 0.0f) {
        f32 u = 1.0f - px_star;
        g_line(px_sx + u * 46.0f, px_sy + u * 20.0f, px_sx + u * 46.0f - 16.0f, px_sy + u * 20.0f - 7.0f, 1.0f, 0.8f * px_star);
        px_star -= dt * 1.8f;
    }
    g_poly(RF, 7, 0, 1.0f, 0.2f);
    tw_land(RL, 7, 240.0f, 0.025f);
    tw_land(RR, 7, 240.0f, 0.025f);
    g_poly(RL, 7, 0, 1.2f, 0.42f);
    g_poly(RR, 7, 0, 1.2f, 0.42f);
    for (i = 0; i < 9; i++) {                    /* bamboo and trees on the slopes, leaning with the wind */
        f32 x = i < 5 ? 8.0f + (f32)i * 16.0f : 168.0f + (f32)(i - 5) * 18.0f;
        f32 y = (i < 5 ? tw_ridge(RL, 7, x) : tw_ridge(RR, 7, x)) + 12.0f + 30.0f * twh(77U + (uint32_t)i);
        f32 sw = wind * 0.05f + 1.2f * sin_turns(t * 0.19f + (f32)i * 0.23f);
        g_line(x, y, x + sw, y - 12.0f, 1.0f, 0.2f);
        g_line(x + sw, y - 12.0f, x + sw * 2.2f - 3.0f, y - 17.0f, 1.0f, 0.2f);
        g_line(x + sw, y - 12.0f, x + sw * 2.2f + 3.0f, y - 18.0f, 1.0f, 0.2f);
    }
    g_glow(120.0f, 214.0f, 110.0f, 0.1f + 0.22f * lev);
    if (st.mist > 0.01f)                         /* MIST: cloud lying in the valley, drifting */
        for (i = 0; i < 7; i++) {
            f32 h = twh(4900U + (uint32_t)i), y = 96.0f + (f32)i * 15.0f, x = fractf(t * (0.01f + 0.012f * h) + h) * 360.0f - 60.0f;
            g_line(x - 70.0f - 40.0f * h, y, x + 70.0f + 40.0f * h, y, 12.0f + 10.0f * h, 0.11f * st.mist);
            g_line(x - 30.0f, y + 5.0f, x + 110.0f, y + 5.0f, 6.0f, 0.05f * st.mist);
        }

    /* what this sound rings, up in the sky: the last one goes out as the new one comes */
    px_hit *= exp2fx(-dt * 5.0f);
    spring_z(&px_sw, &px_swv, 0.0f, 9.0f, 0.18f, dt);

    /* the lanterns: far ones first */
    for (i = 0; i < PXN; i++) {
        PxL *l = &pxl[i];
        f32 hf, s, a, fl, sway, up;
        int hold;
        if (!l->live) continue;
        hold = l->own >= 0 && vis->v[l->own].on && vis->v[l->own].serial == l->ser;
        if (!hold) l->own = -1;
        l->age += hold ? dt * 0.25f : dt;
        hf = sat((204.0f - l->y) / 200.0f);
        up = (hold ? 9.0f : 13.0f + 16.0f * smooth01(l->age * 0.6f)) * (0.55f + 0.45f * l->sz) * st.speed;
        {   /* each lantern has its own weight: it wants a velocity and eases into it, so nothing jerks */
            f32 wx = wind * hf * (0.5f + 0.5f * l->sz), wy = -up, pull = 0.0f, stay;
            if (st.ring > 0.01f) {   /* BOWL: once up, they join a slow ring */
                f32 an = t * 0.05f + l->key, tx = 120.0f + cos_turns(an) * 82.0f, ty = 92.0f + sin_turns(an) * 38.0f;
                f32 g = st.ring * smooth01(l->age * 0.9f);
                wx = lerpf(wx, (tx - l->x) * 1.5f - sin_turns(an) * 26.0f, g);
                wy = lerpf(wy, (ty - l->y) * 1.5f + cos_turns(an) * 11.0f, g);
                pull += g;
            }
            if (st.row > 0.01f) {    /* MUYU: they come to rest in a row, each over its own key */
                f32 tx = 20.0f + 200.0f * l->key, ty = 64.0f + 5.0f * sin_turns(t * 0.35f + l->key * 3.0f);
                f32 g = st.row * smooth01(l->age * 0.9f);
                wx = lerpf(wx, (tx - l->x) * 1.4f, g);
                wy = lerpf(wy, (ty - l->y) * 1.4f, g);
                pull += g;
            }
            if (st.col > 0.01f)      /* RAIL: single file up over the line */
                wx = lerpf(wx, (120.0f + 6.0f * sin_turns(l->y * 0.008f + l->ph) - l->x) * 0.9f, st.col);
            stay = 1.0f - exp2fx(-dt * (1.6f + 0.5f * l->sz));
            l->vx += (wx - l->vx) * stay;
            l->vy += (wy - l->vy) * stay;
            l->x += l->vx * dt;
            l->y += l->vy * dt;
            l->age -= dt * 0.75f * minf(1.0f, pull);   /* lanterns held in a figure burn a little longer */
        }
        if (l->y < -24.0f || l->age > l->life || l->x < -20.0f || l->x > 260.0f) { l->live = 0; continue; }
        sway = sin_turns(t * 0.21f + l->ph) * (2.0f + 7.0f * hf);
        s = l->sz * lerpf(1.0f, 0.5f, hf) * (0.7f + 0.75f * bloom);
        a = sat((l->life - l->age) * 0.6f) * sat(l->age * 4.0f + 0.3f) * lerpf(1.0f, 0.6f, hf) * (1.0f - 0.35f * st.mist);
        fl = 0.8f + 0.2f * sin_turns(t * 2.3f + l->ph * 7.0f) - warp * 0.7f * twh((uint32_t)(t * 13.0f) * 31U + (uint32_t)i * 977U);
        fl = maxf(0.08f, fl + (hold ? 0.25f : 0.0f));
        px_lantern(l->x + sway + warp * 1.5f * rng_s(vis->rng), l->y, s, a, fl, cos_turns(t * 0.21f + l->ph) * 0.12f + l->vx * 0.006f);
        glowall += a * fl * l->sz;
    }

    /* the old street at the bottom, the railway through the middle of it */
    {
        f32 lit = sat((0.25f + glowall * 0.12f + 0.4f * lev) * st.lit);
        for (i = 3; i >= 0; i--) {
            f32 fi = (f32)i, w = 20.0f + fi * 5.0f, y = 200.0f + fi * 7.0f, fk = 0.75f + 0.25f * sin_turns(t * 0.31f + fi * 0.37f);
            px_house(94.0f - fi * 27.0f - w, y, w, 12.0f + fi * 3.0f, lit * fk, 0);
            px_house(146.0f + fi * 27.0f, y, w, 12.0f + fi * 3.0f, lit * (1.5f - fk), 1);
        }
        g_line(104.0f, 240.0f, 116.5f, 200.0f, 1.2f, 0.5f);
        g_line(136.0f, 240.0f, 123.5f, 200.0f, 1.2f, 0.5f);
        for (i = 0; i < 6; i++) {
            f32 u = ((f32)i + 0.5f) / 6.0f, y = 200.0f + 40.0f * u * u, hw = 4.5f + (y - 200.0f) * 0.34f;
            g_line(120.0f - hw, y, 120.0f + hw, y, 1.0f, 0.22f);
        }
        for (i = 0; i < 7; i++) {                /* the string of red lanterns over the street */
            f32 u = ((f32)i + 0.5f) / 7.0f, x = 92.0f + 56.0f * u, y = 199.0f + 7.0f * sin_turns(u * 0.5f) + 0.8f * sin_turns(t * 0.3f + u);
            g_disc(x + wind * 0.03f, y, 1.6f + 0.8f * st.many, 0.5f + 0.4f * lit);
        }
    }
}

/* =========================================================================================================
 * 綠島 GREEN ISLAND (on INK, the lead). The lighthouse: its beam is the tune.
 *   K1 SLIDE  the beam takes its time arriving   K2 SHAKE  the beam trembles
 *   K3 PRESS  a wider, harder beam               K4 DRY    the lamp sputters: gaps in the beam
 * ========================================================================================================= */
#define GFN 6
typedef struct { f32 x, y, t, dir, pow; } GFish;
static GFish gfish[GFN];
static uint32_t gi_ser[NVOICE];
static int gi_fi;
static f32 gi_ang, gi_angv, gi_quiet, gi_on, gi_idle, gi_dx, gi_dir, gi_alert, gi_alertv, gi_walk;
static int gi_deer;
static const f32 GI_R[] = {30, 152, 48, 145, 66, 142, 92, 140, 120, 130, 148, 114, 174, 105, 198, 112, 220, 101, 242, 108};

/* GREEN ISLAND's eight sounds re-make the same night: the moon, the beam and how it moves, the sea, the fog, the deer, the fish */
enum { GI_FULL, GI_MOONA, GI_STARS, GI_BEAMA, GI_BEAMW, GI_SPIN, GI_FLASH, GI_SEA, GI_FOG, GI_DEER, GI_FISHJ, GI_MREF, GI_FAUTO, GI_HERD, GI_DAWN, GI_LHS, GI_LX, GI_LB, GI_TWIN, GI_SCHOOL, GI_BIGD, GI_ISL, GI_BRIDGE, GI_MIR, GI_NS };
static const f32 GIS[8][GI_NS] = {
    /*            full  moona stars beama beamw spin  flash sea   fog   deer  fishj mref  fauto herd  dawn */
    /* WHISTLE: a thin moon, the lighthouse turning, a fish now and then */
    /* WHISTLE */ {0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,  1.0f, 60.0f, 143.0f, 0,0,0, 1.0f, 0,0},
    /* XIAO: right at the foot of the lighthouse, the tower filling the sky */
    /* XIAO    */ {1.0f, 1.0f, 1.5f, 0.8f, 0.3f, 0.0f, 0.0f, 0.6f, 0.0f, 0.0f, 0.8f, 0.4f, 0.0f, 0.0f, 0.0f,  3.4f, 50.0f, 262.0f, 0,0,0, 1.0f, 0,0},
    /* DIZI: flying-fish season, a whole school skipping across the sea */
    /* DIZI    */ {0.3f, 1.0f, 1.0f, 0.7f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.7f, 0.0f, 0.4f, 0.0f, 0.0f,  1.0f, 60.0f, 143.0f, 0,1,0, 1.0f, 0,0},
    /* ERHU: a sika deer steps up close, the moon caught in its antlers */
    /* ERHU    */ {1.0f, 0.9f, 1.2f, 0.5f, 0.0f, 0.0f, 0.0f, 0.8f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,  1.0f, 60.0f, 143.0f, 0,0,1, 1.0f, 0,0},
    /* SUONA: the lighthouse on the summit, two beams going right round */
    /* SUONA   */ {0.0f, 1.0f, 0.8f, 1.2f, 0.2f, 0.0f, 0.0f, 1.3f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,  1.3f, 120.0f, 131.0f, 1,0,0, 1.0f, 0,0},
    /* CONCH: the whole island, tiny, alone in the sea under the stars */
    /* CONCH   */ {1.0f, 1.0f, 2.0f, 0.8f, -0.2f, 0.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.5f, 0.7f, 0.0f, 0.0f, 0.0f,  1.0f, 60.0f, 143.0f, 0,0,0, 0.36f, 0,0},
    /* FOGHORN: the beam holds still and the deer walk up it into the sky */
    /* FOGHORN */ {0.0f, 1.0f, 1.2f, 1.2f, 0.2f, 0.0f, 0.0f, 0.9f, 0.0f, 0.0f, 0.8f, 0.0f, 0.0f, 0.0f, 0.0f,  1.0f, 60.0f, 143.0f, 0,0,0, 1.0f, 1,0},
    /* RADIO: one big flying fish goes over, and the lamp follows it, talking in long and short */
    /* RADIO   */ {0.0f, 1.0f, 1.0f, 1.1f, 0.0f, 0.0f, 1.0f, 0.3f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f,  1.0f, 60.0f, 143.0f, 0,0,0, 1.0f, 0,1},
};
static f32 gi_ft, gi_spot;
static f32 gi_st[GI_NS];
static void gi_school(int i, f32 t, f32 *x, f32 *y)
{
    f32 h = twh(950U + (uint32_t)i), u = fractf(t * (0.035f + 0.01f * h) + h);
    *x = -30.0f + 300.0f * u;
    *y = 176.0f + 44.0f * twh(960U + (uint32_t)i) - (22.0f + 18.0f * h) * absf(sin_turns(u * 2.5f + h));
}
static void gi_bigfish(f32 t, f32 *x, f32 *y)
{
    f32 u = fractf(t * 0.06f);
    *x = 262.0f - 290.0f * u;
    *y = 158.0f - 112.0f * absf(sin_turns(u * 1.5f));
}
static f32 gi_atan2t(f32 y, f32 x)   /* atan2 in turns, good enough to aim a lamp */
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
    g_line(x - 5.0f * s, y - 9.0f * s, x + 5.0f * s, y - 9.0f * s, 3.6f * s, a);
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
    f32 GR[20], S, LS, LB;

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
    for (i = 0; i < 10; i++) { GR[i * 2] = 140.0f + (GI_R[i * 2] - 140.0f) * S; GR[i * 2 + 1] = 152.0f - (152.0f - GI_R[i * 2 + 1]) * S; }
    LS = gi_st[GI_LHS] * S; lx = 140.0f + (gi_st[GI_LX] - 140.0f) * S; LB = 152.0f - (152.0f - gi_st[GI_LB]) * S; ly = LB - 47.0f * LS;
    gi_ft += dt * gi_st[GI_FAUTO] * 1.6f;
    if (gi_ft >= 1.0f) {   /* DIZI: the season, they jump on their own */
        GFish *f = &gfish[gi_fi];
        gi_ft -= 1.0f; gi_fi = (gi_fi + 1) % GFN;
        f->x = 20.0f + 200.0f * rng_f(vis->rng); f->y = 176.0f + 50.0f * rng_f(vis->rng); f->t = 0.0f; f->dir = rng_f(vis->rng) < 0.5f ? 1.0f : -1.0f; f->pow = 0.3f + 0.5f * rng_f(vis->rng);
    }
    if (gi_st[GI_DEER] > 0.5f && !gi_deer) { gi_deer = 1; gi_dx = 246.0f; gi_dir = -1.0f; gi_alert = 0.0f; }   /* ERHU: the deer stays out */
    gi_quiet += dt;
    tw_ease(&gi_on, any ? 1.0f : 0.0f, any ? 14.0f : 2.2f, dt);
    /* where the beam points: up the sky with the pitch; left alone it goes back to its slow round */
    tgt = gi_quiet > 3.0f ? -0.25f + 0.21f * sin_turns(t * 0.045f) : -0.035f - 0.43f * tw_pf(vis->last_pitch);
    tgt = lerpf(tgt, -0.24f + 0.2f * sin_turns(t * 0.3f), gi_st[GI_SPIN]);   /* SUONA: the lighthouse on the summit, two beams going right round */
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
    if (gi_st[GI_DAWN] > 0.02f) {   /* CONCH: the sun out of the sea */
        f32 dw = gi_st[GI_DAWN];
        g_glow(150.0f, 74.0f, 64.0f, 0.3f * dw);
        g_mode(G_PAINT); g_disc(150.0f, 74.0f, 14.0f, 0.7f * dw); g_mode(G_MAX);
        for (i = 0; i < 8; i++) { f32 fi = (f32)i, w = 6.0f + 2.6f * fi; g_line(150.0f - w + 2.0f * sin_turns(t * 0.3f + fi * 0.3f), 156.0f + fi * 5.0f, 196.0f + w, 156.0f + fi * 5.0f, 1.3f, 0.45f * dw * (1.0f - fi / 9.0f)); }
    }
    {   /* the moon: a thin one or a full one; ERHU puts it between the antlers */
        f32 mx = 200.0f - 42.0f * gi_st[GI_BIGD], my = 40.0f + 42.0f * gi_st[GI_BIGD], mr = 9.0f + 3.0f * gi_st[GI_BIGD];
        g_disc(mx, my, mr, 0.75f * gi_st[GI_MOONA]);
        g_mode(G_PAINT); g_disc(mx + 4.5f + 16.0f * gi_st[GI_FULL], my - 2.5f - 6.0f * gi_st[GI_FULL], mr * 0.96f * (1.0f - 0.4f * gi_st[GI_FULL]), 0.0f); g_mode(G_MAX);
    }

    /* the beam, in lengths, so that a dry lamp can drop some of them */
    for (k = 0; k < 2; k++) {
    f32 bdx = k ? -dx : dx, bdy = k ? -dy : dy, BA = k ? A * gi_st[GI_TWIN] : A;
    if (BA < 0.005f) continue;
    for (i = 0; i < 10; i++) {
        f32 f0 = (f32)i * 0.1f, f1 = f0 + 0.1f, L = 270.0f, w = maxf(8.0f, 26.0f + 60.0f * sat(press + gi_st[GI_BEAMW])) * (0.6f + 0.4f * LS);
        f32 oy = ly;
        if (dry > 0.02f && twh((uint32_t)i * 17U + (uint32_t)(t * 9.0f) * 101U) < dry * 0.8f) continue;
        g_beam(lx + bdx * L * f0, oy + bdy * L * f0, lx + bdx * (L * f1 + 0.6f), oy + bdy * (L * f1 + 0.6f), 3.0f + w * f0, 3.0f + w * f1,
               BA * (1.0f - f0 * 0.75f), BA * (1.0f - f1 * 0.75f), 0.0f);
    }
    }
    g_glow(lx, ly, (12.0f + 8.0f * press) * (0.5f + 0.5f * LS), 0.3f + 0.6f * gi_on);

    /* the island */
    tw_land(GR, 10, 152.0f, 0.05f);
    g_poly(GR, 10, 0, 1.3f, 0.55f);
    for (i = 0; i < 7; i++) {                    /* scrub along the ridge */
        f32 x = 140.0f + (104.0f + (f32)i * 19.0f + 6.0f * twh(900U + (uint32_t)i) - 140.0f) * S, y = tw_ridge(GR, 10, x);
        g_arc(x, y + 1.0f, (3.5f + 2.0f * twh(910U + (uint32_t)i)) * S, 0.5f, 1.0f, 1.0f, 0.3f);
    }
    {   /* the lighthouse: a slim white tower, a gallery, the lamp room, the keeper's house; at any size */
#define LX_(d) (lx + (d) * LS)
#define LY_(y) (LB - (143.0f - (y)) * LS)
        f32 p[8], lw = 0.6f + 0.4f * LS;
        p[0] = LX_(-3.4f); p[1] = LY_(143.0f); p[2] = LX_(3.4f); p[3] = LY_(143.0f); p[4] = LX_(2.3f); p[5] = LY_(101.0f); p[6] = LX_(-2.3f); p[7] = LY_(101.0f);
        g_mode(G_PAINT); g_fill(p, 4, 0.5f); g_mode(G_MAX);
        g_poly(p, 4, 1, lw, 0.9f);
        g_line(LX_(-5.0f), LY_(101.0f), LX_(5.0f), LY_(101.0f), 1.4f * lw, 0.9f);
        g_mode(G_PAINT); g_rect(LX_(-2.6f), LY_(92.5f), 5.2f * LS, 8.0f * LS, 0.25f + 0.7f * (0.4f + 0.6f * gi_on)); g_mode(G_MAX);
        g_line(LX_(-3.2f), LY_(92.0f), lx, LY_(87.5f), lw, 0.85f);
        g_line(LX_(3.2f), LY_(92.0f), lx, LY_(87.5f), lw, 0.85f);
        g_line(lx, LY_(87.5f), lx, LY_(84.0f), lw, 0.7f);
        g_line(LX_(-2.6f), LY_(115.0f), LX_(2.6f), LY_(115.0f), 0.8f * lw, 0.3f);
        g_line(LX_(-3.0f), LY_(129.0f), LX_(3.0f), LY_(129.0f), 0.8f * lw, 0.3f);
        if (LS > 1.6f) for (i = 0; i < 4; i++) g_line(LX_(-1.2f), LY_(104.0f + (f32)i * 4.0f), LX_(-1.2f), LY_(105.6f + (f32)i * 4.0f), 0.6f * lw, 0.35f);   /* close up: the windows up the tower */
        g_mode(G_PAINT); g_rect(LX_(7.0f), LY_(136.5f), 13.0f * LS, 6.0f * LS, 0.3f); g_mode(G_MAX);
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
        x = 140.0f + (gi_dx - 140.0f) * S; y = tw_ridge(GR, 10, x) - 0.5f;
        st = moving ? sin_turns(gi_walk) * 2.2f : 0.0f;
        gi_deerf(x, y, S, gi_dir, graze, al, st, 0.85f * (1.0f - gi_st[GI_BIGD] - gi_st[GI_BRIDGE]));
    }

    if (gi_st[GI_HERD] > 0.02f) {   /* ERHU: the herd, spread along the ridge, heads down or up */
        static const f32 HX[] = {128.0f, 146.0f, 164.0f, 186.0f, 204.0f};
        for (i = 0; i < 5; i++) {
            f32 x = HX[i], y = tw_ridge(GR, 10, x) - 0.5f, d = (i & 1) ? 1.0f : -1.0f, gz = sat(0.5f + 0.9f * sin_turns(t * 0.07f + (f32)i * 0.29f)), a = 0.8f * gi_st[GI_HERD], hx, hy;
            g_line(x - 4.0f, y - 7.5f, x + 4.0f, y - 7.5f, 3.0f, a);
            g_line(x - 3.5f, y - 7.0f, x - 3.5f, y, 0.9f, a); g_line(x + 3.5f, y - 7.0f, x + 3.5f, y, 0.9f, a); g_line(x - 1.8f, y - 7.0f, x - 1.8f, y, 0.9f, a); g_line(x + 1.8f, y - 7.0f, x + 1.8f, y, 0.9f, a);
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
        g_dim(gi_st[GI_BIGD]);
        gi_deerf(214.0f, 262.0f, 7.4f, -1.0f, gz, al, 0.0f, 0.85f);
        g_dim(1.0f);
    }
    if (gi_st[GI_DAWN] > 0.02f)   /* CONCH: steam off the hot spring on the rocks */
        for (i = 0; i < 3; i++) {
            f32 x0 = 70.0f + (f32)i * 12.0f, k;
            for (k = 0.0f; k < 1.0f; k += 0.25f) { f32 u = fractf(t * 0.25f + k + (f32)i * 0.3f); g_ring(x0 + 4.0f * sin_turns(u + (f32)i), 148.0f - 26.0f * u, 1.5f + 4.0f * u, 0.8f, 0.3f * gi_st[GI_DAWN] * (1.0f - u)); }
        }
    /* the sea */
    g_line(0.0f, 152.0f, 240.0f, 152.0f, 1.0f, 0.3f);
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
        for (i = 0; i < 14; i++) { f32 fi = (f32)i, y = 156.0f + fi * 6.0f, w = 4.0f + fi * 2.2f, fk = 0.5f + 0.5f * sin_turns(t * 0.5f + fi * 0.37f); g_line(200.0f - w + 3.0f * sin_turns(t * 0.2f + fi * 0.2f), y, 200.0f + w, y, 1.3f, gi_st[GI_MREF] * 0.5f * fk * (1.0f - fi / 15.0f)); }
    for (i = 0; i < 7; i++) {                    /* the lamp, broken on the water */
        f32 fi = (f32)i, y = 157.0f + fi * 6.0f, w = 3.0f + fi * 1.6f, fk = 0.5f + 0.5f * sin_turns(t * 0.7f + fi * 0.31f);
        g_line(lx - w, y, lx + w, y, 1.2f, (0.1f + 0.4f * gi_on) * fk * (1.0f - fi * 0.11f));
    }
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
    if (gi_st[GI_FOG] > 0.02f)                    /* FOGHORN: the sea fog comes in over the water and the island */
        for (i = 0; i < 6; i++) {
            f32 y = 112.0f + (f32)i * 17.0f, x = -60.0f + fractf(t * 0.011f * (1.0f + 0.3f * (f32)i) + (f32)i * 0.41f) * 380.0f;
            g_line(x - 90.0f, y, x + 90.0f, y + 2.0f, 13.0f, 0.09f * gi_st[GI_FOG]);
            g_line(x - 200.0f, y + 8.0f, x - 120.0f, y + 6.0f, 9.0f, 0.06f * gi_st[GI_FOG]);
        }
}

/* =========================================================================================================
 * 宜蘭 YILAN (on BARD). A field of Sanxing scallions in the rain, Turtle Island out to sea.
 * The twelve at the front are the twelve notes: the one you hold stands up.
 *   K1 DRONE  the water in the field hums     K2 COURSE  every scallion gets a twin
 *   K3 BITE   more, sharper leaves            K4 AGE     rain
 * ========================================================================================================= */
static f32 yl_g[12], yl_gv[12], yl_rip[12], yl_idle, yl_ex, yl_head, yl_headv, yl_step, yl_peck;
static uint32_t yl_ser[NVOICE];
static int yl_egret;

static SMALL void yl_scallion(f32 x, f32 yb, f32 h, f32 sway, int nl, f32 bite, f32 a, f32 ang)
{
    f32 c = cos_turns(ang), sn = sin_turns(ang), p[6], L[6];
    int l;
#define YX(lx, ly) (x + (lx) * c - (ly) * sn)
#define YY(lx, ly) (yb + (lx) * sn + (ly) * c)
    L[0] = sway * 0.25f; L[1] = -h * 0.36f;
    g_line(x, yb, YX(L[0], L[1]), YY(L[0], L[1]), 3.4f, a * 0.95f);                         /* the white of it */
    g_line(YX(-2.0f, 0.5f), YY(-2.0f, 0.5f), YX(-4.5f, 3.0f), YY(-4.5f, 3.0f), 0.8f, a * 0.4f);
    g_line(YX(2.0f, 0.5f), YY(2.0f, 0.5f), YX(4.5f, 3.0f), YY(4.5f, 3.0f), 0.8f, a * 0.4f);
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

/* YILAN's eight sounds re-make the same field: rain, wind, the cloud on Turtle Island, how the twelve scallions stand, the egret, the water */
enum { YL_RAIN, YL_WIND, YL_CAP, YL_TALL, YL_GRADE, YL_ARCH, YL_FAN, YL_BREATH, YL_EGRET, YL_DRONE, YL_SUN, YL_MIRROR, YL_WHALE, YL_TUFT, YL_BUND, YL_TBIG, YL_FLOCK, YL_RING, YL_WS, YL_NS };
static const f32 YLS[8][YL_NS] = {
    /*             rain  wind  cap   tall  grade arch  fan   breath egret drone sun   mirror whale tuft */
    /* LUTE: the sun comes up out of the sea right behind Turtle Island */
    /* LUTE     */ {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0,0,0,0, 1.0f},
    /* HARP: the twelve stand short to tall, like strings */
    /* HARP     */ {0.0f, 0.0f, 0.0f, 0.95f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0,0,0,0, 1.0f},
    /* PSALTERY: pulled and tied in one market bundle */
    /* PSALTERY */ {0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f, 1,0,0,0, 1.0f},
    /* GURDY: Turtle Island swims right up close, the scallions growing on its shell */
    /* GURDY    */ {0.0f, 0.0f, 0.6f, 0.8f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.0f, 0,1,0,0, 1.0f},
    /* REBEC: a line of egrets flying over the field */
    /* REBEC    */ {0.2f, 0.0f, 0.0f, 0.75f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0,0,1,0, 1.0f},
    /* SHAWM: the twelve spread round Turtle Island like the rays of a sun */
    /* SHAWM    */ {0.0f, 0.3f, 0.3f, 0.85f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0,0,0,1, 1.0f},
    /* BAGPIPE: a big whale off the island, the field breathing */
    /* BAGPIPE  */ {0.0f, 0.0f, 0.3f, 0.7f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.2f, 0.0f, 0.0f, 1.0f, 1.0f, 0,0,0,0, 3.2f},
    /* ORGAN: pipes, tall in the middle */
    /* ORGAN    */ {0.0f, 0.0f, 0.0f, 1.25f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0,0,0,0, 1.0f},
};
static f32 yl_st[YL_NS];
static SMALL void yl_flyegret(f32 x, f32 y, f32 s, f32 flap, f32 a)
{
    f32 wy = -9.0f * flap * s;
    g_mode(G_PAINT); g_ellipse(x, y, 7.0f * s, 2.6f * s, 0.0f, 0.85f * a); g_mode(G_MAX);
    g_line(x + 6.0f * s, y - 0.5f * s, x + 9.0f * s, y - 2.5f * s, 1.6f * s, a);          /* the neck folded back */
    g_disc(x + 10.0f * s, y - 2.8f * s, 1.5f * s, a);
    g_line(x + 10.5f * s, y - 2.6f * s, x + 16.0f * s, y - 1.6f * s, 0.9f, a);           /* the beak */
    g_line(x - 6.0f * s, y + 0.5f * s, x - 15.0f * s, y + 1.5f * s, 0.8f, 0.8f * a);     /* legs trailing */
    g_line(x + 1.0f * s, y - 1.0f * s, x - 4.0f * s, y - 7.0f * s + wy * 0.5f, 1.4f * s, a);
    g_line(x - 4.0f * s, y - 7.0f * s + wy * 0.5f, x - 10.0f * s, y - 13.0f * s + wy, 1.1f * s, a);
    g_line(x + 1.0f * s, y, x - 3.0f * s, y + 5.0f * s - wy * 0.4f, 1.2f * s, 0.6f * a);
}
SMALL void tw_yilan_draw(const Vis *vis)
{
    static const f32 HEAD[] = {112, 99, 117, 93, 124, 91, 130, 94, 133, 99};
    static const f32 SHELL[] = {133, 99, 139, 91, 150, 82, 163, 78, 176, 81, 186, 89, 192, 99};
    static const f32 ML[] = {-2, 92, 16, 78, 34, 86, 52, 80, 78, 99};
    static const f32 MR[] = {176, 99, 200, 88, 222, 76, 242, 82};
    f32 dt = vis->dt, t = vis->t, drone = vis->k[0], course = vis->k[1], bite = vis->k[2], age = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), wind;
    int i, j, nl = 3 + (int)(bite * 2.99f), nr;
    f32 TB, H2[10], S2[14], ex, ey, kk, OUT;

    tw_style(yl_st, YLS[vis->algo & 7], YL_NS, vis);
    TB = yl_st[YL_TBIG]; OUT = 1.0f - sat(TB);          /* GURDY: Turtle Island comes right up to the front */
#define TBX(x) lerpf((x), 134.0f + ((x) - 152.0f) * 2.9f, TB)
#define TBY(y) lerpf((y), 206.0f + ((y) - 99.0f) * 2.9f, TB)
    for (i = 0; i < 5; i++) { H2[i * 2] = TBX(HEAD[i * 2]); H2[i * 2 + 1] = TBY(HEAD[i * 2 + 1]); }
    for (i = 0; i < 7; i++) { S2[i * 2] = TBX(SHELL[i * 2]); S2[i * 2 + 1] = TBY(SHELL[i * 2 + 1]); }
    ex = TBX(121.0f); ey = TBY(95.0f); kk = 1.0f + 1.9f * TB;
    wind = sin_turns(t * 0.09f) * 2.0f + sin_turns(t * 0.23f) * 1.2f + age * 3.0f + yl_st[YL_WIND] * (3.0f + 2.0f * sin_turns(t * 0.31f));
    nr = 5 + (int)(sat(age + yl_st[YL_RAIN]) * 60.0f);
    drone = sat(drone + yl_st[YL_DRONE]);
    if (yl_st[YL_EGRET] > 0.5f && !yl_egret) { yl_egret = 1; yl_ex = -14.0f; }   /* REBEC: the egret keeps coming back */
    uint32_t heldpc = 0;

    if (vis->fresh) {
        for (i = 0; i < 12; i++) { yl_g[i] = yl_gv[i] = 0.0f; yl_rip[i] = 9.0f; }
        for (i = 0; i < NVOICE; i++) yl_ser[i] = vis->v[i].serial;
        yl_idle = 0.6f; yl_egret = 0; yl_head = yl_headv = 0.0f; yl_peck = 0.0f;
    }
    for (i = 0; i < NVOICE; i++) {
        if (vis->v[i].on) heldpc |= 1U << tw_pc(&vis->v[i]);
        if (vis->v[i].serial != yl_ser[i]) {
            yl_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                int n = tw_pc(&vis->v[i]);
                yl_gv[n] += 4.0f + 5.0f * tw_vel(&vis->v[i]);
                yl_rip[n] = 0.0f;
                yl_idle = 3.0f; yl_headv += 9.0f;
            }
        }
    }
    yl_idle -= dt;
    if (yl_idle <= 0.0f) {                       /* quiet: the egret comes to see what there is to eat; or one scallion stretches */
        yl_idle = 2.5f + 3.0f * rng_f(vis->rng);
        if (!yl_egret) { yl_egret = 1; yl_ex = -14.0f; }
        else if (rng_f(vis->rng) < 0.5f) yl_peck = 1.0f;
        else yl_gv[(int)(rng_f(vis->rng) * 11.99f)] += 2.5f;
    }

    /* rain */
    for (i = 0; i < nr; i++) {
        f32 h = twh(3000U + (uint32_t)i), y = fractf(twh(3100U + (uint32_t)i) + t * (0.9f + 0.6f * h)) * 260.0f - 12.0f, x = h * 300.0f - y * 0.2f;
        g_line(x, y, x - 2.4f, y + 11.0f, 0.9f, 0.1f + 0.16f * sat(age + yl_st[YL_RAIN]));
    }
    /* Turtle Island, the mountains either end of the plain, the sea */
    if (yl_st[YL_SUN] > 0.02f) {   /* LUTE: Turtle Island sunrise */
        f32 su = yl_st[YL_SUN];
        g_glow(163.0f, 74.0f, 60.0f, 0.35f * su);
        for (i = 0; i < 14; i++) { f32 a = 0.5f + 0.5f * (f32)i / 13.0f, l = 22.0f + 10.0f * sin_turns(t * 0.15f + (f32)i * 0.4f); g_line(163.0f + cos_turns(a) * 17.0f, 74.0f + sin_turns(a) * 17.0f, 163.0f + cos_turns(a) * (17.0f + l), 74.0f + sin_turns(a) * (17.0f + l), 1.0f, 0.4f * su); }
        g_mode(G_PAINT); g_disc(163.0f, 74.0f, 13.0f, 0.7f * su); g_mode(G_MAX);
        for (i = 0; i < 4; i++) g_line(150.0f - (f32)i * 6.0f, 102.0f + (f32)i * 1.6f, 176.0f + (f32)i * 6.0f, 102.0f + (f32)i * 1.6f, 1.2f, 0.4f * su);
    }
    if (yl_st[YL_FLOCK] > 0.02f)   /* REBEC: a line of egrets going over, wings out of step */
        for (i = 0; i < 9; i++) {
            f32 k = (f32)(i - 4), u = fractf(t * 0.04f), x = -30.0f + 340.0f * u - absf(k) * 26.0f, y = 40.0f + absf(k) * 13.0f + k * 1.5f + 2.0f * sin_turns(t * 0.3f + (f32)i);
            yl_flyegret(x, y, 1.6f - 0.07f * absf(k), sin_turns(t * 1.1f + (f32)i * 0.17f), 0.9f * yl_st[YL_FLOCK]);
        }
    g_poly(ML, 5, 0, 1.0f, 0.25f * OUT);
    g_poly(MR, 4, 0, 1.0f, 0.25f * OUT);
    g_line(0.0f, 99.0f, 240.0f, 99.0f, 1.0f, 0.3f * OUT);
    if (TB > 0.02f) { g_line(0.0f, 206.0f, 240.0f, 206.0f, 1.0f, 0.4f * TB); for (i = 0; i < 4; i++) g_line(10.0f + 60.0f * (f32)i + 20.0f * sin_turns(t * 0.03f + (f32)i), 212.0f + 6.0f * (f32)i, 50.0f + 60.0f * (f32)i + 20.0f * sin_turns(t * 0.03f + (f32)i), 212.0f + 6.0f * (f32)i, 0.9f, 0.2f * TB); }
    g_mode(G_PAINT); g_fill(H2, 5, 0.07f); g_fill(S2, 7, 0.07f); g_mode(G_MAX);
    g_poly(H2, 5, 0, 1.3f + 0.6f * TB, 0.7f);
    g_poly(S2, 7, 0, 1.3f + 0.6f * TB, 0.7f);
    g_disc(ex, ey, 0.8f * kk, 0.9f);
    if (TB > 0.3f) for (i = 0; i < 5; i++) { f32 x0 = TBX(146.0f + (f32)i * 9.0f); g_arc(x0, TBY(99.0f) - 2.0f, 9.0f * TB, 0.55f, 0.95f, 1.0f, 0.3f * TB); }   /* close up: the plates of the shell */
    for (i = 0; i < 3 + (int)(yl_st[YL_CAP] * 3.0f + 0.5f); i++)   /* the turtle wears its cap of cloud (SHAWM: a whole hat of it) */
        g_ellipse(TBX(150.0f + (f32)(i % 4) * 10.0f + 3.0f * sin_turns(t * 0.03f + (f32)i * 0.3f) + (f32)(i / 4) * 5.0f), TBY(73.0f + (f32)(i & 1) * 2.5f - (f32)(i / 3) * 5.0f * yl_st[YL_CAP]) - 20.0f * TB, (12.0f - (f32)(i % 3)) * (1.0f + 0.4f * yl_st[YL_CAP]) * kk, (3.2f + 1.5f * yl_st[YL_CAP]) * kk, 1.0f, 0.22f + 0.2f * lev);
    for (i = 0; i < 4; i++) {
        f32 y = 102.0f + (f32)i * 1.6f, x = 20.0f + 60.0f * (f32)i + 30.0f * sin_turns(t * 0.02f + (f32)i * 0.4f);
        g_line(x, y, x + 22.0f, y, 0.9f, 0.18f * OUT);
    }
    g_line(0.0f, 108.0f, 240.0f, 108.0f, 1.0f, 0.4f * OUT);
    if (yl_st[YL_WHALE] > 0.02f) {   /* BAGPIPE: a whale off the island, blow and then tail */
        f32 u = fractf(t * 0.12f), ws = yl_st[YL_WS], wx = lerpf(52.0f + 30.0f * sin_turns(t * 0.013f), -12.0f + 10.0f * sin_turns(t * 0.02f), sat(ws - 1.0f)), a = yl_st[YL_WHALE], lw = 0.6f + 0.4f * ws;
        if (ws > 1.5f) {   /* BAGPIPE: its long back rolls along the top of the sea, a little fin */
            f32 bk = 3.0f * sin_turns(t * 0.12f), hp[34], wa = a * sat(ws - 1.5f), cx = wx + 22.0f * ws;
            for (j = 0; j < 17; j++) { f32 q = (f32)j / 16.0f * 2.0f - 1.0f; hp[j * 2] = cx + q * 17.0f * ws; hp[j * 2 + 1] = 106.0f - (6.0f * ws + bk) * sqrtfx(maxf(0.0f, 1.0f - q * q)); }
            g_mode(G_PAINT); g_fill(hp, 17, 0.1f); g_mode(G_MAX);
            g_poly(hp, 17, 0, 1.4f * lw, wa);
            g_line(cx + 4.0f * ws, 106.0f - 5.6f * ws - bk, cx + 8.0f * ws, 106.0f - 9.0f * ws - bk, 1.4f * lw, wa); g_line(cx + 8.0f * ws, 106.0f - 9.0f * ws - bk, cx + 9.0f * ws, 106.0f - 4.6f * ws - bk, 1.4f * lw, wa);
            g_line(cx - 18.0f * ws, 106.5f, cx + 18.0f * ws, 106.5f, 1.0f, 0.5f * wa);
        }
        if (u < 0.3f) { f32 q = u / 0.3f; g_line(wx, 101.0f, wx - 3.0f * ws, 101.0f - 14.0f * q * ws, lw, a * 0.7f * (1.0f - q)); g_line(wx, 101.0f, wx + 3.0f * ws, 101.0f - 14.0f * q * ws, lw, a * 0.7f * (1.0f - q)); }
        else if (u > 0.55f && u < 0.85f) {
            f32 q = (u - 0.55f) / 0.3f, h = 9.0f * ws * sin_turns(q * 0.5f), tx = wx + 10.0f * ws * (ws > 1.5f ? 2.6f : 1.0f);
            g_line(tx, 103.0f, tx, 103.0f - h, 1.6f * lw, a);
            g_line(tx, 103.0f - h, tx - 6.0f * ws, 100.0f - h - 2.0f * ws, 1.4f * lw, a); g_line(tx, 103.0f - h, tx + 6.0f * ws, 100.0f - h - 2.0f * ws, 1.4f * lw, a);
        }
    }

    /* the field: rows running away to the sea, tufts along them */
    for (j = -6; j <= 6; j++) g_line(120.0f + (f32)j * 4.0f, 108.0f, 120.0f + (f32)j * 46.0f, 240.0f, 1.0f, 0.13f * OUT);
    if (yl_st[YL_MIRROR] > 0.02f) {   /* GURDY: the flooded field holds the island upside down */
        f32 rf[14], m = yl_st[YL_MIRROR];
        for (i = 0; i < 7; i++) { rf[i * 2] = SHELL[i * 2] + 1.2f * sin_turns(t * 0.2f + (f32)i * 0.3f); rf[i * 2 + 1] = 207.0f - SHELL[i * 2 + 1]; }
        g_mode(G_PAINT); g_fill(rf, 7, 0.05f * m); g_mode(G_MAX); g_poly(rf, 7, 0, 1.2f, 0.45f * m);
        for (i = 0; i < 5; i++) { rf[i * 2] = HEAD[i * 2] + 1.2f * sin_turns(t * 0.2f + (f32)i * 0.3f); rf[i * 2 + 1] = 207.0f - HEAD[i * 2 + 1]; }
        g_poly(rf, 5, 0, 1.2f, 0.4f * m);
        for (i = 0; i < 6; i++) { f32 y = 114.0f + (f32)i * 5.0f; g_line(20.0f + 30.0f * sin_turns(t * 0.03f + (f32)i), y, 60.0f + 30.0f * sin_turns(t * 0.03f + (f32)i), y, 0.9f, 0.15f * m); }
    }
    for (i = 0; i < 3; i++) {
        f32 d = 0.16f + 0.2f * (f32)i, y = 108.0f + 132.0f * d, hh = (4.0f + 20.0f * d) * yl_st[YL_TUFT] * OUT;
        if (hh < 1.0f) continue;
        for (j = -5; j <= 5; j++) {
            f32 x = 120.0f + ((f32)j + 0.5f) * (4.0f + 42.0f * d), sw = wind * d * 1.2f + 0.8f * sin_turns(t * 0.21f + (f32)j * 0.13f + (f32)i * 0.3f);
            g_line(x, y, x + sw - hh * 0.3f, y - hh, 1.0f, 0.18f + 0.3f * d);
            g_line(x, y, x + sw, y - hh * 1.15f, 1.0f, 0.18f + 0.3f * d);
            g_line(x, y, x + sw + hh * 0.3f, y - hh, 1.0f, 0.18f + 0.3f * d);
        }
    }
    /* the egret */
    spring_z(&yl_head, &yl_headv, 0.0f, 4.0f, 0.8f, dt);
    yl_peck = maxf(0.0f, yl_peck - dt * 1.3f);
    if (yl_egret && TB < 0.5f && yl_st[YL_FLOCK] < 0.5f) {
        f32 al = sat(yl_head), pk = sin_turns(sat(1.0f - yl_peck) * 0.5f) * (yl_peck > 0.0f ? 1.0f : 0.0f) * (1.0f - al);
        f32 x, y = 176.0f, hx, hy, st;
        int moving = al < 0.15f && yl_peck <= 0.0f;
        if (moving) { yl_ex += 9.0f * dt; yl_step += dt * 1.1f; }
        if (yl_ex > 256.0f) yl_egret = 0;
        x = yl_ex; st = moving ? sin_turns(yl_step) : 0.0f;
        g_line(x - 1.5f, y - 13.0f, x - 1.5f + st * 3.5f, y, 0.9f, 0.8f);
        g_line(x + 1.5f, y - 13.0f, x + 1.5f - st * 3.5f, y, 0.9f, 0.8f);
        g_mode(G_PAINT); g_ellipse(x - 1.0f, y - 16.0f, 7.5f, 4.2f, 0.0f, 0.85f); g_mode(G_MAX);
        g_line(x - 8.0f, y - 15.5f, x - 11.5f, y - 13.0f, 1.2f, 0.8f);
        hx = x + lerpf(8.5f, 13.0f, pk); hy = y - lerpf(31.0f + 2.5f * al, 3.0f, pk);
        {
            f32 p[8];
            p[0] = x + 4.5f; p[1] = y - 17.5f; p[2] = x + 9.0f - 4.0f * pk; p[3] = lerpf(y - 22.0f, y - 14.0f, pk);
            p[4] = x + 5.5f + 5.0f * pk; p[5] = lerpf(y - 27.0f, y - 9.0f, pk); p[6] = hx; p[7] = hy;
            g_poly(p, 4, 0, 1.7f, 0.9f);
        }
        g_disc(hx, hy, 1.7f, 0.95f);
        g_line(hx, hy, hx + lerpf(6.5f, 3.0f, pk), hy + lerpf(1.0f, 5.5f, pk), 1.0f, 0.9f);
        if (al > 0.3f) g_line(hx - 1.0f, hy - 1.0f, hx - 5.0f, hy - 3.5f * al, 0.9f, 0.7f);  /* the crest goes up when startled */
    }
    /* the water standing in the field: the drone */
    for (i = 0; i < 2; i++) {
        f32 y = 228.0f + (f32)i * 7.0f, xy[34];
        for (j = 0; j < 17; j++) {
            xy[j * 2] = (f32)j * 15.0f;
            xy[j * 2 + 1] = y + (0.4f + 2.4f * drone) * sin_turns((f32)j * 0.27f + t * (0.6f + 1.8f * drone) + (f32)i * 0.4f);
        }
        g_poly(xy, 17, 0, 1.0f + 2.2f * drone, 0.18f + 0.3f * drone);
    }
    /* the twelve at the front */
    for (i = 0; i < 12; i++) {
        f32 x = 15.0f + (f32)i * 19.1f, g, h, sw, a;
        spring_z(&yl_g[i], &yl_gv[i], (heldpc >> i) & 1U ? 1.0f : 0.0f, 9.0f, 0.35f, dt);
        g = yl_g[i];
        h = (50.0f + 46.0f * g + 5.0f * twh(40U + (uint32_t)i) * (1.0f - yl_st[YL_ARCH])) * yl_st[YL_TALL]
          + yl_st[YL_GRADE] * ((f32)i - 5.5f) * 5.0f                                     /* HARP: short to tall, like strings */
          + yl_st[YL_ARCH] * (24.0f - absf((f32)i - 5.5f) * 7.0f);                         /* ORGAN: pipes, tall in the middle */
        sw = wind * 1.4f + 2.2f * sin_turns(t * 0.17f + (f32)i * 0.13f) + yl_gv[i] * 0.5f
           + yl_st[YL_FAN] * ((f32)i - 5.5f) * 2.6f                                       /* PSALTERY: they fan out */
           + yl_st[YL_BREATH] * 7.0f * sin_turns(t * 0.22f) * (0.6f + 0.4f * sin_turns(t * 0.05f + (f32)i * 0.02f));   /* BAGPIPE: the field breathes */
        a = sat(0.45f + 0.6f * g);
        {   /* the twelve are the pieces: a row, a tied bundle, the turtle's hair, a sun of them */
            f32 wb = yl_st[YL_BUND], wt = TB, wr = yl_st[YL_RING], w0 = maxf(0.0f, 1.0f - wb - wt - wr), X, Y, HH, AN, k = (f32)i / 11.0f;
            f32 sx0 = 140.0f + 48.0f * k, sy0 = tw_ridge(SHELL, 7, sx0) + 2.0f, ra = (f32)i / 12.0f;
            if (ra > 0.5f) ra -= 1.0f;
            X = x * w0 + (120.0f + ((f32)i - 5.5f) * 1.8f) * wb + (134.0f + (sx0 - 152.0f) * 2.9f) * wt + (152.0f + sin_turns(ra) * 34.0f) * wr;
            Y = 238.0f * w0 + 238.0f * wb + (206.0f + (sy0 - 99.0f) * 2.9f) * wt + (90.0f - cos_turns(ra) * 34.0f) * wr;
            HH = h * (w0 + 1.45f * wb + 0.75f * wt + 0.55f * wr);
            AN = ((f32)i - 5.5f) * 0.016f * wb + (k - 0.5f) * 0.16f * wt + ra * wr;
            sw *= w0 + 0.3f * wb + 0.5f * wt + 0.4f * wr;
            if (course > 0.03f) yl_scallion(X + 6.0f * cos_turns(AN), Y + 6.0f * sin_turns(AN), HH * 0.84f, sw * 1.2f, nl, bite, a * course * 0.8f, AN);
            yl_scallion(X, Y, HH, sw, nl, bite, a, AN);
            x = X;
        }
        if (yl_rip[i] < 1.0f) {
            g_ellipse(x, 237.0f, 3.0f + 14.0f * yl_rip[i], 1.0f + 3.5f * yl_rip[i], 1.0f, 0.6f * (1.0f - yl_rip[i]) * (1.0f - TB - yl_st[YL_RING]));
            yl_rip[i] += dt * 1.4f;
        }
    }
    if (yl_st[YL_BUND] > 0.02f) {               /* PSALTERY: the band round the bundle */
        f32 a = yl_st[YL_BUND];
        g_mode(G_PAINT); g_rect(106.0f, 208.0f, 28.0f, 7.0f, 0.12f); g_mode(G_MAX);
        g_line(106.0f, 208.0f, 134.0f, 208.0f, 1.2f, 0.9f * a); g_line(106.0f, 215.0f, 134.0f, 215.0f, 1.2f, 0.9f * a);
        g_line(134.0f, 211.5f, 142.0f, 206.0f, 1.0f, 0.8f * a); g_line(134.0f, 211.5f, 141.0f, 217.0f, 1.0f, 0.8f * a);
    }
#undef TBX
#undef TBY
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
static const f32 HSS[8][HS_NS] = {
    /*           cell   rad    sheen scan  etch  defect probe wind  tilt  night stack fab   nood  cx      cy */
    /* CHIP: big dies, the wafer held up to look at */
    /* CHIP   */ {8.0f,  1.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 120.0f, 122.0f},
    /* CLEAN: in the clean room it lies flat in the tool, light sliding over it */
    /* CLEAN  */ {0.0f,  1.0f,  2.5f, 0.0f, 0.0f, 0.0f, 0.0f, -0.6f, 0.65f, 0.0f, 0.0f, 0.0f, 0.0f, 120.0f, 122.0f},
    /* WAFER: twelve of them stacked in their cassette, edge on, one lit per note */
    /* WAFER  */ {0.0f,  1.0f,  0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 120.0f, 122.0f},
    /* LASER: tipped back under the scanner */
    /* LASER  */ {0.0f,  0.85f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.55f, 0.0f, 0.0f, 0.0f, 0.0f, 120.0f, 136.0f},
    /* ETCH: so close the wafer runs off every edge, rings going out across it */
    /* ETCH   */ {0.0f,  1.85f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 120.0f, 132.0f},
    /* DEFECT: under the microscope: a handful of dies fill the frame, a bad one flickering */
    /* DEFECT */ {58.0f, 1.9f,  0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 120.0f, 120.0f},
    /* PROBE: the fab, big, every floor lit for the night shift; the wafer a moon over it */
    /* PROBE  */ {4.0f,  0.36f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 186.0f, 46.0f},
    /* WIND: the 九降風: rack after rack of rice noodles blowing out sideways, the wafer a sun over them */
    /* WIND   */ {0.0f,  0.3f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 50.0f, 40.0f},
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
        g_line(x, y, x + len, y - 1.5f * sin_turns(t * 0.2f + h), 1.0f, 0.2f * sat(1.0f + 0.5f * hs_st[HS_WIND]));
    }
    g_line(0.0f, 234.0f, 240.0f, 234.0f, 1.0f, 0.35f);
    g_line(14.0f, 234.0f, 14.0f, 214.0f, 1.0f, 0.4f); g_line(14.0f, 214.0f, 226.0f, 214.0f, 1.2f, 0.5f); g_line(226.0f, 214.0f, 226.0f, 234.0f, 1.0f, 0.4f);
    for (i = 0; i < 20; i++) g_line(20.0f + (f32)i * 10.6f, 218.0f, 20.0f + (f32)i * 10.6f, 232.0f, 1.0f, 0.1f + 0.3f * hc_gl[i % 12]);
    g_line(30.0f, 214.0f, 30.0f, 206.0f, 1.0f, 0.4f); g_line(30.0f, 206.0f, 70.0f, 206.0f, 1.0f, 0.4f); g_line(70.0f, 206.0f, 70.0f, 214.0f, 1.0f, 0.4f);

    if (hs_st[HS_NIGHT] > 0.02f) {   /* PROBE: the fab runs all night */
        tw_stars(30, 760U, 200.0f, t, 0.5f * hs_st[HS_NIGHT]);
        for (i = 0; i < 20; i++) { g_mode(G_PAINT); g_rect(17.0f + (f32)i * 10.6f, 219.0f, 6.0f, 12.0f, hs_st[HS_NIGHT] * (0.35f + 0.25f * sin_turns(t * 0.2f + (f32)i * 0.37f))); g_mode(G_MAX); }
        g_glow(120.0f, 224.0f, 110.0f, 0.12f * hs_st[HS_NIGHT]);
    }
    if (hs_st[HS_FAB] > 0.02f) {         /* PROBE: the fab itself, big, floor on floor lit, the tester's light running along */
        f32 fq = hs_st[HS_FAB], top = 96.0f;
        int r, k;
        g_mode(G_PAINT); g_rect(10.0f, top, 220.0f, 234.0f - top, 0.03f * fq); g_mode(G_MAX);
        g_line(10.0f, top, 230.0f, top, 1.6f, 0.8f * fq); g_line(10.0f, top, 10.0f, 234.0f, 1.4f, 0.7f * fq); g_line(230.0f, top, 230.0f, 234.0f, 1.4f, 0.7f * fq);
        g_line(60.0f, top, 60.0f, top - 16.0f, 1.2f, 0.6f * fq); g_line(60.0f, top - 16.0f, 120.0f, top - 16.0f, 1.2f, 0.6f * fq); g_line(120.0f, top - 16.0f, 120.0f, top, 1.2f, 0.6f * fq);
        for (k = 0; k < 3; k++) { f32 x = 150.0f + (f32)k * 18.0f; g_line(x, top, x, top - 26.0f, 3.0f, 0.5f * fq); g_ring(x, top - 30.0f - 6.0f * fractf(t * 0.3f + (f32)k * 0.3f), 2.0f + 3.0f * fractf(t * 0.3f + (f32)k * 0.3f), 1.0f, 0.4f * fq * (1.0f - fractf(t * 0.3f + (f32)k * 0.3f))); }
        for (r = 0; r < 6; r++)
            for (k = 0; k < 12; k++) {
                f32 x = 18.0f + (f32)k * 17.6f, y = top + 10.0f + (f32)r * 21.0f, run = sat(1.0f - absf(fractf(t * 0.18f + (f32)r * 0.13f) * 14.0f - 1.0f - (f32)k) * 0.7f);
                f32 a = fq * minf(1.0f, 0.12f + 0.25f * twh(780U + (uint32_t)(r * 12 + k)) * (0.6f + 0.4f * sin_turns(t * 0.1f + (f32)(r + k) * 0.37f)) + 0.85f * hc_gl[k] + 0.5f * run);
                g_mode(G_PAINT); g_rect(x, y, 11.0f, 12.0f, a); g_mode(G_MAX);
            }
    }
    if (hs_st[HS_NOOD] > 0.02f) {        /* WIND: rice noodles drying on racks in the 九降風, blown out sideways */
        f32 nq = hs_st[HS_NOOD];
        int r, k, m;
        for (r = 0; r < 3; r++) {
            f32 y = 92.0f + (f32)r * 46.0f, x0 = 8.0f + (f32)r * 10.0f;
            g_line(x0, y, 232.0f, y, 2.0f, 0.75f * nq);
            for (k = 0; k < 2; k++) g_line(x0 + 10.0f + (f32)k * 200.0f, y, x0 + 10.0f + (f32)k * 200.0f + 4.0f, y + 44.0f, 1.4f, 0.5f * nq);
            for (k = 0; k < 26; k++) {           /* each hank of noodles: fine strands, the wind bending them */
                f32 hx = x0 + 6.0f + (f32)k * 8.4f, gust = (0.55f + 0.45f * sin_turns(t * 0.21f - (f32)k * 0.04f - (f32)r * 0.1f)) * (0.6f + 0.4f * maxf(0.0f, hs_st[HS_WIND] - 2.0f)) + 0.15f * lev;
                f32 sw = 2.0f * sin_turns(t * 0.9f + (f32)k * 0.37f + (f32)r), xy[10];
                for (m = 0; m < 5; m++) { f32 u = (f32)m / 4.0f; xy[m * 2] = hx + (u * u * 26.0f * gust) + sw * u; xy[m * 2 + 1] = y + u * (34.0f - 16.0f * gust * u); }
                g_poly(xy, 5, 0, 1.1f, nq * (0.5f + 0.4f * hc_gl[k % 12]));
                xy[0] += 2.0f; for (m = 1; m < 5; m++) xy[m * 2] += 2.0f + (f32)m * 0.6f;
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
            g_mode(G_PAINT); g_rect(x, y, s, s * kt, sat(a)); g_mode(G_MAX);
            if (s > 36.0f) {                     /* DEFECT: under the microscope each die shows its wiring */
                int w;
                for (w = 1; w < 8; w++) {
                    f32 q = (f32)w / 8.0f, hh = twh((uint32_t)(ix * 7 + iy * 13 + w) * 97U);
                    g_line(x + s * 0.08f, y + s * q * kt, x + s * (0.3f + 0.6f * hh), y + s * q * kt, 0.8f, 0.25f + 0.4f * g);
                    g_line(x + s * q, y + s * 0.1f * kt, x + s * q, y + s * (0.2f + 0.5f * hh) * kt, 0.8f, 0.2f + 0.3f * g);
                }
                g_rect(x + s * 0.62f, y + s * 0.6f * kt, s * 0.26f, s * 0.26f * kt, 0.3f + 0.5f * g);
                g_line(x, y, x + s, y, 1.0f, 0.5f); g_line(x, y, x, y + s * kt, 1.0f, 0.5f);
            }
            if (g > 0.05f && s >= 9.0f) {        /* a lit chip shows what is on it */
                g_mode(G_PAINT); g_rect(x + s * 0.25f, y + s * 0.25f * kt, s * 0.5f, s * 0.5f * kt, sat(a) * 0.35f); g_mode(G_MAX);
            }
        }
    g_ellipse(cx, cy, R, R * kt, 1.5f, 0.6f + 0.4f * sat(absf(hc_kick) * 0.3f));
    g_mode(G_PAINT); g_disc(cx, cy + R * kt + 1.0f, 3.2f, 0.0f); g_mode(G_MAX);                /* the notch */
    g_arc(cx, cy + R * kt + 1.0f, 3.2f, 0.5f, 1.0f, 1.2f, 0.7f);
    /* the scan line going down it; the snare is a flash of the whole line */
    sy = cy - R * kt + 2.0f * R * kt * hc_scan;
    {
        f32 dy2 = (sy - cy) / kt, hw = sqrtfx(maxf(0.0f, R * R - dy2 * dy2));
        g_line(cx - hw, sy, cx + hw, sy, 1.0f + 1.0f * hs_st[HS_SCAN], minf(1.0f, 0.25f + 0.7f * hc_flash + 0.6f * hs_st[HS_SCAN]));
        g_glow(cx, sy, hw * 0.9f, 0.25f * hc_flash + 0.2f * hs_st[HS_SCAN]);
        if (hs_st[HS_SCAN] > 0.02f) {    /* LASER: the scanner head above, throwing its fan of light down onto the line */
            f32 hx = cx + 60.0f * sin_turns(t * 0.13f), hq = hs_st[HS_SCAN];
            g_mode(G_PAINT); g_rect(hx - 22.0f, 6.0f, 44.0f, 16.0f, 0.12f * hq); g_mode(G_MAX);
            g_line(hx - 22.0f, 6.0f, hx + 22.0f, 6.0f, 1.2f, 0.7f * hq); g_line(hx - 22.0f, 22.0f, hx + 22.0f, 22.0f, 1.2f, 0.7f * hq);
            g_line(hx - 22.0f, 6.0f, hx - 22.0f, 22.0f, 1.2f, 0.7f * hq); g_line(hx + 22.0f, 6.0f, hx + 22.0f, 22.0f, 1.2f, 0.7f * hq);
            { f32 q[6] = {hx - 3.0f, 22.0f, cx - hw, sy, cx + hw, sy}; g_fillv(q, 3, 22.0f, 0.35f * hq, sy, 0.08f * hq); }
            g_line(hx, 22.0f, cx - hw, sy, 1.0f, 0.6f * hq); g_line(hx, 22.0f, cx + hw, sy, 1.0f, 0.6f * hq);
        }
    }
    for (i = 0; i < 3; i++)
        if (hc_ring[i] < 1.0f) {
            g_ring(cx, cy, R + 4.0f + 90.0f * ease_out(hc_ring[i]), 1.5f, 0.8f * (1.0f - hc_ring[i]));
            hc_ring[i] += dt / (0.5f + 1.4f * decay);
        }
    /* the arm that holds it: nods with every hit */
    if (cy - R * kt > 26.0f) { g_line(cx, cy - R * kt - 2.0f, cx, 20.0f + hc_arm * 2.0f, 2.0f, 0.4f);
    g_line(cx - 16.0f, 20.0f + hc_arm * 2.0f, cx + 16.0f, 20.0f + hc_arm * 2.0f, 2.0f, 0.5f); }
    if (kt > 0.9f) g_arc(cx, cy, R + 6.0f, 0.62f, 0.88f, 1.5f, 0.45f * (kt - 0.9f) * 10.0f);
    g_dim(1.0f);
    }
    if (hs_st[HS_STACK] > 0.02f) {       /* WAFER: twelve wafers in their cassette, edge on, one per drum */
        f32 sq = hs_st[HS_STACK];
        g_line(40.0f, 34.0f, 40.0f, 214.0f, 1.6f, 0.6f * sq); g_line(200.0f, 34.0f, 200.0f, 214.0f, 1.6f, 0.6f * sq);
        g_line(40.0f, 214.0f, 200.0f, 214.0f, 1.6f, 0.6f * sq); g_line(78.0f, 26.0f, 162.0f, 26.0f, 2.4f, 0.6f * sq);
        g_line(78.0f, 26.0f, 78.0f, 34.0f, 1.4f, 0.5f * sq); g_line(162.0f, 26.0f, 162.0f, 34.0f, 1.4f, 0.5f * sq); g_line(40.0f, 34.0f, 200.0f, 34.0f, 1.2f, 0.5f * sq);
        for (i = 0; i < 12; i++) {
            f32 y = 48.0f + (f32)i * 14.5f + hc_hop[i] * 0.3f, g = hc_gl[i], sh = sat(1.0f - absf(fractf(hc_sheen) * 14.0f - 1.0f - (f32)i) * 0.6f) * 0.3f, slide = 22.0f * g;
            g_mode(G_PAINT); g_ellipse(120.0f + slide, y, 72.0f, 5.5f, 0.0f, (0.06f + 0.6f * g + sh) * sq); g_mode(G_MAX);
            g_ellipse(120.0f + slide, y, 72.0f, 5.5f, 1.1f, (0.55f + 0.45f * g) * sq);
            g_line(42.0f, y + 2.0f, 50.0f, y + 2.0f, 1.0f, 0.4f * sq); g_line(190.0f, y + 2.0f, 198.0f, y + 2.0f, 1.0f, 0.4f * sq);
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
static const f32 ALS[8][AL_NS] = {
    /*           lift   size  suna  rays  stars cloudy cloudr cspd  sway  ring  giant train  sx    fog   petal band  treea zig   forest swirl */
    /* MIST: the fog comes up the valley and swallows the forest; the sun is a pale coin */
    /* MIST   */ { 0.15f, 0.8f, 0.3f, 0.0f, 0.0f, -70.0f, 1.45f, 0.35f, 0.6f, 0.6f, 0.0f, 0.0f, 150.0f, 1.0f, 0.0f, 0.0f, 0.55f, 0.0f, 0.0f, 0.0f},
    /* CLOUDSEA: high above a flat white sea, the far ranges are islands */
    /* CLOUD  */ { 0.35f, 0.85f,1.0f, 0.8f, 0.3f, -24.0f, 1.0f, 0.7f, 0.8f, 1.0f, 0.0f, 0.0f, 96.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f},
    /* TRAIN: the forest railway's famous zigzag: the little train climbs the switchbacks, forward, back, forward */
    /* TRAIN  */ { 0.45f, 0.6f, 0.8f, 0.5f, 0.2f, 70.0f, 0.85f, 1.0f, 0.8f, 1.0f, 0.0f, 0.0f, 196.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f},
    /* LEAF: cherry season: the petals go round and round the sun in a great slow whirl */
    /* LEAF   */ { 0.25f, 0.9f, 0.9f, 0.3f, 0.0f, 24.0f, 0.8f, 1.2f, 2.0f, 1.0f, 0.0f, 0.0f, 120.0f, 0.0f, 0.0f, 0.0f, 0.8f, 0.0f, 0.0f, 1.0f},
    /* BELL: the forest: a whole row of the old red cypresses, tall and short, the sun low between them */
    /* BELL   */ {-0.2f, 0.9f, 0.8f, 0.2f, 0.4f, 40.0f, 1.0f, 0.5f, 0.6f, 1.8f, 0.0f, 0.0f, 126.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f},
    /* BIRDS: sunset, the sun drops to the west and the sky goes in bands */
    /* BIRDS  */ {-0.05f, 1.25f,1.0f, 0.5f, 0.5f, 4.0f, 0.7f, 1.4f, 1.3f, 1.0f, 0.0f, 0.0f, 204.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f},
    /* SUNRISE: it breaks right over Yushan's peak, rays everywhere */
    /* SUNRISE*/ { 0.05f, 1.45f,1.0f, 2.0f, 0.1f, 8.0f, 1.0f, 1.0f, 1.0f, 1.3f, 0.0f, 0.0f, 126.0f, 0.0f, 0.0f, 0.35f, 1.0f, 0.0f, 0.0f, 0.0f},
    /* GIANT: the old sacred tree stands over everything */
    /* GIANT  */ { 0.3f, 0.7f, 0.8f, 0.7f, 0.6f, 10.0f, 1.0f, 0.8f, 0.5f, 1.0f, 1.0f, 0.0f, 176.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f},
};
static f32 al_st[AL_NS];
static SMALL void al_cypress(f32 x, f32 top, f32 base, f32 lean, f32 a, f32 wide)
{
    f32 y;
    int j = 0;
    g_line(x, base, x + lean, top, 2.2f * wide, a);
    for (y = top + 6.0f; y < base - 8.0f; y += 9.0f, j++) {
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
        for (i = 0; i < 18; i++) { f32 u = (f32)i / 18.0f; g_line(0.0f, 138.0f - (f32)i * 4.5f, 240.0f, 138.0f - (f32)i * 4.5f, 4.6f, al_st[AL_BAND] * 0.32f * (1.0f - u) * (1.0f - u)); }
    tw_stars(6 + (int)(shim * 44.0f), 4001U, 118.0f, t * (1.0f + 3.0f * shim), minf(1.0f, 0.6f * (1.0f - 0.5f * al_sun) * al_st[AL_STARS]));
    /* the sun: its own rays turning, a long one for every note held, a ring for every note struck */
    for (i = 0; i < 18; i++) {
        f32 a = (f32)i / 18.0f + al_spin, l = r + 5.0f + (6.0f + 12.0f * al_sun) * al_st[AL_RAYS] * (0.6f + 0.4f * sin_turns(al_spin * 3.0f + (f32)i * 0.31f));
        g_line(sx + cos_turns(a) * (r + 3.0f), sy + sin_turns(a) * (r + 3.0f), sx + cos_turns(a) * l, sy + sin_turns(a) * l, 1.0f, 0.4f * al_st[AL_SUNA]);
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].env > 0.02f) {
            f32 a = -0.03f - 0.44f * tw_pf(vis->v[i].pitch), e = sat(vis->v[i].env), l = 60.0f + 150.0f * e;
            g_beam(sx + cos_turns(a) * r, sy + sin_turns(a) * r, sx + cos_turns(a) * l, sy + sin_turns(a) * l, 2.0f, 13.0f, 0.55f * e, 0.0f, 0.0f);
        }
    for (i = 0; i < 4; i++)
        if (al_ring[i] < 1.0f) { g_ring(sx, sy, r + 4.0f + 110.0f * al_st[AL_RING] * ease_out(al_ring[i]), 1.2f, 0.7f * (1.0f - al_ring[i])); al_ring[i] += dt * 0.6f / al_st[AL_RING]; }
    g_glow(sx, sy, r * 3.2f, (0.3f + 0.4f * lev) * al_st[AL_SUNA]);
    g_mode(G_PAINT); g_disc(sx, sy, r, (0.72f + 0.28f * lev) * al_st[AL_SUNA]); g_mode(G_MAX);
    g_ring(sx, sy, r, 1.2f, al_st[AL_SUNA]);
    /* Yushan and the far ranges */
    tw_land(FAR, 10, 240.0f, 0.03f);
    g_poly(FAR, 10, 0, 1.2f, 0.5f);
    /* the sea of cloud: rows of it, each going its own speed, sagging in the middle with GRAVITY */
    for (row = 0; row < 5; row++) {
        f32 fr = (f32)row, R = (15.0f + 4.0f * fr) * al_st[AL_CR], W = R * 1.5f, y0 = 166.0f + fr * 13.0f + al_st[AL_CY] * (1.0f - 0.15f * fr), sc = fractf(al_cl * (0.02f + 0.012f * fr) + fr * 0.37f) * W, shade = 0.03f + 0.016f * fr;
        int b, nb = (int)(260.0f / W) + 3;
        for (b = 0; b < nb; b++) {
            f32 cx = (f32)b * W - sc - W, q = (cx - 120.0f) * (1.0f / 70.0f), dip = al_grav * 26.0f / (1.0f + q * q);
            f32 rr = R * (0.8f + 0.4f * twh(4100U + (uint32_t)(b + row * 31)));
            f32 y = y0 + dip + 1.5f * sin_turns(t * 0.05f + (f32)b * 0.21f + fr * 0.3f);
            g_mode(G_PAINT); g_disc(cx, y, rr, shade); g_rect(cx - rr, y, rr * 2.0f, 240.0f - y, shade); g_mode(G_MAX);
            g_arc(cx, y, rr, 0.54f, 0.96f, 1.1f, 0.3f + 0.1f * fr + 0.25f * shim * twh((uint32_t)(t * 5.0f) + (uint32_t)(b * 7 + row)));
        }
    }
    /* our side: the ridge, the railway along it, the red cypresses either side */
    g_dim(1.0f - 0.85f * al_st[AL_ZIG]);
    tw_land(FG, 5, 240.0f, 0.02f);
    g_poly(FG, 5, 0, 1.4f, 0.6f);
    for (i = 0; i < 16; i++) { f32 x = 4.0f + (f32)i * 15.5f, y = tw_ridge(FG, 5, x); g_line(x, y - 1.0f, x, y - 3.5f, 1.0f, 0.4f); }
    if (al_train) {
        int c;
        al_trx -= dt * 26.0f;
        if (al_trx < -70.0f) al_train = 0;
        for (c = 0; c < 3; c++) {
            f32 x = al_trx + (f32)c * 19.0f, y = tw_ridge(FG, 5, x + 7.0f) - 4.5f;
            g_mode(G_PAINT); g_rect(x, y - 8.0f, 16.0f, 8.0f, c == 0 ? 0.7f : 0.3f); g_mode(G_MAX);
            g_line(x, y - 8.0f, x + 16.0f, y - 8.0f, 1.2f, 0.95f);
            g_disc(x + 3.5f, y + 1.0f, 2.0f, 0.95f); g_disc(x + 12.5f, y + 1.0f, 2.0f, 0.95f);
            if (c == 0) {
                f32 p;
                g_line(x + 3.0f, y - 8.0f, x + 3.0f, y - 13.0f, 2.2f, 0.95f);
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
        al_cypress(lerpf(26.0f, 40.0f, g), lerpf(58.0f, 6.0f, g), 244.0f, (2.0f * sin_turns(t * 0.06f) + (sw - 1.0f) * 1.4f * gust) * lerpf(1.0f, 0.4f, g), 0.85f * ta, lerpf(1.0f, 1.8f, g));
        al_cypress(216.0f, lerpf(96.0f, 120.0f, g), 244.0f, -1.5f * sin_turns(t * 0.07f + 0.3f) + (sw - 1.0f) * 1.8f * gust, 0.8f * ta, lerpf(1.0f, 0.8f, g));
    }
    g_dim(1.0f);
    if (al_st[AL_FOREST] > 0.02f) {     /* BELL: a whole row of the old cypresses, tall and short */
        f32 fq = al_st[AL_FOREST];
        for (i = 0; i < 8; i++) {
            f32 h = twh(4300U + (uint32_t)i), x = 14.0f + (f32)i * 30.0f + 6.0f * h, top = 34.0f + 90.0f * twh(4310U + (uint32_t)i) * (i == 3 || i == 4 ? 0.0f : 1.0f) + (i == 3 || i == 4 ? 70.0f : 0.0f);
            al_cypress(x, top, 244.0f, 1.5f * sin_turns(t * (0.05f + 0.02f * h) + h * 3.0f) * al_st[AL_SWAY], 0.75f * fq * (0.7f + 0.3f * h), 0.75f + 0.4f * h);
        }
    }
    if (al_st[AL_ZIG] > 0.02f) {         /* TRAIN: the zigzag: four legs up the mountainside, the train reversing at each end */
        static const f32 ZZ[] = {-10.0f, 228.0f, 206.0f, 200.0f, 30.0f, 168.0f, 214.0f, 136.0f, 46.0f, 106.0f, 250.0f, 84.0f};
        f32 zq = al_st[AL_ZIG], L[6], tot = 0.0f, pos;
        int k, c;
        for (k = 0; k < 5; k++) { f32 dx = ZZ[k * 2 + 2] - ZZ[k * 2], dy = ZZ[k * 2 + 3] - ZZ[k * 2 + 1]; L[k] = sqrtfx(dx * dx + dy * dy); tot += L[k]; }
        for (k = 0; k < 5; k++) {
            f32 x0 = ZZ[k * 2], y0 = ZZ[k * 2 + 1], x1 = ZZ[k * 2 + 2], y1 = ZZ[k * 2 + 3], nx = -(y1 - y0) / L[k], ny = (x1 - x0) / L[k];
            int m, nt = (int)(L[k] / 9.0f);
            g_line(x0 - nx * 2.5f, y0 - ny * 2.5f, x1 - nx * 2.5f, y1 - ny * 2.5f, 1.0f, 0.7f * zq); g_line(x0 + nx * 2.5f, y0 + ny * 2.5f, x1 + nx * 2.5f, y1 + ny * 2.5f, 1.0f, 0.7f * zq);
            for (m = 0; m < nt; m++) { f32 u = ((f32)m + 0.5f) / (f32)nt, x = lerpf(x0, x1, u), y = lerpf(y0, y1, u); g_line(x - nx * 4.0f, y - ny * 4.0f, x + nx * 4.0f, y + ny * 4.0f, 1.0f, 0.3f * zq); }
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
                g_mode(G_PAINT); g_fill(q, 4, (c == 2 ? 0.7f : 0.3f) * zq); g_mode(G_MAX); g_poly(q, 4, 1, 1.2f, 0.95f * zq);
                g_disc(x - dx * 4.5f, y - dy * 4.5f, 2.0f, zq); g_disc(x + dx * 4.5f, y + dy * 4.5f, 2.0f, zq);
                if (c == 2) {                    /* the engine's stack, and its smoke going straight up */
                    f32 p2;
                    g_line(x + nx * 10.0f, y + ny * 10.0f, x + nx * 15.0f, y + ny * 15.0f, 2.2f, zq);
                    for (p2 = 0.0f; p2 < 3.0f; p2 += 1.0f) { f32 u = fractf(t * 0.9f + p2 / 3.0f); g_ring(x + nx * 15.0f + 4.0f * u, y + ny * 15.0f - 18.0f * u, 2.0f + 5.0f * u, 1.0f, 0.7f * (1.0f - u) * zq); }
                } else { g_disc(x + nx * 5.0f - dx * 3.0f, y + ny * 5.0f - dy * 3.0f, 1.0f, zq); g_disc(x + nx * 5.0f + dx * 3.0f, y + ny * 5.0f + dy * 3.0f, 1.0f, zq); }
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
            g_glow(x, y, 70.0f, 0.16f * al_st[AL_FOG]); g_glow(x - 120.0f, y + 10.0f, 60.0f, 0.12f * al_st[AL_FOG]);
            g_arc(x, y + 8.0f, 40.0f, 0.55f, 0.95f, 1.0f, 0.18f * al_st[AL_FOG]);
        }
    al_pt += dt * al_st[AL_PETAL] * (7.0f + 8.0f * lev);   /* LEAF: cherry petals off the trees, carried by the wind */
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
static int lq_bi, lq_hi;

static void lq_bub(f32 x, f32 y, f32 r, uint32_t *rng)
{
    LqB *b = &lqb[lq_bi];
    lq_bi = (lq_bi + 1) % LQB;
    b->x = x; b->y = y; b->r = r; b->ph = rng_f(rng); b->live = 1;
}

/* LIUQIU's eight sounds are eight different dives round the same island: where the camera sits (above, at, under, far
 * under the surface), how big the turtle is in frame, how bright the water, how tall the reef, how many fish. */
enum { LQ_WL, LQ_CHOP, LQ_LIGHT, LQ_CORAL, LQ_FISH, LQ_FSPD, LQ_SWAY, LQ_TY, LQ_TSPD, LQ_BUB, LQ_SUN, LQ_SCHOOL, LQ_SX, LQ_SY,
       LQ_SLANT, LQ_VORT, LQ_PLANK, LQ_TS, LQ_TX, LQ_SAND, LQ_WATER, LQ_SKY, LQ_RS, LQ_RX, LQ_SUNR, LQ_ROAD, LQ_NT, LQ_CARRY, LQ_BOUT, LQ_SIL, LQ_NS };
static const f32 LQS[8][LQ_NS] = {
/*             wl      chop  light coral fish  fspd sway  ty      tspd bub   sun   school sx      sy     slant  vort plank  ts    tx      sand    water  sky   rs    rx      sunr  road  nt    carry bout */
/* LAGOON: the shallows. Bright water, sand close under her, she grazes small on the bottom */
/* LAGOON  */ { 34.0f, 0.4f, 2.2f, 0.7f, 5.0f, 0.8f, 0.6f, 156.0f, 0.7f, 0.0f, 1.2f, 0.0f, 120.0f, 10.0f,  0.0f, 0.0f, 0.0f, 0.62f, 120.0f, 182.0f, 0.20f, 0.10f, 0.0f, 186.0f,  7.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
/* CORAL: right down in the reef, the coral towers up to the surface, she is far off between it */
/* CORAL   */ { 22.0f, 0.6f, 0.9f, 3.4f, 12.0f, 1.0f, 1.4f, 84.0f, 0.5f, 0.1f, 0.8f, 0.0f,  60.0f, 10.0f, 26.0f, 0.0f, 0.0f, 0.42f, 130.0f, 236.0f, 0.06f, 0.00f, 0.0f, 186.0f,  6.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
/* CURRENT: the whole school wheels round her */
/* CURRENT */ { 44.0f, 1.5f, 0.8f, 0.6f, 30.0f, 2.6f, 3.0f, 136.0f, 0.15f, 0.0f, 1.0f, 0.0f,  52.0f, 10.0f, 40.0f, 1.0f, 0.0f, 0.95f, 120.0f, 232.0f, 0.05f, 0.00f, 0.0f, 186.0f,  6.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
/* TURTLE: she swims right up to you and fills the frame */
/* TURTLE  */ { 30.0f, 0.6f, 1.2f, 0.4f, 0.0f, 1.0f, 0.8f, 138.0f, 0.5f, 0.0f, 1.0f, 0.0f,  90.0f, 10.0f, 10.0f, 0.0f, 0.0f, 2.10f, 120.0f, 250.0f, 0.08f, 0.00f, 0.0f, 186.0f,  6.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
/* SURF: a whole family of turtles riding one long swell across the screen, big to small */
/* SURF    */ { 26.0f, 1.0f, 0.8f, 0.5f, 0.0f, 1.3f, 1.6f, 130.0f, 0.6f, 0.0f, 0.9f, 0.0f,  40.0f, 10.0f, 30.0f, 0.0f, 0.0f, 0.00f, 120.0f, 236.0f, 0.06f, 0.00f, 0.0f, 186.0f,  6.0f, 0.0f, 6.0f, 0.0f, 0.0f, 0.0f},
/* SPRAY: she swims with Vase Rock on her back, its grass waving, spray coming off its top */
/* SPRAY   */ { 30.0f, 0.6f, 1.2f, 0.6f, 3.0f, 1.0f, 1.0f, 158.0f, 0.5f, 0.0f, 1.0f, 0.0f,  60.0f, 10.0f, 10.0f, 0.0f, 0.0f, 1.25f, 120.0f, 236.0f, 0.08f, 0.00f, 0.0f, 186.0f,  6.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f},
/* BUBBLE: her bubbles gather into the outline of one huge turtle round her */
/* BUBBLE  */ { 24.0f, 0.6f, 0.4f, 0.5f, 0.0f, 0.6f, 0.6f, 132.0f, 0.25f, 0.0f, 0.8f, 0.0f,  70.0f, 10.0f,  0.0f, 0.0f, 0.0f, 0.45f, 120.0f, 240.0f, 0.04f, 0.00f, 0.0f, 186.0f,  5.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f},
/* TRENCH: from far below, looking up: she passes over you, a huge dark shape against the bright surface */
/* TRENCH  */ {-70.0f, 0.6f, 1.6f, 0.0f, 4.0f, 0.6f, 0.5f, 64.0f, 0.4f, 0.0f, 0.0f, 0.0f,  52.0f, 30.0f,  0.0f, 0.0f, 0.0f, 2.40f, 120.0f, 290.0f, 0.34f, 0.00f, 0.0f, 186.0f,  6.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},
};
static f32 lq_st[LQ_NS], lq_bt, lq_fc, lq_ct;

/* the turtle at any size: s = 1 is 66 px nose to tail */
static void lq_turtle(f32 cx, f32 cy, f32 d, f32 fl, f32 s)
{
    f32 p[8];
    int i;
#define Q(v) ((v) * s)
    p[0] = cx + d * Q(8.0f); p[1] = cy - Q(10.0f); p[2] = cx + d * Q(20.0f); p[3] = cy - Q(9.0f); p[4] = cx + d * Q(19.0f - fl * 3.0f); p[5] = cy - Q(22.0f + fl * 7.0f); p[6] = cx + d * Q(6.0f - fl * 6.0f); p[7] = cy - Q(33.0f + fl * 9.0f);
    g_mode(G_PAINT); g_fill(p, 4, 0.2f); g_mode(G_MAX); g_poly(p, 4, 1, maxf(0.8f, Q(1.0f)), 0.5f);
    g_line(cx - d * Q(22.0f), cy - Q(6.0f), cx - d * Q(33.0f), cy - Q(11.0f + fl * 3.0f), maxf(1.0f, Q(3.0f)), 0.5f);
    g_line(cx - d * Q(25.0f), cy + Q(1.0f), cx - d * Q(33.0f), cy + Q(3.0f), maxf(0.8f, Q(1.6f)), 0.8f);
    g_line(cx + d * Q(22.0f), cy - Q(1.0f), cx + d * Q(30.0f), cy - Q(3.0f), maxf(1.2f, Q(6.0f)), 0.75f);
    g_mode(G_PAINT); g_ellipse(cx + d * Q(33.0f), cy - Q(4.0f), Q(7.5f), Q(5.5f), 0.0f, 0.5f); g_ellipse(cx, cy, Q(27.0f), Q(17.0f), 0.0f, 0.13f); g_mode(G_MAX);
    g_ellipse(cx + d * Q(33.0f), cy - Q(4.0f), Q(7.5f), Q(5.5f), maxf(0.8f, Q(1.2f)), 1.0f);
    g_mode(G_PAINT); g_disc(cx + d * Q(35.5f), cy - Q(5.5f), maxf(0.5f, Q(1.4f)), 0.0f); g_mode(G_MAX);
    if (s > 1.4f) g_disc(cx + d * Q(35.8f), cy - Q(5.8f), Q(0.45f), 0.9f);        /* close up: the shine in her eye */
    g_line(cx + d * Q(37.0f), cy - Q(1.5f), cx + d * Q(40.0f), cy - Q(2.2f), maxf(0.7f, Q(0.9f)), 0.9f);
    g_ellipse(cx, cy, Q(27.0f), Q(17.0f), maxf(1.0f, Q(1.6f)), 1.0f);
    g_ellipse(cx, cy - Q(1.0f), Q(17.0f), Q(9.5f), maxf(0.7f, Q(1.0f)), 0.5f);
    for (i = 0; i < 8; i++) {
        f32 a = ((f32)i + 0.5f) / 8.0f;
        g_line(cx + cos_turns(a) * Q(17.0f), cy - Q(1.0f) + sin_turns(a) * Q(9.5f), cx + cos_turns(a) * Q(26.0f), cy + sin_turns(a) * Q(16.2f), maxf(0.7f, Q(1.0f)), 0.45f);
    }
    g_line(cx - Q(9.0f), cy - Q(1.0f), cx + Q(9.0f), cy - Q(1.0f), maxf(0.7f, Q(1.0f)), 0.4f);
    g_line(cx - Q(4.5f), cy - Q(9.0f), cx - Q(4.5f), cy + Q(7.0f), maxf(0.7f, Q(1.0f)), 0.3f); g_line(cx + Q(4.5f), cy - Q(9.0f), cx + Q(4.5f), cy + Q(7.0f), maxf(0.7f, Q(1.0f)), 0.3f);
    if (s > 1.4f)                                   /* close up: the plates on her head */
        for (i = 0; i < 3; i++) g_line(cx + d * Q(30.0f + (f32)i * 2.5f), cy - Q(8.0f), cx + d * Q(31.0f + (f32)i * 2.5f), cy - Q(1.5f), Q(0.5f), 0.4f);
    p[0] = cx + d * Q(8.0f); p[1] = cy + Q(11.0f); p[2] = cx + d * Q(22.0f); p[3] = cy + Q(8.0f); p[4] = cx + d * Q(21.0f - fl * 4.0f); p[5] = cy + Q(24.0f + fl * 8.0f); p[6] = cx + d * Q(4.0f - fl * 8.0f); p[7] = cy + Q(38.0f + fl * 10.0f);
    g_mode(G_PAINT); g_fill(p, 4, 0.55f); g_mode(G_MAX); g_poly(p, 4, 1, maxf(0.9f, Q(1.3f)), 1.0f);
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
    wl = lq_st[LQ_WL] + surge * 15.0f * sin_turns(t * 0.075f);
    chop = (1.0f + 7.0f * drift) * lq_st[LQ_CHOP];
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
        f32 q[8] = {0.0f, 0.0f, 240.0f, 0.0f, 240.0f, wl, 0.0f, wl};
        g_fillv(q, 4, 0.0f, lq_st[LQ_SKY] * 0.25f, wl, lq_st[LQ_SKY]);
    }
    {
        f32 top = maxf(0.0f, wl + 2.0f), q[8] = {0.0f, top, 240.0f, top, 240.0f, 240.0f, 0.0f, 240.0f};
        f32 w = lq_st[LQ_WATER] * (0.75f + 0.25f * glow);
        if (w > 0.004f) g_fillv(q, 4, top, w, 240.0f, w * (wl < 0.0f ? 0.05f : 0.35f));
    }
    /* above the water: the sun, Vase Rock, the shore */
    if (wl > 4.0f) {
        f32 sx = lq_st[LQ_SX], sy = minf(lq_st[LQ_SY] - 12.0f * glow, wl - 2.0f), sr = lq_st[LQ_SUNR] + 4.0f * glow;
        g_glow(sx, sy, (30.0f + 20.0f * glow + sr * 2.0f) * (0.7f + 0.3f * lq_st[LQ_SUN]), minf(1.0f, (0.2f + 0.4f * glow) * lq_st[LQ_SUN]));
        g_disc(sx, sy, sr, minf(1.0f, 0.85f * lq_st[LQ_SUN]));
        if (lq_st[LQ_ROAD] > 0.01f)          /* SPRAY: the sun's road on the water */
            for (j = 0; j < 9; j++) {
                f32 y = wl + 4.0f + (f32)j * (f32)j * 1.4f, hw = (sr * 0.9f) * (1.0f - (f32)j * 0.07f) * (0.7f + 0.3f * sin_turns(t * 0.4f + (f32)j * 0.31f));
                if (y < 236.0f) g_line(sx - hw, y, sx + hw, y, 1.4f, lq_st[LQ_ROAD] * (0.75f - (f32)j * 0.06f));
            }
    }
    if (wl > 30.0f && lq_st[LQ_RS] > 0.3f) {   /* Vase Rock: a mushroom of coral rock with a head of grass */
        static const f32 VR[] = {168, 80, 171, 62, 164, 50, 162, 38, 170, 30, 186, 27, 200, 31, 205, 40, 200, 52, 192, 62, 194, 80};
        static const f32 SH[] = {206, 80, 216, 66, 230, 60, 242, 58};
        f32 rs = lq_st[LQ_RS], rx = lq_st[LQ_RX], ry = wl + 6.0f, v[22], sh[8];
        for (j = 0; j < 11; j++) { v[j * 2] = rx + (VR[j * 2] - 186.0f) * rs; v[j * 2 + 1] = ry + (VR[j * 2 + 1] - 80.0f) * rs; }
        for (j = 0; j < 4; j++) { sh[j * 2] = rx + (SH[j * 2] - 186.0f) * rs; sh[j * 2 + 1] = ry + (SH[j * 2 + 1] - 80.0f) * rs; }
        g_mode(G_PAINT); g_rect(rx - 16.0f * rs, ry - 30.0f * rs, 23.0f * rs, 30.0f * rs, 0.05f); g_rect(rx - 23.0f * rs, ry - 50.0f * rs, 41.0f * rs, 22.0f * rs, 0.05f); g_mode(G_MAX);
        g_poly(v, 11, 0, 1.0f + 0.4f * rs, 0.8f * minf(1.0f, 0.4f + 0.6f * lq_st[LQ_SUN]));
        for (i = 0; i < 6; i++) {
            f32 x = rx + (-19.0f + (f32)i * 6.5f) * rs, y = ry - 51.0f * rs, sw = 1.5f * rs * sin_turns(t * 0.15f + (f32)i * 0.2f);
            g_line(x, y, x + sw - 2.0f * rs, y - 7.0f * rs, 1.0f, 0.7f); g_line(x, y, x + sw + 2.0f * rs, y - 8.0f * rs, 1.0f, 0.7f);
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
        g_mode(G_PAINT); g_rect(0.0f, wl + 2.0f, 240.0f, 2.0f, 0.0f); g_mode(G_MAX);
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
    for (i = 0; i < 6; i++) {                    /* the light coming down */
        f32 x = 18.0f + (f32)i * 40.0f + 8.0f * sin_turns(t * 0.04f + (f32)i * 0.3f), a = (0.05f + 0.3f * glow) * lq_st[LQ_LIGHT] * (0.6f + 0.4f * sin_turns(t * 0.11f + (f32)i * 0.37f));
        f32 y0 = maxf(wl + 2.0f, 0.0f);
        if (y0 < sb - 10.0f) g_beam(x, y0, x - 26.0f + lq_st[LQ_SLANT], y0 + 70.0f + 110.0f * glow, 5.0f, 24.0f, a, 0.0f, 0.0f);
    }
    /* the bottom: sand, coral that sways, weed */
    if (sb < 240.0f) {
        for (j = 0; j < 17; j++) { xy[j * 2] = (f32)j * 15.0f; xy[j * 2 + 1] = sb + 3.0f * sin_turns((f32)j * 0.13f) + 2.0f * sin_turns((f32)j * 0.31f); }
        g_poly(xy, 17, 0, 1.2f, 0.45f);
        if (lq_st[LQ_WATER] > 0.12f)      /* LAGOON: the sun's net wobbling on the sand */
            for (i = 0; i < 14; i++) {
                f32 h = twh(5900U + (uint32_t)i), x = 10.0f + 220.0f * h + 6.0f * sin_turns(t * 0.2f + h * 7.0f), y = sb + 6.0f + 40.0f * twh(5950U + (uint32_t)i);
                if (y < 238.0f) g_ellipse(x, y, 7.0f + 3.0f * sin_turns(t * 0.3f + h * 3.0f), 1.8f, 0.8f, 0.4f);
            }
    }
    {
        int nc = lq_st[LQ_CORAL] > 2.0f ? 9 : 6;
        for (i = 0; i < nc; i++) {
            f32 x = 16.0f + (f32)i * (252.0f / (f32)nc) + 10.0f * twh(5200U + (uint32_t)i), sw = (1.0f + 5.0f * drift) * lq_st[LQ_SWAY] * sin_turns(t * (0.13f + 0.05f * lq_st[LQ_SWAY]) + (f32)i * 0.23f), h = (16.0f + 16.0f * twh(5300U + (uint32_t)i)) * lq_st[LQ_CORAL] * (i & 2 ? 1.0f : 0.75f), b = minf(sb, 236.0f);
            f32 cw = 1.0f + 0.35f * lq_st[LQ_CORAL];
            if (h < 3.0f) continue;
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
        f32 h = twh(5400U + (uint32_t)i), ph = lq_fc * (0.035f + 0.02f * h * (1.0f - lq_st[LQ_SCHOOL])) + h * 5.0f * (1.0f - 0.9f * lq_st[LQ_SCHOOL]) + (f32)i * 0.012f * lq_st[LQ_SCHOOL];
        f32 x = 120.0f + 105.0f * sin_turns(ph), y = lerpf(maxf(wl, 0.0f) + 26.0f + (sb - maxf(wl, 0.0f) - 50.0f) * h, 124.0f + 26.0f * h, lq_st[LQ_SCHOOL]) + 8.0f * sin_turns(ph * 2.3f), dd = cos_turns(ph) > 0.0f ? 1.0f : -1.0f, fs = 1.0f;
        if (lq_st[LQ_VORT] > 0.01f) {   /* CURRENT: they wheel round her in a ring that breathes */
            f32 va = lq_ct * 0.12f + (f32)i / 30.0f + 0.03f * sin_turns(t * 0.3f + (f32)i * 0.7f), vr = 50.0f + 8.0f * twh(5450U + (uint32_t)i) + 8.0f * sin_turns(t * 0.2f + (f32)i * 0.37f);
            x = lerpf(x, lq_x + cos_turns(va) * vr * 1.35f, lq_st[LQ_VORT]); y = lerpf(y, lq_y + sin_turns(va) * vr * 0.85f, lq_st[LQ_VORT]);
            dd = lerpf(dd, -sin_turns(va) > 0.0f ? 1.0f : -1.0f, lq_st[LQ_VORT]);
            fs = 1.0f + 0.3f * lq_st[LQ_VORT];
        }
        f32 on = sat(3.0f + (f32)held * 2.0f + lq_st[LQ_FISH] - (f32)i);   /* fish come and go one by one */
        if (on <= 0.01f) continue;
        g_line(x - dd * 3.5f * fs, y, x + dd * 3.5f * fs, y, 2.4f * fs, 0.7f * on);
        g_line(x - dd * 3.5f * fs, y, x - dd * 6.5f * fs, y - 2.5f * fs, 1.0f, 0.7f * on); g_line(x - dd * 3.5f * fs, y, x - dd * 6.5f * fs, y + 2.5f * fs, 1.0f, 0.7f * on);
    }
    if (lq_st[LQ_PLANK] > 0.01f)   /* night: plankton glows where the water moves */
        for (i = 0; i < 40; i++) {
            f32 h = twh(5600U + (uint32_t)i), top = maxf(wl, 0.0f) + 10.0f, x = fractf(h * 7.0f + t * 0.004f) * 240.0f, y = top + fractf(h * 13.0f) * (220.0f - top), dx = x - lq_x, dy = y - lq_y;
            f32 near = 1.0f / (1.0f + (dx * dx + dy * dy) * (1.0f / (1600.0f * ts * ts))), tw = 0.5f + 0.5f * sin_turns(t * (0.3f + h) + h * 9.0f);
            g_disc(x, y, 1.0f + 1.4f * near, lq_st[LQ_PLANK] * (0.35f * tw + near * (0.6f + lev)));
        }
    /* the turtle */
    cx = lq_x; cy = lq_y; d = lq_dir; fl = sin_turns(lq_sw) * 0.7f + lq_str;
    for (i = 0; i < 3; i++)
        if (lq_halo[i] < 1.0f) {
            int k, nk = 1 + (int)(halo * 3.99f);
            for (k = 0; k < nk; k++) { f32 rr = (30.0f + (30.0f + 60.0f * halo) * lq_halo[i] + (f32)k * 7.0f) * (0.5f + 0.5f * ts); g_ellipse(cx, cy, rr * 1.25f, rr * 0.8f, 1.0f, 0.55f * (1.0f - lq_halo[i]) / (1.0f + (f32)k * 0.6f)); }
            lq_halo[i] += dt * 0.9f;
        }
    if (ts > 0.15f) lq_turtle(cx, cy, d, fl, ts);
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
        for (i = 0; i < 9; i++) {                    /* the light breaking round her edges, fanning down */
            f32 a = ((f32)i + 0.5f) / 9.0f * 0.5f + 0.0f, ex = cx + cos_turns(a) * 30.0f * s2, ey = cy + sin_turns(a) * 19.0f * s2;
            g_beam(ex, ey, ex + cos_turns(a) * 120.0f, ey + sin_turns(a) * 140.0f, 3.0f, 18.0f, 0.18f * k * (0.6f + 0.4f * sin_turns(t * 0.2f + (f32)i * 0.3f)), 0.0f, 0.0f);
        }
    }
    if (lq_st[LQ_CARRY] > 0.02f && ts > 0.15f) {   /* SPRAY: Vase Rock rides on her back */
        static const f32 VR[] = {168, 80, 171, 62, 164, 50, 162, 38, 170, 30, 186, 27, 200, 31, 205, 40, 200, 52, 192, 62, 194, 80};
        f32 v[22], rs = 0.75f * ts * lq_st[LQ_CARRY], rx = cx - d * 2.0f * ts, ry = cy - 13.0f * ts + 2.0f * fl;
        for (j = 0; j < 11; j++) { v[j * 2] = rx + (VR[j * 2] - 186.0f) * rs; v[j * 2 + 1] = ry + (VR[j * 2 + 1] - 80.0f) * rs; }
        g_mode(G_PAINT); g_rect(rx - 16.0f * rs, ry - 30.0f * rs, 23.0f * rs, 30.0f * rs, 0.06f); g_rect(rx - 23.0f * rs, ry - 50.0f * rs, 41.0f * rs, 22.0f * rs, 0.06f); g_mode(G_MAX);
        g_poly(v, 11, 0, 1.3f, 0.9f * lq_st[LQ_CARRY]);
        for (i = 0; i < 6; i++) {
            f32 x = rx + (-19.0f + (f32)i * 6.5f) * rs, y = ry - 51.0f * rs, sw = 2.5f * rs * sin_turns(t * 0.3f + (f32)i * 0.2f) - d * 3.0f * rs;
            g_line(x, y, x + sw - 2.0f * rs, y - 8.0f * rs, 1.0f, 0.8f * lq_st[LQ_CARRY]); g_line(x, y, x + sw + 2.0f * rs, y - 9.0f * rs, 1.0f, 0.8f * lq_st[LQ_CARRY]);
        }
        for (i = 0; i < 10; i++) {                   /* little bubbles streaming off the grass as she goes */
            f32 u = fractf(t * 0.35f + (f32)i * 0.1f);
            g_ring(rx - d * (10.0f + 60.0f * u) * rs, ry - 56.0f * rs - 40.0f * u * rs - 4.0f * sin_turns(u * 2.0f + (f32)i), 0.8f + 1.6f * u, 0.8f, 0.7f * (1.0f - u) * lq_st[LQ_CARRY]);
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
static f32 td_j[TDN], td_jv[TDN], td_m[TDN], td_ring[5], td_idle, td_step, td_bal;
static uint32_t td_ser[NVOICE];
static int td_ri;

/* TAITUNG's eight sounds re-make the same shore: the sun, its rays, how the singers stand, step and lift their hands */
enum { TD_SUNY, TD_SUNR, TD_RAYS, TD_NRAY, TD_SPIN, TD_STEP, TD_JUMP, TD_ARMS, TD_ARC, TD_SPACE, TD_BAL, TD_FUZZ, TD_RING, TD_MOON, TD_NBAL, TD_DIAG, TD_BIG, TD_SRING, TD_PYR, TD_RIDE, TD_RIM, TD_NS };
static const f32 TDS[8][TD_NS] = {
    /*           suny   sunr  rays  nray  spin  step  jump  arms  arc   space bal   fuzz  ring  moon  nbal  diag  big */
    /* HO: first light on the Pacific, everybody on the shore hand in hand */
    /* HO     */ {  6.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,0,0,0},
    /* AH: harvest festival, the dancing ring goes right round the sun */
    /* AH     */ {  0.0f, 1.1f, 1.3f, 2.0f, 0.6f, 0.8f, 0.3f, 0.6f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1,0,0,0},
    /* HEY: they climb on each other's shoulders, four, three, two */
    /* HEY    */ {-40.0f, 0.8f, 1.1f, 0.0f, 1.5f, 1.6f, 0.6f, 0.3f, 0.0f, 1.0f, 0.6f, 0.1f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,1,0,0},
    /* HUM: the sun as big as the sky, half in the sea, the singers black against it */
    /* HUM    */ { 34.0f, 4.0f, 0.25f, -3.0f, 0.2f, 0.4f, 0.0f, -0.4f, 0.0f, 0.92f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,0,0,0},
    /* CHOIR: the sun comes up so big they stand along the top of it */
    /* CHOIR  */ { 40.0f, 2.6f, 0.6f, 2.0f, 0.5f, 0.6f, 0.0f, 0.4f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,0,0,1},
    /* FLUTE: Luye balloon festival, each of them goes up under a balloon, still holding hands */
    /* FLUTE  */ { 20.0f, 0.8f, 0.6f, -3.0f, 0.4f, 0.7f, 0.0f, 0.0f, 0.0f, 0.86f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,0,1,0},
    /* BAMBOO: a long line of them walking up from the sea towards the mountain */
    /* BAMBOO */ {  0.0f, 0.9f, 1.0f, 4.0f, 1.2f, 1.4f, 0.0f, 0.0f, 0.0f, 1.0f, 0.7f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0,0,0,0},
    /* SHOUT: three of them step right up to you, big, hands joined, singing out */
    /* SHOUT  */ {-30.0f, 1.2f, 1.6f, 4.0f, 1.6f, 1.2f, 0.4f, 0.4f, 0.0f, 1.0f, 0.4f, 0.4f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0,0,0,0},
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
        for (i = 0; i < TDN; i++) td_j[i] = td_jv[i] = td_m[i] = 0.0f;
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
        g_line(sx + cos_turns(a) * (r + 5.0f), sy + sin_turns(a) * (r + 5.0f), sx + cos_turns(a) * l, sy + sin_turns(a) * l, 1.3f, 0.5f * (1.0f - td_st[TD_MOON]));
    }
    for (i = 0; i < 5; i++)
        if (td_ring[i] < 1.0f) {
            f32 rr = r + 6.0f + 120.0f * td_ring[i], a = 0.75f * (1.0f - td_ring[i]);
            g_arc(sx, sy, rr, 0.5f, 1.0f, 1.3f, a);
            td_ring[i] += dt / (0.7f + 3.0f * tail);
        }
    if (td_st[TD_MOON] > 0.02f) tw_stars(50, 6200U, 100.0f, t, 0.7f * td_st[TD_MOON]);
    g_glow(sx, sy, r * 3.0f, (0.3f + 0.4f * lev) * (1.0f - 0.6f * td_st[TD_MOON]));
    g_mode(G_PAINT); g_disc(sx, sy, r, 0.8f - 0.55f * td_st[TD_MOON]); g_mode(G_MAX);
    if (td_st[TD_MOON] > 0.02f) { g_ring(sx, sy, r, 1.3f, td_st[TD_MOON]); g_mode(G_PAINT); g_disc(sx + r * 0.45f, sy - r * 0.2f, r * 0.85f, 0.0f); g_mode(G_MAX); g_arc(sx + r * 0.45f, sy - r * 0.2f, r * 0.85f, 0.25f, 0.75f, 0.0f, 0.0f); }
    for (i = 0; i < 40; i++) {
        f32 a = -0.5f * (f32)i / 39.0f, j = fuzz * 9.0f * twh((uint32_t)i * 13U + (uint32_t)(t * 12.0f) * 7U);
        g_line(sx + cos_turns(a) * r, sy + sin_turns(a) * r, sx + cos_turns(a) * (r + 1.0f + j), sy + sin_turns(a) * (r + 1.0f + j), 1.0f, 0.9f);
    }
    /* the Pacific, Dulan mountain, Green Island far out */
    g_mode(G_PAINT); g_rect(0.0f, 104.0f, 240.0f, 136.0f, 0.0f); g_mode(G_MAX);
    g_line(0.0f, 104.0f, 240.0f, 104.0f, 1.0f, 0.5f);
    tw_land(DULAN, 6, 104.0f, 0.04f); g_poly(DULAN, 6, 0, 1.3f, 0.6f);
    g_poly(LUDAO, 5, 0, 1.0f, 0.35f);
    for (i = 0; i < 5; i++)
        if (td_ring[i] < 1.0f) { f32 rr = r + 6.0f + 120.0f * td_ring[i]; g_ellipse(sx, 104.0f, rr, rr * 0.16f, 1.0f, 0.35f * (1.0f - td_ring[i])); }
    for (i = 0; i < 34; i++) {
        f32 h = twh(6000U + (uint32_t)i), y = 108.0f + 58.0f * h * h + 0.0f, w = 3.0f + 10.0f * h, x = i < 12 ? sx + (twh(6100U + (uint32_t)i) - 0.5f) * (10.0f + 60.0f * h) : twh(6200U + (uint32_t)i) * 240.0f;
        g_line(x - w, y, x + w, y, 1.0f, (i < 12 ? 0.6f : 0.25f) * (0.4f + 0.6f * sin_turns(t * (0.3f + 0.4f * h) + h * 7.0f)));
    }
    /* a hot-air balloon from Luye, always somewhere in the sky */
    {
      int b, nb = 1 + (int)(td_st[TD_NBAL] + 0.5f);
      for (b = 0; b < nb; b++) {
        f32 hb = twh(6300U + (uint32_t)b), bx = -20.0f + 280.0f * fractf(td_bal * (1.0f + 0.4f * hb) + (f32)b * 0.19f + 0.3f * hb), by = 40.0f + 8.0f * sin_turns(t * 0.05f + hb) + (f32)(b % 3) * 16.0f - 10.0f * (f32)(b > 0);
        f32 bs = td_st[TD_BAL] * (b ? 0.55f + 0.7f * hb : 1.0f) * sat(td_st[TD_NBAL] + 1.0f - (f32)b);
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
        {   f32 u = ((f32)i + 0.5f) / (f32)TDN;
            hx[i] = 120.0f + ((f32)i - 4.0f) * 24.0f * td_st[TD_SPACE] + 4.0f * sin_turns(td_step);
            hy[i] = 186.0f - 6.0f * sin_turns(0.5f * u) - td_st[TD_ARC] * 22.0f * sin_turns(0.5f * u) + minf(0.0f, td_j[i])
                  - td_st[TD_JUMP] * 7.0f * maxf(0.0f, sin_turns(td_step * 2.0f + (f32)i * 0.5f));   /* the circle dance */
            if (td_st[TD_RING] > 0.01f) {   /* AH: the ring closes and turns */
                f32 a = u + td_step * 0.08f;
                hx[i] = lerpf(hx[i], 120.0f + 92.0f * cos_turns(a), td_st[TD_RING]); hy[i] = lerpf(hy[i], 172.0f + 26.0f * sin_turns(a) + minf(0.0f, td_j[i]), td_st[TD_RING]);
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
    {   /* SHOUT: the middle three step up big; the rest step aside */
        f32 bq = td_st[TD_BIG], sil = sat((td_st[TD_SUNR] - 2.0f) * 0.6f);
        for (i = 0; i < TDN; i++) {
            f32 k = (f32)(i - 4);
            td_sc[i] = (1.0f + bq * (absf(k) <= 1.0f ? 1.55f : 0.0f)) * (1.0f - 0.25f * td_st[TD_SRING] - 0.25f * td_st[TD_RIDE] - 0.3f * td_st[TD_RIM] - 0.1f * td_st[TD_PYR]);
            td_al[i] = 1.0f - bq * (absf(k) <= 1.0f ? 0.0f : 1.0f);
            hx[i] = lerpf(hx[i], 120.0f + k * 62.0f, bq * (absf(k) <= 1.0f ? 1.0f : 0.0f));
            hy[i] = lerpf(hy[i], 132.0f + minf(0.0f, td_j[i]) * 1.5f - td_st[TD_JUMP] * 10.0f * maxf(0.0f, sin_turns(td_step * 2.0f + (f32)i * 0.5f)), bq * (absf(k) <= 1.0f ? 1.0f : 0.0f));
        }
        td_silh = sil;
    }
    for (i = 0; i < TDN; i++) {                  /* the joined hands: a wave runs along them */
        f32 x = hx[i], y = hy[i], st = sin_turns(td_step + (f32)i * 0.5f), m = td_m[i], S = td_sc[i], A = td_al[i], fillk = 1.0f - td_silh;
        if (A < 0.02f) continue;
        g_dim(A);
        if (td_st[TD_RIDE] > 0.02f) {   /* FLUTE: the balloon over each head */
            f32 bs = 1.25f * S, by = y - 30.0f * S, q = td_st[TD_RIDE];
            g_mode(G_PAINT); g_ellipse(x, by, 9.0f * bs, 10.0f * bs, 0.0f, 0.08f * q); g_mode(G_MAX);
            g_ellipse(x, by, 9.0f * bs, 10.0f * bs, 1.2f, 0.75f * q); g_ellipse(x, by, 3.8f * bs, 10.0f * bs, 0.9f, 0.45f * q);
            g_line(x - 5.5f * bs, by + 8.0f * bs, x - 1.0f * S, y - 6.0f * S, 0.8f, 0.6f * q); g_line(x + 5.5f * bs, by + 8.0f * bs, x + 1.0f * S, y - 6.0f * S, 0.8f, 0.6f * q);
        }
        if (i + 1 < TDN && td_al[i + 1] > 0.02f && !(td_st[TD_PYR] > 0.5f && (i == 3 || i == 6))) {
            f32 S2 = td_sc[i + 1], mx = (hx[i] + hx[i + 1]) * 0.5f, my = (hy[i] + hy[i + 1]) * 0.5f + (17.0f - (2.0f + 9.0f * depth) * sin_turns(t * 0.5f + (f32)i * waves / (f32)TDN) - 6.0f * (td_m[i] + td_m[i + 1]) - td_st[TD_ARMS] * 16.0f) * (S + S2) * 0.5f;
            g_line(x + 5.0f * S, y + 9.0f * S, mx, my, 1.6f * S, 0.9f);
            g_line(hx[i + 1] - 5.0f * S2, hy[i + 1] + 9.0f * S2, mx, my, 1.6f * S2, 0.9f);
        }
        g_mode(G_PAINT); g_disc(x, y, 5.5f * S, (0.12f + 0.5f * m) * fillk); g_mode(G_MAX);
        g_ring(x, y, 5.5f * S, 1.4f * maxf(1.0f, S * 0.8f), 1.0f);
        if (td_silh < 0.5f) {
            g_disc(x - 2.0f * S, y - 1.0f * S, 0.8f * S, 1.0f); g_disc(x + 2.0f * S, y - 1.0f * S, 0.8f * S, 1.0f);
            if (m > 0.05f || td_st[TD_BIG] > 0.5f) g_ellipse(x, y + 2.4f * S, 1.8f * S, (0.6f + 2.0f * maxf(m, 0.5f * td_st[TD_BIG] * (0.5f + 0.5f * sin_turns(t * 1.3f + (f32)i)))) * S, 1.0f, 1.0f); else g_line(x - 1.5f, y + 2.5f, x + 1.5f, y + 2.5f, 1.0f, 0.9f);
        }
        { f32 q[8]; q[0] = x - 5.0f * S; q[1] = y + 8.0f * S; q[2] = x + 5.0f * S; q[3] = y + 8.0f * S; q[4] = x + 6.5f * S; q[5] = y + 26.0f * S; q[6] = x - 6.5f * S; q[7] = y + 26.0f * S;
          g_mode(G_PAINT); g_fill(q, 4, (0.22f + 0.5f * m) * fillk); g_mode(G_MAX); g_poly(q, 4, 1, 1.3f * maxf(1.0f, S * 0.8f), 0.95f); g_line(x - 5.8f * S, y + 17.0f * S, x + 5.8f * S, y + 17.0f * S, 1.0f * S, 0.6f); }
        g_line(x, y + 5.5f * S, x, y + 8.0f * S, 2.0f * S, 0.95f);
        g_line(x - 3.0f * S, y + 26.0f * S, x - (4.0f + st * 3.0f) * S, y + (40.0f - maxf(0.0f, st) * 3.0f) * S, 1.8f * S, 0.9f);
        g_line(x + 3.0f * S, y + 26.0f * S, x + (4.0f - st * 3.0f) * S, y + (40.0f - maxf(0.0f, -st) * 3.0f) * S, 1.8f * S, 0.9f);
        if (m > 0.2f) { g_arc(x, y - 4.0f * S, (9.0f + 6.0f * (1.0f - m)) * S, 0.62f, 0.88f, 1.0f, 0.7f * m); }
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
    g_mode(G_PAINT); g_ellipse(lx, ly, 5.6f * s, 6.6f * s, 0.0f, 0.14f + 0.8f * lit); g_mode(G_MAX);
    g_ellipse(lx, ly, 5.6f * s, 6.6f * s, 1.1f, 0.95f);
    if (s > 0.7f) { g_ellipse(lx, ly, 2.4f * s, 6.6f * s, 0.8f, 0.35f); }
    g_line(lx - 2.6f * s, ly - 6.4f * s, lx + 2.6f * s, ly - 6.4f * s, 1.4f, 0.9f);
    g_line(lx - 2.6f * s, ly + 6.4f * s, lx + 2.6f * s, ly + 6.4f * s, 1.4f, 0.9f);
    g_line(lx, ly + 6.6f * s, lx + ang * 4.0f * s, ly + 12.0f * s, 0.9f, 0.6f);
}

/* JIUFEN's eight sounds play with the same twelve red lanterns, the tea houses, the stair and its cats:
 * the lanterns leave the eaves and hang in other shapes - one long garland, a turning ring, a single huge
 * one, rows strung across the street, a line coming down the stair at you, a staircase they hop along. */
enum { JF_WIN, JF_FLICK, JF_RAIN, JF_FOG, JF_LSW, JF_LGLOW, JF_CHASE, JF_STARS, JF_CAT, JF_MTN, JF_REFL, JF_DUSK, JF_CATS,
       JF_GAR, JF_RING, JF_BIG, JF_ROWS, JF_COL, JF_HOP, JF_LOW, JF_BLD, JF_STAIR, JF_SEA, JF_BCAT, JF_NS };
static const f32 JFS[8][JF_NS] = {
    /*             win   flick rain  fog   lsw   lglow chase stars cat   mtn   refl  dusk  cats  gar   ring  big   rows  col   hop   low   bld */
    /* TEAHOUSE: the lanterns on the tea-house eaves up the stair, the cat on the step */
    /* TEAHOUSE */ {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1,0,0},
    /* RADIO: all twelve on one long string draped across the sky, swinging like a dial needle */
    /* RADIO    */ {0.8f, 1.0f, 0.0f, 0.0f, 0.5f, 0.1f, 0.0f, 1.0f, 0.0f, 0.6f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f, 1,0,0},
    /* RAIN: the street goes; one lantern, huge, alone in the rain, the others sparks round the top */
    /* RAIN     */ {0.4f, 0.0f, 1.0f, 0.0f, 0.1f, 0.2f, 0.0f, 0.0f, 0.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,0,0},
    /* GRAMO: the stair cat sits right up close, the lanterns going round its head like a record */
    /* GRAMO    */ {0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.15f, 0.0f, 1.0f, 0.0f, 0.4f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.12f, 0.1f,0,1},
    /* LANTERN: from far off: the whole hillside town over the sea, Keelung mountain, the lanterns a thread of light up the slope */
    /* LANTERN  */ {0.8f, 0.0f, 0.0f, 0.0f, 0.1f, 0.85f, 0.0f, 0.8f, 0.0f, 1.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0,1,0},
    /* FOG: one line of them down the middle of the stair, coming at you out of the mountain fog */
    /* FOG      */ {0.6f, 0.0f, 0.2f, 0.55f, 0.0f, 0.2f, 0.0f, 0.0f, 0.0f, 0.4f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.6f, 1,0,0},
    /* MUSICBOX: they line up as a staircase of their own and hop it one after another, like a music box drum */
    /* MUSICBOX */ {0.5f, 0.0f, 0.0f, 0.0f, 0.15f, 0.0f, 1.0f, 1.6f, 0.0f, 0.6f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.08f, 0,0,0},
    /* OLDTOWN: they come down low in a row and the cats of the old mining town sit under every one */
    /* OLDTOWN  */ {0.6f, 0.0f, 0.0f, 0.0f, 0.0f, 0.2f, 0.0f, 0.4f, 1.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.7f, 1,0,0},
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
    muffle = sat(muffle + jf_st[JF_FOG]);
    nd = 4 + (int)(dust * 60.0f);
#define JF_EX(y, side) (120.0f + (side) * (10.0f + ((y) - 62.0f) * 0.27f))     /* the edge of the stair at height y */

    if (vis->fresh) {
        for (i = 0; i < 12; i++) jf_l[i] = jf_sw[i] = jf_swv[i] = 0.0f;
        for (i = 0; i < NVOICE; i++) jf_ser[i] = vis->v[i].serial;
        jf_idle = 0.8f; jf_cx = 128.0f; jf_cto = 128.0f; jf_tail = jf_tailv = 0.0f; jf_fog = muffle;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != jf_ser[i]) {
            jf_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                int n = tw_pc(&vis->v[i]);
                jf_l[n] = 1.0f; jf_swv[n] += (n & 1 ? 2.2f : -2.2f) * (0.4f + tw_vel(&vis->v[i]));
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
    if (jf_st[JF_DUSK] > 0.02f) {   /* OLDTOWN: at the top of the stair the sun goes down into the sea */
        f32 dk = jf_st[JF_DUSK];
        g_glow(120.0f, 58.0f, 60.0f, 0.35f * dk);
        g_mode(G_PAINT); g_disc(120.0f, 56.0f, 12.0f, 0.75f * dk); g_mode(G_MAX);
        g_line(40.0f, 62.0f, 200.0f, 62.0f, 1.0f, 0.6f * dk);
        for (i = 0; i < 5; i++) g_line(120.0f - 10.0f + (f32)i * 1.5f, 65.0f + (f32)i * 3.0f, 120.0f + 10.0f - (f32)i * 1.5f, 65.0f + (f32)i * 3.0f, 1.0f, 0.5f * dk * (1.0f - 0.15f * (f32)i));
    }
    g_arc(150.0f, 96.0f, 70.0f, 0.56f, 0.94f, 1.2f, 0.3f * jf_st[JF_MTN] * (1.0f - jf_st[JF_SEA]));
    if (jf_st[JF_SEA] > 0.02f) {   /* LANTERN: the whole town from far off: Keelung mountain, the sea, the houses down the hill */
        static const f32 KM[] = {-4, 150, 26, 124, 52, 92, 64, 82, 76, 90, 104, 128, 132, 150};
        f32 q = jf_st[JF_SEA];
        g_dim(q);
        tw_land(KM, 7, 150.0f, 0.05f); g_poly(KM, 7, 0, 1.3f, 0.6f);
        g_line(0.0f, 150.0f, 240.0f, 150.0f, 1.0f, 0.5f);
        for (i = 0; i < 10; i++) { f32 y = 156.0f + (f32)i * 8.0f, x = fractf(twh(7400U + (uint32_t)i) + t * 0.01f) * 200.0f; g_line(x, y, x + 10.0f + 20.0f * twh(7410U + (uint32_t)i), y, 1.0f, 0.2f); }
        g_line(96.0f, 240.0f, 244.0f, 64.0f, 1.2f, 0.5f);
        for (i = 0; i < 46; i++) {   /* the houses stacked up the hill, windows lit */
            f32 h = twh(7420U + (uint32_t)i), v = twh(7430U + (uint32_t)i), y = 86.0f + 150.0f * v, xl = 96.0f + (240.0f - y) * 0.84f, x = xl + 6.0f + (244.0f - xl) * h, w = 7.0f + 6.0f * twh(7440U + (uint32_t)i), hh = 5.0f + 4.0f * h;
            if (x + w > 244.0f) x = 244.0f - w;
            g_mode(G_PAINT); g_rect(x, y - hh, w, hh, 0.05f); g_mode(G_MAX);
            g_line(x - 1.0f, y - hh, x + w * 0.5f, y - hh - 3.0f, 0.8f, 0.5f); g_line(x + w + 1.0f, y - hh, x + w * 0.5f, y - hh - 3.0f, 0.8f, 0.5f);
            g_disc(x + w * 0.5f, y - hh * 0.5f, 0.9f, 0.3f + 0.6f * twh((uint32_t)(t * 0.3f) + (uint32_t)i * 7U));
        }
        g_dim(1.0f);
    }
    /* the tea houses, storey on storey, either side */
    for (i = 0; i < 4; i++) {
        f32 fi = (f32)i, yt = 58.0f + fi * fi * 9.0f + fi * 18.0f, h = 30.0f + fi * 14.0f, side;
        for (side = -1.0f; side <= 1.0f; side += 2.0f) {
            f32 xe = JF_EX(yt + h, side) + side * 4.0f, xo = side < 0.0f ? -4.0f : 244.0f, fk = (0.7f + 0.3f * sin_turns(t * 0.23f + fi * 0.3f + side * 0.2f)) * jf_st[JF_WIN];
            g_dim(jf_st[JF_BLD]);
            f32 w = absf(xo - xe), x0 = minf(xo, xe);
            int k, nw = 2 + i / 2;
            if (jf_st[JF_BLD] > 0.05f) { g_mode(G_PAINT); g_rect(x0, yt, w, h + 200.0f, 0.022f * jf_st[JF_BLD]); g_mode(G_MAX); }
            g_line(xe - side * 2.0f, yt, xo, yt - 2.0f - fi, 1.8f, 0.75f);                     /* the eave, turned up at the stair end */
            g_line(xe - side * 2.0f, yt, xe - side * 9.0f, yt - 5.0f - fi, 1.4f, 0.75f);
            g_line(xe, yt + 2.0f, xe, yt + h, 1.0f, 0.35f);
            g_line(xe, yt + h * 0.62f, xo, yt + h * 0.62f - 1.0f, 1.0f, 0.4f);                 /* the balcony rail */
            for (k = 0; k < nw; k++) {
                f32 wx = xe + side * (10.0f + (f32)k * (w - 14.0f) / (f32)nw), ww = (w - 20.0f) / (f32)nw * 0.6f * side;
                if (jf_st[JF_BLD] > 0.05f) { g_mode(G_PAINT); g_rect(minf(wx, wx + ww), yt + h * 0.16f, absf(ww), h * 0.36f, minf(1.0f, (0.12f + 0.3f * lev) * fk * (1.0f + jf_st[JF_FLICK] * (1.6f * twh((uint32_t)(t * 9.0f) * 13U + (uint32_t)(k + i * 5) * 7U + (side > 0.0f ? 3U : 0U)) - 0.6f)))); g_mode(G_MAX); }
                g_line(wx + ww * 0.5f, yt + h * 0.16f, wx + ww * 0.5f, yt + h * 0.52f, 0.8f, 0.3f);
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
        g_line(JF_EX(y, -1.0f), y, JF_EX(y, 1.0f), y, 1.0f, 0.16f + 0.3f * u);
    }
    if (jf_st[JF_CATS] > 0.02f) {   /* OLDTOWN: more cats, each on its own step, a tail going now and then */
        static const f32 CP[] = {104.0f, 120.0f, 1.0f, 136.0f, 150.0f, -1.0f, 92.0f, 176.0f, 1.0f, 150.0f, 222.0f, -1.0f, 112.0f, 96.0f, -1.0f};
        for (i = 0; i < 5; i++) {
            f32 x = CP[i * 3], y = CP[i * 3 + 1], d = CP[i * 3 + 2], sc = 0.55f + 0.45f * (y - 96.0f) / 126.0f, a = jf_st[JF_CATS] * 0.85f, sw = 2.5f * sin_turns(t * 0.15f + (f32)i * 0.37f);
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
        for (k = 0; k < 12; k++) { f32 a = 0.62f + 0.76f * (f32)k / 11.0f; xy[k * 2] = x + cos_turns(a) * 6.4f * S; xy[k * 2 + 1] = y - 6.0f * S + sin_turns(a) * 6.5f * S; }
        g_poly(xy, 12, 0, 1.6f, 0.85f);
        g_ring(x, hy, 4.0f * S, 1.6f, 0.9f);
        g_line(x - 3.4f * S, hy - 2.0f * S, x - 2.6f * S, hy - 6.4f * S, 1.6f, 0.9f); g_line(x - 2.6f * S, hy - 6.4f * S, x - 0.8f * S, hy - 3.6f * S, 1.6f, 0.9f);
        g_line(x + 3.4f * S, hy - 2.0f * S, x + 2.6f * S, hy - 6.4f * S, 1.6f, 0.9f); g_line(x + 2.6f * S, hy - 6.4f * S, x + 0.8f * S, hy - 3.6f * S, 1.6f, 0.9f);
        for (k = -1; k <= 1; k += 2) {
            g_ellipse(x + (f32)k * 1.6f * S, hy - 0.3f * S, 0.95f * S, 1.1f * S * eo + 0.1f, 1.2f, 0.95f);
            g_mode(G_PAINT); g_ellipse(x + (f32)k * 1.6f * S, hy - 0.3f * S, 0.25f * S, 0.9f * S * eo, 0.0f, 0.1f); g_mode(G_MAX);
            g_glow(x + (f32)k * 1.6f * S, hy - 0.3f * S, 2.0f * S, 0.25f * (0.3f + lev));
            g_line(x + (f32)k * 1.2f * S, hy + 1.6f * S, x + (f32)k * 5.4f * S, hy + 1.0f * S, 0.9f, 0.5f); g_line(x + (f32)k * 1.2f * S, hy + 2.0f * S, x + (f32)k * 5.2f * S, hy + 2.6f * S, 0.9f, 0.5f);
        }
        g_line(x - 0.5f * S, hy + 1.2f * S, x, hy + 1.6f * S, 1.2f, 0.8f); g_line(x + 0.5f * S, hy + 1.2f * S, x, hy + 1.6f * S, 1.2f, 0.8f);
        g_line(x + 6.0f * S, y - 1.0f * S, x + 10.0f * S, y - 4.0f * S + sw, 2.0f, 0.85f); g_line(x + 10.0f * S, y - 4.0f * S + sw, x + 9.0f * S + sw, y - 9.0f * S, 2.0f, 0.85f);
        g_dim(1.0f);
    }
    /* the twelve lanterns: low notes at the bottom of the stair, or wherever the sound has hung them */
    {
        f32 wsum = jf_st[JF_GAR] + jf_st[JF_RING] + jf_st[JF_BIG] + jf_st[JF_ROWS] + jf_st[JF_COL] + jf_st[JF_HOP] + jf_st[JF_LOW] + jf_st[JF_SEA], ws = minf(1.0f, wsum), wn = wsum > 0.001f ? ws / wsum : 0.0f;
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
            w = jf_st[JF_ROWS] * wn; if (w > 0.0f) { int r = i >= 7 ? 0 : i >= 3 ? 1 : 2, n = r == 0 ? 5 : r == 1 ? 4 : 3, c = r == 0 ? 11 - i : r == 1 ? 6 - i : 2 - i;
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
        if (jf_st[JF_ROWS] > 0.02f) {
            static const int R0[] = {11, 7, 6, 3, 2, 0};
            int r;
            for (r = 0; r < 3; r++) {
                int a0 = R0[r * 2], a1 = R0[r * 2 + 1];
                g_line(0.0f, hy[a0] - 6.0f, hx[a0], hy[a0], 0.8f, 0.4f * jf_st[JF_ROWS]);
                for (i = a0; i > a1; i--) { f32 mx = (hx[i] + hx[i - 1]) * 0.5f; g_line(hx[i], hy[i], mx, hy[i] + 5.0f, 0.8f, 0.4f * jf_st[JF_ROWS]); g_line(mx, hy[i] + 5.0f, hx[i - 1], hy[i - 1], 0.8f, 0.4f * jf_st[JF_ROWS]); }
                g_line(hx[a1], hy[a1], 240.0f, hy[a1] - 6.0f, 0.8f, 0.4f * jf_st[JF_ROWS]);
            }
        }
        if (jf_st[JF_COL] > 0.02f) g_line(120.0f, 0.0f, 120.0f, hy[0], 0.8f, 0.3f * jf_st[JF_COL]);
        if (jf_st[JF_RING] > 0.02f) g_ellipse(120.0f, 104.0f, 72.0f, 66.0f, 0.8f, 0.25f * jf_st[JF_RING] * (1.0f - jf_st[JF_BCAT]));
        if (jf_st[JF_LOW] > 0.02f) {   /* OLDTOWN: a cat under each lantern, all looking up, a tail going now and then */
            g_line(0.0f, 136.0f, 240.0f, 136.0f, 0.8f, 0.3f * jf_st[JF_LOW]);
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
                g_line(lx - 4.0f * hs[i], ly, lx + 4.0f * hs[i], ly, 2.0f * hs[i], b); g_glow(lx, ly + 2.0f, 9.0f * hs[i], b * 0.4f);
            }
            jf_lantern(hx[i], hy[i], hs[i], jf_sw[i] * 0.4f / (0.6f + 0.4f * hs[i]) + all * (1.0f + jf_st[JF_GAR]) + wow * 0.5f * sin_turns(t * (0.37f + 0.11f * (f32)i) + (f32)i * 0.41f),
                       minf(1.0f, 0.16f + 0.84f * jf_l[i] + jf_st[JF_LGLOW] * (0.75f + 0.25f * sin_turns(t * 0.4f + (f32)i * 0.3f)) + jf_st[JF_CHASE] * 0.8f * sat(1.0f - absf(fractf(jf_hop / 12.0f) * 12.0f - (f32)(11 - i)) * 0.9f)) * dim);
        }
    }
    /* drizzle, and the fog off the mountain */
    for (i = 0; i < nd; i++) {
        f32 h = twh(7100U + (uint32_t)i), y = fractf(twh(7200U + (uint32_t)i) + t * (0.35f + 0.3f * h)) * 250.0f - 6.0f, x = h * 260.0f - y * 0.1f;
        g_line(x, y, x - 0.8f, y + 5.0f, 0.9f, 0.14f + 0.2f * dust);
    }
    fogy = 40.0f + 170.0f * jf_fog;
    for (i = 0; i < 7; i++) {
        f32 y = fogy - (f32)i * 24.0f, x = -40.0f + fractf(t * 0.012f * (1.0f + 0.3f * (f32)i) + (f32)i * 0.37f) * 320.0f;
        if (y < 16.0f || jf_fog < 0.03f) continue;
        g_line(x - 60.0f, y, x + 60.0f, y + 3.0f, 15.0f, 0.085f * sat(jf_fog * 3.0f));
        g_line(x - 180.0f, y + 9.0f, x - 90.0f, y + 7.0f, 12.0f, 0.07f * sat(jf_fog * 3.0f));
    }
#undef JF_EX
}

/* =========================================================================================================
 * 基隆 KEELUNG (on HAUNT). Ghost month in the rain port: every note is a water lantern set on the harbour.
 *   K1 FOG     fog across the harbour, cutting it     K2 DREAD  the lanterns loom, each with a second self
 *   K3 SHIVER  the flames and reflections tremble     K4 DEPTH  the black water rises
 * ========================================================================================================= */
#define KLN 14
typedef struct { f32 x, y, age, ph; uint32_t ser; int8_t own, live; } KlL;
static KlL kll[KLN];
static f32 kl_idle, kl_ship, kl_tide, kl_sign;
static uint32_t kl_ser[NVOICE];
static int kl_i;

/* KEELUNG's eight sounds play with the port's own pieces: the KEELUNG sign, the cranes, the ferry, the black
 * kites, the paper water lanterns, the rain. One fills the frame, or there are many of it, or it turns over in the water. */
enum { KL_RAIN, KL_FOG, KL_KITE, KL_SHIP, KL_SSPD, KL_TIDE, KL_BOB, KL_RIP, KL_LSZ, KL_CRANE, KL_NKITE, KL_LINE, KL_NIGHT,
       KL_SHS, KL_WHEEL, KL_SIGNZ, KL_GRID, KL_BIGL, KL_CRN, KL_MIR, KL_NS };
static const f32 KLS[8][KL_NS] = {
    /*            rain  fog   kite  ship  sspd  tide   bob   rip   lsz   crane nkite line  night shs   wheel signz grid  bigl  crn   mir */
    /* HARBOR: the rain port, as it mostly is */
    /* HARBOR  */ {1.0f, 0.0f, 0.0f, 0.0f, 1.0f,   0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* FOGHORN: the ferry so close it fills the harbour, sliding past with its horn going */
    /* FOGHORN */ {0.3f, 0.2f, 0.0f, 1.0f, 0.22f, -8.0f, 0.0f, 0.7f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.3f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* KITE: the black kites, eight of them, wheel round over the sign in one big ring */
    /* KITE    */ {0.15f, 0.0f, 0.0f, 0.0f, 1.0f, -10.0f, 0.0f, 1.0f, 0.9f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* RAIN: the sign itself, huge, the rain of the rain port running down its letters */
    /* RAIN    */ {2.6f, 0.0f, 0.0f, 0.0f, 1.0f,   0.0f, 0.0f, 1.6f, 0.9f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* CHANT: Ghost Festival: the whole harbour covered in water lanterns, row behind row */
    /* CHANT   */ {0.2f, 0.0f, 0.0f, 0.0f, 1.0f,   6.0f, 0.0f, 0.8f, 1.2f, 0.0f, 0.0f, 0.0f, 0.6f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f},
    /* BUOY: one water lantern, as big as a house, riding the swell */
    /* BUOY    */ {0.6f, 0.0f, 0.0f, 0.0f, 1.0f,  -6.0f, 5.0f, 1.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f},
    /* HULL: the container port: a row of cranes the whole width, boxes going up and down to the notes */
    /* HULL    */ {0.5f, 0.0f, 0.0f, 0.0f, 0.35f,-14.0f, 0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f},
    /* TIDE: still water: the hill, the sign and the cranes stand upside down in it */
    /* TIDE    */ {0.0f, 0.0f, 0.0f, 0.0f, 1.0f,  0.0f, 0.0f, 0.4f, 0.85f, 0.0f, 0.0f, 0.0f, 0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},
};
/* a crane, at any place and size; flipped about the line ax when ax > 0 */
static void kl_crane(f32 x, f32 base, f32 s, f32 hook, f32 box, f32 ax, f32 a)
{
#define KY(v) (ax > 0.0f ? 2.0f * ax - (v) : (v))
    f32 top = base - 34.0f * s;
    g_line(x, KY(base), x + 3.0f * s, KY(top), 1.3f, 0.7f * a); g_line(x + 16.0f * s, KY(base), x + 13.0f * s, KY(top), 1.3f, 0.7f * a);
    g_line(x + 2.0f * s, KY(base - 20.0f * s), x + 14.0f * s, KY(base - 20.0f * s), 1.0f, 0.5f * a); g_line(x + 2.0f * s, KY(base - 10.0f * s), x + 15.0f * s, KY(top + 2.0f * s), 0.9f, 0.35f * a);
    g_line(x - 16.0f * s, KY(top), x + 24.0f * s, KY(top), 1.6f, 0.75f * a);
    g_line(x + 8.0f * s, KY(top), x + 8.0f * s, KY(top - 10.0f * s), 1.2f, 0.7f * a); g_line(x + 8.0f * s, KY(top - 10.0f * s), x - 16.0f * s, KY(top), 0.9f, 0.5f * a); g_line(x + 8.0f * s, KY(top - 10.0f * s), x + 24.0f * s, KY(top), 0.9f, 0.5f * a);
    g_line(x - 10.0f * s, KY(top), x - 10.0f * s, KY(top + hook * s), 0.9f, 0.5f * a);
    if (box > 0.02f) {
        f32 y0 = KY(top + hook * s), y1 = KY(top + (hook + 7.0f) * s);
        g_mode(G_PAINT); g_rect(x - 17.0f * s, minf(y0, y1), 14.0f * s, absf(y1 - y0), 0.2f * box * a); g_mode(G_MAX);
        g_line(x - 17.0f * s, y0, x - 3.0f * s, y0, 1.0f, 0.7f * box * a); g_line(x - 17.0f * s, y1, x - 3.0f * s, y1, 1.0f, 0.7f * box * a);
        g_line(x - 17.0f * s, y0, x - 17.0f * s, y1, 1.0f, 0.7f * box * a); g_line(x - 3.0f * s, y0, x - 3.0f * s, y1, 1.0f, 0.7f * box * a);
    }
#undef KY
}
/* a water lantern: a paper house with a flame inside, standing on the water at (x, y) */
static void kl_house(f32 x, f32 y, f32 s, f32 a, f32 fl, f32 sh)
{
    f32 hh = 10.0f * s, w = 7.0f * s;
    g_glow(x, y - hh * 0.5f, 22.0f * s, 0.35f * a * fl);
    g_mode(G_PAINT); g_rect(x - w, y - hh, w * 2.0f, hh, 0.5f * a * fl); g_mode(G_MAX);
    g_line(x - w, y - hh, x - w, y, 1.0f, a); g_line(x + w, y - hh, x + w, y, 1.0f, a);
    g_line(x - w - 2.0f * s, y - hh, x, y - hh - 6.0f * s, 1.2f, a); g_line(x + w + 2.0f * s, y - hh, x, y - hh - 6.0f * s, 1.2f, a);
    g_line(x - w - 3.0f * s, y, x + w + 3.0f * s, y, 1.6f, a);
    if (s > 2.0f) {                               /* close up: the paper panes, the flame standing up */
        g_line(x, y - hh, x, y, 0.8f, 0.35f * a); g_line(x - w, y - hh * 0.5f, x + w, y - hh * 0.5f, 0.8f, 0.35f * a);
        g_ellipse(x + sh * 0.5f, y - hh * 0.42f, 1.6f * s, 3.0f * s, 1.0f, a * fl);
    } else g_disc(x + sh * 0.5f, y - hh * 0.45f, 1.6f * s, a);
}
static f32 kl_st[KL_NS], kl_bx[5];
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
                kl_idle = 3.0f; kl_sign = 1.0f;
            }
        }
    kl_idle -= dt;
    if (kl_idle <= 0.0f) { kl_idle = 6.0f + 5.0f * rng_f(vis->rng); if (kl_ship < 0.0f) kl_ship = 0.0f; }   /* quiet: the ferry sounds and crosses */
    tw_ease(&kl_tide, depth, 2.0f, dt);
    kl_sign = maxf(0.0f, kl_sign - dt * 1.2f);
    tw_style(kl_st, KLS[vis->algo & 7], KL_NS, vis);
    fog = sat(fog + kl_st[KL_FOG]);
    if (kl_st[KL_SHIP] > 0.5f && kl_ship < 0.0f) kl_ship = 0.0f;           /* FOGHORN, HULL: there is always a ship in */
    wl = 106.0f - 18.0f * kl_tide - kl_st[KL_TIDE] + kl_st[KL_BOB] * sin_turns(t * 0.37f);

    if (kl_st[KL_NIGHT] > 0.02f) tw_stars(40, 7300U, 96.0f, t, 0.6f * kl_st[KL_NIGHT] * (1.0f - sat(kl_st[KL_RAIN])));
    /* the black kites: one turning over the port; KITE: eight of them wheeling round over the sign */
    { int kn, nk = kl_st[KL_WHEEL] > 0.02f ? 8 : 1;
      for (kn = 0; kn < nk; kn++) {
        f32 kq = kn ? kl_st[KL_WHEEL] : 1.0f, a = t * 0.07f * (1.0f + 0.3f * lev) + (f32)kn * 0.125f;
        f32 kx = lerpf(150.0f + 44.0f * cos_turns(a), 120.0f + 84.0f * cos_turns(a), kl_st[KL_WHEEL]), ky = lerpf(36.0f + 12.0f * sin_turns(a), 60.0f + 40.0f * sin_turns(a), kl_st[KL_WHEEL]);
        f32 bank = sin_turns(a) * (3.0f + 4.0f * kl_st[KL_WHEEL]), dd = sin_turns(a) > 0.0f ? -1.0f : 1.0f, ks = (1.0f + 0.5f * kl_st[KL_WHEEL] * (1.0f + 0.3f * sin_turns(a))) * kq;
        if (kq < 0.05f) continue;
        g_line(kx, ky, kx - 9.0f * ks, ky - 3.0f * ks + bank, 1.4f, 0.8f); g_line(kx - 9.0f * ks, ky - 3.0f * ks + bank, kx - 15.0f * ks, ky + bank * 1.5f, 1.2f, 0.8f);
        g_line(kx, ky, kx + 9.0f * ks, ky - 3.0f * ks - bank, 1.4f, 0.8f); g_line(kx + 9.0f * ks, ky - 3.0f * ks - bank, kx + 15.0f * ks, ky - bank * 1.5f, 1.2f, 0.8f);
        g_line(kx, ky, kx - dd * 1.0f * ks, ky + 4.0f * ks, 1.6f, 0.8f);
        if (kl_st[KL_WHEEL] > 0.3f) g_line(kx - dd * 1.0f * ks, ky + 4.0f * ks, kx - dd * 3.0f * ks, ky + 8.0f * ks, 2.0f * ks, 0.6f * kq);   /* the forked tail */
    } }
    /* the hill with its sign, the cranes, the quay */
    { f32 sa = 1.0f - 0.85f * kl_st[KL_SIGNZ], cr = kl_st[KL_CRN];
      g_dim(sa);
      tw_land(HILL, 8, 110.0f, 0.035f);
      g_poly(HILL, 8, 0, 1.2f, 0.5f);
      for (j = 0; j < 2; j++) {
          f32 x = 172.0f + (f32)j * 36.0f;
          if (cr > 0.5f) continue;
          kl_crane(x, 106.0f, 1.0f - cr, 10.0f + 3.0f * sin_turns(t * 0.05f + (f32)j * 0.4f) + kl_st[KL_CRANE] * (12.0f + 9.0f * sin_turns(t * 0.11f + (f32)j * 0.5f)), kl_st[KL_CRANE], 0.0f, 1.0f);
          g_disc(x + 8.0f, 61.0f, 1.2f, 0.5f + 0.5f * sin_turns(t * 0.5f + (f32)j * 0.5f));
      }
      if (cr > 0.02f) {                    /* HULL: cranes right across the port, boxes going up and down to the notes */
          for (j = 0; j < 5; j++) {
              f32 x = 96.0f + (f32)j * 29.0f, s = 1.05f + 0.1f * (f32)(j & 1), q = 0.0f;
              for (i = 0; i < NVOICE; i++) if (vis->v[i].on && (int)(tw_pf(vis->v[i].pitch) * 6.99f) == j) q = 1.0f;
              kl_bx[j] += ((q > 0.5f ? 2.0f : 26.0f + 6.0f * sin_turns(t * 0.07f + (f32)j * 0.3f)) - kl_bx[j]) * minf(1.0f, dt * 2.5f);
              kl_crane(x, 104.0f + 2.0f * (f32)(j & 1), s, kl_bx[j], 1.0f, 0.0f, cr);
          }
          for (j = 0; j < 6; j++) {        /* the stacks of boxes on the quay, clear of the sign */
              int k, nh = 1 + (int)(3.0f * twh(8400U + (uint32_t)j));
              for (k = 0; k < nh; k++) { f32 x = 84.0f + (f32)j * 26.0f, y = 99.0f - (f32)k * 7.0f; g_mode(G_PAINT); g_rect(x, y, 22.0f, 6.0f, 0.12f * cr); g_mode(G_MAX); g_line(x, y, x + 22.0f, y, 0.9f, 0.5f * cr); }
          }
      }
      for (j = 0; j < 5; j++) { g_mode(G_PAINT); g_rect(118.0f + (f32)j * 10.0f, 98.0f - (f32)((j * 7) % 3) * 4.0f, 9.0f, 8.0f + (f32)((j * 7) % 3) * 4.0f, 0.12f * (1.0f - cr)); g_mode(G_MAX); }
      g_dim(1.0f);
    }
    g_line(0.0f, 106.0f, 240.0f, 106.0f, 1.2f, 0.5f);
    /* the black water, as high as DEPTH puts it */
    g_mode(G_PAINT); g_rect(0.0f, wl, 240.0f, 240.0f - wl, 0.0f); g_mode(G_MAX);
    g_line(0.0f, wl, 240.0f, wl, 1.0f, 0.55f);
    if (kl_st[KL_MIR] > 0.02f) {          /* TIDE: the hill, the sign and the cranes upside down in the still water */
        f32 m = kl_st[KL_MIR], ax = wl, rp[16], wob = 1.5f * sin_turns(t * 0.3f);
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
            g_line(x - 29.0f, y, x + 29.0f * (0.7f + 0.3f * twh((uint32_t)(t * 2.0f) + (uint32_t)i)), y, 1.3f, 0.45f * m * (0.6f + 0.4f * sin_turns(t * 0.5f + (f32)i * 0.3f)));
        }
        tw_stars(30, 7350U, 96.0f, t, 0.5f * m);
        for (i = 0; i < 30; i++) {          /* and the stars again, below */
            f32 h = twh(7350U + (uint32_t)i * 7919U), x = twh(7350U + (uint32_t)i * 104729U + 3U) * 240.0f, y = 16.0f + h * 80.0f;
            if (2.0f * ax - y < 238.0f) g_disc(x + wob, 2.0f * ax - y, 0.7f, 0.25f * m);
        }
    }
    for (i = 0; i < 26; i++) {
        f32 h = twh(8000U + (uint32_t)i), y = wl + 4.0f + (236.0f - wl) * h * h, w = 3.0f + 12.0f * h, x = fractf(twh(8100U + (uint32_t)i) + t * 0.004f * (1.0f + h)) * 260.0f - 10.0f;
        g_line(x - w, y, x + w, y, 1.0f, minf(0.6f, 0.22f * kl_st[KL_RIP] * (0.4f + 0.6f * sin_turns(t * (0.2f + 0.3f * h) + h * 9.0f))));
    }
    if (kl_ship >= 0.0f) {                      /* the ferry */
        f32 q = kl_st[KL_SHS], x = -40.0f * q - 10.0f + (240.0f + 80.0f * q) * kl_ship, y = wl + 9.0f + 22.0f * (q - 1.0f), p[10];
        kl_ship += dt * 0.045f * kl_st[KL_SSPD];
        if (kl_ship > 1.0f) kl_ship = kl_st[KL_SHIP] > 0.5f ? 0.0f : -1.0f;
        p[0] = x - 22.0f * q; p[1] = y - 5.0f * q; p[2] = x + 24.0f * q; p[3] = y - 5.0f * q; p[4] = x + 18.0f * q; p[5] = y + 1.0f * q; p[6] = x - 19.0f * q; p[7] = y + 1.0f * q;
        g_mode(G_PAINT); g_fill(p, 4, 0.3f); g_rect(x - 12.0f * q, y - 11.0f * q, 24.0f * q, 6.0f * q, 0.2f); g_mode(G_MAX);
        g_poly(p, 4, 1, 1.0f, 0.8f); g_line(x - 12.0f * q, y - 11.0f * q, x + 12.0f * q, y - 11.0f * q, 1.0f, 0.8f);
        g_line(x - 2.0f * q, y - 11.0f * q, x - 2.0f * q, y - 16.0f * q, 2.4f * q, 0.8f);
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
        if (!l->live) continue;
        hold = l->own >= 0 && vis->v[l->own].on && vis->v[l->own].serial == l->ser;
        if (!hold) l->own = -1;
        l->age += hold ? dt * 0.22f : dt;
        if (l->age > 6.5f) { l->live = 0; continue; }
        u = l->age / 6.5f;
        y = lerpf(l->y, wl + 10.0f, ease_out(u));
        s = lerpf(0.95f, 0.3f, ease_out(u)) * kl_st[KL_LSZ];
        x = lerpf(l->x, 120.0f + (l->x - 120.0f) * 0.45f, u) + 5.0f * s * sin_turns(t * 0.13f + l->ph);
        x = lerpf(x, 120.0f + 8.0f * sin_turns(u * 1.5f + 0.2f), kl_st[KL_LINE] * smooth01(sat(u * 3.0f)));   /* CHANT: into one line */
        a = sat((1.0f - u) * 4.0f) * sat(0.5f + l->age * 4.0f + (hold ? 1.0f : 0.0f));
        sh = shiver * 2.2f * s * sin_turns(t * 6.0f + l->ph * 3.0f);
        hh = 10.0f * s * (1.0f + 1.0f * dread);
        fl = 0.75f + 0.25f * sin_turns(t * 1.9f + l->ph * 5.0f) + (hold ? 0.25f : 0.0f);
        for (g = dread > 0.05f ? 1 : 0; g >= 0; g--) {
            f32 gx = x + (g ? 7.0f * dread * s + sh : 0.0f), ga = a * (g ? 0.35f * dread : 1.0f), w = 7.0f * s;
            g_glow(gx, y - hh * 0.5f, 22.0f * s, 0.35f * ga * fl);
            g_mode(G_PAINT); g_rect(gx - w, y - hh, w * 2.0f, hh, 0.5f * ga * fl); g_mode(G_MAX);
            g_line(gx - w, y - hh, gx - w, y, 1.0f, ga); g_line(gx + w, y - hh, gx + w, y, 1.0f, ga);
            g_line(gx - w - 2.0f * s, y - hh, gx, y - hh - 6.0f * s, 1.2f, ga); g_line(gx + w + 2.0f * s, y - hh, gx, y - hh - 6.0f * s, 1.2f, ga);
            g_line(gx - w - 3.0f * s, y, gx + w + 3.0f * s, y, 1.6f, ga);
            g_disc(gx + sh * 0.5f, y - hh * 0.45f, 1.6f * s, ga);
        }
        for (j = 1; j < 6; j++) {                /* the flame, on the water */
            f32 yy = y + (f32)j * 4.5f * s, w = (5.0f - (f32)j * 0.6f) * s;
            g_line(x - w + sh * (f32)j * 0.6f, yy, x + w + sh * (f32)j * 0.6f, yy, 1.1f, a * fl * 0.5f * (1.0f - (f32)j * 0.15f) * (0.6f + 0.4f * sin_turns(t * 0.8f + (f32)j * 0.3f)));
        }
    }
    if (kl_st[KL_GRID] > 0.02f) {        /* CHANT: the harbour covered with them, row behind row out to the line */
        f32 gq = kl_st[KL_GRID];
        for (j = 5; j >= 0; j--) {
            f32 v = (f32)j / 5.0f, y = wl + 8.0f + (232.0f - wl - 8.0f) * v * v, s = 0.35f + 0.85f * v, n = 5.0f + (5.0f - (f32)j) * 2.0f;
            int k, nn = (int)n;
            for (k = 0; k < nn; k++) {
                f32 u = ((f32)k + 0.5f + 0.4f * (f32)(j & 1)) / n, x = 120.0f + (u - 0.5f) * (120.0f + 140.0f * v) + 3.0f * sin_turns(t * 0.11f + (f32)(k + j * 7) * 0.31f);
                f32 lit = 0.0f; int vv;
                for (vv = 0; vv < NVOICE; vv++) if (vis->v[vv].on && absf(tw_pf(vis->v[vv].pitch) - u) < 0.6f / n) lit = 1.0f;
                kl_house(x, y + 1.5f * s * sin_turns(t * 0.3f + (f32)k * 0.4f), s, gq * (0.55f + 0.45f * v), 0.6f + 0.4f * sin_turns(t * 1.7f + (f32)(k * 3 + j)) + lit, 0.0f);
            }
        }
    }
    if (kl_st[KL_BIGL] > 0.02f) {        /* BUOY: one, as big as a house, riding the swell */
        f32 bq = kl_st[KL_BIGL], y = wl + 70.0f + 6.0f * sin_turns(t * 0.37f), x = 120.0f + 8.0f * sin_turns(t * 0.11f), fl = 0.8f + 0.2f * sin_turns(t * 1.9f) + 0.5f * lev;
        kl_house(x, y, 5.0f * bq, bq, fl, 2.0f * sin_turns(t * 2.3f));
        for (j = 1; j < 9; j++) { f32 yy = y + (f32)j * 6.0f, w = (36.0f - (f32)j * 3.5f); g_line(x - w, yy, x + w, yy, 1.4f, bq * fl * 0.4f * (1.0f - (f32)j * 0.1f) * (0.6f + 0.4f * sin_turns(t * 0.8f + (f32)j * 0.3f))); }
    }
    /* rain, always; fog that takes strips of the picture away */
    for (i = 0; i < 84; i++) {
        f32 h = twh(8200U + (uint32_t)i), y = fractf(twh(8300U + (uint32_t)i) + t * (1.2f + 0.7f * h)) * 262.0f - 12.0f, x = h * 290.0f - y * 0.22f, on = sat(30.0f * kl_st[KL_RAIN] - (f32)i);
        if (on <= 0.01f) break;
        g_line(x, y, x - 2.6f, y + 11.0f, 0.9f, (0.16f + 0.1f * lev) * on);
    }
    for (i = 0; i < 6; i++) {
        f32 y = 40.0f + (f32)i * 34.0f + 8.0f * sin_turns(t * 0.03f + (f32)i * 0.3f), x = -80.0f + fractf(t * 0.02f * (1.0f + 0.25f * (f32)i) + (f32)i * 0.29f) * 400.0f;
        if (fog < 0.03f) break;
        g_mode(G_PAINT); g_rect(x - 70.0f, y, 140.0f, 2.0f + 9.0f * fog, 0.0f); g_mode(G_MAX);
        g_line(x - 78.0f, y - 2.0f, x + 78.0f, y - 2.0f, 5.0f, 0.1f * sat(fog * 3.0f));
    }
    /* the sign on the hill goes on last: neither fog, rain nor tide may hide it */
    g_mode(G_PAINT); g_rect(15.0f, 68.0f, 62.0f, 12.0f, 0.035f); g_mode(G_MAX);
    if (kl_st[KL_NIGHT] > 0.02f)   /* TIDE: the sign again, broken up in the water */
        for (i = 0; i < 14; i++) {
            f32 y = wl + 4.0f + (f32)i * 2.6f, w = 30.0f * (1.0f - (f32)i / 16.0f), x = 48.0f + 5.0f * sin_turns(t * 0.3f + (f32)i * 0.21f);
            g_line(x - w, y, x + w * (0.6f + 0.4f * twh((uint32_t)(t * 3.0f) + (uint32_t)i)), y, 1.2f, 0.35f * kl_st[KL_NIGHT] * (1.0f - (f32)i / 15.0f));
        }
    g_text(17.0f, 70.0f, "KEELUNG", 8.0f, 1.3f, (0.6f + 0.4f * kl_sign + 0.1f * sin_turns(t * 0.21f)) * (1.0f - kl_st[KL_SIGNZ]), 0);
    g_line(22.0f, 80.0f, 22.0f, 84.0f, 1.0f, 0.5f * (1.0f - kl_st[KL_SIGNZ])); g_line(70.0f, 80.0f, 70.0f, 84.0f, 1.0f, 0.5f * (1.0f - kl_st[KL_SIGNZ]));
    if (kl_st[KL_SIGNZ] > 0.02f) {       /* RAIN: the sign, huge, on its two legs, rain running down the letters */
        f32 z = kl_st[KL_SIGNZ], sz = 31.0f, w = g_text_w("KEELUNG", sz), x0 = 120.0f - w * 0.5f, y0 = 58.0f;
        g_mode(G_PAINT); g_rect(x0 - 6.0f, y0 - 6.0f, w + 12.0f, sz + 12.0f, 0.03f * z); g_mode(G_MAX);
        g_text(120.0f, y0, "KEELUNG", sz, 3.0f, z * (0.7f + 0.3f * kl_sign + 0.06f * sin_turns(t * 0.21f)), 1);
        g_line(x0 + 10.0f, y0 + sz + 6.0f, x0 + 10.0f, y0 + sz + 40.0f, 2.2f, 0.6f * z); g_line(x0 + w - 10.0f, y0 + sz + 6.0f, x0 + w - 10.0f, y0 + sz + 40.0f, 2.2f, 0.6f * z);
        for (i = 0; i < 16; i++) {           /* drops gathering on the letters and running off */
            f32 h = twh(8500U + (uint32_t)i), u = fractf(t * (0.25f + 0.2f * h) + h), x = x0 + w * h;
            g_line(x, y0 + sz + 2.0f + 40.0f * u * u, x, y0 + sz + 6.0f + 40.0f * u * u, 1.2f, 0.7f * z * (1.0f - u));
        }
    }
}

/* =========================================================================================================
 * 台中 TAICHUNG (on LAVA, the bass). Tetrapods on the Gaomei shore: every bass note throws one up.
 *   K1 FOLD  more lines of swell          K2 HEAT  it boils: the sea squirms, the turbines race
 *   K3 LEAN  the wind leans on everything K4 SUB   one great slow swell from the deep
 * ========================================================================================================= */
#define TCN 9
static f32 tc_y[TCN], tc_v[TCN], tc_rot[TCN], tc_spl[TCN], tc_blade, tc_idle, tc_crab, tc_swell;
static uint32_t tc_ser[NVOICE];

static SMALL void tc_tetrapod(f32 x, f32 y, f32 s, f32 rot, f32 a)
{
    int k;
    for (k = 0; k < 3; k++) {
        f32 an = rot + (f32)k / 3.0f - 0.25f, ex = x + cos_turns(an) * 13.0f * s, ey = y + sin_turns(an) * 13.0f * s;
        g_line(x, y, ex, ey, 9.0f * s, a);
        g_mode(G_PAINT); g_line(x, y, ex, ey, 9.0f * s - 2.6f, 0.1f * a); g_mode(G_MAX);
        g_ring(ex, ey, 2.4f * s, 1.0f, a * 0.6f);
    }
    g_ring(x, y, 4.2f * s, 1.2f, a);
}

/* TAICHUNG: the shore's own pieces (sun, turbines, tetrapods, crabs, swell) put together eight ways */
enum { TC_SUNY, TC_SUNR, TC_BLADE, TC_WIND, TC_SWELL, TC_SUB, TC_LINE, TC_CRAB, TC_HOP, TC_RATTLE, TC_MIRROR, TC_NIGHT, TC_SPRAY, TC_SUNX,
       TC_PILE, TC_RING, TC_BIGT, TC_FARM, TC_GCRAB, TC_ARMY, TC_TS, TC_NS };
static const f32 TCS[9][TC_NS] = {
    /*  suny   sunr  blade wind  swell sub   line  crab  hop   rattle mirror night spray sunx    pile ring bigt farm gcrab army ts */
    /* TETRAPOD: the breakwater, tetrapods hopping */
    {-40.0f, 0.6f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.6f, 0.0f, 0.0f, 0.0f, 0.0f, 150.0f, 0,0,0,0,0,0, 1.0f},
    /* CRAB: one fiddler crab fills the shore, waving its big claw */
    {-34.0f, 0.8f, 0.6f, 0.0f, 0.3f, 0.0f, 0.4f, 0.0f, 0.8f, 0.0f, 0.6f, 0.0f, 0.0f, 52.0f,  0,0,0,0,1,0, 0.8f},
    /* TURBINE: the offshore wind farm, rows of them out to sea */
    {-50.0f, 0.45f, 2.6f, 0.3f, 0.8f, 0.0f, 0.8f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 196.0f, 0,0,0,1,0,0, 1.0f},
    /* SEAWIND: the tetrapods heaped into a pile, the sea smashing over */
    {-10.0f, 0.8f, 2.2f, 1.6f, 1.7f, 0.2f, 1.2f, 0.0f, 0.6f, 0.3f, 0.0f, 0.0f, 0.0f, 196.0f, 1,0,0,0,0,0, 1.0f},
    /* SUNSET: one giant turbine sweeping across a giant sun */
    {  6.0f, 1.9f, 0.5f, 0.0f, 0.3f, 0.0f, 0.4f, 0.0f, 0.9f, 0.0f, 0.8f, 0.0f, 0.0f, 120.0f, 0,0,1,0,0,0, 1.0f},
    /* MUD: a crab army marching over the flat */
    {  4.0f, 1.0f, 0.4f, 0.0f, 0.1f, 0.0f, 0.25f, 0.0f, 0.7f, 0.0f, 0.5f, 0.0f, 0.0f, 100.0f, 0,0,0,0,0,1, 0.8f},
    /* GRAVEL: the tetrapods circle the sun like a clock */
    { -8.0f, 1.2f, 0.8f, 0.2f, 0.6f, 0.0f, 0.6f, 0.0f, 0.7f, 0.4f, 0.0f, 0.0f, 0.0f, 120.0f, 0,1,0,0,0,0, 1.0f},
    /* WAVE: giant tetrapods riding a storm swell */
    {  0.0f, 0.8f, 1.4f, 0.4f, 1.8f, 0.5f, 1.2f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.6f, 150.0f, 0,0,0,0,0,0, 1.7f},
    /* TYPHOON: night, the turbine farm spinning flat out, the tetrapod ring thrown round by the storm */
    {-60.0f, 0.4f, 3.4f, 2.0f, 2.0f, 0.4f, 1.0f, 0.0f, 1.4f, 0.6f, 0.0f, 1.0f, 0.9f, 196.0f, 0,1,0,1,0,0, 1.3f},
};
SMALL static void tc_crabf(f32 x, f32 y, f32 s, f32 st, f32 claw, f32 a)
{
    int j;
    g_mode(G_PAINT); g_ellipse(x, y, 5.0f * s, 3.2f * s, 0.0f, s > 1.5f ? 0.1f : 0.9f); g_mode(G_MAX);
    if (s > 1.5f) { f32 xy[24]; g_disc(x - 1.5f * s, y + 0.5f * s, 0.5f * s, 0.25f * a); g_disc(x + 1.5f * s, y + 0.5f * s, 0.5f * s, 0.25f * a); for (j = 0; j < 12; j++) { xy[j * 2] = x + cos_turns((f32)j / 12.0f) * 5.0f * s; xy[j * 2 + 1] = y + sin_turns((f32)j / 12.0f) * 3.2f * s; } g_poly(xy, 12, 1, 0.5f * s, a); }
    for (j = -1; j <= 1; j += 2) {
        g_line(x + (f32)j * 4.0f * s, y + 1.0f * s, x + (f32)j * 8.0f * s, y + (4.0f + st * (f32)j) * s, 0.5f + 0.5f * s, a);
        g_line(x + (f32)j * 3.0f * s, y + 2.0f * s, x + (f32)j * 6.0f * s, y + (6.0f - st * (f32)j) * s, 0.5f + 0.5f * s, a);
    }
    g_line(x - 2.0f * s, y - 3.0f * s, x - 2.0f * s, y - 6.0f * s, 0.4f + 0.5f * s, a); g_line(x + 2.0f * s, y - 3.0f * s, x + 2.0f * s, y - 6.0f * s, 0.4f + 0.5f * s, a);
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
        g_mode(G_PAINT); g_ellipse(cx, cy, 4.6f * s, 2.8f * s, 0.0f, 0.1f); g_mode(G_MAX);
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
static f32 tc_st[TC_NS], tc_crabk;
SMALL void tw_taichung_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, fold = vis->k[0], heat = vis->k[1], lean = vis->k[2], sub = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), wind, sw, xy[34], sunx = 150.0f, suny, sunr;
    int i, j, nf = 2 + (int)(fold * 7.99f);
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
            if (vis->v[i].on) { tc_v[n] -= (150.0f + 110.0f * tw_vel(&vis->v[i])) * (0.6f + 0.4f * tc_st[TC_HOP]); tc_spl[n] = 0.0f; tc_idle = 3.0f; }
        }
    }
    tw_style(tc_st, TCS[vis->algo < 9 ? vis->algo : 0], TC_NS, vis);
    wind = (lean - 0.3f) * 1.4f + tc_st[TC_WIND];
    heat = sat(heat * tc_st[TC_SWELL]) + 0.5f * maxf(0.0f, tc_st[TC_SWELL] - 1.0f);
    sub = sat(sub + tc_st[TC_SUB]);
    sunx = tc_st[TC_SUNX];
    suny = 104.0f + tc_st[TC_SUNY]; sunr = 30.0f * tc_st[TC_SUNR];
    if (tc_st[TC_CRAB] > 0.4f && tc_crab < 0.0f) tc_crab = 0.0f;   /* CRAB, MUD: somebody is always crossing */
    tc_idle -= dt;
    if (tc_idle <= 0.0f) { tc_idle = 4.0f + 4.0f * rng_f(vis->rng); if (tc_crab < 0.0f) tc_crab = 0.0f; else tc_v[(int)(rng_f(vis->rng) * 8.99f)] -= 60.0f; }
    tc_blade += dt * (0.08f + 0.9f * vis->k[1] + 0.3f * lev) * tc_st[TC_BLADE];
    tc_swell += dt * 0.05f;
    sw = sub * 20.0f * (0.5f + 0.5f * sin_turns(tc_swell));

    /* the sun going down over the strait */
    if (tc_st[TC_NIGHT] > 0.02f) tw_stars(40, 9400U, 110.0f, t, 0.6f * tc_st[TC_NIGHT]);
    g_glow(sunx, suny + 4.0f, 80.0f * tc_st[TC_SUNR], (0.22f + 0.25f * lev) * (1.0f - 0.6f * tc_st[TC_NIGHT]));
    g_mode(G_PAINT); g_disc(sunx, suny, sunr, (0.5f + 0.2f * lev) * (1.0f - 0.5f * tc_st[TC_NIGHT])); g_mode(G_MAX);
    g_ring(sunx, suny, sunr, 1.2f, 0.9f);
    g_mode(G_PAINT); g_rect(0.0f, 118.0f, 240.0f, 122.0f, 0.0f); g_mode(G_MAX);
    g_line(0.0f, 118.0f, 240.0f, 118.0f, 1.0f, 0.5f);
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
            g_mode(G_PAINT); g_line(120.0f, 240.0f, 120.0f + wind * 3.0f, suny - 4.0f, 3.4f, 0.12f * bg); g_mode(G_MAX);
            for (j = 0; j < 3; j++) {
                f32 an = tc_blade * 0.6f + (f32)j / 3.0f, ex = 120.0f + cos_turns(an) * 104.0f * bg, ey = suny - 4.0f + sin_turns(an) * 104.0f * bg;
                g_line(120.0f, suny - 4.0f, ex, ey, 5.0f, bg * 0.95f);
                g_mode(G_PAINT); g_line(120.0f + cos_turns(an) * 8.0f, suny - 4.0f + sin_turns(an) * 8.0f, ex, ey, 2.4f, 0.12f * bg); g_mode(G_MAX);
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
        if (tc_st[TC_NIGHT] > 0.02f) {   /* GRAVEL: the red lights on top, all blinking together */
            f32 bk = sat(sin_turns(t * 0.5f) * 4.0f);
            g_glow(x + wind * 1.5f, hy - 2.0f, 7.0f, 0.5f * bk * tc_st[TC_NIGHT]); g_disc(x + wind * 1.5f, hy - 2.0f, 1.8f, bk * tc_st[TC_NIGHT]);
        }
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
        for (j = 0; j < 10; j++) { f32 yy = ry - sunr + (f32)j * sunr * 0.2f, q = (yy - ry) / sunr, w = sunr * (q * q < 1.0f ? sqrtfx(1.0f - q * q) : 0.0f); if (yy > 119.0f) g_line(sunx - w, yy, sunx + w, yy, 2.4f, 0.4f * tc_st[TC_MIRROR]); }
    }
    /* the swell: FOLD lines of it, leaning with the wind, one big one from under with SUB */
    for (i = 0; i < nf; i++) {
        f32 u = ((f32)i + 0.5f) / (f32)nf, y = 124.0f + 62.0f * u * (0.4f + 0.6f * u), amp = (1.0f + 4.0f * u) * (0.6f + 1.6f * heat);
        for (j = 0; j < 17; j++) {
            f32 x = (f32)j * 15.0f, q = (x - 120.0f) * (1.0f / 80.0f), ph = (f32)j * 0.17f - t * (0.1f + 0.5f * heat) * (0.6f + 0.4f * u) + u * 1.7f, s1 = sin_turns(ph);
            xy[j * 2] = x + wind * 3.0f * (s1 + 1.0f) * u;
            xy[j * 2 + 1] = y - amp * (s1 + 0.4f * sin_turns(ph * 2.7f + 0.3f)) - sw * u / (1.0f + q * q);
        }
        g_poly(xy, 17, 0, 1.0f + 0.6f * u, minf(0.8f, (0.2f + 0.3f * u) * tc_st[TC_LINE]));
    }
    for (i = 0; i < 12; i++) {                   /* the sun on the water */
        f32 h = twh(9100U + (uint32_t)i), y = 121.0f + 50.0f * h, w = (4.0f + 16.0f * h) * tc_st[TC_SUNR];
        g_line(sunx - w + 6.0f * sin_turns(t * 0.2f + h * 5.0f), y, sunx + w, y, 1.2f, 0.45f * (0.4f + 0.6f * sin_turns(t * (0.4f + 0.5f * h) + h * 8.0f)));
    }
    /* the tetrapods: the back row lies there, the front nine are the notes */
    for (i = 0; i < 8; i++) tc_tetrapod(16.0f + (f32)i * 30.0f, 204.0f - sw * 0.25f + 3.0f * twh(9200U + (uint32_t)i), 0.78f, twh(9300U + (uint32_t)i), 0.45f * (1.0f - sat(tc_st[TC_PILE] + tc_st[TC_RING] + tc_st[TC_GCRAB] * 0.8f + tc_st[TC_ARMY] * 0.6f + (tc_st[TC_TS] - 1.0f))));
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
            for (j = -2; j <= 2; j++) g_line(x + (f32)j * 5.0f, by + 8.0f, x + (f32)j * (9.0f + 14.0f * q) + wind * 10.0f * q, by + 8.0f - (22.0f - absf((f32)j) * 5.0f) * sin_turns(q * 0.5f), 1.2f, 0.8f * (1.0f - q));
            tc_spl[i] += dt * 1.8f;
        }
        tc_tetrapod(x, by + tc_y[i] - tc_st[TC_RATTLE] * 1.6f * absf(sin_turns(t * 2.3f + (f32)i * 0.61f)), ss, tc_rot[i], (0.6f + 0.4f * sat(-tc_y[i] * 0.1f)) * (1.0f - 0.75f * tc_st[TC_GCRAB] - 0.5f * tc_st[TC_ARMY]));
    }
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
    if (tc_st[TC_ARMY] > 0.02f)                 /* MUD: the whole flat is crabs, marching sideways */
        for (i = 0; i < 16; i++) {
            f32 h = twh(9700U + (uint32_t)i), r = (f32)(i & 3), u = fractf(t * (0.03f + 0.01f * h) + h);
            tc_crabf(-24.0f + 290.0f * u, 150.0f + r * 18.0f + 6.0f * h, 0.8f + 0.35f * r, sin_turns(t * 2.5f + h * 3.0f), sat(lev * 2.0f) * (f32)(i & 1), 0.9f * tc_st[TC_ARMY]);
        }
    if (tc_st[TC_GCRAB] > 0.02f) {              /* CRAB: one of them walks up close and waves at you */
        f32 g = tc_st[TC_GCRAB], cl = maxf(sat(lev * 2.5f), heldm ? 1.0f : 0.0f);
        tc_crabk += dt * (cl * 6.0f - tc_crabk) * 6.0f;
        tc_crabf(138.0f + 6.0f * sin_turns(t * 0.11f), 178.0f, 7.0f * g, 0.6f * sin_turns(t * 0.7f), sat(tc_crabk * 0.2f) + 0.15f * sin_turns(t * 0.4f), 0.95f * g);
    }
}

/* =========================================================================================================
 * 恆春 HENGCHUN (on TWANG, the plucked strings). The moon over the old town is a yueqin, the moon lute:
 * every note is one of its strings.
 *   K1 DAMP  a cloud lies on the strings      K2 PICK  where along the string the plectrum is
 *   K3 TONE  fat strings .. hair-thin ones    K4 BUZZ  the bridge end rattles; the downslope wind gets up
 * ========================================================================================================= */
static f32 hg_amp[NVOICE], hg_idle, hg_on, hg_pk, hg_pkv, hg_damp, hg_pick;
static uint32_t hg_ser[NVOICE];

/* HENGCHUN's eight sounds re-make the same night: where the moon-lute sits and how big, the downslope wind, stars, onions, the gate */
enum { HG_MX, HG_MY, HG_RR, HG_WIND, HG_STARS, HG_ONION, HG_GLOW, HG_GATE, HG_ANG, HG_BEAM, HG_GATES, HG_FIELD, HG_SPIN, HG_GBIG, HG_NS };
static const f32 HGS[8][HG_NS] = {
    /*           mx      my      rr     wind   stars onion glow   gate  ang    beam */
    /* HARP: the moon is the lute, hung over the old town */
    /* HARP   */ {100.0f, 108.0f, 1.0f,  0.0f,  1.0f, 0.0f, 0.0f,  0.0f,  0.0f,  0.0f, 0,0,0,0},
    /* NYLON: all four gates of the old town in a row, the lute small and high */
    /* NYLON  */ {120.0f,  80.0f, 0.55f, -0.3f, 1.9f, 0.0f, 0.2f,  0.4f, -0.05f, 0.0f, 1,0,0,0},
    /* TWELVE: onion season, the whole field of them bobbing to the strings */
    /* TWELVE */ {150.0f,  66.0f, 0.6f,  0.3f,  1.0f, 0.0f, 0.0f,  0.0f,  0.04f, 0.0f, 0,1,0,0},
    /* SITAR: the downslope wind has the lute itself, turning it slowly over and over */
    /* SITAR  */ {120.0f, 104.0f, 0.72f, 1.6f,  0.6f, 0.5f, 0.0f,  0.0f,  0.0f,  0.0f, 0,0,1,0},
    /* BANJO: right up at the south gate, its wall and roof fill the night */
    /* BANJO  */ {120.0f,  58.0f, 0.5f,  0.2f,  0.6f, 0.0f, 0.4f,  0.6f, -0.02f, 0.0f, 0,0,0,1},
    /* KOTO: the lute stands straight up over the lit gate */
    /* KOTO   */ {164.0f, 120.0f, 0.7f, -0.2f,  1.2f, 0.0f, 0.0f,  1.0f, -0.14f, 0.0f, 0,0,0,0},
    /* BASS: a huge moon just rising behind the gate */
    /* BASS   */ { 96.0f, 176.0f, 1.5f,  0.2f,  0.8f, 0.0f, 0.5f,  0.3f,  0.03f, 0.0f, 0,0,0,0},
    /* BOW: it lies down along the horizon, the neck pointing out to sea */
    /* BOW    */ { 62.0f, 120.0f, 0.9f,  0.5f,  1.6f, 0.0f, -0.1f, 0.0f,  0.1086f, 0.0f, 0,0,0,0},
};
static f32 hg_st[HG_NS], hg_spa;
#define GX(d) (gx + (d) * s)
#define GYP(d) (base - 26.0f * s + (d) * s)
#define B(d) (base - (d) * s)
SMALL static void hg_gate(f32 gx, f32 base, f32 s, f32 lamp, f32 al)
{
    int i;
    g_dim(al);
        if (lamp > 0.02f) { g_glow(GX(39.0f), B(8.0f), 22.0f * s, 0.45f * lamp); g_glow(GX(39.0f), GYP(-12.0f), 14.0f * s, 0.3f * lamp); }   /* KOTO: a lamp lit in the gate */
        g_mode(G_PAINT); g_rect(GX(0.0f), GYP(0.0f), 78.0f * s, 26.0f * s, 0.06f); g_rect(GX(12.0f), GYP(-20.0f), 54.0f * s, 14.0f * s, 0.04f); g_mode(G_MAX);
        g_line(GX(0.0f), GYP(0.0f), GX(0.0f), B(0.0f), 1.2f, 0.8f); g_line(GX(78.0f), GYP(0.0f), GX(78.0f), B(0.0f), 1.2f, 0.8f);
        for (i = 0; i < 8; i++) { f32 x = GX((f32)i * 10.0f); g_line(x, GYP(0.0f), x + 6.0f * s, GYP(0.0f), 1.2f, 0.85f); g_line(x, GYP(0.0f), x, GYP(-4.0f), 1.0f, 0.85f); g_line(x + 6.0f * s, GYP(0.0f), x + 6.0f * s, GYP(-4.0f), 1.0f, 0.85f); g_line(x, GYP(-4.0f), x + 6.0f * s, GYP(-4.0f), 1.0f, 0.85f); }
        g_arc(GX(39.0f), B(0.0f), 11.0f * s, 0.5f, 1.0f, 1.3f, 0.9f);
        g_mode(G_PAINT); g_rect(GX(29.0f), B(9.0f), 20.0f * s, 9.0f * s, 0.0f); g_disc(GX(39.0f), B(9.0f), 10.0f * s, 0.0f); g_mode(G_MAX);
        g_arc(GX(39.0f), B(9.0f), 10.0f * s, 0.5f, 1.0f, 1.3f, 0.9f); g_line(GX(29.0f), B(9.0f), GX(29.0f), B(0.0f), 1.2f, 0.9f); g_line(GX(49.0f), B(9.0f), GX(49.0f), B(0.0f), 1.2f, 0.9f);
        for (i = 0; i < 4; i++) g_line(GX(6.0f), GYP(7.0f) + (f32)i * 5.0f * s, GX(72.0f), GYP(7.0f) + (f32)i * 5.0f * s, 0.8f, 0.14f);
        g_line(GX(16.0f), GYP(-5.0f), GX(16.0f), GYP(-18.0f), 1.0f, 0.7f); g_line(GX(62.0f), GYP(-5.0f), GX(62.0f), GYP(-18.0f), 1.0f, 0.7f);
        g_line(GX(6.0f), GYP(-17.0f), GX(72.0f), GYP(-17.0f), 1.6f, 0.9f); g_line(GX(6.0f), GYP(-17.0f), GX(-1.0f), GYP(-21.0f), 1.3f, 0.9f); g_line(GX(72.0f), GYP(-17.0f), GX(79.0f), GYP(-21.0f), 1.3f, 0.9f);
        g_line(GX(14.0f), GYP(-26.0f), GX(64.0f), GYP(-26.0f), 1.6f, 0.9f); g_line(GX(6.0f), GYP(-17.0f), GX(14.0f), GYP(-26.0f), 1.0f, 0.6f); g_line(GX(72.0f), GYP(-17.0f), GX(64.0f), GYP(-26.0f), 1.0f, 0.6f);
        g_dim(1.0f);
}
#undef GX
#undef GYP
#undef B
SMALL void tw_hengchun_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, damp = vis->k[0], pick = vis->k[1], tone = vis->k[2], buzz = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), mx, my, R, ux = 0.776f, uy = -0.631f, nx = 0.631f, ny = 0.776f;
    f32 bx, by, ex = 216.0f, ey = 14.0f, L, gust, wb;
    int i, j;

    tw_style(hg_st, HGS[vis->algo & 7], HG_NS, vis);
    mx = hg_st[HG_MX]; my = hg_st[HG_MY]; R = 60.0f * hg_st[HG_RR];
    hg_spa += dt * 0.045f * hg_st[HG_SPIN];   /* SITAR: turning over in the wind; afterwards it settles back upright */
    if (hg_st[HG_SPIN] < 0.5f) hg_spa += ((f32)(int)(hg_spa + 0.5f) - hg_spa) * minf(1.0f, dt * 1.2f);
    mx += 26.0f * hg_st[HG_SPIN] * sin_turns(t * 0.031f); my += 12.0f * hg_st[HG_SPIN] * sin_turns(t * 0.047f);
    ux = cos_turns(-0.1086f + hg_st[HG_ANG] + hg_spa); uy = sin_turns(-0.1086f + hg_st[HG_ANG] + hg_spa); nx = -uy; ny = ux;
    bx = mx - ux * 34.0f * hg_st[HG_RR]; by = my - uy * 34.0f * hg_st[HG_RR];
    ex = mx + ux * 149.5f * (0.3f + 0.7f * hg_st[HG_RR]); ey = my + uy * 149.5f * (0.3f + 0.7f * hg_st[HG_RR]);   /* the neck always runs straight out of the body, wherever it sits */
    wb = sat(buzz + hg_st[HG_WIND]);             /* the downslope wind: SITAR blows it hard, NYLON and KOTO calm it */
    gust = sin_turns(t * 0.07f) * 0.6f + sin_turns(t * 0.19f) * 0.4f + wb * 0.8f;
    if (hg_st[HG_ONION] > 0.5f && hg_on < 0.0f) hg_on = 0.0f;          /* TWELVE: one onion after another goes rolling through town */

    if (vis->fresh) {
        for (i = 0; i < NVOICE; i++) { hg_ser[i] = vis->v[i].serial; hg_amp[i] = 0.0f; }
        hg_idle = 0.8f; hg_on = -1.0f; hg_pk = hg_pkv = 0.0f; hg_damp = damp; hg_pick = pick;
    }
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != hg_ser[i]) {
            hg_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) { hg_amp[i] = 0.6f + 0.4f * tw_vel(&vis->v[i]); hg_pkv += 30.0f; hg_idle = 3.0f; }
        }
    hg_idle -= dt;
    if (hg_idle <= 0.0f) { hg_idle = 5.0f + 4.0f * rng_f(vis->rng); if (hg_on < 0.0f) hg_on = 0.0f; }   /* quiet: the wind rolls an onion through town */
    tw_ease(&hg_damp, damp, 4.0f, dt);
    tw_ease(&hg_pick, pick, 6.0f, dt);
    spring_z(&hg_pk, &hg_pkv, 0.0f, 14.0f, 0.3f, dt);
    L = sqrtfx((ex - bx) * (ex - bx) + (ey - by) * (ey - by));

    tw_stars(22 + (int)(10.0f * hg_st[HG_STARS]), 9501U, 150.0f, t, minf(1.0f, 0.45f * hg_st[HG_STARS]));
    if (hg_st[HG_BEAM] > 0.02f)   /* BANJO: festival lights from behind the town, swinging across the sky */
        for (i = 0; i < 4; i++) {
            f32 a = -0.25f + 0.09f * sin_turns(t * (0.07f + 0.02f * (f32)i) + (f32)i * 0.27f), x0 = 40.0f + (f32)i * 52.0f;
            g_beam(x0, 222.0f, x0 + cos_turns(a) * 260.0f, 222.0f + sin_turns(a) * 260.0f, 3.0f, 30.0f, 0.18f * hg_st[HG_BEAM] * (0.7f + 0.3f * lev), 0.0f, 0.0f);
        }
    /* the neck, going up out of the moon: frets, the peg box, four pegs */
    g_line(mx + ux * R + nx * 4.0f, my + uy * R + ny * 4.0f, ex + nx * 4.0f, ey + ny * 4.0f, 1.3f, 0.8f);
    g_line(mx + ux * R - nx * 4.0f, my + uy * R - ny * 4.0f, ex - nx * 4.0f, ey - ny * 4.0f, 1.3f, 0.8f);
    for (i = 0; i < 7; i++) {
        f32 d = R + 8.0f + (f32)i * (9.0f - (f32)i * 0.5f), x = mx + ux * d, y = my + uy * d;
        g_line(x - nx * 4.0f, y - ny * 4.0f, x + nx * 4.0f, y + ny * 4.0f, 1.4f, 0.6f);
    }
    for (i = 0; i < 4; i++) {
        f32 d = L - 34.0f + (f32)(i / 2) * 11.0f, sd = (i & 1) ? 1.0f : -1.0f, x = bx + ux * d, y = by + uy * d;
        g_line(x + nx * 4.0f * sd, y + ny * 4.0f * sd, x + nx * 15.0f * sd, y + ny * 15.0f * sd, 2.6f, 0.85f);
        g_disc(x + nx * 15.0f * sd, y + ny * 15.0f * sd, 2.0f, 0.9f);
    }
    g_arc(ex + ux * 3.0f, ey + uy * 3.0f, 5.0f, 0.35f, 1.05f, 1.6f, 0.85f);
    /* the moon that is its body */
    g_glow(mx, my, R * 1.7f, maxf(0.0f, 0.16f + 0.25f * lev + 0.25f * hg_st[HG_GLOW]));
    g_mode(G_PAINT); g_disc(mx, my, R, 0.1f + 0.1f * lev); g_mode(G_MAX);
    g_ring(mx, my, R, 1.8f, 1.0f);
    g_ring(mx, my, R - 5.0f, 1.0f, 0.3f);
    g_arc(mx - 22.0f, my - 26.0f, 9.0f, 0.1f, 0.6f, 1.0f, 0.25f); g_arc(mx + 26.0f, my + 22.0f, 12.0f, 0.55f, 1.0f, 1.0f, 0.25f); g_arc(mx - 30.0f, my + 18.0f, 6.0f, 0.0f, 0.5f, 1.0f, 0.25f);
    g_line(bx - nx * 15.0f, by - ny * 15.0f, bx + nx * 15.0f, by + ny * 15.0f, 3.4f, 0.9f);               /* the bridge */
    /* the strings */
    for (i = 0; i < NVOICE; i++) {
        f32 o = ((f32)i - 3.5f) * 3.1f, e = sat(vis->v[i].env), a, w = lerpf(2.6f, 0.8f, tone), sgn = sin_turns(t * 6.5f + (f32)i * 0.37f), xy[30], p = 0.12f + 0.76f * hg_pick;
        hg_amp[i] = maxf(e * hg_amp[i], hg_amp[i] - dt * (0.6f + 3.0f * hg_damp));
        a = (2.0f + 7.0f * hg_amp[i]) * maxf(e, hg_amp[i] * 0.6f) * (1.0f - 0.6f * hg_damp);
        for (j = 0; j < 15; j++) {
            f32 u = (f32)j / 14.0f, sh = u < p ? u / p : (1.0f - u) / (1.0f - p), d = a * sh * sgn, k = 1.0f - u * 0.55f;
            if (j > 0 && j < 5) d += buzz * 2.6f * ((j & 1) ? 1.0f : -1.0f) * maxf(e, 0.15f) * (0.5f + 0.5f * sin_turns(t * 9.0f + (f32)i));
            xy[j * 2] = bx + ux * L * u + nx * (o * k + d);
            xy[j * 2 + 1] = by + uy * L * u + ny * (o * k + d);
        }
        g_poly(xy, 15, 0, w, 0.3f + 0.7f * maxf(e, hg_amp[i]));
    }
    {   /* the plectrum, where PICK puts it; it jumps when a string is struck */
        f32 d = L * (0.12f + 0.76f * hg_pick), x = bx + ux * d + nx * (17.0f - hg_pk), y = by + uy * d + ny * (17.0f - hg_pk), q[6];
        q[0] = x - nx * 3.0f; q[1] = y - ny * 3.0f; q[2] = x + nx * 8.0f + ux * 5.0f; q[3] = y + ny * 8.0f + uy * 5.0f; q[4] = x + nx * 8.0f - ux * 5.0f; q[5] = y + ny * 8.0f - uy * 5.0f;
        g_mode(G_PAINT); g_fill(q, 3, 0.6f); g_mode(G_MAX); g_poly(q, 3, 1, 1.0f, 1.0f);
    }
    if (hg_damp > 0.02f) {                      /* the cloud that mutes them */
        f32 d = L * (0.04f + 0.42f * hg_damp), x = bx + ux * d, y = by + uy * d;
        for (j = -2; j <= 2; j++) {
            f32 cx = x + nx * (f32)j * 9.0f + 2.0f * sin_turns(t * 0.05f + (f32)j * 0.2f), cy = y + ny * (f32)j * 9.0f, r = 9.0f - absf((f32)j) * 1.5f;
            g_mode(G_PAINT); g_disc(cx, cy, r, 0.06f); g_mode(G_MAX);
            g_arc(cx, cy, r, 0.5f, 1.0f, 1.0f, 0.5f * sat(hg_damp * 4.0f));
        }
    }
    /* the south gate of the old town, grass in the downslope wind */
    g_line(0.0f, 222.0f, 240.0f, 222.0f, 1.0f, 0.4f);
    {   /* one gate, four gates in a row, or the one gate huge */
        f32 g4 = hg_st[HG_GATES], gb = hg_st[HG_GBIG], g1 = maxf(0.0f, 1.0f - g4 - gb - 0.75f * hg_st[HG_FIELD]);
        if (g1 > 0.02f) hg_gate(150.0f, 222.0f, 1.0f, hg_st[HG_GATE], g1);
        if (g4 > 0.02f) for (i = 0; i < 4; i++) hg_gate(6.0f + (f32)i * 60.0f, 222.0f, 0.6f, hg_st[HG_GATE], g4);
        if (gb > 0.02f) hg_gate(120.0f - 39.0f * 2.7f, 246.0f, 2.7f, hg_st[HG_GATE], gb);
    }
    for (i = 0; i < 16; i++) {
        f32 x = 6.0f + (f32)i * 9.4f, h = 8.0f + 10.0f * twh(9600U + (uint32_t)i), g = (gust + 0.5f * sin_turns(t * 0.4f - (f32)i * 0.06f)) * (4.0f + 9.0f * wb + 3.0f);
        g_line(x, 222.0f, x - g * 0.4f, 222.0f - h * 0.6f, 1.0f, 0.5f); g_line(x - g * 0.4f, 222.0f - h * 0.6f, x - g, 222.0f - h, 1.0f, 0.5f);
    }
    for (i = 0; i < 5; i++) {
        f32 h = twh(9700U + (uint32_t)i), x = 260.0f - fractf(h + t * (0.2f + 0.3f * h) * (0.4f + wb)) * 320.0f, y = 170.0f + 40.0f * twh(9710U + (uint32_t)i);
        g_line(x, y, x + 18.0f + 30.0f * wb, y - 1.0f, 1.0f, 0.12f + 0.2f * wb);
    }
    if (hg_st[HG_FIELD] > 0.02f)                /* TWELVE: the onion field, row on row; each string bounces its own column */
        for (j = 0; j < 4; j++) {
            f32 rs = 0.55f + 0.3f * (f32)j, y0 = 176.0f + (f32)j * (11.0f + 4.0f * (f32)j), sp = 22.0f * rs, ph = (f32)(j & 1) * 0.5f;
            int n = (int)(250.0f / sp) + 2;
            for (i = 0; i < n; i++) {
                f32 x = ((f32)i + ph) * sp - 8.0f, e = hg_amp[(i + j * 3) & 7], hop = 9.0f * rs * e * absf(sin_turns(t * 1.6f + (f32)i * 0.13f)), y = y0 - hop, r = 6.0f * rs, sw = (gust * 3.0f + 2.0f * sin_turns(t * 0.3f + (f32)i * 0.21f)) * rs, al = hg_st[HG_FIELD];
                g_mode(G_PAINT); g_ellipse(x, y, r, r * 0.86f, 0.0f, 0.1f); g_mode(G_MAX);
                g_ellipse(x, y, r, r * 0.86f, 1.0f * rs + 0.4f, al * (0.6f + 0.4f * e));
                g_arc(x, y, r * 0.55f, 0.55f, 0.85f, 0.8f, 0.4f * al);
                g_line(x - r * 0.45f, y - r * 0.72f, x, y - r * 1.3f, 1.0f, 0.8f * al); g_line(x + r * 0.45f, y - r * 0.72f, x, y - r * 1.3f, 1.0f, 0.8f * al);
                g_line(x, y - r * 1.3f, x - 2.0f * rs + sw, y - r * 2.9f, 1.0f, 0.8f * al); g_line(x, y - r * 1.3f, x + 2.5f * rs + sw * 1.2f, y - r * 2.5f, 1.0f, 0.7f * al);
                g_line(x - r * 0.3f, y + r * 0.85f, x - r * 0.4f, y + r * 1.2f, 0.8f, 0.5f * al); g_line(x + r * 0.3f, y + r * 0.85f, x + r * 0.4f, y + r * 1.2f, 0.8f, 0.5f * al);
            }
        }
    if (hg_on >= 0.0f) {
        f32 x = 252.0f - 280.0f * hg_on, y = 216.0f - absf(sin_turns(hg_on * 5.0f)) * 5.0f, a = -hg_on * 9.0f;
        hg_on += dt * 0.13f * (1.0f + 0.8f * hg_st[HG_ONION] + wb);
        if (hg_on > 1.0f) hg_on = -1.0f;
        g_mode(G_PAINT); g_disc(x, y, 5.5f, 0.2f); g_mode(G_MAX);
        g_ring(x, y, 5.5f, 1.2f, 0.95f);
        g_arc(x, y, 3.2f, a, a + 0.4f, 0.9f, 0.6f);
        g_line(x + cos_turns(a) * 5.5f, y + sin_turns(a) * 5.5f, x + cos_turns(a) * 9.5f, y + sin_turns(a) * 9.5f, 1.2f, 0.9f);
    }
}

/* =========================================================================================================
 * 高雄 KAOHSIUNG (on TURBO, the eighties synth). The harbour at dusk: the honeycomb towers of the music
 * centre, the 85 tower, the light rail along the quay.
 *   K1 CHORUS  more lines of light on the water   K2 TAPE   the picture slips and tears like worn tape
 *   K3 GLARE   the low sun grows                  K4 DRIVE  the tram goes faster
 * ========================================================================================================= */
static f32 kh_cell[12], kh_tram, kh_idle, kh_ferry, kh_slip, kh_slipt;
static uint32_t kh_ser[NVOICE];

static SMALL void kh_hex(f32 cx, f32 cy, f32 r, f32 lit)
{
    f32 p[12];
    int k;
    for (k = 0; k < 6; k++) { p[k * 2] = cx + cos_turns((f32)k / 6.0f) * r; p[k * 2 + 1] = cy + sin_turns((f32)k / 6.0f) * r; }
    g_mode(G_PAINT); g_fill(p, 6, 0.06f + 0.86f * lit); g_mode(G_MAX);
    g_poly(p, 6, 1, 1.2f, 0.9f);
    if (lit > 0.05f) g_glow(cx, cy, r * 2.4f, 0.4f * lit);
}

/* KAOHSIUNG's eight sounds play with the harbour's pieces: the twelve honeycomb cells of the music centre, the 85
 * tower, the light rail, the Cijin ferry. The cells come off the towers into a wall, a ring, a karaoke bar, a
 * river of lights; the tower or the ferry steps up close; the tram runs its whole circle line. */
enum { KH_SUNY, KH_SUNA, KH_CELLS, KH_CHASE, KH_TRAM, KH_FERRY, KH_REFL, KH_ROWS, KH_TOWER, KH_WAVE, KH_SX, KH_SPREAD, KH_SWEEP, KH_LANT,
       KH_Q, KH_WALL, KH_RING, KH_ROW, KH_RIV, KH_T85, KH_LOOP, KH_FZ, KH_NS };
static const f32 KHS[8][KH_NS] = {
    /*              suny  suna  cells chase tram  ferry refl  rows  tower wave  sx     spread sweep lant  q       wall  ring  row   riv   t85   loop  fz */
    /* PORT: the harbour, the sun going down behind the music centre */
    /* PORT      */ { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 150.0f, 0.0f, 0.0f, 0.0f, 158.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f},
    /* PIER: right up against the music centre: its honeycomb fills the sky */
    /* PIER      */ {40.0f, 0.4f, 0.2f, 0.0f, 0.6f, 0.0f, 1.2f, 0.0f, 0.0f, 0.5f, 120.0f, 0.0f, 0.6f, 0.0f, 196.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},
    /* LIGHTRAIL: the circle line: the tram runs right round the whole picture */
    /* LIGHTRAIL */ {-14.0f, 0.8f, 0.0f, 0.0f, 1.6f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 120.0f, 0.4f, 0.0f, 0.0f, 132.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f, 1.0f, 1.0f},
    /* FERRY: down at the water: the Cijin ferry big in front, the city a thin line behind */
    /* FERRY     */ {-40.0f, 1.0f, 0.0f, 0.0f, 0.5f, 1.0f, 1.0f, 3.0f, 0.0f, 1.6f, 70.0f, 0.0f, 0.0f, 0.0f, 96.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.5f, 0.0f, 3.0f},
    /* NEON: the light show: the cells lift off and turn in one great ring */
    /* NEON      */ {62.0f, 0.0f, 0.2f, 0.0f, 1.0f, 0.0f, 1.3f, 0.0f, 0.6f, 1.0f, 150.0f, 0.0f, 1.0f, 0.0f, 196.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.6f, 0.0f, 1.0f},
    /* KARAOKE: the cells in one row like a lyric bar, a ball hopping along them */
    /* KARAOKE   */ {62.0f, 0.0f, 0.12f, 0.0f, 0.7f, 0.0f, 1.2f, 0.0f, 0.4f, 0.8f, 150.0f, 0.0f, 0.0f, 0.0f, 158.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.6f, 0.0f, 1.0f},
    /* NIGHTMKT: the 85 tower, huge, every floor lit */
    /* NIGHTMKT  */ {62.0f, 0.0f, 0.45f, 0.0f, 1.6f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 150.0f, 0.0f, 0.0f, 0.0f, 200.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.62f, 0.0f, 1.0f},
    /* LOVERIVER: the cells come down onto the Love River and float off as lanterns */
    /* LOVERIVER */ {62.0f, 0.0f, 0.2f, 0.0f, 0.6f, 0.0f, 2.2f, 2.0f, 0.6f, 0.6f, 150.0f, 0.0f, 0.0f, 0.0f, 106.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.7f, 0.0f, 1.0f},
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
            if (vis->v[i].on) { kh_cell[tw_pc(&vis->v[i])] = 1.0f; kh_idle = 3.0f; }
        }
    kh_idle -= dt;
    if (kh_idle <= 0.0f) { kh_idle = 5.0f + 4.0f * rng_f(vis->rng); if (kh_ferry < 0.0f) kh_ferry = 0.0f; else kh_cell[(int)(rng_f(vis->rng) * 11.99f)] = 0.5f; }
    kh_tram = fractf(kh_tram + dt * (0.05f + 0.5f * drive + 0.1f * lev) * kh_st[KH_TRAM]);
    kh_slipt -= dt;
    if (kh_slipt <= 0.0f) { kh_slipt = 0.08f + 0.7f * rng_f(vis->rng) * (1.2f - tape); kh_slip = tape > 0.03f ? rng_s(vis->rng) * tape * 8.0f * (rng_f(vis->rng) < 0.4f ? 1.0f : 0.15f) : 0.0f; }
    g_origin(kh_slip, 0.0f);

    /* the sun low over the strait */
    if (suna > 0.02f) {
        g_glow(sx, sy, sr * 3.0f, (0.2f + 0.3f * glare + 0.15f * lev) * suna);
        g_mode(G_PAINT); g_disc(sx, sy, sr, (0.45f + 0.4f * glare) * suna); g_mode(G_MAX);
        g_ring(sx, sy, sr, 1.2f, 0.9f * suna);
    }
    if (suna < 0.98f) tw_stars(22, 9900U, Q - 30.0f, t, 0.5f * (1.0f - suna));   /* after dark */
    g_mode(G_PAINT); g_rect(-10.0f, Q, 260.0f, 90.0f, 0.0f); g_mode(G_MAX);
    /* the 85 tower; NIGHTMKT: huge, in the middle */
    if (kh_st[KH_T85] > 0.05f) {
        f32 ts = kh_st[KH_T85], x = lerpf(204.0f, 128.0f, sat((ts - 1.0f) * 1.6f));
#define TX(v) (x + ((v) - x) * ts)
#define TY(v) (Q - (158.0f - (v)) * ts)
        g_mode(G_PAINT); g_rect(TX(x - 13.0f), TY(118.0f), 9.0f * ts, 40.0f * ts, 0.05f); g_rect(TX(x + 4.0f), TY(118.0f), 9.0f * ts, 40.0f * ts, 0.05f); g_rect(TX(x - 13.0f), TY(98.0f), 26.0f * ts, 20.0f * ts, 0.05f); g_rect(TX(x - 5.0f), TY(60.0f), 10.0f * ts, 38.0f * ts, 0.05f); g_mode(G_MAX);
        g_line(TX(x - 13.0f), Q, TX(x - 13.0f), TY(98.0f), 1.2f, 0.85f); g_line(TX(x + 13.0f), Q, TX(x + 13.0f), TY(98.0f), 1.2f, 0.85f);
        g_line(TX(x - 4.0f), Q, TX(x - 4.0f), TY(118.0f), 1.0f, 0.7f); g_line(TX(x + 4.0f), Q, TX(x + 4.0f), TY(118.0f), 1.0f, 0.7f); g_line(TX(x - 4.0f), TY(118.0f), TX(x + 4.0f), TY(118.0f), 1.0f, 0.7f);
        g_line(TX(x - 13.0f), TY(98.0f), TX(x - 5.0f), TY(98.0f), 1.2f, 0.85f); g_line(TX(x + 13.0f), TY(98.0f), TX(x + 5.0f), TY(98.0f), 1.2f, 0.85f);
        g_line(TX(x - 5.0f), TY(98.0f), TX(x - 5.0f), TY(60.0f), 1.2f, 0.85f); g_line(TX(x + 5.0f), TY(98.0f), TX(x + 5.0f), TY(60.0f), 1.2f, 0.85f);
        g_line(TX(x - 5.0f), TY(60.0f), TX(x), TY(52.0f), 1.2f, 0.85f); g_line(TX(x + 5.0f), TY(60.0f), TX(x), TY(52.0f), 1.2f, 0.85f); g_line(TX(x), TY(52.0f), TX(x), TY(38.0f), 1.0f, 0.8f);
        g_disc(TX(x), TY(38.0f), 1.2f * ts, 0.5f + 0.5f * sin_turns(t * 0.6f));
        for (i = 0; i < 9; i++) g_line(TX(x - 3.0f), TY(64.0f + (f32)i * 4.0f), TX(x + 3.0f), TY(64.0f + (f32)i * 4.0f), 0.8f * maxf(1.0f, ts * 0.8f), minf(1.0f, 0.2f + 0.2f * sin_turns(t * 0.1f + (f32)i * 0.3f) + kh_st[KH_TOWER] * (0.45f + 0.15f * sin_turns(t * 0.7f + (f32)i * 0.9f))));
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
        f32 ww = kh_st[KH_WALL], wr = kh_st[KH_RING], wo = kh_st[KH_ROW], wv = kh_st[KH_RIV], sum = ww + wr + wo + wv, k0 = minf(1.0f, sum), kn = sum > 0.001f ? 1.0f / sum : 0.0f;
        for (i = 0; i < 12; i++) {
            f32 px = 0.0f, py = 0.0f, pr = 0.0f;
            if (ww > 0.0f) { int c = i % 4, r = i / 4; px += ww * (61.0f + (f32)c * 39.5f); py += ww * (44.0f + (f32)r * 45.6f + ((c & 1) ? 22.8f : 0.0f)); pr += ww * 25.5f; }
            if (wr > 0.0f) { f32 a = (f32)i / 12.0f + kh_rot; px += wr * (120.0f + 82.0f * cos_turns(a)); py += wr * (92.0f + 64.0f * sin_turns(a)); pr += wr * (11.0f + 2.0f * sin_turns(a)); }
            if (wo > 0.0f) { px += wo * (11.0f + (f32)i * 19.8f); py += wo * 84.0f; pr += wo * 9.6f; }
            if (wv > 0.0f) { f32 h = twh(9970U + (uint32_t)i), u = fractf(h + t * (0.012f + 0.008f * h)); px += wv * (-20.0f + 280.0f * u); py += wv * (Q + 22.0f + 96.0f * twh(9980U + (uint32_t)i) * (0.5f + 0.5f * u) + 2.0f * sin_turns(t * 0.3f + h * 6.0f)); pr += wv * (5.0f + 5.0f * u); }
            if (k0 > 0.0f) { cxs[i] = lerpf(cxs[i], px * kn, k0); cys[i] = lerpf(cys[i], py * kn, k0); kh_r[i] = lerpf(kh_r[i], pr * kn, k0); }
        }
        if (wo > 0.02f) {                    /* KARAOKE: the ball hops along the bar, lighting each cell it lands on */
            f32 pos = fractf(kh_ball / 12.0f) * 12.0f; int c = (int)pos; f32 u = pos - (f32)c;
            f32 x0 = cxs[c], x1 = cxs[(c + 1) % 12], bx = c == 11 ? x0 : lerpf(x0, x1, u), by = 84.0f - 14.0f - 24.0f * sin_turns(u * 0.5f) * (c == 11 ? 0.0f : 1.0f);
            g_disc(bx, by, 4.0f, wo); g_glow(bx, by, 14.0f, 0.4f * wo);
            kh_cell[c] = maxf(kh_cell[c], wo * (1.0f - u));
            for (j = 0; j < 12; j++) g_line(cxs[j] - 6.0f, 84.0f + 18.0f, cxs[j] + 6.0f, 84.0f + 18.0f, 2.0f, wo * (0.25f + 0.5f * kh_show[j]));   /* the words, as bars */
        }
    }
    for (i = 0; i < 12; i++) {                   /* what each cell shows: its note, the city's own lights, a lyric running along */
        f32 run = fractf(t * 0.3f) * 13.0f - 0.5f, ch = sat(1.0f - absf((f32)i - run) * 0.8f);
        kh_show[i] = maxf(kh_cell[i], kh_st[KH_CELLS] * (0.6f + 0.4f * sin_turns(t * (0.2f + 0.05f * (f32)(i % 5)) + (f32)i * 0.71f)) + kh_st[KH_CHASE] * 0.8f * ch + kh_st[KH_SWEEP] * 0.9f * sat(1.0f - absf(cxs[i] + (cys[i] - 120.0f) * 0.5f - (fractf(t * 0.22f) * 220.0f - 20.0f)) * (1.0f / 16.0f)));
        kh_hex(cxs[i], cys[i], kh_r[i], sat(kh_show[i]));
    }
    for (i = 0; i < 3; i++) g_arc(126.0f + (f32)i * 15.0f, Q, 9.0f - (f32)i, 0.5f, 1.0f, 1.3f, 0.8f);
    for (i = 0; i < 4; i++) { f32 x = 168.0f + (f32)i * 5.0f; g_line(x, Q, x, Q - 6.0f - 5.0f * twh(9800U + (uint32_t)i), 2.6f, 0.35f); }
    /* the quay and the light rail */
    g_line(-10.0f, Q, 250.0f, Q, 1.3f, 0.8f);
    g_line(-10.0f, Q + 7.0f, 250.0f, Q + 7.0f, 1.0f, 0.4f);
    if (kh_st[KH_LOOP] < 0.98f) { g_dim(1.0f - kh_st[KH_LOOP]);
    {
        f32 x = -70.0f + 380.0f * kh_tram, y = Q + 6.0f;
        for (j = 0; j < 2; j++) {
            f32 cx = x + (f32)j * 31.0f;
            g_mode(G_PAINT); g_rect(cx, y - 10.0f, 29.0f, 9.0f, 0.3f); g_mode(G_MAX);
            g_line(cx + 2.0f, y - 10.0f, cx + 27.0f, y - 10.0f, 1.2f, 1.0f); g_line(cx, y - 1.0f, cx + 29.0f, y - 1.0f, 1.2f, 1.0f);
            g_line(cx, y - 8.0f, cx, y - 1.0f, 1.2f, 1.0f); g_line(cx + 29.0f, y - 8.0f, cx + 29.0f, y - 1.0f, 1.2f, 1.0f);
            for (i = 0; i < 4; i++) { g_mode(G_PAINT); g_rect(cx + 3.0f + (f32)i * 6.4f, y - 8.5f, 4.6f, 3.6f, 0.9f); g_mode(G_MAX); }
        }
        g_line(x + 44.0f, y - 10.0f, x + 40.0f, y - 15.0f, 1.0f, 0.8f); g_line(x + 40.0f, y - 15.0f, x + 46.0f, y - 15.0f, 1.0f, 0.8f);
        g_glow(x + 62.0f, y - 4.0f, 9.0f, 0.6f);
    }
    g_dim(1.0f); }
    if (kh_st[KH_LOOP] > 0.02f) {          /* LIGHTRAIL: the circle line, the tram going right round it */
        f32 lp = kh_st[KH_LOOP], rx = 104.0f, ry = 62.0f, cx = 120.0f, cy = 150.0f;
        g_ellipse(cx, cy, rx, ry, 1.2f, 0.5f * lp); g_ellipse(cx, cy, rx - 6.0f, ry - 5.0f, 1.0f, 0.35f * lp);
        for (j = 0; j < 40; j++) { f32 a = (f32)j / 40.0f; g_line(cx + cos_turns(a) * (rx - 7.0f), cy + sin_turns(a) * (ry - 6.0f), cx + cos_turns(a) * (rx + 1.0f), cy + sin_turns(a) * (ry + 1.0f), 0.8f, 0.25f * lp); }
        for (j = 0; j < 5; j++) {             /* five cars, nose to tail */
            f32 a = kh_tram - (f32)j * 0.034f, a2 = a - 0.03f, x0 = cx + cos_turns(a) * (rx - 3.0f), y0 = cy + sin_turns(a) * (ry - 2.5f), x1 = cx + cos_turns(a2) * (rx - 3.0f), y1 = cy + sin_turns(a2) * (ry - 2.5f);
            f32 dx = x1 - x0, dy = y1 - y0, l = sqrtfx(dx * dx + dy * dy) + 0.001f, nx = -dy / l, ny = dx / l;
            f32 q[8] = {x0 + nx * 5.0f, y0 + ny * 5.0f, x1 + nx * 5.0f, y1 + ny * 5.0f, x1 - nx * 5.0f, y1 - ny * 5.0f, x0 - nx * 5.0f, y0 - ny * 5.0f};
            g_mode(G_PAINT); g_fill(q, 4, 0.3f * lp); g_mode(G_MAX); g_poly(q, 4, 1, 1.1f, lp);
            for (i = 1; i < 4; i++) g_disc(lerpf(x0, x1, (f32)i / 4.0f), lerpf(y0, y1, (f32)i / 4.0f), 1.3f, 0.95f * lp);
            if (j == 0) g_glow(x0, y0, 12.0f, 0.6f * lp);
        }
    }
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
                g_line(cxs[i] - w, y, cxs[i] + w, y, 1.4f, minf(1.0f, kh_show[i] * 0.7f * (0.5f + 0.5f * sin_turns(t * 0.9f + (f32)j * 0.3f + (f32)i))));
            }
    for (j = 0; j < 7; j++) {
        f32 y = Q + 13.0f + (f32)j * 8.0f, w = sr * (0.5f + 0.12f * (f32)j);
        g_line(sx - w, y, sx + w, y, 1.3f, (0.25f + 0.4f * glare) * suna * (0.5f + 0.5f * sin_turns(t * 0.5f + (f32)j * 0.37f)));
    }
    if (kh_st[KH_LANT] > 0.02f)   /* LOVERIVER: little lights drifting down the river, each with its own reflection */
        for (i = 0; i < 18; i++) {
            f32 h = twh(9950U + (uint32_t)i), u = fractf(t * (0.012f + 0.01f * h) + h * 3.0f), x = -10.0f + 260.0f * u, y = Q + 14.0f + 60.0f * twh(9960U + (uint32_t)i) + 1.5f * sin_turns(t * 0.3f + h * 6.0f);
            f32 a = kh_st[KH_LANT] * (0.6f + 0.4f * sin_turns(t * (0.5f + h) + h * 9.0f));
            g_glow(x, y - 2.0f, 10.0f, 0.45f * a); g_mode(G_PAINT); g_rect(x - 3.0f, y - 6.0f, 6.0f, 6.0f, 0.5f * a); g_mode(G_MAX); g_poly((f32[]){x - 3.5f, y, x - 3.5f, y - 6.0f, x, y - 9.0f, x + 3.5f, y - 6.0f, x + 3.5f, y}, 5, 0, 1.0f, a); g_line(x, y + 3.0f, x, y + 10.0f, 1.2f, 0.4f * a);
        }
    if (kh_ferry >= 0.0f) {                     /* the Cijin ferry */
        f32 fz = kh_st[KH_FZ], x = lerpf(240.0f + 40.0f * fz - (240.0f + 80.0f * fz) * kh_ferry, 120.0f - 64.0f * sin_turns(t * 0.035f), sat(fz - 1.5f)), y = lerpf(210.0f, Q + 92.0f + 3.0f * sin_turns(t * 0.3f), sat(fz - 1.5f)), p[8];
        kh_ferry += dt * 0.06f / fz;
        if (kh_ferry > 1.0f) kh_ferry = -1.0f;
        p[0] = x - (20.0f) * fz; p[1] = y - (6.0f) * fz; p[2] = x + (18.0f) * fz; p[3] = y - (6.0f) * fz; p[4] = x + (14.0f) * fz; p[5] = y; p[6] = x - (15.0f) * fz; p[7] = y;
        g_mode(G_PAINT); g_fill(p, 4, 0.3f); g_rect(x - (10.0f) * fz, y - (13.0f) * fz, 22.0f, 7.0f, 0.2f); g_mode(G_MAX);
        g_poly(p, 4, 1, 1.1f, 0.9f); g_line(x - (10.0f) * fz, y - (13.0f) * fz, x + (12.0f) * fz, y - (13.0f) * fz, 1.1f, 0.9f); g_line(x - (10.0f) * fz, y - (13.0f) * fz, x - (10.0f) * fz, y - (6.0f) * fz, 1.0f, 0.9f); g_line(x + (12.0f) * fz, y - (13.0f) * fz, x + (12.0f) * fz, y - (6.0f) * fz, 1.0f, 0.9f);
        for (j = 0; j < 4; j++) g_disc(x - (6.0f) * fz + (f32)j * 5.0f, y - (9.5f) * fz, 1.0f, 1.0f);
        for (j = 1; j < 4; j++) g_line(x + (16.0f) * fz + (f32)j * 7.0f, y + ((f32)j * 1.5f) * fz, x + (22.0f) * fz + (f32)j * 12.0f, y + ((f32)j * 2.5f) * fz, 1.0f, 0.5f / (f32)j);
    }
    if (tape > 0.25f) {                         /* the tear running down a worn tape */
        f32 y = fractf(t * 0.21f) * 250.0f - 5.0f;
        g_mode(G_PAINT); g_rect(-10.0f, y, 260.0f, 1.0f + 5.0f * tape, 0.0f); g_mode(G_MAX);
        g_line(-10.0f, y, 250.0f, y, 1.0f, 0.25f * tape);
    }
    g_origin(0.0f, 0.0f);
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
static const f32 GTS[8][GT_NS] = {
    /*              speed beacon signs run   dog   pix   wob   tx     rain  night ts    tox     toy     ntr   queue dogs  staff beams hops */
    /* TRUCK: seven in the evening, here it comes down the lane */
    /* TRUCK     */ {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.3f, 1.0f, 120.0f, 196.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f},
    /* BEEPER: dark, and its beacon throws great turning beams right across the lane */
    /* BEEPER    */ {0.5f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f, 0.8f, 1.0f, 120.0f, 196.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f},
    /* BAPU: the lane's black dog, huge in front, trotting; the truck small behind */
    /* BAPU      */ {0.5f, 0.2f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.4f, 0.55f, 168.0f, 196.0f, 0.0f, 0.0f, 3.0f, 0.0f, 0.0f, 0.0f},
    /* RINGTONE: the tune itself, written out on a staff across the sky as it plays */
    /* RINGTONE  */ {0.8f, 0.0f, 0.6f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f, 1.0f, 120.0f, 196.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f},
    /* DOORBELL: it stops, and the whole lane stands in a queue with its bags, throwing them in one by one */
    /* DOORBELL  */ {0.0f, 0.3f, 0.2f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.6f, 0.8f, 178.0f, 196.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f},
    /* GAMEBOY: an 8-bit game: rubbish bags come along the road and the truck jumps them */
    /* GAMEBOY   */ {1.2f, 0.0f, 0.0f, 0.0f, 0.0f, 4.0f, 0.3f, 0.0f, 0.0f, 0.5f, 0.7f, 76.0f, 196.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    /* SCOOTER: late for it: the truck roars past right in your face */
    /* SCOOTER   */ {3.0f, 0.3f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.3f, 1.9f, 104.0f, 236.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f},
    /* CROSSWALK: three of them in a row, a parade of trucks */
    /* CROSSWALK */ {0.6f, 0.6f, 0.4f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.7f, 0.52f, 210.0f, 196.0f, 2.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f},
};
static f32 gt_st[GT_NS], gt_runt, gt_qt, gt_bag[3], gt_stf;
/* the truck itself, drawn about its own pivot (120, 196) placed at (x, y) and scaled by s */
static void gt_truck(f32 x, f32 y, f32 s, f32 shape, f32 lev, f32 t)
{
    int i, j;
    gt_tx = x; gt_ty = y; gt_ts = s;
    {
        f32 hop = 14.0f * shape;
        g_mode(G_PAINT); g_rect(GX(60.0f + gt_wob * 0.4f), GY(150.0f + gt_y), 80.0f * gt_ts, 46.0f * gt_ts, 0.1f); g_rect(GX(143.0f + gt_wob * 0.5f), GY(160.0f + gt_y), 43.0f * gt_ts, 36.0f * gt_ts, 0.1f); g_mode(G_MAX);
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
        gt_l(118.0f, 150.0f, 118.0f, 142.0f, 1.4f, 1.0f); gt_l(118.0f, 142.0f, 108.0f, 134.0f - 3.0f * lev, 1.4f, 1.0f); gt_l(118.0f, 142.0f, 110.0f, 148.0f + 2.0f * lev, 1.4f, 1.0f); gt_l(108.0f, 134.0f - 3.0f * lev, 110.0f, 148.0f + 2.0f * lev, 1.2f, 1.0f);
        for (i = 0; i < 3; i++) {
            f32 wx = (i == 0 ? 78.0f : i == 1 ? 102.0f : 166.0f), wy = 198.0f + minf(0.0f, gt_hop) * 0.3f;
            wx = GX(wx); wy = GY(wy);
            g_mode(G_PAINT); g_disc(wx, wy, 11.0f * gt_ts, 0.12f); g_mode(G_MAX);
            g_ring(wx, wy, 11.0f * gt_ts, 2.2f * maxf(0.7f, gt_ts), 1.0f); g_ring(wx, wy, 4.0f * gt_ts, 1.2f, 0.8f);
            for (j = 0; j < 4; j++) { f32 a = gt_wh + (f32)j * 0.25f; g_line(wx + cos_turns(a) * 4.0f * gt_ts, wy + sin_turns(a) * 4.0f * gt_ts, wx + cos_turns(a) * 9.5f * gt_ts, wy + sin_turns(a) * 9.5f * gt_ts, 1.0f, 0.6f); }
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
            }
        }
    tw_style(gt_st, GTS[vis->algo & 7], GT_NS, vis);
    if (gt_st[GT_DOG] > 0.5f && gt_dog < 0.0f) gt_dog = 0.0f;           /* BAPU: the dog of the lane keeps up with it */
    gt_runt += dt * gt_st[GT_RUN] * 0.55f;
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
            if (twh(11100U + (uint32_t)(id & 255)) < gt_st[GT_NIGHT]) { g_mode(G_PAINT); g_rect(x + 26.0f, 66.0f, 18.0f, 22.0f, 0.3f * gt_st[GT_NIGHT]); g_mode(G_MAX); g_line(x + 35.0f, 66.0f, x + 35.0f, 88.0f, 1.0f, 0.3f); }
        }
    /* the street going by: arcade pillars, shop signs, the floor above */
    g_line(0.0f, 98.0f, 240.0f, 98.0f, 1.0f, 0.25f);
    g_line(0.0f, 112.0f, 240.0f, 112.0f, 1.0f, 0.2f);
    for (i = -1; i < 6; i++) {
        f32 x = (f32)i * 52.0f + 52.0f - fractf(gt_scroll * 0.5f / 52.0f) * 52.0f;
        int id = (int)ifloor(gt_scroll * 0.5f / 52.0f) + i, kind = (int)(twh(11000U + (uint32_t)(id & 255)) * 2.99f);
        g_line(x, 112.0f, x, G, 2.0f, 0.3f);
        g_rect(x + 5.0f, 60.0f + 8.0f * (f32)kind, 1.0f, 38.0f - 8.0f * (f32)kind, 0.2f);
        g_line(x + 5.0f, 62.0f + 8.0f * (f32)kind, x + 17.0f, 62.0f + 8.0f * (f32)kind, 1.0f, 0.35f); g_line(x + 17.0f, 62.0f + 8.0f * (f32)kind, x + 17.0f, 96.0f, 1.0f, 0.35f); g_line(x + 5.0f, 96.0f, x + 17.0f, 96.0f, 1.0f, 0.35f);
        for (j = 0; j < 3 - kind / 2; j++) { f32 yy = 68.0f + 8.0f * (f32)kind + (f32)j * 9.0f; g_line(x + 8.0f, yy, x + 14.0f, yy, 1.4f, 0.4f); g_line(x + 11.0f, yy - 2.5f, x + 11.0f, yy + 3.0f, 1.2f, 0.4f); }
        g_line(x + 24.0f, 120.0f, x + 46.0f, 120.0f, 1.0f, 0.2f);
        if (gt_st[GT_SIGNS] > 0.02f) g_glow(x + 11.0f, 79.0f + 4.0f * (f32)kind, 13.0f, 0.45f * gt_st[GT_SIGNS] * sat(sin_turns(t * 1.1f - (f32)(id & 7) * 0.17f) * 3.0f));   /* RINGTONE: the signs light up one after another */ g_line(x + 24.0f, 120.0f, x + 24.0f, G, 1.0f, 0.12f); g_line(x + 46.0f, 120.0f, x + 46.0f, G, 1.0f, 0.12f);
    }
    g_line(0.0f, G + 6.0f, 240.0f, G + 6.0f, 1.2f, 0.5f);
    for (i = 0; i < 6; i++) { f32 x = (f32)i * 48.0f + 48.0f - fractf(gt_scroll / 48.0f) * 48.0f; g_line(x, G + 20.0f, x + 20.0f, G + 20.0f, 1.6f, 0.3f); }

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
        if (r->toss < 0.0f) { g_line(x, y - 24.0f, x + 8.0f, y - 20.0f, 1.4f, 0.95f); g_disc(x + 10.0f, y - 15.0f, 4.2f, 0.9f); g_line(x + 10.0f, y - 19.0f, x + 11.5f, y - 22.0f, 1.0f, 0.9f); }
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
        g_line(x - 6.0f * ds, y - 9.0f * ds, x + 6.0f * ds, y - 9.0f * ds, 4.6f * ds, 0.95f);
        g_line(x - 5.0f * ds, y - 8.0f * ds, x - 5.0f * ds + st * ds, y, 1.4f * ds, 0.95f); g_line(x + 5.0f * ds, y - 8.0f * ds, x + 5.0f * ds - st * ds, y, 1.4f * ds, 0.95f);
        g_disc(x + 9.5f * ds, y - 13.0f * ds, 3.2f * ds, 0.95f); g_line(x + 11.0f * ds, y - 12.0f * ds, x + 15.0f * ds, y - 11.0f * ds, 2.0f * ds, 0.95f);
        g_line(x + 8.0f * ds, y - 15.5f * ds, x + 6.5f * ds, y - 19.0f * ds, 1.4f * ds, 0.95f);
        g_line(x - 7.0f * ds, y - 10.0f * ds, x - 11.0f * ds, y - (15.0f - 2.5f * sin_turns(t * 2.8f)) * ds, 1.3f * ds, 0.95f);
        if (big > 0.3f) {                    /* close up: an eye, a tongue out with the trot */
            g_mode(G_PAINT); g_disc(x + 10.5f * ds, y - 14.0f * ds, 0.7f * ds, 0.0f); g_mode(G_MAX); g_disc(x + 10.7f * ds, y - 14.2f * ds, 0.25f * ds, big);
            g_line(x + 13.0f * ds, y - 10.5f * ds, x + 13.5f * ds, y - (8.0f - 0.5f * sin_turns(t * 2.8f)) * ds, 1.2f * ds, 0.7f * big);
        }
    }
    /* the truck, facing the way it is going; CROSSWALK: a whole convoy of them */
    {
        int k, nt = 1 + (int)(gt_st[GT_NTR] + 0.5f);
        for (k = nt - 1; k >= 0; k--) {
            f32 on = k ? sat(gt_st[GT_NTR] - (f32)(k - 1)) : 1.0f, ts = gt_st[GT_TS] * (k ? on : 1.0f);
            if (on < 0.05f) continue;
            gt_truck(gt_st[GT_TOX] + gt_st[GT_TX] - (f32)k * 152.0f * gt_st[GT_TS] + 3.0f * sin_turns(t * 0.4f + (f32)k), gt_st[GT_TOY], ts, shape, lev, t + (f32)k * 0.3f);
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
            g_line(x, y - 24.0f * sz, x + 6.0f, y - 19.0f * sz, 1.4f, a); g_disc(x + 7.0f, y - 14.0f * sz, 4.0f * sz, 0.9f * qa); g_line(x + 7.0f, y - 18.0f * sz, x + 8.0f, y - 21.0f * sz, 1.0f, 0.9f * qa);
            g_line(x + 1.5f, y - 33.0f * sz, x + 1.5f + 2.5f * sin_turns(t * 0.3f + (f32)i * 0.4f), y - 33.0f * sz, 0.8f, 0.0f);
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
    if (gt_st[GT_STAFF] > 0.02f) {       /* RINGTONE: the tune (the one every lane knows) written out on a staff */
        static const int8_t TUNE[] = {9, 8, 9, 8, 9, 5, 7, 6, 4, -1, 0, 2, 4, 5, -1, 2, 4, 5, 6, -1};
        f32 sa = gt_st[GT_STAFF], y0 = 26.0f, dy = 7.0f, w = 25.0f;
        int nn = (int)(sizeof TUNE / sizeof TUNE[0]);
        gt_stf += dt * (14.0f + 20.0f * lev);
        for (i = 0; i < 5; i++) g_line(0.0f, y0 + (f32)i * dy, 240.0f, y0 + (f32)i * dy, 1.0f, 0.45f * sa);
        g_line(16.0f, y0 - 6.0f, 16.0f, y0 + 4.0f * dy + 6.0f, 1.0f, 0.4f * sa);
        for (i = 0; i < 12; i++) {
            int id = (int)ifloor(gt_stf / w) + i, nv = TUNE[((id % nn) + nn) % nn];
            f32 x = 240.0f - (f32)i * w + fractf(gt_stf / w) * w - 4.0f, y = y0 + 4.0f * dy - (f32)nv * dy * 0.5f + 2.0f, hit = sat(1.0f - absf(x - 196.0f) * 0.05f);
            if (nv < 0 || x < 22.0f) continue;
            g_mode(G_PAINT); g_ellipse(x, y, 4.2f, 3.0f, 0.0f, (0.3f + 0.7f * hit) * sa); g_mode(G_MAX); g_ellipse(x, y, 4.2f, 3.0f, 1.0f, sa);
            g_line(x + 3.8f, y, x + 3.8f, y - 20.0f, 1.0f, sa);
            if (y > y0 + 4.0f * dy + 1.0f) g_line(x - 7.0f, y, x + 7.0f, y, 1.0f, 0.6f * sa);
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
            g_line(x, y, x + 30.0f + 40.0f * h, y, 1.2f, 0.4f * sat(gt_st[GT_TS] - 1.4f));
        }
    if (gt_st[GT_RAIN] > 0.02f) {   /* BEEPER: rain, and the beacon again in the wet road */
        f32 bk = 0.5f + 0.5f * sin_turns(t * 5.3f);
        for (i = 0; i < 60; i++) { f32 h = twh(11200U + (uint32_t)i), y = fractf(twh(11300U + (uint32_t)i) + t * (0.7f + 0.3f * h)) * 250.0f - 8.0f, x = h * 260.0f - y * 0.15f; g_line(x, y, x - 1.2f, y + 7.0f, 0.9f, 0.3f * gt_st[GT_RAIN]); }
        for (i = 0; i < 6; i++) g_line(gt_st[GT_TOX] + 42.0f + gt_st[GT_TX] - 10.0f + (f32)i, G + 10.0f + (f32)i * 3.0f, gt_st[GT_TOX] + 42.0f + gt_st[GT_TX] + 10.0f - (f32)i, G + 10.0f + (f32)i * 3.0f, 1.4f, 0.5f * gt_st[GT_RAIN] * bk * (1.0f - (f32)i / 7.0f));
        for (i = 0; i < 4; i++) g_line(gt_st[GT_TOX] + 66.0f + gt_st[GT_TX] - 8.0f, G + 12.0f + (f32)i * 4.0f, gt_st[GT_TOX] + 66.0f + gt_st[GT_TX] + 12.0f, G + 12.0f + (f32)i * 4.0f, 1.2f, 0.35f * gt_st[GT_RAIN] * (1.0f - (f32)i / 5.0f));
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
        g_line(x, y, x, y - 13.0f - s, 1.4f, a); g_line(x, y - 13.0f - s, x + 6.0f, y - 9.0f - s, 1.6f, a);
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

static void tp_fire(f32 x, f32 y, f32 dir, int n, uint32_t *rng)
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
static const f32 TPS[8][TP_NS] = {
    /*            sx      sy      sr    scale stack cloud city  dirt  wow   stars fw    bloom chu   chd   hill  bank  bounce sky */
    /* BOOMBAP */ {192.0f,  56.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0,0,0,0},   /* a night in Xinyi */
    /* DUSTY   */ {204.0f,  36.0f, 0.6f, 1.0f, 1.0f, 0.0f, 0.3f, 0.4f, 0.0f, 0.6f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1,0,0,0},   /* the eight tiers come off and lie down as a 4x2 pad grid */
    /* DIGGA   */ {104.0f,  98.0f, 2.3f, 1.0f, 1.0f, 0.0f, 0.2f, 0.0f, 0.0f, 1.3f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0,0,0,0},   /* the seal rises right behind it */
    /* HAZE    */ {120.0f, 100.0f, 1.2f, 1.0f, 1.0f, 0.0f, 0.2f, 0.05f, 0.0f, 0.6f, 0.0f, 0.2f, 0.6f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0,1,0,0},   /* the tiers go round our seal like the hours of a clock */
    /* VINYL   */ {204.0f,  40.0f, 0.7f, 0.96f, 1.0f, 0.0f, 0.5f, 0.0f, 0.0f, 0.6f, 1.0f, 1.6f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0,0,0,0},   /* New Year's Eve: tier after tier fires */
    /* TAPE    */ {190.0f,  58.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.15f, 0.0f, 0.8f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0,0,1,0},  /* the tower goes rubbery and dances, the lights run down */
    /* CRATE   */ {206.0f,  42.0f, 0.65f, 0.84f, 0.95f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.25f, 0.0f, 0.0f, 1.9f, 0.0f, 0.0f, 0.0f, 0,0,0,0}, /* from Elephant Mountain: the hill in front, the city below */
    /* BAP     */ {204.0f,  38.0f, 0.6f, 1.0f, 1.0f, 0.0f, 0.3f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0,0,0,1},  /* the tiers stand in a row as an equaliser, jumping with the beat */
};
static f32 tp_st[TP_NS], tp_fwt, tp_blt, tp_bt, tp_topx;
static int tp_fwk;
static void tp_bloom(f32 x, f32 y, int n, uint32_t *rng)   /* a shell bursting in the sky: everything goes out round */
{
    int k;
    for (k = 0; k < n; k++) {
        TpF *f = &tpf[tp_fi];
        f32 a = (f32)k / (f32)n + 0.03f * rng_f(rng), v = 46.0f + 14.0f * rng_f(rng);
        tp_fi = (tp_fi + 1) % TPF;
        f->x = x; f->y = y; f->vx = cos_turns(a) * v; f->vy = sin_turns(a) * v - 8.0f; f->life = 0.9f + 0.3f * rng_f(rng);
    }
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
    cx = 100.0f + tp_st[TP_WOW] * 5.0f * sin_turns(t * 0.37f);   /* TAPE: the whole print wows */
    tp_fwt += dt * tp_st[TP_FW] * 7.0f;
    while (tp_fwt >= 1.0f) {                     /* New Year's Eve: the tiers fire one after another, bottom to top, then the top goes */
        int q = tp_fwk % 10;
        tp_fwt -= 1.0f; tp_fwk++;
        if (q < 8) { f32 yy = G - (34.0f + (f32)q * 14.0f * tp_st[TP_STACK] + 7.0f) * S; tp_fire(cx - 15.0f * S, yy, -1.0f, 3, vis->rng); tp_fire(cx + 15.0f * S, yy, 1.0f, 3, vis->rng); }
        else if (q == 8) tp_bloom(cx, G - (34.0f + 112.0f * tp_st[TP_STACK] + 46.0f) * S, 18, vis->rng);
    }
    tp_blt += dt * tp_st[TP_BLOOM] * 0.9f;
    if (tp_blt >= 1.0f) { tp_blt -= 1.0f; tp_bloom(24.0f + 192.0f * rng_f(vis->rng), 26.0f + 70.0f * rng_f(vis->rng), 14, vis->rng); }
    tp_bt += dt * tp_st[TP_BOUNCE] * 1.5f;
    if (tp_bt >= 1.0f) { tp_bt -= 1.0f; tp_tv[tp_fwk & 7] += 70.0f; tp_fwk++; }   /* BAP: one tier nods on every beat */
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != tp_ser[i]) {
            tp_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                int d = vis->v[i].note % 12;
                f32 hard = (f32)vis->v[i].vel * (1.0f / 127.0f);
                tp_gl[d] = 1.0f; tp_idle = 3.0f;
                if (TIER[d] >= 0) { tp_tv[TIER[d]] += (40.0f + 130.0f * punch) * (0.4f + 0.6f * hard); tp_lookv += ((f32)TIER[d] - 3.5f) * -2.0f; }
                if (d == 0) { tp_bobv -= 60.0f * hard + 50.0f * punch; tp_ring = 0.0f; }
                if (d == 10) tp_zap = 1.0f;
                if (d == 11) { for (k = 1; k < 8; k += 2) { f32 yy = G - (34.0f + (f32)k * 14.0f + 7.0f) * S; tp_fire(cx - 15.0f * S, yy, -1.0f, 5, vis->rng); tp_fire(cx + 15.0f * S, yy, 1.0f, 5, vis->rng); } }
            }
        }
    tp_idle -= dt;
    if (tp_idle <= 0.0f) {                       /* quiet: the eye blinks, or somebody lets one firework off early */
        tp_idle = 1.8f + 2.6f * rng_f(vis->rng);
        if (rng_f(vis->rng) < 0.6f) tp_blink = 1.0f; else tp_fire(cx + (rng_f(vis->rng) < 0.5f ? -15.0f : 15.0f) * S, G - 120.0f * S, rng_s(vis->rng), 4, vis->rng);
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
        f32 q = tp_st[TP_SR], p[6], op = 1.0f - sin_turns(sat(tp_blink) * 0.5f);
        g_glow(ex, ey, 44.0f * q, 0.14f + 0.2f * lev);
        g_ring(ex, ey, 25.0f * q, 1.6f, 0.9f); g_ring(ex, ey, 21.5f * q, 1.0f, 0.4f);
        p[0] = ex; p[1] = ey - 17.0f * q; p[2] = ex + 15.5f * q; p[3] = ey + 10.0f * q; p[4] = ex - 15.5f * q; p[5] = ey + 10.0f * q;
        g_poly(p, 3, 1, 1.4f, 0.95f);
        g_ellipse(ex, ey + 1.0f * q, 8.0f * q, (0.6f + 3.9f * op) * q, 1.2f, 1.0f);
        if (op > 0.3f) g_disc(ex + (clampf(-tp_look * 0.3f, -3.0f, 3.0f) - 1.0f) * q, ey + (1.0f + clampf(tp_look, -1.6f, 1.6f)) * q, 2.0f * q, 1.0f);
        for (i = 0; i < 5; i++) g_line(ex + ((f32)i - 2.0f) * 3.4f * q, ey - 20.0f * q, ex + ((f32)i - 2.0f) * 4.2f * q, ey - 23.5f * q, 0.9f, 0.5f);
    }
    tw_stars(14, 12001U, 120.0f, t, minf(1.0f, 0.4f * tp_st[TP_STARS]));
    /* the hills behind, the city along the bottom */
    {   /* the hills; CRATE stands on Elephant Mountain, so one of them is right in front */
        f32 hl = tp_st[TP_HILL];
        g_arc(30.0f - 20.0f * (hl - 1.0f), 250.0f + 30.0f * (hl - 1.0f), 90.0f * hl, 0.55f, 0.95f, 1.0f + 0.4f * (hl - 1.0f), 0.25f + 0.3f * (hl - 1.0f));
        g_arc(200.0f, 262.0f, 84.0f, 0.55f, 0.95f, 1.0f, 0.25f);
        if (hl > 1.05f) { g_mode(G_PAINT); g_disc(30.0f - 20.0f * (hl - 1.0f), 250.0f + 30.0f * (hl - 1.0f), 90.0f * hl - 1.5f, 0.03f * (hl - 1.0f)); g_mode(G_MAX); }
    }
    for (i = 0; i < 14; i++) {
        f32 x = 2.0f + (f32)i * 17.2f, h = 8.0f + 26.0f * twh(12100U + (uint32_t)i), w = 12.0f + 4.0f * twh(12200U + (uint32_t)i);
        if (x > cx - 30.0f && x < cx + 18.0f) continue;
        g_mode(G_PAINT); g_rect(x, G - h, w, h, 0.04f); g_mode(G_MAX);
        g_line(x, G, x, G - h, 1.0f, 0.4f); g_line(x, G - h, x + w, G - h, 1.0f, 0.4f); g_line(x + w, G - h, x + w, G, 1.0f, 0.4f);
        for (k = 0; k < (int)(h / 7.0f); k++) g_disc(x + 3.5f + (f32)((i + k) & 1) * 5.0f, G - 4.0f - (f32)k * 7.0f, 0.8f, minf(1.0f, 0.3f + 0.5f * twh((uint32_t)(t * (0.3f + 2.5f * tp_st[TP_CITY])) + (uint32_t)(i * 13 + k)) + 0.2f * tp_st[TP_CITY]));
    }
    g_line(0.0f, G, 240.0f, G, 1.2f, 0.6f);
    if (tp_ring < 1.0f) { g_ellipse(cx, G + 2.0f, 24.0f + 110.0f * tp_ring, 3.0f + 9.0f * tp_ring, 1.3f, 0.8f * (1.0f - tp_ring)); tp_ring += dt * 1.8f; }
    /* a cloud or two going past the top of it */
    for (i = 0; i < 2 + (int)(tp_st[TP_CLOUD] + 0.5f); i++) {   /* HAZE: a whole bank of it */
        f32 x = -50.0f + fractf(tp_cl * (1.0f + 0.15f * (f32)(i & 3)) + (f32)i * 0.37f) * 340.0f, yy = G - (128.0f - (f32)(i % 4) * 30.0f) * S;
        g_arc(x, yy, 9.0f, 0.5f, 1.0f, 1.0f, 0.3f); g_arc(x + 13.0f, yy - 2.0f, 11.0f, 0.5f, 1.0f, 1.0f, 0.3f); g_arc(x + 27.0f, yy, 8.0f, 0.5f, 1.0f, 1.0f, 0.3f); g_line(x - 9.0f, yy, x + 35.0f, yy, 1.0f, 0.3f);
    }
    /* the tower */
    y = G + minf(0.0f, tp_bob) * 0.0f + tp_bob * 0.35f;
    {
        f32 p[8], j1 = dirt * 1.6f;
        p[0] = cx - 22.0f * S; p[1] = y; p[2] = cx + 22.0f * S; p[3] = y; p[4] = cx + 15.0f * S; p[5] = y - 34.0f * S; p[6] = cx - 15.0f * S; p[7] = y - 34.0f * S;
        g_mode(G_PAINT); g_fill(p, 4, 0.06f + 0.7f * tp_gl[0]); g_mode(G_MAX);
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
                X = cx * w0 + (48.0f + (f32)(k & 3) * 48.0f) * wP + (ex + sin_turns(ra) * 62.0f) * wR + (22.0f + (f32)k * 28.0f) * wE;
                Y = yb * w0 + (128.0f - (f32)(k >> 2) * 46.0f - pop * 0.3f) * wP + (ey - cos_turns(ra) * 62.0f + 6.5f) * wR + (G - 14.0f - 110.0f * eq) * wE;
                RR = ra * wR;
                SC = w0 + 1.25f * wP + 0.95f * wR + 0.8f * wE;
                X += wB * kq * kq * 72.0f * sin_turns(t * 0.21f + kq * 0.2f);           /* TAPE: rubber */
                RR += wB * kq * 0.06f * cos_turns(t * 0.21f + kq * 0.2f);
                if (wE > 0.02f) for (i = 0; i < 14; i++) { f32 yy = G - 4.0f - (f32)i * 8.0f; if (yy > Y + 4.0f) g_disc(X, yy, 1.4f, 0.5f * wE * (0.4f + 0.6f * eq)); }   /* BAP: the column under each bar */
                if (wP > 0.02f) { g_mode(G_PAINT); g_rect(X - 21.0f, Y - 30.0f, 42.0f, 38.0f, 0.03f * wP); g_mode(G_MAX); }
            }
            c = cos_turns(RR) * SC; sn = sin_turns(RR) * SC;
            u[0] = -wb; v[0] = 0.0f; u[1] = wb; v[1] = 0.0f; u[2] = wt; v[2] = -13.0f * S - pop * 0.3f; u[3] = -wt; v[3] = v[2];
#define TPX(uu, vv) (X + jx + (uu) * c - (vv) * sn)
#define TPY(uu, vv) (Y + (uu) * sn + (vv) * c)
            for (i = 0; i < 4; i++) { p[i * 2] = TPX(u[i], v[i]); p[i * 2 + 1] = TPY(u[i], v[i]); }
            g_mode(G_PAINT); g_fill(p, 4, 0.05f + 0.85f * g); g_mode(G_MAX);
            g_poly(p, 4, 1, lw, 1.0f);
            g_line(p[6], p[7], TPX(-wt - 3.0f * S, v[2] - 2.5f * S), TPY(-wt - 3.0f * S, v[2] - 2.5f * S), 1.0f, 0.9f); g_line(p[4], p[5], TPX(wt + 3.0f * S, v[2] - 2.5f * S), TPY(wt + 3.0f * S, v[2] - 2.5f * S), 1.0f, 0.9f);
            g_disc(TPX(0.0f, -6.5f * S), TPY(0.0f, -6.5f * S), 1.3f * S * SC, g > 0.3f ? 0.0f : 0.7f);
            if (g > 0.05f) g_glow(TPX(0.0f, -6.5f * S), TPY(0.0f, -6.5f * S), 30.0f * S * SC, 0.35f * g);
            if (k == 7) { tp_topx = TPX(0.0f, v[2]) - cx; }
#undef TPX
#undef TPY
        }
        {
            f32 yt = y - (34.0f + 112.0f * tp_st[TP_STACK]) * S + tp_bob * 0.7f, tip, ocx = cx, sa = 1.0f - sat(tp_st[TP_RING] + tp_st[TP_EQ] + tp_st[TP_PADS] * 0.6f);
            cx += tp_st[TP_BEND] * tp_topx;
            g_dim(sa);
            g_line(cx - 9.0f * S, yt, cx + 9.0f * S, yt, lw, 1.0f); g_line(cx - 9.0f * S, yt, cx - 7.0f * S, yt - 7.0f * S, lw, 1.0f); g_line(cx + 9.0f * S, yt, cx + 7.0f * S, yt - 7.0f * S, lw, 1.0f);
            g_line(cx - 7.0f * S, yt - 7.0f * S, cx + 7.0f * S, yt - 7.0f * S, lw, 1.0f); g_line(cx - 4.0f * S, yt - 7.0f * S, cx - 3.0f * S, yt - 13.0f * S, lw, 1.0f); g_line(cx + 4.0f * S, yt - 7.0f * S, cx + 3.0f * S, yt - 13.0f * S, lw, 1.0f);
            g_line(cx - 3.0f * S, yt - 13.0f * S, cx + 3.0f * S, yt - 13.0f * S, lw, 1.0f);
            tip = yt - 40.0f * S;
            g_line(cx, yt - 13.0f * S, cx, tip, 1.6f, 1.0f);
            g_disc(cx, tip, 1.6f, 0.4f + 0.6f * sin_turns(t * 0.5f));
            if (tp_zap > 0.02f) {                 /* the open hat: the mast takes a spark */
                g_glow(cx, tip, 26.0f, 0.8f * tp_zap);
                for (i = 0; i < 6; i++) { f32 a = (f32)i / 6.0f + t * 0.3f, r0 = 5.0f, r1 = 9.0f + 12.0f * (1.0f - tp_zap); g_line(cx + cos_turns(a) * r0, tip + sin_turns(a) * r0, cx + cos_turns(a + 0.04f) * r1, tip + sin_turns(a + 0.04f) * r1, 1.2f, tp_zap); }
            }
            g_dim(1.0f); cx = ocx;
        }
    }
    if (tp_st[TP_BANK] > 0.02f)                    /* HAZE: plum-rain cloud lies across its middle and the top comes and goes */
        for (i = 0; i < 7; i++) {
            f32 x = -40.0f + fractf(tp_cl * 0.6f + (f32)i * 0.19f) * 320.0f, yy = G - (88.0f + (f32)(i % 3) * 13.0f) * S + 3.0f * sin_turns(t * 0.05f + (f32)i);
            g_mode(G_PAINT); g_ellipse(x, yy, 34.0f, 9.0f, 0.0f, 0.05f * tp_st[TP_BANK]); g_mode(G_MAX);
            g_arc(x - 12.0f, yy, 11.0f, 0.5f, 1.0f, 1.0f, 0.3f * tp_st[TP_BANK]); g_arc(x + 4.0f, yy - 3.0f, 14.0f, 0.5f, 1.0f, 1.0f, 0.3f * tp_st[TP_BANK]); g_arc(x + 21.0f, yy, 10.0f, 0.5f, 1.0f, 1.0f, 0.3f * tp_st[TP_BANK]);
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

