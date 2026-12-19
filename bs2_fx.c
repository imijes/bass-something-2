/* The FX bus: one of each effect, shared by every instrument, as a mixer's aux sends into one rack (one room, so its
 * memory once). An instrument sends into an effect after its own level (a post-fader send: fx_room_send) and wakes the
 * bus while it plays (fx_wake); fx_take is the effects' returns, a sample at a time, on the master after the
 * instruments. Each instrument's send shows as its own mod; the effect behind it is the one here. Today: the room, and
 * the Space Echo (bs2_se.c). The bus runs a block late, on the second core when there is one (fx_job, beside the
 * RMI's block): see fxq. */
#include <stdint.h>
#include "plat.h"
/* (the fast maths the RAM code uses, made always inline here: else -O2 may leave one in the flash, out of the RAM
 * code's reach) */
#define FM_AI static inline __attribute__((always_inline))
FM_AI float fm_fabsf(float x);
FM_AI float fm_maxf(float a, float b);
FM_AI float fm_clampf(float x, float lo, float hi);
FM_AI float fm_flush(float x);
FM_AI float fm_floorf(float x);
FM_AI float fm_exp2_nf(int32_t n, float f);
FM_AI float fm_exp2f(float x);
FM_AI float fm_expf(float x);
FM_AI float fm_tanhf(float x);
#include "fastmath.h"
#include "app.h"
#include "bs2_fx.h"
#include "bs2_prof.h"
#ifdef PLAT_HOST
#define FX_HOT
#else
#define FX_HOT __attribute__((section(".c1_text")))   /* (RAM, as the organ's: off the shared cache's misses; it calls
                                              * only what is inlined into it) */
#endif
#define FX_IN static inline __attribute__((always_inline))
#include "bs2_se.c"                          /* the Space Echo */

/* The reverb, every instrument's (MIX REVERB): one engine, its type a layout of it. Two to four allpasses smear the
 * input, then four delay lines fed back through a Hadamard mix, each with its walls' low pass; their sum is its sound.
 * ROOM: a drum's tail is mostly the space it was played in, and a resonator ringing on sounds a synth's: so the voices'
 * modes ring short and a small room (23..41 ms lines) makes the tail. PLATE: brighter, denser, two lines slowly
 * swept; HALL: longer lines (its SIZE their share), a wider sweep; both after a pre-delay. CHAMBER: a darker room with
 * its early reflections (the diffused input) out too. GATED: a dense short space held long, its tail cut by a gate
 * each hit opens for its LENGTH. The types share one buffer, each laid out to fill it; a change of type clears it, on
 * the bus's own core (fx_job), never under the reader's feet */
#define FX_NRL 4u                            /* the delay lines */
#define FX_NAP 4u                            /* the allpasses smearing the hit (four: two left a tin can's ring) */
#define FX_BUF 3302u                         /* (at half the rate: each ring (FX_RL + 1) / 2, odd; the longest type's sum) */
#define FX_HL(l) (((l) + 1u) / 2u | 1u)      /* a ring's length at the room's half rate */
static const uint16_t FX_RL[NRV][FX_NRL + FX_NAP] = {   /* lines, allpasses; each type's within FX_BUF */
    {1031, 1327, 1523, 1801, 142, 107, 379, 277},   /* ROOM (as it was) */
    {1117, 1301, 1559, 1747, 211, 157, 293, 199},   /* PLATE */
    {1259, 1451, 1621, 1831, 97, 113, 131, 79},     /* HALL */
    {1201, 1409, 1597, 1789, 113, 79, 197, 191},    /* CHAMBER */
    {557, 683, 797, 911, 127, 97, 233, 181}};       /* GATED */
typedef struct {
    uint16_t at, len, i;                     /* a ring in fx_room.buf: where it starts, its length, its place */
} fx_ring_t;
static struct {
    float buf[FX_BUF];
    fx_ring_t ring[FX_NRL + FX_NAP];
    float in, lp[FX_NRL], g[FX_NRL];         /* the input's filter, the walls', each line's feedback for its time */
    fx_rv_t c;                               /* as set (fx_room_cfg) */
    uint32_t type;                           /* the type laid out (fx_room_lay); the size it has */
    float size_at, rt_at;
    uint32_t idle;                           /* the bus asleep after this long unwoken (its tails out): twice its time */
    float mph;                               /* the sweep's phase (0..1) */
    uint32_t odd;                            /* (the room at half the rate: a pair's first sample kept, the output held) */
    float x0, y0;
    float gate, gs;                          /* the gate: its gain, the input's slow level */
    uint32_t ghold;                          /* its hold left, samples */
    uint32_t pre_i;                          /* the pre-delay's place */
} fx_room PLAT_POOL;
static int16_t fx_pre[FX_PRE_N / 2u] PLAT_POOL;   /* the pre-delay (64 units a step: 90 dB under the sends' full scale) */

#define FX_IDLE (fx_room.idle)
fx_t fx PLAT_POOL;
volatile uint32_t fx_woke;

fxq_t fxq PLAT_POOL;

/* MIX REVERB's (the main loop's: its words each read whole by the bus) */
void fx_room_cfg(const fx_rv_t *c)
{
    fx_room.c = *c;                          /* (the room at half the rate: its samples' counts halved, its one-poles'
                                              * steps taken twice; its lines' feedback the same, length and rate both
                                              * halved) */
    fx_room.c.pre = c->pre / 2u, fx_room.c.glen = c->glen / 2u, fx_room.c.mdep = c->mdep * 0.5f;
    fx_room.c.damp = 1.0f - (1.0f - c->damp) * (1.0f - c->damp);
    fx_room.c.in_k = 1.0f - (1.0f - c->in_k) * (1.0f - c->in_k);
    if (c->rt != fx_room.rt_at || c->size != fx_room.size_at || c->type != fx_room.type) {   /* (the lines' feedback:
                                              * -60 dB in rt, 10^(-3 len / (rt rate)) a pass, at the lengths it will have) */
        uint32_t i;
        for (i = 0; i < FX_NRL; i++)
            fx_room.g[i] = fm_exp2f(-3.0f * 3.321928f * (float)FX_RL[c->type][i] * c->size / (c->rt * BS2_RATE));
        fx_room.rt_at = c->rt;
        fx_room.idle = (uint32_t)(2.0f * c->rt * BS2_RATE) + c->pre;
    }
}
/* the type's lines laid out (cleared on a new type) and its size (the bus's own core: fx_job) */
FX_HOT static void fx_room_lay(void)
{
    const uint32_t t = fx_room.c.type < NRV ? fx_room.c.type : RV_ROOM;
    uint32_t i, at = 0;
    if (t != fx_room.type) {
        for (i = 0; i < FX_BUF; i++)
            fx_room.buf[i] = 0.0f;
        for (i = 0; i < FX_NRL; i++)
            fx_room.lp[i] = 0.0f;
        fx_room.in = 0.0f;
    }
    for (i = 0; i < FX_NRL + FX_NAP; i++) {
        uint32_t len = FX_RL[t][i];
        if (i < FX_NRL)
            len = (uint32_t)((float)len * fx_room.c.size);
        len = FX_HL(len);
        len = len < 16u ? 16u : len;
        fx_room.ring[i].at = (uint16_t)at, fx_room.ring[i].len = (uint16_t)len;
        if (t != fx_room.type || fx_room.ring[i].i >= len)
            fx_room.ring[i].i = 0;
        at += FX_HL(FX_RL[t][i]);
    }
    fx_room.type = t, fx_room.size_at = fx_room.c.size;
}

void fx_init(void)
{
    const fx_rv_t c = {RV_ROOM, FX_ROOM_RT, 1.0f - FX_ROOM_DAMP, FX_ROOM_IN, FX_ROOM_WET, 0.6f, 1.0f, 0.0f, 0.0f, 0u, 0u};
    fx_room.type = NRV;                      /* (none yet: laid out and cleared) */
    fx_room.rt_at = 0.0f;
    fx_room_cfg(&c);
    PLAT_FAR(fx_room_lay)();                 /* (RAM code, from the flash's: through a far pointer) */
    fx.room = 0.0f;
    fx.idle = 0xFFFFFFFFu;
    fxq.n = fxq.rw = fxq.rr = 0;
    se_init();
}


/* a ring's sample now, and the ring on a sample */
FX_IN float *fx_ring_at(fx_ring_t *r) { return &fx_room.buf[r->at + r->i]; }
FX_IN void fx_ring_on(fx_ring_t *r) { r->i = (uint16_t)(r->i + 1u >= r->len ? 0u : r->i + 1u); }
FX_IN float fx_ring_sw(fx_ring_t *r, float d)   /* (swept: d samples newer than its oldest, between two) */
{
    const uint32_t o = (uint32_t)d;
    const float f = d - (float)o;
    uint32_t a = r->i + o, b;
    a = a >= r->len ? a - r->len : a;
    b = a + 1u >= r->len ? 0u : a + 1u;
    return fx_room.buf[r->at + a] + f * (fx_room.buf[r->at + b] - fx_room.buf[r->at + a]);
}

/* the reverb's next sample, from x (audio interrupt) */
FX_IN float fx_room_next(float x)
{
    const fx_rv_t *c = &fx_room.c;
    float y[FX_NRL], h0, h1, h2, h3, out = 0.0f, e = 0.0f;
    uint32_t k;
    if (c->glen) {                           /* the gate: a hit (the input well over its slow level) holds it open its
                                              * LENGTH from its last loud sample */
        const float a = fm_fabsf(x);
        fx_room.gs += (a - fx_room.gs) * 0.001f;   /* (steps at the half rate, as all here) */
        if (a > 3.0f * fx_room.gs + 2000.0f)
            fx_room.ghold = c->glen;
        {
            const float aim = fx_room.ghold ? 1.0f : 0.0f;
            fx_room.gate += (aim - fx_room.gate) * (aim > fx_room.gate ? 0.1f : 0.008f);
        }
        fx_room.ghold -= fx_room.ghold ? 1u : 0u;
    }
    if (c->pre) {                            /* the pre-delay (16-bit) */
        int16_t *p = &fx_pre[fx_room.pre_i < c->pre ? fx_room.pre_i : 0u];
        const float d = (float)*p * 64.0f, q = fm_clampf(x * (1.0f / 64.0f), -32767.0f, 32767.0f);
        *p = (int16_t)q;
        fx_room.pre_i = fx_room.pre_i + 1u >= c->pre ? 0u : fx_room.pre_i + 1u;
        x = d;
    }
    x = fx_room.in += (x - fx_room.in) * c->in_k;
    for (k = FX_NRL; k < FX_NRL + FX_NAP; k++) {    /* the allpasses (its diffusion) */
        float *p = fx_ring_at(&fx_room.ring[k]), t = *p;
        *p = x + c->ap * t;
        x = t - c->ap * *p;
        fx_ring_on(&fx_room.ring[k]);
    }
    if (c->early > 0.0f)                     /* (the chamber's early reflections: the smeared hit itself) */
        e = c->early * 0.06f * x;            /* (the input runs far hotter than the tail: a step back, by measure) */
    if (c->mdep > 0.0f) {                    /* the plate's and the hall's sweep: two lines read a little newer, a
                                              * triangle's slow way (0.5 and 0.37 Hz) */
        float t1, t2;
        fx_room.mph += 1.0f / BS2_RATE;
        fx_room.mph -= fx_room.mph >= 1.0f ? 1.0f : 0.0f;
        t1 = fx_room.mph < 0.5f ? 2.0f * fx_room.mph : 2.0f - 2.0f * fx_room.mph;
        t2 = 1.0f - t1;
        y[0] = *fx_ring_at(&fx_room.ring[0]);
        y[1] = fx_ring_sw(&fx_room.ring[1], c->mdep * t1);
        y[2] = *fx_ring_at(&fx_room.ring[2]);
        y[3] = fx_ring_sw(&fx_room.ring[3], c->mdep * t2);
    } else
        for (k = 0; k < FX_NRL; k++)
            y[k] = *fx_ring_at(&fx_room.ring[k]);
    for (k = 0; k < FX_NRL; k++) {           /* the lines' outputs, through the walls */
        out += y[k];
        fx_room.lp[k] += (y[k] - fx_room.lp[k]) * c->damp;
    }
    h0 = fx_room.lp[0] + fx_room.lp[1];      /* the Hadamard mix (a half: it keeps the energy) */
    h1 = fx_room.lp[0] - fx_room.lp[1];
    h2 = fx_room.lp[2] + fx_room.lp[3];
    h3 = fx_room.lp[2] - fx_room.lp[3];
    y[0] = h0 + h2, y[1] = h1 + h3, y[2] = h0 - h2, y[3] = h1 - h3;
    for (k = 0; k < FX_NRL; k++) {
        *fx_ring_at(&fx_room.ring[k]) = x + 0.5f * y[k] * fx_room.g[k];
        fx_ring_on(&fx_room.ring[k]);
    }
    out = (out + e) * (0.25f * c->wet);
    return c->glen ? out * fx_room.gate : out;
}

float se_own = 1.0f;                  /* the echo's own volume (SELECT on its pages: se_apply), on its return */
/* the effects' returns, a sample (fx_job's), from x into the room and s into the Space Echo: the room left alone while
 * the bus sleeps (the echo sleeps on its own: its tail can outlast the bus's). g: MASTER's gain then; *echo the echo's
 * alone. The echo works before MASTER, in a 16-bit sample's units as at full MASTER: its sends (after MASTER) undone
 * into them, its return under MASTER again, so the tape saturates the same at any MASTER and MASTER turns down a
 * runaway too */
FX_HOT float fx_next(float x, float s, float g, float *echo)
{
    const float k = fm_maxf(g, 1.0f) * (1.0f / 32767.0f), e = se_next((s + SE_TRY * x) / k) * k * se_own;
    *echo = e;
    if (fx.idle >= FX_IDLE)
        return e;
    fx.idle++;
    {
        PROF2_AT(pt);
        float r;                             /* (the room at half the rate: a pair's average in, straight lines between
                                              * its outputs, as the spring's; its walls' low passes far under 11 kHz.
                                              * A/B'd unheard, 2026-12-18; half its cost and its buffer) */
        if ((fx_room.odd ^= 1u) != 0u)
            fx_room.x0 = x, r = fx_room.y0;
        else {
            const float y = fx_room_next(0.5f * (fx_room.x0 + x));
            r = 0.5f * (fx_room.y0 + y), fx_room.y0 = y;
        }
        PROF2_ADD(5, pt);
        return e + r;
    }
}

/* the last block's sends into the ring's returns (the render's job, after the RMI's block: the second core's when there
 * is one) */
FX_HOT void fx_job(void)
{
    const uint32_t n = fxq.n;
    uint32_t i;
    fxq.n = 0;
    if (fxq.wake)
        fx.idle = 0;
    if (fx_room.c.type != fx_room.type || fx_room.c.size != fx_room.size_at)   /* (MIX REVERB's TYPE or SIZE: here, the
                                              * bus's own core) */
        fx_room_lay();
    for (i = 0; i < n && fxq.rw - fxq.rr < FX_RET; i++, fxq.rw++)   /* (full: the render took fewer than it gave) */
        fxq.ret[fxq.rw % FX_RET] = fx_next(fxq.room[i], fxq.se[i], fxq.g0 + fxq.dg * (float)i,
                                           &fxq.echo[fxq.rw % FX_RET]);
}

int fx_awake(void)                           /* the room still sounding (the main loop's: a flash write waits) */
{
    return fx.idle < FX_IDLE;
}

/* MIX HOME's master (bs2_fx.h). FEEDBACK: the mix out fed back into itself, as the Bestie's channel 3 normalled to its
 * output: the last sample out through a band-pass (two one-poles' difference, TONE its place: the howl's pitch), its
 * gain, an asymmetric clip whose bias sags with what passes (the pumping, near the top), added to the next. Below about
 * 12 o'clock more gain and grit; past it, it rings by itself; loud hits choke it (one clip for all). A whisper of noise
 * starts it from silence, as a circuit's would. The limiter: a block late (LIM_D), its gain planned per block, its ceiling
 * a hard one after it */
#define FB_SAG 0.9f                          /* the bias's sag by the loop's level */
#define FB_SAG_C 0.0008f                     /* (its follower, about 30 ms; the bias it sets glides there across a block,
                                              * its clip's DC with it: a step a block ticked, ADAA's half-sample the more) */
#define LIM_D APP_BLOCK                      /* the limiter's look-ahead: a block (2.9 ms) */
#define LIM_REL 0.00038f                     /* its rise a sample (60 ms) */
float mx_src[NMXS][APP_BLOCK] PLAT_POOL;
volatile float lim_g = 1.0f;
volatile float mx_out_pk[2];                 /* each side's peak out (the line out's scale), since MIX HOME's meter read it */
#ifdef PLAT_HOST
float mx_pk[2], lim_min = 1.0f;
#endif
static float fb_lh[2], fb_ll[2], fb_z[2], fb_env, fb_b0, lim_d[2][LIM_D], lim_pk;
static uint32_t fb_rng = 1u, lim_w;
void mx_fb_clear(void) { fb_z[0] = fb_z[1] = fb_lh[0] = fb_lh[1] = fb_ll[0] = fb_ll[1] = fb_env = fb_b0 = 0.0f; }
FX_IN float mx_sat(float x)                 /* a soft clip, tanh's kind for colour, no divide: x - 4/27 x^3 (tanh's slope
                                              * at 0), flat at +-1.5 (its knee a little firmer than tanh's) */
{
    return x >= 1.5f ? 1.0f : x <= -1.5f ? -1.0f : x * (1.0f - 0.148148f * x * x);
}
#ifndef MX_AA
#define MX_AA 1                              /* 1: the clips anti-aliased (ADAA) */
#endif
#if MX_AA
/* the clip anti-aliased (first-order ADAA, as the bass's distortion): the slope of mx_sat's antiderivative between this
 * sample and the last, the clip of their middle when they are too near for it; half a sample late. z: x[n-1], its square */
FX_IN float mx_satf(float x)                 /* (mx_sat's antiderivative: x^2/2 - x^4/27, past +-1.5 straight on) */
{
    const float a = fm_fabsf(x), q = x * x;
    return a >= 1.5f ? a - 0.5625f : q * (0.5f - q * (1.0f / 27.0f));
}
FX_HOT __attribute__((noinline)) static float mx_aa_edge(float x, float x1)   /* (across the flat: the slope) */
{
    const float d = x - x1;
    return fm_fabsf(d) > 1e-3f ? (mx_satf(x) - mx_satf(x1)) / d : mx_sat(0.5f * (x + x1));
}
FX_HOT __attribute__((noinline)) static float mx_aa_far(float x, float x1, float q, float q1)   /* (past +-1.5:
                                              * both on one side, flat; else across the knee, the slope) */
{
    return q >= 2.25f && q1 >= 2.25f && (x > 0.0f) == (x1 > 0.0f) ? (x > 0.0f ? 1.0f : -1.0f) : mx_aa_edge(x, x1);
}
FX_IN float mx_aa_in(float *z, float x)      /* (both inside +-1.5, the common case, inline: the slope with no divide,
                                              * (x + x1)(1/2 - (x^2 + x1^2)/27); the rest out of line) */
{
    const float x1 = z[0], q = x * x, q1 = z[1];
    z[0] = x, z[1] = q;
    return q < 2.25f && q1 < 2.25f ? (x + x1) * (0.5f - (q + q1) * (1.0f / 27.0f)) : mx_aa_far(x, x1, q, q1);
}
FX_HOT __attribute__((noinline)) static float mx_aa(float *z, float x) { return mx_aa_in(z, x); }   /* (the strips'
                                              * drives, retired: one copy) */
static float mx_az[8][2];                    /* (the strips' drives: bass, drums, piano, organ L R, echo; the output's L R) */
static float fb_az[2][2];
#define mx_clip(d, x, k) ((d)->out * mx_aa(mx_az[k], (x) * (d)->in))
#define mx_clip_in(d, x, k) ((d)->out * mx_aa_in(mx_az[k], (x) * (d)->in))   /* (the bus's and the output's: each
                                              * sample, inline) */
#else
#define mx_clip_in(d, x, k) mx_clip(d, x, k)
#define mx_clip(d, x, k) ((d)->out * mx_sat((x) * (d)->in))   /* (inline: a few multiplies, no divide) */
#endif
FX_IN float fb_step(float x, uint32_t j, float k, float ch, float cl, float bias, float tb)   /* (bias: the sag's, tb
                                              * its clip's; a sample's) */
{
    const float v = fb_z[j];
    float w;
    fb_lh[j] += (v - fb_lh[j]) * ch;
    fb_ll[j] += (v - fb_ll[j]) * cl;
#if MX_AA
    w = mx_aa_in(fb_az[j], (fb_lh[j] - fb_ll[j]) * k * (2.0f / MX_FS) + bias) - tb;
#else
    w = mx_sat((fb_lh[j] - fb_ll[j]) * k * (2.0f / MX_FS) + bias) - tb;
#endif
    if (!j)
        fb_env += (fm_fabsf(w) - fb_env) * FB_SAG_C;
    fb_rng = fb_rng * 1664525u + 1013904223u;
    fb_z[j] = x + w * (0.5f * MX_FS) + (float)(int32_t)fb_rng * (MX_FS * 1e-7f / 2147483648.0f);
    return fb_z[j];
}
FX_HOT __attribute__((noinline)) static void fb_pair(float *l, float *r, float k, float ch, float cl, float bias,
                                                     float tb)   /* (FEEDBACK on both sides, one call a sample, left
                                              * first as before: the noise's order kept) */
{
    *l = fb_step(*l, 0, k, ch, cl, bias, tb);
    *r = fb_step(*r, 1, k, ch, cl, bias, tb);
}
/* a channel's BASS and TREBLE (the 850's: first-order shelves, as a passive tone stack): its two one-poles' lows,
 * the bass's added (gb: its shelf's gain less 1), the treble's highs (x less its low) added; the gains ramped */
static float eq_lo[5], eq_hi[5];             /* (the bass, the drums, the piano, the organ's two sides: MXS_*) */
static void FX_HOT eq_run(float *x, uint32_t n, uint32_t s, const float *gb, const float *gt)
{
    const float ab = MX_EQ_AB, at = MX_EQ_AT, db = (gb[1] - gb[0]) / (float)n, dt = (gt[1] - gt[0]) / (float)n;
    float lo = eq_lo[s], hi = eq_hi[s], b = gb[0], t = gt[0];
    uint32_t i;
    for (i = 0; i < n; i++) {
        const float v = x[i];
        lo += ab * (v - lo), hi += at * (v - hi);
        x[i] = v + b * lo + t * (v - hi);
        b += db, t += dt;
    }
    eq_lo[s] = lo, eq_hi[s] = hi;
}
FX_HOT void mx_block(int32_t *lr, uint32_t n, const mx_par_t *p)
{
    float gl[NMX], gr[NMX], dl[NMX], dr[NMX], pk = 0.0f, g = lim_g, t, dg;
    float *const ol = mx_src[MXS_ORGL], *const or_ = mx_src[MXS_ORGR];   /* (the mix, left and right, over the organ's
                                              * sides as it goes) */
    const float fbk = p->fbk, ch = p->fch, cl = p->fcl, c = p->ceil, b1 = FB_SAG * fb_env,
                dbias = (b1 - fb_b0) / (float)(n ? n : 1u);
    float bias = fb_b0;
    uint32_t i, k, w = lim_w, ramp = 0, odrv = p->od.in > 0.0f, unity = 1;
    const uint32_t db = p->dv[MX_BASS].in > 0.0f, dd = p->dv[MX_DRUMS].in > 0.0f, dp = p->dv[MX_PIANO].in > 0.0f,
                   dor = p->dv[MX_ORGAN].in > 0.0f, de = p->dv[MX_ECHO].in > 0.0f;   /* (the strips driven: only theirs
                                              * through a clip) */
    for (k = 0; k < NMX; k++) {
        gl[k] = p->g[k][0], gr[k] = p->g[k][1], dl[k] = p->dg[k][0], dr[k] = p->dg[k][1];
        ramp |= dl[k] != 0.0f || dr[k] != 0.0f;
        unity &= gl[k] == 1.0f && gr[k] == 1.0f;
    }
    unity &= !ramp;                          /* (the gains: every strip whole, each side; a drive apart, before them) */
    for (k = 0; k < 5u; k++) {               /* the channels' BASS and TREBLE (the organ's on both its sides): only those
                                              * off flat; a flat one's filters kept quiet, to start clean */
        const uint32_t c = k < 4u ? k : MX_ORGAN;
        if (p->eqb[c][0] != 0.0f || p->eqb[c][1] != 0.0f || p->eqt[c][0] != 0.0f || p->eqt[c][1] != 0.0f)
            eq_run(mx_src[k], n, k, p->eqb[c], p->eqt[c]);
        else
            eq_lo[k] = eq_hi[k] = 0.0f;
    }
    for (i = 0; i < n; i++) {                /* the mix: at MIX HOME's defaults (every strip whole, each side) the sum
                                              * alone, as before it */
        float xb = mx_src[MXS_BASS][i], xd = mx_src[MXS_DRUMS][i], xr = mx_src[MXS_PIANO][i], xe = mx_src[MXS_ECHO][i],
              xol = ol[i], xor = or_[i], l, r, a;
        const float room = mx_src[MXS_ROOM][i];
        if (db)
            xb = mx_clip(&p->dv[MX_BASS], xb, 0);
        if (dd)
            xd = mx_clip(&p->dv[MX_DRUMS], xd, 1);
        if (dp)
            xr = mx_clip(&p->dv[MX_PIANO], xr, 2);
        if (dor)
            xol = mx_clip(&p->dv[MX_ORGAN], xol, 3), xor = mx_clip(&p->dv[MX_ORGAN], xor, 4);
        if (de)
            xe = mx_clip(&p->dv[MX_ECHO], xe, 5);
        if (unity) {
            const float m = xb + xd + xr + xe + room;
            l = m + xol, r = m + xor;
        } else {
            l = gl[MX_BASS] * xb + gl[MX_DRUMS] * xd + gl[MX_PIANO] * xr + gl[MX_ORGAN] * xol + gl[MX_ECHO] * xe + room;
            r = gr[MX_BASS] * xb + gr[MX_DRUMS] * xd + gr[MX_PIANO] * xr + gr[MX_ORGAN] * xor + gr[MX_ECHO] * xe + room;
            if (ramp)                        /* (a pan, a level, a mute moving: this block only) */
                for (k = 0; k < NMX; k++)
                    gl[k] += dl[k], gr[k] += dr[k];
        }
        l = mx_clip_in(&p->bus, l, 0), r = mx_clip_in(&p->bus, r, 1);   /* the mix into its rails (the Bestie's: every
                                              * channel's level there, a hot one pushing the rest down) */
        if (fbk > 0.0f) {
            float tb;
            bias += dbias, tb = mx_sat(bias);
            fb_pair(&l, &r, fbk, ch, cl, bias, tb);
        }
        if (odrv)
            l = mx_clip_in(&p->od, l, 6), r = mx_clip_in(&p->od, r, 7);
        a = fm_fabsf(l) > fm_fabsf(r) ? fm_fabsf(l) : fm_fabsf(r);
        pk = a > pk ? a : pk;
        ol[i] = l, or_[i] = r;
    }
    /* the limiter: the block out a block late (LIM_D), its gain planned from its own peak and the next block's (the
     * one just mixed): down to them before either is out, back up slowly; at 1 with nothing over, a copy */
    t = lim_pk > pk ? lim_pk : pk;
    t = t > c ? c / t : 1.0f;
    const float dmv = (p->mv1 - p->mv0) / (float)n;
    float mv = p->mv0, pl = 0.0f, pr = 0.0f;
    if (t > g)                               /* (up: LIM_REL's pace, a block's worth) */
        t = g + (t - g) * ((float)n * LIM_REL);
    dg = (t - g) / (float)n;
    if (g >= 1.0f && t >= 1.0f)
        for (i = 0; i < n; i++) {
            const float x0 = lim_d[0][w], x1 = lim_d[1][w];
            lim_d[0][w] = ol[i], lim_d[1][w] = or_[i];
            w = w + 1u < LIM_D ? w + 1u : 0u;
            lr[2u * i] = (int32_t)(x0 * mv), lr[2u * i + 1u] = (int32_t)(x1 * mv);   /* (MASTER, last) */
            pl = fm_fabsf(x0) > pl ? fm_fabsf(x0) : pl, pr = fm_fabsf(x1) > pr ? fm_fabsf(x1) : pr;
            mv += dmv;
        }
    else
        for (i = 0; i < n; i++) {
            const float x0 = fm_clampf(lim_d[0][w] * g, -c, c), x1 = fm_clampf(lim_d[1][w] * g, -c, c);
            lim_d[0][w] = ol[i], lim_d[1][w] = or_[i];
            w = w + 1u < LIM_D ? w + 1u : 0u;
            g += dg;
            lr[2u * i] = (int32_t)(x0 * mv), lr[2u * i + 1u] = (int32_t)(x1 * mv);
            pl = fm_fabsf(x0) > pl ? fm_fabsf(x0) : pl, pr = fm_fabsf(x1) > pr ? fm_fabsf(x1) : pr;
            mv += dmv;
        }
#ifdef PLAT_HOST
    for (i = 0; i < n; i++) {
        const float x0 = fm_fabsf((float)lr[2u * i]), x1 = fm_fabsf((float)lr[2u * i + 1u]);
        mx_pk[0] = x0 > mx_pk[0] ? x0 : mx_pk[0], mx_pk[1] = x1 > mx_pk[1] ? x1 : mx_pk[1];
    }
    lim_min = t < lim_min ? t : lim_min;
#endif
    fb_b0 = b1;
    lim_g = t, lim_pk = pk, lim_w = w;
    pl *= p->mv1, pr *= p->mv1;              /* (the meter's: out, as the line out has it) */
    mx_out_pk[0] = pl > mx_out_pk[0] ? pl : mx_out_pk[0], mx_out_pk[1] = pr > mx_out_pk[1] ? pr : mx_out_pk[1];
}
