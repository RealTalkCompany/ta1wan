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
static SMALL void px_lead(int algo, f32 a, f32 t, f32 hit, f32 lev, f32 wind)
{
    f32 cx = 120.0f, cy = 58.0f, sw = px_sw;
    int i;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    default:
    case 0:                                      /* CHIME: wind bells under an eave, each with its paper tail */
        g_line(44.0f, 26.0f, 196.0f, 26.0f, 1.4f, 0.55f);
        g_line(44.0f, 26.0f, 34.0f, 32.0f, 1.2f, 0.45f);
        g_line(196.0f, 26.0f, 206.0f, 32.0f, 1.2f, 0.45f);
        for (i = 0; i < 5; i++) {
            f32 x = 60.0f + (f32)i * 30.0f, ph = t * 0.6f + (f32)i * 0.21f;
            f32 d = (wind * 0.12f + sw * (0.6f + 0.2f * (f32)i) + 2.5f * sin_turns(ph)), y = 26.0f;
            f32 bx = x + d * 0.5f, by = y + 16.0f, tail = 16.0f + 4.0f * twh(5U + (uint32_t)i);
            g_line(x, y, bx, by - 7.0f, 1.0f, 0.5f);
            g_arc(bx, by, 7.0f, 0.5f, 1.0f, 1.3f, 0.9f);
            g_line(bx - 7.0f, by, bx + 7.0f, by, 1.2f, 0.9f);
            g_line(bx, by - 2.0f, bx + d * 0.25f, by + 5.0f, 1.0f, 0.7f);
            g_disc(bx + d * 0.25f, by + 5.0f, 1.3f, 0.9f);
            g_line(bx + d * 0.25f, by + 6.0f, bx + d * 0.9f, by + 6.0f + tail, 1.0f, 0.55f);
            g_rect(bx + d * 0.9f - 2.5f, by + 6.0f + tail, 5.0f, 12.0f, 0.35f + 0.5f * hit);
            g_glow(bx, by, 10.0f, 0.25f * hit);
        }
        break;
    case 1: {                                    /* TEMPLE: the great bell on its beam, and the log that strikes it */
        f32 bx = cx + sw * 0.5f, top = 30.0f, lg = cx + 44.0f - 18.0f * hit + sw;
        g_line(72.0f, 24.0f, 168.0f, 24.0f, 2.2f, 0.6f);
        g_line(78.0f, 24.0f, 78.0f, 98.0f, 1.6f, 0.4f);
        g_line(162.0f, 24.0f, 162.0f, 98.0f, 1.6f, 0.4f);
        g_line(cx, 24.0f, bx, top, 1.4f, 0.7f);
        g_arc(bx, top + 16.0f, 16.0f, 0.5f, 1.0f, 1.8f, 1.0f);
        g_line(bx - 16.0f, top + 16.0f, bx - 20.0f, top + 50.0f, 1.8f, 1.0f);
        g_line(bx + 16.0f, top + 16.0f, bx + 20.0f, top + 50.0f, 1.8f, 1.0f);
        g_line(bx - 23.0f, top + 50.0f, bx + 23.0f, top + 50.0f, 2.2f, 1.0f);
        g_line(bx - 17.0f, top + 26.0f, bx + 17.0f, top + 26.0f, 1.0f, 0.5f);
        g_line(bx - 19.0f, top + 42.0f, bx + 19.0f, top + 42.0f, 1.0f, 0.5f);
        for (i = 0; i < 4; i++) g_disc(bx - 9.0f + (f32)i * 6.0f, top + 34.0f, 1.2f, 0.6f);
        g_line(lg, top + 38.0f, lg + 34.0f, top + 38.0f, 4.0f, 0.8f);
        g_line(lg + 8.0f, 24.0f, lg + 8.0f, top + 36.0f, 1.0f, 0.35f);
        g_line(lg + 28.0f, 24.0f, lg + 28.0f, top + 36.0f, 1.0f, 0.35f);
        for (i = 0; i < 3; i++) g_ring(bx, top + 34.0f, 26.0f + (f32)i * 10.0f + 16.0f * (1.0f - hit), 1.0f, 0.5f * hit * (1.0f - (f32)i * 0.3f));
        g_glow(bx, top + 34.0f, 40.0f, 0.12f + 0.3f * hit);
        break;
    }
    case 2:                                      /* BOWL: a singing bowl on its cushion, the sound standing up out of it */
        g_ellipse(cx, cy + 34.0f, 34.0f, 6.0f, 1.2f, 0.5f);
        g_arc(cx, cy + 6.0f, 26.0f, 0.0f, 0.5f, 2.0f, 1.0f);
        g_ellipse(cx, cy + 6.0f, 26.0f, 6.0f + 1.5f * hit, 1.6f, 1.0f);
        g_line(cx + 30.0f, cy - 8.0f - 6.0f * hit, cx + 50.0f, cy - 26.0f - 6.0f * hit, 3.0f, 0.75f);
        for (i = 0; i < 4; i++) {
            f32 u = fractf(t * 0.22f + (f32)i * 0.25f);
            g_ellipse(cx, cy + 2.0f - u * 44.0f, 22.0f * (1.0f - 0.5f * u), 4.0f, 1.0f, (0.15f + 0.5f * lev) * (1.0f - u));
        }
        g_glow(cx, cy + 4.0f, 34.0f, 0.1f + 0.3f * hit);
        break;
    case 3: {                                    /* MUYU: the wooden fish, and the mallet on it */
        f32 my = cy - 20.0f + 20.0f * hit, jy = 2.5f * hit;
        g_ellipse(cx, cy + 34.0f, 38.0f, 6.0f, 1.2f, 0.45f);
        g_ellipse(cx, cy + 8.0f + jy, 30.0f, 24.0f, 2.0f, 1.0f);
        g_arc(cx, cy + 14.0f + jy, 22.0f, 0.05f, 0.45f, 2.6f, 0.9f);          /* its mouth */
        g_ring(cx - 12.0f, cy - 2.0f + jy, 3.5f, 1.2f, 0.8f);                 /* its eye */
        g_disc(cx - 12.0f, cy - 2.0f + jy, 1.2f, 0.9f);
        for (i = 0; i < 3; i++) g_arc(cx + 10.0f + (f32)i * 6.0f, cy - 2.0f + jy, 6.0f, 0.55f, 0.95f, 1.0f, 0.45f);   /* scales */
        g_line(cx + 26.0f, my - 6.0f, cx + 58.0f, my - 26.0f, 2.0f, 0.8f);
        g_disc(cx + 24.0f, my - 4.0f, 5.0f, 0.95f);
        g_ring(cx + 20.0f, cy - 6.0f, 8.0f + 12.0f * (1.0f - hit), 1.0f, 0.6f * hit);
        break;
    }
    case 4:                                      /* GONG: in its frame, shivering */
        g_line(80.0f, 22.0f, 160.0f, 22.0f, 2.2f, 0.6f);
        g_line(84.0f, 22.0f, 80.0f, 100.0f, 1.8f, 0.5f);
        g_line(156.0f, 22.0f, 160.0f, 100.0f, 1.8f, 0.5f);
        g_line(108.0f, 22.0f, cx - 14.0f + sw, cy - 22.0f, 1.0f, 0.5f);
        g_line(132.0f, 22.0f, cx + 14.0f + sw, cy - 22.0f, 1.0f, 0.5f);
        g_ring(cx + sw, cy + 4.0f, 28.0f, 2.2f, 1.0f);
        g_ring(cx + sw, cy + 4.0f, 22.0f, 1.0f, 0.5f);
        g_ring(cx + sw, cy + 4.0f, 8.0f + 1.5f * hit, 1.4f, 0.9f);
        g_disc(cx + sw, cy + 4.0f, 3.0f, 0.4f + 0.6f * hit);
        for (i = 0; i < 10; i++) {               /* the shiver */
            f32 an = (f32)i * 0.1f + t * 0.05f, r0 = 31.0f + 3.0f * hit, r1 = r0 + 4.0f + 12.0f * hit * (0.5f + 0.5f * sin_turns(t * 3.0f + (f32)i * 0.37f));
            g_line(cx + sw + cos_turns(an) * r0, cy + 4.0f + sin_turns(an) * r0, cx + sw + cos_turns(an) * r1, cy + 4.0f + sin_turns(an) * r1, 1.0f, 0.7f * hit);
        }
        g_glow(cx, cy + 4.0f, 40.0f, 0.1f + 0.3f * hit);
        break;
    case 5: {                                    /* RAIL: the level crossing on the Pingxi line, its two lamps taking turns */
        int odd = ((int)(t * 2.6f)) & 1;
        f32 on = sat(lev * 2.0f + hit), up = 0.12f * (1.0f - on);
        g_line(cx, 18.0f, cx, 104.0f, 2.2f, 0.7f);
        g_line(cx - 22.0f, 22.0f, cx + 22.0f, 46.0f, 3.2f, 0.95f);            /* the cross */
        g_line(cx - 22.0f, 46.0f, cx + 22.0f, 22.0f, 3.2f, 0.95f);
        g_line(cx - 20.0f, 62.0f, cx + 20.0f, 62.0f, 1.6f, 0.6f);
        g_ring(cx - 16.0f, 62.0f, 8.0f, 1.4f, 0.8f);
        g_ring(cx + 16.0f, 62.0f, 8.0f, 1.4f, 0.8f);
        g_disc(cx - 16.0f, 62.0f, 5.5f, on * (odd ? 1.0f : 0.12f));
        g_disc(cx + 16.0f, 62.0f, 5.5f, on * (odd ? 0.12f : 1.0f));
        g_glow(odd ? cx - 16.0f : cx + 16.0f, 62.0f, 20.0f, 0.4f * on);
        g_line(cx + 2.0f, 92.0f, cx + 2.0f + cos_turns(-up) * 78.0f, 92.0f + sin_turns(-up) * 78.0f, 2.4f, 0.85f);   /* the bar comes down */
        for (i = 1; i < 6; i++) {
            f32 u = (f32)i / 6.0f;
            g_disc(cx + 2.0f + cos_turns(-up) * 78.0f * u, 92.0f + sin_turns(-up) * 78.0f * u, 1.6f, (i & 1) ? 0.0f : 0.9f);
        }
        break;
    }
    case 6: {                                    /* LANTERN: the big one, the wishes written down its sides */
        f32 y = cy + 6.0f + 3.0f * sin_turns(t * 0.17f) - 4.0f * hit, fl = 0.75f + 0.25f * sin_turns(t * 2.1f);
        static const f32 B[] = {-22, -34, 22, -34, 30, 6, 18, 34, -18, 34, -30, 6};
        f32 q[12];
        for (i = 0; i < 6; i++) { q[i * 2] = cx + B[i * 2] + sw * 0.3f; q[i * 2 + 1] = y + B[i * 2 + 1]; }
        g_poly(q, 6, 1, 2.0f, 1.0f);
        g_line(q[0], q[1], cx - 14.0f, y + 34.0f, 1.0f, 0.35f);
        g_line(q[2], q[3], cx + 14.0f, y + 34.0f, 1.0f, 0.35f);
        g_line(cx, y - 34.0f, cx, y + 34.0f, 1.0f, 0.3f);
        for (i = 0; i < 4; i++) {                /* the writing: short strokes in two columns */
            g_line(cx - 15.0f, y - 22.0f + (f32)i * 11.0f, cx - 7.0f, y - 22.0f + (f32)i * 11.0f + ((i & 1) ? 3.0f : -2.0f), 1.6f, 0.75f);
            g_line(cx + 7.0f, y - 20.0f + (f32)i * 11.0f, cx + 15.0f, y - 20.0f + (f32)i * 11.0f + ((i & 1) ? -3.0f : 2.0f), 1.6f, 0.75f);
            g_line(cx - 11.0f, y - 25.0f + (f32)i * 11.0f, cx - 11.0f, y - 18.0f + (f32)i * 11.0f, 1.2f, 0.6f);
        }
        g_disc(cx, y + 36.0f, 4.0f + 2.0f * hit, fl);
        g_glow(cx, y + 20.0f, 46.0f, (0.25f + 0.4f * hit) * fl);
        break;
    }
    case 7:                                      /* MIST: the moon, and the valley's mist going by under it */
        g_ring(cx + 30.0f, 46.0f, 17.0f, 1.6f, 0.9f);
        g_glow(cx + 30.0f, 46.0f, 34.0f, 0.22f + 0.2f * lev);
        for (i = 0; i < 6; i++) {
            f32 y = 62.0f + (f32)i * 11.0f, sp = 5.0f + 3.0f * twh(40U + (uint32_t)i) + wind * 0.2f;
            f32 x = fractf(t * sp * 0.004f + twh(60U + (uint32_t)i)) * 340.0f - 80.0f, w = 60.0f + 50.0f * twh(80U + (uint32_t)i);
            g_line(x, y + 1.5f * sin_turns(t * 0.1f + (f32)i), x + w, y, 5.0f + 3.0f * lev, 0.14f + 0.12f * lev);
            g_line(x + 12.0f, y + 4.0f, x + w - 16.0f, y + 4.0f, 2.0f, 0.2f);
        }
        break;
    }
    g_dim(1.0f);
}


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
    f32 lev = sat(vis->level * 3.0f), life = 3.0f + 9.0f * ring, wind = (twist - 0.12f) * 34.0f + 0.0f, glowall = 0.0f, mt = smooth01(vis->algo_t);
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

static void tw_gi_lead_run(const Vis *vis);
/* GREEN ISLAND's eight sounds re-make the same night: the moon, the beam and how it moves, the sea, the fog, the deer, the fish */
enum { GI_FULL, GI_MOONA, GI_STARS, GI_BEAMA, GI_BEAMW, GI_SPIN, GI_FLASH, GI_SEA, GI_FOG, GI_DEER, GI_FISHJ, GI_NS };
static const f32 GIS[8][GI_NS] = {
    /*            full  moona stars beama beamw spin  flash sea   fog   deer  fishj */
    /* WHISTLE */ {0.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    /* XIAO    */ {1.0f, 1.0f, 1.5f, 0.7f, 0.0f, 0.0f, 0.0f, 0.6f, 0.0f, 0.0f, 0.8f},
    /* DIZI    */ {0.3f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.7f},
    /* ERHU    */ {0.5f, 0.9f, 1.2f, 0.7f, 0.0f, 0.0f, 0.0f, 0.8f, 0.0f, 1.0f, 1.0f},
    /* SUONA   */ {0.0f, 1.0f, 0.8f, 1.3f, 0.2f, 1.0f, 0.0f, 1.3f, 0.0f, 0.0f, 1.0f},
    /* CONCH   */ {0.2f, 1.0f, 1.0f, 0.9f, -0.2f, 0.0f, 0.0f, 2.3f, 0.0f, 0.0f, 1.2f},
    /* FOGHORN */ {0.0f, 0.3f, 0.2f, 1.2f, 0.6f, 0.0f, 0.0f, 0.9f, 1.0f, 0.0f, 0.8f},
    /* RADIO   */ {0.0f, 1.0f, 1.0f, 1.1f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f},
};
static f32 gi_st[GI_NS];
SMALL void tw_greenisland_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, slide = vis->k[0], shake = vis->k[1], press = vis->k[2], dry = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), tgt, a, dx, dy, lx = 60.0f, ly = 96.0f, A;
    int i, any = 0;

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
    if (gi_st[GI_DEER] > 0.5f && !gi_deer) { gi_deer = 1; gi_dx = 246.0f; gi_dir = -1.0f; gi_alert = 0.0f; }   /* ERHU: the deer stays out */
    gi_quiet += dt;
    tw_ease(&gi_on, any ? 1.0f : 0.0f, any ? 14.0f : 2.2f, dt);
    /* where the beam points: up the sky with the pitch; left alone it goes back to its slow round */
    tgt = gi_quiet > 3.0f ? -0.25f + 0.21f * sin_turns(t * 0.045f) : -0.035f - 0.43f * tw_pf(vis->last_pitch);
    tgt = lerpf(tgt, -0.24f + 0.2f * sin_turns(t * 0.3f), gi_st[GI_SPIN]);   /* SUONA: the beam swings out over the sea and back */
    spring(&gi_ang, &gi_angv, tgt, lerpf(17.0f, 1.9f, slide), dt);
    a = gi_ang + shake * 0.02f * gi_on * sin_turns(t * 5.6f);
    dx = cos_turns(a); dy = sin_turns(a);
    A = (0.16f + gi_on * (0.4f + 0.3f * press) + 0.1f * lev) * gi_st[GI_BEAMA];
    if (gi_st[GI_FLASH] > 0.02f)                   /* RADIO: the lamp talks in long and short */
        A *= 1.0f - gi_st[GI_FLASH] * 0.85f * (twh((uint32_t)(t * 3.5f) * 37U + 5U) < 0.42f ? 1.0f : 0.0f);

    tw_stars(34, 501U, 138.0f, t, minf(1.0f, 0.5f * gi_st[GI_STARS]));
    g_disc(200.0f, 40.0f, 9.0f, 0.75f * gi_st[GI_MOONA]);          /* the moon: a thin one, or XIAO's full one */
    g_mode(G_PAINT); g_disc(204.5f + 16.0f * gi_st[GI_FULL], 37.5f - 6.0f * gi_st[GI_FULL], 8.6f * (1.0f - 0.4f * gi_st[GI_FULL]), 0.0f); g_mode(G_MAX);

    /* the beam, in lengths, so that a dry lamp can drop some of them */
    for (i = 0; i < 10; i++) {
        f32 f0 = (f32)i * 0.1f, f1 = f0 + 0.1f, L = 270.0f, w = maxf(8.0f, 26.0f + 60.0f * sat(press + gi_st[GI_BEAMW]));
        if (dry > 0.02f && twh((uint32_t)i * 17U + (uint32_t)(t * 9.0f) * 101U) < dry * 0.8f) continue;
        g_beam(lx + dx * L * f0, ly + dy * L * f0, lx + dx * (L * f1 + 0.6f), ly + dy * (L * f1 + 0.6f), 3.0f + w * f0, 3.0f + w * f1,
               A * (1.0f - f0 * 0.75f), A * (1.0f - f1 * 0.75f), 0.0f);
    }
    g_glow(lx, ly, 12.0f + 8.0f * press, 0.3f + 0.6f * gi_on);

    /* the island */
    tw_land(GI_R, 10, 152.0f, 0.05f);
    g_poly(GI_R, 10, 0, 1.3f, 0.55f);
    for (i = 0; i < 7; i++) {                    /* scrub along the ridge */
        f32 x = 104.0f + (f32)i * 19.0f + 6.0f * twh(900U + (uint32_t)i), y = tw_ridge(GI_R, 10, x);
        g_arc(x, y + 1.0f, 3.5f + 2.0f * twh(910U + (uint32_t)i), 0.5f, 1.0f, 1.0f, 0.3f);
    }
    {   /* the lighthouse: a slim white tower, a gallery, the lamp room, the keeper's house */
        f32 p[8];
        p[0] = lx - 3.4f; p[1] = 143.0f; p[2] = lx + 3.4f; p[3] = 143.0f; p[4] = lx + 2.3f; p[5] = 101.0f; p[6] = lx - 2.3f; p[7] = 101.0f;
        g_mode(G_PAINT); g_fill(p, 4, 0.5f); g_mode(G_MAX);
        g_poly(p, 4, 1, 1.0f, 0.9f);
        g_line(lx - 5.0f, 101.0f, lx + 5.0f, 101.0f, 1.4f, 0.9f);
        g_mode(G_PAINT); g_rect(lx - 2.6f, 92.5f, 5.2f, 8.0f, 0.25f + 0.7f * (0.4f + 0.6f * gi_on)); g_mode(G_MAX);
        g_line(lx - 3.2f, 92.0f, lx, 87.5f, 1.0f, 0.85f);
        g_line(lx + 3.2f, 92.0f, lx, 87.5f, 1.0f, 0.85f);
        g_line(lx, 87.5f, lx, 84.0f, 1.0f, 0.7f);
        g_line(lx - 2.6f, 115.0f, lx + 2.6f, 115.0f, 0.8f, 0.3f);
        g_line(lx - 3.0f, 129.0f, lx + 3.0f, 129.0f, 0.8f, 0.3f);
        g_mode(G_PAINT); g_rect(lx + 7.0f, 136.5f, 13.0f, 6.0f, 0.3f); g_mode(G_MAX);
        g_line(lx + 6.0f, 136.5f, lx + 13.5f, 132.5f, 1.0f, 0.7f);
        g_line(lx + 21.0f, 136.5f, lx + 13.5f, 132.5f, 1.0f, 0.7f);
        g_disc(lx + 13.5f, 139.5f, 0.9f, 0.9f);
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
        x = gi_dx; y = tw_ridge(GI_R, 10, x) - 0.5f;
        st = moving ? sin_turns(gi_walk) * 2.2f : 0.0f;
        g_line(x - 5.0f, y - 9.0f, x + 5.0f, y - 9.0f, 3.6f, 0.85f);
        g_line(x - 4.5f, y - 8.0f, x - 4.5f + st, y, 1.0f, 0.8f);
        g_line(x - 2.5f, y - 8.0f, x - 2.5f - st, y, 1.0f, 0.8f);
        g_line(x + 2.5f, y - 8.0f, x + 2.5f + st, y, 1.0f, 0.8f);
        g_line(x + 4.5f, y - 8.0f, x + 4.5f - st, y, 1.0f, 0.8f);
        g_disc(x - gi_dir * 6.0f, y - 10.5f, 1.2f, 0.9f);
        hx = x + gi_dir * lerpf(8.5f, 10.5f, graze); hy = y - lerpf(17.0f + 2.0f * al, 2.5f, graze);
        g_line(x + gi_dir * 5.0f, y - 10.0f, hx, hy, 1.8f, 0.85f);
        g_line(hx, hy, hx + gi_dir * 3.2f, hy + 1.0f, 2.0f, 0.9f);
        if (graze < 0.5f) {
            g_line(hx - gi_dir * 0.5f, hy - 1.0f, hx - gi_dir * 2.5f, hy - 6.0f, 0.9f, 0.8f);
            g_line(hx - gi_dir * 1.6f, hy - 3.6f, hx + gi_dir * 0.6f, hy - 6.2f, 0.9f, 0.8f);
        }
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
            g_line(x - vx * 6.0f, y - vy * 6.0f, x + vx * 6.0f, y + vy * 6.0f, 4.2f, 0.95f);
            g_line(x + vx * 6.0f, y + vy * 6.0f, x + vx * 9.0f, y + vy * 9.0f, 2.0f, 0.95f);
            g_line(x + vx * 1.5f, y + vy * 1.5f, x - vx * 8.0f - vy * 11.0f, y - vy * 8.0f + vx * 11.0f - 2.0f, 1.2f, 0.75f);
            g_line(x + vx * 1.5f, y + vy * 1.5f, x - vx * 8.0f + vy * 11.0f, y - vy * 8.0f - vx * 11.0f - 2.0f, 1.2f, 0.75f);
            g_line(x - vx * 5.0f, y - vy * 5.0f, x - vx * 10.5f - vy * 3.5f, y - vy * 10.5f + vx * 3.5f, 1.2f, 0.85f);
            g_line(x - vx * 5.0f, y - vy * 5.0f, x - vx * 10.5f + vy * 3.5f, y - vy * 10.5f - vx * 3.5f, 1.2f, 0.85f);
        }
        if (f->t < 0.8f) g_ellipse(f->x - f->dir * 25.0f, f->y, 3.0f + 16.0f * f->t, 1.0f + 4.0f * f->t, 1.0f, 0.6f * (1.0f - f->t / 0.8f));
        if (u >= 1.0f) { f32 q = f->t - D; g_ellipse(f->x + f->dir * 25.0f, f->y, 3.0f + 18.0f * q, 1.0f + 5.0f * q, 1.0f, 0.7f * (1.0f - q / 0.9f)); }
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

static SMALL void yl_scallion(f32 x, f32 yb, f32 h, f32 sway, int nl, f32 bite, f32 a)
{
    f32 sx = x + sway * 0.25f, sy = yb - h * 0.36f, p[6];
    int l;
    g_line(x, yb, sx, sy, 3.4f, a * 0.95f);                                            /* the white of it */
    g_line(x - 2.0f, yb + 0.5f, x - 4.5f, yb + 3.0f, 0.8f, a * 0.4f);
    g_line(x + 2.0f, yb + 0.5f, x + 4.5f, yb + 3.0f, 0.8f, a * 0.4f);
    for (l = 0; l < nl; l++) {
        f32 sp = ((f32)l - (f32)(nl - 1) * 0.5f) * (0.2f + 0.1f * bite), droop = absf(sp) * h * (0.3f - 0.18f * bite);
        p[0] = sx; p[1] = sy;
        p[2] = sx + sp * h * 0.3f + sway * 0.5f; p[3] = sy - h * 0.36f;
        p[4] = sx + sp * h * 0.62f + sway; p[5] = sy - h * 0.64f + droop;
        g_poly(p, 3, 0, 1.5f + 0.9f * bite, a * (0.75f + 0.25f * (f32)(l & 1)));
    }
}

SMALL void tw_yilan_draw(const Vis *vis)
{
    static const f32 HEAD[] = {112, 99, 117, 93, 124, 91, 130, 94, 133, 99};
    static const f32 SHELL[] = {133, 99, 139, 91, 150, 82, 163, 78, 176, 81, 186, 89, 192, 99};
    static const f32 ML[] = {-2, 92, 16, 78, 34, 86, 52, 80, 78, 99};
    static const f32 MR[] = {176, 99, 200, 88, 222, 76, 242, 82};
    f32 dt = vis->dt, t = vis->t, drone = vis->k[0], course = vis->k[1], bite = vis->k[2], age = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), wind = sin_turns(t * 0.09f) * 2.0f + sin_turns(t * 0.23f) * 1.2f + age * 3.0f;
    int i, j, nl = 3 + (int)(bite * 2.99f), nr = 5 + (int)(age * 60.0f);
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
        g_line(x, y, x - 2.4f, y + 11.0f, 0.9f, 0.1f + 0.16f * age);
    }
    /* Turtle Island, the mountains either end of the plain, the sea */
    g_poly(ML, 5, 0, 1.0f, 0.25f);
    g_poly(MR, 4, 0, 1.0f, 0.25f);
    g_line(0.0f, 99.0f, 240.0f, 99.0f, 1.0f, 0.3f);
    g_mode(G_PAINT); g_fill(HEAD, 5, 0.07f); g_fill(SHELL, 7, 0.07f); g_mode(G_MAX);
    g_poly(HEAD, 5, 0, 1.3f, 0.7f);
    g_poly(SHELL, 7, 0, 1.3f, 0.7f);
    g_disc(121.0f, 95.0f, 0.8f, 0.9f);
    for (i = 0; i < 3; i++)                      /* the turtle wears its cap of cloud */
        g_ellipse(158.0f + (f32)i * 9.0f + 3.0f * sin_turns(t * 0.03f + (f32)i * 0.3f), 73.0f + (f32)(i & 1) * 2.5f, 12.0f - (f32)i, 3.2f, 1.0f, 0.22f + 0.2f * lev);
    for (i = 0; i < 4; i++) {
        f32 y = 102.0f + (f32)i * 1.6f, x = 20.0f + 60.0f * (f32)i + 30.0f * sin_turns(t * 0.02f + (f32)i * 0.4f);
        g_line(x, y, x + 22.0f, y, 0.9f, 0.18f);
    }
    g_line(0.0f, 108.0f, 240.0f, 108.0f, 1.0f, 0.4f);

    /* the field: rows running away to the sea, tufts along them */
    for (j = -6; j <= 6; j++) g_line(120.0f + (f32)j * 4.0f, 108.0f, 120.0f + (f32)j * 46.0f, 240.0f, 1.0f, 0.13f);
    for (i = 0; i < 3; i++) {
        f32 d = 0.16f + 0.2f * (f32)i, y = 108.0f + 132.0f * d, hh = 4.0f + 20.0f * d;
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
    if (yl_egret) {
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
        h = 50.0f + 46.0f * g + 5.0f * twh(40U + (uint32_t)i);
        sw = wind * 1.4f + 2.2f * sin_turns(t * 0.17f + (f32)i * 0.13f) + yl_gv[i] * 0.5f;
        a = sat(0.45f + 0.6f * g);
        if (course > 0.03f) yl_scallion(x + 6.0f, 238.0f, h * 0.84f, sw * 1.2f, nl, bite, a * course * 0.8f);
        yl_scallion(x, 238.0f, h, sw, nl, bite, a);
        if (yl_rip[i] < 1.0f) {
            g_ellipse(x, 237.0f, 3.0f + 14.0f * yl_rip[i], 1.0f + 3.5f * yl_rip[i], 1.0f, 0.6f * (1.0f - yl_rip[i]));
            yl_rip[i] += dt * 1.4f;
        }
    }
}

/* =========================================================================================================
 * 新竹 HSINCHU (on TILT, the drum machine). A wafer: every drum is a set of chips on it.
 *   K1 TUNE   the wafer bigger or smaller      K2 DECAY  how long a chip glows
 *   K3 BOUNCE how far a chip jumps             K4 BITS   coarser chips
 * ========================================================================================================= */
static f32 hc_gl[12], hc_hop[12], hc_hopv[12], hc_kick, hc_kickv, hc_scan, hc_sheen, hc_ring[3], hc_idle, hc_bt, hc_flash, hc_R, hc_arm, hc_armv;
static uint32_t hc_ser[NVOICE];
static int hc_ri, hc_bx, hc_by;

static void tw_hs_lead_run(const Vis *vis);
/* HSINCHU's eight kits re-make the same wafer: chip size, how big it is, the sheen, the scan, an etch ring, defects, the tester, the wind */
enum { HS_CELL, HS_RAD, HS_SHEEN, HS_SCAN, HS_ETCH, HS_DEFECT, HS_PROBE, HS_WIND, HS_NS };
static const f32 HSS[8][HS_NS] = {
    /*           cell  rad    sheen scan  etch  defect probe wind */
    /* CHIP   */ {8.0f, 1.0f,  0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* CLEAN  */ {0.0f, 1.0f,  2.5f, 0.0f, 0.0f, 0.0f, 0.0f, -0.6f},
    /* WAFER  */ {-4.0f, 1.13f, 0.5f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* LASER  */ {0.0f, 1.0f,  0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* ETCH   */ {0.0f, 1.0f,  0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f},
    /* DEFECT */ {0.0f, 1.0f,  0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f},
    /* PROBE  */ {4.0f, 0.95f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f},
    /* WIND   */ {0.0f, 0.92f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 3.0f},
};
static f32 hs_st[HS_NS], hs_wt;
SMALL void tw_hsinchu_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, tune = vis->k[0], decay = vis->k[1], bounce = vis->k[2], bits = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), cx = 120.0f, cy = 122.0f, R, c, fall = 1.0f / (0.12f + 1.3f * decay), sy;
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

    /* the wafer */
    g_mode(G_PAINT); g_disc(cx, cy, R + 3.0f, 0.0f); g_disc(cx, cy, R, 0.035f); g_mode(G_MAX);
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
            x = cx + (f32)ix * c - s * 0.5f; y = cy + (f32)iy * c - s * 0.5f + hc_hop[d] * (0.4f + 0.6f * g);
            g_mode(G_PAINT); g_rect(x, y, s, s, sat(a)); g_mode(G_MAX);
            if (g > 0.05f && s >= 9.0f) {        /* a lit chip shows what is on it */
                g_mode(G_PAINT); g_rect(x + s * 0.25f, y + s * 0.25f, s * 0.5f, s * 0.5f, sat(a) * 0.35f); g_mode(G_MAX);
            }
        }
    g_ring(cx, cy, R, 1.5f, 0.6f + 0.4f * sat(absf(hc_kick) * 0.3f));
    g_mode(G_PAINT); g_disc(cx, cy + R + 1.0f, 3.2f, 0.0f); g_mode(G_MAX);                /* the notch */
    g_arc(cx, cy + R + 1.0f, 3.2f, 0.5f, 1.0f, 1.2f, 0.7f);
    /* the scan line going down it; the snare is a flash of the whole line */
    sy = cy - R + 2.0f * R * hc_scan;
    {
        f32 dy2 = sy - cy, hw = sqrtfx(maxf(0.0f, R * R - dy2 * dy2));
        g_line(cx - hw, sy, cx + hw, sy, 1.0f + 1.0f * hs_st[HS_SCAN], minf(1.0f, 0.25f + 0.7f * hc_flash + 0.6f * hs_st[HS_SCAN]));
        g_glow(cx, sy, hw * 0.9f, 0.25f * hc_flash + 0.2f * hs_st[HS_SCAN]);
    }
    for (i = 0; i < 3; i++)
        if (hc_ring[i] < 1.0f) {
            g_ring(cx, cy, R + 4.0f + 90.0f * ease_out(hc_ring[i]), 1.5f, 0.8f * (1.0f - hc_ring[i]));
            hc_ring[i] += dt / (0.5f + 1.4f * decay);
        }
    /* the arm that holds it: nods with every hit */
    g_line(cx, cy - R - 2.0f, cx, 20.0f + hc_arm * 2.0f, 2.0f, 0.4f);
    g_line(cx - 16.0f, 20.0f + hc_arm * 2.0f, cx + 16.0f, 20.0f + hc_arm * 2.0f, 2.0f, 0.5f);
    g_arc(cx, cy, R + 6.0f, 0.62f, 0.88f, 1.5f, 0.45f);
}

/* =========================================================================================================
 * 阿里山 ALISHAN (on ORBIT, the wide pad). Sunrise over the sea of cloud, from between the cypresses.
 *   K1 SWEEP    the sun comes up                 K2 SPIN    the clouds and the rays move faster
 *   K3 SHIMMER  stars still out, glitter         K4 GRAVITY the cloud sea sags in the middle
 * ========================================================================================================= */
static f32 al_sun, al_spin, al_cl, al_ring[4], al_idle, al_trx, al_grav;
static uint32_t al_ser[NVOICE];
static int al_ri, al_train;

/* ALISHAN's eight sounds re-make the same morning: where the sun is, how high the cloud sea, the wind, the trees */
enum { AL_LIFT, AL_SIZE, AL_SUNA, AL_RAYS, AL_STARS, AL_CY, AL_CR, AL_CS, AL_SWAY, AL_RING, AL_GIANT, AL_TRAIN, AL_NS };
static const f32 ALS[8][AL_NS] = {
    /*           lift   size  suna  rays  stars cloudy cloudr cspd  sway  ring  giant train */
    /* MIST   */ {-0.05f, 1.0f, 0.45f, 0.35f, 0.3f, -40.0f, 1.25f, 0.5f, 1.0f, 1.0f, 0.0f, 0.0f},
    /* CLOUD  */ { 0.0f,  1.0f, 1.0f,  1.0f,  1.0f, -14.0f, 1.15f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f},
    /* TRAIN  */ { 0.05f, 1.0f, 1.0f,  1.0f,  0.8f,  12.0f, 0.9f,  1.3f, 1.0f, 1.0f, 0.0f, 1.0f},
    /* LEAF   */ { 0.0f,  1.0f, 0.9f,  0.8f,  0.8f,   4.0f, 0.85f, 2.4f, 4.0f, 1.0f, 0.0f, 0.0f},
    /* BELL   */ {-0.35f, 0.9f, 0.9f,  0.6f,  1.6f,   2.0f, 1.0f,  0.7f, 0.6f, 1.7f, 0.0f, 0.0f},
    /* BIRDS  */ { 0.1f,  1.0f, 1.0f,  1.1f,  0.6f,  -4.0f, 0.5f,  1.9f, 1.5f, 1.0f, 0.0f, 0.0f},
    /* SUNRISE*/ { 0.4f,  1.4f, 1.0f,  1.9f,  0.15f,  8.0f, 1.0f,  1.0f, 1.0f, 1.2f, 0.0f, 0.0f},
    /* GIANT  */ { 0.1f,  0.9f, 0.9f,  0.9f,  0.7f,   8.0f, 1.0f,  0.8f, 0.5f, 1.0f, 1.0f, 0.0f},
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


/* (ALISHAN's eight sounds: what the morning is doing. Drawn at alpha a, two across a change; hit is 1 at a note.) */
static SMALL void al_lead(int algo, f32 a, const Vis *vis, f32 hit, f32 sx, f32 sy)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f);
    int i;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    case 0:                                      /* MIST: it comes through the trees in sheets, and the sun is a pale coin in it */
        for (i = 0; i < 7; i++) {
            f32 h = twh(4300U + (uint32_t)i), y = 70.0f + (f32)i * 16.0f, w = 90.0f + 80.0f * h;
            f32 x = fractf(t * (0.006f + 0.006f * h) + h * 3.0f) * (260.0f + w) - w;
            g_line(x, y + 2.0f * sin_turns(t * 0.07f + h), x + w, y, 9.0f + 4.0f * lev, 0.1f + 0.08f * lev);
            g_line(x + 14.0f, y + 6.0f, x + w - 20.0f, y + 6.0f, 2.0f, 0.16f);
        }
        g_ring(sx, sy, 30.0f + 4.0f * hit, 6.0f, 0.12f);
        break;
    default:
    case 1:                                      /* CLOUDSEA: the plain morning, a far flag of cloud off Yushan */
        for (i = 0; i < 3; i++) {
            f32 x = 60.0f + (f32)i * 62.0f + 10.0f * sin_turns(t * 0.02f + (f32)i * 0.3f), y = 40.0f + 12.0f * twh(4400U + (uint32_t)i);
            g_arc(x, y, 10.0f, 0.5f, 1.0f, 1.0f, 0.35f); g_arc(x + 13.0f, y + 1.0f, 8.0f, 0.5f, 1.0f, 1.0f, 0.35f);
            g_line(x - 10.0f, y, x + 21.0f, y + 1.0f, 1.0f, 0.3f);
        }
        break;
    case 2: {                                    /* TRAIN: the signal by the line, its arm up, its lamp lit on every note */
        f32 x = 196.0f, y = 224.0f;
        g_line(x, y, x, y - 44.0f, 2.0f, 0.85f);
        g_line(x, y - 42.0f, x + 20.0f * cos_turns(-0.1f - 0.1f * hit), y - 42.0f + 20.0f * sin_turns(-0.1f - 0.1f * hit), 4.0f, 0.95f);
        g_ring(x, y - 30.0f, 4.0f, 1.2f, 0.8f);
        g_disc(x, y - 30.0f, 2.6f, 0.2f + 0.8f * hit);
        g_glow(x, y - 30.0f, 16.0f, 0.5f * hit);
        for (i = 0; i < 9; i++) {                /* the sleepers of the line, up the near slope */
            f32 u = (f32)i / 9.0f, xx = 20.0f + 200.0f * u;
            g_line(xx, 236.0f - 6.0f * sin_turns(u * 0.5f), xx + 6.0f, 240.0f - 6.0f * sin_turns(u * 0.5f), 1.6f, 0.45f);
        }
        break;
    }
    case 3:                                      /* LEAF: they come down across the whole morning, turning */
        for (i = 0; i < 14; i++) {
            f32 h = twh(4500U + (uint32_t)i), h2 = twh(4600U + (uint32_t)i);
            f32 y = fractf(t * (0.035f + 0.04f * h) + h2) * 262.0f - 12.0f;
            f32 x = h * 240.0f + 16.0f * sin_turns(t * 0.11f + h2 * 3.0f) + y * 0.12f;
            f32 an = t * (0.1f + 0.2f * h2) + h, c = cos_turns(an) * (4.0f + 3.0f * h2), sn = sin_turns(an) * (4.0f + 3.0f * h2);
            g_line(x - c, y - sn, x + c, y + sn, 3.2f, 0.4f + 0.5f * h2);
            g_line(x + c, y + sn, x + c * 1.7f, y + sn * 1.7f, 1.0f, 0.5f);
            g_line(x - c, y - sn, x + c, y + sn, 0.8f, 1.0f);
        }
        break;
    case 4: {                                    /* DAWNBELL: the bell of the mountain temple, hung from the corner of its roof */
        f32 sw = 0.05f * sin_turns(t * 0.35f) + 0.09f * hit * sin_turns(t * 2.2f), bx = 176.0f + 60.0f * sin_turns(sw), by = 30.0f + 34.0f;
        g_line(240.0f, 14.0f, 168.0f, 30.0f, 2.4f, 0.8f);                     /* the eave, turned up at its end */
        g_line(168.0f, 30.0f, 160.0f, 22.0f, 2.4f, 0.8f);
        g_line(240.0f, 22.0f, 186.0f, 34.0f, 1.2f, 0.45f);
        for (i = 0; i < 5; i++) g_line(232.0f - (f32)i * 12.0f, 16.0f + (f32)i * 2.7f, 230.0f - (f32)i * 12.0f, 23.0f + (f32)i * 2.7f, 1.0f, 0.4f);
        g_line(176.0f, 29.0f, bx, by - 14.0f, 1.0f, 0.7f);
        g_arc(bx, by, 11.0f, 0.5f, 1.0f, 1.6f, 1.0f);
        g_line(bx - 11.0f, by, bx - 14.0f, by + 20.0f, 1.6f, 1.0f);
        g_line(bx + 11.0f, by, bx + 14.0f, by + 20.0f, 1.6f, 1.0f);
        g_line(bx - 16.0f, by + 20.0f, bx + 16.0f, by + 20.0f, 2.0f, 1.0f);
        g_line(bx - 12.0f, by + 8.0f, bx + 12.0f, by + 8.0f, 1.0f, 0.5f);
        g_disc(bx + 30.0f * sin_turns(sw), by + 24.0f, 2.4f, 0.9f);
        for (i = 0; i < 3; i++) g_ring(bx, by + 10.0f, 20.0f + (f32)i * 12.0f + 20.0f * (1.0f - hit), 1.0f, 0.55f * hit * (1.0f - 0.3f * (f32)i));
        g_glow(bx, by + 10.0f, 26.0f, 0.3f * hit);
        break;
    }
    case 5:                                      /* BIRDS: the flock going over, beating harder when a note is played */
        for (i = 0; i < 9; i++) {
            f32 h = twh(4700U + (uint32_t)i), h2 = twh(4800U + (uint32_t)i);
            f32 x = fractf(t * (0.022f + 0.02f * h) + h2) * 290.0f - 25.0f;
            f32 y = 34.0f + 78.0f * h2 + 7.0f * sin_turns(t * 0.2f + h * 4.0f) - 10.0f * hit * h;
            f32 fl = sin_turns(t * (1.7f + 1.2f * h + 2.0f * hit) + h2), w = 6.0f + 5.0f * h, dy = -2.0f - 4.5f * fl;
            g_line(x, y, x - w, y + dy, 1.6f, 0.9f);
            g_line(x, y, x + w, y + dy, 1.6f, 0.9f);
            g_line(x - w, y + dy, x - w * 1.5f, y + dy * 0.4f, 1.2f, 0.7f);
            g_line(x + w, y + dy, x + w * 1.5f, y + dy * 0.4f, 1.2f, 0.7f);
            g_disc(x, y, 1.3f, 1.0f);
        }
        break;
    case 6:                                      /* SUNRISE: the light comes over all at once, in shafts */
        for (i = 0; i < 13; i++) {
            f32 an = -0.5f * ((f32)i + 0.5f) / 13.0f + 0.006f * sin_turns(t * 0.09f + (f32)i * 0.37f), l = 250.0f;
            g_beam(sx + cos_turns(an) * 20.0f, sy + sin_turns(an) * 20.0f, sx + cos_turns(an) * l, sy + sin_turns(an) * l,
                   2.0f, 22.0f, (i & 1 ? 0.3f : 0.18f) * (0.6f + 0.4f * lev + 0.4f * hit), 0.0f, 0.0f);
        }
        g_ring(sx, sy, 34.0f + 10.0f * hit, 1.2f, 0.5f);
        g_ring(sx, sy, 48.0f + 16.0f * hit, 1.0f, 0.3f);
        break;
    case 7: {                                    /* GIANT: the old cypress, two thousand years in the same place */
        static const f32 TR[] = {58, 244, 70, 150, 80, 60, 112, 60, 120, 150, 136, 244};
        f32 lean = 1.2f * sin_turns(t * 0.05f) + 1.5f * hit;
        g_mode(G_PAINT); g_fill(TR, 6, 0.06f); g_mode(G_MAX);
        g_line(58.0f, 244.0f, 70.0f, 150.0f, 2.2f, 1.0f); g_line(70.0f, 150.0f, 80.0f + lean, 60.0f, 2.2f, 1.0f);
        g_line(136.0f, 244.0f, 120.0f, 150.0f, 2.2f, 1.0f); g_line(120.0f, 150.0f, 112.0f + lean, 60.0f, 2.2f, 1.0f);
        for (i = 0; i < 7; i++) {                /* the bark, in long twisting lines */
            f32 u = ((f32)i + 0.5f) / 7.0f, x0 = 62.0f + 70.0f * u, x1 = 82.0f + 28.0f * u + lean;
            g_line(x0, 240.0f, lerpf(x0, x1, 0.5f) + 3.0f * sin_turns(u * 2.0f), 150.0f, 1.0f, 0.4f);
            g_line(lerpf(x0, x1, 0.5f) + 3.0f * sin_turns(u * 2.0f), 150.0f, x1, 66.0f, 1.0f, 0.4f);
        }
        g_arc(97.0f, 240.0f, 14.0f, 0.5f, 1.0f, 1.6f, 0.8f);                  /* the hollow at its foot */
        g_line(58.0f, 244.0f, 40.0f, 240.0f, 2.0f, 0.8f); g_line(136.0f, 244.0f, 156.0f, 239.0f, 2.0f, 0.8f);
        for (i = 0; i < 6; i++) {                /* the broken top, and what still grows from it */
            f32 side = i & 1 ? 1.0f : -1.0f, y = 60.0f - (f32)(i / 2) * 15.0f, bx = 96.0f + lean + side * 8.0f, ex = bx + side * (34.0f - (f32)(i / 2) * 8.0f);
            g_line(bx, y + 8.0f, ex, y - 4.0f + 2.0f * sin_turns(t * 0.08f + (f32)i * 0.2f), 1.8f, 0.9f);
            g_arc(ex - side * 6.0f, y - 6.0f, 11.0f, 0.5f, 1.0f, 1.4f, 0.7f);
            g_arc(ex + side * 5.0f, y - 3.0f, 8.0f, 0.5f, 1.0f, 1.2f, 0.6f);
        }
        g_line(88.0f + lean, 60.0f, 92.0f + lean, 30.0f, 2.0f, 0.9f); g_line(104.0f + lean, 60.0f, 98.0f + lean, 22.0f, 2.0f, 0.9f);
        g_glow(97.0f, 150.0f, 70.0f, 0.1f + 0.15f * hit);
        break;
    }
    }
    g_dim(1.0f);
}

SMALL void tw_alishan_draw(const Vis *vis)
{
    static const f32 FAR[] = {-2, 152, 22, 140, 48, 148, 76, 128, 98, 140, 126, 116, 150, 136, 176, 128, 206, 146, 242, 134};
    static const f32 FG[] = {-2, 232, 50, 225, 110, 229, 170, 222, 242, 228};
    f32 dt = vis->dt, t = vis->t, sweep = vis->k[0], spin = vis->k[1], shim = vis->k[2], grav = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), sx = 126.0f, sy, r;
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
    sy = 150.0f - 76.0f * smooth01(sat(al_sun + al_st[AL_LIFT])) + 22.0f * minf(0.0f, al_sun + al_st[AL_LIFT]); r = (12.0f + 11.0f * al_sun + 2.0f * lev) * al_st[AL_SIZE];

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
    if (al_st[AL_TRAIN] > 0.5f && !al_train) { al_train = 1; al_trx = 262.0f; }   /* TRAIN: it keeps coming round */
    {   /* the red cypresses; GIANT: the old one on the left is the sacred tree, towering */
        f32 g = al_st[AL_GIANT], sw = al_st[AL_SWAY], gust = 1.0f + 0.6f * sin_turns(t * 0.37f);
        al_cypress(lerpf(26.0f, 40.0f, g), lerpf(58.0f, 6.0f, g), 244.0f, (2.0f * sin_turns(t * 0.06f) + (sw - 1.0f) * 1.4f * gust) * lerpf(1.0f, 0.4f, g), 0.85f, lerpf(1.0f, 1.8f, g));
        al_cypress(216.0f, lerpf(96.0f, 120.0f, g), 244.0f, -1.5f * sin_turns(t * 0.07f + 0.3f) + (sw - 1.0f) * 1.8f * gust, 0.8f, lerpf(1.0f, 0.8f, g));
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


/* ---- a lead for every sound: helpers ------------------------------------------------------------------------- */
typedef struct TwHit { uint32_t ser[NVOICE]; f32 hit, x; } TwHit;
/* 1 at a new note, falling away after; x is where on the keyboard the last one was, 0..1 */
static f32 tw_hit(const Vis *vis, TwHit *h)
{
    int i;
    for (i = 0; i < NVOICE; i++)
        if (vis->v[i].serial != h->ser[i]) {
            h->ser[i] = vis->v[i].serial;
            if (vis->v[i].on && !vis->fresh) { h->hit = 1.0f; h->x = tw_pf(vis->v[i].pitch); }
        }
    h->hit *= exp2fx(-vis->dt * 5.0f);
    return h->hit;
}
static void tw_fish(f32 x, f32 y, f32 s, f32 dir, f32 a)
{
    g_ellipse(x, y, 5.0f * s, 2.2f * s, 1.1f, a);
    g_line(x - dir * 5.0f * s, y, x - dir * 8.5f * s, y - 2.6f * s, 1.1f, a);
    g_line(x - dir * 5.0f * s, y, x - dir * 8.5f * s, y + 2.6f * s, 1.1f, a);
    g_disc(x + dir * 2.8f * s, y - 0.5f * s, 0.7f, a);
}
/* a soaring bird, wings held out and bent: the black kite over the harbour */
static void tw_kite(f32 x, f32 y, f32 s, f32 bank, f32 a)
{
    f32 c = cos_turns(bank), sn = sin_turns(bank);
    g_line(x, y, x - 9.0f * s * c, y - 9.0f * s * sn - 2.0f * s, 1.8f, a);
    g_line(x - 9.0f * s * c, y - 9.0f * s * sn - 2.0f * s, x - 15.0f * s * c, y - 15.0f * s * sn + 1.5f * s, 1.4f, a);
    g_line(x, y, x + 9.0f * s * c, y + 9.0f * s * sn - 2.0f * s, 1.8f, a);
    g_line(x + 9.0f * s * c, y + 9.0f * s * sn - 2.0f * s, x + 15.0f * s * c, y + 15.0f * s * sn + 1.5f * s, 1.4f, a);
    g_line(x, y, x - 1.5f * s, y + 5.0f * s, 1.4f, a);
    g_line(x, y, x + 1.5f * s, y + 5.0f * s, 1.4f, a);
}

/* (LIUQIU's eight waters: who else is down here) */
static TwHit lq_h;
static SMALL void lq_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f);
    int i;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    default:
    case 0:                                      /* LAGOON: a school of small fish, turning together */
        for (i = 0; i < 9; i++) {
            f32 h = twh(5100U + (uint32_t)i), u = fractf(t * 0.03f + 0.02f * (f32)i);
            f32 cx = 250.0f - u * 290.0f, x = cx + 22.0f * (h - 0.5f) + 6.0f * sin_turns(t * 0.3f + h);
            f32 y = 84.0f + 26.0f * sin_turns(u * 1.5f) + 26.0f * (twh(5150U + (uint32_t)i) - 0.5f) - 8.0f * hit * h;
            tw_fish(x, y, 0.9f + 0.5f * h, -1.0f, 0.55f + 0.4f * h);
        }
        break;
    case 1:                                      /* CORAL: a staghorn on the left of the reef, its tips lit by every note */
        for (i = 0; i < 5; i++) {
            f32 bx = 14.0f + (f32)i * 13.0f, by = 232.0f, lean = ((f32)i - 2.0f) * 4.0f + 1.5f * sin_turns(t * 0.12f + (f32)i * 0.2f);
            f32 h = 44.0f + 26.0f * twh(5200U + (uint32_t)i), mx = bx + lean, my = by - h * 0.55f, tx = bx + lean * 2.2f, ty = by - h;
            g_line(bx, by, mx, my, 2.6f, 0.85f);
            g_line(mx, my, tx, ty, 2.0f, 0.85f);
            g_line(mx, my, mx - 9.0f, my - 14.0f, 1.8f, 0.8f);
            g_line(mx, my + 8.0f, mx + 10.0f, my - 8.0f, 1.8f, 0.8f);
            g_disc(tx, ty, 2.2f + 1.5f * hit, 0.6f + 0.4f * hit);
            g_disc(mx - 9.0f, my - 14.0f, 2.0f + 1.5f * hit, 0.6f + 0.4f * hit);
            g_disc(mx + 10.0f, my - 8.0f, 2.0f + 1.5f * hit, 0.6f + 0.4f * hit);
            g_glow(tx, ty, 9.0f, 0.4f * hit);
        }
        tw_fish(30.0f + 14.0f * sin_turns(t * 0.07f), 150.0f + 5.0f * sin_turns(t * 0.11f), 1.3f, cos_turns(t * 0.07f) > 0.0f ? 1.0f : -1.0f, 0.9f);
        break;
    case 2:                                      /* CURRENT: the stream past the island, drawn in the long lines it runs in */
        for (i = 0; i < 7; i++) {
            f32 y0 = 92.0f + (f32)i * 20.0f, sp = 0.05f + 0.02f * twh(5300U + (uint32_t)i) + 0.1f * lev, q[26];
            int k;
            for (k = 0; k < 13; k++) {
                f32 x = (f32)k * 20.0f;
                q[k * 2] = x;
                q[k * 2 + 1] = y0 + (7.0f + 5.0f * hit) * sin_turns(x * 0.006f - t * sp * 4.0f + (f32)i * 0.21f);
            }
            g_poly(q, 13, 0, 1.2f, 0.4f);
            for (k = 0; k < 3; k++) {            /* what it carries */
                f32 x = fractf(t * sp + (f32)k * 0.33f + (f32)i * 0.17f) * 250.0f - 5.0f;
                g_disc(x, y0 + (7.0f + 5.0f * hit) * sin_turns(x * 0.006f - t * sp * 4.0f + (f32)i * 0.21f), 1.5f, 0.8f);
            }
        }
        break;
    case 3:                                      /* TURTLE: this year's hatchlings, paddling after her */
        for (i = 0; i < 4; i++) {
            f32 h = twh(5400U + (uint32_t)i), x = 34.0f + (f32)i * 17.0f + 8.0f * sin_turns(t * 0.06f + h), y = 96.0f + (f32)i * 26.0f + 7.0f * sin_turns(t * 0.09f + h * 3.0f) - 6.0f * hit;
            f32 fl = sin_turns(t * (0.9f + 0.4f * h) + h) * (5.0f + 3.0f * hit);
            g_ellipse(x, y, 7.0f, 5.0f, 1.4f, 0.95f);
            g_line(x - 3.0f, y - 3.0f, x + 3.0f, y + 3.0f, 0.8f, 0.5f); g_line(x - 3.0f, y + 3.0f, x + 3.0f, y - 3.0f, 0.8f, 0.5f);
            g_disc(x + 9.0f, y - 1.0f, 2.2f, 0.95f);
            g_line(x + 3.0f, y - 4.0f, x + 8.0f, y - 8.0f - fl, 2.0f, 0.9f);
            g_line(x + 3.0f, y + 4.0f, x + 8.0f, y + 8.0f + fl, 2.0f, 0.9f);
            g_line(x - 5.0f, y - 3.0f, x - 9.0f, y - 5.0f, 1.4f, 0.8f); g_line(x - 5.0f, y + 3.0f, x - 9.0f, y + 5.0f, 1.4f, 0.8f);
        }
        break;
    case 4:                                      /* SURF: the swell breaking along the top of the water */
        for (i = 0; i < 4; i++) {
            f32 x = fractf(t * 0.05f + (f32)i * 0.25f) * 300.0f - 40.0f, y = 78.0f, r = 13.0f + 5.0f * lev + 5.0f * hit;
            g_arc(x, y, r, 0.5f, 1.02f, 2.0f, 1.0f);
            g_arc(x + r * 0.55f, y - r * 0.25f, r * 0.5f, 0.6f, 1.25f, 1.6f, 0.9f);
            g_line(x - r, y, x - r - 22.0f, y + 3.0f, 1.6f, 0.7f);
            g_disc(x + r * 0.9f, y - r * 0.9f, 1.2f, 0.8f); g_disc(x + r * 1.2f, y - r * 0.5f, 1.0f, 0.7f);
            g_line(x - r * 0.6f, y + 8.0f, x + r * 0.4f, y + 20.0f + 10.0f * lev, 1.0f, 0.3f);   /* the foam it pushes down */
            g_line(x, y + 6.0f, x + r, y + 16.0f + 8.0f * lev, 1.0f, 0.3f);
        }
        break;
    case 5:                                      /* SPRAY: thrown up off the rock, falling back */
        for (i = 0; i < 26; i++) {
            f32 h = twh(5500U + (uint32_t)i), h2 = twh(5600U + (uint32_t)i), u = fractf(t * (0.35f + 0.3f * h) + h2);
            f32 x = 176.0f - 150.0f * h2 * u + 10.0f * h, y = 77.0f - (40.0f + 22.0f * hit) * h * 4.0f * u * (1.0f - u);
            g_disc(x, y, 0.8f + 1.4f * h2 * (1.0f - u), (0.4f + 0.6f * h) * (1.0f - u * 0.6f));
        }
        g_arc(180.0f, 78.0f, 18.0f + 6.0f * hit, 0.5f, 0.78f, 1.6f, 0.8f);
        break;
    case 6:                                      /* BUBBLE: a column of them from the bottom, a ring where each one goes */
        for (i = 0; i < 16; i++) {
            f32 h = twh(5700U + (uint32_t)i), h2 = twh(5800U + (uint32_t)i), u = fractf(t * (0.07f + 0.08f * h) + h2);
            f32 y = 232.0f - u * 152.0f, x = 40.0f + 34.0f * h2 + 7.0f * sin_turns(u * 2.0f + h) + (i & 1 ? 120.0f * h : 0.0f), r = 2.0f + 5.0f * h * (0.5f + u);
            g_ring(x, y, r, 1.1f, 0.85f);
            g_arc(x, y, r * 0.55f, 0.55f, 0.8f, 1.0f, 0.7f);
            if (u > 0.94f) g_ellipse(x, 78.0f, r + 30.0f * (u - 0.94f) * 16.0f, 2.0f + 5.0f * (u - 0.94f) * 16.0f, 1.0f, 1.0f - (u - 0.94f) * 16.0f); if (0) g_ring(x, 37.0f, r + 30.0f * (u - 0.94f) * 16.0f, 1.0f, 1.0f - (u - 0.94f) * 16.0f);
        }
        g_ring(40.0f + 180.0f * lq_h.x, 150.0f, 6.0f + 24.0f * (1.0f - hit), 1.2f, hit);
        break;
    case 7: {                                    /* TRENCH: off the shelf, where a whale shark goes by in the dark */
        f32 u = fractf(t * 0.018f), x = 300.0f - u * 400.0f, y = 176.0f + 8.0f * sin_turns(t * 0.05f), sw = 6.0f * sin_turns(t * 0.35f);
        static const f32 SH[] = {-52, 0, -30, -11, 10, -13, 40, -6, 52, 0, 40, 7, 6, 11, -30, 8};
        f32 q[16];
        for (i = 0; i < 8; i++) { q[i * 2] = x + SH[i * 2]; q[i * 2 + 1] = y + SH[i * 2 + 1]; }
        g_mode(G_PAINT); g_fill(q, 8, 0.05f); g_mode(G_MAX);
        g_poly(q, 8, 1, 1.6f, 0.8f);
        g_line(x + 52.0f, y, x + 70.0f, y - 14.0f + sw, 1.4f, 0.55f); g_line(x + 52.0f, y, x + 68.0f, y + 10.0f + sw, 1.4f, 0.55f);
        g_line(x - 2.0f, y - 13.0f, x + 8.0f, y - 24.0f, 1.4f, 0.55f); g_line(x + 8.0f, y - 24.0f, x + 16.0f, y - 12.0f, 1.4f, 0.55f);
        g_line(x - 20.0f, y + 7.0f, x - 8.0f, y + 20.0f, 1.2f, 0.5f);
        for (i = 0; i < 14; i++) g_disc(x - 34.0f + (f32)(i % 7) * 11.0f, y - 5.0f + (f32)(i / 7) * 7.0f, 0.9f, 0.5f + 0.5f * hit);   /* its spots */
        g_disc(x - 42.0f, y - 2.0f, 1.2f, 0.9f);
        for (i = 0; i < 5; i++) g_line(0.0f, 150.0f + (f32)i * 16.0f, 240.0f, 150.0f + (f32)i * 16.0f, 12.0f, 0.03f);   /* and the light gives out */
        break;
    }
    }
    g_dim(1.0f);
}

/* LIUQIU's eight sounds re-make the same reef: how high and rough the sea, how much light, the coral, the fish, the turtle */
enum { LQ_WL, LQ_CHOP, LQ_LIGHT, LQ_CORAL, LQ_FISH, LQ_FSPD, LQ_SWAY, LQ_TY, LQ_TSPD, LQ_BUB, LQ_SUN, LQ_SCHOOL, LQ_NS };
static const f32 LQS[8][LQ_NS] = {
    /*            wl     chop  light coral fish fspd sway  ty     tspd bub   sun   school */
    /* LAGOON  */ {  0.0f, 0.3f, 1.6f, 1.0f, 2.0f, 0.8f, 0.6f,   0.0f, 1.0f, 0.0f, 1.2f, 0.0f},
    /* CORAL   */ {  0.0f, 1.0f, 1.0f, 1.8f, 5.0f, 1.0f, 1.0f,  22.0f, 0.7f, 0.0f, 1.0f, 0.0f},
    /* CURRENT */ {  0.0f, 1.5f, 0.8f, 1.0f, 8.0f, 2.6f, 3.5f,   0.0f, 1.6f, 0.0f, 1.0f, 1.0f},
    /* TURTLE  */ {  0.0f, 1.0f, 1.2f, 1.0f, 0.0f, 1.0f, 1.0f, -32.0f, 1.9f, 0.0f, 1.0f, 0.0f},
    /* SURF    */ { -6.0f, 3.5f, 0.7f, 1.0f, 1.0f, 1.3f, 2.2f,   6.0f, 1.0f, 0.5f, 0.9f, 0.0f},
    /* SPRAY   */ {  4.0f, 2.5f, 1.3f, 1.0f, 2.0f, 1.0f, 1.4f,   0.0f, 1.0f, 0.3f, 1.6f, 0.0f},
    /* BUBBLE  */ {  0.0f, 0.8f, 0.9f, 1.0f, 1.0f, 0.8f, 0.8f,   0.0f, 1.0f, 2.2f, 1.0f, 0.0f},
    /* TRENCH  */ {-50.0f, 0.6f, 0.15f, 0.6f, 1.0f, 0.6f, 0.5f, 24.0f, 0.6f, 0.15f, 0.3f, 0.0f},
};
static f32 lq_st[LQ_NS], lq_bt, lq_fc;
SMALL void tw_liuqiu_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, glow = vis->k[0], halo = vis->k[1], drift = vis->k[2], surge = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), wl, chop, cx, cy, d, fl, xy[34];
    int i, j, held = 0;

    tw_style(lq_st, LQS[vis->algo & 7], LQ_NS, vis);
    wl = 74.0f + lq_st[LQ_WL] + surge * 15.0f * sin_turns(t * 0.075f);
    chop = (1.0f + 7.0f * drift) * lq_st[LQ_CHOP];
    if (vis->fresh) {
        for (i = 0; i < LQB; i++) lqb[i].live = 0;
        for (i = 0; i < 3; i++) lq_halo[i] = 9.0f;
        for (i = 0; i < NVOICE; i++) lq_ser[i] = vis->v[i].serial;
        lq_x = 110.0f; lq_dir = 1.0f; lq_y = 150.0f; lq_yv = 0.0f; lq_str = lq_strv = 0.0f; lq_idle = 1.0f; lq_breath = 0.0f;
    }
    for (i = 0; i < NVOICE; i++) {
        if (vis->v[i].on) held++;
        if (vis->v[i].serial != lq_ser[i]) {
            lq_ser[i] = vis->v[i].serial;
            if (vis->v[i].on) {
                lq_strv += 5.0f + 5.0f * tw_vel(&vis->v[i]);
                lq_halo[lq_hi] = 0.0f; lq_hi = (lq_hi + 1) % 3;
                for (j = 0; j < 3; j++) lq_bub(lq_x + lq_dir * 34.0f + rng_s(vis->rng) * 4.0f, lq_y - 4.0f + rng_s(vis->rng) * 4.0f, 1.5f + 2.5f * rng_f(vis->rng), vis->rng);
                lq_bub(30.0f + 180.0f * tw_pf(vis->v[i].pitch), 226.0f, 2.0f + 2.0f * rng_f(vis->rng), vis->rng);
                lq_idle = 3.0f;
            }
        }
    }
    lq_idle -= dt;
    if (lq_idle <= 0.0f) { lq_idle = 7.0f + 4.0f * rng_f(vis->rng); lq_breath = 3.4f; }       /* quiet: she goes up for air */
    lq_breath = maxf(0.0f, lq_breath - dt);
    spring(&lq_y, &lq_yv, lq_breath > 0.6f ? wl + 13.0f : 150.0f + lq_st[LQ_TY] + 6.0f * sin_turns(t * 0.06f), 1.7f, dt);
    spring_z(&lq_str, &lq_strv, 0.0f, 6.0f, 0.4f, dt);
    lq_x += lq_dir * (5.0f + 12.0f * lev + 8.0f * absf(lq_str)) * lq_st[LQ_TSPD] * dt;
    if (lq_x > 172.0f) lq_dir = -1.0f;
    if (lq_x < 66.0f) lq_dir = 1.0f;
    lq_sw += dt * (0.22f + 0.5f * lev) * (0.6f + 0.4f * lq_st[LQ_TSPD]);
    lq_bt += dt * lq_st[LQ_BUB] * 7.0f;
    while (lq_bt >= 1.0f) { lq_bt -= 1.0f; lq_bub(14.0f + 212.0f * rng_f(vis->rng), 228.0f, 1.0f + 2.5f * rng_f(vis->rng), vis->rng); }   /* the sand breathes */

    /* above the water: the sun, Vase Rock, the shore */
    g_glow(52.0f, 40.0f - 12.0f * glow, (30.0f + 20.0f * glow) * (0.7f + 0.3f * lq_st[LQ_SUN]), minf(1.0f, (0.2f + 0.4f * glow) * lq_st[LQ_SUN]));
    g_disc(52.0f, 40.0f - 12.0f * glow, 7.0f + 4.0f * glow, minf(1.0f, 0.85f * lq_st[LQ_SUN]));
    {
        static const f32 VR[] = {168, 80, 171, 62, 164, 50, 162, 38, 170, 30, 186, 27, 200, 31, 205, 40, 200, 52, 192, 62, 194, 80};
        static const f32 SH[] = {206, 80, 216, 66, 230, 60, 242, 58};
        g_mode(G_PAINT); g_rect(170.0f, 50.0f, 23.0f, 30.0f, 0.05f); g_rect(163.0f, 30.0f, 41.0f, 22.0f, 0.05f); g_mode(G_MAX);
        g_poly(VR, 11, 0, 1.4f, 0.8f * minf(1.0f, 0.4f + 0.6f * lq_st[LQ_SUN]));
        for (i = 0; i < 6; i++) {            /* it has a head of grass and scrub */
            f32 x = 167.0f + (f32)i * 6.5f, sw = 1.5f * sin_turns(t * 0.15f + (f32)i * 0.2f);
            g_line(x, 29.0f, x + sw - 2.0f, 22.0f, 1.0f, 0.7f); g_line(x, 29.0f, x + sw + 2.0f, 21.0f, 1.0f, 0.7f);
        }
        g_line(176.0f, 44.0f, 182.0f, 58.0f, 0.9f, 0.3f); g_line(190.0f, 40.0f, 186.0f, 54.0f, 0.9f, 0.3f);
        g_poly(SH, 4, 0, 1.2f, 0.5f);
    }
    /* the surface, from underneath */
    g_mode(G_PAINT); g_rect(0.0f, wl + 2.0f, 240.0f, 240.0f - wl, 0.022f); g_mode(G_MAX);
    for (j = 0; j < 17; j++) {
        xy[j * 2] = (f32)j * 15.0f;
        xy[j * 2 + 1] = wl + chop * 0.6f * (sin_turns((f32)j * 0.21f + t * 0.31f) + 0.6f * sin_turns((f32)j * 0.47f - t * 0.5f));
    }
    g_poly(xy, 17, 0, 1.6f, 0.8f);
    for (i = 0; i < 6; i++) {                    /* the light coming down */
        f32 x = 18.0f + (f32)i * 40.0f + 8.0f * sin_turns(t * 0.04f + (f32)i * 0.3f), a = (0.05f + 0.3f * glow) * lq_st[LQ_LIGHT] * (0.6f + 0.4f * sin_turns(t * 0.11f + (f32)i * 0.37f));
        g_beam(x, wl + 2.0f, x - 26.0f, wl + 60.0f + 100.0f * glow, 5.0f, 22.0f, a, 0.0f, 0.0f);
    }
    /* the bottom: sand, coral that sways, weed */
    for (j = 0; j < 17; j++) { xy[j * 2] = (f32)j * 15.0f; xy[j * 2 + 1] = 230.0f + 3.0f * sin_turns((f32)j * 0.13f) + 2.0f * sin_turns((f32)j * 0.31f); }
    g_poly(xy, 17, 0, 1.2f, 0.45f);
    for (i = 0; i < 6; i++) {
        f32 x = 16.0f + (f32)i * 42.0f + 10.0f * twh(5200U + (uint32_t)i), sw = (1.0f + 5.0f * drift) * lq_st[LQ_SWAY] * sin_turns(t * (0.13f + 0.05f * lq_st[LQ_SWAY]) + (f32)i * 0.23f), h = (16.0f + 16.0f * twh(5300U + (uint32_t)i)) * lq_st[LQ_CORAL];
        if (i & 1) {                             /* branching coral */
            g_line(x, 230.0f, x + sw * 0.3f, 230.0f - h * 0.5f, 2.0f, 0.6f);
            g_line(x + sw * 0.3f, 230.0f - h * 0.5f, x - 7.0f + sw, 230.0f - h, 1.6f, 0.6f);
            g_line(x + sw * 0.3f, 230.0f - h * 0.5f, x + 7.0f + sw, 230.0f - h * 0.95f, 1.6f, 0.6f);
            g_line(x - 3.5f + sw * 0.6f, 230.0f - h * 0.75f, x - 10.0f + sw, 230.0f - h * 0.8f, 1.2f, 0.5f);
            g_line(x + 3.5f + sw * 0.6f, 230.0f - h * 0.72f, x + 12.0f + sw, 230.0f - h * 0.7f, 1.2f, 0.5f);
            g_disc(x - 7.0f + sw, 230.0f - h, 1.4f, 0.7f); g_disc(x + 7.0f + sw, 230.0f - h * 0.95f, 1.4f, 0.7f);
        } else {                                 /* weed */
            int s;
            for (s = -1; s <= 1; s++) {
                f32 p[6];
                p[0] = x + (f32)s * 4.0f; p[1] = 230.0f; p[2] = x + (f32)s * 6.0f + sw; p[3] = 230.0f - h * 0.55f; p[4] = x + (f32)s * 5.0f + sw * 2.2f; p[5] = 230.0f - h * 1.1f;
                g_poly(p, 3, 0, 1.3f, 0.45f);
            }
        }
    }
    /* small fish: more of them the more notes are down */
    lq_fc += dt * lq_st[LQ_FSPD];
    for (i = 0; i < 16; i++) {
        f32 h = twh(5400U + (uint32_t)i), ph = lq_fc * (0.035f + 0.02f * h * (1.0f - lq_st[LQ_SCHOOL])) + h * 5.0f * (1.0f - 0.9f * lq_st[LQ_SCHOOL]) + (f32)i * 0.012f * lq_st[LQ_SCHOOL];
        f32 x = 120.0f + 105.0f * sin_turns(ph), y = lerpf(112.0f + 80.0f * h, 124.0f + 26.0f * h, lq_st[LQ_SCHOOL]) + 8.0f * sin_turns(ph * 2.3f), dd = cos_turns(ph) > 0.0f ? 1.0f : -1.0f;
        f32 on = sat(3.0f + (f32)held * 2.0f + lq_st[LQ_FISH] - (f32)i);   /* fish come and go one by one */
        if (on <= 0.01f) continue;
        g_line(x - dd * 3.5f, y, x + dd * 3.5f, y, 2.4f, 0.7f * on);
        g_line(x - dd * 3.5f, y, x - dd * 6.5f, y - 2.5f, 1.0f, 0.7f * on); g_line(x - dd * 3.5f, y, x - dd * 6.5f, y + 2.5f, 1.0f, 0.7f * on);
    }
    /* the turtle */
    cx = lq_x; cy = lq_y; d = lq_dir; fl = sin_turns(lq_sw) * 0.7f + lq_str;
    for (i = 0; i < 3; i++)
        if (lq_halo[i] < 1.0f) {
            int k, nk = 1 + (int)(halo * 3.99f);
            for (k = 0; k < nk; k++) { f32 rr = 30.0f + (30.0f + 60.0f * halo) * lq_halo[i] + (f32)k * 7.0f; g_ellipse(cx, cy, rr * 1.25f, rr * 0.8f, 1.0f, 0.55f * (1.0f - lq_halo[i]) / (1.0f + (f32)k * 0.6f)); }
            lq_halo[i] += dt * 0.9f;
        }
    {
        f32 p[8];
        /* the far flipper, then the shell over it, then the near one */
        p[0] = cx + d * 8.0f; p[1] = cy - 10.0f; p[2] = cx + d * 20.0f; p[3] = cy - 9.0f; p[4] = cx + d * (19.0f - fl * 3.0f); p[5] = cy - 22.0f - fl * 7.0f; p[6] = cx + d * (6.0f - fl * 6.0f); p[7] = cy - 33.0f - fl * 9.0f;
        g_mode(G_PAINT); g_fill(p, 4, 0.2f); g_mode(G_MAX); g_poly(p, 4, 1, 1.0f, 0.5f);
        g_line(cx - d * 22.0f, cy - 6.0f, cx - d * 33.0f, cy - 11.0f - fl * 3.0f, 3.0f, 0.5f);
        g_line(cx - d * 25.0f, cy + 1.0f, cx - d * 33.0f, cy + 3.0f, 1.6f, 0.8f);                          /* tail */
        g_line(cx + d * 22.0f, cy - 1.0f, cx + d * 30.0f, cy - 3.0f, 6.0f, 0.75f);                         /* neck */
        g_mode(G_PAINT); g_ellipse(cx + d * 33.0f, cy - 4.0f, 7.5f, 5.5f, 0.0f, 0.5f); g_ellipse(cx, cy, 27.0f, 17.0f, 0.0f, 0.13f); g_mode(G_MAX);
        g_ellipse(cx + d * 33.0f, cy - 4.0f, 7.5f, 5.5f, 1.2f, 1.0f);
        g_mode(G_PAINT); g_disc(cx + d * 35.5f, cy - 5.5f, 1.4f, 0.0f); g_mode(G_MAX);
        g_line(cx + d * 37.0f, cy - 1.5f, cx + d * 40.0f, cy - 2.2f, 0.9f, 0.9f);
        g_ellipse(cx, cy, 27.0f, 17.0f, 1.6f, 1.0f);
        g_ellipse(cx, cy - 1.0f, 17.0f, 9.5f, 1.0f, 0.5f);
        for (i = 0; i < 8; i++) {
            f32 a = ((f32)i + 0.5f) / 8.0f;
            g_line(cx + cos_turns(a) * 17.0f, cy - 1.0f + sin_turns(a) * 9.5f, cx + cos_turns(a) * 26.0f, cy + sin_turns(a) * 16.2f, 1.0f, 0.45f);
        }
        g_line(cx - 9.0f, cy - 1.0f, cx + 9.0f, cy - 1.0f, 1.0f, 0.4f);
        g_line(cx - 4.5f, cy - 9.0f, cx - 4.5f, cy + 7.0f, 1.0f, 0.3f); g_line(cx + 4.5f, cy - 9.0f, cx + 4.5f, cy + 7.0f, 1.0f, 0.3f);
        p[0] = cx + d * 8.0f; p[1] = cy + 11.0f; p[2] = cx + d * 22.0f; p[3] = cy + 8.0f; p[4] = cx + d * (21.0f - fl * 4.0f); p[5] = cy + 24.0f + fl * 8.0f; p[6] = cx + d * (4.0f - fl * 8.0f); p[7] = cy + 38.0f + fl * 10.0f;
        g_mode(G_PAINT); g_fill(p, 4, 0.55f); g_mode(G_MAX); g_poly(p, 4, 1, 1.3f, 1.0f);
        g_line(cx - d * 20.0f, cy + 9.0f, cx - d * 31.0f, cy + 17.0f + fl * 4.0f, 3.6f, 0.9f);
    }
    if (lq_breath > 0.6f && lq_y < wl + 22.0f) g_ellipse(cx + d * 33.0f, wl, 9.0f, 2.2f, 1.0f, 0.7f);
    /* bubbles */
    for (i = 0; i < LQB; i++) {
        LqB *b = &lqb[i];
        if (!b->live) continue;
        b->y -= dt * (16.0f + 6.0f * b->r);
        if (b->y < wl + 2.0f) { b->live = 0; continue; }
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


/* (TAITUNG's eight voices: what else the east coast has out this morning) */
static TwHit td_h;
static void td_balloon(f32 bx, f32 by, f32 sc, f32 burn, int stripes)
{
    int i;
    g_mode(G_PAINT); g_ellipse(bx, by, 13.0f * sc, 15.0f * sc, 0.0f, 0.06f); g_mode(G_MAX);
    g_ellipse(bx, by, 13.0f * sc, 15.0f * sc, 1.5f, 1.0f);
    for (i = 1; i <= stripes; i++) g_ellipse(bx, by, 13.0f * sc * (f32)i / (f32)(stripes + 1), 15.0f * sc, 0.9f, 0.55f);
    g_arc(bx, by + 2.0f * sc, 13.0f * sc, 0.03f, 0.47f, 0.9f, 0.5f);
    g_line(bx - 8.0f * sc, by + 12.0f * sc, bx - 3.5f * sc, by + 23.0f * sc, 0.9f, 0.8f); g_line(bx + 8.0f * sc, by + 12.0f * sc, bx + 3.5f * sc, by + 23.0f * sc, 0.9f, 0.8f);
    g_rect(bx - 4.0f * sc, by + 23.0f * sc, 8.0f * sc, 5.5f * sc, 0.75f);
    g_line(bx, by + 21.0f * sc, bx, by + (21.0f - 5.0f - 6.0f * burn) * sc, 1.6f, 0.5f + 0.5f * burn);
    g_glow(bx, by + 15.0f * sc, 10.0f * sc, 0.6f * burn);
}
static SMALL void td_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f);
    int i, j;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    default:
    case 0:                                      /* HO: the balloons of Luye going up, the burner on with every note */
        td_balloon(36.0f + 4.0f * sin_turns(t * 0.04f), 46.0f - 5.0f * sin_turns(t * 0.06f) - 4.0f * hit, 1.15f, hit, 3);
        td_balloon(206.0f + 3.0f * sin_turns(t * 0.05f + 0.3f), 34.0f - 4.0f * sin_turns(t * 0.05f) - 3.0f * hit, 0.9f, hit * 0.8f, 2);
        td_balloon(84.0f, 20.0f + 2.0f * sin_turns(t * 0.07f), 0.5f, hit * 0.5f, 1);
        break;
    case 1: {                                    /* AH: Sanxiantai, eight arches over the water to the island */
        f32 y = 132.0f;
        for (i = 0; i < 8; i++) {
            f32 x = 26.0f + (f32)i * 22.0f, lit = sat(1.0f - absf(td_h.x * 8.0f - (f32)i - 0.5f)) * hit;
            g_arc(x + 11.0f, y, 11.0f, 0.5f, 1.0f, 1.8f + 1.0f * lit, 0.9f);
            g_arc(x + 11.0f, y + 2.5f, 11.0f, 0.5f, 1.0f, 1.0f, 0.5f);
            for (j = 1; j < 4; j++) g_line(x + 11.0f + cos_turns(0.5f + (f32)j * 0.125f) * 11.0f, y + sin_turns(0.5f + (f32)j * 0.125f) * 11.0f, x + 11.0f + cos_turns(0.5f + (f32)j * 0.125f) * 11.0f, y + 2.5f + sin_turns(0.5f + (f32)j * 0.125f) * 11.0f, 0.8f, 0.5f);
            g_line(x, y, x, y + 7.0f, 1.6f, 0.9f);
            g_glow(x + 11.0f, y - 9.0f, 9.0f, 0.5f * lit);
            g_arc(x + 11.0f, y + 9.0f, 9.0f, 0.05f, 0.45f, 0.9f, 0.2f + 0.2f * sin_turns(t * 0.3f + (f32)i * 0.2f));   /* and each one again in the sea */
        }
        g_line(202.0f, y, 202.0f, y + 7.0f, 1.6f, 0.9f);
        {
            static const f32 IS[] = {198, 139, 206, 126, 214, 120, 220, 127, 227, 116, 234, 128, 240, 139};
            f32 q[14];
            for (i = 0; i < 14; i++) q[i] = IS[i];
            g_mode(G_PAINT); g_fill(q, 7, 0.05f); g_mode(G_MAX);
            g_poly(q, 7, 0, 1.4f, 0.9f);
        }
        g_line(0.0f, y, 26.0f, y, 1.6f, 0.9f);
        break;
    }
    case 2:                                      /* HEY: flying fish, out of the swell and across */
        for (i = 0; i < 5; i++) {
            f32 h = twh(6300U + (uint32_t)i), u = fractf(t * (0.16f + 0.08f * h) + h), x = 250.0f - u * 270.0f - 20.0f * h, base = 118.0f + 36.0f * twh(6350U + (uint32_t)i);
            f32 arc = 4.0f * u * (1.0f - u), y = base - (20.0f + 14.0f * h + 12.0f * hit) * arc, sl = (u - 0.5f) * 0.5f, sc = 1.0f + 0.6f * twh(6350U + (uint32_t)i), fl = sin_turns(t * 5.0f + h) * 2.0f;
            if (arc > 0.03f) {
                g_ellipse(x, y, 7.0f * sc, 2.4f * sc, 1.4f, 1.0f);
                g_line(x + 6.0f * sc, y + sl * 6.0f, x + 11.0f * sc, y - 3.0f * sc + sl * 12.0f, 1.2f, 1.0f); g_line(x + 6.0f * sc, y + sl * 6.0f, x + 11.0f * sc, y + 4.0f * sc + sl * 12.0f, 1.2f, 1.0f);
                g_line(x - 2.0f * sc, y - 1.0f, x + 6.0f * sc, y - (9.0f + fl) * sc, 1.2f, 0.95f); g_line(x + 6.0f * sc, y - (9.0f + fl) * sc, x + 3.0f * sc, y - 1.0f, 1.0f, 0.8f);   /* the wing it glides on */
                g_line(x - 1.0f * sc, y + 1.0f, x + 5.0f * sc, y + (6.0f + fl * 0.5f) * sc, 1.0f, 0.8f);
                g_disc(x - 4.5f * sc, y - 0.5f, 0.9f, 0.0f);
            }
            g_ellipse(250.0f - 20.0f * h, base, 5.0f + 12.0f * u, 1.2f + 2.0f * u, 0.9f, 0.6f * (1.0f - u));         /* where it left the water */
            if (u > 0.9f) g_ellipse(x, base, 4.0f + 60.0f * (u - 0.9f), 1.0f + 12.0f * (u - 0.9f), 0.9f, 0.7f);
        }
        break;
    case 3: {                                    /* HUM: sugar apples, heavy on the branch; Taitung's own fruit */
        f32 sw = 2.0f * sin_turns(t * 0.12f) + 5.0f * hit * sin_turns(t * 1.4f);
        g_line(0.0f, 10.0f, 44.0f, 20.0f, 2.2f, 0.95f); g_line(44.0f, 20.0f, 84.0f, 14.0f, 1.8f, 0.95f); g_line(44.0f, 20.0f, 66.0f, 34.0f, 1.4f, 0.9f);
        for (i = 0; i < 5; i++) { f32 lx = 12.0f + (f32)i * 17.0f, ly = 12.0f + (f32)i * 1.6f - (i > 2 ? (f32)(i - 2) * 4.0f : 0.0f); g_ellipse(lx + 4.0f, ly - 6.0f + 0.3f * sw, 7.0f, 2.8f, 1.0f, 0.75f); g_line(lx - 3.0f, ly - 6.0f + 0.3f * sw, lx + 11.0f, ly - 6.0f + 0.3f * sw, 0.8f, 0.5f); }
        for (i = 0; i < 3; i++) {
            static const f32 FX[3] = {26.0f, 58.0f, 80.0f}, FY[3] = {17.0f, 33.0f, 15.0f}, FR[3] = {13.0f, 11.0f, 8.5f};
            f32 fx = FX[i] + sw * (1.0f + 0.3f * (f32)i), fy = FY[i] + 6.0f + FR[i], r = FR[i] * (1.0f + 0.06f * hit);
            g_line(FX[i], FY[i], fx, fy - r, 1.2f, 0.9f);
            g_mode(G_PAINT); g_disc(fx, fy, r, 0.07f); g_mode(G_MAX);
            g_ring(fx, fy, r, 1.5f, 1.0f);
            for (j = 0; j < 9; j++) {            /* its scales */
                f32 an = (f32)j / 9.0f + 0.05f * (f32)i;
                g_arc(fx + cos_turns(an) * r * 0.62f, fy + sin_turns(an) * r * 0.62f, r * 0.3f, an - 0.25f, an + 0.25f, 1.0f, 0.75f);
            }
            g_arc(fx, fy, r * 0.28f, 0.55f, 0.95f, 1.0f, 0.75f); g_arc(fx, fy + r * 0.2f, r * 0.28f, 0.05f, 0.45f, 1.0f, 0.75f);
        }
        break;
    }
    case 4:                                      /* CHOIR: the daylilies of Taimali, a hillside of them opening */
        for (i = 0; i < 11; i++) {
            f32 h = twh(6400U + (uint32_t)i), x = 8.0f + (f32)i * 22.5f + 6.0f * h, y = 166.0f - 4.0f * h, hh = 22.0f + 16.0f * h, sw = 2.5f * sin_turns(t * 0.2f + h), op = 0.45f + 0.55f * sat(sin_turns(t * 0.08f + h) + hit);
            g_line(x, y, x + sw, y - hh, 1.2f, 0.85f);
            g_line(x, y, x - 6.0f, y - hh * 0.45f, 1.0f, 0.6f); g_line(x, y, x + 7.0f, y - hh * 0.35f, 1.0f, 0.6f);
            for (j = -2; j <= 2; j++) {
                f32 an = 0.75f + (f32)j * 0.075f * op * 1.6f, px = x + sw + cos_turns(an) * 9.0f, py = y - hh + sin_turns(an) * 9.0f;
                g_line(x + sw, y - hh, px, py, 1.6f, 1.0f);
                g_line(px, py, px + (f32)j * 1.6f * op, py + 2.5f * op, 1.2f, 0.9f);     /* the petal curling back */
            }
            g_disc(x + sw, y - hh - 6.0f, 1.0f, 0.9f);
        }
        break;
    case 5: {                                    /* FLUTE: the South Link train along the sea at Duoliang */
        f32 y = 146.0f, x0 = 320.0f - fractf(t * 0.045f) * 470.0f;
        g_line(0.0f, y, 240.0f, y, 1.6f, 0.9f); g_line(0.0f, y + 3.0f, 240.0f, y + 3.0f, 1.0f, 0.6f);
        for (i = 0; i < 9; i++) { g_line(8.0f + (f32)i * 28.0f, y + 3.0f, 8.0f + (f32)i * 28.0f, y + 16.0f, 1.8f, 0.7f); g_arc(22.0f + (f32)i * 28.0f, y + 3.0f, 14.0f, 0.0f, 0.5f, 0.8f, 0.0f); }
        for (i = 0; i < 4; i++) {
            f32 x = x0 + (f32)i * 37.0f;
            g_mode(G_PAINT); g_rect(x, y - 13.0f, 35.0f, 12.0f, 0.06f); g_mode(G_MAX);
            g_line(x + (i == 0 ? 6.0f : 0.0f), y - 13.0f, x + 35.0f, y - 13.0f, 1.3f, 1.0f); g_line(x, y - 1.0f, x + 35.0f, y - 1.0f, 1.3f, 1.0f);
            g_line(x, y - (i == 0 ? 6.0f : 13.0f), x, y - 1.0f, 1.3f, 1.0f); g_line(x + 35.0f, y - 13.0f, x + 35.0f, y - 1.0f, 1.3f, 1.0f);
            if (i == 0) g_line(x, y - 6.0f, x + 6.0f, y - 13.0f, 1.3f, 1.0f);
            for (j = 0; j < 4; j++) g_rect(x + 6.0f + (f32)j * 7.0f, y - 10.5f, 5.0f, 4.0f, 0.5f + 0.5f * hit);
            g_line(x + 2.0f, y - 5.0f, x + 34.0f, y - 5.0f, 0.9f, 0.7f);
        }
        g_disc(x0 + 2.0f, y - 4.0f, 1.3f, 1.0f); g_glow(x0, y - 4.0f, 9.0f, 0.5f);
        break;
    }
    case 6:                                      /* BAMBOO: a stand of it at the edge of the picture, knocking in the wind */
        for (i = 0; i < 5; i++) {
            f32 h = twh(6500U + (uint32_t)i), bx = (i < 3 ? 6.0f + (f32)i * 12.0f : 214.0f + (f32)(i - 3) * 13.0f), sw = (3.0f + 4.0f * h) * sin_turns(t * (0.13f + 0.05f * h) + h) + 6.0f * hit * (i & 1 ? 1.0f : -1.0f);
            for (j = 0; j < 6; j++) {
                f32 f0 = (f32)j / 6.0f, f1 = (f32)(j + 1) / 6.0f, x0 = bx + sw * f0 * f0, x1 = bx + sw * f1 * f1, y0 = 104.0f - f0 * (92.0f + 10.0f * h), y1 = 104.0f - f1 * (92.0f + 10.0f * h);
                g_line(x0 - 1.8f, y0, x1 - 1.8f, y1, 1.0f, 0.95f); g_line(x0 + 1.8f, y0, x1 + 1.8f, y1, 1.0f, 0.95f);
                g_line(x1 - 2.6f, y1, x1 + 2.6f, y1, 1.4f, 1.0f);                                      /* the joint */
                if (j > 2) { f32 d = (j + i) & 1 ? 1.0f : -1.0f; g_line(x1, y1, x1 + d * 12.0f, y1 + 3.0f, 0.9f, 0.8f); g_ellipse(x1 + d * 15.0f, y1 + 5.0f + sw * 0.2f, 5.0f, 1.5f, 0.9f, 0.85f); g_ellipse(x1 + d * 11.0f, y1 - 2.0f + sw * 0.2f, 4.5f, 1.4f, 0.9f, 0.7f); }
            }
        }
        break;
    case 7: {                                    /* SHOUT: Donghe's break, and somebody up on it */
        f32 u = fractf(t * 0.06f), x0 = 290.0f - u * 380.0f, hgt = (20.0f + 6.0f * lev) * sin_turns(u * 0.5f) + 6.0f * hit, q[32];
        for (i = 0; i < 16; i++) { f32 f = (f32)i / 15.0f, b = sin_turns(f * 0.5f); q[i * 2] = x0 - 56.0f + f * 112.0f - (f < 0.4f ? 14.0f * (0.4f - f) * b : 0.0f); q[i * 2 + 1] = 148.0f - hgt * b * b; }
        g_poly(q, 16, 0, 2.0f, 1.0f);
        g_arc(x0 - 20.0f, 148.0f - hgt * 0.72f, hgt * 0.3f + 2.0f, 0.42f, 0.98f, 1.6f, 0.95f);
        for (i = 0; i < 5; i++) g_line(x0 - 6.0f + (f32)i * 11.0f, 146.0f, x0 + (f32)i * 9.0f, 149.0f - hgt * (0.8f - 0.14f * (f32)i), 0.9f, 0.4f);
        {                                        /* the surfer, knees bent, arms out */
            f32 px = x0 + 16.0f, py = 148.0f - hgt * 0.62f, ln = 0.04f * sin_turns(t * 0.5f) + 0.06f * hit;
            g_line(px - 11.0f, py + 3.0f, px + 12.0f, py - 2.0f, 2.2f, 1.0f);
            g_line(px - 4.0f, py + 1.0f, px - 1.0f, py - 6.0f, 1.6f, 1.0f); g_line(px + 5.0f, py - 1.0f, px + 1.0f, py - 6.0f, 1.6f, 1.0f);
            g_line(px, py - 6.0f, px + 14.0f * sin_turns(ln), py - 6.0f - 9.0f, 2.0f, 1.0f);
            g_disc(px + 18.0f * sin_turns(ln), py - 18.0f, 2.6f, 1.0f);
            g_line(px + 10.0f * sin_turns(ln), py - 13.0f, px - 9.0f, py - 15.0f - 5.0f * hit, 1.3f, 1.0f); g_line(px + 10.0f * sin_turns(ln), py - 13.0f, px + 11.0f, py - 10.0f + 4.0f * hit, 1.3f, 1.0f);
        }
        for (i = 0; i < 10; i++) { f32 h = twh(6600U + (uint32_t)i), v = fractf(t * 0.8f + h); g_disc(x0 - 28.0f - 22.0f * h * v, 148.0f - hgt * (0.9f + 0.4f * h * 4.0f * v * (1.0f - v)), 1.0f + h, (1.0f - v) * sin_turns(u * 0.5f)); }
        break;
    }
    }
    g_dim(1.0f);
}

/* TAITUNG's eight sounds re-make the same shore: the sun, its rays, how the singers stand, step and lift their hands */
enum { TD_SUNY, TD_SUNR, TD_RAYS, TD_NRAY, TD_SPIN, TD_STEP, TD_JUMP, TD_ARMS, TD_ARC, TD_SPACE, TD_BAL, TD_FUZZ, TD_NS };
static const f32 TDS[8][TD_NS] = {
    /*           suny   sunr  rays  nray  spin  step  jump  arms  arc   space bal   fuzz */
    /* HO     */ { 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f},
    /* AH     */ {-8.0f, 1.3f, 1.6f, 4.0f, 0.6f, 0.7f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f, 0.0f},
    /* HEY    */ { 0.0f, 1.0f, 1.1f, 0.0f, 1.5f, 2.4f, 1.0f, 0.3f, 0.0f, 1.0f, 1.0f, 0.1f},
    /* HUM    */ {22.0f, 0.9f, 0.4f, -2.0f, 0.3f, 0.45f, 0.0f, -0.4f, 0.0f, 0.92f, 0.8f, 0.0f},
    /* CHOIR  */ { 0.0f, 1.1f, 1.2f, 2.0f, 0.5f, 0.6f, 0.0f, 0.2f, 1.0f, 0.95f, 1.0f, 0.0f},
    /* FLUTE  */ {-4.0f, 0.9f, 0.7f, -3.0f, 0.4f, 0.8f, 0.0f, 0.0f, 0.0f, 1.0f, 1.8f, 0.0f},
    /* BAMBOO */ { 0.0f, 1.0f, 1.0f, 8.0f, 2.2f, 1.4f, 0.4f, 0.0f, -0.3f, 0.82f, 1.0f, 0.0f},
    /* SHOUT  */ {-6.0f, 1.2f, 1.8f, 3.0f, 2.0f, 1.8f, 1.6f, 0.8f, 0.0f, 1.04f, 1.0f, 0.6f},
};
static f32 td_st[TD_NS], td_spin;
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
        g_line(sx + cos_turns(a) * (r + 5.0f), sy + sin_turns(a) * (r + 5.0f), sx + cos_turns(a) * l, sy + sin_turns(a) * l, 1.3f, 0.5f);
    }
    for (i = 0; i < 5; i++)
        if (td_ring[i] < 1.0f) {
            f32 rr = r + 6.0f + 120.0f * td_ring[i], a = 0.75f * (1.0f - td_ring[i]);
            g_arc(sx, sy, rr, 0.5f, 1.0f, 1.3f, a);
            td_ring[i] += dt / (0.7f + 3.0f * tail);
        }
    g_glow(sx, sy, r * 3.0f, 0.3f + 0.4f * lev);
    g_mode(G_PAINT); g_disc(sx, sy, r, 0.8f); g_mode(G_MAX);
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
        f32 bx = -20.0f + 280.0f * td_bal, by = 40.0f + 8.0f * sin_turns(t * 0.05f);
        f32 bs = td_st[TD_BAL];
        g_ellipse(bx, by, 8.0f * bs, 9.0f * bs, 1.2f, 0.6f); g_ellipse(bx, by, 3.5f * bs, 9.0f * bs, 0.9f, 0.4f);
        g_line(bx - 5.0f * bs, by + 7.0f * bs, bx - 2.0f * bs, by + 14.0f * bs, 0.8f, 0.5f); g_line(bx + 5.0f * bs, by + 7.0f * bs, bx + 2.0f * bs, by + 14.0f * bs, 0.8f, 0.5f);
        g_rect(bx - 2.5f * bs, by + 14.0f * bs, 5.0f * bs, 3.5f * bs, 0.6f);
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
        }
    }
    for (i = 0; i < TDN; i++) {                  /* the joined hands: a wave runs along them */
        f32 x = hx[i], y = hy[i], st = sin_turns(td_step + (f32)i * 0.5f), m = td_m[i];
        if (i + 1 < TDN) {
            f32 mx = (hx[i] + hx[i + 1]) * 0.5f, my = (hy[i] + hy[i + 1]) * 0.5f + 17.0f - (2.0f + 9.0f * depth) * sin_turns(t * 0.5f + (f32)i * waves / (f32)TDN) - 6.0f * (td_m[i] + td_m[i + 1]) - td_st[TD_ARMS] * 16.0f;
            g_line(x + 5.0f, y + 9.0f, mx, my, 1.6f, 0.9f);
            g_line(hx[i + 1] - 5.0f, hy[i + 1] + 9.0f, mx, my, 1.6f, 0.9f);
        }
        g_mode(G_PAINT); g_disc(x, y, 5.5f, 0.12f + 0.5f * m); g_mode(G_MAX);
        g_ring(x, y, 5.5f, 1.4f, 1.0f);
        g_disc(x - 2.0f, y - 1.0f, 0.8f, 1.0f); g_disc(x + 2.0f, y - 1.0f, 0.8f, 1.0f);
        if (m > 0.05f) g_ellipse(x, y + 2.4f, 1.8f, 0.6f + 2.0f * m, 1.0f, 1.0f); else g_line(x - 1.5f, y + 2.5f, x + 1.5f, y + 2.5f, 1.0f, 0.9f);
        { f32 q[8]; q[0] = x - 5.0f; q[1] = y + 8.0f; q[2] = x + 5.0f; q[3] = y + 8.0f; q[4] = x + 6.5f; q[5] = y + 26.0f; q[6] = x - 6.5f; q[7] = y + 26.0f;
          g_mode(G_PAINT); g_fill(q, 4, 0.22f + 0.5f * m); g_mode(G_MAX); g_poly(q, 4, 1, 1.3f, 0.95f); g_line(x - 5.8f, y + 17.0f, x + 5.8f, y + 17.0f, 1.0f, 0.6f); }
        g_line(x, y + 5.5f, x, y + 8.0f, 2.0f, 0.95f);
        g_line(x - 3.0f, y + 26.0f, x - 4.0f - st * 3.0f, y + 40.0f - maxf(0.0f, st) * 3.0f, 1.8f, 0.9f);
        g_line(x + 3.0f, y + 26.0f, x + 4.0f - st * 3.0f, y + 40.0f - maxf(0.0f, -st) * 3.0f, 1.8f, 0.9f);
        if (m > 0.2f) { g_arc(x, y - 4.0f, 9.0f + 6.0f * (1.0f - m), 0.62f, 0.88f, 1.0f, 0.7f * m); }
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


/* (JIUFEN's eight sounds: what is playing, up over the stair) */
static TwHit jf_h;
static SMALL void jf_note(f32 x, f32 y, f32 a)
{
    g_ellipse(x, y, 2.6f, 1.9f, 1.6f, a); g_line(x + 2.4f, y, x + 2.4f, y - 9.0f, 1.2f, a); g_line(x + 2.4f, y - 9.0f, x + 6.0f, y - 7.0f, 1.2f, a);
}
static SMALL void jf_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f), cx = 120.0f, cy = 30.0f;
    int i;
    if (a <= 0.01f)
        return;
    g_dim(a);
    g_mode(G_PAINT); g_ellipse(cx, cy, 44.0f, 27.0f, 0.0f, 0.03f); g_mode(G_MAX);   /* a little dark for it to sit in */
    switch (algo) {
    default:
    case 0: {                                    /* TEAHOUSE: the pot tipping, the cup, the steam */
        f32 tip = 0.03f + 0.05f * hit + 0.02f * sin_turns(t * 0.2f), c = cos_turns(tip), sn = sin_turns(tip), px = cx - 10.0f, py = cy + 2.0f;
        g_mode(G_PAINT); g_ellipse(px, py, 16.0f, 12.0f, 0.0f, 0.07f); g_mode(G_MAX);
        g_ellipse(px, py, 16.0f, 12.0f, 1.6f, 1.0f);
        g_line(px - 9.0f * c - 11.0f * sn * -1.0f * 0.0f, py - 11.5f, px + 9.0f, py - 11.5f, 1.4f, 1.0f); g_disc(px, py - 14.5f, 2.2f, 1.0f);
        g_arc(px - 17.0f, py - 1.0f, 8.0f, 0.2f, 0.8f, 1.6f, 1.0f);
        g_line(px + 14.0f, py + 2.0f, px + 25.0f + 3.0f * c, py - 8.0f + 20.0f * sn, 2.2f, 1.0f);
        g_line(px - 12.0f, py + 3.0f, px + 12.0f, py + 3.0f, 0.9f, 0.5f);
        for (i = 0; i < 5; i++) g_disc(px + 27.0f + 0.6f * (f32)i, py - 6.0f + 20.0f * sn + (f32)i * 3.6f, 1.0f, (0.3f + 0.7f * hit) * (0.5f + 0.5f * sin_turns(t * 2.0f - (f32)i * 0.2f)));
        g_arc(cx + 24.0f, cy + 14.0f, 8.0f, 0.0f, 0.5f, 1.6f, 1.0f); g_line(cx + 16.0f, cy + 14.0f, cx + 32.0f, cy + 14.0f, 1.4f, 1.0f); g_line(cx + 19.0f, cy + 23.0f, cx + 29.0f, cy + 23.0f, 1.4f, 0.9f);
        for (i = 0; i < 3; i++) { f32 u = fractf(t * 0.22f + (f32)i * 0.33f); g_arc(cx + 21.0f + (f32)i * 3.0f + 2.0f * sin_turns(u), cy + 9.0f - 16.0f * u, 3.0f, 0.2f + u, 0.7f + u, 1.0f, 0.6f * (1.0f - u)); }
        break;
    }
    case 1: {                                    /* RADIO: a valve set on the shelf, the dial lit, the needle hunting */
        f32 nx = cx + 8.0f + 16.0f * (0.5f + 0.5f * sin_turns(t * 0.05f)) + 3.0f * hit;
        g_line(cx - 30.0f, cy + 16.0f, cx - 30.0f, cy - 8.0f, 1.6f, 1.0f); g_arc(cx - 22.0f, cy - 8.0f, 8.0f, 0.5f, 0.75f, 1.6f, 1.0f); g_line(cx - 22.0f, cy - 16.0f, cx + 22.0f, cy - 16.0f, 1.6f, 1.0f); g_arc(cx + 22.0f, cy - 8.0f, 8.0f, 0.75f, 1.0f, 1.6f, 1.0f); g_line(cx + 30.0f, cy - 8.0f, cx + 30.0f, cy + 16.0f, 1.6f, 1.0f); g_line(cx - 30.0f, cy + 16.0f, cx + 30.0f, cy + 16.0f, 1.6f, 1.0f);
        g_ring(cx - 13.0f, cy, 10.0f, 1.3f, 1.0f);
        for (i = -3; i <= 3; i++) { f32 w = 10.0f * cos_turns((f32)i * 0.07f) - 1.0f; g_line(cx - 13.0f - w, cy + (f32)i * 2.8f, cx - 13.0f + w, cy + (f32)i * 2.8f, 0.9f, 0.4f + 0.6f * lev); }
        g_rect(cx + 4.0f, cy - 9.0f, 22.0f, 9.0f, 0.2f + 0.4f * hit); g_line(cx + 4.0f, cy - 9.0f, cx + 26.0f, cy - 9.0f, 1.0f, 0.9f); g_line(cx + 4.0f, cy, cx + 26.0f, cy, 1.0f, 0.9f);
        g_line(nx - 3.0f, cy - 9.0f, nx - 3.0f, cy, 1.4f, 1.0f);
        g_ring(cx + 9.0f, cy + 8.0f, 3.2f, 1.2f, 1.0f); g_ring(cx + 21.0f, cy + 8.0f, 3.2f, 1.2f, 1.0f); g_line(cx + 9.0f, cy + 8.0f, cx + 9.0f + 3.0f * cos_turns(t * 0.05f), cy + 8.0f + 3.0f * sin_turns(t * 0.05f), 1.0f, 1.0f);
        g_line(cx + 26.0f, cy - 16.0f, cx + 38.0f, cy - 28.0f, 1.0f, 0.9f);
        for (i = 0; i < 3; i++) g_arc(cx + 38.0f, cy - 28.0f, 5.0f + (f32)i * 5.0f + 5.0f * (1.0f - hit), 0.8f, 1.05f, 1.0f, (0.2f + 0.8f * hit) * (1.0f - 0.3f * (f32)i));
        break;
    }
    case 2: {                                    /* RAIN: an oil-paper umbrella going up the stair by itself, more or less */
        f32 ux = cx + 10.0f * sin_turns(t * 0.05f), uy = cy + 6.0f - 3.0f * hit;
        g_mode(G_PAINT); g_arc(ux, uy, 13.0f, 0.5f, 1.0f, 26.0f, 0.05f); g_mode(G_MAX);
        g_arc(ux, uy, 26.0f, 0.5f, 1.0f, 1.8f, 1.0f);
        for (i = 0; i <= 8; i++) { f32 an = 0.5f + (f32)i / 16.0f; g_line(ux, uy - 4.0f, ux + cos_turns(an) * 26.0f, uy + sin_turns(an) * 26.0f, 0.9f, 0.7f); }
        for (i = 0; i < 8; i++) g_arc(ux - 22.75f + (f32)i * 6.5f, uy, 3.25f, 0.0f, 0.5f, 1.0f, 0.9f);
        g_line(ux, uy - 26.0f, ux, uy - 30.0f, 1.4f, 1.0f); g_line(ux, uy, ux, uy + 16.0f, 1.4f, 1.0f); g_arc(ux + 3.0f, uy + 16.0f, 3.0f, 0.0f, 0.5f, 1.4f, 1.0f);
        for (i = 0; i < 10; i++) {
            f32 h = twh(4300U + (uint32_t)i), u = fractf(t * (1.0f + 0.6f * h) + h), an = 0.55f + 0.4f * h;
            g_line(ux + cos_turns(an) * 27.0f + 6.0f * u * (h - 0.5f), uy + sin_turns(an) * 27.0f - 12.0f * (1.0f - u), ux + cos_turns(an) * 27.0f + 6.0f * u * (h - 0.5f), uy + sin_turns(an) * 27.0f - 12.0f * (1.0f - u) - 5.0f, 1.0f, 0.7f * (1.0f - u));
            g_disc(ux + cos_turns(an) * (28.0f + 6.0f * u), uy + sin_turns(an) * 28.0f - 5.0f * 4.0f * u * (1.0f - u) * (0.4f + hit), 0.9f, 0.8f * (1.0f - u));
        }
        break;
    }
    case 3: {                                    /* GRAMO: the horn, the record going round, the tune coming out */
        f32 dx = cx - 14.0f, dy = cy + 12.0f;
        g_ellipse(dx, dy, 18.0f, 5.0f, 1.5f, 1.0f); g_ellipse(dx, dy, 6.0f, 1.7f, 1.0f, 0.8f); g_ellipse(dx, dy, 12.0f, 3.3f, 0.8f, 0.4f);
        g_disc(dx + cos_turns(t * 0.55f) * 15.0f, dy + sin_turns(t * 0.55f) * 4.2f, 1.1f, 1.0f);
        g_line(dx - 20.0f, dy + 5.0f, dx + 20.0f, dy + 5.0f, 1.4f, 1.0f); g_line(dx - 20.0f, dy + 5.0f, dx - 20.0f, dy + 11.0f, 1.4f, 1.0f); g_line(dx + 20.0f, dy + 5.0f, dx + 20.0f, dy + 11.0f, 1.4f, 1.0f); g_line(dx - 20.0f, dy + 11.0f, dx + 20.0f, dy + 11.0f, 1.4f, 1.0f);
        g_line(dx + 8.0f, dy - 1.0f, dx + 16.0f, dy - 12.0f, 1.6f, 1.0f); g_line(dx + 16.0f, dy - 12.0f, cx + 12.0f, cy - 14.0f, 1.8f, 1.0f);
        {
            f32 hx = cx + 30.0f, hy = cy - 16.0f, r = 14.0f + 2.0f * hit;
            g_line(cx + 12.0f, cy - 15.5f, hx - 3.0f, hy - r, 1.4f, 1.0f); g_line(cx + 12.0f, cy - 12.5f, hx + 3.0f, hy + r, 1.4f, 1.0f);
            g_ellipse(hx, hy, 5.0f, r, 1.8f, 1.0f);
            for (i = -2; i <= 2; i++) g_line(cx + 14.0f, cy - 14.0f, hx - 1.0f, hy + (f32)i * r * 0.42f, 0.8f, 0.5f);
            g_glow(hx + 3.0f, hy, 12.0f, 0.5f * hit);
        }
        for (i = 0; i < 3; i++) { f32 u = fractf(t * 0.18f + (f32)i * 0.33f); jf_note(cx + 40.0f + 26.0f * u, cy - 16.0f - 14.0f * u + 4.0f * sin_turns(u * 2.0f), (1.0f - u) * (0.5f + 0.5f * lev + 0.3f * hit)); }
        break;
    }
    case 4: {                                    /* LANTERN: one great one hung over the middle of the stair */
        f32 sw = 3.0f * sin_turns(t * 0.11f) + 5.0f * hit * sin_turns(t * 1.2f), lx = cx + sw, ly = cy + 4.0f;
        g_line(cx, 0.0f, lx, ly - 22.0f, 1.0f, 0.9f);
        g_glow(lx, ly, 48.0f, 0.2f + 0.3f * lev + 0.3f * hit);
        g_mode(G_PAINT); g_ellipse(lx, ly, 21.0f, 18.0f, 0.0f, 0.3f + 0.3f * hit); g_mode(G_MAX);
        g_ellipse(lx, ly, 21.0f, 18.0f, 1.8f, 1.0f);
        for (i = 1; i < 4; i++) g_ellipse(lx, ly, 21.0f * (f32)i / 4.0f, 18.0f, 0.9f, 0.6f);
        g_rect(lx - 8.0f, ly - 21.0f, 16.0f, 3.5f, 1.0f); g_rect(lx - 8.0f, ly + 17.5f, 16.0f, 3.5f, 1.0f);
        for (i = -2; i <= 2; i++) g_line(lx + (f32)i * 3.0f, ly + 21.0f, lx + (f32)i * 3.0f + sw * 0.5f, ly + 32.0f, 1.0f, 0.9f);
        break;
    }
    case 5:                                      /* FOG: the moon over Keelung mountain, and the fog coming up the stair across it */
        g_ring(cx + 6.0f, cy - 2.0f, 17.0f, 1.6f, 0.9f); g_arc(cx + 6.0f, cy - 2.0f, 11.0f, 0.1f, 0.4f, 1.0f, 0.4f); g_glow(cx + 6.0f, cy - 2.0f, 34.0f, 0.2f + 0.2f * lev);
        for (i = 0; i < 6; i++) {
            f32 h = twh(4400U + (uint32_t)i), x = fractf(t * (0.012f + 0.012f * h) + h) * 340.0f - 50.0f, y = 14.0f + (f32)i * 13.0f;
            g_line(x - 40.0f - 30.0f * h, y, x + 40.0f + 30.0f * h, y, 7.0f + 6.0f * h, 0.1f + 0.1f * hit);
            g_line(x - 26.0f, y + 4.0f, x + 50.0f, y + 4.0f, 4.0f, 0.08f);
        }
        break;
    case 6: {                                    /* MUSICBOX: the comb, the drum with its pins, the little crank going round */
        f32 bx = cx - 6.0f, by = cy + 6.0f, rot = t * 0.12f + 0.2f * lev;
        g_line(bx - 26.0f, by - 12.0f, bx + 26.0f, by - 12.0f, 1.4f, 1.0f); g_line(bx - 26.0f, by + 12.0f, bx + 26.0f, by + 12.0f, 1.4f, 1.0f); g_line(bx - 26.0f, by - 12.0f, bx - 26.0f, by + 12.0f, 1.4f, 1.0f); g_line(bx + 26.0f, by - 12.0f, bx + 26.0f, by + 12.0f, 1.4f, 1.0f);
        g_line(bx - 20.0f, by - 6.0f, bx + 14.0f, by - 6.0f, 1.2f, 1.0f); g_line(bx - 20.0f, by + 2.0f, bx + 14.0f, by + 2.0f, 1.2f, 1.0f); g_ellipse(bx - 20.0f, by - 2.0f, 2.0f, 4.0f, 1.2f, 1.0f); g_ellipse(bx + 14.0f, by - 2.0f, 2.0f, 4.0f, 1.2f, 1.0f);
        for (i = 0; i < 14; i++) { f32 h = twh(4500U + (uint32_t)i), ph = fractf(h + rot); if (ph < 0.5f) g_disc(bx - 17.0f + (f32)(i % 7) * 4.8f + 2.0f * h, by - 6.0f + 8.0f * sin_turns(ph * 0.5f) * 0.0f + 8.0f * ph * 2.0f * 0.5f + 0.0f, 0.9f, 1.0f); }
        for (i = 0; i < 9; i++) { f32 x = bx - 18.0f + (f32)i * 4.0f, pl = sat(1.0f - absf(jf_h.x * 9.0f - (f32)i - 0.5f)) * hit; g_line(x, by + 10.0f, x, by + 4.0f + (f32)i * 0.5f - 2.5f * pl, 1.4f, 0.8f + 0.2f * pl); }
        g_line(bx - 21.0f, by + 10.0f, bx + 17.0f, by + 10.0f, 2.0f, 1.0f);
        g_line(bx + 26.0f, by - 2.0f, bx + 32.0f, by - 2.0f, 1.4f, 1.0f); g_line(bx + 32.0f, by - 2.0f, bx + 32.0f + 6.0f * cos_turns(rot * 3.0f), by - 2.0f + 6.0f * sin_turns(rot * 3.0f), 1.4f, 1.0f); g_disc(bx + 32.0f + 6.0f * cos_turns(rot * 3.0f), by - 2.0f + 6.0f * sin_turns(rot * 3.0f), 1.8f, 1.0f);
        for (i = 0; i < 3; i++) { f32 u = fractf(t * 0.2f + (f32)i * 0.33f); jf_note(bx - 18.0f + (f32)i * 16.0f + 3.0f * sin_turns(u), by - 16.0f - 18.0f * u, (1.0f - u) * (0.5f + 0.5f * hit + 0.3f * lev)); }
        break;
    }
    case 7: {                                    /* OLDTOWN: the gold-mine cart on its rails, full, every note a glint */
        f32 x = cx + 12.0f * sin_turns(t * 0.06f), y = cy + 12.0f, wr = t * 0.2f * cos_turns(t * 0.06f);
        g_line(cx - 44.0f, y + 12.0f, cx + 44.0f, y + 12.0f, 1.6f, 0.9f);
        for (i = 0; i < 8; i++) g_line(cx - 40.0f + (f32)i * 11.5f, y + 12.0f, cx - 42.0f + (f32)i * 11.5f, y + 16.0f, 1.4f, 0.5f);
        g_line(x - 20.0f, y - 12.0f, x - 14.0f, y + 4.0f, 1.8f, 1.0f); g_line(x - 14.0f, y + 4.0f, x + 14.0f, y + 4.0f, 1.8f, 1.0f); g_line(x + 14.0f, y + 4.0f, x + 20.0f, y - 12.0f, 1.8f, 1.0f); g_line(x - 20.0f, y - 12.0f, x + 20.0f, y - 12.0f, 1.4f, 1.0f);
        g_line(x - 17.0f, y - 4.0f, x + 17.0f, y - 4.0f, 0.9f, 0.6f);
        for (i = -1; i <= 1; i += 2) { g_ring(x + (f32)i * 9.0f, y + 8.0f, 4.0f, 1.4f, 1.0f); g_line(x + (f32)i * 9.0f, y + 8.0f, x + (f32)i * 9.0f + 4.0f * cos_turns(wr), y + 8.0f + 4.0f * sin_turns(wr), 1.0f, 0.9f); g_line(x + (f32)i * 9.0f, y + 8.0f, x + (f32)i * 9.0f - 4.0f * sin_turns(wr), y + 8.0f + 4.0f * cos_turns(wr), 1.0f, 0.9f); }
        for (i = 0; i < 7; i++) {                /* the ore heaped in it */
            f32 h = twh(4600U + (uint32_t)i), ox = x - 15.0f + (f32)i * 5.0f, oy = y - 14.0f - 7.0f * sin_turns((f32)i / 12.0f) - 2.0f * h, gl = sat(sin_turns(t * (0.5f + h) + h * 5.0f) * 2.0f - 1.0f) + hit * h;
            g_mode(G_PAINT); g_disc(ox, oy, 3.6f, 0.1f); g_mode(G_MAX);
            g_ring(ox, oy, 3.6f, 1.2f, 1.0f);
            if (gl > 0.1f) { g_line(ox - 5.0f * gl, oy - 3.0f, ox + 5.0f * gl, oy - 3.0f, 1.0f, gl); g_line(ox, oy - 3.0f - 5.0f * gl, ox, oy - 3.0f + 5.0f * gl, 1.0f, gl); }
        }
        break;
    }
    }
    g_dim(1.0f);
}

/* JIUFEN's eight sounds re-make the same stair: the windows, the weather, how the lanterns hang and glow, the cat */
enum { JF_WIN, JF_FLICK, JF_RAIN, JF_FOG, JF_LSW, JF_LGLOW, JF_CHASE, JF_STARS, JF_CAT, JF_MTN, JF_NS };
static const f32 JFS[8][JF_NS] = {
    /*             win   flick rain  fog   lsw   lglow chase stars cat   mtn */
    /* TEAHOUSE */ {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f},
    /* RADIO    */ {1.3f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f},
    /* RAIN     */ {0.9f, 0.0f, 0.9f, 0.15f, 0.1f, 0.05f, 0.0f, 0.0f, 0.0f, 0.6f},
    /* GRAMO    */ {1.0f, 0.0f, 0.0f, 0.0f, 0.7f, 0.1f, 0.0f, 1.0f, 0.0f, 1.0f},
    /* LANTERN  */ {0.6f, 0.0f, 0.0f, 0.0f, 0.1f, 0.65f, 0.0f, 0.8f, 0.0f, 1.0f},
    /* FOG      */ {0.8f, 0.0f, 0.2f, 0.7f, 0.0f, 0.1f, 0.0f, 0.0f, 0.0f, 0.4f},
    /* MUSICBOX */ {0.7f, 0.0f, 0.0f, 0.0f, 0.15f, 0.0f, 1.0f, 1.6f, 0.0f, 1.0f},
    /* OLDTOWN  */ {0.35f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 2.2f, 1.0f, 1.8f},
};
static f32 jf_st[JF_NS];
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
    g_arc(150.0f, 96.0f, 70.0f, 0.56f, 0.94f, 1.2f, 0.3f * jf_st[JF_MTN]);
    /* the tea houses, storey on storey, either side */
    for (i = 0; i < 4; i++) {
        f32 fi = (f32)i, yt = 58.0f + fi * fi * 9.0f + fi * 18.0f, h = 30.0f + fi * 14.0f, side;
        for (side = -1.0f; side <= 1.0f; side += 2.0f) {
            f32 xe = JF_EX(yt + h, side) + side * 4.0f, xo = side < 0.0f ? -4.0f : 244.0f, fk = (0.7f + 0.3f * sin_turns(t * 0.23f + fi * 0.3f + side * 0.2f)) * jf_st[JF_WIN];
            f32 w = absf(xo - xe), x0 = minf(xo, xe);
            int k, nw = 2 + i / 2;
            g_mode(G_PAINT); g_rect(x0, yt, w, h + 200.0f, 0.022f); g_mode(G_MAX);
            g_line(xe - side * 2.0f, yt, xo, yt - 2.0f - fi, 1.8f, 0.75f);                     /* the eave, turned up at the stair end */
            g_line(xe - side * 2.0f, yt, xe - side * 9.0f, yt - 5.0f - fi, 1.4f, 0.75f);
            g_line(xe, yt + 2.0f, xe, yt + h, 1.0f, 0.35f);
            g_line(xe, yt + h * 0.62f, xo, yt + h * 0.62f - 1.0f, 1.0f, 0.4f);                 /* the balcony rail */
            for (k = 0; k < nw; k++) {
                f32 wx = xe + side * (10.0f + (f32)k * (w - 14.0f) / (f32)nw), ww = (w - 20.0f) / (f32)nw * 0.6f * side;
                g_mode(G_PAINT); g_rect(minf(wx, wx + ww), yt + h * 0.16f, absf(ww), h * 0.36f, minf(1.0f, (0.12f + 0.3f * lev) * fk * (1.0f + jf_st[JF_FLICK] * (1.6f * twh((uint32_t)(t * 9.0f) * 13U + (uint32_t)(k + i * 5) * 7U + (side > 0.0f ? 3U : 0U)) - 0.6f)))); g_mode(G_MAX);
                g_line(wx + ww * 0.5f, yt + h * 0.16f, wx + ww * 0.5f, yt + h * 0.52f, 0.8f, 0.3f);
            }
        }
    }
    /* the stair */
    g_mode(G_PAINT);
    { f32 q[8]; q[0] = JF_EX(62.0f, -1.0f); q[1] = 62.0f; q[2] = JF_EX(62.0f, 1.0f); q[3] = 62.0f; q[4] = JF_EX(240.0f, 1.0f); q[5] = 240.0f; q[6] = JF_EX(240.0f, -1.0f); q[7] = 240.0f; g_fill(q, 4, 0.012f); }
    g_mode(G_MAX);
    g_line(JF_EX(62.0f, -1.0f), 62.0f, JF_EX(240.0f, -1.0f), 240.0f, 1.2f, 0.5f);
    g_line(JF_EX(62.0f, 1.0f), 62.0f, JF_EX(240.0f, 1.0f), 240.0f, 1.2f, 0.5f);
    for (i = 0; i < 15; i++) {
        f32 u = (f32)i / 14.0f, y = 62.0f + 178.0f * u * (0.35f + 0.65f * u);
        g_line(JF_EX(y, -1.0f), y, JF_EX(y, 1.0f), y, 1.0f, 0.16f + 0.3f * u);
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
    /* the twelve lanterns: low notes at the bottom of the stair */
    for (i = 11; i >= 0; i--) {
        f32 side = (i & 1) ? 1.0f : -1.0f, u = 1.0f - (f32)(i / 2) / 5.0f, y = 72.0f + 118.0f * u * (0.35f + 0.65f * u), s = 0.5f + 0.75f * u;
        f32 dim = 1.0f - 0.8f * sat(jf_fog * 1.5f - u);
        spring_z(&jf_sw[i], &jf_swv[i], 0.0f, 5.0f + 2.0f * (1.0f - u), 0.12f, dt);
        jf_l[i] = maxf(0.0f, jf_l[i] - dt * 1.1f);
        jf_lantern(JF_EX(y + 14.0f * s, side) + side * 13.0f * s, y - 4.0f, s, jf_sw[i] * 0.4f + all + wow * 0.5f * sin_turns(t * (0.37f + 0.11f * (f32)i) + (f32)i * 0.41f), minf(1.0f, 0.16f + 0.84f * jf_l[i] + jf_st[JF_LGLOW] * (0.75f + 0.25f * sin_turns(t * 0.4f + (f32)i * 0.3f)) + jf_st[JF_CHASE] * 0.8f * sat(1.0f - absf(fractf(t * 0.25f) * 12.0f - (f32)(11 - i)) * 0.9f)) * dim);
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


/* (KEELUNG's eight harbour sounds: what is out in the rain tonight) */
static TwHit kl_h;
static SMALL void kl_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f);
    int i;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    default:
    case 0:                                      /* HARBOR: the lamps along the quay, each with its long reflection */
        for (i = 0; i < 7; i++) {
            f32 x = 124.0f + (f32)i * 18.0f, fk = 0.7f + 0.3f * sin_turns(t * 0.4f + (f32)i * 0.31f);
            g_line(x, 86.0f, x, 74.0f, 1.0f, 0.6f);
            g_disc(x, 73.0f, 1.8f, fk);
            g_glow(x, 73.0f, 7.0f, 0.3f * fk + 0.3f * hit);
            g_line(x + 1.0f * sin_turns(t * 0.3f + (f32)i), 96.0f, x - 1.0f * sin_turns(t * 0.3f + (f32)i), 96.0f + 16.0f + 10.0f * lev, 1.4f, 0.25f * fk);
        }
        break;
    case 1: {                                    /* FOGHORN: the white light at the harbour mouth, and the horn going out from it */
        f32 x = 214.0f, y = 96.0f;
        g_line(x - 6.0f, y, x - 4.0f, y - 38.0f, 1.6f, 0.95f); g_line(x + 6.0f, y, x + 4.0f, y - 38.0f, 1.6f, 0.95f);
        g_line(x - 7.0f, y - 38.0f, x + 7.0f, y - 38.0f, 1.6f, 0.95f);
        g_rect(x - 4.0f, y - 47.0f, 8.0f, 9.0f, 0.35f + 0.6f * hit);
        g_line(x - 5.0f, y - 47.0f, x, y - 53.0f, 1.4f, 0.9f); g_line(x + 5.0f, y - 47.0f, x, y - 53.0f, 1.4f, 0.9f);
        g_line(x - 5.0f, y - 14.0f, x + 5.0f, y - 14.0f, 1.0f, 0.5f); g_line(x - 4.6f, y - 26.0f, x + 4.6f, y - 26.0f, 1.0f, 0.5f);
        g_line(x - 16.0f, y, x + 14.0f, y, 2.0f, 0.7f);
        for (i = 0; i < 4; i++) {
            f32 u = fractf(t * 0.35f + (f32)i * 0.25f), r = 10.0f + 90.0f * u;
            g_arc(x, y - 42.0f, r, 0.38f, 0.62f, 1.4f, (0.15f + 0.7f * lev) * (1.0f - u));
        }
        g_glow(x, y - 42.0f, 20.0f, 0.3f + 0.5f * hit);
        break;
    }
    case 2:                                      /* KITE: the black kites that live over this harbour, turning on the wind */
        for (i = 0; i < 4; i++) {
            f32 h = twh(6100U + (uint32_t)i), an = t * (0.035f + 0.02f * h) + h, R = 26.0f + 22.0f * h;
            f32 x = 150.0f + (f32)(i - 1) * 24.0f + cos_turns(an) * R, y = 46.0f + sin_turns(an) * R * 0.32f - 5.0f * hit * h;
            tw_kite(x, y, 0.75f + 0.5f * h, 0.03f * sin_turns(an), 0.9f);
        }
        if (hit > 0.05f)                         /* the cry: a thin line falling away from the nearest one */
            for (i = 0; i < 3; i++) g_arc(190.0f, 40.0f, 8.0f + (f32)i * 7.0f + 10.0f * (1.0f - hit), 0.02f, 0.2f, 1.0f, hit * (1.0f - 0.3f * (f32)i));
        break;
    case 3:                                      /* RAIN: properly now, and every drop a ring on the harbour */
        for (i = 0; i < 46; i++) {
            f32 h = twh(6200U + (uint32_t)i), h2 = twh(6300U + (uint32_t)i), u = fractf(t * (1.1f + 0.7f * h) + h2);
            f32 x = h2 * 280.0f - 20.0f - u * 34.0f, y = u * 250.0f - 10.0f;
            g_line(x, y, x - 4.0f, y + 16.0f + 8.0f * lev, 1.3f, 0.45f + 0.4f * h);
        }
        for (i = 0; i < 9; i++) {
            f32 h = twh(6400U + (uint32_t)i), u = fractf(t * (0.5f + 0.4f * h) + h);
            g_ellipse(20.0f + 200.0f * twh(6500U + (uint32_t)i), 112.0f + 120.0f * h, 2.0f + 9.0f * u, 0.7f + 2.4f * u, 1.0f, 0.7f * (1.0f - u));
        }
        break;
    case 4: {                                    /* CHANT: the Zhupu altar on the hill, lit for the seventh month */
        f32 x = 198.0f, y = 96.0f;
        for (i = 0; i < 3; i++) {
            f32 w = 30.0f - (f32)i * 8.0f, yy = y - (f32)i * 19.0f;
            g_line(x - w, yy, x + w, yy, 1.4f, 0.9f);
            g_line(x - w, yy, x - w + 3.0f, yy - 13.0f, 1.2f, 0.8f); g_line(x + w, yy, x + w - 3.0f, yy - 13.0f, 1.2f, 0.8f);
            g_line(x - w - 6.0f, yy - 11.0f, x + w + 6.0f, yy - 11.0f, 1.6f, 0.95f);          /* each roof, turned up at the ends */
            g_line(x - w - 6.0f, yy - 11.0f, x - w - 10.0f, yy - 15.0f, 1.4f, 0.9f); g_line(x + w + 6.0f, yy - 11.0f, x + w + 10.0f, yy - 15.0f, 1.4f, 0.9f);
            {
                int k, nk = 7 - i * 2;
                for (k = 0; k < nk; k++) {       /* its bulbs, going round */
                    f32 xx = x - w + 4.0f + (f32)k * (2.0f * w - 8.0f) / (f32)(nk - 1);
                    g_disc(xx, yy - 5.0f, 1.5f, 0.3f + 0.7f * (((k + i + (int)(t * 3.0f)) % 3) == 0 ? 1.0f : 0.25f + 0.6f * hit));
                }
            }
        }
        g_line(x, y - 49.0f, x, y - 62.0f, 1.4f, 0.9f);
        g_disc(x, y - 63.0f, 2.2f, 0.7f + 0.3f * hit);
        g_glow(x, y - 30.0f, 44.0f, 0.12f + 0.25f * lev);
        break;
    }
    case 5: {                                    /* BUOY: out in the channel, rocking, its bell going when it likes */
        f32 x = 64.0f, y = 128.0f + 2.5f * sin_turns(t * 0.22f), tilt = 0.035f * sin_turns(t * 0.22f + 0.2f) + 0.05f * hit * sin_turns(t * 1.7f);
        f32 c = cos_turns(tilt - 0.25f), sn = sin_turns(tilt - 0.25f), tx = x + c * 34.0f, ty = y + sn * 34.0f;
        g_ellipse(x, y, 13.0f, 3.5f, 1.6f, 0.95f);
        g_line(x - 9.0f, y - 2.0f, x - 5.0f + c * 20.0f, y + sn * 20.0f, 1.4f, 0.9f);
        g_line(x + 9.0f, y - 2.0f, x + 5.0f + c * 20.0f, y + sn * 20.0f, 1.4f, 0.9f);
        g_line(x - 5.0f + c * 20.0f, y + sn * 20.0f, x + 5.0f + c * 20.0f, y + sn * 20.0f, 1.2f, 0.9f);
        g_line(x + c * 20.0f, y + sn * 20.0f, tx, ty, 1.4f, 0.9f);
        g_arc(x + c * 13.0f, y + sn * 13.0f, 4.0f, 0.5f, 1.0f, 1.2f, 0.9f);                     /* the bell in its cage */
        g_disc(tx, ty, 2.4f, ((int)(t * 1.2f) & 1) ? 1.0f : 0.25f);
        g_glow(tx, ty, 12.0f, ((int)(t * 1.2f) & 1) ? 0.5f : 0.0f);
        for (i = 0; i < 3; i++) g_ellipse(x, y + 3.0f, 16.0f + (f32)i * 9.0f + 10.0f * (1.0f - hit), 3.0f + (f32)i * 1.6f, 1.0f, 0.5f * (0.3f + hit) * (1.0f - 0.3f * (f32)i));
        break;
    }
    case 6: {                                    /* HULL: something very large coming in, its bow over everything */
        f32 x = 150.0f + 6.0f * sin_turns(t * 0.03f), y = 104.0f;
        static const f32 HU[] = {96, -78, 0, -78, 22, -30, 40, 0, 96, 0};
        f32 q[10];
        for (i = 0; i < 5; i++) { q[i * 2] = x + HU[i * 2]; q[i * 2 + 1] = y + HU[i * 2 + 1]; }
        g_mode(G_PAINT); g_fill(q, 5, 0.07f); g_mode(G_MAX);
        g_poly(q, 5, 0, 2.0f, 1.0f);
        g_line(x + 14.0f, y - 48.0f, x + 96.0f, y - 48.0f, 1.0f, 0.4f);
        g_line(x + 34.0f, y - 10.0f, x + 96.0f, y - 10.0f, 2.6f, 0.5f);                          /* her waterline */
        g_ring(x + 30.0f, y - 60.0f, 4.0f, 1.4f, 0.9f);                                          /* the hawse, and the chain down from it */
        for (i = 0; i < 9; i++) g_ring(x + 30.0f - (f32)i * 1.2f, y - 54.0f + (f32)i * 7.0f, 2.2f, 1.0f, 0.75f);
        for (i = 0; i < 5; i++) g_disc(x + 50.0f + (f32)i * 10.0f, y - 62.0f, 1.6f, 0.35f + 0.6f * hit);
        g_line(x + 40.0f, y + 4.0f, x - 20.0f, y + 12.0f + 4.0f * lev, 1.2f, 0.5f);              /* the wave she pushes */
        g_line(x + 40.0f, y + 9.0f, x - 40.0f, y + 22.0f + 6.0f * lev, 1.0f, 0.35f);
        break;
    }
    case 7:                                      /* TIDE: the moon low over the breakwater, and the water answering it */
        g_ring(186.0f, 50.0f, 20.0f + 2.0f * hit, 1.8f, 1.0f);
        g_arc(186.0f, 50.0f, 13.0f, 0.1f, 0.4f, 1.0f, 0.4f);
        g_glow(186.0f, 50.0f, 44.0f, 0.25f + 0.25f * lev);
        for (i = 0; i < 6; i++) {
            f32 u = fractf(t * 0.06f + (f32)i / 6.0f), y = 100.0f + u * u * 140.0f, w = 20.0f + 100.0f * u;
            g_line(186.0f - w, y, 186.0f + w * 0.4f, y, 1.0f + 2.0f * u, (0.25f + 0.4f * lev) * (1.0f - u));
        }
        break;
    }
    g_dim(1.0f);
}

/* KEELUNG's eight sounds re-make the same rainy port: rain, fog, the kite, the ferry, the tide, the cranes, the lanterns */
enum { KL_RAIN, KL_FOG, KL_KITE, KL_SHIP, KL_SSPD, KL_TIDE, KL_BOB, KL_RIP, KL_LSZ, KL_CRANE, KL_NS };
static const f32 KLS[8][KL_NS] = {
    /*            rain  fog   kite  ship  sspd  tide   bob   rip   lsz   crane */
    /* HARBOR  */ {1.0f, 0.0f, 0.0f, 0.0f, 1.0f,   0.0f, 0.0f, 1.0f, 1.0f, 0.0f},
    /* FOGHORN */ {0.5f, 0.6f, 0.0f, 1.0f, 0.6f,   0.0f, 0.0f, 0.7f, 1.0f, 0.0f},
    /* KITE    */ {0.3f, 0.0f, 1.0f, 0.0f, 1.0f,   0.0f, 0.0f, 1.0f, 1.0f, 0.0f},
    /* RAIN    */ {2.8f, 0.1f, 0.0f, 0.0f, 1.0f,   0.0f, 0.0f, 1.9f, 0.9f, 0.0f},
    /* CHANT   */ {0.4f, 0.0f, 0.0f, 0.0f, 1.0f,   4.0f, 0.0f, 0.8f, 1.45f, 0.0f},
    /* BUOY    */ {0.8f, 0.0f, 0.0f, 0.0f, 1.0f,   0.0f, 5.0f, 1.5f, 1.0f, 0.0f},
    /* HULL    */ {0.8f, 0.0f, 0.0f, 1.0f, 0.35f,-14.0f, 0.0f, 1.0f, 1.0f, 1.0f},
    /* TIDE    */ {0.7f, 0.15f, 0.0f, 0.0f, 1.0f, 16.0f, 2.0f, 1.2f, 0.85f, 0.0f},
};
static f32 kl_st[KL_NS];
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

    /* a black kite turning over the port */
    {
        f32 kk = kl_st[KL_KITE], a = t * (0.07f + 0.03f * kk), kx = 150.0f - 30.0f * kk + (44.0f + 34.0f * kk) * cos_turns(a), ky = 36.0f + 22.0f * kk + (12.0f + 26.0f * kk) * sin_turns(a), bank = sin_turns(a) * (3.0f + 4.0f * kk), dd = sin_turns(a) > 0.0f ? -1.0f : 1.0f, ks = 1.0f + 0.6f * kk;
        g_line(kx, ky, kx - 9.0f * ks, ky - 3.0f * ks + bank, 1.4f, 0.8f); g_line(kx - 9.0f * ks, ky - 3.0f * ks + bank, kx - 15.0f * ks, ky + bank * 1.5f, 1.2f, 0.8f);
        g_line(kx, ky, kx + 9.0f * ks, ky - 3.0f * ks - bank, 1.4f, 0.8f); g_line(kx + 9.0f * ks, ky - 3.0f * ks - bank, kx + 15.0f * ks, ky - bank * 1.5f, 1.2f, 0.8f);
        g_line(kx, ky, kx - dd * 1.0f * ks, ky + 4.0f * ks, 1.6f, 0.8f);
    }
    /* the hill with its sign, the cranes, the quay */
    tw_land(HILL, 8, 110.0f, 0.035f);
    g_poly(HILL, 8, 0, 1.2f, 0.5f);
    for (j = 0; j < 2; j++) {
        f32 x = 172.0f + (f32)j * 36.0f;
        g_line(x, 106.0f, x + 3.0f, 72.0f, 1.3f, 0.7f); g_line(x + 16.0f, 106.0f, x + 13.0f, 72.0f, 1.3f, 0.7f);
        g_line(x + 2.0f, 86.0f, x + 14.0f, 86.0f, 1.0f, 0.5f); g_line(x + 2.0f, 96.0f, x + 15.0f, 74.0f, 0.9f, 0.35f);
        g_line(x - 16.0f, 72.0f, x + 24.0f, 72.0f, 1.6f, 0.75f);
        g_line(x + 8.0f, 72.0f, x + 8.0f, 62.0f, 1.2f, 0.7f); g_line(x + 8.0f, 62.0f, x - 16.0f, 72.0f, 0.9f, 0.5f); g_line(x + 8.0f, 62.0f, x + 24.0f, 72.0f, 0.9f, 0.5f);
        { f32 hy = 82.0f + 3.0f * sin_turns(t * 0.05f + (f32)j * 0.4f) + kl_st[KL_CRANE] * (12.0f + 9.0f * sin_turns(t * 0.11f + (f32)j * 0.5f)); g_line(x - 10.0f, 72.0f, x - 10.0f, hy, 0.9f, 0.5f); if (kl_st[KL_CRANE] > 0.02f) { g_mode(G_PAINT); g_rect(x - 17.0f, hy, 14.0f, 7.0f, 0.2f * kl_st[KL_CRANE]); g_mode(G_MAX); g_line(x - 17.0f, hy, x - 3.0f, hy, 1.0f, 0.7f * kl_st[KL_CRANE]); g_line(x - 17.0f, hy + 7.0f, x - 3.0f, hy + 7.0f, 1.0f, 0.7f * kl_st[KL_CRANE]); g_line(x - 17.0f, hy, x - 17.0f, hy + 7.0f, 1.0f, 0.7f * kl_st[KL_CRANE]); g_line(x - 3.0f, hy, x - 3.0f, hy + 7.0f, 1.0f, 0.7f * kl_st[KL_CRANE]); } }
        g_disc(x + 8.0f, 61.0f, 1.2f, 0.5f + 0.5f * sin_turns(t * 0.5f + (f32)j * 0.5f));
    }
    for (j = 0; j < 5; j++) { g_mode(G_PAINT); g_rect(118.0f + (f32)j * 10.0f, 98.0f - (f32)((j * 7) % 3) * 4.0f, 9.0f, 8.0f + (f32)((j * 7) % 3) * 4.0f, 0.12f); g_mode(G_MAX); }
    g_line(0.0f, 106.0f, 240.0f, 106.0f, 1.2f, 0.5f);
    /* the black water, as high as DEPTH puts it */
    g_mode(G_PAINT); g_rect(0.0f, wl, 240.0f, 240.0f - wl, 0.0f); g_mode(G_MAX);
    g_line(0.0f, wl, 240.0f, wl, 1.0f, 0.55f);
    for (i = 0; i < 26; i++) {
        f32 h = twh(8000U + (uint32_t)i), y = wl + 4.0f + (236.0f - wl) * h * h, w = 3.0f + 12.0f * h, x = fractf(twh(8100U + (uint32_t)i) + t * 0.004f * (1.0f + h)) * 260.0f - 10.0f;
        g_line(x - w, y, x + w, y, 1.0f, minf(0.6f, 0.22f * kl_st[KL_RIP] * (0.4f + 0.6f * sin_turns(t * (0.2f + 0.3f * h) + h * 9.0f))));
    }
    if (kl_ship >= 0.0f) {                      /* the ferry */
        f32 x = -50.0f + 340.0f * kl_ship, y = wl + 9.0f, p[10];
        kl_ship += dt * 0.045f * kl_st[KL_SSPD];
        if (kl_ship > 1.0f) kl_ship = -1.0f;
        p[0] = x - 22.0f; p[1] = y - 5.0f; p[2] = x + 24.0f; p[3] = y - 5.0f; p[4] = x + 18.0f; p[5] = y + 1.0f; p[6] = x - 19.0f; p[7] = y + 1.0f;
        g_mode(G_PAINT); g_fill(p, 4, 0.3f); g_rect(x - 12.0f, y - 11.0f, 24.0f, 6.0f, 0.2f); g_mode(G_MAX);
        g_poly(p, 4, 1, 1.0f, 0.8f); g_line(x - 12.0f, y - 11.0f, x + 12.0f, y - 11.0f, 1.0f, 0.8f);
        g_line(x - 2.0f, y - 11.0f, x - 2.0f, y - 16.0f, 2.4f, 0.8f);
        for (j = 0; j < 4; j++) g_disc(x - 8.0f + (f32)j * 5.5f, y - 8.0f, 1.0f, 0.95f);
        for (j = 0; j < 3; j++) { f32 u = fractf(t * 0.5f + (f32)j / 3.0f); g_ring(x - 2.0f - u * 10.0f, y - 18.0f - u * 9.0f, 1.5f + u * 3.0f, 0.9f, 0.5f * (1.0f - u)); }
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
    g_text(17.0f, 70.0f, "KEELUNG", 8.0f, 1.3f, 0.6f + 0.4f * kl_sign + 0.1f * sin_turns(t * 0.21f), 0);
    g_line(22.0f, 80.0f, 22.0f, 84.0f, 1.0f, 0.5f); g_line(70.0f, 80.0f, 70.0f, 84.0f, 1.0f, 0.5f);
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


/* (TAICHUNG's eight sounds: what the coast is busy with this evening) */
static TwHit tc_h;
static SMALL void tc_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f);
    int i, j;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    default:
    case 0: {                                    /* TETRAPOD: the harbour crane setting one more down, and it swings when you play */
        f32 sw = 0.03f * sin_turns(t * 0.16f) + 0.07f * hit * sin_turns(t * 1.3f), hx = 58.0f + sin_turns(sw) * 46.0f, hy = 22.0f + cos_turns(sw) * 46.0f;
        g_line(8.0f, 118.0f, 20.0f, 30.0f, 1.8f, 0.9f); g_line(30.0f, 118.0f, 20.0f, 30.0f, 1.8f, 0.9f);
        for (i = 0; i < 4; i++) g_line(10.0f + (f32)i * 2.6f, 104.0f - (f32)i * 20.0f, 28.0f - (f32)i * 2.2f, 94.0f - (f32)i * 20.0f, 0.9f, 0.5f);
        g_line(20.0f, 30.0f, 58.0f, 22.0f, 2.0f, 0.95f); g_line(20.0f, 30.0f, 4.0f, 38.0f, 1.6f, 0.8f);
        g_line(20.0f, 30.0f, 22.0f, 16.0f, 1.2f, 0.8f); g_line(22.0f, 16.0f, 58.0f, 22.0f, 0.9f, 0.6f); g_line(22.0f, 16.0f, 4.0f, 38.0f, 0.9f, 0.6f);
        g_line(58.0f, 22.0f, hx, hy, 1.0f, 0.85f);
        g_arc(hx, hy + 3.0f, 3.0f, 0.0f, 0.6f, 1.2f, 0.9f);
        tc_tetrapod(hx, hy + 20.0f, 1.25f, 0.02f + sw * 0.6f, 1.0f);
        break;
    }
    case 1:                                      /* CRAB: Gaomei's fiddler crabs out on the flat, each waving the one big claw */
        for (i = 0; i < 6; i++) {
            f32 h = twh(9400U + (uint32_t)i), x = 18.0f + (f32)i * 40.0f + 9.0f * sin_turns(t * (0.05f + 0.04f * h) + h), y = 142.0f + 34.0f * twh(9450U + (uint32_t)i);
            f32 sc = 1.0f + 0.8f * (y - 142.0f) / 34.0f, wv = sat(sin_turns(t * (0.5f + 0.3f * h) + h) * 1.5f) * (0.5f + 0.5f * hit) + hit * 0.5f, st = sin_turns(t * 2.0f + h);
            g_mode(G_PAINT); g_ellipse(x, y, 5.5f * sc, 3.4f * sc, 0.0f, 0.95f); g_mode(G_MAX);
            g_ellipse(x, y, 5.5f * sc, 3.4f * sc, 1.2f, 0.95f);
            for (j = -1; j <= 1; j += 2) {
                g_line(x + (f32)j * 4.0f * sc, y + 1.0f, x + (f32)j * 9.0f * sc, y + (4.0f + st * (f32)j) * sc, 1.0f, 0.9f);
                g_line(x + (f32)j * 3.0f * sc, y + 2.0f * sc, x + (f32)j * 7.0f * sc, y + (6.0f - st * (f32)j) * sc, 1.0f, 0.9f);
                g_line(x + (f32)j * 2.0f * sc, y - 3.0f * sc, x + (f32)j * 2.0f * sc, y - 6.5f * sc, 0.9f, 0.9f);
                g_disc(x + (f32)j * 2.0f * sc, y - 7.0f * sc, 0.9f, 1.0f);
            }
            g_line(x - 5.0f * sc, y - 1.0f, x - 9.0f * sc, y - (5.0f + 9.0f * wv) * sc, 1.8f, 1.0f);
            g_ellipse(x - 9.5f * sc, y - (7.0f + 9.0f * wv) * sc, 2.6f * sc, 3.6f * sc, 1.4f, 1.0f);
        }
        break;
    case 2: {                                    /* TURBINE: stood right under one of them */
        f32 x = 52.0f, hy = 48.0f, bl = 46.0f, an0 = t * (0.06f + 0.35f * vis->k[1] + 0.2f * lev);
        g_line(x - 4.0f, 118.0f, x - 1.5f, hy, 1.6f, 1.0f); g_line(x + 4.0f, 118.0f, x + 1.5f, hy, 1.6f, 1.0f);
        g_line(x - 3.0f, 96.0f, x + 3.0f, 96.0f, 0.9f, 0.5f); g_line(x - 2.4f, 74.0f, x + 2.4f, 74.0f, 0.9f, 0.5f);
        for (j = 0; j < 3; j++) {
            f32 an = an0 + (f32)j / 3.0f, c = cos_turns(an), sn = sin_turns(an), q[8];
            q[0] = x; q[1] = hy;
            q[2] = x + c * bl * 0.3f - sn * 4.5f; q[3] = hy + sn * bl * 0.3f + c * 4.5f;
            q[4] = x + c * bl; q[5] = hy + sn * bl;
            q[6] = x + c * bl * 0.3f + sn * 1.5f; q[7] = hy + sn * bl * 0.3f - c * 1.5f;
            g_poly(q, 4, 1, 1.5f, 1.0f);
            g_arc(x, hy, bl + 4.0f, an - 0.07f - 0.05f * hit, an - 0.01f, 1.0f, 0.3f + 0.5f * hit);   /* the air it has just cut */
        }
        g_mode(G_PAINT); g_disc(x, hy, 4.0f, 0.9f); g_mode(G_MAX);
        g_ring(x, hy, 4.0f, 1.4f, 1.0f);
        g_ellipse(x + 9.0f, hy, 7.0f, 3.0f, 1.2f, 0.8f);
        break;
    }
    case 3:                                      /* SEAWIND: you can see it tonight, and the reeds going over under it */
        for (i = 0; i < 9; i++) {
            f32 h = twh(9500U + (uint32_t)i), u = fractf(t * (0.12f + 0.12f * h + 0.2f * lev) + h), x = -60.0f + 340.0f * u, y = 16.0f + (f32)i * 11.0f, q[14];
            for (j = 0; j < 7; j++) { q[j * 2] = x + (f32)j * 9.0f; q[j * 2 + 1] = y + (2.5f + 3.0f * hit) * sin_turns((f32)j * 0.13f + t * 0.4f + h); }
            g_poly(q, 7, 0, 1.2f, (0.3f + 0.5f * h) * sin_turns(u * 0.5f));
            if (i % 3 == 0) g_arc(x + 58.0f, y - 3.5f, 3.5f, 0.25f, 0.95f, 1.1f, 0.6f * sin_turns(u * 0.5f));
        }
        for (i = 0; i < 14; i++) {
            f32 h = twh(9600U + (uint32_t)i), x = 6.0f + (f32)i * 17.0f, bend = 9.0f + 7.0f * sin_turns(t * 0.3f + h) + 10.0f * hit, hh = 16.0f + 12.0f * h;
            g_line(x, 132.0f + 10.0f * h, x + bend * 0.4f, 132.0f + 10.0f * h - hh * 0.6f, 1.1f, 0.7f);
            g_line(x + bend * 0.4f, 132.0f + 10.0f * h - hh * 0.6f, x + bend, 132.0f + 10.0f * h - hh, 1.1f, 0.7f);
            g_ellipse(x + bend + 1.0f, 131.0f + 10.0f * h - hh, 2.6f, 1.1f, 1.0f, 0.8f);
        }
        break;
    case 4:                                      /* SUNSET: the boardwalk at Gaomei, everyone out to watch it go */
        g_line(0.0f, 126.0f, 240.0f, 121.0f, 1.8f, 0.95f);
        for (i = 0; i < 13; i++) g_line((f32)i * 20.0f + 4.0f, 126.0f - (f32)i * 0.42f, (f32)i * 20.0f + 4.0f, 134.0f, 1.2f, 0.7f);
        g_line(0.0f, 121.0f, 240.0f, 116.0f, 0.9f, 0.6f);
        for (i = 0; i < 7; i++) {
            f32 h = twh(9700U + (uint32_t)i), x = fractf(h + t * (0.004f + 0.006f * twh(9750U + (uint32_t)i)) * (i & 1 ? 1.0f : -1.0f)) * 250.0f - 5.0f, by = 126.0f - x * 0.021f, hh = 12.0f + 5.0f * h, st = sin_turns(t * 0.9f + h) * 2.0f;
            g_line(x, by - hh * 0.45f, x - st, by, 1.4f, 1.0f); g_line(x, by - hh * 0.45f, x + st, by, 1.4f, 1.0f);
            g_line(x, by - hh * 0.45f, x, by - hh, 1.8f, 1.0f);
            g_disc(x, by - hh - 2.5f, 2.3f, 1.0f);
            if (i % 3 == 0) { g_line(x, by - hh + 2.0f, x + 5.0f, by - hh - 3.0f - 3.0f * hit, 1.2f, 1.0f); g_rect(x + 4.0f, by - hh - 6.0f - 3.0f * hit, 3.0f, 2.2f, 1.0f); }   /* a phone held up to it */
            else if (i % 3 == 1) { g_line(x, by - hh + 2.0f, x - 5.0f, by - hh + 7.0f, 1.2f, 1.0f); g_line(x - 5.0f, by - hh + 7.0f, x - 8.0f, by - hh * 0.4f, 1.0f, 0.9f); g_disc(x - 8.0f, by - hh * 0.4f - 1.5f, 1.7f, 1.0f); g_line(x - 8.0f, by - hh * 0.4f, x - 8.0f, by, 1.2f, 1.0f); }   /* and a small one by the hand */
        }
        for (i = 0; i < 9; i++) {
            f32 an = 0.5f + (f32)i / 16.0f, r0 = 34.0f, r1 = 44.0f + 12.0f * hit + 5.0f * sin_turns(t * 0.2f + (f32)i * 0.3f);
            g_line(150.0f + cos_turns(an) * r0, 104.0f + sin_turns(an) * r0, 150.0f + cos_turns(an) * r1, 104.0f + sin_turns(an) * r1, 1.2f, 0.7f);
        }
        break;
    case 5:                                      /* MUD: mudskippers, up on their fins, and off when a note lands near */
        for (i = 0; i < 5; i++) {
            f32 h = twh(9800U + (uint32_t)i), ph = fractf(t * (0.22f + 0.1f * h) + h), hop = ph < 0.3f ? sin_turns(ph / 0.6f) : 0.0f;
            f32 x = 26.0f + (f32)i * 46.0f + (ph < 0.3f ? ph * 20.0f : 6.0f) - 3.0f, y = 148.0f + 30.0f * twh(9850U + (uint32_t)i) - hop * (9.0f + 12.0f * hit), sc = 1.1f + 0.5f * h;
            g_ellipse(26.0f + (f32)i * 46.0f, 151.0f + 30.0f * twh(9850U + (uint32_t)i), 13.0f * sc, 2.6f, 1.0f, 0.4f);                 /* its puddle */
            g_line(x - 9.0f * sc, y + 1.0f, x + 3.0f * sc, y - 1.0f, 3.4f * sc, 0.95f);
            g_disc(x + 4.5f * sc, y - 1.5f, 2.6f * sc, 0.95f);
            g_disc(x + 4.5f * sc, y - 4.4f * sc, 1.3f * sc, 1.0f); g_disc(x + 6.6f * sc, y - 3.8f * sc, 1.1f * sc, 1.0f);              /* the eyes on top */
            g_line(x - 3.0f * sc, y - 1.0f, x - 5.0f * sc, y - (5.0f + 3.0f * hop) * sc, 1.2f, 0.9f); g_line(x - 5.0f * sc, y - (5.0f + 3.0f * hop) * sc, x - 0.5f * sc, y - 2.0f, 1.0f, 0.8f);
            g_line(x - 9.0f * sc, y + 1.0f, x - 13.0f * sc, y - 2.0f, 1.2f, 0.9f); g_line(x - 9.0f * sc, y + 1.0f, x - 13.0f * sc, y + 3.0f, 1.2f, 0.9f);
            g_line(x + 1.0f * sc, y + 1.5f, x + 4.0f * sc, y + 4.5f, 1.1f, 0.85f);
        }
        break;
    case 6:                                      /* GRAVEL: the shingle the backwash drags, every stone of it knocking */
        for (i = 0; i < 30; i++) {
            f32 h = twh(9900U + (uint32_t)i), h2 = twh(9950U + (uint32_t)i), u = fractf(t * (0.18f + 0.2f * h) + h2), drag = sin_turns(t * 0.11f) * 12.0f;
            f32 x = h2 * 250.0f - 5.0f + drag * (0.4f + h), y = 186.0f - 44.0f * h + 0.0f * u - (6.0f + 9.0f * hit) * h2 * sat(sin_turns(u) * 2.0f - 1.0f);
            f32 r = 1.6f + 3.2f * h * h2 + 1.0f * (1.0f - h);
            g_mode(G_PAINT); g_ellipse(x, y, r * 1.3f, r, 0.0f, 0.9f); g_mode(G_MAX);
            g_ellipse(x, y, r * 1.3f, r, 1.0f, 0.55f + 0.4f * (1.0f - h));
        }
        for (i = 0; i < 3; i++) { f32 y = 140.0f + (f32)i * 18.0f, d = sin_turns(t * 0.11f + 0.1f * (f32)i) * 14.0f; g_line(20.0f + d, y, 90.0f + d, y + 2.0f, 1.0f, 0.35f); g_line(130.0f + d, y + 4.0f, 222.0f + d, y + 1.0f, 1.0f, 0.35f); }
        break;
    case 7: {                                    /* WAVE: the one the tetrapods are there for, standing up before it comes down */
        f32 u = fractf(t * 0.07f), x0 = 300.0f - u * 420.0f, hgt = 44.0f * sin_turns(u * 0.5f) * (0.7f + 0.3f * lev) + 8.0f * hit, q[36];
        for (i = 0; i < 18; i++) {
            f32 f = (f32)i / 17.0f, x = x0 - 70.0f + f * 150.0f, bell = sin_turns(f * 0.5f);
            q[i * 2] = x + (f > 0.45f ? 0.0f : -18.0f * (0.45f - f) * bell);
            q[i * 2 + 1] = 150.0f - hgt * bell * bell;
        }
        g_poly(q, 18, 0, 2.2f, 1.0f);
        g_arc(x0 - 22.0f, 150.0f - hgt * 0.75f, hgt * 0.3f + 2.0f, 0.42f, 0.98f, 1.8f, 0.95f);       /* the lip curling over */
        for (i = 0; i < 6; i++) g_line(x0 - 6.0f + (f32)i * 13.0f, 148.0f, x0 + 2.0f + (f32)i * 10.0f, 152.0f - hgt * (0.8f - 0.12f * (f32)i), 0.9f, 0.4f);
        for (i = 0; i < 12; i++) {
            f32 h = twh(9980U + (uint32_t)i), v = fractf(t * 0.8f + h);
            g_disc(x0 - 30.0f - 26.0f * h * v, 150.0f - hgt * (0.9f + 0.5f * h * 4.0f * v * (1.0f - v)), 1.0f + 1.2f * h, (1.0f - v) * sin_turns(u * 0.5f));
        }
        break;
    }
    }
    g_dim(1.0f);
}

/* TAICHUNG's eight sounds re-make the same shore: the sun, the turbines, the wind, the swell, the crab, the tetrapods */
enum { TC_SUNY, TC_SUNR, TC_BLADE, TC_WIND, TC_SWELL, TC_SUB, TC_LINE, TC_CRAB, TC_HOP, TC_RATTLE, TC_NS };
static const f32 TCS[8][TC_NS] = {
    /*             suny   sunr  blade wind  swell sub   line  crab  hop   rattle */
    /* TETRAPOD */ { 0.0f, 1.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 1.6f, 0.0f},
    /* CRAB     */ { 0.0f, 1.0f, 0.8f, 0.0f, 0.7f, 0.0f, 0.9f, 1.4f, 1.0f, 0.0f},
    /* TURBINE  */ {-6.0f, 0.9f, 3.2f, 0.4f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f},
    /* SEAWIND  */ { 0.0f, 1.0f, 1.8f, 1.3f, 1.5f, 0.0f, 1.1f, 0.0f, 1.0f, 0.0f},
    /* SUNSET   */ {18.0f, 1.45f, 0.6f, 0.0f, 0.6f, 0.0f, 0.8f, 0.0f, 0.9f, 0.0f},
    /* MUD      */ { 4.0f, 1.0f, 0.5f, 0.0f, 0.25f, 0.0f, 0.45f, 0.8f, 0.8f, 0.0f},
    /* GRAVEL   */ { 0.0f, 1.0f, 1.0f, 0.2f, 0.8f, 0.0f, 1.0f, 0.0f, 0.7f, 1.0f},
    /* WAVE     */ { 0.0f, 1.0f, 1.2f, 0.3f, 1.7f, 0.4f, 1.15f, 0.0f, 1.0f, 0.0f},
};
static f32 tc_st[TC_NS];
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
    tw_style(tc_st, TCS[vis->algo & 7], TC_NS, vis);
    wind = (lean - 0.3f) * 1.4f + tc_st[TC_WIND];
    heat = sat(heat * tc_st[TC_SWELL]) + 0.5f * maxf(0.0f, tc_st[TC_SWELL] - 1.0f);
    sub = sat(sub + tc_st[TC_SUB]);
    suny = 104.0f + tc_st[TC_SUNY]; sunr = 30.0f * tc_st[TC_SUNR];
    if (tc_st[TC_CRAB] > 0.4f && tc_crab < 0.0f) tc_crab = 0.0f;   /* CRAB, MUD: somebody is always crossing */
    tc_idle -= dt;
    if (tc_idle <= 0.0f) { tc_idle = 4.0f + 4.0f * rng_f(vis->rng); if (tc_crab < 0.0f) tc_crab = 0.0f; else tc_v[(int)(rng_f(vis->rng) * 8.99f)] -= 60.0f; }
    tc_blade += dt * (0.08f + 0.9f * vis->k[1] + 0.3f * lev) * tc_st[TC_BLADE];
    tc_swell += dt * 0.05f;
    sw = sub * 20.0f * (0.5f + 0.5f * sin_turns(tc_swell));

    /* the sun going down over the strait */
    g_glow(sunx, suny + 4.0f, 80.0f * tc_st[TC_SUNR], 0.22f + 0.25f * lev);
    g_mode(G_PAINT); g_disc(sunx, suny, sunr, 0.5f + 0.2f * lev); g_mode(G_MAX);
    g_ring(sunx, suny, sunr, 1.2f, 0.9f);
    g_mode(G_PAINT); g_rect(0.0f, 118.0f, 240.0f, 122.0f, 0.0f); g_mode(G_MAX);
    g_line(0.0f, 118.0f, 240.0f, 118.0f, 1.0f, 0.5f);
    /* the turbines of the coast, out along the shore */
    for (i = 0; i < 5; i++) {
        f32 fi = (f32)i, x = 22.0f + fi * 22.0f + fi * fi * 6.0f, h = 30.0f + fi * 9.0f, hy = 118.0f - h, bl = 11.0f + fi * 3.4f;
        if (i == 4) x = 214.0f;
        g_line(x, 118.0f, x + wind * 1.5f, hy, 1.4f + 0.2f * fi, 0.75f);
        for (j = 0; j < 3; j++) {
            f32 an = tc_blade * (1.0f + 0.07f * fi) + (f32)j / 3.0f + fi * 0.13f;
            g_line(x + wind * 1.5f, hy, x + wind * 1.5f + cos_turns(an) * bl, hy + sin_turns(an) * bl, 1.3f, 0.85f);
        }
        g_disc(x + wind * 1.5f, hy, 1.6f, 0.95f);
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
    for (i = 0; i < 8; i++) tc_tetrapod(16.0f + (f32)i * 30.0f, 204.0f - sw * 0.25f + 3.0f * twh(9200U + (uint32_t)i), 0.78f, twh(9300U + (uint32_t)i), 0.45f);
    for (i = 0; i < TCN; i++) {
        f32 x = 14.0f + (f32)i * 26.5f, by = 224.0f - sw * 0.35f, hover = (heldm >> i) & 1U ? (-34.0f - 5.0f * sin_turns(t * 0.6f + (f32)i * 0.2f)) * tc_st[TC_HOP] : 0.0f;
        f32 was = tc_y[i];
        spring_z(&tc_y[i], &tc_v[i], hover, 9.0f, hover < 0.0f ? 0.45f : 0.3f, dt);
        if (tc_y[i] > 0.0f) { tc_y[i] = 0.0f; if (tc_v[i] > 30.0f && was < -4.0f) tc_spl[i] = 0.0f; tc_v[i] = -tc_v[i] * 0.35f; }
        tc_rot[i] += dt * (tc_v[i] * 0.004f + ((heldm >> i) & 1U ? 0.12f : 0.0f) + tc_st[TC_RATTLE] * 0.5f * sin_turns(t * 1.7f + (f32)i * 0.37f));
        if (tc_spl[i] < 1.0f) {
            f32 q = tc_spl[i];
            for (j = -2; j <= 2; j++) g_line(x + (f32)j * 5.0f, by + 8.0f, x + (f32)j * (9.0f + 14.0f * q) + wind * 10.0f * q, by + 8.0f - (22.0f - absf((f32)j) * 5.0f) * sin_turns(q * 0.5f), 1.2f, 0.8f * (1.0f - q));
            tc_spl[i] += dt * 1.8f;
        }
        tc_tetrapod(x, by + tc_y[i] - tc_st[TC_RATTLE] * 1.6f * absf(sin_turns(t * 2.3f + (f32)i * 0.61f)), 1.0f, tc_rot[i], 0.6f + 0.4f * sat(-tc_y[i] * 0.1f));
    }
    if (tc_crab >= 0.0f) {                      /* a fiddler crab has business on the other side */
        f32 x = 250.0f - 270.0f * tc_crab, y = 196.0f - sw * 0.25f, st = sin_turns(t * 2.5f);
        tc_crab += dt * 0.07f * maxf(1.0f, tc_st[TC_CRAB]);
        if (tc_crab > 1.0f) tc_crab = -1.0f;
        g_mode(G_PAINT); g_ellipse(x, y, 5.0f, 3.2f, 0.0f, 0.9f); g_mode(G_MAX);
        for (j = -1; j <= 1; j += 2) { g_line(x + (f32)j * 4.0f, y + 1.0f, x + (f32)j * 8.0f, y + 4.0f + st * (f32)j, 1.0f, 0.9f); g_line(x + (f32)j * 3.0f, y + 2.0f, x + (f32)j * 6.0f, y + 6.0f - st * (f32)j, 1.0f, 0.9f); }
        g_line(x - 2.0f, y - 3.0f, x - 2.0f, y - 6.0f, 0.9f, 0.9f); g_line(x + 2.0f, y - 3.0f, x + 2.0f, y - 6.0f, 0.9f, 0.9f);
        g_line(x - 5.0f, y - 1.0f, x - 9.0f, y - 7.0f - st, 1.6f, 0.95f); g_disc(x - 9.5f, y - 8.5f - st, 2.2f, 0.95f);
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

SMALL void tw_hengchun_draw(const Vis *vis)
{
    f32 dt = vis->dt, t = vis->t, damp = vis->k[0], pick = vis->k[1], tone = vis->k[2], buzz = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), mx = 100.0f, my = 108.0f, R = 60.0f, ux = 0.776f, uy = -0.631f, nx = 0.631f, ny = 0.776f;
    f32 bx = mx - ux * 34.0f, by = my - uy * 34.0f, ex = 216.0f, ey = 14.0f, L, gust = sin_turns(t * 0.07f) * 0.6f + sin_turns(t * 0.19f) * 0.4f + buzz * 0.8f;
    int i, j;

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

    tw_stars(22, 9501U, 150.0f, t, 0.45f);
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
    g_glow(mx, my, R * 1.7f, 0.16f + 0.25f * lev);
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
    {
        f32 gx = 150.0f, gy = 196.0f;
        g_mode(G_PAINT); g_rect(gx, gy, 78.0f, 26.0f, 0.06f); g_rect(gx + 12.0f, gy - 20.0f, 54.0f, 14.0f, 0.04f); g_mode(G_MAX);
        g_line(gx, gy, gx, 222.0f, 1.2f, 0.8f); g_line(gx + 78.0f, gy, gx + 78.0f, 222.0f, 1.2f, 0.8f);
        for (i = 0; i < 8; i++) { f32 x = gx + (f32)i * 10.0f; g_line(x, gy, x + 6.0f, gy, 1.2f, 0.85f); g_line(x, gy, x, gy - 4.0f, 1.0f, 0.85f); g_line(x + 6.0f, gy, x + 6.0f, gy - 4.0f, 1.0f, 0.85f); g_line(x, gy - 4.0f, x + 6.0f, gy - 4.0f, 1.0f, 0.85f); }
        g_arc(gx + 39.0f, 222.0f, 11.0f, 0.5f, 1.0f, 1.3f, 0.9f);
        g_mode(G_PAINT); g_rect(gx + 29.0f, 213.0f, 20.0f, 9.0f, 0.0f); g_disc(gx + 39.0f, 213.0f, 10.0f, 0.0f); g_mode(G_MAX);
        g_arc(gx + 39.0f, 213.0f, 10.0f, 0.5f, 1.0f, 1.3f, 0.9f); g_line(gx + 29.0f, 213.0f, gx + 29.0f, 222.0f, 1.2f, 0.9f); g_line(gx + 49.0f, 213.0f, gx + 49.0f, 222.0f, 1.2f, 0.9f);
        for (i = 0; i < 4; i++) g_line(gx + 6.0f, gy + 7.0f + (f32)i * 5.0f, gx + 72.0f, gy + 7.0f + (f32)i * 5.0f, 0.8f, 0.14f);
        g_line(gx + 16.0f, gy - 5.0f, gx + 16.0f, gy - 18.0f, 1.0f, 0.7f); g_line(gx + 62.0f, gy - 5.0f, gx + 62.0f, gy - 18.0f, 1.0f, 0.7f);
        g_line(gx + 6.0f, gy - 17.0f, gx + 72.0f, gy - 17.0f, 1.6f, 0.9f); g_line(gx + 6.0f, gy - 17.0f, gx - 1.0f, gy - 21.0f, 1.3f, 0.9f); g_line(gx + 72.0f, gy - 17.0f, gx + 79.0f, gy - 21.0f, 1.3f, 0.9f);
        g_line(gx + 14.0f, gy - 26.0f, gx + 64.0f, gy - 26.0f, 1.6f, 0.9f); g_line(gx + 6.0f, gy - 17.0f, gx + 14.0f, gy - 26.0f, 1.0f, 0.6f); g_line(gx + 72.0f, gy - 17.0f, gx + 64.0f, gy - 26.0f, 1.0f, 0.6f);
    }
    for (i = 0; i < 16; i++) {
        f32 x = 6.0f + (f32)i * 9.4f, h = 8.0f + 10.0f * twh(9600U + (uint32_t)i), g = (gust + 0.5f * sin_turns(t * 0.4f - (f32)i * 0.06f)) * (4.0f + 9.0f * buzz + 3.0f);
        g_line(x, 222.0f, x - g * 0.4f, 222.0f - h * 0.6f, 1.0f, 0.5f); g_line(x - g * 0.4f, 222.0f - h * 0.6f, x - g, 222.0f - h, 1.0f, 0.5f);
    }
    for (i = 0; i < 5; i++) {
        f32 h = twh(9700U + (uint32_t)i), x = 260.0f - fractf(h + t * (0.2f + 0.3f * h) * (0.4f + buzz)) * 320.0f, y = 170.0f + 40.0f * twh(9710U + (uint32_t)i);
        g_line(x, y, x + 18.0f + 30.0f * buzz, y - 1.0f, 1.0f, 0.12f + 0.2f * buzz);
    }
    if (hg_on >= 0.0f) {
        f32 x = 252.0f - 280.0f * hg_on, y = 216.0f - absf(sin_turns(hg_on * 5.0f)) * 5.0f, a = -hg_on * 9.0f;
        hg_on += dt * 0.13f;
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


/* (KAOHSIUNG's eight sounds: what the harbour city has on tonight) */
static TwHit kh_h;
static SMALL void kh_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f);
    int i, j;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    default:
    case 0: {                                    /* PORT: a container ship coming up the channel, stacked to the bridge */
        f32 x = 280.0f - fractf(t * 0.02f) * 420.0f, y = 214.0f + 1.5f * sin_turns(t * 0.2f), q[12];
        static const f32 HU[] = {-58, 0, -50, 12, 50, 12, 62, -2, 40, -2, 40, 0};
        for (i = 0; i < 6; i++) { q[i * 2] = x + HU[i * 2]; q[i * 2 + 1] = y + HU[i * 2 + 1]; }
        g_mode(G_PAINT); g_fill(q, 6, 0.06f); g_mode(G_MAX);
        g_poly(q, 6, 1, 1.6f, 1.0f);
        for (i = 0; i < 7; i++)
            for (j = 0; j < 3 - (i == 0 || i == 6 ? 1 : 0); j++) {
                f32 bx = x - 54.0f + (f32)i * 12.0f, by = y - 7.0f - (f32)j * 7.0f, lit = ((i * 3 + j + (int)(kh_h.x * 20.0f)) % 5 == 0) ? hit : 0.0f;
                g_rect(bx, by, 10.5f, 6.0f, 0.12f + 0.6f * lit);
                g_line(bx, by, bx + 10.5f, by, 0.9f, 0.85f); g_line(bx, by + 6.0f, bx + 10.5f, by + 6.0f, 0.9f, 0.85f);
                g_line(bx, by, bx, by + 6.0f, 0.9f, 0.85f); g_line(bx + 10.5f, by, bx + 10.5f, by + 6.0f, 0.9f, 0.85f);
            }
        g_rect(x + 32.0f, y - 22.0f, 9.0f, 22.0f, 0.2f); g_line(x + 32.0f, y - 22.0f, x + 41.0f, y - 22.0f, 1.2f, 1.0f); g_line(x + 32.0f, y - 22.0f, x + 32.0f, y, 1.2f, 1.0f); g_line(x + 41.0f, y - 22.0f, x + 41.0f, y, 1.2f, 1.0f);
        g_line(x + 30.0f, y - 17.0f, x + 43.0f, y - 17.0f, 1.0f, 0.9f);
        g_line(x + 37.0f, y - 22.0f, x + 37.0f, y - 30.0f, 1.0f, 0.9f); g_disc(x + 37.0f, y - 31.0f, 1.2f, 0.5f + 0.5f * hit);
        for (i = 0; i < 4; i++) g_line(x - 62.0f - (f32)i * 12.0f, y + 12.0f + (f32)(i & 1) * 2.0f, x - 70.0f - (f32)i * 12.0f, y + 12.0f, 1.0f, 0.5f - 0.1f * (f32)i);
        break;
    }
    case 1: {                                    /* PIER: Pier-2's old warehouses, a bollard, and a tug tied up on a slack rope */
        f32 y = 206.0f, bob = 1.6f * sin_turns(t * 0.24f) + 3.0f * hit, q[10];
        for (i = 0; i < 4; i++) {
            f32 x = 8.0f + (f32)i * 30.0f;
            q[0] = x; q[1] = y; q[2] = x; q[3] = y - 14.0f; q[4] = x + 14.0f; q[5] = y - 24.0f; q[6] = x + 28.0f; q[7] = y - 14.0f; q[8] = x + 28.0f; q[9] = y;
            g_mode(G_PAINT); g_fill(q, 5, 0.05f); g_mode(G_MAX);
            g_poly(q, 5, 0, 1.4f, 0.95f);
            g_arc(x + 14.0f, y, 6.0f, 0.5f, 1.0f, 1.2f, 0.9f);
            g_ring(x + 14.0f, y - 16.0f, 2.2f, 1.0f, 0.5f + 0.5f * hit);
        }
        g_line(0.0f, y, 150.0f, y, 2.0f, 1.0f);
        g_line(140.0f, y, 140.0f, y - 7.0f, 3.0f, 1.0f); g_line(137.0f, y - 7.0f, 143.0f, y - 7.0f, 2.0f, 1.0f);
        {                                        /* the tug */
            f32 x = 198.0f, ty = y + 12.0f + bob;
            g_line(x - 22.0f, ty - 6.0f, x - 16.0f, ty + 2.0f, 1.6f, 1.0f); g_line(x - 16.0f, ty + 2.0f, x + 18.0f, ty + 2.0f, 1.6f, 1.0f); g_line(x + 18.0f, ty + 2.0f, x + 26.0f, ty - 7.0f, 1.6f, 1.0f); g_line(x - 22.0f, ty - 6.0f, x + 26.0f, ty - 7.0f, 1.4f, 1.0f);
            g_line(x - 8.0f, ty - 6.0f, x - 8.0f, ty - 16.0f, 1.3f, 1.0f); g_line(x - 8.0f, ty - 16.0f, x + 8.0f, ty - 16.0f, 1.3f, 1.0f); g_line(x + 8.0f, ty - 16.0f, x + 8.0f, ty - 6.0f, 1.3f, 1.0f);
            g_rect(x - 5.0f, ty - 14.0f, 4.0f, 3.5f, 0.7f); g_rect(x + 1.0f, ty - 14.0f, 4.0f, 3.5f, 0.7f);
            g_line(x + 3.0f, ty - 16.0f, x + 3.0f, ty - 24.0f, 2.6f, 1.0f);
            for (i = 0; i < 3; i++) { f32 u = fractf(t * 0.3f + (f32)i * 0.33f); g_ring(x + 3.0f + 8.0f * u, ty - 27.0f - 16.0f * u, 2.0f + 4.0f * u, 1.0f, 0.6f * (1.0f - u)); }
            for (i = 0; i < 8; i++) {            /* the rope, hanging in a curve */
                f32 f0 = (f32)i / 8.0f, f1 = (f32)(i + 1) / 8.0f;
                g_line(140.0f + f0 * (x - 22.0f - 140.0f), y - 6.0f + f0 * (ty - y) + (10.0f - 5.0f * hit) * 4.0f * f0 * (1.0f - f0), 140.0f + f1 * (x - 22.0f - 140.0f), y - 6.0f + f1 * (ty - y) + (10.0f - 5.0f * hit) * 4.0f * f1 * (1.0f - f1), 1.0f, 0.85f);
            }
        }
        break;
    }
    case 2: {                                    /* LIGHTRAIL: the crossing by the tracks, lamps going, the bar coming down */
        f32 x = 28.0f, y = 232.0f, bar = 0.25f * (1.0f - sat(lev * 2.0f + hit));
        int on = ((int)(t * 2.2f)) & 1;
        g_line(0.0f, 222.0f, 240.0f, 216.0f, 1.6f, 0.9f); g_line(0.0f, 232.0f, 240.0f, 224.0f, 1.8f, 0.9f);
        for (i = 0; i < 12; i++) g_line((f32)i * 22.0f, 221.0f - (f32)i * 0.5f, (f32)i * 22.0f - 6.0f, 233.0f - (f32)i * 0.7f, 1.6f, 0.45f);
        g_line(x, y, x, y - 46.0f, 2.2f, 1.0f);
        g_line(x - 10.0f, y - 54.0f, x + 10.0f, y - 38.0f, 1.8f, 1.0f); g_line(x + 10.0f, y - 54.0f, x - 10.0f, y - 38.0f, 1.8f, 1.0f);
        g_ring(x - 7.0f, y - 30.0f, 4.0f, 1.4f, 1.0f); g_ring(x + 7.0f, y - 30.0f, 4.0f, 1.4f, 1.0f);
        g_disc(on ? x - 7.0f : x + 7.0f, y - 30.0f, 3.0f, 1.0f); g_glow(on ? x - 7.0f : x + 7.0f, y - 30.0f, 12.0f, 0.6f);
        g_line(x, y - 12.0f, x + cos_turns(-bar) * 120.0f, y - 12.0f + sin_turns(-bar) * 120.0f, 2.4f, 1.0f);
        for (i = 1; i < 6; i++) g_disc(x + cos_turns(-bar) * 20.0f * (f32)i, y - 12.0f + sin_turns(-bar) * 20.0f * (f32)i, 2.2f, 0.0f);
        for (i = 0; i < 3; i++) g_arc(x, y - 48.0f, 8.0f + (f32)i * 6.0f + 6.0f * (1.0f - hit), 0.6f, 0.9f, 1.0f, hit * (1.0f - 0.3f * (f32)i));
        break;
    }
    case 3: {                                    /* FERRY: the Cijin boat close by, the deck full of scooters */
        f32 x = 120.0f + 60.0f * sin_turns(t * 0.03f), y = 210.0f + 2.0f * sin_turns(t * 0.21f), q[12];
        static const f32 HU[] = {-66, -4, -56, 10, 56, 10, 68, -6, 60, -6, 60, -4};
        for (i = 0; i < 6; i++) { q[i * 2] = x + HU[i * 2]; q[i * 2 + 1] = y + HU[i * 2 + 1]; }
        g_mode(G_PAINT); g_fill(q, 6, 0.06f); g_mode(G_MAX);
        g_poly(q, 6, 1, 1.6f, 1.0f);
        g_line(x - 50.0f, y - 4.0f, x - 50.0f, y - 20.0f, 1.2f, 1.0f); g_line(x + 44.0f, y - 6.0f, x + 44.0f, y - 20.0f, 1.2f, 1.0f); g_line(x - 54.0f, y - 20.0f, x + 48.0f, y - 20.0f, 1.6f, 1.0f);
        g_line(x - 30.0f, y - 20.0f, x - 26.0f, y - 30.0f, 1.2f, 1.0f); g_line(x - 26.0f, y - 30.0f, x - 4.0f, y - 30.0f, 1.2f, 1.0f); g_line(x - 4.0f, y - 30.0f, x - 2.0f, y - 20.0f, 1.2f, 1.0f);
        for (i = 0; i < 3; i++) g_rect(x - 24.0f + (f32)i * 7.0f, y - 28.0f, 4.5f, 4.0f, 0.5f + 0.5f * hit);
        for (i = 0; i < 6; i++) {                /* scooters and their riders, helmets on */
            f32 sx = x - 42.0f + (f32)i * 15.0f, sy = y - 6.0f;
            g_ring(sx - 3.5f, sy, 2.0f, 1.0f, 0.95f); g_ring(sx + 4.0f, sy, 2.0f, 1.0f, 0.95f);
            g_line(sx - 3.5f, sy - 2.0f, sx + 3.0f, sy - 2.0f, 1.4f, 0.95f); g_line(sx + 3.0f, sy - 2.0f, sx + 4.5f, sy - 8.0f, 1.2f, 0.95f);
            g_line(sx - 1.0f, sy - 2.5f, sx - 0.5f, sy - 9.0f, 1.6f, 0.95f); g_line(sx - 0.5f, sy - 8.0f, sx + 4.0f, sy - 7.0f, 1.0f, 0.9f);
            g_disc(sx - 0.3f, sy - 11.0f, 2.2f, 0.95f);
        }
        for (i = 0; i < 5; i++) g_line(x - 70.0f - (f32)i * 11.0f, y + 10.0f + (f32)(i & 1) * 2.0f, x - 78.0f - (f32)i * 11.0f, y + 10.0f, 1.0f, 0.55f - 0.1f * (f32)i);
        break;
    }
    case 4:                                      /* NEON: the signs over the street, each one taking its turn */
        for (i = 0; i < 5; i++) {
            f32 x = 14.0f + (f32)i * 46.0f, y = 14.0f + 16.0f * twh(7300U + (uint32_t)i), w = 30.0f, h = 22.0f + 16.0f * twh(7350U + (uint32_t)i);
            int ph = ((int)(t * 2.0f) + i) % 5;
            f32 on = (ph == 0 ? 0.25f : 1.0f) * (0.75f + 0.25f * hit);
            g_line(x + w * 0.5f, 0.0f, x + w * 0.5f, y, 1.0f, 0.5f);
            g_line(x, y, x + w, y, 1.6f, on); g_line(x, y + h, x + w, y + h, 1.6f, on); g_line(x, y, x, y + h, 1.6f, on); g_line(x + w, y, x + w, y + h, 1.6f, on);
            g_glow(x + w * 0.5f, y + h * 0.5f, 22.0f, 0.2f * on);
            switch (i) {
            case 0: g_text(x + 5.0f, y + h * 0.5f - 4.0f, "KTV", 8.0f, 1.2f, on, 0); break;
            case 1: g_ring(x + 15.0f, y + h * 0.5f, 6.5f, 1.6f, on); g_line(x + 15.0f, y + h * 0.5f, x + 15.0f, y + h * 0.5f - 4.5f, 1.2f, on); g_line(x + 15.0f, y + h * 0.5f, x + 18.0f, y + h * 0.5f + 2.0f, 1.2f, on); break;
            case 2: for (j = 0; j < 3; j++) { f32 ay = y + 6.0f + (f32)j * (h - 12.0f) * 0.5f; g_line(x + 8.0f, ay, x + 15.0f, ay + 5.0f, 1.6f, on * (((int)(t * 6.0f) + j) % 3 == 0 ? 1.0f : 0.35f)); g_line(x + 22.0f, ay, x + 15.0f, ay + 5.0f, 1.6f, on * (((int)(t * 6.0f) + j) % 3 == 0 ? 1.0f : 0.35f)); } break;
            case 3: g_text(x + 3.0f, y + h * 0.5f - 4.0f, "24H", 8.0f, 1.2f, on, 0); break;
            default: g_arc(x + 15.0f, y + h * 0.5f + 2.0f, 8.0f, 0.5f, 1.0f, 1.6f, on); g_line(x + 7.0f, y + h * 0.5f + 2.0f, x + 23.0f, y + h * 0.5f + 2.0f, 1.6f, on); g_line(x + 11.0f, y + h * 0.5f - 9.0f, x + 12.0f, y + h * 0.5f - 13.0f, 1.0f, on); g_line(x + 16.0f, y + h * 0.5f - 9.0f, x + 17.0f, y + h * 0.5f - 13.0f, 1.0f, on); break;   /* a bowl, steaming */
            }
        }
        break;
    case 5: {                                    /* KARAOKE: the mirror ball and the microphone; your turn */
        f32 bx = 56.0f, by = 38.0f, mx = 20.0f, my = 236.0f, tilt = 0.02f * sin_turns(t * 0.3f) + 0.03f * hit;
        g_line(bx, 0.0f, bx, by - 20.0f, 1.0f, 0.8f);
        g_mode(G_PAINT); g_disc(bx, by, 20.0f, 0.1f); g_mode(G_MAX);
        g_ring(bx, by, 20.0f, 1.6f, 1.0f);
        for (i = 1; i < 4; i++) g_ellipse(bx, by, 20.0f * sin_turns(fractf(t * 0.05f + (f32)i * 0.125f) * 0.5f), 20.0f, 0.9f, 0.5f);
        for (i = -1; i <= 1; i++) g_line(bx - 20.0f * cos_turns((f32)i * 0.09f), by + (f32)i * 9.0f, bx + 20.0f * cos_turns((f32)i * 0.09f), by + (f32)i * 9.0f, 0.9f, 0.5f);
        for (i = 0; i < 8; i++) {
            f32 an = t * 0.05f + (f32)i * 0.125f, len = 60.0f + 80.0f * twh(7400U + (uint32_t)i) + 40.0f * hit;
            g_line(bx + cos_turns(an) * 23.0f, by + sin_turns(an) * 23.0f, bx + cos_turns(an) * len, by + sin_turns(an) * len, 1.0f, 0.2f + 0.3f * lev + 0.4f * hit);
            g_disc(bx + cos_turns(an) * len, by + sin_turns(an) * len, 1.8f, 0.5f + 0.5f * hit);
        }
        {
            f32 c = cos_turns(-0.2f + tilt), sn = sin_turns(-0.2f + tilt), hx = mx + c * 52.0f, hy = my + sn * 52.0f;
            g_line(mx, my, hx, hy, 5.0f, 1.0f);
            g_mode(G_PAINT); g_disc(hx + c * 8.0f, hy + sn * 8.0f, 10.0f, 0.1f); g_mode(G_MAX);
            g_ring(hx + c * 8.0f, hy + sn * 8.0f, 10.0f, 1.8f, 1.0f);
            for (i = -1; i <= 1; i++) { g_line(hx + c * 8.0f - 9.0f, hy + sn * 8.0f + (f32)i * 4.5f, hx + c * 8.0f + 9.0f, hy + sn * 8.0f + (f32)i * 4.5f, 0.8f, 0.6f); g_line(hx + c * 8.0f + (f32)i * 4.5f, hy + sn * 8.0f - 9.0f, hx + c * 8.0f + (f32)i * 4.5f, hy + sn * 8.0f + 9.0f, 0.8f, 0.6f); }
            for (i = 0; i < 3; i++) g_arc(hx + c * 8.0f, hy + sn * 8.0f, 15.0f + (f32)i * 7.0f + 8.0f * (1.0f - hit), 0.72f, 0.92f, 1.2f, (0.2f + 0.8f * hit) * (1.0f - 0.3f * (f32)i));
        }
        break;
    }
    case 6:                                      /* NIGHTMKT: Liuhe's stalls along the front, bulbs strung over, the steam going up */
        for (i = 0; i < 4; i++) {
            f32 x = 6.0f + (f32)i * 60.0f, y = 234.0f;
            g_line(x, y, x, y - 34.0f, 1.4f, 0.95f); g_line(x + 46.0f, y, x + 46.0f, y - 34.0f, 1.4f, 0.95f);
            g_line(x - 4.0f, y - 34.0f, x + 50.0f, y - 34.0f, 1.8f, 1.0f); g_line(x - 4.0f, y - 34.0f, x + 2.0f, y - 42.0f, 1.4f, 1.0f); g_line(x + 50.0f, y - 34.0f, x + 44.0f, y - 42.0f, 1.4f, 1.0f); g_line(x + 2.0f, y - 42.0f, x + 44.0f, y - 42.0f, 1.4f, 1.0f);
            for (j = 0; j < 5; j++) g_arc(x + 0.5f + (f32)j * 10.8f + 5.0f, y - 34.0f, 5.2f, 0.0f, 0.5f, 1.1f, 0.9f);                 /* the scalloped edge of the awning */
            g_line(x, y - 14.0f, x + 46.0f, y - 14.0f, 1.6f, 1.0f);
            g_disc(x + 23.0f, y - 24.0f, 2.6f, 0.7f + 0.3f * hit); g_glow(x + 23.0f, y - 24.0f, 12.0f, 0.3f + 0.4f * hit); g_line(x + 23.0f, y - 34.0f, x + 23.0f, y - 27.0f, 0.9f, 0.7f);
            if (i & 1) { for (j = 0; j < 4; j++) { g_line(x + 9.0f + (f32)j * 9.0f, y - 14.0f, x + 9.0f + (f32)j * 9.0f, y - 22.0f, 0.9f, 0.9f); g_disc(x + 9.0f + (f32)j * 9.0f, y - 17.0f, 1.6f, 0.95f); g_disc(x + 9.0f + (f32)j * 9.0f, y - 20.0f, 1.6f, 0.95f); } }   /* skewers */
            else { g_arc(x + 23.0f, y - 15.0f, 9.0f, 0.5f, 1.0f, 1.4f, 0.95f); }                                                     /* a wok */
            for (j = 0; j < 3; j++) { f32 u = fractf(t * 0.25f + (f32)j * 0.33f + (f32)i * 0.2f); g_arc(x + 12.0f + (f32)j * 5.0f + 3.0f * sin_turns(u), y - 44.0f - 18.0f * u, 3.0f, 0.2f + u, 0.7f + u, 1.0f, 0.5f * (1.0f - u)); }
        }
        for (i = 0; i < 16; i++) {
            f32 f = (f32)i / 15.0f, x = f * 240.0f, y = 176.0f + 9.0f * sin_turns(fractf(f * 4.0f) * 0.5f);
            g_disc(x, y, 1.6f, ((i + (int)(t * 3.0f)) % 3 == 0) ? 1.0f : 0.35f + 0.6f * hit);
            if (i < 15) g_line(x, y, (f32)(i + 1) / 15.0f * 240.0f, 176.0f + 9.0f * sin_turns(fractf((f32)(i + 1) / 15.0f * 4.0f) * 0.5f), 0.8f, 0.4f);
        }
        break;
    case 7: {                                    /* LOVERIVER: a little boat for two, and what goes up from it */
        f32 x = 60.0f + fractf(t * 0.02f) * 150.0f, y = 212.0f + 1.5f * sin_turns(t * 0.2f);
        g_line(x - 30.0f, y - 6.0f, x - 20.0f, y + 4.0f, 1.6f, 1.0f); g_line(x - 20.0f, y + 4.0f, x + 20.0f, y + 4.0f, 1.6f, 1.0f); g_line(x + 20.0f, y + 4.0f, x + 32.0f, y - 8.0f, 1.6f, 1.0f); g_line(x - 30.0f, y - 6.0f, x + 32.0f, y - 8.0f, 1.2f, 0.9f);
        g_arc(x + 34.0f, y - 12.0f, 4.0f, 0.3f, 0.9f, 1.4f, 1.0f);
        for (i = -1; i <= 1; i += 2) { g_disc(x + (f32)i * 5.0f, y - 20.0f, 3.2f, 1.0f); g_line(x + (f32)i * 5.0f, y - 17.0f, x + (f32)i * 6.0f, y - 7.0f, 2.4f, 1.0f); }
        g_line(x - 5.0f, y - 12.0f, x + 5.0f, y - 12.0f, 1.2f, 1.0f);
        g_line(x - 24.0f, y - 6.0f, x - 24.0f, y - 30.0f, 1.0f, 0.9f); g_disc(x - 24.0f, y - 32.0f, 2.0f, 0.7f + 0.3f * hit); g_glow(x - 24.0f, y - 32.0f, 10.0f, 0.4f);
        for (i = 0; i < 5; i++) {                /* hearts */
            f32 h = twh(7500U + (uint32_t)i), u = fractf(t * (0.1f + 0.06f * h) + h), hx = x + 12.0f * sin_turns(u * 1.5f + h) + (f32)(i - 2) * 5.0f, hy = y - 30.0f - 120.0f * u, r = (2.5f + 3.0f * h) * (1.0f + 0.5f * hit), al = (1.0f - u) * sat(u * 8.0f);
            g_arc(hx - r * 0.5f, hy, r * 0.5f, 0.5f, 1.0f, 1.3f, al); g_arc(hx + r * 0.5f, hy, r * 0.5f, 0.5f, 1.0f, 1.3f, al);
            g_line(hx - r, hy, hx, hy + r * 1.3f, 1.3f, al); g_line(hx + r, hy, hx, hy + r * 1.3f, 1.3f, al);
        }
        for (i = 0; i < 8; i++) g_disc(20.0f + (f32)i * 30.0f, 172.0f, 1.3f, 0.5f + 0.5f * sin_turns(t * 0.4f + (f32)i * 0.2f));
        break;
    }
    }
    g_dim(1.0f);
}

/* KAOHSIUNG's eight sounds re-make the same harbour: day or night, the honeycomb lights, the tram, the ferry, the water */
enum { KH_SUNY, KH_SUNA, KH_CELLS, KH_CHASE, KH_TRAM, KH_FERRY, KH_REFL, KH_ROWS, KH_TOWER, KH_WAVE, KH_NS };
static const f32 KHS[8][KH_NS] = {
    /*              suny  suna  cells chase tram  ferry refl  rows  tower wave */
    /* PORT      */ { 0.0f, 1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    /* PIER      */ {12.0f, 0.9f, 0.0f, 0.0f, 0.6f, 0.0f, 1.2f, 4.0f, 0.0f, 0.5f},
    /* LIGHTRAIL */ { 0.0f, 1.0f, 0.0f, 0.0f, 3.2f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    /* FERRY     */ { 4.0f, 1.0f, 0.0f, 0.0f, 0.8f, 1.0f, 1.0f, 1.0f, 0.0f, 1.4f},
    /* NEON      */ {62.0f, 0.0f, 0.55f, 0.0f, 1.0f, 0.0f, 1.3f, 0.0f, 1.0f, 1.0f},
    /* KARAOKE   */ {62.0f, 0.0f, 0.12f, 1.0f, 0.7f, 0.0f, 1.2f, 0.0f, 0.4f, 0.8f},
    /* NIGHTMKT  */ {62.0f, 0.0f, 0.3f, 0.0f, 1.6f, 0.0f, 1.0f, 0.0f, 1.0f, 1.0f},
    /* LOVERIVER */ {20.0f, 0.6f, 0.2f, 0.0f, 0.6f, 0.0f, 2.2f, 2.0f, 0.6f, 1.6f},
};
static f32 kh_st[KH_NS], kh_show[12];
SMALL void tw_kaohsiung_draw(const Vis *vis)
{
    static const int8_t CNT[5] = {2, 3, 2, 3, 2};
    f32 dt = vis->dt, t = vis->t, chorus = vis->k[0], tape = vis->k[1], glare = vis->k[2], drive = vis->k[3];
    f32 lev = sat(vis->level * 3.0f), Q = 158.0f, sx = 150.0f, sy, sr = 15.0f + 17.0f * glare, cxs[12], cys[12], suna;
    int i, j, n = 0, rows;

    tw_style(kh_st, KHS[vis->algo & 7], KH_NS, vis);
    sy = 150.0f - 30.0f * glare + kh_st[KH_SUNY]; suna = kh_st[KH_SUNA];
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
    /* the 85 tower */
    {
        f32 x = 204.0f;
        g_mode(G_PAINT); g_rect(x - 13.0f, 118.0f, 9.0f, 40.0f, 0.05f); g_rect(x + 4.0f, 118.0f, 9.0f, 40.0f, 0.05f); g_rect(x - 13.0f, 98.0f, 26.0f, 20.0f, 0.05f); g_rect(x - 5.0f, 60.0f, 10.0f, 38.0f, 0.05f); g_mode(G_MAX);
        g_line(x - 13.0f, Q, x - 13.0f, 98.0f, 1.2f, 0.85f); g_line(x + 13.0f, Q, x + 13.0f, 98.0f, 1.2f, 0.85f);
        g_line(x - 4.0f, Q, x - 4.0f, 118.0f, 1.0f, 0.7f); g_line(x + 4.0f, Q, x + 4.0f, 118.0f, 1.0f, 0.7f); g_line(x - 4.0f, 118.0f, x + 4.0f, 118.0f, 1.0f, 0.7f);
        g_line(x - 13.0f, 98.0f, x - 5.0f, 98.0f, 1.2f, 0.85f); g_line(x + 13.0f, 98.0f, x + 5.0f, 98.0f, 1.2f, 0.85f);
        g_line(x - 5.0f, 98.0f, x - 5.0f, 60.0f, 1.2f, 0.85f); g_line(x + 5.0f, 98.0f, x + 5.0f, 60.0f, 1.2f, 0.85f);
        g_line(x - 5.0f, 60.0f, x, 52.0f, 1.2f, 0.85f); g_line(x + 5.0f, 60.0f, x, 52.0f, 1.2f, 0.85f); g_line(x, 52.0f, x, 38.0f, 1.0f, 0.8f);
        g_disc(x, 38.0f, 1.2f, 0.5f + 0.5f * sin_turns(t * 0.6f));
        for (i = 0; i < 9; i++) g_line(x - 3.0f, 64.0f + (f32)i * 4.0f, x + 3.0f, 64.0f + (f32)i * 4.0f, 0.8f, minf(1.0f, 0.2f + 0.2f * sin_turns(t * 0.1f + (f32)i * 0.3f) + kh_st[KH_TOWER] * (0.45f + 0.15f * sin_turns(t * 0.7f + (f32)i * 0.9f))));
    }
    /* the music centre: five towers of honeycomb, twelve cells, twelve notes; and its wave of a roof */
    for (j = 0; j < 5; j++) {
        int k;
        for (k = 0; k < CNT[j]; k++, n++) {
            cxs[n] = 26.0f + (f32)j * 18.5f; cys[n] = Q - 11.0f - (f32)k * 20.0f - ((j & 1) ? 0.0f : 6.0f);
            kh_cell[n] = maxf(0.0f, kh_cell[n] - dt * 1.3f);
        }
    }
    for (i = 0; i < 12; i++) {                   /* what each cell shows: its note, the city's own lights, a lyric running along */
        f32 run = fractf(t * 0.3f) * 13.0f - 0.5f, ch = sat(1.0f - absf((f32)i - run) * 0.8f);
        kh_show[i] = maxf(kh_cell[i], kh_st[KH_CELLS] * (0.6f + 0.4f * sin_turns(t * (0.2f + 0.05f * (f32)(i % 5)) + (f32)i * 0.71f)) + kh_st[KH_CHASE] * 0.8f * ch);
        kh_hex(cxs[i], cys[i], 10.5f, sat(kh_show[i]));
    }
    for (i = 0; i < 3; i++) g_arc(126.0f + (f32)i * 15.0f, Q, 9.0f - (f32)i, 0.5f, 1.0f, 1.3f, 0.8f);
    for (i = 0; i < 4; i++) { f32 x = 168.0f + (f32)i * 5.0f; g_line(x, Q, x, Q - 6.0f - 5.0f * twh(9800U + (uint32_t)i), 2.6f, 0.35f); }
    /* the quay and the light rail */
    g_line(-10.0f, Q, 250.0f, Q, 1.3f, 0.8f);
    g_line(-10.0f, Q + 7.0f, 250.0f, Q + 7.0f, 1.0f, 0.4f);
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
    if (kh_ferry >= 0.0f) {                     /* the Cijin ferry */
        f32 x = 262.0f - 320.0f * kh_ferry, y = 210.0f, p[8];
        kh_ferry += dt * 0.06f;
        if (kh_ferry > 1.0f) kh_ferry = -1.0f;
        p[0] = x - 20.0f; p[1] = y - 6.0f; p[2] = x + 18.0f; p[3] = y - 6.0f; p[4] = x + 14.0f; p[5] = y; p[6] = x - 15.0f; p[7] = y;
        g_mode(G_PAINT); g_fill(p, 4, 0.3f); g_rect(x - 10.0f, y - 13.0f, 22.0f, 7.0f, 0.2f); g_mode(G_MAX);
        g_poly(p, 4, 1, 1.1f, 0.9f); g_line(x - 10.0f, y - 13.0f, x + 12.0f, y - 13.0f, 1.1f, 0.9f); g_line(x - 10.0f, y - 13.0f, x - 10.0f, y - 6.0f, 1.0f, 0.9f); g_line(x + 12.0f, y - 13.0f, x + 12.0f, y - 6.0f, 1.0f, 0.9f);
        for (j = 0; j < 4; j++) g_disc(x - 6.0f + (f32)j * 5.0f, y - 9.5f, 1.0f, 1.0f);
        for (j = 1; j < 4; j++) g_line(x + 16.0f + (f32)j * 7.0f, y + (f32)j * 1.5f, x + 22.0f + (f32)j * 12.0f, y + (f32)j * 2.5f, 1.0f, 0.5f / (f32)j);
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

static void gt_l(f32 x0, f32 y0, f32 x1, f32 y1, f32 w, f32 a)
{
    f32 q = gt_q;
    x0 += gt_wob * (206.0f - y0) * (1.0f / 60.0f); x1 += gt_wob * (206.0f - y1) * (1.0f / 60.0f);
    y0 += gt_y; y1 += gt_y;
    if (q > 1.0f) { x0 = (f32)ifloor(x0 / q + 0.5f) * q; x1 = (f32)ifloor(x1 / q + 0.5f) * q; y0 = (f32)ifloor(y0 / q + 0.5f) * q; y1 = (f32)ifloor(y1 / q + 0.5f) * q; }
    g_line(x0, y0, x1, y1, w + (q - 1.0f) * 0.35f, a);
}


/* ================================================================================================================== */
/* a lead for every sound, the stations whose pictures have room for one in a corner                                  */
static void tw_box(f32 x, f32 y, f32 w, f32 h, f32 lw, f32 a)
{
    g_line(x, y, x + w, y, lw, a); g_line(x, y + h, x + w, y + h, lw, a); g_line(x, y, x, y + h, lw, a); g_line(x + w, y, x + w, y + h, lw, a);
}
static void tw_note(f32 x, f32 y, f32 a)
{
    g_ellipse(x, y, 2.6f, 1.9f, 1.6f, a); g_line(x + 2.4f, y, x + 2.4f, y - 9.0f, 1.2f, a); g_line(x + 2.4f, y - 9.0f, x + 6.0f, y - 7.0f, 1.2f, a);
}
static void tw_waves(f32 x, f32 y, f32 t0, f32 t1, f32 hit, int n)      /* sound going out from a point */
{
    int i;
    for (i = 0; i < n; i++) g_arc(x, y, 6.0f + (f32)i * 6.0f + 7.0f * (1.0f - hit), t0, t1, 1.1f, (0.2f + 0.8f * hit) * (1.0f - (f32)i / (f32)(n + 1)));
}

/* (SUN MOON LAKE's eight sounds: who else is on the water) */
static TwHit sm_h;
static SMALL void sm_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f), W = 224.0f;
    int i, j;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    default:
    case 0:                                      /* BAMBOO: a clump of it on the right bank, knocking */
        for (i = 0; i < 4; i++) {
            f32 h = twh(3300U + (uint32_t)i), bx = 196.0f + (f32)i * 11.0f, sw = (3.0f + 3.0f * h) * sin_turns(t * (0.12f + 0.05f * h) + h) + 6.0f * hit * (i & 1 ? 1.0f : -1.0f);
            for (j = 0; j < 6; j++) {
                f32 f0 = (f32)j / 6.0f, f1 = (f32)(j + 1) / 6.0f, x0 = bx + sw * f0 * f0, x1 = bx + sw * f1 * f1, y0 = W - f0 * (120.0f + 20.0f * h), y1 = W - f1 * (120.0f + 20.0f * h);
                g_line(x0 - 1.7f, y0, x1 - 1.7f, y1, 1.0f, 0.95f); g_line(x0 + 1.7f, y0, x1 + 1.7f, y1, 1.0f, 0.95f); g_line(x1 - 2.5f, y1, x1 + 2.5f, y1, 1.4f, 1.0f);
                if (j > 2) { f32 d = (j + i) & 1 ? 1.0f : -1.0f; g_line(x1, y1, x1 + d * 10.0f, y1 + 3.0f, 0.9f, 0.8f); g_ellipse(x1 + d * 13.0f, y1 + 5.0f, 5.0f, 1.5f, 0.9f, 0.85f); }
            }
        }
        break;
    case 1: {                                    /* WOOD: a rowing boat out on the right, the oars knocking in the rowlocks */
        f32 x = 186.0f + 10.0f * sin_turns(t * 0.03f), y = W - 6.0f + 1.2f * sin_turns(t * 0.2f), st = sin_turns(t * 0.25f) * 0.06f + 0.08f * hit;
        g_line(x - 26.0f, y - 6.0f, x - 18.0f, y + 3.0f, 1.6f, 1.0f); g_line(x - 18.0f, y + 3.0f, x + 18.0f, y + 3.0f, 1.6f, 1.0f); g_line(x + 18.0f, y + 3.0f, x + 26.0f, y - 6.0f, 1.6f, 1.0f); g_line(x - 26.0f, y - 6.0f, x + 26.0f, y - 6.0f, 1.2f, 0.9f);
        g_line(x - 20.0f, y - 2.0f, x + 20.0f, y - 2.0f, 0.8f, 0.5f);
        g_disc(x, y - 19.0f, 3.0f, 1.0f); g_line(x, y - 16.0f, x - 1.0f, y - 6.0f, 2.2f, 1.0f);
        g_arc(x, y - 21.0f, 7.0f, 0.5f, 1.0f, 1.4f, 1.0f); g_line(x - 9.0f, y - 21.0f, x + 9.0f, y - 21.0f, 1.2f, 1.0f);                       /* a straw hat */
        g_line(x - 0.5f, y - 12.0f, x + 9.0f, y - 8.0f, 1.3f, 1.0f);
        g_line(x + 9.0f, y - 8.0f, x + 9.0f + cos_turns(0.14f + st) * 26.0f, y - 8.0f + sin_turns(0.14f + st) * 26.0f, 1.4f, 1.0f);
        g_ellipse(x + 9.0f + cos_turns(0.14f + st) * 28.0f, y - 8.0f + sin_turns(0.14f + st) * 28.0f, 2.0f, 4.0f, 1.2f, 1.0f);
        for (i = 0; i < 2; i++) g_ellipse(x + 30.0f, y + 6.0f, 5.0f + 10.0f * fractf(t * 0.25f + 0.5f * (f32)i), 1.4f + 2.0f * fractf(t * 0.25f + 0.5f * (f32)i), 0.9f, 0.6f * (1.0f - fractf(t * 0.25f + 0.5f * (f32)i)));
        break;
    }
    case 2:                                      /* FROG: the ones that did not get a place in the pile, jumping in */
        for (i = 0; i < 3; i++) {
            f32 h = twh(3400U + (uint32_t)i), u = fractf(t * (0.14f + 0.05f * h) + h), x = (i == 1 ? 30.0f : 240.0f) + (i == 1 ? 1.0f : -1.0f) * u * (60.0f + 30.0f * h), y = W - 6.0f - (36.0f + 20.0f * h + 16.0f * hit) * 4.0f * u * (1.0f - u), d = (i == 1 ? 1.0f : -1.0f);
            if (u < 0.93f) {
                g_ellipse(x, y, 7.0f, 4.5f, 1.5f, 1.0f);
                g_disc(x + d * 4.0f, y - 5.0f, 2.2f, 1.0f); g_disc(x + d * 6.5f, y - 3.0f, 2.0f, 1.0f);
                g_line(x - d * 5.0f, y + 2.0f, x - d * 13.0f, y + 5.0f + 6.0f * (u - 0.5f), 1.4f, 1.0f); g_line(x - d * 13.0f, y + 5.0f + 6.0f * (u - 0.5f), x - d * 18.0f, y + 2.0f + 10.0f * (u - 0.5f), 1.2f, 1.0f);
                g_line(x + d * 4.0f, y + 3.0f, x + d * 9.0f, y + 7.0f, 1.2f, 1.0f);
            } else { f32 q = (u - 0.93f) / 0.07f; g_ellipse(x, W - 4.0f, 6.0f + 16.0f * q, 1.6f + 3.0f * q, 1.0f, 1.0f - q); for (j = -1; j <= 1; j++) g_line(x + (f32)j * 4.0f, W - 6.0f, x + (f32)j * 9.0f, W - 6.0f - 12.0f * (1.0f - q), 1.0f, 1.0f - q); }
        }
        break;
    case 3:                                      /* DROP: off the leaves, one at a time, a ring for each */
        for (i = 0; i < 7; i++) {
            f32 h = twh(3500U + (uint32_t)i), u = fractf(t * (0.22f + 0.12f * h) + h), x = (i & 1 ? 150.0f : 14.0f) + 76.0f * twh(3550U + (uint32_t)i), y0 = 20.0f + 40.0f * h;
            if (u < 0.6f) { f32 f = u / 0.6f, y = y0 + (W - 4.0f - y0) * f * f; g_ellipse(x, y, 1.6f, 2.6f + 3.0f * f, 1.3f, 1.0f); g_line(x, y - 3.0f - 3.0f * f, x, y - 9.0f - 6.0f * f, 0.9f, 0.5f); }
            else { f32 q = (u - 0.6f) / 0.4f; g_ellipse(x, W - 3.0f, 3.0f + 20.0f * q, 1.0f + 4.0f * q, 1.1f, 1.0f - q); g_ellipse(x, W - 3.0f, 1.0f + 10.0f * q, 0.5f + 2.0f * q, 0.9f, 0.7f * (1.0f - q)); }
        }
        g_ellipse(20.0f + 200.0f * sm_h.x, W - 3.0f, 4.0f + 26.0f * (1.0f - hit), 1.0f + 5.0f * (1.0f - hit), 1.2f, hit);
        break;
    case 4: {                                    /* STONE: somebody on the bank skipping stones, and a good one */
        f32 u = fractf(t * 0.16f), x0 = 236.0f, sp = 1.0f + 0.4f * hit;
        for (i = 0; i < 5; i++) {
            f32 a0 = (f32)i / 5.0f, a1 = (f32)(i + 1) / 5.0f, w = 46.0f * (1.0f - 0.16f * (f32)i) * sp, xs = x0 - (f32)i * 40.0f * sp;
            if (u >= a0) {
                f32 f = sat((u - a0) / (a1 - a0));
                g_ellipse(xs, W - 3.0f, 3.0f + 12.0f * sat((u - a0) * 4.0f), 1.0f + 2.6f * sat((u - a0) * 4.0f), 1.0f, 0.9f * (1.0f - sat((u - a0) * 2.5f)));
                if (f < 1.0f) { f32 x = xs - w * 0.87f * f, y = W - 5.0f - (18.0f - 2.6f * (f32)i) * 4.0f * f * (1.0f - f); g_ellipse(x, y, 3.6f, 1.6f, 1.6f, 1.0f); g_line(x + 5.0f, y, x + 12.0f, y + 1.0f - 6.0f * (f - 0.5f), 0.9f, 0.5f); }
            }
        }
        break;
    }
    case 5: {                                    /* BELL: the bell of the lakeside temple, over the pagoda on the hill */
        f32 x = 46.0f, y = 40.0f, sw = 0.02f * sin_turns(t * 0.15f) + 0.05f * hit * sin_turns(t * 1.5f), c = sin_turns(sw) * 30.0f;
        g_line(x - 22.0f, y - 20.0f, x + 22.0f, y - 20.0f, 2.0f, 1.0f); g_line(x - 18.0f, y - 20.0f, x - 18.0f, y + 26.0f, 1.6f, 1.0f); g_line(x + 18.0f, y - 20.0f, x + 18.0f, y + 26.0f, 1.6f, 1.0f);
        g_line(x - 26.0f, y - 24.0f, x - 20.0f, y - 20.0f, 1.4f, 1.0f); g_line(x + 26.0f, y - 24.0f, x + 20.0f, y - 20.0f, 1.4f, 1.0f);
        g_line(x, y - 20.0f, x + c * 0.2f, y - 12.0f, 1.2f, 1.0f);
        g_arc(x + c * 0.4f, y - 2.0f, 10.0f, 0.5f, 1.0f, 1.8f, 1.0f); g_line(x + c * 0.4f - 10.0f, y - 2.0f, x + c - 12.0f, y + 16.0f, 1.8f, 1.0f); g_line(x + c * 0.4f + 10.0f, y - 2.0f, x + c + 12.0f, y + 16.0f, 1.8f, 1.0f); g_line(x + c - 14.0f, y + 16.0f, x + c + 14.0f, y + 16.0f, 2.0f, 1.0f);
        g_line(x + c * 0.7f - 11.0f, y + 6.0f, x + c * 0.7f + 11.0f, y + 6.0f, 0.9f, 0.6f);
        tw_waves(x, y + 4.0f, 0.9f, 1.1f, hit, 3); tw_waves(x, y + 4.0f, 0.4f, 0.6f, hit, 3);
        break;
    }
    case 6: {                                    /* LAKE: a swan boat, pedalled slowly across */
        f32 x = 150.0f + fractf(t * 0.012f) * 110.0f - 20.0f, y = W - 5.0f + 1.0f * sin_turns(t * 0.2f);
        g_arc(x, y - 4.0f, 16.0f, 0.0f, 0.5f, 1.8f, 1.0f); g_line(x - 16.0f, y - 4.0f, x + 16.0f, y - 4.0f, 1.4f, 1.0f);
        g_line(x - 16.0f, y - 4.0f, x - 23.0f, y - 14.0f, 1.6f, 1.0f); g_line(x - 16.0f, y - 2.0f, x - 25.0f, y - 8.0f, 1.2f, 0.9f);     /* tail feathers */
        g_arc(x + 16.0f, y - 14.0f, 6.0f, 0.75f, 1.25f, 2.0f, 1.0f); g_arc(x + 16.0f, y - 26.0f, 6.0f, 0.25f, 0.75f, 2.0f, 1.0f);      /* the neck's S */
        g_disc(x + 18.0f, y - 33.0f, 3.2f, 1.0f); g_line(x + 20.0f, y - 33.0f, x + 26.0f, y - 31.0f, 1.8f, 1.0f); g_disc(x + 18.5f, y - 34.0f, 0.8f, 0.0f);
        g_arc(x - 2.0f, y - 6.0f, 9.0f, 0.5f, 0.95f, 1.4f, 0.9f);
        g_disc(x - 2.0f, y - 10.0f, 2.2f, 1.0f); g_disc(x + 5.0f, y - 10.0f, 2.2f, 1.0f);
        for (i = 0; i < 3; i++) g_ellipse(x - 26.0f - (f32)i * 9.0f, y + 2.0f, 5.0f, 1.2f, 0.9f, 0.6f - 0.18f * (f32)i + 0.3f * hit);
        break;
    }
    case 7:                                      /* MOON: the sun and the moon the lake is named for, one inside the other */
        g_ring(46.0f, 42.0f, 20.0f + 1.5f * hit, 1.6f, 1.0f);
        for (i = 0; i < 12; i++) { f32 an = (f32)i / 12.0f + t * 0.01f; g_line(46.0f + cos_turns(an) * 24.0f, 42.0f + sin_turns(an) * 24.0f, 46.0f + cos_turns(an) * (29.0f + 4.0f * hit + 2.0f * lev), 42.0f + sin_turns(an) * (29.0f + 4.0f * hit + 2.0f * lev), 1.2f, 0.9f); }
        g_arc(46.0f, 42.0f, 14.0f, 0.2f, 0.8f, 1.8f, 1.0f); g_arc(54.0f, 42.0f, 12.0f, 0.3f, 0.7f, 1.4f, 1.0f);
        g_glow(46.0f, 42.0f, 40.0f, 0.2f + 0.2f * lev);
        for (i = 0; i < 6; i++) g_line(46.0f - 5.0f - (f32)i * 2.0f, W + 2.0f + (f32)i * 2.0f - 12.0f, 46.0f + 5.0f + (f32)i * 2.0f, W + 2.0f + (f32)i * 2.0f - 12.0f, 1.2f, 0.5f * (0.5f + 0.5f * sin_turns(t * 0.4f + (f32)i * 0.3f)));
        break;
    }
    g_dim(1.0f);
}
void tw_sunmoon_lead(const Vis *vis);
void tw_sunmoon_lead(const Vis *vis)
{
    f32 lead_mt = smooth01(vis->algo_t), lead_hit = tw_hit(vis, &sm_h);
    if (lead_mt < 1.0f) sm_lead(vis->algo_prev, 1.0f - lead_mt, vis, lead_hit);
    sm_lead(vis->algo, lead_mt, vis, lead_hit);
}

/* (the TRUCK's eight sounds: every little tune the street knows, up over the shop signs) */
static TwHit gt_h;
static SMALL void gt_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f), cx = 60.0f, cy = 30.0f;
    int i;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    default:
    case 0:                                      /* TRUCK: the horn speaker it plays the tune out of */
        g_line(cx - 22.0f, cy - 6.0f, cx - 22.0f, cy + 6.0f, 1.8f, 1.0f); g_line(cx - 22.0f, cy - 6.0f, cx - 8.0f, cy - 6.0f, 1.6f, 1.0f); g_line(cx - 22.0f, cy + 6.0f, cx - 8.0f, cy + 6.0f, 1.6f, 1.0f);
        g_line(cx - 8.0f, cy - 6.0f, cx + 14.0f, cy - 20.0f - 2.0f * hit, 1.8f, 1.0f); g_line(cx - 8.0f, cy + 6.0f, cx + 14.0f, cy + 20.0f + 2.0f * hit, 1.8f, 1.0f);
        g_ellipse(cx + 14.0f, cy, 5.0f, 20.0f + 2.0f * hit, 1.8f, 1.0f); g_ellipse(cx + 12.0f, cy, 2.0f, 8.0f, 1.0f, 0.6f);
        g_line(cx - 16.0f, cy + 6.0f, cx - 16.0f, cy + 26.0f, 1.6f, 0.9f);
        tw_waves(cx + 18.0f, cy, 0.9f, 1.1f, hit, 4);
        for (i = 0; i < 3; i++) { f32 u = fractf(t * 0.2f + (f32)i * 0.33f); tw_note(cx + 50.0f + 60.0f * u, cy + 8.0f - 10.0f * sin_turns(u * 1.5f), (1.0f - u) * (0.4f + 0.6f * lev + 0.3f * hit)); }
        break;
    case 1:                                      /* BEEPER: a pager on its belt clip, somebody wants you */
        tw_box(cx - 22.0f, cy - 14.0f, 44.0f, 28.0f, 1.8f, 1.0f);
        g_rect(cx - 17.0f, cy - 9.0f, 34.0f, 11.0f, 0.2f + 0.5f * hit); tw_box(cx - 17.0f, cy - 9.0f, 34.0f, 11.0f, 1.0f, 0.9f);
        g_text(cx, cy - 7.5f, ((int)(t * 0.3f) & 1) ? "520" : "0932", 7.0f, 1.1f, 1.0f, 1);
        for (i = 0; i < 3; i++) g_ring(cx - 12.0f + (f32)i * 12.0f, cy + 8.0f, 2.6f, 1.2f, 1.0f);
        g_line(cx - 10.0f, cy - 14.0f, cx - 10.0f, cy - 19.0f, 1.4f, 0.9f); g_line(cx - 10.0f, cy - 19.0f, cx + 10.0f, cy - 19.0f, 1.4f, 0.9f); g_line(cx + 10.0f, cy - 19.0f, cx + 10.0f, cy - 14.0f, 1.4f, 0.9f);
        tw_waves(cx + 24.0f, cy - 14.0f, 0.8f, 1.0f, hit, 3); tw_waves(cx - 24.0f, cy - 14.0f, 0.5f, 0.7f, hit, 3);
        break;
    case 2: {                                    /* BAPU: the ice-cream man's rubber horn, and what he sells */
        f32 sq = 1.0f - 0.35f * hit;
        g_ellipse(cx - 20.0f, cy, 10.0f * sq, 9.0f / sq * 0.9f, 1.8f, 1.0f);
        g_line(cx - 10.0f, cy - 2.5f, cx + 4.0f, cy - 2.5f, 1.4f, 1.0f); g_line(cx - 10.0f, cy + 2.5f, cx + 4.0f, cy + 2.5f, 1.4f, 1.0f);
        g_line(cx + 4.0f, cy - 2.5f, cx + 16.0f, cy - 12.0f, 1.6f, 1.0f); g_line(cx + 4.0f, cy + 2.5f, cx + 16.0f, cy + 12.0f, 1.6f, 1.0f); g_ellipse(cx + 16.0f, cy, 3.0f, 12.0f, 1.6f, 1.0f);
        tw_waves(cx + 20.0f, cy, 0.9f, 1.1f, hit, 3);
        {                                        /* a cone, two scoops */
            f32 ix = cx + 62.0f, iy = cy + 4.0f + 2.0f * sin_turns(t * 0.2f);
            g_line(ix - 8.0f, iy, ix, iy + 22.0f, 1.6f, 1.0f); g_line(ix + 8.0f, iy, ix, iy + 22.0f, 1.6f, 1.0f); g_line(ix - 8.0f, iy, ix + 8.0f, iy, 1.4f, 1.0f);
            g_line(ix - 5.0f, iy + 7.0f, ix + 3.0f, iy + 14.0f, 0.8f, 0.6f); g_line(ix + 5.0f, iy + 7.0f, ix - 3.0f, iy + 14.0f, 0.8f, 0.6f);
            g_arc(ix, iy, 9.0f, 0.5f, 1.0f, 1.8f, 1.0f); g_arc(ix, iy - 9.0f, 6.5f, 0.42f, 1.08f, 1.8f, 1.0f); g_disc(ix, iy - 17.0f, 1.6f, 1.0f);
        }
        break;
    }
    case 3: {                                    /* RINGTONE: the phone everybody had, going off in a pocket */
        f32 sh = 2.5f * hit * sin_turns(t * 6.0f);
        tw_box(cx - 11.0f + sh, cy - 18.0f, 22.0f, 42.0f, 1.8f, 1.0f);
        g_line(cx - 7.0f + sh, cy - 18.0f, cx - 7.0f + sh, cy - 28.0f, 2.2f, 1.0f);
        g_rect(cx - 8.0f + sh, cy - 14.0f, 16.0f, 12.0f, 0.2f + 0.5f * hit); tw_box(cx - 8.0f + sh, cy - 14.0f, 16.0f, 12.0f, 1.0f, 0.9f);
        for (i = 0; i < 12; i++) g_disc(cx - 6.0f + sh + (f32)(i % 3) * 6.0f, cy + 3.0f + (f32)(i / 3) * 5.0f, 1.4f, 0.9f);
        tw_waves(cx + 14.0f, cy - 20.0f, 0.8f, 1.0f, hit, 3); tw_waves(cx - 14.0f, cy - 20.0f, 0.5f, 0.7f, hit, 3);
        for (i = 0; i < 2; i++) { f32 u = fractf(t * 0.25f + 0.5f * (f32)i); tw_note(cx + 30.0f + 30.0f * u, cy - 4.0f - 14.0f * u, (1.0f - u) * (0.4f + 0.6f * hit)); }
        break;
    }
    case 4:                                      /* DOORBELL: the iron gate of an old flat, and a finger on the button */
        tw_box(cx - 24.0f, cy - 22.0f, 34.0f, 48.0f, 1.8f, 1.0f);
        for (i = 1; i < 5; i++) g_line(cx - 24.0f + (f32)i * 6.8f, cy - 22.0f, cx - 24.0f + (f32)i * 6.8f, cy + 26.0f, 1.0f, 0.6f);
        g_line(cx - 24.0f, cy - 6.0f, cx + 10.0f, cy - 6.0f, 1.0f, 0.6f); g_line(cx - 24.0f, cy + 10.0f, cx + 10.0f, cy + 10.0f, 1.0f, 0.6f);
        g_ring(cx + 5.0f, cy + 3.0f, 2.0f, 1.2f, 1.0f);
        tw_box(cx + 18.0f, cy - 8.0f, 12.0f, 18.0f, 1.4f, 1.0f); g_disc(cx + 24.0f, cy + 3.0f, 3.0f - 1.0f * hit, 0.6f + 0.4f * hit); g_glow(cx + 24.0f, cy + 3.0f, 10.0f, 0.6f * hit);
        for (i = 0; i < 3; i++) g_line(cx + 21.0f, cy - 5.0f + (f32)i * 2.0f, cx + 27.0f, cy - 5.0f + (f32)i * 2.0f, 0.8f, 0.7f);
        g_line(cx + 48.0f - 6.0f * hit, cy + 12.0f, cx + 30.0f - 4.0f * hit, cy + 4.0f, 3.0f, 1.0f);                                      /* the finger */
        tw_waves(cx + 24.0f, cy - 10.0f, 0.62f, 0.88f, hit, 3);
        break;
    case 5:                                      /* GAMEBOY: a handheld, the little man on its screen jumping when you play */
        tw_box(cx - 16.0f, cy - 24.0f, 32.0f, 50.0f, 1.8f, 1.0f);
        g_rect(cx - 11.0f, cy - 19.0f, 22.0f, 18.0f, 0.15f); tw_box(cx - 11.0f, cy - 19.0f, 22.0f, 18.0f, 1.0f, 0.9f);
        g_line(cx - 11.0f, cy - 4.0f, cx + 11.0f, cy - 4.0f, 0.8f, 0.8f);
        g_rect(cx - 9.0f + fractf(t * 0.2f) * 14.0f, cy - 8.0f - 8.0f * hit, 3.0f, 4.0f, 1.0f);
        g_rect(cx + 2.0f - fractf(t * 0.3f) * 10.0f + 6.0f, cy - 7.0f, 2.0f, 3.0f, 0.7f);
        g_line(cx - 11.0f, cy + 10.0f, cx - 3.0f, cy + 10.0f, 2.4f, 1.0f); g_line(cx - 7.0f, cy + 6.0f, cx - 7.0f, cy + 14.0f, 2.4f, 1.0f);
        g_disc(cx + 5.0f, cy + 12.0f, 2.4f, 0.6f + 0.4f * hit); g_disc(cx + 11.0f, cy + 8.0f, 2.4f, 1.0f);
        for (i = 0; i < 3; i++) g_line(cx + 4.0f + (f32)i * 3.0f, cy + 21.0f, cx + 6.0f + (f32)i * 3.0f, cy + 18.0f, 0.9f, 0.7f);
        for (i = 0; i < 2; i++) { f32 u = fractf(t * 0.3f + 0.5f * (f32)i); tw_note(cx + 22.0f + 26.0f * u, cy - 14.0f - 8.0f * u, (1.0f - u) * (0.4f + 0.6f * hit)); }
        break;
    case 6: {                                    /* SCOOTER: one going past up the road, somebody on the back */
        f32 x = -30.0f + fractf(t * 0.07f) * 300.0f, y = 204.0f, wr = t * 1.5f;
        g_ring(x - 13.0f, y, 5.5f, 1.6f, 1.0f); g_ring(x + 13.0f, y, 5.5f, 1.6f, 1.0f);
        g_line(x - 13.0f, y, x - 13.0f + 5.0f * cos_turns(wr), y + 5.0f * sin_turns(wr), 0.9f, 0.9f); g_line(x + 13.0f, y, x + 13.0f + 5.0f * cos_turns(wr), y + 5.0f * sin_turns(wr), 0.9f, 0.9f);
        g_line(x - 16.0f, y - 7.0f, x + 4.0f, y - 7.0f, 2.2f, 1.0f); g_line(x + 4.0f, y - 7.0f, x + 4.0f, y - 2.0f, 1.6f, 1.0f); g_line(x + 4.0f, y - 2.0f, x + 10.0f, y - 2.0f, 1.6f, 1.0f); g_line(x + 10.0f, y - 2.0f, x + 15.0f, y - 20.0f, 1.8f, 1.0f); g_line(x + 12.0f, y - 21.0f, x + 19.0f, y - 19.0f, 1.6f, 1.0f);
        g_line(x - 18.0f, y - 7.0f, x - 20.0f, y - 12.0f, 1.4f, 1.0f); g_disc(x + 17.0f, y - 14.0f, 1.6f, 1.0f); g_glow(x + 22.0f, y - 14.0f, 9.0f, 0.5f);
        for (i = 0; i < 2; i++) { f32 px = x - 2.0f - (f32)i * 9.0f; g_line(px, y - 8.0f, px + 2.0f, y - 20.0f, 2.4f, 1.0f); g_disc(px + 3.0f, y - 24.0f, 3.0f, 1.0f); g_arc(px + 3.0f, y - 24.5f, 3.8f, 0.5f, 1.0f, 1.4f, 1.0f); g_line(px + 2.0f, y - 17.0f, px + 11.0f, y - 16.0f - (f32)i * 2.0f, 1.2f, 1.0f); }
        for (i = 0; i < 3; i++) { f32 u = fractf(t * 0.6f + (f32)i * 0.33f); g_ring(x - 24.0f - 14.0f * u, y - 3.0f - 5.0f * u, 1.5f + 3.0f * u, 0.9f, (0.5f + 0.5f * hit) * (1.0f - u)); }
        break;
    }
    case 7: {                                    /* CROSSWALK: the little green man, walking, then running, and the seconds left */
        f32 sp = 1.2f + 3.0f * lev, st = sin_turns(t * sp), mx = cx - 8.0f, my = cy + 10.0f;
        int left = 9 - ((int)(t * 1.0f) % 10);
        char num[2];
        tw_box(cx - 22.0f, cy - 24.0f, 28.0f, 52.0f, 1.8f, 1.0f); g_line(cx - 22.0f, cy + 2.0f, cx + 6.0f, cy + 2.0f, 1.0f, 0.7f);
        num[0] = (char)('0' + left); num[1] = 0;
        g_text(cx - 8.0f, cy - 19.0f, num, 14.0f, 1.6f, 1.0f, 1);
        g_disc(mx + 1.0f, my - 4.0f, 2.4f, 1.0f); g_line(mx, my - 1.0f, mx - 1.0f, my + 6.0f, 2.2f, 1.0f);
        g_line(mx - 1.0f, my + 6.0f, mx - 1.0f + 5.0f * st, my + 14.0f, 1.6f, 1.0f); g_line(mx - 1.0f, my + 6.0f, mx - 1.0f - 5.0f * st, my + 14.0f, 1.6f, 1.0f);
        g_line(mx, my + 1.0f, mx + 4.0f * -st, my + 6.0f, 1.3f, 1.0f); g_line(mx, my + 1.0f, mx + 4.0f * st, my + 6.0f, 1.3f, 1.0f);
        g_glow(mx, my + 5.0f, 14.0f, 0.3f + 0.4f * hit);
        g_line(cx - 8.0f, cy + 28.0f, cx - 8.0f, cy + 40.0f, 2.0f, 0.9f);
        for (i = 0; i < 6; i++) g_rect(cx + 24.0f + (f32)i * 12.0f, cy + 14.0f - (f32)i * 1.5f, 8.0f, 14.0f + (f32)i * 1.0f, (((int)(gt_h.x * 6.0f) == i) ? 0.3f + 0.7f * hit : 0.3f));   /* the zebra stripes */
        break;
    }
    }
    g_dim(1.0f);
}

/* (GREEN ISLAND's eight voices: what is being played out over the water tonight) */
static TwHit gi_h;
static SMALL void gi_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f), cx = 176.0f, cy = 74.0f, bob = 2.0f * sin_turns(t * 0.12f);
    int i;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    default:
    case 0:                                      /* WHISTLE: a bulbul on the wire, and its three notes */
        g_line(120.0f, cy + 14.0f, 240.0f, cy + 8.0f, 1.0f, 0.8f);
        g_ellipse(cx, cy + 3.0f, 9.0f, 7.0f, 1.6f, 1.0f); g_ring(cx + 8.0f, cy - 6.0f - 1.5f * hit, 5.0f, 1.6f, 1.0f);
        g_line(cx + 6.0f, cy - 11.0f - 1.5f * hit, cx + 9.0f, cy - 15.0f - 1.5f * hit, 1.4f, 1.0f);                                         /* the crest */
        g_line(cx + 13.0f, cy - 6.0f - 1.5f * hit, cx + 19.0f, cy - 7.0f - 3.0f * hit, 1.4f, 1.0f); g_line(cx + 13.0f, cy - 5.0f, cx + 18.0f, cy - 3.0f + 2.0f * hit, 1.2f, 1.0f);
        g_disc(cx + 9.0f, cy - 7.0f - 1.5f * hit, 0.9f, 1.0f);
        g_line(cx - 8.0f, cy + 5.0f, cx - 20.0f, cy + 12.0f, 1.8f, 1.0f); g_line(cx - 2.0f, cy + 9.0f, cx - 2.0f, cy + 13.0f, 1.0f, 1.0f); g_line(cx + 3.0f, cy + 9.0f, cx + 3.0f, cy + 13.0f, 1.0f, 1.0f);
        for (i = 0; i < 3; i++) { f32 u = fractf(t * 0.22f + (f32)i * 0.33f); tw_note(cx + 24.0f + 26.0f * u, cy - 12.0f - 22.0f * u + 4.0f * sin_turns(u * 2.0f), (1.0f - u) * (0.4f + 0.6f * hit + 0.3f * lev)); }
        break;
    case 1:                                      /* XIAO: the upright bamboo flute, six holes, a breath going in at the top */
        g_line(cx - 3.0f, cy - 42.0f + bob, cx - 3.0f, cy + 34.0f + bob, 1.4f, 1.0f); g_line(cx + 3.0f, cy - 42.0f + bob, cx + 3.0f, cy + 34.0f + bob, 1.4f, 1.0f);
        g_line(cx - 3.0f, cy - 42.0f + bob, cx + 3.0f, cy - 42.0f + bob, 1.2f, 1.0f); g_line(cx - 3.0f, cy + 34.0f + bob, cx + 3.0f, cy + 34.0f + bob, 1.2f, 1.0f);
        for (i = 0; i < 6; i++) g_disc(cx, cy - 20.0f + (f32)i * 8.0f + bob, 1.4f, ((int)(gi_h.x * 6.0f) >= i) ? 0.3f + 0.7f * hit : 1.0f);
        for (i = 0; i < 4; i++) g_line(cx - 3.5f, cy - 34.0f + (f32)i * 20.0f + bob, cx + 3.5f, cy - 34.0f + (f32)i * 20.0f + bob, 1.6f, 0.8f);
        g_line(cx, cy + 34.0f + bob, cx - 2.0f, cy + 46.0f + bob, 1.0f, 0.8f); g_line(cx - 2.0f, cy + 46.0f + bob, cx + 3.0f, cy + 54.0f + bob, 1.0f, 0.8f);
        for (i = 0; i < 3; i++) { f32 u = fractf(t * 0.3f + (f32)i * 0.33f); g_arc(cx + 10.0f + 20.0f * u, cy - 44.0f - 6.0f * u + bob, 4.0f + 3.0f * u, 0.3f + u, 0.8f + u, 1.0f, (0.3f + 0.7f * hit) * (1.0f - u)); }
        break;
    case 2:                                      /* DIZI: the flute held across, its tassel swinging */
        g_line(cx - 44.0f, cy - 3.0f + bob, cx + 44.0f, cy - 9.0f + bob, 1.4f, 1.0f); g_line(cx - 44.0f, cy + 3.0f + bob, cx + 44.0f, cy - 3.0f + bob, 1.4f, 1.0f);
        g_line(cx - 44.0f, cy - 3.0f + bob, cx - 44.0f, cy + 3.0f + bob, 1.2f, 1.0f); g_line(cx + 44.0f, cy - 9.0f + bob, cx + 44.0f, cy - 3.0f + bob, 1.2f, 1.0f);
        for (i = 0; i < 8; i++) g_disc(cx - 30.0f + (f32)i * 8.5f, cy - 1.0f - (f32)i * 0.58f + bob, 1.3f, (i > 1 && (int)(gi_h.x * 6.0f) + 2 >= i) ? 0.3f + 0.7f * hit : 1.0f);
        g_line(cx - 38.0f, cy - 3.5f + bob, cx - 38.0f, cy + 3.0f + bob, 2.0f, 0.9f); g_line(cx + 36.0f, cy - 8.5f + bob, cx + 36.0f, cy - 2.5f + bob, 2.0f, 0.9f);
        { f32 sw = 5.0f * sin_turns(t * 0.2f) + 5.0f * hit; g_line(cx + 40.0f, cy - 3.0f + bob, cx + 40.0f + sw * 0.4f, cy + 8.0f + bob, 1.0f, 0.9f); for (i = -1; i <= 1; i++) g_line(cx + 40.0f + sw * 0.4f, cy + 8.0f + bob, cx + 40.0f + sw + (f32)i * 2.5f, cy + 22.0f + bob, 1.2f, 1.0f); g_disc(cx + 40.0f + sw * 0.4f, cy + 8.0f + bob, 1.8f, 1.0f); }
        for (i = 0; i < 2; i++) { f32 u = fractf(t * 0.2f + 0.5f * (f32)i); tw_note(cx - 30.0f + 50.0f * u, cy - 16.0f - 14.0f * u, (1.0f - u) * (0.4f + 0.6f * hit)); }
        break;
    case 3: {                                    /* ERHU: two strings, a small drum of a body, the bow between them going across */
        f32 bw = 14.0f * sin_turns(t * (0.25f + 0.5f * lev)) + 6.0f * hit;
        g_line(cx, cy - 44.0f, cx, cy + 22.0f, 2.0f, 1.0f);
        g_arc(cx + 4.0f, cy - 44.0f, 4.0f, 0.5f, 1.0f, 1.6f, 1.0f);
        g_line(cx - 8.0f, cy - 34.0f, cx + 2.0f, cy - 34.0f, 2.2f, 1.0f); g_line(cx - 8.0f, cy - 27.0f, cx + 2.0f, cy - 27.0f, 2.2f, 1.0f);    /* the two pegs */
        g_mode(G_PAINT); g_rect(cx - 9.0f, cy + 20.0f, 18.0f, 14.0f, 0.08f); g_mode(G_MAX);
        tw_box(cx - 9.0f, cy + 20.0f, 18.0f, 14.0f, 1.8f, 1.0f); g_line(cx - 6.0f, cy + 34.0f, cx - 6.0f, cy + 37.0f, 1.2f, 0.9f); g_line(cx + 6.0f, cy + 34.0f, cx + 6.0f, cy + 37.0f, 1.2f, 0.9f);
        g_line(cx + 2.0f, cy - 30.0f, cx + 3.0f + 1.0f * hit * sin_turns(t * 9.0f), cy + 26.0f, 0.9f, 1.0f); g_line(cx + 4.0f, cy - 30.0f, cx + 5.0f - 1.0f * hit * sin_turns(t * 9.0f), cy + 26.0f, 0.9f, 1.0f);
        g_line(cx - 2.0f, cy - 14.0f, cx + 6.0f, cy - 14.0f, 1.2f, 0.9f);
        g_line(cx - 26.0f + bw, cy + 12.0f, cx + 34.0f + bw, cy + 4.0f, 1.2f, 1.0f); g_line(cx - 26.0f + bw, cy + 12.0f, cx - 30.0f + bw, cy + 16.0f, 2.0f, 1.0f);
        break;
    }
    case 4:                                      /* SUONA: the reed horn of every procession, its brass bell wide open */
        g_line(cx - 40.0f, cy - 8.0f + bob, cx + 10.0f, cy + 4.0f + bob, 3.0f, 1.0f);
        g_line(cx - 40.0f, cy - 8.0f + bob, cx - 47.0f, cy - 9.7f + bob, 1.2f, 1.0f); g_ring(cx - 41.0f, cy - 8.2f + bob, 2.6f, 1.2f, 1.0f);
        g_line(cx + 10.0f, cy + 1.0f + bob, cx + 30.0f, cy - 10.0f - 2.0f * hit + bob, 1.8f, 1.0f); g_line(cx + 10.0f, cy + 7.0f + bob, cx + 24.0f, cy + 24.0f + 2.0f * hit + bob, 1.8f, 1.0f);
        g_ellipse(cx + 27.0f, cy + 7.0f + bob, 5.0f, 17.5f + 2.0f * hit, 1.8f, 1.0f);
        g_line(cx - 30.0f, cy - 5.5f + bob, cx - 32.0f, cy + 8.0f + bob, 1.0f, 0.9f); for (i = -1; i <= 1; i++) g_line(cx - 32.0f, cy + 8.0f + bob, cx - 32.0f + (f32)i * 3.0f, cy + 18.0f + bob, 1.2f, 1.0f);
        tw_waves(cx + 32.0f, cy + 7.0f + bob, 0.9f, 1.1f, hit, 4);
        break;
    case 5:                                      /* CONCH: the shell a fisherman blows, the spiral of it */
        for (i = 0; i < 26; i++) {
            f32 f0 = (f32)i / 26.0f, f1 = (f32)(i + 1) / 26.0f, a0 = f0 * 2.6f, a1 = f1 * 2.6f, r0 = 2.0f + 24.0f * f0 * f0, r1 = 2.0f + 24.0f * f1 * f1;
            g_line(cx + cos_turns(a0) * r0, cy + sin_turns(a0) * r0 * 0.8f + bob, cx + cos_turns(a1) * r1, cy + sin_turns(a1) * r1 * 0.8f + bob, 1.2f + 0.8f * f0, 1.0f);
        }
        g_line(cx + 26.0f * cos_turns(0.6f), cy + 20.8f * sin_turns(0.6f) + bob, cx - 44.0f, cy + 12.0f + bob, 1.6f, 1.0f); g_line(cx - 44.0f, cy + 12.0f + bob, cx - 10.0f, cy + 19.0f + bob, 1.6f, 1.0f);
        for (i = 0; i < 5; i++) g_line(cx + cos_turns(0.55f + (f32)i * 0.1f) * 12.0f, cy + sin_turns(0.55f + (f32)i * 0.1f) * 10.0f + bob, cx + cos_turns(0.55f + (f32)i * 0.1f) * 22.0f, cy + sin_turns(0.55f + (f32)i * 0.1f) * 18.0f + bob, 0.9f, 0.6f);
        tw_waves(cx - 46.0f, cy + 12.0f + bob, 0.38f, 0.62f, hit, 4);
        break;
    case 6: {                                    /* FOGHORN: a freighter out past the light, sounding */
        f32 x = cx - 10.0f + 20.0f * sin_turns(t * 0.02f), y = 176.0f;
        g_line(x - 34.0f, y - 6.0f, x - 28.0f, y, 1.6f, 1.0f); g_line(x - 28.0f, y, x + 28.0f, y, 1.6f, 1.0f); g_line(x + 28.0f, y, x + 36.0f, y - 8.0f, 1.6f, 1.0f); g_line(x - 34.0f, y - 6.0f, x + 36.0f, y - 8.0f, 1.2f, 0.9f);
        tw_box(x - 26.0f, y - 18.0f, 14.0f, 12.0f, 1.3f, 1.0f); g_rect(x - 23.0f, y - 15.0f, 3.0f, 3.0f, 0.5f + 0.5f * hit); g_rect(x - 18.0f, y - 15.0f, 3.0f, 3.0f, 0.5f + 0.5f * hit);
        g_line(x - 19.0f, y - 18.0f, x - 19.0f, y - 28.0f, 3.0f, 1.0f);
        for (i = 0; i < 3; i++) tw_box(x - 6.0f + (f32)i * 11.0f, y - 13.0f, 9.0f, 6.0f, 1.0f, 0.8f);
        g_line(x + 30.0f, y - 8.0f, x + 30.0f, y - 20.0f, 1.0f, 0.9f);
        tw_waves(x - 19.0f, y - 30.0f, 0.58f, 0.92f, hit, 5);
        break;
    }
    case 7: {                                    /* RADIO: the mast on the hill, sending */
        f32 x = cx + 10.0f, y = cy + 40.0f;
        g_line(x - 12.0f, y, x, y - 74.0f, 1.4f, 1.0f); g_line(x + 12.0f, y, x, y - 74.0f, 1.4f, 1.0f);
        for (i = 0; i < 6; i++) { f32 f0 = (f32)i / 6.0f, f1 = (f32)(i + 1) / 6.0f; g_line(x - 12.0f * (1.0f - f0), y - 74.0f * f0, x + 12.0f * (1.0f - f1), y - 74.0f * f1, 0.9f, 0.7f); g_line(x + 12.0f * (1.0f - f0), y - 74.0f * f0, x - 12.0f * (1.0f - f1), y - 74.0f * f1, 0.9f, 0.7f); }
        g_disc(x, y - 76.0f, 2.0f, ((int)(t * 1.5f) & 1) ? 1.0f : 0.3f); g_glow(x, y - 76.0f, 10.0f, ((int)(t * 1.5f) & 1) ? 0.5f : 0.0f);
        for (i = 0; i < 4; i++) { f32 u = fractf(t * 0.3f + (f32)i * 0.25f), r = 6.0f + 46.0f * u; g_arc(x, y - 76.0f, r, 0.4f, 0.6f, 1.1f, (0.2f + 0.6f * lev + 0.3f * hit) * (1.0f - u)); g_arc(x, y - 76.0f, r, 0.9f, 1.1f, 1.1f, (0.2f + 0.6f * lev + 0.3f * hit) * (1.0f - u)); }
        break;
    }
    }
    g_dim(1.0f);
}
static void tw_gi_lead_run(const Vis *vis)
{
    f32 lead_mt = smooth01(vis->algo_t), lead_hit = tw_hit(vis, &gi_h);
    if (lead_mt < 1.0f) gi_lead(vis->algo_prev, 1.0f - lead_mt, vis, lead_hit);
    gi_lead(vis->algo, lead_mt, vis, lead_hit);
}

/* TRUCK's eight sounds re-make the same lane: how fast the truck goes, its beacon, the shop signs, who comes out, the dog */
enum { GT_SPEED, GT_BEACON, GT_SIGNS, GT_RUN, GT_DOG, GT_PIX, GT_WOB, GT_NS };
static const f32 GTS[8][GT_NS] = {
    /*              speed beacon signs run   dog   pix   wob */
    /* TRUCK     */ {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* BEEPER    */ {0.7f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* BAPU      */ {0.5f, 0.2f, 0.0f, 0.2f, 1.0f, 0.0f, 0.0f},
    /* RINGTONE  */ {0.8f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    /* DOORBELL  */ {0.3f, 0.0f, 0.2f, 1.0f, 0.0f, 0.0f, 0.0f},
    /* GAMEBOY   */ {1.0f, 0.0f, 0.3f, 0.0f, 0.0f, 4.0f, 0.3f},
    /* SCOOTER   */ {2.6f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},
    /* CROSSWALK */ {0.0f, 0.4f, 0.0f, 0.6f, 0.0f, 0.0f, 0.0f},
};
static f32 gt_st[GT_NS], gt_runt;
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
                n->x = 120.0f; n->y = 124.0f; n->vx = -(36.0f + 30.0f * rng_f(vis->rng)); n->vy = -(10.0f + 60.0f * tw_pf(vis->v[i].pitch)); n->age = 0.0f; n->live = 1;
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
            if (u < 1.0f) g_disc(lerpf(x + 10.0f, 49.0f, u), lerpf(y - 15.0f, 166.0f, u) - 34.0f * u * (1.0f - u), 4.2f, 0.9f);
            else g_line(x, y - 24.0f, x - 6.0f, y - 31.0f + 2.0f * sin_turns(t * 2.0f), 1.4f, 0.95f);
        }
    }
    if (gt_dog >= 0.0f) {
        f32 x = -20.0f + 46.0f * sat(gt_dog * 3.0f) - 60.0f * sat(gt_dog * 3.0f - 2.0f), y = G + 5.0f, st = gt_dog < 0.34f ? sin_turns(t * 3.0f) * 3.0f : 0.0f;
        gt_dog += dt * 0.12f;
        if (gt_dog > 1.0f) gt_dog = -1.0f;
        g_line(x - 6.0f, y - 9.0f, x + 6.0f, y - 9.0f, 4.6f, 0.95f);
        g_line(x - 5.0f, y - 8.0f, x - 5.0f + st, y, 1.4f, 0.95f); g_line(x + 5.0f, y - 8.0f, x + 5.0f - st, y, 1.4f, 0.95f);
        g_disc(x + 9.5f, y - 13.0f, 3.2f, 0.95f); g_line(x + 11.0f, y - 12.0f, x + 15.0f, y - 11.0f, 2.0f, 0.95f);
        g_line(x + 8.0f, y - 15.5f, x + 6.5f, y - 19.0f, 1.4f, 0.95f);
        g_line(x - 7.0f, y - 10.0f, x - 11.0f, y - 15.0f + 2.5f * sin_turns(t * 2.8f), 1.3f, 0.95f);
    }

    /* the truck, facing the way it is going */
    {
        f32 hop = 14.0f * shape;
        g_mode(G_PAINT); g_rect(60.0f + gt_wob * 0.4f, 150.0f + gt_y, 80.0f, 46.0f, 0.1f); g_rect(143.0f + gt_wob * 0.5f, 160.0f + gt_y, 43.0f, 36.0f, 0.1f); g_mode(G_MAX);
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
        g_glow(196.0f + gt_wob * 0.2f, 184.0f + gt_y, 16.0f, 0.5f); g_disc(186.0f + gt_wob * 0.3f, 184.0f + gt_y, 2.4f, 1.0f);
        g_glow(162.0f + gt_wob, 138.0f + gt_y, 12.0f + 16.0f * gt_st[GT_BEACON], minf(1.0f, (0.6f + 0.3f * gt_st[GT_BEACON]) * (0.5f + 0.5f * sin_turns(t * (1.3f + 4.0f * gt_st[GT_BEACON]))))); gt_l(159.0f, 142.0f, 159.0f, 137.0f, 1.2f, 1.0f); gt_l(165.0f, 142.0f, 165.0f, 137.0f, 1.2f, 1.0f); gt_l(159.0f, 137.0f, 165.0f, 137.0f, 1.2f, 1.0f);
        gt_l(118.0f, 150.0f, 118.0f, 142.0f, 1.4f, 1.0f); gt_l(118.0f, 142.0f, 108.0f, 134.0f - 3.0f * lev, 1.4f, 1.0f); gt_l(118.0f, 142.0f, 110.0f, 148.0f + 2.0f * lev, 1.4f, 1.0f); gt_l(108.0f, 134.0f - 3.0f * lev, 110.0f, 148.0f + 2.0f * lev, 1.2f, 1.0f);
        for (i = 0; i < 3; i++) {
            f32 wx = (i == 0 ? 78.0f : i == 1 ? 102.0f : 166.0f), wy = 198.0f + minf(0.0f, gt_hop) * 0.3f;
            g_mode(G_PAINT); g_disc(wx, wy, 11.0f, 0.12f); g_mode(G_MAX);
            g_ring(wx, wy, 11.0f, 2.2f, 1.0f); g_ring(wx, wy, 4.0f, 1.2f, 0.8f);
            for (j = 0; j < 4; j++) { f32 a = gt_wh + (f32)j * 0.25f; g_line(wx + cos_turns(a) * 4.0f, wy + sin_turns(a) * 4.0f, wx + cos_turns(a) * 9.5f, wy + sin_turns(a) * 9.5f, 1.0f, 0.6f); }
        }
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
#define TPF 40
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


/* (REAL TALK's eight kits: what is on the desk, up beside the tower) */
static TwHit tp_h;
static SMALL void tp_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f), cx = 40.0f, cy = 72.0f;
    int i, j;
    if (a <= 0.01f)
        return;
    g_dim(a);
    switch (algo) {
    default:
    case 0: {                                    /* BOOMBAP: sixteen pads, and the one you hit */
        int lit = (int)(tp_h.x * 15.99f);
        tw_box(cx - 30.0f, cy - 36.0f, 60.0f, 72.0f, 1.8f, 1.0f);
        g_rect(cx - 24.0f, cy - 31.0f, 26.0f, 9.0f, 0.25f + 0.4f * hit); tw_box(cx - 24.0f, cy - 31.0f, 26.0f, 9.0f, 1.0f, 0.9f);
        g_ring(cx + 14.0f, cy - 26.0f, 5.0f, 1.3f, 1.0f); g_line(cx + 14.0f, cy - 26.0f, cx + 14.0f + 4.0f * cos_turns(t * 0.05f), cy - 26.0f + 4.0f * sin_turns(t * 0.05f), 1.0f, 1.0f);
        for (j = 0; j < 4; j++)
            for (i = 0; i < 4; i++) {
                f32 x = cx - 25.0f + (f32)i * 13.0f, y = cy - 16.0f + (f32)j * 13.0f, on = ((3 - j) * 4 + i == lit) ? hit : 0.0f;
                g_rect(x, y, 10.5f, 10.5f, 0.12f + 0.85f * on); tw_box(x, y, 10.5f, 10.5f, 1.1f, 0.9f);
                if (on > 0.1f) g_glow(x + 5.0f, y + 5.0f, 12.0f, 0.5f * on);
            }
        break;
    }
    case 1: {                                    /* DUSTY: headphones left on the shelf, the dust falling through the light */
        f32 sq = 1.0f + 0.08f * hit;
        g_arc(cx, cy - 6.0f, 22.0f * sq, 0.5f, 1.0f, 2.4f, 1.0f); g_arc(cx, cy - 6.0f, 18.0f * sq, 0.5f, 1.0f, 1.0f, 0.6f);
        for (i = -1; i <= 1; i += 2) {
            f32 x = cx + (f32)i * 22.0f * sq;
            g_line(x, cy - 6.0f, x, cy + 4.0f, 2.0f, 1.0f);
            g_mode(G_PAINT); g_ellipse(x, cy + 14.0f, 7.0f, 11.0f, 0.0f, 0.1f); g_mode(G_MAX);
            g_ellipse(x, cy + 14.0f, 7.0f, 11.0f, 1.8f, 1.0f); g_ellipse(x - (f32)i * 2.0f, cy + 14.0f, 3.0f, 7.0f, 1.0f, 0.6f);
            tw_waves(x - (f32)i * 6.0f, cy + 14.0f, i < 0 ? 0.9f : 0.4f, i < 0 ? 1.1f : 0.6f, hit, 2);
        }
        g_line(cx + 22.0f * sq, cy + 25.0f, cx + 18.0f, cy + 40.0f, 1.0f, 0.8f); g_line(cx + 18.0f, cy + 40.0f, cx + 26.0f, cy + 52.0f, 1.0f, 0.8f);
        for (i = 0; i < 14; i++) { f32 h = twh(2300U + (uint32_t)i), u = fractf(t * (0.03f + 0.03f * h) + h); g_disc(cx - 34.0f + 70.0f * twh(2350U + (uint32_t)i) + 4.0f * sin_turns(u * 2.0f + h), cy - 50.0f + 100.0f * u, 0.7f + 0.6f * h, (0.3f + 0.5f * h) * sin_turns(u * 0.5f)); }
        break;
    }
    case 2: {                                    /* DIGGA: a crate of records, and the one being pulled */
        f32 up = 10.0f + 4.0f * sin_turns(t * 0.12f) + 12.0f * hit;
        int pick = (int)(tp_h.x * 6.99f);
        for (i = 0; i < 7; i++) {
            f32 x = cx - 24.0f + (f32)i * 7.0f, lift = (i == pick) ? up : 2.0f * twh(2400U + (uint32_t)i);
            g_mode(G_PAINT); g_rect(x, cy - 16.0f - lift, 7.0f, 40.0f, 0.06f); g_mode(G_MAX);
            tw_box(x, cy - 16.0f - lift, 7.0f, 40.0f, 1.1f, i == pick ? 1.0f : 0.7f);
            if (i == pick) { g_arc(x + 3.5f, cy - 16.0f - lift, 9.0f, 0.5f, 1.0f, 1.4f, 1.0f); g_arc(x + 3.5f, cy - 16.0f - lift, 3.0f, 0.5f, 1.0f, 1.0f, 0.8f); }
        }
        g_mode(G_PAINT); g_rect(cx - 30.0f, cy + 4.0f, 62.0f, 30.0f, 0.05f); g_mode(G_MAX);
        tw_box(cx - 30.0f, cy + 4.0f, 62.0f, 30.0f, 1.8f, 1.0f);
        g_line(cx - 30.0f, cy + 14.0f, cx + 32.0f, cy + 14.0f, 1.0f, 0.7f); g_line(cx - 30.0f, cy + 24.0f, cx + 32.0f, cy + 24.0f, 1.0f, 0.7f);
        g_rect(cx - 8.0f, cy + 7.0f, 18.0f, 4.5f, 0.0f); tw_box(cx - 8.0f, cy + 7.0f, 18.0f, 4.5f, 1.0f, 0.9f);                                  /* the hand hole */
        break;
    }
    case 3:                                      /* HAZE: the smoke off a stick of incense, curling up past the tower */
        g_line(cx, cy + 40.0f, cx + 3.0f, cy + 12.0f, 1.2f, 1.0f); g_disc(cx + 3.0f, cy + 11.0f, 1.6f, 0.7f + 0.3f * hit); g_glow(cx + 3.0f, cy + 11.0f, 8.0f, 0.4f + 0.4f * hit);
        g_arc(cx, cy + 40.0f, 9.0f, 0.0f, 0.5f, 1.6f, 1.0f); g_line(cx - 9.0f, cy + 40.0f, cx + 9.0f, cy + 40.0f, 1.4f, 1.0f);
        for (j = 0; j < 3; j++) {
            f32 q[26];
            for (i = 0; i < 13; i++) { f32 f = (f32)i / 12.0f; q[i * 2] = cx + 3.0f + (8.0f + 22.0f * f) * f * sin_turns(f * 1.3f - t * 0.11f + (f32)j * 0.31f) + (f32)(j - 1) * 6.0f * f; q[i * 2 + 1] = cy + 9.0f - f * (70.0f + 10.0f * hit); }
            g_poly(q, 13, 0, 1.2f, 0.7f - 0.15f * (f32)j);
        }
        for (i = 0; i < 4; i++) { f32 u = fractf(t * 0.02f + (f32)i * 0.25f); g_line(-30.0f + 300.0f * u, 96.0f + (f32)i * 22.0f, 30.0f + 300.0f * u, 96.0f + (f32)i * 22.0f, 9.0f, 0.06f + 0.05f * lev); }
        break;
    case 4: {                                    /* VINYL: the deck, the platter turning, the arm riding in */
        f32 rot = t * 0.55f, px = cx - 4.0f, py = cy + 2.0f;
        tw_box(cx - 34.0f, cy - 28.0f, 70.0f, 58.0f, 1.8f, 1.0f);
        g_mode(G_PAINT); g_disc(px, py, 23.0f, 0.07f); g_mode(G_MAX);
        g_ring(px, py, 23.0f, 1.6f, 1.0f); g_ring(px, py, 17.0f, 0.8f, 0.45f); g_ring(px, py, 12.0f, 0.8f, 0.45f); g_ring(px, py, 7.0f, 1.2f, 0.9f); g_disc(px, py, 1.2f, 1.0f);
        g_line(px + 7.0f * cos_turns(rot), py + 7.0f * sin_turns(rot), px + 4.0f * cos_turns(rot), py + 4.0f * sin_turns(rot), 1.2f, 1.0f);
        g_arc(px, py, 20.0f, rot, rot + 0.12f, 1.0f, 0.8f); g_arc(px, py, 14.5f, rot + 0.5f, rot + 0.6f, 1.0f, 0.7f);
        g_ring(cx + 28.0f, cy - 20.0f, 4.0f, 1.4f, 1.0f);
        g_line(cx + 28.0f, cy - 20.0f, cx + 22.0f - 3.0f * lev, cy + 10.0f, 1.8f, 1.0f); g_line(cx + 22.0f - 3.0f * lev, cy + 10.0f, cx + 15.0f - 3.0f * lev, cy + 14.0f + 1.5f * hit, 2.6f, 1.0f);
        g_rect(cx + 24.0f, cy + 20.0f, 7.0f, 5.0f, 0.5f + 0.5f * hit); g_ring(cx - 28.0f, cy + 24.0f, 2.2f, 1.0f, 0.9f);
        break;
    }
    case 5: {                                    /* TAPE: a cassette, both reels going, the tape between them */
        f32 rot = t * 0.3f + 0.2f * lev;
        tw_box(cx - 34.0f, cy - 22.0f, 68.0f, 44.0f, 1.8f, 1.0f);
        tw_box(cx - 28.0f, cy - 16.0f, 56.0f, 24.0f, 1.0f, 0.8f);
        for (i = -1; i <= 1; i += 2) {
            f32 x = cx + (f32)i * 14.0f, r = 7.5f + (f32)i * 1.5f * sin_turns(t * 0.01f);
            g_ring(x, cy - 4.0f, r, 1.4f, 1.0f); g_ring(x, cy - 4.0f, 3.0f, 1.2f, 1.0f);
            for (j = 0; j < 3; j++) g_line(x + 3.0f * cos_turns(rot + (f32)j / 3.0f), cy - 4.0f + 3.0f * sin_turns(rot + (f32)j / 3.0f), x + 5.5f * cos_turns(rot + (f32)j / 3.0f), cy - 4.0f + 5.5f * sin_turns(rot + (f32)j / 3.0f), 1.2f, 1.0f);
        }
        g_line(cx - 6.0f, cy - 4.0f, cx + 6.0f, cy - 4.0f, 1.0f, 0.5f);
        g_line(cx - 24.0f, cy + 22.0f, cx - 18.0f, cy + 12.0f, 1.3f, 1.0f); g_line(cx - 18.0f, cy + 12.0f, cx + 18.0f, cy + 12.0f, 1.3f, 1.0f); g_line(cx + 18.0f, cy + 12.0f, cx + 24.0f, cy + 22.0f, 1.3f, 1.0f);
        for (i = 0; i < 4; i++) g_disc(cx - 12.0f + (f32)i * 8.0f, cy + 17.0f, 1.2f, 0.5f + 0.5f * hit);
        g_text(cx, cy - 34.0f, "SIDE A", 6.0f, 1.0f, 0.8f, 1);
        break;
    }
    case 6:                                      /* CRATE: milk crates of records, stacked as high as they will go */
        for (j = 0; j < 3; j++) {
            f32 x = cx - 26.0f + (j == 1 ? 5.0f : 0.0f) + 1.5f * hit * sin_turns(t * 1.3f + (f32)j) * (f32)(2 - j), y = cy + 14.0f - (f32)j * 28.0f;
            for (i = 0; i < 8; i++) g_line(x + 3.0f + (f32)i * 6.0f, y - 6.0f - 3.0f * twh(2500U + (uint32_t)(i + j * 8)), x + 3.0f + (f32)i * 6.0f, y + 2.0f, 2.4f, 0.55f + 0.45f * twh(2550U + (uint32_t)(i + j * 8)));
            g_mode(G_PAINT); g_rect(x, y, 52.0f, 24.0f, 0.05f); g_mode(G_MAX);
            tw_box(x, y, 52.0f, 24.0f, 1.8f, 1.0f);
            for (i = 1; i < 6; i++) g_line(x + (f32)i * 8.7f, y + 4.0f, x + (f32)i * 8.7f, y + 20.0f, 1.0f, 0.6f);
            g_line(x + 3.0f, y + 12.0f, x + 49.0f, y + 12.0f, 1.0f, 0.6f);
        }
        break;
    case 7: {                                    /* BAP: the boombox on the shoulder of the city, cones out with every hit */
        f32 pump = 2.5f * hit + 1.0f * lev;
        tw_box(cx - 34.0f, cy - 16.0f, 68.0f, 40.0f, 1.8f, 1.0f);
        g_arc(cx, cy - 16.0f, 20.0f, 0.5f, 1.0f, 1.8f, 1.0f);
        for (i = -1; i <= 1; i += 2) {
            g_ring(cx + (f32)i * 20.0f, cy + 6.0f, 10.0f + pump, 1.8f, 1.0f); g_ring(cx + (f32)i * 20.0f, cy + 6.0f, 5.0f + pump * 0.6f, 1.2f, 0.8f); g_disc(cx + (f32)i * 20.0f, cy + 6.0f, 2.0f, 1.0f);
            tw_waves(cx + (f32)i * 34.0f, cy + 6.0f, i > 0 ? 0.9f : 0.4f, i > 0 ? 1.1f : 0.6f, hit, 3);
        }
        tw_box(cx - 8.0f, cy - 2.0f, 16.0f, 10.0f, 1.0f, 0.9f); g_ring(cx - 4.0f, cy + 3.0f, 2.0f, 0.9f, 0.9f); g_ring(cx + 4.0f, cy + 3.0f, 2.0f, 0.9f, 0.9f);
        for (i = 0; i < 6; i++) g_rect(cx - 11.0f + (f32)i * 4.0f, cy - 12.0f - 5.0f * twh(2600U + (uint32_t)i + (uint32_t)(t * 8.0f)) * (0.2f + lev + hit) + 5.0f, 2.6f, 2.0f + 5.0f * twh(2600U + (uint32_t)i + (uint32_t)(t * 8.0f)) * (0.2f + lev + hit), 0.9f);
        g_line(cx + 30.0f, cy - 16.0f, cx + 40.0f, cy - 40.0f, 1.0f, 0.9f);
        break;
    }
    }
    g_dim(1.0f);
}

/* REAL TALK's eight kits re-make the same skyline: where our seal hangs and how big, how the tiers stack, haze, city lights, wear */
enum { TP_SX, TP_SY, TP_SR, TP_SCALE, TP_STACK, TP_CLOUD, TP_CITY, TP_DIRT, TP_WOW, TP_STARS, TP_NS };
static const f32 TPS[8][TP_NS] = {
    /*            sx      sy     sr    scale stack cloud city  dirt  wow   stars */
    /* BOOMBAP */ {192.0f, 56.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f},
    /* DUSTY   */ {186.0f, 62.0f, 0.9f, 1.0f, 1.0f, 0.0f, 0.0f, 0.45f, 0.0f, 0.5f},
    /* DIGGA   */ {104.0f, 98.0f, 2.3f, 1.0f, 1.0f, 0.0f, 0.2f, 0.0f, 0.0f, 1.3f},
    /* HAZE    */ {196.0f, 74.0f, 0.85f, 1.08f, 1.0f, 4.0f, 0.0f, 0.05f, 0.0f, 0.3f},
    /* VINYL   */ {178.0f, 70.0f, 1.45f, 0.96f, 1.0f, 0.0f, 0.4f, 0.2f, 0.0f, 0.8f},
    /* TAPE    */ {190.0f, 58.0f, 1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.15f, 1.0f, 0.8f},
    /* CRATE   */ {204.0f, 44.0f, 0.7f, 0.95f, 0.9f, 0.0f, 1.0f, 0.0f, 0.0f, 1.0f},
    /* BAP     */ {192.0f, 52.0f, 0.9f, 0.86f, 1.38f, 0.0f, 0.3f, 0.0f, 0.0f, 1.2f},
};
static f32 tp_st[TP_NS];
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
    g_arc(30.0f, 250.0f, 90.0f, 0.55f, 0.95f, 1.0f, 0.25f); g_arc(200.0f, 262.0f, 84.0f, 0.55f, 0.95f, 1.0f, 0.25f);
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
            for (i = 1; i < 9; i++) if (TIER[i] == k) g = tp_gl[i];
            p[0] = cx - wb + jx; p[1] = yb; p[2] = cx + wb + jx; p[3] = yb; p[4] = cx + wt + jx; p[5] = yb - 13.0f * S - pop * 0.3f; p[6] = cx - wt + jx; p[7] = yb - 13.0f * S - pop * 0.3f;
            g_mode(G_PAINT); g_fill(p, 4, 0.05f + 0.85f * g); g_mode(G_MAX);
            g_poly(p, 4, 1, lw, 1.0f);
            g_line(cx - wt + jx, p[5], cx - wt - 3.0f * S + jx, p[5] - 2.5f * S, 1.0f, 0.9f); g_line(cx + wt + jx, p[5], cx + wt + 3.0f * S + jx, p[5] - 2.5f * S, 1.0f, 0.9f);
            g_disc(cx + jx, yb - 6.5f * S, 1.3f * S, g > 0.3f ? 0.0f : 0.7f);
            if (g > 0.05f) g_glow(cx, yb - 6.5f * S, 30.0f * S, 0.35f * g);
        }
        {
            f32 yt = y - (34.0f + 112.0f * tp_st[TP_STACK]) * S + tp_bob * 0.7f, tip;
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
        }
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

/* (HSINCHU's eight kits: what the fab is doing to the wafer, in the corner of the window) */
static TwHit hs_h;
static SMALL void hs_lead(int algo, f32 a, const Vis *vis, f32 hit)
{
    f32 t = vis->t, lev = sat(vis->level * 3.0f), cx = 30.0f, cy = 30.0f, wx = 122.0f, wy = 128.0f;
    int i, j;
    if (a <= 0.01f)
        return;
    g_dim(a);
    g_mode(G_PAINT); g_disc(cx, cy, 30.0f, 0.02f); g_mode(G_MAX);
    switch (algo) {
    default:
    case 0:                                      /* CHIP: the finished thing, legs and all, its mark in one corner */
        g_mode(G_PAINT); g_rect(cx - 15.0f, cy - 15.0f, 30.0f, 30.0f, 0.1f + 0.3f * hit); g_mode(G_MAX);
        tw_box(cx - 15.0f, cy - 15.0f, 30.0f, 30.0f, 1.8f, 1.0f);
        for (i = 0; i < 5; i++) {
            f32 o = -12.0f + (f32)i * 6.0f, lit = ((int)(hs_h.x * 4.99f) == i) ? hit : 0.0f;
            g_line(cx + o, cy - 15.0f, cx + o, cy - 22.0f - 3.0f * lit, 1.6f, 1.0f); g_line(cx + o, cy + 15.0f, cx + o, cy + 22.0f + 3.0f * lit, 1.6f, 1.0f);
            g_line(cx - 15.0f, cy + o, cx - 22.0f - 3.0f * lit, cy + o, 1.6f, 1.0f); g_line(cx + 15.0f, cy + o, cx + 22.0f + 3.0f * lit, cy + o, 1.6f, 1.0f);
        }
        g_ring(cx - 9.0f, cy - 9.0f, 2.2f, 1.0f, 1.0f); tw_box(cx - 6.0f, cy - 4.0f, 14.0f, 12.0f, 0.9f, 0.6f);
        break;
    case 1: {                                    /* CLEAN: somebody in a bunny suit, only the eyes showing, waving */
        f32 wv = 0.06f * sin_turns(t * 0.6f) + 0.1f * hit;
        g_mode(G_PAINT); g_ellipse(cx, cy - 8.0f, 11.0f, 12.0f, 0.0f, 0.08f); g_mode(G_MAX);
        g_ellipse(cx, cy - 8.0f, 11.0f, 12.0f, 1.8f, 1.0f);
        tw_box(cx - 7.0f, cy - 12.0f, 14.0f, 6.0f, 1.2f, 1.0f); g_disc(cx - 3.0f, cy - 9.0f, 1.2f, 1.0f); g_disc(cx + 3.0f, cy - 9.0f, 1.2f, 1.0f);
        g_line(cx - 11.0f, cy + 4.0f, cx - 14.0f, cy + 26.0f, 1.8f, 1.0f); g_line(cx + 11.0f, cy + 4.0f, cx + 14.0f, cy + 26.0f, 1.8f, 1.0f); g_line(cx - 14.0f, cy + 26.0f, cx + 14.0f, cy + 26.0f, 1.4f, 1.0f);
        g_line(cx, cy + 5.0f, cx, cy + 24.0f, 1.0f, 0.6f);
        g_line(cx - 11.0f, cy + 6.0f, cx - 19.0f, cy + 18.0f, 2.2f, 1.0f);
        g_line(cx + 11.0f, cy + 6.0f, cx + 11.0f + cos_turns(-0.12f - wv) * 14.0f, cy + 6.0f + sin_turns(-0.12f - wv) * 14.0f, 2.2f, 1.0f); g_disc(cx + 11.0f + cos_turns(-0.12f - wv) * 16.0f, cy + 6.0f + sin_turns(-0.12f - wv) * 16.0f, 2.6f, 1.0f);
        for (i = 0; i < 6; i++) { f32 u = fractf(t * 0.4f + (f32)i * 0.17f); g_line(8.0f + (f32)i * 9.0f, 2.0f + 50.0f * u, 8.0f + (f32)i * 9.0f, 7.0f + 50.0f * u, 0.9f, 0.4f * (1.0f - u)); }   /* the air coming down */
        break;
    }
    case 2:                                      /* WAFER: the box they travel in, a stack of them on edge inside */
        tw_box(cx - 20.0f, cy - 14.0f, 40.0f, 34.0f, 1.8f, 1.0f);
        g_line(cx - 20.0f, cy - 14.0f, cx - 12.0f, cy - 22.0f, 1.6f, 1.0f); g_line(cx + 20.0f, cy - 14.0f, cx + 12.0f, cy - 22.0f, 1.6f, 1.0f); g_line(cx - 12.0f, cy - 22.0f, cx + 12.0f, cy - 22.0f, 1.6f, 1.0f);
        g_arc(cx, cy - 22.0f, 6.0f, 0.5f, 1.0f, 1.4f, 1.0f);
        for (i = 0; i < 8; i++) g_line(cx - 15.0f, cy - 9.0f + (f32)i * 3.6f, cx + 15.0f, cy - 9.0f + (f32)i * 3.6f, 1.4f, ((int)(hs_h.x * 7.99f) == i) ? 0.4f + 0.6f * hit : 0.6f);
        g_ring(cx + 15.0f, cy + 16.0f, 1.5f, 0.9f, 0.5f + 0.5f * hit);
        break;
    case 3: {                                    /* LASER: the beam writing across the wafer, a spark where it lands */
        f32 u = fractf(t * 0.18f), tx = wx - 60.0f + 120.0f * (0.5f + 0.5f * sin_turns(u)), ty = wy - 40.0f + 80.0f * u;
        tw_box(cx - 16.0f, cy - 10.0f, 26.0f, 16.0f, 1.8f, 1.0f); g_line(cx + 10.0f, cy - 4.0f, cx + 18.0f, cy - 4.0f, 3.0f, 1.0f); g_line(cx + 10.0f, cy + 2.0f, cx + 18.0f, cy + 2.0f, 3.0f, 1.0f);
        g_disc(cx - 10.0f, cy - 5.0f, 1.4f, 0.5f + 0.5f * hit);
        g_line(cx + 18.0f, cy - 1.0f, tx, ty, 1.2f + 1.0f * hit, 0.9f); g_line(cx + 18.0f, cy - 1.0f, tx, ty, 4.0f, 0.15f + 0.2f * hit);
        g_glow(tx, ty, 10.0f + 8.0f * hit, 0.7f); g_disc(tx, ty, 1.8f, 1.0f);
        for (i = 0; i < 6; i++) { f32 an = (f32)i / 6.0f + t * 0.7f; g_line(tx + cos_turns(an) * 3.0f, ty + sin_turns(an) * 3.0f, tx + cos_turns(an) * (7.0f + 6.0f * hit), ty + sin_turns(an) * (7.0f + 6.0f * hit), 0.9f, 0.8f); }
        break;
    }
    case 4:                                      /* ETCH: the plasma over the wafer, and the lines it leaves */
        g_arc(wx, wy - 26.0f, 60.0f, 0.6f, 0.9f, 2.0f, 0.5f + 0.3f * hit);
        for (i = 0; i < 16; i++) { f32 h = twh(2700U + (uint32_t)i), u = fractf(t * (0.5f + 0.4f * h) + h); g_line(wx - 50.0f + 100.0f * twh(2750U + (uint32_t)i), wy - 80.0f + 34.0f * u, wx - 50.0f + 100.0f * twh(2750U + (uint32_t)i), wy - 74.0f + 34.0f * u, 1.0f, (0.4f + 0.5f * hit) * (1.0f - u)); }
        tw_box(cx - 18.0f, cy - 16.0f, 36.0f, 32.0f, 1.6f, 1.0f);
        for (j = 0; j < 4; j++) {
            f32 y = cy - 10.0f + (f32)j * 7.0f, len = 28.0f * sat(fractf(t * 0.1f) * 4.0f - (f32)j);
            if (len > 0.5f) { g_line(cx - 14.0f, y, cx - 14.0f + len, y, 1.4f, 1.0f); if (j & 1) g_line(cx - 14.0f + len * 0.5f, y, cx - 14.0f + len * 0.5f, y - 7.0f, 1.2f, 1.0f); }
        }
        break;
    case 5: {                                    /* DEFECT: the glass over one bad die, and the bug in it */
        f32 mx = cx + 4.0f * sin_turns(t * 0.1f), my = cy - 2.0f + 3.0f * sin_turns(t * 0.13f), sc = 1.0f + 0.25f * hit;
        g_ring(mx, my, 16.0f, 2.2f, 1.0f); g_arc(mx, my, 12.0f, 0.55f, 0.72f, 1.0f, 0.6f);
        g_line(mx + 11.5f, my + 11.5f, mx + 24.0f, my + 24.0f, 3.6f, 1.0f);
        g_ellipse(mx, my + 1.0f, 4.0f * sc, 6.0f * sc, 1.6f, 1.0f); g_disc(mx, my - 6.5f * sc, 2.4f * sc, 1.0f);
        for (i = -1; i <= 1; i++) { g_line(mx - 4.0f * sc, my + 1.0f + (f32)i * 3.5f, mx - 9.0f * sc, my + (f32)i * 5.5f + sin_turns(t * 2.0f + (f32)i), 1.0f, 1.0f); g_line(mx + 4.0f * sc, my + 1.0f + (f32)i * 3.5f, mx + 9.0f * sc, my + (f32)i * 5.5f - sin_turns(t * 2.0f + (f32)i), 1.0f, 1.0f); }
        g_line(mx - 1.5f, my - 8.5f * sc, mx - 4.0f, my - 12.0f * sc, 0.9f, 1.0f); g_line(mx + 1.5f, my - 8.5f * sc, mx + 4.0f, my - 12.0f * sc, 0.9f, 1.0f);
        break;
    }
    case 6:                                      /* PROBE: the needles coming down on the pads, one touch a note */
        tw_box(cx - 22.0f, cy - 22.0f, 44.0f, 10.0f, 1.8f, 1.0f);
        for (i = 0; i < 6; i++) {
            f32 x = cx - 17.5f + (f32)i * 7.0f, dn = ((int)(hs_h.x * 5.99f) == i) ? hit : 0.0f, tip = cy + 8.0f + 12.0f * dn;
            g_line(x, cy - 12.0f, x + 2.0f, tip - 6.0f, 1.2f, 1.0f); g_line(x + 2.0f, tip - 6.0f, x, tip, 1.0f, 1.0f);
            tw_box(x - 2.5f, cy + 22.0f, 5.0f, 4.0f, 1.0f, 0.8f);
            if (dn > 0.3f) { g_glow(x, cy + 21.0f, 8.0f, dn); g_line(x - 4.0f, cy + 19.0f, x + 4.0f, cy + 19.0f, 1.0f, dn); }
        }
        g_line(cx - 24.0f, cy + 27.0f, cx + 24.0f, cy + 27.0f, 1.4f, 0.9f);
        break;
    case 7: {                                    /* WIND: the wind Hsinchu is named for, and a paper pinwheel turned by it */
        f32 rot = t * (0.3f + 1.2f * lev + 0.6f * hit);
        g_line(cx, cy, cx - 4.0f, cy + 34.0f, 1.8f, 1.0f);
        for (i = 0; i < 4; i++) {
            f32 an = rot + (f32)i * 0.25f, q[6];
            q[0] = cx; q[1] = cy; q[2] = cx + cos_turns(an) * 20.0f; q[3] = cy + sin_turns(an) * 20.0f; q[4] = cx + cos_turns(an + 0.125f) * 11.0f; q[5] = cy + sin_turns(an + 0.125f) * 11.0f;
            g_mode(G_PAINT); g_fill(q, 3, 0.15f); g_mode(G_MAX);
            g_poly(q, 3, 1, 1.4f, 1.0f);
        }
        g_disc(cx, cy, 2.2f, 1.0f);
        for (i = 0; i < 5; i++) { f32 h = twh(2800U + (uint32_t)i), u = fractf(t * (0.25f + 0.2f * h) + h); g_line(-20.0f + 280.0f * u, 6.0f + (f32)i * 12.0f + 44.0f * (f32)(i > 2) * 4.0f, 10.0f + 280.0f * u, 6.0f + (f32)i * 12.0f + 44.0f * (f32)(i > 2) * 4.0f, 1.0f, 0.5f * sin_turns(u * 0.5f)); }
        break;
    }
    }
    g_dim(1.0f);
}
static void tw_hs_lead_run(const Vis *vis)
{
    f32 lead_mt = smooth01(vis->algo_t), lead_hit = tw_hit(vis, &hs_h);
    if (lead_mt < 1.0f) hs_lead(vis->algo_prev, 1.0f - lead_mt, vis, lead_hit);
    hs_lead(vis->algo, lead_mt, vis, lead_hit);
}
