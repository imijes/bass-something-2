/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 John Brown */
/* Drum Something's sequencer, as the Drumtraks' operation manual has it (sections 2-4, 14): 99 patterns sharing one pool
 * of hits, each hit a time in 1/96 notes (24 PPQN), a drum, an accent and, once programmed, a volume and a tuning. A
 * pattern's length is its time signature x its measures, set while it is empty (longer later by appending). Recording
 * overdubs a loop: each hit moved to the Error Correct's grid, heard from the next pass; Erase Instrument takes a held
 * drum's hits out as the loop reaches them. The audio interrupt owns the pool while anything runs: the main loop asks
 * through dqq (a hit, a run, an erase) and sets only a stopped pattern's fields. No allocation; the pool in PLAT_POOL,
 * saved in OBJ_DQ0.. (bs2.h's store map) in slices of a store object */
#define DQ_NPAT 99u                          /* 00..98; 99 always empty: a cue of it stops at the end */
#define DQ_EMPTY 99u
#define DQ_HITS 4000u                        /* the 400's 3,289 notes, at a little more */
#define DQ_NONE 0xFFu
#define DQ_MAGIC 0x44515332u                 /* (..31: saved before recording went uncorrected by default: dq_init) */
#define DQ_MAGIC1 0x44515331u
/* a hit: time 19 bits (99 measures of 99/2 fit), drum 4, accent 1, volume 4, tuning 4; volume and tuning both 0: not
 * programmed, played at the drum's own as it plays (a programmed silence keeps a tuning of 1) */
#define DQ_T(e) ((e) & 0x7FFFFu)
#define DQ_D(e) ((e) >> 19 & 15u)
#define DQ_A(e) ((e) >> 23 & 1u)
#define DQ_V(e) ((e) >> 24 & 15u)
#define DQ_U(e) ((e) >> 28)
static const uint8_t DQ_BEAT[8] = {2, 4, 6, 8, 12, 16, 24, 32};   /* a time signature's beat values */
static const uint8_t DQ_EC[10] = {2, 4, 6, 8, 12, 16, 24, 32, 48, 96};   /* Error Correct's */
static const uint8_t DQ_SWING[6] = {50, 54, 58, 62, 66, 70};
#define DQ_BEAT4 1u                          /* DQ_BEAT's quarter note: swing only there */
#define DQ_EC_NONE 9u                        /* DQ_EC's 1/96: the clock's own tick, as played (the user's choice: no correcting
                                              * unless asked; the 400's default was 1/16) */
typedef struct {
    uint32_t len;                            /* in ticks: num x beat x meas, more once appended */
    uint16_t start, n;                       /* its hits in the pool */
    uint16_t prog;                           /* the drums programmed (hit in RECORD MODE, stopped): theirs record their
                                              * volume and tuning */
    uint8_t num, beat, meas, swing, ec;      /* beats a measure, DQ_BEAT's, measures, DQ_SWING's, DQ_EC's */
} dq_pat_t;
typedef struct {
    uint32_t magic;
    uint8_t vol[NDT], tune[NDT], metro, master, tempo;   /* (dt's, as they were saved; tempo in what was padding, 0 there:
                                              * the first) */
    uint16_t used;
    dq_pat_t pat[DQ_NPAT];
    uint32_t ev[DQ_HITS];
} dq_mem_t;
static dq_mem_t dqm PLAT_POOL;
/* the tempos, the manual's (7-9): a song's tempo changes count in these, SLOWER and FASTER step them */
static const uint8_t DQ_TEMPO[91] = {
    40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69,
    70, 71, 72, 73, 74, 75, 76, 77, 78, 79, 80, 81, 82, 83, 84, 86, 87, 89, 91, 92, 94, 95, 97, 98, 100, 102, 103, 105, 107,
    109, 111, 113, 115, 118, 120, 122, 125, 128, 130, 133, 136, 139, 143, 146, 150, 154, 158, 162, 167, 171, 176, 182, 187,
    193, 200, 207, 214, 222, 231, 240, 250};
static int32_t dq_tempo_at(uint32_t bpm)     /* the nearest at or under */
{
    int32_t i = 90;
    while (i > 0 && DQ_TEMPO[i] > bpm)
        i--;
    return i;
}
/* the songs: 99 (00..98; 99 always empty), up to 100 steps, as the manual's Table 5: a pattern, a relative volume or tempo
 * change, empty (ignored), or the end */
#define DS_NSONG 99u
#define DS_NSTEP 100u
#define DSONG_MAGIC 0x44535331u
#define DS_END 0xC0u
#define DS_EMPTY 0xE0u
#define DS_VOL 0x80u                         /* | -15..15 in 5 bits */
#define DS_TEMPO 0xA0u
#define DS_VAL(c) ((int32_t)((c) & 0x1Fu) - ((c) & 0x10u ? 32 : 0))
typedef struct {
    uint8_t tempo;                           /* its first tempo, BPM (0: none, as it's set) */
    uint8_t step[DS_NSTEP];
} ds_song_t;
typedef struct {
    uint32_t magic;
    ds_song_t s[DS_NSONG];
} ds_mem_t;
static ds_mem_t dsm PLAT_POOL;
enum { DQR_OFF, DQR_REC, DQR_ERASE };        /* RECORD MODE, ERASE INSTRUMENT */
static struct {
    volatile uint8_t run, rec, full, dirty;  /* running; DQR_*; a hit found no room; unsaved */
    volatile uint8_t hush;                   /* the drums stopped, their clock running on for the piano's part
                                              * (TRANSPORT off: dt_stop_tap, pq_play_tap) */
    volatile uint32_t held;                  /* the drums' keys held (the main loop's): Erase Instrument's */
    volatile uint32_t ext;                   /* MIDI clock's ticks since the last block */
    uint8_t cur, cue;                        /* the pattern playing; the one to take over at its end (DQ_NONE: none) */
    uint8_t in_song, song, scue, sstep;      /* a song running: which, the one to take over at its end, its next step */
    volatile uint8_t sel_song;               /* the song a MIDI Start runs (DQ_NONE: the pattern shown) */
    int16_t svol;                            /* its volume changes so far, in final volume units */
    volatile uint8_t sel;                    /* the pattern shown: what a MIDI Start runs */
    float inc, next;                         /* ticks a sample; the next thing to do there (where it is: dt_pos) */
    uint32_t idx, click_t;                   /* the next hit; the next metronome beat */
    int32_t skip[NDT];                       /* a hit recorded ahead of the playhead: not this pass (heard on the next) */
    float click, click_ph, click_inc, click_g;   /* the metronome's envelope, phase, pitch, level */
    uint8_t roll, roll_d, roll_v, roll_a, roll_mo;   /* the roll key held: its drum, velocity, accent; the motion
                                              * loop's (its hits not recorded) */
    volatile uint32_t pass;                  /* a pattern's pass begun (its loop, the next): the piano's part follows it */
    float roll_t, roll_g, roll_inc;          /* ticks since its last hit, between hits, a sample's */
} dq PLAT_POOL;
/* the piano's part, the organ's and the bass's (their HOMEs: REC, PLAY), parts of each pattern: their notes each in a
 * pool as the drums' hits, saved with them; the pq_ functions act on part pq_p's (pqm, pq, pqq: PQ_PIANO, PQ_ORGAN,
 * PQ_BASS), the
 * audio's on each in turn (pq_block), the main loop's on the one it names (pq_part). An event: time 19 bits, key 7, velocity 4 (0: its Note Off), the sustain pedal's (its key's place: 0 up, 1
 * down), fresh (recorded in the last pass with notes: PLAY held takes them back) */
#define PQ_EV 3700u
#define PQ_MAGIC 0x50515331u
#define PQ_K(e) ((e) >> 19 & 0x7Fu)
#define PQ_V(e) ((e) >> 26 & 15u)
#define PQ_PED (1u << 30)                     /* (the bass's: a Note On played legato, its glide: PQ_GLIDE) */
#define PQ_GLIDE PQ_PED
#define PQ_NEW (1u << 31)
typedef struct {
    uint32_t magic;
    uint16_t used, spare;
    uint16_t start[DQ_NPAT], n[DQ_NPAT];
    uint32_t ev[PQ_EV];
} pq_mem_t;
enum { PQ_PIANO, PQ_ORGAN, PQ_BASS, PQ_NPART };
static pq_mem_t pqm_[PQ_NPART] PLAT_POOL;
enum { PQR_OFF, PQR_REC, PQR_ERASE };
typedef struct {
    volatile uint8_t rec, mute, full, dirty;  /* PQR_*; the part not played (PLAY); a note found no room; unsaved */
    uint8_t pat, any, ped;                   /* the pattern its pass is of; a note recorded this pass; its pedal down */
    uint32_t pass, idx;                      /* the drums' pass it's on (dq.pass); the next event */
    uint32_t sound[4], held[4];              /* the notes it's sounding; the keys held, erasing */
    int32_t skip[128];                       /* a note recorded ahead of the playhead: not this pass */
    int32_t on_t[128];                       /* a key recorded and held: its time in the part (-1 none) */
    float on_at[128];                        /* (and where the playhead was, unswung, as it went down) */
    uint32_t on_pass[128];
    uint8_t on_new[128];
    uint32_t commit;                         /* passes with notes so far: a Note Off fresh as its note was */
} pq_state_t;
static pq_state_t pq_[PQ_NPART] PLAT_POOL;
static fifo_t pqq_[PQ_NPART];                /* main loop -> audio, each part's (pq_block, before the piano's block) */
static uint32_t pq_p;                        /* the part the pq_ functions act on (the audio's: kept as it found it) */
#define pqm (pqm_[pq_p])
#define pq (pq_[pq_p])
#define pqq (pqq_[pq_p])
static void pq_part(uint32_t p) { pq_p = p < PQ_NPART ? p : 0u; }   /* (the main loop's: the part it acts on) */
static uint32_t pq_n(uint32_t g) { return (uint32_t)pqm_[0].n[g] + pqm_[1].n[g] + pqm_[2].n[g]; }   /* (pattern g's
                                              * notes, every part) */
static int pq_recording(void) { return pq_[0].rec || pq_[1].rec || pq_[2].rec; }
static int pq_ped(uint32_t e) { return (e & PQ_PED) && pq_p != PQ_BASS; }   /* the pedal's event (the bass's: a glide) */
enum { PQC_REC, PQC_MUTE, PQC_UNDO, PQC_CLEAR };
static void pq_cmd(uint32_t op, uint32_t a) { fifo_put(&pqq, op | a << 8); }
static uint32_t pq_full(uint32_t p) { return p == PQ_ORGAN ? 3u : 1u; }   /* pq.mute, part p silent: 1, the organ's a bit
                                              * each manual's (1 the upper, 2 the lower: its PLAY the manual played's) */
static uint32_t pq_kbit(uint32_t k)          /* the mute bits a key answers to (the organ's: its manual's) */
{
    uint32_t lower = 0;
    if (pq_p != PQ_ORGAN)
        return 3u;
    b3_unkey(k, &lower);
    return 1u << lower;
}
static uint32_t pq_mbit(uint32_t e) { return pq_ped(e) ? 3u : pq_kbit(PQ_K(e)); }   /* (an event's) */
static fifo_t dqq;                           /* main loop -> audio: op | a << 8 | b << 16 */
enum { DQC_RUN, DQC_STOP, DQC_CUE, DQC_HIT, DQC_EKEY, DQC_ERASE, DQC_COPY, DQC_SONG, DQC_SCUE, DQC_ROLL, DQC_ROLLOFF,
       DQC_HUSH };
#ifdef PLAT_HOST
static uint32_t dq_clicks;                   /* (the host's: the metronome's beats, for tests/drumseq.txt) */
#endif

static void dq_cmd(uint32_t op, uint32_t a, uint32_t b) { fifo_put(&dqq, op | a << 8 | b << 16); }
static uint32_t dq_bar(const dq_pat_t *p) { return (uint32_t)p->num * (96u / DQ_BEAT[p->beat]); }   /* a measure's ticks */
static uint32_t dq_bars(const dq_pat_t *p) { return (p->len + dq_bar(p) - 1u) / dq_bar(p); }   /* the measures it runs over, a
                                              * part of one counted (meas: only what's set while it's empty) */
static void dq_defaults(dq_pat_t *p)         /* a new pattern's: the manual's 4/4, a measure, 50 %; recorded as played */
{
    p->n = p->prog = 0;
    p->num = 4;
    p->beat = DQ_BEAT4;
    p->meas = 1;
    p->swing = 0;
    p->ec = DQ_EC_NONE;
    p->len = dq_bar(p);
}
static int dq_can_swing(const dq_pat_t *p) { return p->beat == DQ_BEAT4; }
static float dq_sw(const dq_pat_t *p, uint32_t t)   /* a tick to when it plays: the off-beat 8th moved by the swing */
{
    const uint32_t q = t % 24u;
    float h;
    if (!p->swing || p->beat != DQ_BEAT4)
        return (float)t;
    h = 0.24f * (float)DQ_SWING[p->swing];
    return (float)(t - q) + (q < 12u ? (float)q * h / 12.0f : h + (float)(q - 12u) * (24.0f - h) / 12.0f);
}
static float dq_unsw(const dq_pat_t *p, float pos)   /* its way back: what the playhead's place is in ticks */
{
    float q, h, b;
    if (!p->swing || p->beat != DQ_BEAT4)
        return pos;
    b = (float)((uint32_t)pos / 24u * 24u);
    q = pos - b;
    h = 0.24f * (float)DQ_SWING[p->swing];
    return b + (q < h ? q * 12.0f / h : 12.0f + (q - h) * 12.0f / (24.0f - h));
}
/* a pool's one list (the drums', a part's): by events opened (open) or closed at abs, the list's events of esz bytes,
 * its used count, each pattern's start (stride bytes apart) but self's moved with them (an empty pattern has no place) */
static void pool_shift(void *ev, uint32_t esz, uint16_t *used, uint16_t *start, uint32_t stride, uint32_t self,
                       uint32_t abs, uint32_t by, int open)
{
    uint8_t *const e = (uint8_t *)ev;
    uint32_t i;
    if (open)
        __builtin_memmove(e + (abs + by) * esz, e + abs * esz, (*used - abs) * esz);
    else
        __builtin_memmove(e + abs * esz, e + (abs + by) * esz, (*used - abs - by) * esz);
    for (i = 0; i < DQ_NPAT; i++) {
        uint16_t *const st = (uint16_t *)((uint8_t *)start + i * stride);
        if (i != self && (open ? *st >= abs : *st > abs))
            *st = (uint16_t)(open ? *st + by : *st - by);
    }
    *used = (uint16_t)(open ? *used + by : *used - by);
    dq.dirty = 1;
}
static void dq_open(uint32_t abs, uint32_t by, const dq_pat_t *self)
{
    pool_shift(dqm.ev, sizeof dqm.ev[0], &dqm.used, &dqm.pat[0].start, sizeof dqm.pat[0], (uint32_t)(self - dqm.pat), abs, by, 1);
}
static void dq_close(uint32_t abs, uint32_t by, const dq_pat_t *self)
{
    pool_shift(dqm.ev, sizeof dqm.ev[0], &dqm.used, &dqm.pat[0].start, sizeof dqm.pat[0], (uint32_t)(self - dqm.pat), abs, by, 0);
}
static void dq_next(const dq_pat_t *p)       /* what's next on the way: a hit, a beat or the loop's end */
{
    float n = (float)p->len, t;
    if (dq.idx < p->n && (t = dq_sw(p, DQ_T(dqm.ev[p->start + dq.idx]))) < n)
        n = t;
    if ((dq.rec || pq_recording()) && dq.click_t < p->len && (float)dq.click_t < n)
        n = (float)dq.click_t;
    dq.next = n;
}
static void dq_remove(dq_pat_t *p, uint32_t i)
{
    dq_close(p->start + i, 1u, p);
    p->n--;
    if (dq.idx > i)
        dq.idx--;
}
static void dq_stop(void)
{
    dq.run = dq.hush = 0;
    dt_running = 0;
    dq.in_song = 0;
    dq.svol = 0;
    dq.cue = DQ_NONE;
}
static void dq_start(uint32_t g)
{
    uint32_t i;
    dq.cur = (uint8_t)g;
    dq.cue = DQ_NONE;
    dq.hush = 0;
    dq.in_song = 0;
    dt_pos = 0.0f;
    dt_abs = 0;
    dq.idx = dq.click_t = 0;
    for (i = 0; i < NDT; i++)
        dq.skip[i] = -1;
    dq_next(&dqm.pat[g]);
    dq.pass++;
    dq.run = 1;
    dt_running = 1;                          /* the clock master: an arp or a sequence playing starts over with it (TRANSPORT
                                              * off, DRUM MODS: left where it is) */
    if (eng.src != SRC_NONE && !set.dtrans_off)
        eng.src = SRC_RESTART;
}
/* a hit recorded (audio interrupt): to the nearest of the grid, into the loop; ahead of the playhead, not sounded this
 * pass (it was just played) */
static void dq_hit_in(uint32_t d, uint32_t acc)
{
    dq_pat_t *p;
    uint32_t i, t, e, v = 0, u = 0, grid;
    float at;
    if (!dq.run || dq.rec != DQR_REC || dq.cur >= DQ_NPAT)
        return;
    p = &dqm.pat[dq.cur];
    grid = 96u / DQ_EC[p->ec];
    t = ((uint32_t)(dq_unsw(p, dt_pos) + 0.5f) + grid / 2u) / grid * grid;
    if (t >= p->len)
        t = 0;
    if (p->prog >> d & 1u) {
        v = dt.vol[d];
        u = dt.tune[d];
        if (!v && !u)
            u = 1;
    }
    e = t | d << 19 | (acc ? 1u : 0u) << 23 | v << 24 | u << 28;
    for (i = 0; i < p->n && DQ_T(dqm.ev[p->start + i]) <= t; i++)
        if (DQ_T(dqm.ev[p->start + i]) == t && DQ_D(dqm.ev[p->start + i]) == d) {   /* (one there: this one instead) */
            dqm.ev[p->start + i] = e;
            dq.dirty = 1;
            return;
        }
    if (dqm.used >= DQ_HITS) {               /* FULL: no more recorded */
        dq.full = 1;
        return;
    }
    if (!p->n)                               /* (a pattern's first: at the pool's end, out of the others' way) */
        p->start = dqm.used;
    dq_open(p->start + i, 1u, p);
    dqm.ev[p->start + i] = e;
    p->n++;
    at = dq_sw(p, t);
    if (at <= dt_pos && i <= dq.idx)         /* (behind the playhead) */
        dq.idx++;
    else
        dq.skip[d] = (int32_t)t;
    dq_next(p);
}
static void dq_erase_key(uint32_t d)         /* a drum's key just pressed, erasing: a hit it just came too late for too */
{
    dq_pat_t *p;
    uint32_t i;
    float from;
    if (!dq.run || dq.cur >= DQ_NPAT)
        return;
    p = &dqm.pat[dq.cur];
    from = dt_pos - 2.0f;
    for (i = 0; i < p->n; i++) {
        const uint32_t e = dqm.ev[p->start + i];
        const float at = dq_sw(p, DQ_T(e));
        if (at > dt_pos)
            break;
        if (DQ_D(e) == d && at >= from) {
            dq_remove(p, i);
            i--;
        }
    }
    dq_next(p);
}
/* a song's next pattern: the steps up to it done (their volume and tempo changes, which accumulate over its loops, as the
 * manual); at its end, what's cued, or round again. 0: it stops here (an empty song, an empty pattern, a cue of 99) */
static int dq_song_walk(void)
{
    uint32_t guard;
    for (guard = 0; guard < 2u * DS_NSTEP + 2u; guard++) {
        const ds_song_t *t = &dsm.s[dq.song];
        const uint32_t c = dq.sstep < DS_NSTEP ? t->step[dq.sstep] : DS_END;
        if (c == DS_END) {
            if (dq.scue != DQ_NONE) {
                if (dq.scue >= DS_NSONG)
                    return 0;
                dq.song = dq.scue;
                dq.scue = DQ_NONE;
                dq.sstep = 0;
                if (dsm.s[dq.song].tempo)
                    dt.tempo = dsm.s[dq.song].tempo;
                continue;
            }
            if (!dq.sstep)
                return 0;
            dq.sstep = 0;
            continue;
        }
        dq.sstep++;
        if (c < DQ_NPAT + 1u) {
            if (c >= DQ_NPAT || (!dqm.pat[c].n && !pq_n(c)))
                return 0;
            dq.cur = (uint8_t)c;
            return 1;
        }
        if ((c & 0xE0u) == DS_VOL)
            dq.svol = (int16_t)clamp((int32_t)dq.svol + DS_VAL(c) * 8, -128, 127);
        else if ((c & 0xE0u) == DS_TEMPO)
            dt.tempo = DQ_TEMPO[clamp(dq_tempo_at(dt.tempo) + DS_VAL(c), 0, 90)];
    }
    return 0;
}
static void dq_song_start(uint32_t n)
{
    if (n >= DS_NSONG)
        return;
    dq.song = (uint8_t)n;
    dq.scue = DQ_NONE;
    dq.sstep = 0;
    dq.svol = 0;
    if (dsm.s[n].tempo)
        dt.tempo = dsm.s[n].tempo;
    if (dq_song_walk()) {
        dq_start(dq.cur);
        dq.in_song = 1;
    }
}
static const char *dq_copy_no(uint32_t a, uint32_t b)   /* why pattern a won't go onto b, to say; 0: it will */
{
    if (a >= DQ_NPAT || b >= DQ_NPAT || (!dqm.pat[a].n && !pq_n(a)))
        return "Nothing to copy";
    if (dqm.used + dqm.pat[a].n > DQ_HITS || pqm_[0].used + pqm_[0].n[a] > PQ_EV || pqm_[1].used + pqm_[1].n[a] > PQ_EV
        || pqm_[2].used + pqm_[2].n[a] > PQ_EV)
        return "Memory full";
    if ((dqm.pat[b].n ? dqm.pat[b].len : 0u) + dqm.pat[a].len > 0x7FFFFu)
        return "Pattern too long";
    return 0;
}
static void pq_copy(uint32_t a, uint32_t b, uint32_t off);
static void dq_copy(uint32_t a, uint32_t b)  /* pattern a onto b: empty, a copy, its settings too; else a after its hits
                                              * (the piano's part with it) */
{
    dq_pat_t *s = &dqm.pat[a], *d = &dqm.pat[b];
    uint32_t n, off, i, at;
    if (dq_copy_no(a, b))
        return;
    n = s->n;
    off = d->n || pq_n(b) ? d->len : 0u;
    {                                        /* (each part's: the audio's, pq_p kept) */
        const uint32_t was = pq_p;
        for (pq_p = 0; pq_p < PQ_NPART; pq_p++)
            pq_copy(a, b, off);
        pq_p = was;
    }
    if (d->n || off) {
        d->len = off + s->len;               /* (its time signature kept, as the manual) */
        d->prog |= s->prog;                  /* (a drum locked in a's, locked here from now on) */
    } else {
        const uint16_t st = d->start;
        *d = *s;
        d->start = st;
        d->n = 0;
        d->start = dqm.used;
    }
    at = d->start + d->n;
    dq_open(at, n, d);                       /* (s's place moves on if it's after: read from it after) */
    for (i = 0; i < n; i++) {
        const uint32_t e = dqm.ev[s->start + i];
        dqm.ev[at + i] = (e & ~0x7FFFFu) | (DQ_T(e) + off);
    }
    d->n = (uint16_t)(d->n + n);
}
/* the piano's part: the pool's one list, as the drums' (dq_open, dq_close) */
static void pq_open(uint32_t abs, uint32_t by, uint32_t self)
{
    pool_shift(pqm.ev, sizeof pqm.ev[0], &pqm.used, &pqm.start[0], sizeof pqm.start[0], self, abs, by, 1);
}
static void pq_close(uint32_t abs, uint32_t by, uint32_t self)
{
    pool_shift(pqm.ev, sizeof pqm.ev[0], &pqm.used, &pqm.start[0], sizeof pqm.start[0], self, abs, by, 0);
}
static void pq_del(uint32_t g, uint32_t i)
{
    pq_close(pqm.start[g] + i, 1u, g);
    pqm.n[g]--;
    if (g == pq.pat && pq.idx > i)
        pq.idx--;
}
static void pq_clear(uint32_t g)             /* pattern g's part erased (ERASE PATTERN) */
{
    if (pqm.n[g])
        pq_close(pqm.start[g], pqm.n[g], g);
    pqm.n[g] = 0;
    if (g == pq.pat)
        pq.idx = 0;
}
static void pq_clear_all(uint32_t g)         /* every part's (ERASE PATTERN: the audio's, pq_p kept) */
{
    const uint32_t was = pq_p;
    for (pq_p = 0; pq_p < PQ_NPART; pq_p++)
        pq_clear(g);
    pq_p = was;
}
static void pq_copy(uint32_t a, uint32_t b, uint32_t off)   /* a's part after b's, off ticks on (COPY PATTERN) */
{
    const uint32_t n = pqm.n[a];
    uint32_t i, at;
    if (!n || pqm.used + n > PQ_EV)
        return;
    if (!pqm.n[b])
        pqm.start[b] = pqm.used;
    at = pqm.start[b] + pqm.n[b];
    pq_open(at, n, b);                       /* (a's place moves on if it's after: read from it after) */
    for (i = 0; i < n; i++) {
        const uint32_t e = pqm.ev[pqm.start[a] + i] & ~PQ_NEW;
        pqm.ev[at + i] = (e & ~0x7FFFFu) | (DQ_T(e) + off);
    }
    pqm.n[b] = (uint16_t)(pqm.n[b] + n);
}
/* an event into pattern g's part, in time order (a note's Note Off and the pedal before a note at the same time): its
 * place, -1 full */
static int32_t pq_put(uint32_t g, uint32_t e)
{
    const uint32_t t = DQ_T(e), late = !pq_ped(e) && PQ_V(e), n = pqm.n[g];
    uint32_t i;
    if (pqm.used >= PQ_EV) {
        pq.full = 1;
        return -1;
    }
    if (!n)
        pqm.start[g] = pqm.used;
    for (i = 0; i < n; i++) {
        const uint32_t u = DQ_T(pqm.ev[pqm.start[g] + i]);
        if (u > t || (u == t && !late))
            break;
    }
    pq_open(pqm.start[g] + i, 1u, g);
    pqm.ev[pqm.start[g] + i] = e;
    pqm.n[g]++;
    if (g == pq.pat && (i < pq.idx || (i == pq.idx && dq_sw(&dqm.pat[g], t) <= dt_pos)))
        pq.idx++;                            /* (behind the playhead: not this pass) */
    return (int32_t)i;
}
static uint8_t pq_glide;                     /* (the bass's next Note On played legato: recorded so) */
static void pq_rec_on(uint32_t k, uint32_t v)
{
    const dq_pat_t *p = &dqm.pat[dq.cur];
    const float raw = dq_unsw(p, dt_pos);
    const uint32_t grid = 96u / DQ_EC[p->ec];
    uint32_t t = ((uint32_t)(raw + 0.5f) + grid / 2u) / grid * grid, i;
    if (t >= p->len)
        t = 0;
    if (!pq.any) {                           /* (the pass's first: the last pass with notes kept, this one's to undo) */
        for (i = 0; i < pqm.used; i++)
            pqm.ev[i] &= ~PQ_NEW;
        pq.any = 1;
        pq.commit++;
    }
    if (pq_put(dq.cur, t | k << 19 | (1u + (v - 1u) * 14u / 126u) << 26 | PQ_NEW | (pq_glide ? PQ_GLIDE : 0u)) < 0)   /* (velocity
                                              * 1..15) */
        return;
    if (dq_sw(p, t) > dt_pos)
        pq.skip[k] = (int32_t)t;             /* (ahead of the playhead: played already, live) */
    pq.on_t[k] = (int32_t)t;
    pq.on_at[k] = raw;
    pq.on_pass[k] = dq.pass;
    pq.on_new[k] = (uint8_t)pq.commit;
}
static void pq_rec_off(uint32_t k, int at_end)   /* its Note Off as long after as it was held (at_end: the pattern's end) */
{
    const dq_pat_t *p = &dqm.pat[pq.pat];
    float dur;
    uint32_t t;
    if (pq.on_t[k] < 0 || pq.pat >= DQ_NPAT)
        return;
    dur = at_end ? (float)p->len : dq_unsw(p, dt_pos) - pq.on_at[k] + (float)(dq.pass - pq.on_pass[k]) * (float)p->len;
    t = (uint32_t)pq.on_t[k] + (uint32_t)fm_clampf(dur, 1.0f, (float)p->len - 1.0f);
    if (at_end)
        t = p->len - 1u;
    pq_put(pq.pat, (t % p->len) | k << 19 | (pq.on_new[k] == (uint8_t)pq.commit ? PQ_NEW : 0u));
    pq.on_t[k] = -1;
}
static void pq_rec_ends(int at_end)          /* the keys still held: their Note Offs (recording off, the pattern's change) */
{
    uint32_t k;
    for (k = 0; k < 128u; k++)
        pq_rec_off(k, at_end);
}
/* a piano key or its channel's note (audio interrupt, midi_in): recorded as it's on; erasing, held, not sounded (0) */
static int pq_key(uint32_t note, uint32_t vel)
{
    if (note > 127u) {                       /* (NOTE_ALL_OFF: the octave changed) */
        pq.held[0] = pq.held[1] = pq.held[2] = pq.held[3] = 0;
        return 1;
    }
    if (pq.rec == PQR_ERASE) {
        if (vel)
            pq.held[note >> 5] |= 1u << (note & 31u);
        else
            pq.held[note >> 5] &= ~(1u << (note & 31u));
        return 0;
    }
    if (pq.rec == PQR_REC && dq.run && dq.cur < DQ_NPAT && dq.cur == pq.pat) {
        if (vel)
            pq_rec_on(note, vel);
        else
            pq_rec_off(note, 0);
    }
    return 1;
}
static void pq_cc(uint32_t c, uint32_t v)    /* the sustain pedal, recorded as it's on */
{
    const dq_pat_t *p;
    uint32_t t;
    if (c != 64u || pq.rec != PQR_REC || !dq.run || dq.cur >= DQ_NPAT || dq.cur != pq.pat)
        return;
    p = &dqm.pat[dq.cur];
    t = (uint32_t)(dq_unsw(p, dt_pos) + 0.5f);
    pq_put(dq.cur, (t < p->len ? t : 0u) | (v >= 64u ? 1u : 0u) << 19 | PQ_PED);
}
static void pq_out(uint32_t st, uint32_t k, uint32_t v)   /* MIDI out on its instrument's channel (GLO MIDI CHANNELS) */
{
    uint32_t lower = 0;
    const uint32_t n = pq_p == PQ_ORGAN ? b3_unkey(k, &lower) : k;   /* (the organ's: its key code, its manual's channel) */
    const uint32_t c = pq_p == PQ_ORGAN ? (lower ? l_ch(set.b3_lchan) : o_ch(set.b3_chan))
                     : pq_p == PQ_BASS ? set.chan : set.rmi_chan, ch = c == CH_ALL ? 1u : c;
    if (ch && plat_midi_out_room(TO_USB | TO_BLE) >= 2u)
        plat_midi_send(st >> 4 | (st | (ch - 1u)) << 8 | n << 16 | v << 24, TO_USB | TO_BLE);
}
static void bq_sound(uint32_t k, uint32_t v, int glide);
static void pq_sound(uint32_t k, uint32_t v, int glide)   /* a note on its instrument: the piano's (and ROUTE's), the
                                              * organ's, the bass's (glide: legato, the bass's) */
{
    if (pq_p == PQ_BASS) {
        bq_sound(k, v, glide);
        return;
    }
#if BS2_B3
    if (pq_p) {
        o_note(k, v);
        return;
    }
#endif
    rmi_route(k, v);
}
static void pq_hush_m(uint32_t m)            /* what it sounds let go, of the mute bits m (the organ's: those manuals) */
{
    uint32_t k;
    for (k = 0; k < 128u; k++)
        if ((pq.sound[k >> 5] >> (k & 31u) & 1u) && (pq_kbit(k) & m)) {
            pq_sound(k, 0, 0);
            pq_out(0x80u, k, 0);
            pq.sound[k >> 5] &= ~(1u << (k & 31u));
        }
    if (pq.ped && pq_p == PQ_PIANO)
        rmi_cc(64, 0);
    pq.ped = 0;
}
static void pq_hush(void) { pq_hush_m(3u); }   /* (all it sounds) */
static void pq_play(uint32_t e)
{
    const uint32_t k = PQ_K(e), b = 1u << (k & 31u);
    if (pq_ped(e)) {
        pq.ped = (uint8_t)(k & 1u);
        if (pq_p == PQ_PIANO)                /* (the piano's pedal; the organ has none) */
            rmi_cc(64, pq.ped ? 127u : 0u);
    } else if (PQ_V(e)) {
        if (pq.skip[k] == (int32_t)DQ_T(e)) {
            pq.skip[k] = -1;
            return;
        }
        pq_sound(k, PQ_V(e) * 8u + 7u, (e & PQ_GLIDE) != 0u);
        pq_out(0x90u, k, PQ_V(e) * 8u + 7u);
        pq.sound[k >> 5] |= b;
    } else if (pq.sound[k >> 5] & b) {
        pq_sound(k, 0, 0);
        pq_out(0x80u, k, 0);
        pq.sound[k >> 5] &= ~b;
    }
}
static void pq_erase_at(uint32_t g, uint32_t i)   /* a note erased (its key held as the loop passes it): its Note Off too */
{
    const uint32_t k = PQ_K(pqm.ev[pqm.start[g] + i]);
    uint32_t j, m;
    pq_del(g, i);
    for (m = 0, j = i; m < pqm.n[g]; m++, j = j + 1u < pqm.n[g] ? j + 1u : 0u) {
        const uint32_t e = pqm.ev[pqm.start[g] + j];
        if (!pq_ped(e) && !PQ_V(e) && PQ_K(e) == k) {
            pq_del(g, j);
            return;
        }
    }
}
static void pq_undo(uint32_t m)              /* the last pass with notes taken back (the organ's: of the manuals of the
                                              * mute bits m) */
{
    uint32_t g, i;
    pq_hush_m(m);
    for (g = 0; g < DQ_NPAT; g++)
        for (i = 0; i < pqm.n[g];)
            if ((pqm.ev[pqm.start[g] + i] & PQ_NEW) && (pq_mbit(pqm.ev[pqm.start[g] + i]) & m))
                pq_del(g, i);
            else
                i++;
    for (i = 0; i < 128u; i++)
        pq.on_t[i] = -1;
    pq.any = 0;
    if (pq.pat < DQ_NPAT) {                  /* (where the playhead is again) */
        const dq_pat_t *p = &dqm.pat[pq.pat];
        for (pq.idx = 0; pq.idx < pqm.n[pq.pat] && dq_sw(p, DQ_T(pqm.ev[pqm.start[pq.pat] + pq.idx])) <= dt_pos; pq.idx++)
            ;
    }
}
/* a block's start (audio interrupt, before the piano's block: its notes the piano's at once): what the main loop asked;
 * the part along with the drums' pass, up to their playhead */
static void pq_block1(void)
{
    uint32_t c;
    while (fifo_get(&pqq, &c))
        switch (c & 0xFFu) {
        case PQC_REC:
            if (pq.rec == PQR_REC && (c >> 8) != PQR_REC)
                pq_rec_ends(0);
            pq.held[0] = pq.held[1] = pq.held[2] = pq.held[3] = 0;
            pq.rec = (uint8_t)(c >> 8);
            pq.any = 0;
            break;
        case PQC_MUTE:                       /* (what's newly muted let go) */
            if ((c >> 8) & ~(uint32_t)pq.mute)
                pq_hush_m((c >> 8) & ~(uint32_t)pq.mute);
            pq.mute = (uint8_t)(c >> 8);
            break;
        case PQC_UNDO:
            pq_undo(c >> 8 ? c >> 8 : 3u);
            break;
        case PQC_CLEAR:                      /* (a pattern's part, whole: SEQ held; the organ's, the manual's of the mute
                                              * bits given) */
            if ((c >> 8 & 0xFFu) < DQ_NPAT) {
                const uint32_t g = c >> 8 & 0xFFu, m = c >> 16 ? c >> 16 : 3u;
                uint32_t k;
                if (g == pq.pat)
                    pq_hush_m(m);
                if (m == 3u)
                    pq_clear(g);
                else
                    for (k = 0; k < pqm.n[g];)
                        if (pq_mbit(pqm.ev[pqm.start[g] + k]) & m)
                            pq_del(g, k);
                        else
                            k++;
                for (k = 0; k < 128u; k++)
                    pq.on_t[k] = pq.skip[k] = -1;
            }
            break;
        default:
            break;
        }
    if (!dq.run || dq.cur >= DQ_NPAT) {      /* stopped: let go, the next run a new pass */
        if (pq.rec == PQR_REC)
            pq_rec_ends(0);
        pq_hush();
        pq.pass = dq.pass;
        pq.idx = pq.pat < DQ_NPAT ? pqm.n[pq.pat] : 0u;
        return;
    }
    if (dq.pass != pq.pass) {                /* a pass begun: the last one's end played; another pattern, its notes let go */
        if (pq.pat < DQ_NPAT)
            while (pq.idx < pqm.n[pq.pat]) {
                const uint32_t e = pqm.ev[pqm.start[pq.pat] + pq.idx++];
                if (!(pq.mute & pq_mbit(e)))
                    pq_play(e);
            }
        if (pq.pat != dq.cur) {
            if (pq.rec == PQR_REC)
                pq_rec_ends(1);
            pq_hush();
        }
        pq.pass = dq.pass;
        pq.pat = dq.cur;
        pq.idx = 0;
        pq.any = 0;
    }
    {
        const dq_pat_t *p = &dqm.pat[pq.pat];
        while (pq.idx < pqm.n[pq.pat]) {
            const uint32_t e = pqm.ev[pqm.start[pq.pat] + pq.idx], k = PQ_K(e);
            if (dq_sw(p, DQ_T(e)) > dt_pos)
                break;
            if (pq.rec == PQR_ERASE && !pq_ped(e) && PQ_V(e) && (pq.held[k >> 5] >> (k & 31u) & 1u)) {
                pq_erase_at(pq.pat, pq.idx);
                continue;
            }
            pq.idx++;
            if (!(pq.mute & pq_mbit(e)))
                pq_play(e);
        }
    }
}
static void pq_block(void)                   /* each part's, its own pq_p (the main loop's left as it was) */
{
    const uint32_t was = pq_p;
    for (pq_p = 0; pq_p < PQ_NPART; pq_p++)
        pq_block1();
    pq_p = was;
}
/* MIDI out, the drums' channel (GLO DRUMS; ALL: on 1, OFF: none): the 400's map, DT_*'s order (dt_note's the way in) */
static const uint8_t DT_OUT[NDT] = {36, 38, 37, 41, 45, 49, 51, 42, 46, 39, 54, 56, 58};
#define DQ_GATE 6u                           /* a pattern's hit: its Note Off this many blocks on (about 35 ms) */
static uint8_t dq_gate[NDT], dq_gch[NDT];    /* the blocks till each one's owed, its channel */
/* a pattern's hit out at the level it's played: its velocity what plays that level again here (dt_level): 119 a hit at
 * full volume, an accent 120 up (audio interrupt) */
static void dq_out(uint32_t d, uint32_t level)
{
    const uint32_t ch = set.dchan == CH_ALL ? 1u : set.dchan;
    uint32_t i, owed = 0, v = level * 119u / 175u;
    if (!ch || !level)
        return;
    for (i = 0; i < NDT; i++)
        owed += dq_gate[i] != 0u;
    if (plat_midi_out_room(TO_USB | TO_BLE) < owed + 2u)   /* (no room for its Note Off too: not sent) */
        return;
    if (dq_gate[d])                          /* (again before the last's Note Off: that first) */
        plat_midi_send(0x08u | (0x80u | (dq_gch[d] - 1u)) << 8 | (uint32_t)DT_OUT[d] << 16, TO_USB | TO_BLE);
    plat_midi_send(0x09u | (0x90u | (ch - 1u)) << 8 | (uint32_t)DT_OUT[d] << 16 | (v > 127u ? 127u : v ? v : 1u) << 24,
                   TO_USB | TO_BLE);
    dq_gate[d] = DQ_GATE;
    dq_gch[d] = (uint8_t)ch;
}
/* its next thing's come (audio interrupt): the hits due, the metronome, the loop's end and what's cued */
static void dq_step(void)
{
    dq_pat_t *p = &dqm.pat[dq.cur];
    for (;;) {
        while (dq.idx < p->n) {
            const uint32_t e = dqm.ev[p->start + dq.idx], d = DQ_D(e);
            if (dq_sw(p, DQ_T(e)) > dt_pos)
                break;
            if (dq.rec == DQR_ERASE && (dq.held >> d & 1u)) {   /* (the manual's: held as the loop passes them) */
                dq_remove(p, dq.idx);
                continue;
            }
            dq.idx++;
            if (dq.skip[d] == (int32_t)DQ_T(e))
                dq.skip[d] = -1;
            else if (d < NDT && !dq.hush) {
                const uint32_t pr = (e >> 24) != 0u, v = pr ? DQ_V(e) : dt.vol[d], u = pr ? DQ_U(e) : dt.tune[d];
                const uint32_t l = (uint32_t)clamp((int32_t)((175u + (DQ_A(e) ? 80u : 0u)) * v / 15u) + (v ? dq.svol : 0), 0, 255);
                dt_hit(d, u, l);
                dq_out(d, l);
            }
        }
        if ((dq.rec || pq_recording()) && dq.click_t < p->len && (float)dq.click_t <= dt_pos) {   /* on each beat, the loop's first
                                              * accented (the piano's recording too) */
            dq.click = dq.click_t ? 0.7f : 1.0f;
            dq.click_inc = (dq.click_t ? 1600.0f : 2400.0f) / BS2_RATE;
            dq.click_g = (float)dt.metro * (1.4f / 127.0f);
            dq.click_ph = 0.0f;
#ifdef PLAT_HOST
            dq_clicks++;
#endif
        }
        if (dq.click_t <= dt_pos)
            dq.click_t = ((uint32_t)dt_pos / (96u / DQ_BEAT[p->beat]) + 1u) * (96u / DQ_BEAT[p->beat]);
        if (dt_pos < (float)p->len)
            break;
        dt_pos -= (float)p->len;             /* the loop's end: on, or what's cued, or stopped there */
        dt_abs += p->len;
        dq.idx = dq.click_t = 0;
        dq.pass++;
        if (dq.in_song) {                    /* (a song: its next step) */
            if (!dq_song_walk()) {
                dq_stop();
                return;
            }
            p = &dqm.pat[dq.cur];
        } else if (dq.cue != DQ_NONE) {
            if (dq.cue >= DQ_NPAT) {
                dq_stop();
                return;
            }
            dq.cur = dq.cue;
            dq.cue = DQ_NONE;
            p = &dqm.pat[dq.cur];
        }
        if (!p->n && !pq_n(dq.cur) && !dq.rec && !pq_recording()) {   /* (an empty one, or all its hits erased; the piano's
                                              * part counts) */
            dq_stop();
            return;
        }
        if (dt_pos >= (float)p->len)         /* (a shorter one, a tick's worth: from its top) */
            dt_abs += (uint32_t)(dt_pos + 0.5f), dt_pos = 0.0f;
    }
    dq_next(p);
}
/* the roll key: the drum again and again at the roll's rate (the list's ROLL), as if played: recorded too */
/* the drums' tempo on their own clock: MIDI clock's as measured while it leads (recording with it stopped, a roll), else
 * theirs */
static float dq_bpm(void) { return ext_clock() && eng.ext_bpm > 0.0f ? eng.ext_bpm : (float)dt.tempo; }
static float dq_roll_grid(void)
{
    return (float)DQ_ROLL[set.droll < DQ_NROLL ? set.droll : DQ_ROLL_DEF];
}
static void dq_roll_hit(void)
{
    const uint32_t d = dq.roll_d, l = dt_level(d, dq.roll_v, dq.roll_a);
    if (dq.rec == DQR_ERASE)
        return;
    dt_hit(d, dt.tune[d], l);
    dq_out(d, l);
    if (!dq.roll_mo)
        dq_hit_in(d, dq.roll_a);
}
static void dq_roll_on(uint32_t d, uint32_t b)
{
    const int was = dq.roll;
    dq.roll = 1, dq.roll_d = (uint8_t)d, dq.roll_v = (uint8_t)(b & 0x7Fu), dq.roll_a = (uint8_t)(b >> 7 & 1u);
    dq.roll_mo = (uint8_t)(b >> 8 & 1u);
    if (was)                                 /* (another drum tapped as it rolls: that one's, in time) */
        return;
    dq.roll_g = dq_roll_grid();
    dq.roll_inc = dq_bpm() * (24.0f / 60.0f / BS2_RATE);
    dq.roll_t = dq.run ? dt_pos - dq.roll_g * (float)(uint32_t)(dt_pos / dq.roll_g) : 0.0f;   /* (running: on the pattern's grid) */
    if (dq.roll_t < dq.roll_g / 2.0f)        /* (now, unless the grid's next is nearer) */
        dq_roll_hit();
}
static inline void dq_sample(void)           /* each sample (audio interrupt) */
{
    if (dq.run) {
        dt_pos += dq.inc;
        if (dt_pos >= dq.next)
            dq_step();
    }
    if (dq.roll && (dq.roll_t += dq.roll_inc) >= dq.roll_g) {
        dq.roll_t -= dq.roll_g;
        dq_roll_hit();
    }
}
static inline float dq_click_next(void)      /* the metronome, its beats a short square's */
{
    if (dq.click < 0.002f)
        return 0.0f;
    dq.click *= 0.9977f;                     /* (about 10 ms) */
    dq.click_ph += dq.click_inc;
    if (dq.click_ph >= 1.0f)
        dq.click_ph -= 1.0f;
    return (dq.click_ph < 0.5f ? dq.click : -dq.click) * dq.click_g;
}
/* a block's start (audio interrupt): what the main loop asked; the clock: MIDI's while it leads and comes (recording
 * too: a pattern recorded in a band keeps the band's time), else the drums' own at dq_bpm */
static void dq_block(void)
{
    uint32_t c;
    const uint32_t x = dq.ext;
    dq.ext -= x;
    for (c = 0; c < NDT; c++)                /* (the pattern's hits' Note Offs) */
        if (dq_gate[c] && !--dq_gate[c])
            plat_midi_send(0x08u | (0x80u | (dq_gch[c] - 1u)) << 8 | (uint32_t)DT_OUT[c] << 16, TO_USB | TO_BLE);
    while (fifo_get(&dqq, &c)) {
        const uint32_t a = c >> 8 & 0xFFu, b = c >> 16 & 0xFFu;
        switch (c & 0xFFu) {
        case DQC_RUN:
            if (a < DQ_NPAT)
                dq_start(a);
            break;
        case DQC_STOP:
            dq_stop();
            break;
        case DQC_SONG:
            dq_song_start(a);
            break;
        case DQC_SCUE:
            dq.scue = (uint8_t)a;
            break;
        case DQC_CUE:
            dq.cue = (uint8_t)a;
            break;
        case DQC_HIT:
            dq_hit_in(a, b);
            break;
        case DQC_ROLL:
            dq_roll_on(a, b);
            break;
        case DQC_ROLLOFF:
            dq.roll = 0;
            break;
        case DQC_HUSH:
            dq.hush = (uint8_t)a;
            break;
        case DQC_EKEY:
            dq_erase_key(a);
            break;
        case DQC_ERASE:
            if (a < DQ_NPAT) {
                if (dqm.pat[a].n)
                    dq_close(dqm.pat[a].start, dqm.pat[a].n, &dqm.pat[a]);
                pq_clear_all(a);
                dq_defaults(&dqm.pat[a]);
                dq.full = 0;
                dq.dirty = 1;
            }
            break;
        case DQC_COPY:
            dq_copy(a, b);
            dq.dirty = 1;
            break;
        default:
            break;
        }
    }
    if (ext_clock() && (!dq.rec || eng.ext_age < EXT_HOLD)) {   /* (recording too while the clock comes: a pattern
                                              * recorded in a band keeps the band's time) */
        dq.inc = 0.0f;
        if (dq.run) {
            dt_pos += (float)x;
            if (dt_pos >= dq.next)
                dq_step();
        }
    } else {
        dq.inc = dq_bpm() * (24.0f / 60.0f / BS2_RATE);
    }
    if (dq.roll) {
        dq.roll_g = dq_roll_grid();
        dq.roll_inc = dq_bpm() * (24.0f / 60.0f / BS2_RATE);
    }
    dt_lock_h = set.dswing_lock && dq.run && dq.cur < DQ_NPAT ? 0.24f * (float)DQ_SWING[dqm.pat[dq.cur].swing] : 0.0f;
    if (dq.run && dq.cur < DQ_NPAT)          /* (RECORD MODE just on: its metronome) */
        dq_next(&dqm.pat[dq.cur]);
}

/* saved whole, a store object a slice (a slice unchanged is not written: its sectors' erase stops the audio a moment) */
#define DQ_NOBJ 5u
#define DS_NOBJ 3u
#define PQ_NOBJ 4u
_Static_assert(sizeof(pq_mem_t) <= PQ_NOBJ * PLAT_STORE_MAX, "the piano's parts fit their store objects");
static const uint8_t PQ_OBJ[PQ_NPART] = {OBJ_PQ0, OBJ_OQ0, OBJ_BQ0};   /* (each part's first object) */
static uint32_t dq_sum[DQ_NOBJ], ds_sum[DS_NOBJ], pq_sum[PQ_NPART][PQ_NOBJ];
static uint32_t dq_hash(const uint8_t *s, uint32_t n)
{
    uint32_t h = 2166136261u;
    while (n--)
        h = (h ^ *s++) * 16777619u;
    return h;
}
static int dq_load(void *mem, uint32_t sz, uint32_t obj, uint32_t *sum, uint32_t nobj)   /* 1: every slice read */
{
    uint32_t i, at = 0;
    int ok = 1;
    for (i = 0; i < nobj && at < sz; i++) {
        const uint32_t n = sz - at < PLAT_STORE_MAX ? sz - at : PLAT_STORE_MAX;
        if (plat_store_load(obj + i, (uint8_t *)mem + at, n) != (int)n)
            ok = 0;
        else
            sum[i] = dq_hash((uint8_t *)mem + at, n);
        at += n;
    }
    return ok;
}
static int dq_store(const void *mem, uint32_t sz, uint32_t obj, uint32_t *sum, uint32_t nobj)   /* 0: done */
{
    uint32_t i, at = 0;
    for (i = 0; i < nobj && at < sz; i++) {
        const uint32_t n = sz - at < PLAT_STORE_MAX ? sz - at : PLAT_STORE_MAX;
        const uint32_t h = dq_hash((const uint8_t *)mem + at, n);
        if (h != sum[i]) {
            if (store_save(obj + i, (const uint8_t *)mem + at, n) != 0)
                return 1;
            sum[i] = h;
        }
        at += n;
    }
    return 0;
}
static void dsong_clear(ds_song_t *t)
{
    uint32_t i;
    t->tempo = 0;
    for (i = 0; i < DS_NSTEP; i++)
        t->step[i] = DS_END;
}
static uint32_t ds_end(const ds_song_t *t)   /* where its end step is */
{
    uint32_t i = 0;
    while (i < DS_NSTEP && t->step[i] != DS_END)
        i++;
    return i;
}
static const char *ds_copy_no(uint32_t a, uint32_t b)   /* why song a won't go onto b, to say; 0: it will */
{
    if (a >= DS_NSONG || b >= DS_NSONG || !ds_end(&dsm.s[a]))
        return "Nothing to copy";
    if (ds_end(&dsm.s[b]) + ds_end(&dsm.s[a]) + 1u > DS_NSTEP)   /* (its end's a step too) */
        return "Song too long";
    return 0;
}
static void ds_copy(uint32_t a, uint32_t b)  /* song a onto b: empty, a copy, its first tempo too; else a after its steps */
{
    const ds_song_t *t = &dsm.s[a];
    ds_song_t *d = &dsm.s[b];
    const uint32_t end = ds_end(t), de = ds_end(d);
    uint32_t i;
    if (ds_copy_no(a, b))
        return;
    if (!de)
        d->tempo = t->tempo;
    for (i = 0; i < end; i++)
        d->step[de + i] = t->step[i];
    dq.dirty = 1;
}
static void dq_init(void)
{
    uint32_t i;
    int ok = dq_load(&dqm, (uint32_t)sizeof dqm, OBJ_DQ0, dq_sum, DQ_NOBJ);
    if (ok && dqm.magic == DQ_MAGIC1) {      /* (from then: each to as played, the cymbals to their new level) */
        for (i = 0; i < DQ_NPAT; i++)
            dqm.pat[i].ec = DQ_EC_NONE;
        if (dqm.vol[DT_CRASH] == 15u)
            dqm.vol[DT_CRASH] = DT_CYM_VOL;
        if (dqm.vol[DT_RIDE] == 15u)
            dqm.vol[DT_RIDE] = DT_CYM_VOL;
        dqm.magic = DQ_MAGIC;
    }
    if (ok && dqm.magic == DQ_MAGIC) {
        uint32_t sum = 0;                    /* (never trusted as read: a record from before the tempo has its count where
                                              * the tempo is now; the tempo's own range, the hits counted) */
        for (i = 0; i < DQ_NPAT; i++)
            sum += dqm.pat[i].n;
        dqm.used = (uint16_t)(sum <= DQ_HITS ? sum : DQ_HITS);
        if (dqm.tempo < 40u || dqm.tempo > 250u)
            dqm.tempo = 0;
        for (i = 0; i < NDT; i++) {
            dt.vol[i] = dqm.vol[i];
            dt.tune[i] = dqm.tune[i];
        }
        dt.metro = dqm.metro;
        dt.master = dqm.master;
        if (dqm.tempo)
            dt.tempo = dqm.tempo;
    } else {
        for (i = 0; i < DQ_NOBJ; i++)
            dq_sum[i] = 0;
        dqm.magic = DQ_MAGIC;
        dqm.used = 0;
        for (i = 0; i < DQ_NPAT; i++) {
            dqm.pat[i].start = 0;
            dq_defaults(&dqm.pat[i]);
        }
    }
    if (!dq_load(&dsm, (uint32_t)sizeof dsm, OBJ_DS0, ds_sum, DS_NOBJ) || dsm.magic != DSONG_MAGIC) {
        for (i = 0; i < DS_NOBJ; i++)
            ds_sum[i] = 0;
        dsm.magic = DSONG_MAGIC;
        for (i = 0; i < DS_NSONG; i++)
            dsong_clear(&dsm.s[i]);
    }
    for (pq_p = 0; pq_p < PQ_NPART; pq_p++) {   /* (each part: its objects, its own sums) */
    if (!dq_load(&pqm, (uint32_t)sizeof pqm, PQ_OBJ[pq_p], pq_sum[pq_p], PQ_NOBJ) || pqm.magic != PQ_MAGIC) {   /* (the piano's
                                              * parts: none before them) */
        for (i = 0; i < PQ_NOBJ; i++)
            pq_sum[pq_p][i] = 0;
        pqm.magic = PQ_MAGIC;
        for (i = 0; i < DQ_NPAT; i++)
            pqm.start[i] = pqm.n[i] = 0;
    }
    {
        uint32_t sum = 0;
        for (i = 0; i < DQ_NPAT; i++)
            sum += pqm.n[i];
        pqm.used = (uint16_t)(sum <= PQ_EV ? sum : PQ_EV);
    }
    for (i = 0; i < 128u; i++)
        pq.skip[i] = pq.on_t[i] = -1;
    pq.pat = DQ_NONE;
    }
    pq_p = 0;
    dq.cue = dq.scue = dq.sel_song = DQ_NONE;
    dq.cur = 0;
}
static int dq_save(void)                     /* 0: done (stopped: the main loop's alone) */
{
    uint32_t i;
    for (i = 0; i < NDT; i++) {
        dqm.vol[i] = mo.hv[MO_DVOL + i];     /* (the knobs' own, under the motion loop's sweep) */
        dqm.tune[i] = mo.hv[MO_DTUNE + i];
    }
    dqm.metro = dt.metro;
    dqm.master = mo.hv[MO_MIX + 1];     /* (as the hand left it: MIX HOME's DRUMS level under the motion loop's) */
    dqm.tempo = dt.tempo;
    if (dq_store(&dqm, (uint32_t)sizeof dqm, OBJ_DQ0, dq_sum, DQ_NOBJ) || dq_store(&dsm, (uint32_t)sizeof dsm, OBJ_DS0, ds_sum, DS_NOBJ)
        || dq_store(&pqm_[0], (uint32_t)sizeof pqm_[0], OBJ_PQ0, pq_sum[0], PQ_NOBJ)
        || dq_store(&pqm_[1], (uint32_t)sizeof pqm_[1], OBJ_OQ0, pq_sum[1], PQ_NOBJ)
        || dq_store(&pqm_[2], (uint32_t)sizeof pqm_[2], OBJ_BQ0, pq_sum[2], PQ_NOBJ))
        return 1;
    dq.dirty = 0;
    return 0;
}
