/* The RMI Electra-piano 368X, the third instrument (rmi_*): 68 keys from F1, each a tone generator keyed by its own
 * envelope, the stops their tone. Its tables (rmi_tab.h, made by a local tool, not in the repository): per stop and
 * half-octave band its cycles (the harpsichord's two, crossfaded from its peak to 0.3 s after), per key its
 * envelope's first 0.3 s, the slope after it and its level. The rest of the tail is the room's (bs2_fx.c), as the
 * drums': the note fades a little faster than the recording and its send fills it in. Polyphonic: RMI_NV voices, the
 * oldest taken for a new key. Its panel (RMI PANEL, kept with the GLO settings): the voice (its tablets down), ORGAN
 * MODE (the stops keyed with its own envelopes: no percussive decay, a slow one), ACCENTER (its keying's thump at
 * each note's start, under the harpsichord and the lute: the low keys', to A#2, and the rest's, as recorded), BASS (a
 * boost about 98 Hz, as its 1.2 H / 2.2 uF tank) and VOL. MIDI channel 3 plays it too, its CCs (rmi_cc) on its CC
 * channel */
#include "rmi_tab.h"

#define RMI_NV 8u                            /* voices */
#define RMI_LO 29u                           /* its lowest key: F1 */
#define RMI_NK 68u
#define RMI_FADE 1.25f                       /* the fade after the body, against the recording's (the room the rest) */
#define RMI_SEND 0.5f                        /* into the room */
#define RMI_REL 0.9993f                      /* a key let go: its level's step a sample (about 60 ms to -40 dB) */
#ifndef RMI_FREE
#define RMI_FREE 3.2e-4f                     /* a voice freed once its level (its layers' envelopes, its release) is under
                                              * this, 70 dB under a full note's: unheard under anything else playing, its
                                              * cost (the most of a voice's, all its life) gone with it (was 1e-5: -100
                                              * dB, a pedalled note's tail costing seconds after it went quiet) */
#endif
#define RMI_XF 0.3f                          /* the harpsichord's crossfade, s from its peak */
#define RMI_PP 0.2f                          /* a PP tablet's level against its stop's (pianissimo: the manual's "the
                                              * same but softer", its path's resistor; not measurable here: -14 dB, by
                                              * ear, -8 dB too little) */
#define RMI_VEL 0.7f                         /* the keys' touch (GLO CONTROLS' Velocity curve): a note's level from
                                              * 1 - RMI_VEL (softest) to 1 (hardest); the 368X had none */
#define RMI_LUTE 2.0f                        /* LUTE's level: the harpsichord's cycles through its low pass (by ear: about the harpsichord's) */
#define RMI_BASS_DB 12.0f                    /* the BASS slider's reach, dB each way from the middle */
#define RMI_LUTE_K 0.17f                     /* its low pass's step (two one-poles, ~1.3 kHz: the schematic's 100 mH
                                              * into 820 ohms) */
typedef struct {
    uint8_t key;                             /* 0..RMI_NK-1, or RMI_NK: free */
    uint8_t held;                            /* its key down (or the sustain pedal holding it) */
    uint8_t fast;                            /* trimmed by the overload's guard: let go fast (rmi_trim) */
    uint32_t ph, inc;                        /* its cycle's phase and step, a whole cycle 2^32 */
    uint32_t t, age;                         /* samples since its key went down; its order among the voices */
    float rel;                               /* 1 while held, then falling */
    float vg;                                /* its level by its key's touch (RMI_VEL) */
    float g[3], dg[3];                       /* this block's level for the piano's, the harpsichord's and the lute's
                                              * (the harpsichord's cycles, low-passed after) layers, its step */
    uint32_t psh, pmask, pn1, hsh, hmask, hn1;   /* its cycles' reading, the block's (rmi_block): the phase's top bits
                                              * their sample (ph >> sh), the next 24 - log2 n their fraction (mask), as a
                                              * float; n - 1, the next sample's wrap */
    float pscl, hscl, hpk;                   /* (the fraction's scale; the harpsichord's crossfade's start, s) */
    const int8_t *pd, *hd0, *hd1;            /* (its band's cycles) */
} rmi_voice_t;
static struct {
    rmi_voice_t v[RMI_NV];
    uint8_t sustain;                         /* the pedal */
    uint8_t bass;                            /* the BASS its boost was made for (0xFF: none yet) */
    uint32_t age;
    float b0, b1, b2, a1, a2, x1, x2, y1, y2;   /* the boost: a peaking biquad's, its state */
    float l1, l2;                            /* LUTE's low pass, on every voice's lute layer at once (as the 368X's
                                              * tone changer, after the keys) */
} rmi = {.bass = 0xFFu};

static void rmi_init(void)
{
    uint32_t i;
    for (i = 0; i < RMI_NV; i++)
        rmi.v[i].key = RMI_NK;
}

static VOICE_IN uint32_t rmi_band(uint32_t k) { return k * RMI_NB / 72u; }   /* key k's half-octave band (F1's 0) */

/* key k's level at t samples, from its envelope (rmi_key_t): its body, then its slope (RMI_FADE of it); 0 dB its
 * loudest */
static float rmi_env(const rmi_key_t *e, uint32_t t)
{
    const float s = (float)t * (100.0f / BS2_RATE);   /* (10 ms steps) */
    float db;
    if (s < (float)(RMI_BODY - 1u)) {
        const uint32_t i = (uint32_t)s;
        const float f = s - (float)i;
        db = -0.5f * ((float)e->body[i] * (1.0f - f) + (float)e->body[i + 1u] * f);
    } else {
        db = -0.5f * (float)e->body[RMI_BODY - 1u] + RMI_FADE * 0.5f * (float)e->slope * (s - (float)(RMI_BODY - 1u)) * 0.01f;
    }
    db -= 0.5f * (float)e->level;
    return db < -90.0f ? 0.0f : fm_exp2f(db * (1.0f / 6.0206f));
}

/* a key (MIDI note) down at vel (0: up), from MIDI in or the keys (audio interrupt) */
#define RMI_FAST 0.93f                       /* a voice trimmed by the overload's guard (rmi_trim): its level's step a
                                              * sample, -40 dB in a block, then free */
/* which voices the second core makes this block (bit i: voice i), the rest the first's: rmi_place's, before the job
 * (each sounding voice to the core with less of its own work); the even ones the first's, the odd the second's, as
 * the simulator keeps it */
static volatile uint32_t rmi_c1 = 0xAAu;
#define RMI_HALF(h) ((h) ? rmi_c1 : ~rmi_c1 & ((1u << RMI_NV) - 1u))
static int rmi_trim(uint32_t par)            /* the overload's guard's: the quietest released voice of the half par (0
                                              * the first core's, 1 the second's: RMI_HALF), its tail faded out fast;
                                              * 0: none to trim */
{
    const uint32_t m = RMI_HALF(par);
    rmi_voice_t *q = 0;
    float ql = 0.0f;
    uint32_t i;
    for (i = 0; i < RMI_NV; i++) {
        rmi_voice_t *v = &rmi.v[i];
        const float l = (v->g[0] + v->g[1] + v->g[2]) * v->rel;
        if (!(m >> i & 1u))
            continue;
        if (v->key != RMI_NK && !v->held && !v->fast && v->t >= APP_BLOCK && (!q || l < ql))   /* (a released note's
                                              * tail alone: never one held, by a key or the pedal: whole chords went, the
                                              * user heard) */
            q = v, ql = l;
    }
    if (!q)
        return 0;
    q->held = 0, q->fast = 1;
    return 1;
}
static void rmi_note(uint32_t note, uint32_t vel)
{
    uint32_t i, k = note - RMI_LO;
    rmi_voice_t *v = 0;
    if (note == NOTE_ALL_OFF) {              /* (the octave changed: no key's note-off would find its note) */
        for (i = 0; i < RMI_NV; i++)
            if (rmi.v[i].held == 1u)
                rmi.v[i].held = rmi.sustain ? 2u : 0u;
        return;
    }
    if (note < RMI_LO || k >= RMI_NK)
        return;
    if (!vel) {
        for (i = 0; i < RMI_NV; i++)
            if (rmi.v[i].key == k && rmi.v[i].held)
                rmi.v[i].held = rmi.sustain ? 2u : 0u;   /* (2: held by the pedal) */
        return;
    }
    for (i = 0; i < RMI_NV && !v; i++)       /* its own voice again, else a free one, else the oldest */
        if (rmi.v[i].key == k)
            v = &rmi.v[i];
    for (i = 0; i < RMI_NV && !v; i++)       /* (else a free one) */
        if (rmi.v[i].key == RMI_NK)
            v = &rmi.v[i];
    if (!v) {
        v = &rmi.v[0];
        for (i = 1; i < RMI_NV; i++)
            if (rmi.v[i].age < v->age)
                v = &rmi.v[i];
    }
    v->key = (uint8_t)k;
    v->held = 1;
    v->fast = 0;
    v->ph = 0;
    v->inc = (uint32_t)(fm_exp2f(((float)note - 69.0f) * (1.0f / 12.0f)) * 440.0f * (4294967296.0f / BS2_RATE));
    v->t = 0;
    v->age = ++rmi.age;
    v->rel = 1.0f;
    v->vg = 1.0f - RMI_VEL * (1.0f - (float)vel * (1.0f / 127.0f));
    v->g[0] = v->g[1] = v->g[2] = v->dg[0] = v->dg[1] = v->dg[2] = 0.0f;
}

static void rmi_cc(uint32_t c, uint32_t v)   /* its CCs, clear of the bass's (the Bass Station II's numbers), the drums'
                                              * and the Space Echo's: 11 its volume (MIDI's Expression: 7 is the
                                              * bass's), 61 PIANO, 62 HARPSI, 63 LUTE, 65 ORGAN MODE, 68 ACCENTER (64
                                              * and up: down), 69 its BASS slider, 64 the sustain pedal */
{
    uint32_t i;
    if (c == 61u || c == 62u || c == 63u) {  /* (the tone tablets) */
        const uint32_t b = 1u << (c == 61u ? RT_PIANO : c == 62u ? RT_HARPSI : RT_LUTE);
        set.rmi_tabs = (uint8_t)(v >= 64u ? set.rmi_tabs | b : set.rmi_tabs & ~b);
    }
    if (c == 65u)
        set.rmi_organ = v >= 64u;
    if (c == 68u)
        set.rmi_accent = v >= 64u;
    if (c == 69u)
        set.rmi_bass = (uint8_t)v;
    if (c == 11u)                            /* (its volume, the faceplate's fader: kept with the settings) */
        set.rvol_off = (uint8_t)(127u - v);
    if (c == 64u) {                          /* the sustain pedal: up, what it held let go */
        rmi.sustain = v >= 64u;
        for (i = 0; !rmi.sustain && i < RMI_NV; i++)
            if (rmi.v[i].held == 2u)
                rmi.v[i].held = 0;
    }
}

/* a block's start (audio interrupt): each voice's levels for the block, a step a sample to them */
static void rmi_block(void)
{
    const uint32_t tb = set.rmi_tabs;        /* the tone tablets down: each layer's level, a PP's softer */
    const float gv[3] = {(float)(tb >> RT_PIANO & 1u) + RMI_PP * (float)(tb >> RT_PIANO_PP & 1u),
                         (float)(tb >> RT_HARPSI & 1u) + RMI_PP * (float)(tb >> RT_HARPSI_PP & 1u),
                         RMI_LUTE * (float)(tb >> RT_LUTE & 1u)};
    uint32_t i;
    if (set.rmi_bass != rmi.bass) {          /* the BASS slider moved: its boost again (RBJ's peaking EQ, Q 0.9) */
        const float a = fm_exp2f(((float)set.rmi_bass - 64.0f) * (RMI_BASS_DB / 64.0f / 40.0f) * 3.321928f);
        const float w = 2.0f * FM_PI * 98.0f / BS2_RATE, al = fm_sinf(w) / 1.8f, cw = fm_cosf(w), a0 = 1.0f + al / a;
        rmi.bass = set.rmi_bass;
        rmi.b0 = (1.0f + al * a) / a0, rmi.b1 = -2.0f * cw / a0, rmi.b2 = (1.0f - al * a) / a0;
        rmi.a1 = -2.0f * cw / a0, rmi.a2 = (1.0f - al / a) / a0;
    }
    for (i = 0; i < RMI_NV; i++) {
        rmi_voice_t *v = &rmi.v[i];
        float to[3];
        uint32_t s;
        if (v->key == RMI_NK)
            continue;
        for (s = 0; s < 3u; s++) {           /* (each layer's envelope: its own, or ORGAN MODE's; the lute's the
                                              * harpsichord's, its cycles' keying) */
            const rmi_key_t *e = set.rmi_organ ? (s ? &RMI_K_HORGAN[v->key] : &RMI_K_ORGAN[v->key])
                                 : s ? &RMI_K_HARPSI[v->key] : &RMI_K_PIANO[v->key];
            to[s] = gv[s] > 0.0f ? gv[s] * v->vg * rmi_env(e, v->t + APP_BLOCK) : 0.0f;
            v->dg[s] = (to[s] - v->g[s]) * (1.0f / APP_BLOCK);
        }
        if (fm_maxf(to[0] + to[1] + to[2], v->g[0] + v->g[1] + v->g[2]) * v->rel < RMI_FREE)   /* (gone quiet: free) */
            v->key = RMI_NK;
        else {                               /* its cycles' reading for the block (the band's: its tables, a power of 2
                                              * long): the sample by a shift, the fraction's bits a float, exactly as
                                              * (ph >> 8) * n / 2^24 has them, with no divide, one conversion */
            const uint32_t b = rmi_band(v->key), lp = (uint32_t)__builtin_ctz(RMI_PIANO[b].n),
                           lh = (uint32_t)__builtin_ctz(RMI_HARPSI[b].n);
            v->psh = 32u - lp, v->pmask = (1u << (24u - lp)) - 1u, v->pscl = 1.0f / (float)(1u << (24u - lp));
            v->hsh = 32u - lh, v->hmask = (1u << (24u - lh)) - 1u, v->hscl = 1.0f / (float)(1u << (24u - lh));
            v->pn1 = RMI_PIANO[b].n - 1u, v->hn1 = RMI_HARPSI[b].n - 1u;
            v->pd = RMI_PIANO[b].d[0], v->hd0 = RMI_HARPSI[b].d[0], v->hd1 = RMI_HARPSI[b].d[1];
            v->hpk = 0.01f * (float)RMI_K_HARPSI[v->key].peak;
        }
    }
}

/* the instrument's next sample at level 1 (rmi_job's: it touches nothing else of the render's, so it could run on
 * either core: its room send and the FX bus's wake are the render's, from its sample and *woke) */
static VOICE_IN float rmi_voices(uint32_t m, float *lu, uint32_t *woke, int acc)   /* the voices in m (bit i: voice i):
                                              * their sum (*lu their lute layer's), before the shared filters (rmi_post);
                                              * acc: ACCENTER's thump on (the block's) */
{
    float s = 0.0f, lute = 0.0f;
    uint32_t i;
    for (i = 0; i < RMI_NV; i++) {
        rmi_voice_t *v = &rmi.v[i];
        float o = 0.0f;
        if (!(m >> i & 1u) || v->key == RMI_NK)
            continue;
        *woke = 1;
        if (v->g[0] > 0.0f || v->dg[0] > 0.0f) {   /* the piano: its band's cycle */
            const uint32_t j = v->ph >> v->psh;
            const float f = (float)((v->ph >> 8) & v->pmask) * v->pscl;
            const int8_t *d = v->pd;
            o += v->g[0] * ((float)d[j] * (1.0f - f) + (float)d[(j + 1u) & v->pn1] * f);
        }
        if (v->g[1] > 0.0f || v->dg[1] > 0.0f || v->g[2] > 0.0f || v->dg[2] > 0.0f) {   /* the harpsichord: its two,
                                              * crossfaded from its peak on (the lute's layer too, low-passed after) */
            const uint32_t j = v->ph >> v->hsh, j1 = (j + 1u) & v->hn1;
            const float f = (float)((v->ph >> 8) & v->hmask) * v->hscl;
            const float w = vm_clampf(((float)v->t * (1.0f / BS2_RATE) - v->hpk) * (1.0f / RMI_XF), 0.0f, 1.0f);
            const int8_t *d0 = v->hd0, *d1 = v->hd1;
            const float a = (float)d0[j] * (1.0f - f) + (float)d0[j1] * f;
            const float c = (float)d1[j] * (1.0f - f) + (float)d1[j1] * f;
            o += v->g[1] * (a + (c - a) * w);
            lute += v->g[2] * v->rel * (a + (c - a) * w);
        }
        if (acc) {                           /* ACCENTER: its thump, under the harpsichord or the lute, at the note's
                                              * start */
            const uint32_t lo = v->key + RMI_LO <= 46u ? 0u : 1u, j = v->t >> 3;
            if (j + 1u < RMI_ACC[lo].n) {
                const float f = (float)(v->t & 7u) * 0.125f;
                o += 127.0f * RMI_ACC[lo].lvl * v->vg
                     * ((float)RMI_ACC[lo].d[j] * (1.0f - f) + (float)RMI_ACC[lo].d[j + 1u] * f) * (1.0f / 127.0f);
            }
        }
        v->g[0] += v->dg[0];
        v->g[1] += v->dg[1];
        v->g[2] += v->dg[2];
        v->ph += v->inc;
        v->t++;
        if (!v->held) {                      /* (let go: falling; trimmed, fast) */
            v->rel *= v->fast ? RMI_FAST : RMI_REL;
            if (v->rel < 1e-4f)
                v->key = RMI_NK;
        }
        s += o * v->rel;
    }
    *lu = lute;
    return s;
}
static VOICE_IN float rmi_post(float s, float lute)   /* the voices' sum through LUTE's low pass and the BASS boost */
{
    rmi.l1 += (lute - rmi.l1) * RMI_LUTE_K;   /* LUTE: its low pass, every voice's lute layer at once */
    rmi.l2 += (rmi.l1 - rmi.l2) * RMI_LUTE_K;
    s = (s + rmi.l2) * (1.0f / 127.0f);
    {                                        /* BASS: its boost */
        const float y = rmi.b0 * s + rmi.b1 * rmi.x1 + rmi.b2 * rmi.x2 - rmi.a1 * rmi.y1 - rmi.a2 * rmi.y2;
        rmi.x2 = rmi.x1, rmi.x1 = s, rmi.y2 = rmi.y1, rmi.y1 = y;
        s = y;
    }
    return s;
}

/* a block of the instrument (the render's, after rmi_block: on the first core, while the second makes the organ's and
 * the FX bus's), into rmi_buf at level 1. In RAM, as the bass's voice (voice_run): its tables stay in the flash */
static float rmi_buf[APP_BLOCK] PLAT_POOL;
static float rmi_part[2][2][APP_BLOCK] PLAT_POOL;   /* each core's half of the voices (the even, the odd): their sum,
                                              * their lute layer's */
static volatile uint32_t rmi_woke;           /* a voice sounded in it (the FX bus woken for it) */
static volatile uint32_t rmi_wk[2];
static PLAT_RAM_CODE __attribute__((flatten)) void rmi_job(uint32_t n, uint32_t h)   /* half h of the voices (0 the
                                              * first core's, 1 the second's: RMI_HALF), a block */
{
    uint32_t i, w = 0;
    float *const sb = rmi_part[h][0], *const lb = rmi_part[h][1];
    const int acc = set.rmi_accent && (set.rmi_tabs & (1u << RT_HARPSI | 1u << RT_HARPSI_PP | 1u << RT_LUTE));
    const uint32_t m = RMI_HALF(h);
    for (i = 0; i < n; i++)
        sb[i] = rmi_voices(m, &lb[i], &w, acc);
    rmi_wk[h] = w;
}
static void rmi_mix(uint32_t n)              /* the two halves together, through the shared filters (both done) */
{
    uint32_t i;
    for (i = 0; i < n; i++)
        rmi_buf[i] = rmi_post(rmi_part[0][0][i] + rmi_part[1][0][i], rmi_part[0][1][i] + rmi_part[1][1][i]);
    rmi_woke = rmi_wk[0] | rmi_wk[1];
}
