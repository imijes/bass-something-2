/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Charles Vestal
 * Copyright (C) 2026 John Brown */
/* Bass Something 2: started from fm1-base's template; its voice now a saw or square oscillator through an ADSR. */
/* The template app: every control on the screen as it arrives, by the name the app knows it by (plat.h B_*, EN_*,
 * the keys), and a few of them doing something: the keys play a voice and go out over USB-MIDI (MIDI in plays it
 * too), OCT- / OCT+ set the octave, PRESET the wave, MASTER the volume, SAVE stores the settings; the keys are
 * played with velocity and pressure (lib/touch.h), shown on them. One of each thing the platform offers, kept short. Part of the unity build (device/unity.c, host/plat_host.c), after the platform:
 * gfx.c and announce.c are in scope. */
#include <stddef.h>
#include "fastmath.h"
#if defined(FM1B_BLE_OWN) && !defined(PLAT_HOST)
/* the two the compiler calls on its own (mo_del's shift, a text's length) and JieLi's libraries gave; the own
 * Bluetooth stack links none of them (bsp/chip/libc.c has memcpy, memset, memcmp) */
void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *a = d;
    const unsigned char *b = s;
    if (a < b)
        while (n--)
            *a++ = *b++;
    else
        while (n--)
            a[n] = b[n];
    return d;
}
size_t strlen(const char *s)
{
    const char *p = s;
    while (*p)
        p++;
    return (size_t)(p - s);
}
#endif

#define SET_MAGIC 0x54504C31u            /* "TPL1": the settings record; another magic loads defaults */
typedef struct {
    uint32_t magic;
    int8_t octave;                       /* -2 .. +2 */
    uint8_t slot;                        /* the patch played (bank_t), 0..NSLOTS-1 (was the wave: 0 or 1) */
    uint8_t ble_off;                     /* Bluetooth switched off (GLO MIDI); 0, the default: on */
    /* the GLO pages' (a record of the first eight bytes, before them: these from the defaults) */
    uint8_t chan;                        /* MIDI channel in and out: CH_OFF, 1..16, CH_ALL (in any; out on 1) */
    uint8_t local;                       /* the keys play the voice (0: their MIDI out alone) */
    uint8_t at_out;                      /* the keys' pressure out as poly aftertouch */
    uint8_t clk_out;                     /* MIDI clock out at the tempo, and start / stop at PLAY (not while following) */
    int8_t tune;                         /* the master tune, cents: -50 .. +50 */
    uint8_t clock;                       /* CLK_*: what the arp and the sequencer follow */
    uint8_t vcurve;                      /* VC_*: the keys' velocity, softer or harder */
    uint8_t cc_chan;                     /* the sound's knobs from MIDI CC (CC_MAP): CH_OFF, 1..16, CH_ALL; apart from
                                          * chan (the notes) */
    seqmem_t mem[NSEQ];                  /* the Bass Station II's four sequences: kept with the settings (glo_keep),
                                          * apart from the patches; the arp's OCTAVES in REC and PLAY picks one into
                                          * the patch, recording writes both */
    uint8_t spk;                         /* SPEAKER (GLO AUDIO): SPK_*, 0 FLAT (was a byte of padding, stored as 0) */
    uint8_t knobs;                       /* KN_*: how far a knob goes as it turns faster (knob_accel) */
    uint8_t hints;                       /* Hints (GLO DISPLAY): a few words on what each control does, as it's used */
    uint8_t pop;                         /* the pop-ups' time (GLO DISPLAY): pop_d's order, 1.5 s stored as 0 */
    uint8_t zoom_off;                    /* KNOB ZOOM (GLO DISPLAY): 0 AUTO, 1 OFF (was a spare byte, 0: AUTO in older
                                          * records) */
    uint8_t dchan;                       /* Drum Something's MIDI channel in and out (GLO DRUMS): as chan, its own: the
                                          * drums and the synth are two devices on one MIDI network */
    uint8_t dcc_chan;                    /* the drums' CCs (bs2_drum.c's dt_cc) in: as cc_chan */
    uint8_t dswing_lock;                 /* Swing Lock (DRUM MODS): the bass's swing the running pattern's (was spare, 0: off) */
    uint8_t dtrans_off;                  /* TRANSPORT (DRUM MODS) off: the drums' run and stop leave the bass alone (was spare,
                                          * 0: on, as MIDI's start and stop) */
    uint8_t droll;                       /* the drums' roll: its rate, DQ_ROLL's (older records: settings_defaults') */
    uint8_t bvol_off;                    /* the bass's own volume (the MASTER page's Volume, SELECT), under full: 127 - it
                                          * (stored so: older records' spare 0, full) */
    uint8_t rvol_off;                    /* the RMI's own volume, as bvol_off (its faceplate's fader) */
    uint8_t usb_host;                    /* USB HOST (GLO CONNECT): the port a MIDI host; never kept on (off at every start:
                                          * set_load), so the computer always finds it after a power-off (was spare, 0) */
    uint8_t rmi_tabs;                    /* the RMI's tone tablets down, a bit each, RT_* (PIANO PANEL: SEL the
                                          * tablet, PRESET it on or off; older records: settings_defaults', PIANO) */
    uint8_t rmi_organ, rmi_accent;       /* its ORGAN MODE and ACCENTER tablets: 0 up, 1 down */
    uint8_t rmi_bass;                    /* its BASS slider: the bass boost, 0..127 (64, the middle: none) */
    uint8_t spare5[1];                   /* (once the RMI's own velocity; its touch is GLO CONTROLS' now) */
    uint8_t se_send_b3;                  /* the organ's send into the Space Echo, 0..127 (was spare, 0) */
    uint8_t spare5b[6];
    uint8_t se_mode;                     /* the Space Echo (its HOME mode's pages): MODE SELECTOR, 0..11 (modes 1..12) */
    uint8_t se_rate, se_int, se_echo, se_rev;   /* REPEAT RATE, INTENSITY, ECHO VOLUME, REVERB VOLUME, 0..127 */
    uint8_t se_bass, se_treb, se_input;  /* BASS, TREBLE, INSTRUMENT VOLUME (its input's drive), 0..127 */
    uint8_t se_wow, se_sync;             /* its mods: WOW 0..127; TEMPO SYNC, 0 off, 1 on */
    uint8_t se_send[3];                  /* the sends into it: the bass's, the drums', the RMI's, 0..127 */
    uint8_t b3_chan, b3_cc_chan;         /* the organ's MIDI channel in and out, its CCs' in: as rmi_chan, but stored
                                          * so that 0 is channel 4, its default (b3_ch: was spare, 0 in older records) */
    uint8_t b3_slot;                     /* the organ's preset playing, 0..ONSLOT-1 (was spare) */
    uint8_t rmi_chan, rmi_cc_chan;       /* the RMI's MIDI channel in and out, its CCs' in (GLO RMI): as dchan, its own */
    uint8_t route;                       /* ROUTE (GLO RMI): ROUTE_*, notes from one instrument to the other, inside */
    uint8_t b3vol_off;                   /* the organ's own volume, upside down: 0 full (was spare, 0) */
    uint8_t se_voice[7];                 /* ECHO VOICE: the Space Echo's voicing, each 0..127 (64: as modelled), by
                                          * encoder: feedback, multi-head, saturation, wow, flutter, drip, decay */
    uint8_t se_vol_off;                  /* the Space Echo's own volume (SELECT on its HOME and close-ups), its returns',
                                          * upside down as bvol_off: 0 full (was spare, 0) */
    uint8_t droom[4];                    /* DRUM ROOM: the room's DECAY, TONE, INPUT TONE, LEVEL, each 0..127 (64: as
                                          * modelled), by K1..K4 */
    uint8_t prox_tgt;                    /* PROX (GLO CONNECT's PRESET): the knob the Bluetooth link's distance turns,
                                          * its place in PROX_NAME, 0 off (was spare, 0) */
    uint8_t prox_near, prox_far;         /* its calibration (SEL there): touching's and arm's length's signal, -dBm (0:
                                          * PROX_NEAR, PROX_FAR) */
    uint8_t cpu_boost;                   /* CPU BOOST (GLOBAL AUDIO): the CPU at 396 MHz from the next start, past the
                                          * FM-1's stock 360 (app_cpu_396; was spare, 0: off) */
    int8_t at_amt[3];                    /* AFTERTOUCH: pressure on the filter's frequency, on LFO 1 to the pitches, on
                                          * LFO 2's speed, each -63..63 (the Bass Station II's On-Key Aftertouch three) */
    int8_t bend;                         /* WHEELS: the pitch bend's range, -24..24 semitones (negative: reversed) */
    int8_t mw_amt[4];                    /* WHEELS: the mod wheel on the filter's frequency, LFO 1 to the pitches, LFO 2
                                          * to the filter, oscillator 2's pitch, each -63..63 (its On-Key Mod Wh four) */
    uint8_t les[8];                      /* the Leslie's trimmers (LESLIE CONTROLS), each 0..127 (64: the 122's), the
                                          * HORN ROTOR's then the LOW ROTOR's: RISE TIME, FALL TIME, SLOW, FAST SPEED */
    uint8_t oswell;                      /* KEY SWELL (LESLIE AMP's K2): the keys' pressure the organ's swell pedal, 0 off */
    uint8_t oswell_rest;                 /* its resting place (K3), 0..127: no pressure there, full pressure open */
    uint8_t b3_lchan;                    /* the organ's lower manual's MIDI channel, in and out: stored so that 0 is
                                          * channel 5, its default (l_ch; was spare, 0) */
    uint8_t at_from;                     /* AFTERTOUCH's K4: another instrument's keys' pressure on the bass's too, AT_*
                                          * (was spare: the record's end on its word) */
    uint8_t b3_noise[4];                 /* the organ's noises (LESLIE NOISES' K1-K4): the keys' THUDS, the floor's HUM,
                                          * the ROTOR's wind, the drawbars' and tabs' CLUNKS, each 0..127 (0: none) */
    uint8_t mix_pan[5];                  /* MIX HOME: each strip's pan (MX_*: BASS, DRUMS, PIANO, ORGAN, ECHO), 0 left,
                                          * 64 the middle, 127 right */
    uint8_t mix_mute, mix_solo;          /* its keys: the strips muted, soloed (a bit each, by MX_*) */
    uint8_t mix_ceil;                    /* the limiter's ceiling (SELECT): (it - 127) / 10 dB, -12.7 to 0 */
    uint8_t mix_drive[5];                /* each strip's DRIVE (SEL's third view), 0 clean .. 127: +20 dB into its preamp */
    uint8_t mix_fb, mix_tone, mix_odrive;   /* the master's FEEDBACK (PRESET), its TONE, the output's DRIVE (MASTER view) */
    uint8_t se_pre[4];                   /* ECHO SENDS' switches: each send (the bass's, the drums', the piano's, the
                                          * organ's) taken before its instrument's level and MIX HOME's mute (1: PRE), or
                                          * after them both (0: POST) */
    uint8_t mix_lvl[4];                  /* MIX HOME's channels' LEVEL, as the Bestie's (MX_BASS .. MX_ORGAN): 0 off, 64
                                          * unity (noon), 127 +20 dB into the mix's shared overdrive */
    uint8_t mix_duck[4];                 /* DUCK MODS' K1-K4, by MX_*: the bass's, the piano's, the organ's dip under the
                                          * kick (0 none .. 127: 30 dB at a full hit); the drums' row the dip's RELEASE
                                          * (0: 20 ms .. 127: 1 s) */
    uint8_t mix_treb[4], mix_bass[4];    /* MIX CHANNELS' TREBLE and BASS, by MX_*: 64 flat, 0 -15 dB .. 127 +15 dB */
    uint8_t mix_rev[4];                  /* MIX CHANNELS' REVERB, by MX_*: each channel's send into the room (squared: 64
                                          * the drums' and the piano's as they were before it, 127 four times; 0 none) */
    uint8_t rv_type;                     /* MIX REVERB's TYPE (RV_*: 0 ROOM, as before it) */
    uint8_t rv_par[4][3];                /* each other type's K2-K4 (PLATE, HALL, CHAMBER, GATED; ROOM's droom[0..2]), 64
                                          * its default */
    uint8_t rv_spare[3];
} settings_t;
/* GLO RMI's ROUTE: the RMI's notes (its keys, its channel's) into the bass, as its keys; what the bass plays (its
 * keys, its arp, its sequencer) on the RMI too. One hop: a note routed is never routed again, nor sent out, so BOTH
 * can't loop (route_follow: the bass driven by the RMI drives nothing back) */
enum { ROUTE_OFF, ROUTE_R2B, ROUTE_B2R, ROUTE_BOTH, NROUTE };
static const char *const ROUTE_NAME[NROUTE] = {"OFF", "PIANO>BASS", "BASS>PIANO", "BOTH"};
/* the RMI's tone tablets, as its panel's (any of them down at once: their stops layered, as the 368X's) */
enum { RT_PIANO, RT_PIANO_PP, RT_HARPSI, RT_HARPSI_PP, RT_LUTE, NRT };
static const char *const RT_NAME[NRT] = {"PIANO", "PIANO PP", "HARPSI", "HARPSI PP", "LUTE"};
static const char *const RT_ABBR[NRT] = {"PNO", "PNO PP", "HRP", "HRP PP", "LUTE"};
/* the Space Echo's MODE SELECTOR, as its panel prints it: 1..4 REPEAT, 5..11 REVERB ECHO, REVERB ONLY */
static const char *const SE_MODE_NAME[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "REVERB ONLY"};
/* the roll's rates, as other machines' note repeat: ticks (96 a bar), the fraction, a triplet's */
enum { DQ_NROLL = 9, DQ_ROLL_DEF = 5 };   /* (1/16) */
static const uint8_t DQ_ROLL[DQ_NROLL] = {48, 24, 16, 12, 8, 6, 4, 3, 2}, DQ_ROLL_N[DQ_NROLL] = {2, 4, 4, 8, 8, 16, 16, 32, 32},
                     DQ_ROLL_T[DQ_NROLL] = {0, 0, 1, 0, 1, 0, 1, 0, 1};
/* now, as a time kept with 0 for none: never ahead of the clock, or now - it wraps round to a very long time */
static uint32_t ms_stamp(void) { return (plat_ms() - 1u) | 1u; }
#define SET_V1_SIZE 8u                   /* the record before the GLO pages: magic to ble_off */
#define SET_V2_SIZE offsetof(settings_t, mem)   /* the record before the sequences (16 bytes stored: a byte of padding) */
#define SET_V3_SIZE offsetof(settings_t, knobs)  /* the record before the knobs' response */
#define SET_V4_SIZE offsetof(settings_t, dchan)  /* the record before the drums' MIDI */
#define SET_V5_SIZE offsetof(settings_t, rmi_tabs)   /* the record before the RMI's panel */
#define SET_V6_SIZE offsetof(settings_t, se_mode)    /* the record before the Space Echo */
#define SET_V7_SIZE offsetof(settings_t, rmi_chan)   /* the record before the RMI's MIDI */
#define SET_V8_SIZE offsetof(settings_t, se_voice)   /* the record before ECHO VOICE */
#define SET_V9_SIZE offsetof(settings_t, droom)      /* the record before DRUM ROOM */
#define SET_V10_SIZE offsetof(settings_t, at_amt)    /* the record before AFTERTOUCH and WHEELS */
#define SET_V11_SIZE offsetof(settings_t, les)       /* the record before the Leslie's trimmers */
#define SET_V12_SIZE offsetof(settings_t, oswell)    /* the record before KEY SWELL */
#define SET_V13_SIZE offsetof(settings_t, b3_noise)  /* the record before the organ's noises */
#define SET_V14_SIZE offsetof(settings_t, mix_pan)   /* the record before MIX HOME */
#define SET_V15_SIZE offsetof(settings_t, mix_drive) /* the record before its drives and FEEDBACK */
#define SET_V16_SIZE offsetof(settings_t, se_pre)    /* the record before the echo's PRE sends */
#define SET_V17_SIZE offsetof(settings_t, mix_lvl)   /* the record before the Bestie's levels */
#define SET_V18_SIZE offsetof(settings_t, mix_duck)  /* the record before the kick's duck */
#define SET_V19_SIZE offsetof(settings_t, mix_treb)  /* the record before the 850's tone and reverb sends */
#define SET_V20_SIZE offsetof(settings_t, rv_type)   /* the record before MIX REVERB's types */
enum { CH_OFF = 0, CH_ALL = 17 };
enum { CLK_AUTO, CLK_INT, CLK_EXT, NCLK };   /* MIDI clock followed when it comes; never; always (none: stopped) */
enum { VC_SOFT, VC_NORMAL, VC_HARD, VC_OFF, NVC };   /* (OFF last: a stored setting keeps its curve) */
enum { KN_FINE, KN_NORMAL, KN_FAST, KN_COARSE, NKN };   /* the knobs' response: one step a click, to big strides */
/* (the app's big zero-initialised state is PLAT_POOL: out of the 96 KB of .data and .bss, which is short) */
static settings_t set PLAT_POOL;
static settings_t set_kept PLAT_POOL;    /* the record as it is in the store (glo_keep) */
#define GLO_FROM offsetof(settings_t, ble_off)   /* the GLO pages' settings: ble_off on; kept on their own */
static uint8_t set_dirty;                /* changed since the last save: SAVE is lit */

static const char *const WAVE_NAME[NWAVES] = {"SAW", "SQUARE", "SINE", "TRI", "PULSE"};
static const uint8_t WAVE_SHOWN[NWAVES] = {WAVE_SINE, WAVE_TRI, WAVE_SAW, WAVE_SQUARE, WAVE_PULSE};   /* the BS2's
                                              * order, the panel's left to right: the knob's (knob_turn) */
static const char *const DEST_NAME[NDEST] = {"CUTOFF", "PITCH", "OSC2"};
static const char *const LFO_NAME[NLFOW] = {"TRI", "SAW", "SQUARE", "S&H"};
static const char *const SYNC_NAME[NSYNCV] = {   /* the sync values as a Bass Station II's display shows them */
    "64b", "48b", "42b", "36b", "32b", "30b", "28b", "24b", "213", "20b", "183", "18b", "16b", "133", "12b", "102", "8b",
    "6b",  "5b3", "4b",  "3b",  "8x3", "2n",  "4d",  "4x3", "4n",  "8d",  "4t",  "8n",  "16d", "8t",  "16n", "16t",
    "32n", "32t"};
/* the controls by their names in plat.h, in its order */
static const char *const BTN_NAME[NB] = {"FX", "SEL", "ENV", "LFO", "EDIT", "GLO", "HOME", "SAVE", "ARP", "SEQ",
                                         "PLAY", "REC", "OCT-", "OCT+"};

/* ------------------------------------------------------------------ voice --- */
/* one voice, the last note wins; the main loop and MIDI in set the gate, the audio interrupt plays it */
static volatile int32_t voice_note = -1;     /* MIDI note held, -1 = released (the gate) */
static volatile float voice_vel = 1.0f;      /* the note's velocity, 0..1 */
static volatile uint32_t voice_trig;         /* note-ons: each one (re)starts the envelopes (as their Triggering is) */
static volatile uint8_t voice_legato;        /* the last note-on played legato: a key still held under it */
static voice_t voice = {.note = -1, .sag_g = 1.0f, .vm = 1.0f};

/* AFX (ARP or SEQ held HOLD_MS): each key its own variation of the sound, the keyboard a kit. By the key (F3 the first, whatever
 * the octave), MIDI in's notes by the key they would be: osc 1's wave (-1 the patch's), then offsets to the cutoff,
 * both envelopes' decay and the noise; not kept (off at power-on) */
static volatile uint8_t afx_on;
typedef struct {
    int8_t wave, cut, dec, noise;
} afx_t;
static const afx_t AFX[NKEYS] = {
    {WAVE_SINE, -40, -30, 0},   {WAVE_SQUARE, 20, -50, 0},  {WAVE_TRI, 10, -35, 90},    {-1, 30, -45, 70},
    {WAVE_SINE, -20, -20, 0},   {-1, 60, -60, 127},         {WAVE_TRI, -10, -25, 0},    {-1, 60, -20, 110},
    {WAVE_SAW, -30, -40, 0},    {WAVE_SQUARE, 25, -40, 0},  {WAVE_PULSE, 40, -55, 0},   {-1, 0, 0, 0},
    {WAVE_SINE, -30, -25, 0},   {WAVE_SQUARE, 35, -50, 0},  {WAVE_TRI, 20, -30, 100},   {-1, 40, -40, 80},
    {WAVE_SINE, -10, -15, 0},   {-1, 63, -63, 127},         {WAVE_TRI, 0, -20, 0},      {-1, 63, -10, 120},
    {WAVE_SAW, -15, -30, 0},    {WAVE_SQUARE, 40, -35, 0},  {WAVE_PULSE, 55, -50, 0},   {-1, 10, 10, 0},
    {WAVE_SINE, -20, 0, 0},     {WAVE_SAW, 20, -45, 30},    {WAVE_PULSE, 30, 20, 0},
};
static lfo_t lfo[NLFO];
static float gain_now;                       /* glides to MASTER: no step at a block's edge */
static float vel_now;                        /* glides to the note's velocity: a legato note's is no step (a click) */
#define CTRL_N 32u                           /* the modulation's step: every 32 samples (0.7 ms) */
#define CTRL_RATE (BS2_RATE / (float)CTRL_N)
/* HOME's scope (scope_paint): the synth's output before the volume, every 4th sample (11 kHz, 93 ms of it), and
 * oscillator 1's step (cycles a sample), its period */
#define SCOPE_N 1024u
static int8_t scope_buf[SCOPE_N] PLAT_POOL;
static volatile uint32_t scope_w;
static volatile float scope_inc;
#ifdef PLAT_HOST
static volatile int32_t cut_now, cents_now, pitch_now;   /* what the modulation made of the last block (app_expect) */
static volatile int32_t dc_now;          /* the output's mean over its mean size, the last 0.2 s or so, 1/1000 */
static volatile int32_t sag_now = 1000;  /* the supply's sag's gain, the last step, 1/1000 (app_expect) */
static volatile int32_t fc_now;
static volatile int32_t trim_now, heat_now;
static volatile int32_t pw1_now;         /* oscillator 1's pulse width, the last step, 1/1000 (app_expect) */   /* the cutoff's trim (1/10000) and the filter's warming (1/1000) */          /* the cutoff's last step, Hz (app_expect) */
#endif

static float env_coef(float sec, float rate) /* one pole: about 99 % of the way in sec */
{
    return 1.0f - fm_expf(-4.6f / (sec * rate));
}
/* the attack charges like a capacitor toward ATT_AIM, over the top, and stops at 1 (as an analog envelope's comparator
 * does): fastest at its start, so a short one snaps; it takes as long as a linear one did (ln(AIM / (AIM - 1))) */
#define ATT_AIM 1.3f
#define ATT_K 1.4663f
/* an envelope's settings: times in seconds, steps a second; its retriggering (loop, count) and fixed sustain (its
 * decay time then the sustain's) */
static void adsr_set(adsr_t *e, float a, float d, float s, float r, float rate, uint32_t loop, uint32_t count,
                     uint32_t fixed)
{
    e->fixed = fixed != 0u;
    e->loop = loop != 0u;
    e->count = (uint8_t)count;
    e->att = 1.0f - fm_expf(-ATT_K / (fm_maxf(a, 0.0005f) * rate));
    e->dec = env_coef(e->fixed ? 0.001f : fm_maxf(d, 0.001f), rate);
    e->sus = fm_clampf(s, 0.0f, 1.0f);
    e->rel = env_coef(fm_maxf(r, 0.001f), rate);
    e->hold = d * rate;
}
/* the faders' times, the Bass Station II's (its user guide: the attack at once at the bottom, about 250 ms at the
 * middle, over 5 s at the top; the decay about 150 ms at the middle; the release about 360 ms at the middle, over 10 s
 * at the top), each an exponential through them: lo + a (2^(b v) - 1). (The decay's top the guide does not give: its
 * curve the release's, 4.3 s) */
static float env_curve(uint32_t v, float lo, float a, float b) { return lo + a * (fm_exp2f((float)v * b) - 1.0f); }
static float att_time(uint32_t v) { return env_curve(v, 0.0005f, 0.011804f, 0.069819f); }   /* 0.5 ms .. 5.5 s */
static float dec_time(uint32_t v) { return env_curve(v, 0.002f, 0.005117f, 0.076614f); }    /* 2 ms .. 4.3 s */
static float rel_time(uint32_t v) { return env_curve(v, 0.002f, 0.012377f, 0.076614f); }    /* 2 ms .. 10.5 s */

/* a step of an envelope: each stage moves on from the level it is at, so a retrigger or an early release
 * does not jump (no click) */
#define VOICE_IN inline __attribute__((always_inline))   /* (the bass voice's helpers: inlined into voice_run,
                                              * the RAM code, even at -Oz) */
/* the fast maths the bass voice's RAM code uses (voice_run), as fastmath.h's, always inline: the platform's copies are
 * kept out of line at -Oz, in the flash, where RAM code may not call */
static VOICE_IN float vm_fabsf(float x) { fm_bits_t b; b.f = x; b.u &= 0x7FFFFFFFu; return b.f; }
static VOICE_IN float vm_minf(float a, float b) { return a < b ? a : b; }
static VOICE_IN float vm_clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static VOICE_IN float vm_floorf(float x)
{
    const int32_t i = (int32_t)x;
    const float f = (float)i;
    return f > x ? f - 1.0f : f;
}
static VOICE_IN float vm_exp2f(float x)       /* fm_exp2f's */
{
    fm_bits_t b;
    float fl, f, p;
    int32_t n;
    if (x < -126.0f)
        return 0.0f;
    if (x > 127.0f)
        x = 127.0f;
    fl = vm_floorf(x + 0.5f);
    n = (int32_t)fl, f = x - fl;
    if (n < -126)
        return 0.0f;
    p = 1.534580891e-04f;
    p = p * f + 1.339993158e-03f;
    p = p * f + 9.618488972e-03f;
    p = p * f + 5.550328776e-02f;
    p = p * f + 2.402264689e-01f;
    p = p * f + 6.931472057e-01f;
    p = p * f + 1.0f;
    b.f = p;
    b.i += n << 23;
    return b.f;
}
static VOICE_IN float vm_tanhf(float x)       /* fm_tanhf's */
{
    float a = vm_fabsf(x), e, r;
    if (a < 0.0004f)
        return x;
    if (a < 0.5f) {
        float z = x * x;
        return x * (1.0f + z * (-0.333333333f + z * (0.133333333f + z * (-0.0539682540f + z * (0.0218694885f +
                    z * (-0.00886323552f + z * 0.00359212803f))))));
    }
    if (a > 9.0f)
        return x > 0.0f ? 1.0f : -1.0f;
    e = vm_exp2f(2.0f * FM_LOG2E * a);
    r = 1.0f - 2.0f / (e + 1.0f);
    return x > 0.0f ? r : -r;
}
static VOICE_IN float vm_sin_turns(float ph)  /* fm_sin_turns's */
{
    const float x = (ph - vm_floorf(ph + 0.5f)) * FM_TWO_PI, x2 = x * x;
    float p = 1.345176048e-10f;
    p = p * x2 - 2.467706523e-08f;
    p = p * x2 + 2.752946668e-06f;
    p = p * x2 - 1.984015614e-04f;
    p = p * x2 + 8.333310417e-03f;
    p = p * x2 - 1.666666459e-01f;
    p = p * x2 + 9.999999946e-01f;
    return p * x;
}
static VOICE_IN float adsr_step(env_t *v, const adsr_t *e)
{
    switch (v->stage) {
    case ENV_ATTACK:
        if ((v->lvl += (ATT_AIM - v->lvl) * e->att) >= 1.0f) {
            v->lvl = 1.0f;
            v->stage = ENV_DECAY;
            v->held = e->hold;
        }
        break;
    case ENV_DECAY:                          /* (fixed-duration: no decay, a millisecond's to the sustain) */
        v->lvl += (e->sus - v->lvl) * e->dec;
        if (v->lvl - e->sus < 1e-4f) {
            if (!e->fixed && e->loop && (!e->count || v->loops < e->count)) {   /* retriggering: again */
                v->loops++;
                v->stage = ENV_ATTACK;
            } else
                v->stage = ENV_SUSTAIN;
        }
        break;
    case ENV_SUSTAIN:
        v->lvl = e->sus;
        if (e->fixed && (v->held -= 1.0f) <= 0.0f)   /* fixed-duration: its time up, the release */
            v->stage = ENV_RELEASE;
        break;
    case ENV_RELEASE:
        v->lvl -= v->lvl * e->rel;
        if (v->lvl < 1e-5f) {
            v->lvl = 0.0f;
            v->stage = ENV_IDLE;
        }
        break;
    default:
        v->lvl = 0.0f;
    }
    return v->lvl;
}
static void env_release(env_t *v)
{
    if (v->stage != ENV_IDLE && v->stage != ENV_RELEASE)
        v->stage = ENV_RELEASE;
}

/* an LFO's speed in Hz, the Bass Station II's: 8 bits, about 0.2 Hz at the bottom to about 190 at the top, 3 Hz at
 * 52 and 7.9 at 75 (its INIT PATCH's two, its user guide's); log2 of it a curve through those */
static float lfo_hz(uint32_t v)
{
    float x = (float)v;
    return fm_exp2f(-2.250353f + 0.0827845f * x - 0.000173623f * x * x);
}
/* a sync value's cycle in MIDI clock ticks (24 a quarter note): the Bass Station II's table, 64 beats .. a 32nd
 * triplet (its 42 beats 1008: the guide's 1002 a misprint, 2 cycles in 21 bars) */
static const uint16_t SYNC_TICKS[NSYNCV] = {1536, 1152, 1008, 864, 768, 720, 672, 576, 512, 480, 448, 432, 384, 320,
                                            288,  256,  192,  144, 128, 96,  72,  64,  48,  36,  32,  24,  18,  16,
                                            12,   9,    8,    6,   4,   3,   2};
/* an LFO's step of n samples (dt: the clock's ticks in them): -1..1. Free-running (keysync: from 0 at a note,
 * lfo_note); its speed the knob's, or the clock's (sync); S&H a new value at each wrap; the slew a one-pole on what
 * it gives (its edges rounded); the delay a fade-in from the note */
static float lfo_k[2] = {1.0f, 1.0f};        /* each LFO's speed, times: LFO 2's from aftertouch (AFTERTOUCH) */
static float sq_amt(int32_t a) { return (float)a * (float)(a < 0 ? -a : a) * (1.0f / (63.0f * 63.0f)); }   /* -63..63: -1..1 */
static float lfo_step(lfo_t *l, const lfo_patch_t *p, uint32_t i, uint32_t n, float dt, uint32_t slew, uint32_t delay,
                      uint32_t sync, uint32_t syncv)
{
    static uint32_t rng = 1u;
    float ph, w;
    l->ph += lfo_k[i & 1u] * (sync ? dt / (float)SYNC_TICKS[syncv < NSYNCV ? syncv : NSYNCV - 1u]
                                   : lfo_hz(p->rate) * (float)n * (1.0f / BS2_RATE));
    if (l->ph >= 1.0f) {
        l->ph -= fm_floorf(l->ph);
        rng = rng * 1664525u + 1013904223u;
        l->hold = (float)(int32_t)rng * (1.0f / 2147483648.0f);
    }
    ph = l->ph;
    switch (p->wave) {
    case LFO_SAW:                            /* (falling, the Bass Station II's) */
        w = 1.0f - 2.0f * ph;
        break;
    case LFO_SQUARE:
        w = ph < 0.5f ? 1.0f : -1.0f;
        break;
    case LFO_SH:
        w = l->hold;
        break;
    default:                                 /* TRI */
        w = 1.0f - 4.0f * fm_fabsf(ph - 0.5f);
    }
    /* the slew: 0 none, else a time constant 0.5 ms .. 2 s (its scale the guide does not give) */
    l->out = slew ? l->out + (w - l->out) * (1.0f - fm_expf(-(float)n / (0.0005f * fm_exp2f((float)slew * (12.0f / 127.0f))
                                                                         * BS2_RATE)))
                  : w;
    /* the delay: a linear fade-in over the attack's time at its setting (the guide gives no scale) */
    l->fade = delay ? fm_minf(1.0f, l->fade + (float)n / (att_time(delay) * BS2_RATE)) : 1.0f;
    (void)i;
    return l->out * l->fade;
}
static void lfo_note(lfo_t *l, uint32_t keysync, uint32_t delay)   /* a note (not legato) starts: keysync, delay */
{
    if (keysync)
        l->ph = 0.0f;
    if (delay)
        l->fade = 0.0f;
}

/* the step's residual at a wrap (PolyBLEP): t the phase since it, dt the step, both in turns */
static VOICE_IN float blep(float t, float dt, float inv_dt)
{
    if (t < dt) {
        t *= inv_dt;
        return t + t - t * t - 1.0f;
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) * inv_dt;
        return t * t + t + t + 1.0f;
    }
    return 0.0f;
}
/* the corner's residual (PolyBLAMP, the step's integrated): a slope's change, rounded over a sample either side */
static VOICE_IN float blamp(float t, float dt, float inv_dt)
{
    if (t < dt) {
        t = 1.0f - t * inv_dt;
        return t * t * t * (1.0f / 3.0f);
    }
    if (t > 1.0f - dt) {
        t = (t - 1.0f) * inv_dt + 1.0f;
        return t * t * t * (1.0f / 3.0f);
    }
    return 0.0f;
}
static VOICE_IN float wrap1(float h) { return h >= 1.0f ? h - 1.0f : h; }
/* -1..1, band-limited (the sine has nothing to band-limit); pw the pulse's width 0..1 (the square's 0.5), its DC
 * taken off */
static VOICE_IN float osc(float ph, float dt, float inv_dt, uint32_t wave, float pw)
{
    switch (wave) {
    case WAVE_SAW:
        return 2.0f * ph - 1.0f - blep(ph, dt, inv_dt);
    case WAVE_SINE:
        return vm_sin_turns(ph);
    case WAVE_TRI:                           /* its corners at 0 (the slope -4 to +4 a turn) and a half (back) */
        return 1.0f - 4.0f * vm_fabsf(ph - 0.5f) + 4.0f * dt * (blamp(ph, dt, inv_dt) - blamp(wrap1(ph + 0.5f), dt, inv_dt));
    default:                                 /* SQUARE, PULSE: up at 0, down at pw */
        return (ph < pw ? 1.0f : -1.0f) + 1.0f - 2.0f * pw + blep(ph, dt, inv_dt)
               - blep(wrap1(ph + 1.0f - pw), dt, inv_dt);
    }
}
static VOICE_IN float osc_naive(float ph, uint32_t wave, float pw)   /* the same, not band-limited (sync's steps) */
{
    switch (wave) {
    case WAVE_SAW:
        return 2.0f * ph - 1.0f;
    case WAVE_SINE:
        return vm_sin_turns(ph);
    case WAVE_TRI:
        return 1.0f - 4.0f * vm_fabsf(ph - 0.5f);
    default:
        return ph < pw ? 1.0f : -1.0f;
    }
}

/* oscillator 2 restarted where oscillator 1 wrapped, t samples ago (0..1): its sample, with the restart's step
 * band-limited on both sides (PolyBLEP: the side before it on *prev, the sample held back for that). osc() took
 * the restart for a wrap of its own (a full step: saw -2, the pulses +2, none for the others); the step is from
 * where it was instead */
static VOICE_IN float osc_sync(float *ph, float *prev, float t, float dt, float inv_dt, uint32_t wave, float pw)
{
    float pr = *ph - t * dt, d, o, full; /* where it was at the restart */
    if (pr < 0.0f)
        pr += 1.0f;
    *ph = t * dt;
    o = osc(*ph, dt, inv_dt, wave, pw);
    d = osc_naive(0.0f, wave, pw) - osc_naive(pr, wave, pw);
    full = wave == WAVE_SAW ? -2.0f : wave == WAVE_SQUARE || wave == WAVE_PULSE ? 2.0f : 0.0f;
    o -= 0.5f * (d - full) * (1.0f - t) * (1.0f - t);
    *prev += 0.5f * d * t * t;
    return o;
}

/* ----------------------------------------------------------------- filter --- */
/* four one-pole stages (trapezoidal, zero-delay feedback) with the fourth fed back through a tanh at the input,
 * the drive before it. Classic: equal stages, its modes mixed from the stages' outputs. Acid, a diode ladder
 * approximated: the stages spread (a diode ladder's poles do not coincide), a high pass in the feedback (the bass
 * stays under the resonance, as in a 303), the tanh a little asymmetric, and no make-up gain (it thins).
 * The resonance is a share of the feedback at which the loop starts to sing (the gain at its -180 degrees): Classic's
 * 4 at every cutoff, Acid's from ACID_K; at the top a little past it, so both self-oscillate everywhere, settling
 * where the tanh gives up that little (a clean sine). The drive is its own tanh before the loop, its
 * antiderivative's difference (ADAA): what it adds above Nyquist folds back 10 dB or more less */
typedef struct {
    float g[4];                              /* each stage's g (tan's, pre-warped): Osc Filter Mod's to scale */
    float G[4], om[4];                       /* each stage's g / (1 + g), and 1 - that */
    float P, c1, c2;                         /* G4 G3 G2 G1, G4 G3 G2, G4 G3 */
    float Gh, a;                             /* the feedback high pass: its G, and 1 - G (Classic: 0 and 1) */
    float k, pre, gin, post, bias, bias0;    /* resonance, drive, make-up in and out, tanh(bias) */
    float ka, kpa, kpa_r;                    /* the loop's k a, k P a and 1 / (1 + k P a): the step's (fcoef_loop) */
    uint32_t mode;                           /* FLT_* */
} fcoef_t;
static VOICE_IN void fcoef_loop(fcoef_t *c)    /* the loop's gains from k, a and P (not every sample: a division) */
{
    c->ka = c->k * c->a;
    c->kpa = c->ka * c->P;
    c->kpa_r = 1.0f / (1.0f + c->kpa);
}

static const char *const FLT_NAME[NFLT] = {"LP24", "LP12", "BP24", "BP12", "HP24", "HP12", "ACID"};
static patch_t patch;

/* the filter's parts: each FM-1's cutoff a little off the dial's (up to 1 %, from its flash's ID: its own, every start,
 * like one analog unit's against another), and warming as it works: a note held loud, harder with the resonance up,
 * heats it over half a minute or so (a minute to cool), its cutoff then down up to 2 % (about 35 cents) */
#define FLT_TOL 0.01f
#define FLT_HEAT 0.02f
static float flt_tol = 1.0f;                 /* app_init: this FM-1's */
static void tol_init(void)
{
    const uint8_t *u = plat_chip_uid();
    uint32_t i, x = 2166136261u;             /* (FNV-1a over the ID: 0..255 to -1..1) */
    if (!u)
        return;
    for (i = 0; i < 16u; i++)
        x = (x ^ u[i]) * 16777619u;
    flt_tol = 1.0f + FLT_TOL * ((float)(x & 255u) / 127.5f - 1.0f);
}
static void heat_step(float r, float up, float down)   /* a modulation step: r the resonance, 0..1 */
{
    float load = voice.amp.lvl * vel_now * (0.5f + 0.5f * r);
    voice.heat += (load - voice.heat) * (load > voice.heat ? up : down);
}

static void filter_coefs(fcoef_t *c, const patch_t *p, float cutoff)   /* each modulation step; cutoff 0..127 */
{
    static const float ACID_SPREAD[4] = {1.6f, 1.0f, 1.0f, 0.7f};
    static const float ACID_K[17] = {5.72f, 5.63f, 5.63f, 5.63f, 5.62f, 5.62f, 5.62f, 5.62f, 5.19f,   /* the loop's */
                                     4.91f, 4.72f, 4.61f, 4.56f, 4.57f, 4.76f, 6.07f, 5.57f};    /* every 8 */
    /* 40 Hz .. 17.8 kHz: the bottom of the dial still under a bass note's fundamentals, not shut (from 20 Hz a
     * patch made low on a Bass Station II, 47 Sub Bass at 11, was 25 dB under its others) */
    float fc = 40.0f * fm_exp2f(cutoff * (8.8f / 127.0f));
#ifdef PLAT_HOST
    fc_now = (int32_t)(fc + 0.5f);
    trim_now = (int32_t)(10000.0f * flt_tol * (1.0f - FLT_HEAT * voice.heat) + 0.5f);
    heat_now = (int32_t)(1000.0f * voice.heat);
#endif
    fc *= flt_tol * (1.0f - FLT_HEAT * voice.heat);
    float r = (float)p->reso / 127.0f, kc = 4.0f;
    uint32_t i, acid = p->filter == FLT_ACID;
    for (i = 0; i < 4u; i++) {
        float g = fm_tanf(FM_PI * fm_minf(fc * (acid ? ACID_SPREAD[i] : 1.0f), 0.45f * BS2_RATE) / BS2_RATE);
        c->g[i] = g;
        c->G[i] = g / (1.0f + g);
        c->om[i] = 1.0f - c->G[i];
    }
    c->c2 = c->G[3] * c->G[2];
    c->c1 = c->c2 * c->G[1];
    c->P = c->c1 * c->G[0];
    c->Gh = 0.0f;
    if (acid) {                              /* (under a low cutoff it follows it down: the loop still sings there) */
        float g = fm_tanf(FM_PI * fm_minf(150.0f, 0.25f * fc) / BS2_RATE), x = cutoff * 0.125f;
        c->Gh = g / (1.0f + g);
        i = x < 15.0f ? (uint32_t)x : 15u;
        kc = ACID_K[i] + (ACID_K[i + 1u] - ACID_K[i]) * (x - (float)i);
    }
    c->a = 1.0f - c->Gh;
    c->k = r * kc * 1.12f;
    c->pre = 1.0f + (float)p->drive * (7.0f / 127.0f);
    /* the loop fed at 0.3 and made up after it: a note playing does not choke its tanh, so it still sings over one
     * (fed whole, the loop's gain under the note fell short of the little past singing) */
    c->post = fm_rsqrtf(1.0f + 0.4f * (c->pre - 1.0f)) * (1.0f / 0.3f);   /* full drive about 1 dB louder */
    c->gin = 0.3f * (acid ? 1.0f : 1.0f + 0.5f * c->k);   /* Classic: make-up for the loss in the pass band */
    c->bias = acid ? 0.1f : 0.0f;
    c->bias0 = fm_tanhf(c->bias);
    c->mode = p->filter;
    fcoef_loop(c);
}

/* Osc Filter Mod, the Bass Station II's: the cutoff moved at audio rate by oscillator 2, each stage's g scaled by m (2
 * to the octaves it moves) and the loop's products made again; the rest as the step's (c) */
static VOICE_IN void fcoef_fm(fcoef_t *d, const fcoef_t *c, float m)
{
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        float g = vm_minf(c->g[i] * m, 6.31f);   /* (held under 0.45 of the rate: tan's there) */
        d->G[i] = g / (1.0f + g);
        d->om[i] = 1.0f - d->G[i];
    }
    d->c2 = d->G[3] * d->G[2];
    d->c1 = d->c2 * d->G[1];
    d->P = d->c1 * d->G[0];
    fcoef_loop(d);
}

static VOICE_IN float lncosh(float x)          /* ln(cosh x): tanh's antiderivative, without overflow: |x| - ln 2 +
                                              * ln(1 + y), y = e^-2|x| (0..1), that a polynomial (within 3e-7; its
                                              * constant left off: ADAA takes differences), no log, no divide */
{
    const float a = vm_fabsf(x), y = vm_exp2f(-2.885390082f * a);
    return a - FM_LN2 + y * (9.999702573e-01f + y * (-4.993340671e-01f + y * (3.275122344e-01f + y * (-2.239679843e-01f
                         + y * (1.319908351e-01f + y * (-5.326809362e-02f + y * 1.024394855e-02f))))));
}
static VOICE_IN float overdrive(adaa_t *f, float x)   /* tanh averaged over the sample (first-order ADAA) */
{
    float d = x - f->x1, F = lncosh(x);
    float y = vm_fabsf(d) > 0.01f ? (F - f->F1) / d : vm_tanhf(0.5f * (x + f->x1));   /* (close: the midpoint's) */
    f->x1 = x;
    f->F1 = F;
    return y;
}

/* the mixer's bus into the filter: the sum of the oscillators, the sub and the noise goes through the drive's tanh (at
 * DRIVE 0 too: its loud peaks round off, waves together intermodulate), a little off its centre as an analog summing
 * stage is, so it warms with even harmonics as well (its DC: the output's coupling's) */
#define MIX_BIAS 0.15f
#define MIX_BIAS0 0.148885f                  /* tanh(MIX_BIAS) */
static VOICE_IN float ladder(ladder_t *f, const fcoef_t *c, float in)
{
    float u = (overdrive(&f->drv, in * c->pre + MIX_BIAS) - MIX_BIAS0) * c->gin, x, y1, y2, y3, y4, v;
    float S = c->c1 * f->s[0] * c->om[0] + c->c2 * f->s[1] * c->om[1] + c->G[3] * f->s[2] * c->om[2]
              + f->s[3] * c->om[3];
    y4 = (c->P * u + c->kpa * f->hs + S) * c->kpa_r;   /* the loop solved linearly, then the tanh on it */
    x = vm_tanhf(u - c->ka * (y4 - f->hs) + c->bias) - c->bias0;
    v = (x - f->s[0]) * c->G[0];
    y1 = v + f->s[0];
    f->s[0] = y1 + v;
    v = (y1 - f->s[1]) * c->G[1];
    y2 = v + f->s[1];
    f->s[1] = y2 + v;
    v = (y2 - f->s[2]) * c->G[2];
    y3 = v + f->s[2];
    f->s[2] = y3 + v;
    v = (y3 - f->s[3]) * c->G[3];
    y4 = v + f->s[3];
    f->s[3] = y4 + v;
    v = (y4 - f->hs) * c->Gh;
    f->hs += 2.0f * v;
    switch (c->mode) {
    case FLT_LP12:
        y4 = y2;
        break;
    case FLT_BP24:
        y4 = 4.0f * (y2 - 2.0f * y3 + y4);
        break;
    case FLT_BP12:
        y4 = 2.0f * (y1 - y2);
        break;
    case FLT_HP24:
        y4 = x - 4.0f * y1 + 6.0f * y2 - 4.0f * y3 + y4;
        break;
    case FLT_HP12:
        y4 = x - 2.0f * y1 + y2;
        break;
    default:                                 /* LP24, ACID */
        break;
    }
    return y4 * c->post;
}

/* ------------------------------------------------------ arp and sequencer --- */
/* the audio interrupt keeps the notes held and runs the clock, at each modulation step: started (the arp's first note
 * held; in PLAY the sequencer's, or the PLAY button) it plays the rhythm's first 16th at once, then one each 16th of
 * the clock; a note released at its gate (unless the rhythm holds it on, or a legato step). The keys' notes come over
 * from the main loop in a queue (one writer, one reader), so the notes held have one owner; MIDI in's land here
 * directly. With neither running, the last note wins as before (and LATCH holds it: the Bass Station II's key hold) */
typedef struct {
    volatile uint32_t w, r;
    volatile uint32_t q[32];
} fifo_t;
static int fifo_put(fifo_t *f, uint32_t v)
{
    if (f->w - f->r >= 32u)
        return 0;
    f->q[f->w % 32u] = v;
    f->w++;
    return 1;
}
static int fifo_get(fifo_t *f, uint32_t *v)
{
    if (f->r == f->w)
        return 0;
    *v = f->q[f->r % 32u];
    f->r++;
    return 1;
}
static fifo_t keyq;                          /* main loop -> audio: note | velocity << 8 (0: off); NOTE_ALL_OFF */
static fifo_t recq;                          /* audio -> main loop: MIDI in's notes while recording */
static fifo_t ccq;                           /* audio -> main loop: MIDI in's CCs on CC CHAN, number | value << 8 */
#define CCQ_ECHO (1u << 16)                  /* (one on the piano's CC channel: the Space Echo's alone) */
#define CCQ_DRUM (1u << 17)                  /* (the drums' roll, CC 66 and 67: dt_roll_cc; bits 18 up: a drum + 1) */
static volatile uint8_t dt_cc_roll;          /* the roll held by CC 66 (MIDI in's) */
#define NOTE_ALL_OFF 0xFFu
#define KEYQ_RMI (1u << 16)                  /* (keyq: a key of the RMI's mode, rmi_note's) */
#define KEYQ_B3 (1u << 17)                   /* (keyq: a key of the organ's mode, b3_note's) */
#define CCQ_ORGAN (1u << 30)                 /* (ccq: one on the organ's CC channel, organ_cc's) */
#define CCQ_PC (1u << 31)                    /* (ccq: a Program Change on the bass's channel: patch_pc) */
static uint32_t l_ch(uint32_t v) { return v == 0u ? 5u : v == 5u ? 0u : v; }   /* its lower manual's, as stored (0
                                              * and 5 swapped) */
static uint32_t o_ch(uint32_t v) { return v == 0u ? 4u : v == 4u ? 0u : v; }   /* the organ's channels as stored
                                              * (b3_chan, b3_cc_chan: 0 and 4 swapped, 0 its default 4) both ways */
static int store_save(uint32_t obj, const void *src, uint32_t len);   /* plat_store_save, told if it is in silence */
#include "bs2_fx.h"                       /* the FX bus and its Space Echo (bs2_fx.c, bs2_se.c: a unit of their own at -O2):
                                              * one room every instrument sends into (fx_room_send, fx_take), the echo */
#include "bs2_drum.c"                     /* Drum Something: the drum voices (dt_hit, dt_note, dt_next) */
#include "bs2_rmi.c"                      /* the RMI 368X, the third instrument (rmi_note, rmi_next) */
#include "bs2_b3.h"                       /* the organ's engine (bs2_b3.c, BS2_B3 there): a unit of its own at -O2, its hot
                                              * code in the second core's RAM; its presets and pages: bs2_organ.c */
#include "bs2_prof.h"                     /* PROF_TIMING: the render timed in parts */
#if PROF_TIMING
volatile uint32_t prof2[6];
static uint32_t prof_sum[19], prof_pk[19], prof_nb;   /* (and the first core's B in parts: the bass's modulation
                                              * step (c), its oscillators and mixer (o), its filter (l), the rest of its
                                              * chain (a), the drums and the mix after it (d)) */
#define PROF_V(k) do { const uint32_t t_ = plat_ticks24(); pv[k] += (t_ - pt) & 0xFFFFFFu, pt = t_; } while (0)
static volatile uint32_t prof_c2[3];         /* (the job's parts' ticks, the second core's: read after it) */
static uint32_t prof_cur[19], prof_wst[24];  /* (this block's parts; the worst block's of the 2 s: its parts, the RMI's
                                              * voices sounding, the organ's wheels) */
static void prof_ble(const char *a, const char *b)   /* (the profiler's lines to a computer on Bluetooth MIDI too, as the
                                              * screen reader's SAY: F0 7D 53 52 10 00 text F7, for a measure with USB
                                              * taken by another host, a phone mirroring) */
{
    uint8_t m[64];
    uint32_t n = 0, i;
    const char *t;
    m[n++] = 0xF0, m[n++] = 0x7D, m[n++] = 0x53, m[n++] = 0x52, m[n++] = 0x10, m[n++] = 0x00;
    for (t = a; *t && n < 61u; t++)
        m[n++] = (uint8_t)(*t & 0x7F);
    if (*b && n < 61u)
        m[n++] = ' ';
    for (t = b; *t && n < 62u; t++)
        m[n++] = (uint8_t)(*t & 0x7F);
    m[n++] = 0xF7;
    for (i = 0; i < n; i += 3u) {            /* (USB-MIDI's SysEx packets: 4 three on, 5/6/7 its end with one, two or
                                              * three) */
        const uint32_t r = n - i, cin = r > 3u ? 0x4u : r == 1u ? 0x5u : r == 2u ? 0x6u : 0x7u;
        plat_midi_send(cin | (uint32_t)m[i] << 8 | (r > 1u ? (uint32_t)m[i + 1u] << 16 : 0u)
                       | (r > 2u ? (uint32_t)m[i + 2u] << 24 : 0u), TO_BLE_HOST);
    }
}
static void prof_add(uint32_t k, uint32_t ticks, uint32_t n)
{
    const uint32_t p = ticks * 100u / (n * PLAT_TICKS_PER_US * 1000000u / 44100u);
    prof_cur[k] = p;
    prof_sum[k] += p;
    prof_pk[k] = p > prof_pk[k] ? p : prof_pk[k];
}
#endif
static void organ_cc(uint32_t c, uint32_t v);   /* (bs2_organ.c) */
static volatile uint8_t o_swell = 127;      /* the organ's swell pedal now, 0..127 (organ_block's: MIDI's and the keys') */
static void organ_load(void);
static void organ_block(void);
static void ohome_draw(void);
static void otabs_draw(void);
static void oles_draw(void);
static int o_turn(uint32_t k, int32_t e);
static void o_button(uint32_t k);
static void organ_leslie_tap(void);
static void organ_brake(void);
static void organ_ab(void);
static uint32_t o_up_roll(void);
static void organ_both(void);                /* (bs2_organ.c) */
static void o_manual_say(void);
static void organ_manual(void);
static char *name_cur(void);                 /* PATCH NAME's: the bass's name, or the organ's in its mode */
static void name_changed(void);              /* (its SAVE lit) */
static int organ_dirty(void);
static uint32_t organ_lights(void);
/* the clock's BPM: the drums', the master, while a pattern runs (the bass on the same clock, as on a 400 sending MIDI
 * clock to a Bass Station II); else the patch's */
static float clock_bpm(void) { return dt_running ? (float)dt.tempo : (float)patch.tempo; }
static volatile uint8_t seq_auto;            /* the main loop's: the PLAY button's, the sequence played with no key held
                                              * (at its own key, until one comes) */
#define seq_rec (patch.arp_mode == ARP_REC)  /* the arp's REC: the keys play as they are, each a step recorded */
#define STEP_TICKS 6.0f                      /* a 16th in clock ticks (24 a quarter note) */
/* the arp's rhythms, the Bass Station II's: two bars of 16ths each, x a note, - it held on (a longer note, or a
 * tie), . a rest. 1..30 as transcribed in notation (BSIIRhythm.pdf), 31 and 32 from Tronstoner's chart (2013, CC-BY-SA),
 * which agrees on the rest but for two notes' lengths (4's crotchets quavers there, 20's 11th 16th a rest) */
static const char RHYTHM[NRHY][33] = {
    "x---x---x---x---x---x---x---x---", "x-..x-..x-..x-..x-..x-..x-..x-..", "x---x-..x---x-..x---x-..x---x-x-",
    "x-x---x---x---x---x---x---x---x-", "x-..x-..x-x-x-x---x-..x-x-..x-..", "x---x-x-x-x-..x---x-x-..x-..x-..",
    "x---x-x-..x-..x-x-x-..x-x-..x-x-", "x---x-x-x---x-x-x---x-x-x---x-x-", "x-x-x-..x-x-x-x-..x-..x-x-..x-x-",
    "x-x-..x-x-x-x-x-..x-x-x-x-..x-x-", "x---x---x-x-x-x-x-x-x-x-x-x-x-x-", "x---x-x-x-x-x-x-x-x-x-x-x-x-x-x-",
    "x-x-x-x-x-x-x-x-x-x-x-x-x-x-x-x-", "x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.x.", "x-.x-.x.x-.x-.x.x-.x-.x.x-.x-.x.",
    "x-.x-.x-x-.x-.x-x-.x-xx.x-.x-.xx", "x..x.x.x.x.x.x.x.x.x.x.x.x.x.x..", "x-.x-.x.x.x.x.x.x.x.x-.xx-.xx-.x",
    "xxx.x.x.x.x.x.xxx.x.x.x.x.x.x.x.", "xxxx..x..x-xx.x.x.xx..x..x-xx.xx", "x.x.xxx.x.x.x.x.xxx.x.x.x.x.x.xx",
    "x.x-.xxxx.x-.xxxx.x-.xxxx.x-.xxx", "xxxxx-x.x.x.x.xxx.x.x.x.x.x.x.xx", "x.x-.xxxxx.xx-.xx.x-.xxxxxxx-x.x",
    "x.xx.xxxx.xx.xxxx.xx.xxxx.xx.xxx", "xxx-.xx.xx.xxxxxxxx-.xx.xxxxxxxx", "xxxx.x.xxxxx.xxxxxxx.x.xxxxx.xxx",
    "xxxxxxxxxxx.x.x.xxxxxxxxxxx-x-xx", "x-.x.xxxxxxxxxxxx.xxxx.xxxxxxxxx", "x.xxxxxxx.xxxxxxx.xxxxxxx.xxxxx.",
    "x.xxxxxxxxxxx.xxx.xxxxxxxxxxx.xx", "xxxxxxxxxxxxxxxxxxxxxxxxxxxxxxxx",
};
#define RHY_STEPS 32u
#define NHELD 16u
#define EXT_HOLD 22050u                      /* MIDI clock: followed until none comes for half a second (samples) */
enum { SRC_NONE, SRC_ARP, SRC_SEQ, SRC_RESTART };
static struct {
    uint8_t held[NHELD], nheld;              /* the notes the arp plays, in the order played */
    uint32_t down[4];                        /* the notes down now (128 bits), and how many */
    uint32_t ndown;
    uint32_t vel;                            /* the last note-on's velocity */
    uint32_t src;                            /* SRC_*: what plays the voice */
    float tick;                              /* clock ticks into the step */
    uint32_t ext_ticks, ext_age;             /* MIDI clocks not yet counted; samples since the last */
    uint32_t ext_n, ext_span;                /* MIDI clocks since the last measure's start, and the samples since */
    float ext_bpm;                           /* MIDI clock's tempo, measured (0: not yet) */
    uint16_t ext_shown;                      /* it as shown, whole BPM (moves on a change over 0.7) */
    uint32_t lfo_ticks;                      /* MIDI clocks not yet counted by the LFOs (their sync) */
    float clk_out;                           /* clock ticks toward the next one out (GLO CLOCK's SEND CLK) */
    uint32_t apos, spos;                     /* the arp's notes played; the sequencer's next step */
    uint32_t scur;                           /* the sequencer's step sounding (NSTEPS: none yet) */
    uint32_t rpos;                           /* the 16ths since the start: the rhythm's place, and swing's pair */
    uint8_t sounding, tie;                   /* a note is on; the rhythm (or a legato step) holds it on */
    uint8_t leg;                             /* the sequencer's step sounding is legato: held into the next note */
    int32_t transpose;                       /* the sequencer: the last key down from its first note (0: as recorded) */
} eng = {.vel = 100, .ext_age = EXT_HOLD};

static int ext_clock(void)                   /* the arp and the sequencer follow MIDI clock (GLO CLOCK's SYNC) */
{
    return set.clock == CLK_EXT || (set.clock == CLK_AUTO && eng.ext_age < EXT_HOLD);
}

static int arp_takes(void)                  /* the arp (or its sequencer) plays the keys, not the keys the voice */
{
    return patch.arp_on && patch.arp_mode != ARP_REC;
}
static int32_t seq_first(void)               /* the sequence's first note: a key plays it as recorded (C4: none) */
{
    uint32_t i;
    for (i = 0; i < patch.sq.len; i++)
        if (patch.sq.step[i] != SEQ_REST)
            return patch.sq.step[i];
    return 60;
}
static int seq_leg(const seqmem_t *q, uint32_t i) { return q->leg[i >> 3] >> (i & 7u) & 1u; }

static int seq_playing(void) { return eng.src == SRC_SEQ || seq_auto; }

static void held_del(uint32_t note)
{
    uint32_t i, j = 0;
    for (i = 0; i < eng.nheld; i++)
        if (eng.held[i] != note)
            eng.held[j++] = eng.held[i];
    eng.nheld = (uint8_t)j;
}
static void note_in(uint32_t note, uint32_t vel)   /* a key or MIDI in: vel 0 a note-off */
{
    uint32_t bit = 1u << (note & 31u), *w = &eng.down[(note >> 5) & 3u];
    if (note == NOTE_ALL_OFF) {              /* (the octave changed: no key's note-off would find its note) */
        eng.nheld = 0;
        eng.down[0] = eng.down[1] = eng.down[2] = eng.down[3] = eng.ndown = 0;
        voice_note = -1;
        return;
    }
    if (vel) {
        if (patch.latch && !eng.ndown) {     /* latched: a new chord replaces the last, from its first step */
            eng.nheld = 0;
            eng.src = SRC_RESTART;
        }
        if (!(*w & bit))
            eng.ndown++;
        *w |= bit;
        held_del(note);
        if (eng.nheld == NHELD)              /* (full: the oldest goes) */
            held_del(eng.held[0]);
        eng.held[eng.nheld++] = (uint8_t)note;
        eng.vel = vel;
        if (arp_takes() && patch.arp_mode == ARP_PLAY)
            eng.transpose = (int32_t)note - seq_first();
        else if (!arp_takes()) {
            voice_vel = (float)vel / 127.0f;
            /* (another key held: legato; but not over a note-on the render has not taken yet, a chord struck in
             * one block: that one's start stands, or no envelope would start at all) */
            voice_legato = voice_note >= 0 && eng.ndown > 1u && (voice_trig == voice.trig || voice_legato);
            voice_note = (int32_t)note;
            voice_trig++;
        }
        return;
    }
    if (*w & bit)
        eng.ndown--;
    *w &= ~bit;
    if (!patch.latch)
        held_del(note);
    if (!arp_takes() && !patch.latch && voice_note == (int32_t)note)   /* (LATCH, the arp off: the key held) */
        voice_note = -1;
}

static void eng_play(int32_t note, uint32_t vel)
{
    voice_vel = (float)vel / 127.0f;
    voice_note = clamp(note, 0, 127);
    voice_legato = 0;                        /* (the arp's and the sequencer's notes: each its own) */
    voice_trig++;
    eng.sounding = 1;
}
static void eng_glide(int32_t note)          /* a legato step: the note changes, its envelopes go on */
{
    voice_note = clamp(note, 0, 127);
    eng.sounding = 1;
}
static void eng_quiet(void)
{
    if (eng.sounding)
        voice_note = -1;
    eng.sounding = 0;
}
static void arp_step(void)
{
    static uint32_t rng = 1u;
    uint8_t s[NHELD];
    uint32_t n = eng.nheld, len = n * patch.arp_oct, i, j, per;
    if (!n) {
        eng_quiet();
        return;
    }
    for (i = 0; i < n; i++) {                /* the notes low to high (as played: as they are) */
        uint8_t v = eng.held[i];
        for (j = i; patch.arp_mode != ARP_PLAYED && j > 0u && s[j - 1u] > v; j--)
            s[j] = s[j - 1u];
        s[j] = v;
    }
    switch (patch.arp_mode) {
    case ARP_DOWN:
        i = len - 1u - eng.apos % len;
        break;
    case ARP_UPDOWN:                         /* (the ends once each) */
        per = len > 1u ? 2u * len - 2u : 1u;
        i = eng.apos % per;
        if (i >= len)
            i = per - i;
        break;
    case ARP_UPDOWN2:                        /* (the ends twice) */
        i = eng.apos % (2u * len);
        if (i >= len)
            i = 2u * len - 1u - i;
        break;
    case ARP_RANDOM:
        rng = rng * 1664525u + 1013904223u;
        i = (rng >> 16) % len;
        break;
    default:                                 /* UP, PLAYED */
        i = eng.apos % len;
    }
    eng.apos++;
    eng_play((int32_t)s[i % n] + 12 * (int32_t)(i / n), eng.vel);
}
static void arp_beat(void)                   /* a 16th of the arp's rhythm: a note, the one before held on, or a rest */
{
    const char *r = RHYTHM[patch.rhythm - 1u];
    uint32_t at = eng.rpos % RHY_STEPS;
    if (patch.arp_retrig && !at)             /* (retrig: the notes from their first at the rhythm's start) */
        eng.apos = 0;
    eng.tie = r[(at + 1u) % RHY_STEPS] == '-';
    if (r[at] == 'x')
        arp_step();
    else if (r[at] == '.')
        eng_quiet();
}
static void seq_note(void)                   /* a note of the rhythm: the sequence's next step */
{
    uint32_t len = patch.sq.len, v, leg = eng.leg;
    if (!len) {
        eng.leg = 0;
        eng_quiet();
        return;
    }
    if (eng.spos >= len)
        eng.spos = 0;
    eng.scur = eng.spos;
    v = patch.sq.step[eng.spos];
    eng.leg = v != SEQ_REST && seq_leg(&patch.sq, eng.spos);   /* (a rest is never tied) */
    eng.spos++;
    if (v == SEQ_REST)
        eng_quiet();
    else if (leg && eng.sounding)            /* (the step before legato: this one's note without an attack) */
        eng_glide((int32_t)v + eng.transpose);
    else
        eng_play((int32_t)v + eng.transpose, eng.vel);
}
static void seq_beat(void)                   /* a 16th of the arp's rhythm, the sequencer's: a step, held on, or a rest */
{
    const char *r = RHYTHM[patch.rhythm - 1u];
    uint32_t at = eng.rpos % RHY_STEPS;
    if (patch.arp_retrig && !at)             /* (SEQ RETRIG: the sequence from its first every two bars) */
        eng.spos = 0;
    if (r[at] == 'x')
        seq_note();
    else if (r[at] == '.' && !eng.leg)       /* (a legato note held through the rhythm's rests to the next) */
        eng_quiet();
    eng.tie = r[(at + 1u) % RHY_STEPS] == '-' || eng.leg;
}
/* the motion recorder (REC + OCT-: recording on or off; REC + OCT+: the instrument on screen's cleared; any page; mo_step): the knobs'
 * moves, a loop of whole bars on the clock the bass follows (MIDI's, else the drums' while they run, else its arp's or
 * sequencer's), from its top each time that starts; nothing playing, it waits. Live only (a reboot clears it). The
 * bass's filter frequency, resonance, arp rhythm and octaves; each drum's volume and tuning, and the roll key; the Space Echo's
 * knobs and sends (its own clear: on an echo page) */
#define MO_N 4096u                           /* its moves */
#define MO_BAR 96u                           /* a bar's ticks (24 a quarter note) */
#define MO_MAXBARS 64u
#define MO_CELLS 16u                         /* GLOBAL MOTION's bars drawn: a cell each, past 16 a few bars each */
#define MO_TOUCH_MS 300u                     /* a hand on it holds the loop's moves off so long after its last */
#define MO_NSE 17u                           /* the Space Echo's (MO_SE_AT): its knobs and sends, then ECHO VOICE's seven */
#define MO_NMIX 36u                          /* MIX HOME's (mo_ref): the bass's, the drums', the piano's and the echo's
                                              * levels (the organ's: MO_OVOL), the five pans, the five drives, FEEDBACK, TONE,
                                              * the output's DRIVE, the limiter's ceiling, the keys' mutes and solos (a bit
                                              * each strip), the 850's TREBLEs, BASSes, REVERB sends, the room's DECAY,
                                              * TONE, INPUT TONE and MASTER REVERB */
enum { MO_CUTOFF, MO_RESO, MO_RHY, MO_AOCT, MO_DVOL, MO_DTUNE = MO_DVOL + NDT, MO_SE = MO_DTUNE + NDT, MO_ORG = MO_SE + MO_NSE,
       MO_OVOL = MO_ORG + 36, MO_OCAN, MO_MIX, MO_ROLL = MO_MIX + MO_NMIX, MO_PAT = MO_ROLL + 1 + NDT };   /* (MO_ORG: the
                                              * organ's drawbars, its four sets' nine; MO_OVOL its volume, MO_OCAN its CANCEL
                                              * held; MO_MIX MIX HOME's) */         /* its
                                              * values (mo_ref), then the roll: MO_ROLL off, MO_ROLL + 1 + the drum on (its
                                              * velocity, the accent's bit 7); a drum pattern cued (its number) */
#define MO_NT (MO_ROLL + 2)                  /* what a hand holds: the values, the roll, the patterns */
#define MO_NW ((MO_ROLL + 31u) / 32u)    /* a bit each value: a mask's words */
#define MO_BIT(m, g) ((m)[(g) >> 5] >> ((g) & 31u) & 1u)
#define MO_SET(m, g) ((m)[(g) >> 5] |= 1u << ((g) & 31u))
#define MO_CLR(m, g) ((m)[(g) >> 5] &= ~(1u << ((g) & 31u)))
#define MO_HELD(g) ((g) < MO_ROLL ? (g) : (g) == MO_PAT ? MO_ROLL + 1u : MO_ROLL)   /* a move's in mo.at */
/* PROX's targets (set.prox_tgt) in its list's order, the PRESET's and CC 4's: off, the bass's, the drums' tunings
 * (across the middle), the Space Echo's (REPEAT RATE last); PROX_MO each one's motion value (MO_*: the drums' volumes
 * left out) */
#define PROX_N 28u
static const char *const PROX_NAME[PROX_N] = {
    "OFF", "FREQUENCY", "RESONANCE", "ARP RHYTHM", "ARP OCTAVES", "BASS TUNE", "SNARE TUNE", "RIM TUNE", "TOM1 TUNE",
    "TOM2 TUNE", "CRASH TUNE", "RIDE TUNE", "CHH TUNE", "OHH TUNE", "CLAPS TUNE", "TAMB TUNE", "COWBELL TUNE",
    "CABASA TUNE", "ECHO MODE", "BASS SEND", "DRUM SEND", "PIANO SEND", "WOW", "REVERB VOL", "ECHO VOL", "ECHO INPUT",
    "INTENSITY", "REPEAT RATE"};
static const uint8_t PROX_MO[PROX_N] = {
    0, MO_CUTOFF, MO_RESO, MO_RHY, MO_AOCT, MO_DTUNE, MO_DTUNE + 1, MO_DTUNE + 2, MO_DTUNE + 3, MO_DTUNE + 4,
    MO_DTUNE + 5, MO_DTUNE + 6, MO_DTUNE + 7, MO_DTUNE + 8, MO_DTUNE + 9, MO_DTUNE + 10, MO_DTUNE + 11, MO_DTUNE + 12,
    MO_SE + 3, MO_SE + 6, MO_SE + 7, MO_SE + 8, MO_SE + 9, MO_SE + 4, MO_SE + 5, MO_SE + 2, MO_SE, MO_SE + 1};
                                             /* (MO_SE_AT's order: INTENSITY, REPEAT RATE, INPUT, MODE, REVERB, ECHO,
                                              * the three sends, WOW) */
/* CC 4's span of 0..127 each takes, a fader's room: the most played wider (FREQUENCY, RESONANCE, the drums' tunings,
 * ECHO INPUT, INTENSITY, REPEAT RATE), 128 in all */
static const uint8_t PROX_CCW[PROX_N] = {3, 8, 7, 3, 3, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 5, 3, 3, 3, 3, 3, 3, 3, 6, 6,
                                        6};
_Static_assert(sizeof PROX_CCW == PROX_N, "a span each");
static int prox_calibrating(void);
#define MO_INST(g) ((g) < MO_DVOL ? 0u : (g) < MO_SE || (g) >= MO_ROLL ? 1u : (g) < MO_ORG ? 2u : (g) < MO_MIX ? 3u : 4u)   /* the
                                              * bass's, the drums', the echo's, the organ's, MIX HOME's */
#define MO_NINST 5u
#define MO_ALL MO_NINST                      /* (mo_clear's: every instrument's; MO_ALL + 1: the piano's, none) */
static b3_patch_t opatch;                    /* (bs2_organ.c's: the organ's drawbars the loop moves) */
static volatile uint8_t o_sent;
static uint8_t *o_bars_of(b3_patch_t *p, uint32_t i)   /* p's set i: the upper's A#, B, the lower's A#, B */
{
    return i == 0u ? p->ua : i == 1u ? p->bar : i == 2u ? p->la : p->lbar;
}
static const uint8_t MO_BASS_AT[MO_DVOL] = {offsetof(patch_t, cutoff), offsetof(patch_t, reso), offsetof(patch_t, rhythm),
                                           offsetof(patch_t, arp_oct)};
static const uint8_t MO_SE_AT[MO_NSE] = {offsetof(settings_t, se_int), offsetof(settings_t, se_rate),
                                         offsetof(settings_t, se_input), offsetof(settings_t, se_mode),
                                         offsetof(settings_t, se_rev), offsetof(settings_t, se_echo),
                                         offsetof(settings_t, se_send[0]), offsetof(settings_t, se_send[1]),
                                         offsetof(settings_t, se_send[2]), offsetof(settings_t, se_wow),
                                         offsetof(settings_t, se_voice[0]), offsetof(settings_t, se_voice[1]),
                                         offsetof(settings_t, se_voice[2]), offsetof(settings_t, se_voice[3]),
                                         offsetof(settings_t, se_voice[4]), offsetof(settings_t, se_voice[5]),
                                         offsetof(settings_t, se_voice[6])};   /* (ECHO VOICE's: FEEDBACK, MULTI-HEAD,
                                              * SATURATION, WOW DEPTH, FLUTTER, SPRING DRIP, SPRING DECAY) */
typedef struct { uint16_t t; uint8_t tgt, v; } mo_ev_t;
static mo_ev_t mo_ev[MO_N] PLAT_POOL;
static volatile float mo_pos;                /* ticks since the clock started (the audio's, mo_clock) */
static volatile uint8_t mo_run;              /* the clock running */
static struct {
    uint32_t n, len, rec, go, hand_at;       /* moves; the loop's ticks (0: none yet); recording; the first pass begun */
    float org, last;                         /* the loop's top, in mo_pos's ticks; where it was the last step */
    uint8_t lv[MO_ROLL], hv[MO_ROLL];        /* each value as last seen; as the hand last set it (SAVE's) */
    uint32_t at[MO_NT];                      /* when the hand last moved each (the roll: while its key is held) */
    uint8_t bar_shown;                       /* the footer's bar */
    uint8_t roll_held;                       /* the roll key down */
    uint8_t pat0;                            /* the drums' pattern at the loop's top (its cues: back to it there) */
    uint8_t rq_n, rq[4][2];                  /* the roll key's presses and releases since the last step, to record */
    uint32_t sm_on[MO_NW];                   /* SMOOTH: the values gliding to their loop's last move */
    float sm_v[MO_ROLL];                     /* each one's way there */
    uint8_t sm_to[MO_ROLL];
    uint32_t sm_at;                          /* the glide's last step */
} mo;
/* GLOBAL MOTION (the motion recorder's mods, live as it is: a reboot back to these): FOR the instrument its LANES and
 * CLEAR are of (0 all, then the bass's, the drums', the echo's); LANES what of it records (0 all; MO_INST's order);
 * LENGTH the loop's (0 AUTO: the first pass's; else 1, 2, 4, 8, 16, 32 or 64 bars); SPEED its playback's (½, 1, 2 times the
 * clock); SMOOTH a glide from move to move (0 off .. 10, about 0.8 s); CLEAR turned sets nothing */
static struct { uint8_t mfor, lane[MO_NINST], clear, len, speed, smooth; } mom = {.speed = 1};
#define MO_NLEN 8u
static const uint8_t MO_LEN_BARS[MO_NLEN] = {0, 1, 2, 4, 8, 16, 32, 64};
static const float MO_SPD[3] = {0.5f, 1.0f, 2.0f};
static float mo_t(float pos)                 /* pos (mo_pos's) as the loop's ticks from its top, at its SPEED */
{
    const float d = (pos - mo.org) * MO_SPD[mom.speed];
    return d > 0.0f ? d : 0.0f;
}
static int mo_lane(uint32_t g)               /* move g's lane on (LANES) */
{
    const uint32_t w = MO_INST(g), l = mom.lane[w];
    if (!l)
        return 1;
    if (w == 0u)
        return g == l - 1u;
    if (w == 2u)
        return g - MO_SE == l - 1u;
    if (w == 4u)                             /* (MIX's: LEVELS, PANS, DRIVES, then the master's four, each its own) */
        return l <= 3u ? g - MO_MIX < 14u && (g - MO_MIX < 4u ? 1u : (g - MO_MIX - 4u) / 5u + 2u) == l
                       : l <= 9u ? g - MO_MIX == l + 10u : g - MO_MIX >= l * 4u - 20u && g - MO_MIX < l * 4u - 16u;
    if (w == 3u)
        return g == MO_OVOL ? l == 14u : g == MO_OCAN ? l == 15u : l <= 4u ? (g - MO_ORG) / 9u == l - 1u : l < 14u && (g - MO_ORG) % 9u == l - 5u;   /* (a set; a footage, in
                                              * each set) */
    return l == 1u ? g >= MO_DVOL && g < MO_DTUNE : l == 2u ? g >= MO_DTUNE && g < MO_SE
         : l == 3u ? g >= MO_ROLL && g < MO_PAT : g == MO_PAT;   /* (the drums': volumes, tunings, the roll, cues) */
}
#define MO_STEPPED(g) ((g) == MO_RHY || (g) == MO_AOCT || (g) == MO_SE + 3u || (g) == MO_OCAN || ((g) >= MO_MIX + 18u && (g) < MO_MIX + 20u))   /* (no
                                              * glide: choices, the MODE's, CANCEL's, the mutes' and solos') */
static void mo_pat(uint32_t n);
static void mo_clock(uint32_t m)             /* eng_run's: the clock's ticks in m samples */
{
    const int x = ext_clock();
    const uint32_t run = x ? eng.ext_age < EXT_HOLD : dt_running || eng.src != SRC_NONE;
    if (run && !mo_run)
        mo_pos = 0.0f;
    mo_run = (uint8_t)run;
    if (run)
        mo_pos += x ? (float)eng.ext_ticks : clock_bpm() * (24.0f / 60.0f / BS2_RATE) * (float)m;
}
static volatile uint8_t clk_hold;            /* CLOCK OUT paused: the USB link the computer's (a backup streaming, a
                                              * restore, an update: their SysEx and the clock's bytes between them
                                              * lost frames on the Mac); set by app_backup_hold and app_panic (the
                                              * platform's restore, update and restart), cleared at app_ui_init */
static volatile uint32_t clk_rt_inc;         /* CLOCK OUT: a 0.1 ms's share of a tick, in 2^32ths (0: none; eng_run's) */
void app_tick_fast(void)                     /* 10 kHz, the timer interrupt: CLOCK OUT's ticks to USB at their time
                                              * (integers only: no float state to keep in an interrupt) */
{
    static uint32_t ph;
    const uint32_t inc = clk_hold ? 0u : clk_rt_inc;
    if (!inc)
        ph = 0;
    else if ((ph += inc) < inc)              /* (wrapped: a tick due) */
        plat_midi_rt(0x0Fu | 0xF8u << 8);
}
static void eng_run(uint32_t m)              /* each modulation step, m samples */
{
    uint32_t i, src = !arp_takes() ? SRC_NONE
                    : patch.arp_mode == ARP_PLAY ? (eng.nheld || seq_auto ? SRC_SEQ : SRC_NONE)
                    : eng.nheld ? SRC_ARP : SRC_NONE;
    float len = STEP_TICKS * (float)(eng.rpos & 1u ? 100u - patch.swing : patch.swing) * 0.02f;   /* swing: a pair's
                                                                                                   * first longer */
    const float lock = dt_lock_h;
    if (lock > 0.0f)                         /* (Swing Lock: the 16ths where the drums' swung 8ths put them) */
        len = (eng.rpos & 2u ? 24.0f - lock : lock) * 0.5f;
    mo_clock(m);
    if (!patch.latch)                        /* (latch turned off: the notes no longer down go) */
        for (i = eng.nheld; i-- > 0u;)
            if (!(eng.down[eng.held[i] >> 5] >> (eng.held[i] & 31u) & 1u))
                held_del(eng.held[i]);
    eng.ext_age = eng.ext_age < EXT_HOLD ? eng.ext_age + m : EXT_HOLD;
    eng.ext_span += m;
    if (set.clk_out && !ext_clock() && !clk_hold) {   /* the tempo out as MIDI clock, whether anything plays or not: to USB from
                                              * the 10 kHz tick (app_tick_fast), to Bluetooth from here */
        clk_rt_inc = (uint32_t)(clock_bpm() * (24.0f / 60.0f / 10000.0f) * 4294967296.0f);
        for (eng.clk_out += clock_bpm() * (24.0f / 60.0f / BS2_RATE) * (float)m; eng.clk_out >= 1.0f;
             eng.clk_out -= 1.0f)
            plat_midi_send(0x0Fu | 0xF8u << 8, TO_BLE);
    } else
        clk_rt_inc = 0;
    if (src != eng.src) {                    /* started, stopped, the other took over, or MIDI's start */
        eng_quiet();
        eng.src = src;
        eng.tick = 0.0f;
        eng.apos = eng.spos = eng.rpos = 0;
        if (dt_running && !set.dtrans_off && src != SRC_NONE) {   /* (started under a running pattern: on its 16ths, in
                                              * its phase; TRANSPORT off, where it falls) */
            const float h = lock > 0.0f ? lock : 12.0f, p = dt_pos, b[4] = {0.0f, h * 0.5f, h, h + (24.0f - h) * 0.5f};
            const uint32_t q = (uint32_t)p / 24u;
            const float at = p - (float)q * 24.0f;
            uint32_t r = 3u;
            while (r && at < b[r])
                r--;
            eng.rpos = q * 4u + r;
            eng.tick = at - b[r];
        }
        eng.scur = NSTEPS;
        eng.tie = eng.leg = 0;
        eng.ext_ticks = 0;
        if (src == SRC_NONE)
            return;
        if (src == SRC_ARP)
            arp_beat();
        else {                               /* (the key held last, or none: as recorded) */
            eng.transpose = eng.nheld ? (int32_t)eng.held[eng.nheld - 1u] - seq_first() : 0;
            seq_beat();
        }
        return;
    }
    if (src == SRC_NONE)
        return;
    if (lock > 0.0f) {                       /* Swing Lock: its place read from the pattern's, not counted, so a swing
                                              * changed as it plays leaves no drift */
        const float b4[4] = {0.0f, lock * 0.5f, lock, lock + (24.0f - lock) * 0.5f}, p = dt_pos;
        const float at = p - (float)((uint32_t)p / 24u * 24u);
        uint32_t r = 3u;
        while (r && at < b4[r])
            r--;
        eng.tick = at - b4[r];
        eng.ext_ticks = 0;
        if (r != (eng.rpos & 3u)) {
            eng.rpos += (r - eng.rpos) & 3u;
            eng.tie = 0;
            if (src == SRC_ARP)
                arp_beat();
            else
                seq_beat();
        }
        if (eng.sounding && !eng.tie && eng.tick >= (r & 2u ? 24.0f - lock : lock) * 0.5f * (float)patch.gate * 0.01f)
            eng_quiet();
        return;
    }
    eng.tick += ext_clock() ? (float)eng.ext_ticks : clock_bpm() * (24.0f / 60.0f / BS2_RATE) * (float)m;
    eng.ext_ticks = 0;
    if (eng.tick >= len) {
        eng.tick = eng.tick >= 2.0f * len ? 0.0f : eng.tick - len;
        eng.tie = 0;
        eng.rpos++;
        if (src == SRC_ARP)
            arp_beat();
        else
            seq_beat();
    }
    if (eng.sounding && !eng.tie && eng.tick >= len * (float)patch.gate * 0.01f)
        eng_quiet();
}

/* MIDI clock's tempo, for the screen: the samples over each EXT_MEASURE clocks (the clocks seen a block at a time, so
 * each measure is within a block either way: ~1 % at 120 BPM), a jump taken at once, a drift averaged; from the
 * first clock after none came for EXT_HOLD */
#define EXT_MEASURE 48u                      /* two beats */
static void ext_measure(void)
{
    float b, d;
    if (eng.ext_age >= EXT_HOLD) {           /* (the clock just came: its first a measure's start) */
        eng.ext_n = eng.ext_span = 0;
        eng.ext_bpm = 0.0f;
        eng.ext_shown = 0;
        return;
    }
    if (++eng.ext_n < EXT_MEASURE || !eng.ext_span)
        return;
    b = (float)EXT_MEASURE * (60.0f / 24.0f) * BS2_RATE / (float)eng.ext_span;
    eng.ext_n = eng.ext_span = 0;
    d = b - eng.ext_bpm;
    eng.ext_bpm = eng.ext_bpm == 0.0f || fm_fabsf(d) > 0.04f * eng.ext_bpm ? b : eng.ext_bpm + 0.3f * d;
    if (!eng.ext_shown || fm_fabsf(eng.ext_bpm - (float)eng.ext_shown) > 0.7f)
        eng.ext_shown = (uint16_t)clamp((int32_t)(eng.ext_bpm + 0.5f), 1, 999);
}

static volatile uint32_t midi_last, midi_last_port, midi_count;   /* the last message in (shown), and how many */
static const char *midi_in_text(char *h)     /* the last message in as hex, "90 3C 64" into h (9): its port's name */
{
    static const char *const PORT[NPORTS] = {"USB", "BLE", "TRS"};
    static const char HEX[] = "0123456789ABCDEF";
    uint32_t m = midi_last, b;
    for (b = 0; b < 3u; b++) {
        uint32_t v = (m >> (8u + 8u * b)) & 0xFFu;
        h[3 * b] = HEX[v >> 4];
        h[3 * b + 1] = HEX[v & 15u];
        h[3 * b + 2] = b < 2u ? ' ' : 0;
    }
    return midi_last_port < NPORTS ? PORT[midi_last_port] : "";
}
static volatile uint32_t rmi_dn[4];          /* the notes the RMI sounds, a bit each (the keys' lights in its mode) */
static volatile uint32_t b3_dn[2][4];        /* the organ's, its upper manual's and its lower's */
static void dn_set(volatile uint32_t *dn, uint32_t note, uint32_t vel)
{
    if (note > 127u)
        dn[0] = dn[1] = dn[2] = dn[3] = 0;
    else if (vel)
        dn[note >> 5] |= 1u << (note & 31u);
    else
        dn[note >> 5] &= ~(1u << (note & 31u));
}
static void o_note(uint32_t code, uint32_t vel)   /* an organ key (b3_note's), its note's light too */
{
    uint32_t lower = 0;
    const uint32_t n = code > 127u ? code : b3_unkey(code, &lower);
    if (n > 127u)
        dn_set(b3_dn[0], n, 0), dn_set(b3_dn[1], n, 0);
    else
        dn_set(b3_dn[lower], n, vel);
    b3_note(code, vel);
}
static uint32_t route_in[4];                 /* the bass's notes held from the RMI (ROUTE), a bit each: let go as its are */
static int32_t route_note = -1;              /* the bass's note sounding on the RMI (ROUTE), -1 none */
static uint32_t route_trig;
static void rmi_route(uint32_t note, uint32_t vel)   /* an RMI note, its keys', its channel's or its part's: into the
                                              * bass too (ROUTE) */
{
    uint32_t i, bit = 1u << (note & 31u);
    rmi_note(note, vel);
    dn_set(rmi_dn, note, vel);
    if (note == NOTE_ALL_OFF) {
        for (i = 0; i < 128u; i++)
            if (route_in[i >> 5] & 1u << (i & 31u))
                note_in(i, 0);
        route_in[0] = route_in[1] = route_in[2] = route_in[3] = 0;
    } else if (note > 127u)
        ;
    else if (vel && (set.route & ROUTE_R2B)) {
        route_in[note >> 5] |= bit;
        note_in(note, vel);
    } else if (!vel && (route_in[note >> 5] & bit)) {   /* (ROUTE turned off while it was held: still let go) */
        route_in[note >> 5] &= ~bit;
        note_in(note, 0);
    }
}
static int pq_key(uint32_t note, uint32_t vel);   /* (bs2_dseq.c: the piano's part recording it; 0: not sounded) */
#include "bs2_dseq.c"                     /* Drum Something: its sequencer (dq_block, dq_sample, dq_click_next) */
static void rmi_play(uint32_t note, uint32_t vel)   /* its keys' or its channel's: recorded into the part as it's on
                                              * (audio interrupt: pq_p as it found it) */
{
    const uint32_t was = pq_p;
    pq_p = 0;
    if (pq_key(note, vel))
        rmi_route(note, vel);
    pq_p = was;
}
static void b3_play(uint32_t note, uint32_t vel)   /* the organ's keys' or its channel's: into its own part, as the
                                              * piano's */
{
    const uint32_t was = pq_p;
    pq_p = 1;
    if (pq_key(note, vel))
        o_note(note, vel);
    pq_p = was;
}
/* the bass's part: what the voice plays (its keys, arp, sequencer: voice_note and voice_trig) recorded as it changes,
 * before the part's block; the part plays the voice as the arp does (eng_play, eng_glide), not recorded again */
static int32_t bq_note = -1;                 /* the voice's note as the part last saw it, */
static uint32_t bq_trig;                     /* its note-ons */
static void bq_follow(void)                  /* (audio interrupt: pq_p as it found it) */
{
    const int32_t n = voice_note;
    const uint32_t tr = voice_trig, was = pq_p;
    if (n == bq_note && (n < 0 || tr == bq_trig))
        return;
    pq_p = PQ_BASS;
    if (bq_note >= 0)
        pq_key((uint32_t)bq_note, 0);
    if (n >= 0) {
        pq_glide = (uint8_t)(bq_note >= 0 && (tr == bq_trig || voice_legato));   /* (the note changed under a held one:
                                              * its envelopes go on) */
        pq_key((uint32_t)n, (uint32_t)clamp((int32_t)(voice_vel * 127.0f + 0.5f), 1, 127));
        pq_glide = 0;
    }
    pq_p = was;
    bq_note = n;
    bq_trig = tr;
}
static void bq_sound(uint32_t k, uint32_t v, int glide)
{
    if (v) {
        voice_vel = (float)v / 127.0f;
        if (!glide || voice_note < 0) {      /* (a glide after a gap: a note of its own) */
            voice_legato = 0;
            voice_trig++;
        }
        voice_note = (int32_t)k;
    } else if (voice_note == (int32_t)k)
        voice_note = -1;
    bq_note = voice_note;
    bq_trig = voice_trig;
}
static void route_follow(void)               /* what the bass plays (its keys, arp, sequencer) on the RMI too (ROUTE):
                                              * not while the RMI plays the bass, so a note goes one way, once */
{
    const int32_t n = (set.route & ROUTE_B2R) && !(route_in[0] | route_in[1] | route_in[2] | route_in[3]) ? voice_note : -1;
    if (n == route_note && (n < 0 || voice_trig == route_trig))
        return;
    if (route_note >= 0)
        rmi_note((uint32_t)route_note, 0);
    if (n >= 0)
        rmi_note((uint32_t)n, (uint32_t)clamp((int32_t)(voice_vel * 127.0f + 0.5f), 1, 127));
    route_note = n;
    route_trig = voice_trig;
}
/* the wheels, from MIDI on GLO's channel: pitch bend -8192..8191 and the mod wheel (CC 1) 0..127, as WHEELS sets them
 * (set.bend, set.mw_amt); and aftertouch, the keys' pressure (at_keys, the main loop's) or MIDI's, channel or poly
 * (at_midi), the greater, as AFTERTOUCH sets it (set.at_amt) */
static int32_t bend_in;
static uint32_t mw_in, at_midi;
static volatile uint32_t at_keys, at_okeys;   /* (at_okeys: the organ's keys', its KEY SWELL's) */
/* a USB host session ended (its device gone, the mode changed): what its notes held let go, the bass's (the keys'
 * too: no note keeps its owner), the piano's and its pedal, and the wheels and pressure */
static void usb_lost(void)
{
    uint8_t h[NHELD];
    uint32_t i, n = eng.nheld;
    memcpy(h, eng.held, n);                  /* (a copy: with LATCH a note-off keeps it) */
    for (i = 0; i < n; i++)
        note_in(h[i], 0);
    for (i = 0; i < 128u; i++)
        rmi_play(i, 0);
    rmi_cc(64, 0);
    bend_in = 0;
    mw_in = at_midi = 0;
}
static void midi_in(void)                    /* audio interrupt: the keys' notes, and the packets that came in */
{
    uint32_t pkt, e;
    int port;
    if (plat_usb_lost())
        usb_lost();
    while (fifo_get(&keyq, &e))
        if (e & KEYQ_B3)
            b3_play(e & 0xFFu, (e >> 8) & 0xFFu);
        else if (e & KEYQ_RMI)
            rmi_play(e & 0xFFu, (e >> 8) & 0xFFu);
        else
            note_in(e & 0xFFu, e >> 8);
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = (pkt >> 8) & 0xFFu, d1 = (pkt >> 16) & 0x7Fu, d2 = pkt >> 24;
        uint32_t ours = set.chan == CH_ALL || (set.chan != CH_OFF && (st & 0x0Fu) == set.chan - 1u);   /* (GLO MIDI) */
        uint32_t cc = set.cc_chan == CH_ALL || (set.cc_chan != CH_OFF && (st & 0x0Fu) == set.cc_chan - 1u);
        if (st < 0xF0u) {                    /* Drum Something: a device of its own on the network (GLO DRUMS), its
                                              * channels apart from the synth's (one both are on plays both) */
            uint32_t ch = (st & 0x0Fu) + 1u;
            if ((st & 0xF0u) == 0x90u && d2 && (set.dchan == CH_ALL || set.dchan == ch)) {
                dt_note(d1, d2);             /* (Note Off: nothing, as the 400) */
                if (dt_cc_roll && d1 >= 35u && d1 < 35u + 24u && DT_KEY[d1 - 35u] != DT_NONE)   /* (rolling by CC:
                                              * that drum's now, as a tap with the ROLL key held) */
                    fifo_put(&ccq, 66u | d2 << 8 | CCQ_DRUM | (DT_KEY[d1 - 35u] + 1u) << 18);
            } else if ((st & 0xF0u) == 0xB0u && (set.dcc_chan == CH_ALL || set.dcc_chan == ch)) {
                dt_cc(d1, d2);
                if (d1 == 66u || d1 == 67u) {   /* the ROLL key's hold (64 and up) and its rate */
                    if (d1 == 66u)
                        dt_cc_roll = d2 >= 64u;
                    fifo_put(&ccq, d1 | d2 << 8 | CCQ_DRUM);
                }
            }
            {                                /* the organ (GLO MIDI CHANNELS), a device of its own too */
                const uint32_t oc = o_ch(set.b3_chan), occ = o_ch(set.b3_cc_chan), lc = l_ch(set.b3_lchan);
                const int nt = (st & 0xF0u) == 0x90u || (st & 0xF0u) == 0x80u;
                if (nt && (oc == CH_ALL || oc == ch))   /* (the upper manual; the lower on its own channel) */
                    b3_play(b3_key(0, d1), (st & 0xF0u) == 0x90u ? d2 : 0u);
                else if (nt && (lc == CH_ALL || lc == ch))
                    b3_play(b3_key(1, d1), (st & 0xF0u) == 0x90u ? d2 : 0u);
                else if ((occ == CH_ALL || occ == ch) && (st & 0xF0u) == 0xB0u)
                    fifo_put(&ccq, d1 | d2 << 8 | CCQ_ORGAN);
            }
            if ((set.rmi_chan == CH_ALL || set.rmi_chan == ch) && ((st & 0xF0u) == 0x90u || (st & 0xF0u) == 0x80u))
                rmi_play(d1, (st & 0xF0u) == 0x90u ? d2 : 0u);   /* the RMI (GLO RMI), a device of its own too */
            else if ((set.rmi_cc_chan == CH_ALL || set.rmi_cc_chan == ch) && (st & 0xF0u) == 0xB0u)
            {
                rmi_cc(d1, d2);
                if (!cc)                         /* the Space Echo's knobs and sends too, by CC_MAP's numbers (on CC
                                              * CHAN as well, once if both are the one channel) */
                    fifo_put(&ccq, d1 | d2 << 8 | CCQ_ECHO);
            {
                const uint32_t was = pq_p;   /* (the sustain pedal into the piano's part, recording) */
                pq_p = 0;
                pq_cc(d1, d2);
                pq_p = was;
            }
            }
        }
        if (st != 0xF8u && st != 0xFEu) {    /* (clock and active sensing would flood the screen) */
            midi_last = pkt;
            midi_last_port = (uint32_t)port;
            midi_count++;
        }
        if (st == 0xF8u) {                   /* MIDI clock: the arp and the sequencer follow it (CLOCK not INT) */
            if (set.clock != CLK_INT) {
                eng.ext_ticks++;
                dq.ext++;
                eng.lfo_ticks++;
                ext_measure();
                eng.ext_age = 0;
            }
        } else if (st == 0xFAu) {            /* start: from the first step */
            if (set.clock != CLK_INT) {
                eng.src = SRC_RESTART;
                if (dq.sel_song != DQ_NONE)  /* (the drums too: the manual's slave) */
                    dq_song_start(dq.sel_song);
                else if (dq.sel < DQ_NPAT && dqm.pat[dq.sel].n)
                    dq_start(dq.sel);
            }
        } else if (st == 0xFCu) {            /* stop: the drums */
            if (set.clock != CLK_INT)
                dq_stop();
        } else if ((st & 0xF0u) == 0xE0u) {  /* pitch bend */
            if (ours)
                bend_in = (int32_t)(d1 | (d2 & 0x7Fu) << 7) - 8192;
        } else if ((st & 0xF0u) == 0xB0u && d1 == 1u && ours) {   /* the mod wheel (no knob's: CC_MAP leaves 1 out) */
            mw_in = d2 & 0x7Fu;
        } else if ((st & 0xF0u) == 0xD0u || (st & 0xF0u) == 0xA0u) {   /* aftertouch: the channel's, a key's */
            if (ours)
                at_midi = (st & 0xF0u) == 0xD0u ? d1 : d2 & 0x7Fu;
        } else if ((st & 0xF0u) == 0xB0u) {  /* a CC: a knob of the sound's on CC CHAN alone (cc_apply) */
            if (cc)
                fifo_put(&ccq, d1 | d2 << 8);
        } else if ((st & 0xF0u) == 0xC0u) {  /* a Program Change on the bass's channel: P01..P128 (main loop) */
            if (ours)
                fifo_put(&ccq, d1 | CCQ_PC);
        } else if (!ours)                    /* a note on another channel */
            ;
        else if ((st & 0xF0u) == 0x90u && d2) {
            note_in(d1, d2);
            if (seq_rec)
                fifo_put(&recq, d1);
        } else if ((st & 0xF0u) == 0x80u || (st & 0xF0u) == 0x90u)
            note_in(d1, 0);
    }
}

/* the modulation's step: the LFOs on their destinations (each -1..1 at full), each LFO's value in lv; the mod
 * envelope's level returned, a 63rd (its depths are its own: the caller's) */
/* the clock's ticks in n samples, for the LFOs' sync: MIDI clock's when it is followed, else the tempo's */
static float lfo_ticks(uint32_t n)
{
    uint32_t t = eng.lfo_ticks;
    eng.lfo_ticks = 0;
    return ext_clock() ? (float)t : clock_bpm() * (24.0f / 60.0f / BS2_RATE) * (float)n;
}
static float mod_step(const adsr_t *menv, uint32_t n, float *mod, float *lv)
{
    uint32_t j;
    float dt = lfo_ticks(n);
    for (j = 0; j < NLFO; j++)
        lv[j] = lfo_step(&lfo[j], &patch.lfo[j], j, n, dt, patch.lfo_slew[j], patch.lfo_delay[j], patch.lfo_sync[j],
                         patch.lfo_syncv[j]);
    mod[DEST_PITCH] = lv[0] * (float)patch.lfo[0].depth[0] * (1.0f / 63.0f);   /* LFO 1 the pitches, 2 the cutoff */
    mod[DEST_OSC2] = lv[0] * (float)patch.lfo[0].depth[1] * (1.0f / 63.0f);
    mod[DEST_CUTOFF] = lv[1] * (float)patch.lfo[1].depth[0] * (1.0f / 63.0f);
    {                                        /* the wheels and the pressure (midi_in): mod an octave a 1, the cutoff's
                                              * 127 a 1; a pitch amount on a square, fine near 0, 63 an octave */
        const float mw = (float)mw_in * (1.0f / 127.0f), at = (float)(at_keys > at_midi ? at_keys : at_midi) * (1.0f / 127.0f);
        const float w = (float)bend_in * ((float)set.bend / (8192.0f * 12.0f))
                        + lv[0] * (mw * sq_amt(set.mw_amt[1]) + at * sq_amt(set.at_amt[1]));
        mod[DEST_PITCH] += w;
        mod[DEST_OSC2] += w + mw * sq_amt(set.mw_amt[3]);
        mod[DEST_CUTOFF] += (mw * (float)set.mw_amt[0] + at * (float)set.at_amt[0] + lv[1] * mw * (float)set.mw_amt[2])
                            * (0.5f / 63.0f);
        lfo_k[1] = fm_exp2f(2.0f * at * (float)set.at_amt[2] * (1.0f / 63.0f));   /* (LFO 2's speed: 2 octaves at full) */
    }
    return adsr_step(&voice.menv, menv) * (1.0f / 63.0f);
}
/* a pulse's width: 0.05..0.95 (the square's 0.5); LFO 2 on it by pwm, the mod envelope (menv: its depth times its
 * level, -63..63) */
static float pulse_width(uint32_t wave, uint32_t pw, int32_t pwm, float lfo2, float menv)
{
    if (wave != WAVE_PULSE)
        return 0.5f;
    return fm_clampf(((float)pw + ((float)pwm * lfo2 + menv) * (45.0f / 63.0f)) * 0.01f, 0.05f, 0.95f);
}
/* velocity on an envelope (the Bass Station II's VELOCITY AMP ENV and MOD ENV): amt -63..63 of v's 0..1; at +63 the
 * level is the velocity, at 0 always full, at -63 a soft note full and a hard one none */
static float vel_gain(float v, int32_t amt)
{
    float k = (float)amt * (1.0f / 63.0f);
    return k >= 0.0f ? 1.0f - k * (1.0f - v) : 1.0f + k * v;
}
#define TRK_C3 48.0f                         /* the key tracking's pivot: the cutoff as set at C3 */
#define TRK_SEMI (127.0f / (8.8f * 12.0f))   /* a semitone on the cutoff's 0..127 (8.8 octaves) */
#define DC_POLE (1.0f - 2.0f * FM_PI * 5.0f / BS2_RATE)   /* the output's coupling: 5 Hz */
static const uint8_t SUB_WAVE[NSUBW] = {WAVE_SINE, WAVE_PULSE, WAVE_SQUARE};
static float glide_coef(uint32_t v)          /* the pitch's one pole a modulation step: 1 at once, 3 ms .. 2.5 s */
{
    return v ? env_coef(0.003f * fm_exp2f((float)v * (9.7f / 127.0f)), CTRL_RATE) : 1.0f;
}

/* the analog's warmth: each oscillator's pitch wanders a few cents, slowly and on its own (an aim at random every
 * DRIFT_HOLD steps, smoothed twice: no steps, no LFO's regularity), so 1 and 2 beat against each other as the
 * Bass Station II's do warm; the phases run on through every note (never reset: each attack starts elsewhere) */
#define DRIFT_CENTS 3.0f
#define DRIFT_HOLD 1800u                     /* steps between aims: about 1.3 s */
static void drift_step(float c)              /* a modulation step; c the smoothing's coefficient */
{
    static uint32_t rng = 7u, t;
    uint32_t k;
    for (k = 0; k < 2u; k++) {
        if (t == k * (DRIFT_HOLD / 2u)) {    /* (the two aims a half apart) */
            rng = rng * 1664525u + 1013904223u;
            voice.drift_t[k] = (float)(int32_t)rng * (DRIFT_CENTS * 0.01f / 2147483648.0f);
        }
        voice.drift_x[k] += (voice.drift_t[k] - voice.drift_x[k]) * c;
        voice.drift[k] += (voice.drift_x[k] - voice.drift[k]) * c;
    }
    if (++t >= DRIFT_HOLD)
        t = 0;
}
/* the supply's sag: the amplifier's output followed (2 ms up, 80 ms down); over SAG_TH its gain gives way, softly
 * (a full-velocity note: about -1.5 dB; a soft one untouched), as an analog supply's rail droops under a heavy bass note */
#define SAG_TH 0.15f
#define SAG_K 1.2f
static float sag_gain(void)                  /* a modulation step: the gain the level followed leaves */
{
    return 1.0f / (1.0f + SAG_K * fm_maxf(voice.sag_f - SAG_TH, 0.0f));
}

#define BASS_MIX 0.75f                       /* the bass's, at full volumes: by ear and by RMS (2026-11-16) 8 dB over the
                                              * 0.3 it had, buried under the others */
#define DT_MIX 0.85f                         /* the drums', over the bass's: their old 4 x 0.3, 3 dB down; 11 dB under the
                                              * bass's level now, as the user set them by ear */
#define RMI_MIX 1.4f                         /* the RMI's: a note's peak about the bass's (a chord over it), at full volumes */
#define BS2_SLEEP 44100u                     /* the bass's voice asleep after its amplifier has been closed this long */
#define OUT_FS 8300000.0f                    /* the output's full scale, as MASTER's gain has it */
#define OUT_KNEE (0.7f * OUT_FS)
/* the last thing out: drums on the bass near full MASTER rounded into full scale, not cut there; under the knee nothing */
static inline float out_soft(float s)
{
    const float a = fm_fabsf(s);
    if (a <= OUT_KNEE)
        return s;
    {
        const float r = OUT_FS - OUT_KNEE, y = OUT_KNEE + r * fm_tanhf((a - OUT_KNEE) / r);
        return s < 0.0f ? -y : y;
    }
}
/* MIX HOME (the mix, last): each strip's pan, mute and solo, ramped over a block; then the limiter, a look-ahead of
 * LIM_LA samples on both sides, its ceiling a hard one after it (out_soft's place) */
static float mx_g[NMX][2];                   /* each strip's gains now, left and right (the block's aim at its end) */
/* the kick's duck (DUCK MODS): a kick's hit (dt_hit: dt_kick, its level) sets the envelope at once, at least to it; it
 * falls by the RELEASE's time constant a block. Each ducked strip's gain under it, worked out a block (the block's
 * ramp from the last's to this one's, as the strips' gains: the dip's attack a block, 2.9 ms) */
static float dk_env, dk_g[NMX] = {1.0f, 1.0f, 1.0f, 1.0f, 1.0f};
#define DUCK_DB 30.0f                        /* the dip at 127 and a full hit */
static void duck_gains(float gd[NMX], uint32_t n)
{
    uint32_t c;
    if (dt_kick > dk_env)
        dk_env = dt_kick;
    dt_kick = 0.0f;
    for (c = 0; c < NMX; c++)
        gd[c] = c != MX_DRUMS && c != MX_ECHO && set.mix_duck[c] && dk_env > 1e-4f
              ? fm_db2lin(-(float)set.mix_duck[c] * (DUCK_DB / 127.0f) * dk_env) : 1.0f;
    dk_env *= fm_expf(-(float)n / (0.02f * fm_exp2f((float)set.mix_duck[MX_DRUMS] * (5.644f / 127.0f)) * BS2_RATE));
    if (dk_env < 1e-4f)
        dk_env = 0.0f;
}
/* a channel's LEVEL (the Bestie's): 0 off, noon (64) unity, 127 +20 dB; under unity square law (-12 dB at 32) */
static float mx_lvl_g(uint32_t v)
{
    const float u = (float)v * (1.0f / 64.0f);
    return v >= 64u ? fm_db2lin((float)(v - 64u) * (20.0f / 63.0f)) : u * u;
}
static void mx_aim(float a[NMX][2])          /* the strips' gains as MIX HOME sets them: muted 0, soloed alone; a pan
                                              * a balance (the middle each side whole, as before MIX HOME) */
{
    const uint32_t solo = set.mix_solo & 63u;
    uint32_t c;
    for (c = 0; c < NMX; c++) {
        const int on = solo ? (int)(solo >> c & 1u) : !(set.mix_mute >> c & 1u);
        const float v = (float)set.mix_pan[c];
        const float g = c < 4u ? mx_lvl_g(set.mix_lvl[c]) : 1.0f;   /* (the echo's return: its own volume alone) */
        a[c][0] = on ? g * fm_clampf((127.0f - v) * (1.0f / 63.0f), 0.0f, 1.0f) : 0.0f;
        a[c][1] = on ? g * fm_clampf(v * (1.0f / 63.0f), 0.0f, 1.0f) : 0.0f;
    }
}
/* DRIVE's gains (mx_drv_t, bs2_fx.h): up to +20 dB into a soft clip that rounds off at 0.9 of full scale */
static void mx_drv_set(mx_drv_t *d, uint32_t v)
{
    const float g = fm_db2lin((float)v * (20.0f / 127.0f));
    d->in = v ? g / (0.9f * OUT_FS) : 0.0f, d->out = 0.9f * OUT_FS;
}
#define FB_K 2.5f                            /* FEEDBACK's gain at full (the band's peak about 0.6: rings past about 64) */
static float lim_ceil(void) { return OUT_FS * fm_exp2f(((float)set.mix_ceil - 127.0f) * (0.1f / 6.0206f)); }
static uint32_t cpu2_q12;                    /* the second core's load, in 1/4096 of a block (cpu_meter) */
static float mix_se[APP_BLOCK] PLAT_POOL;   /* a block's sends into the Space Echo (the bass's, the drums') till the RMI's */
static float mix_bass[APP_BLOCK] PLAT_POOL;  /* the bass's alone, of mix_pre (the USB audio's channels: the drums apart) */
static float mix_pre[APP_BLOCK] PLAT_POOL, mix_send[APP_BLOCK] PLAT_POOL;   /* a block's samples and room sends before
                                              * the RMI's */
/* the Space Echo's knobs (the settings' bytes) onto it, a block at a time, and its sends' gains (each squared, as a
 * fader's); TEMPO SYNC: REPEAT RATE picks a note, an 8th to a 32nd (slow to fast), head 1 its time at the tempo,
 * halved or doubled into the RE-201's 60..175 ms */
#define B3_ROOM_SEND 0.5f                    /* the organ's send into the room at its REVERB's noon, as the RMI's
                                              * RMI_SEND (its REVERB at 0 by default: its Leslie's own walls round it) */
#define BASS_ROOM_SEND 0.5f                  /* the bass's, the same */
#ifdef PLAT_HOST
static float room_test = 1.0f;               /* (the host's room_send) */
#else
#define room_test 1.0f
#endif
static float se_send_g[4];                   /* (the bass's, the drums', the RMI's, the organ's) */
static float se_k[4];                        /* each send's gain on its instrument's signal before its level, now (the
                                              * block's start: se_send_aim's, across it) */
static float eq_gb[4], eq_gt[4];             /* MIX CHANNELS' BASS and TREBLE as the mix last had them (gain less 1) */
static float eq_db(int32_t v) { return (float)(v - 64) * (MX_EQ_DB / (v > 64 ? 63.0f : 64.0f)); }   /* (-15 .. +15 dB) */
static float eq_gain(uint8_t v) { return v == 64u ? 0.0f : fm_db2lin(eq_db(v)) - 1.0f; }
#define MK_REV 5u                            /* the reverb's bit in MIX HOME's mutes and solos (the strips' MX_*) */
static int mk_sends(uint32_t x)              /* instrument x's sends into the effects on: not muted, and no other instrument
                                              * soloed (a solo of the echo or the reverb alone leaves them on: the effect
                                              * heard alone) */
{
    const uint32_t si = set.mix_solo & 15u;
    return !(set.mix_mute >> x & 1u) && (!si || (si >> x & 1u));
}
static float mk_room_on(void)                /* the reverb's return: muted, or another soloed, off */
{
    const uint32_t solo = set.mix_solo & 63u;
    return (solo ? solo >> MK_REV & 1u : !(set.mix_mute >> MK_REV & 1u)) ? 1.0f : 0.0f;
}
static float room_k[4];                      /* the room's sends now: the drums', the piano's, the organ's, the bass's
                                              * (room_aim's, across the block) */
static void room_aim(float k[4])             /* each instrument's room send: its REVERB (MIX CHANNELS'), squared; off while
                                              * MIX HOME mutes it, or solos another (no room heard of what isn't playing) */
{
    static const uint8_t STRIP[4] = {MX_DRUMS, MX_PIANO, MX_ORGAN, MX_BASS};
    uint32_t c;
    for (c = 0; c < 4u; c++) {
        const float v = (float)set.mix_rev[STRIP[c]] * (1.0f / 64.0f);
        k[c] = mk_sends(STRIP[c]) ? v * v : 0.0f;
    }
}
static void se_send_aim(float k[4], const float lv[4])   /* each send: its own level; POST its instrument's level lv and
                                              * MIX HOME's mute or solo after it too, PRE neither */
{
    static const uint8_t STRIP[4] = {MX_BASS, MX_DRUMS, MX_PIANO, MX_ORGAN};
    uint32_t c;
    for (c = 0; c < 4u; c++) {
        k[c] = se_send_g[c] * (set.se_pre[c] ? 1.0f : mk_sends(STRIP[c]) ? lv[c] : 0.0f);
    }
}
/* ECHO VOICE: the engine's voicing to taste, each encoder a constant's scale, 64 as modelled; kept with the GLO
 * settings (set.se_voice) */
static const char *const SV_NAME[NE] = {"FEEDBACK", "MULTI-HEAD", "SATURATION", "WOW DEPTH", "FLUTTER", "SPRING DRIP",
                                        "SPRING DECAY"};
static float sv_val(uint32_t k)              /* encoder k's: the scale (drip: the coefficient itself) */
{
    const float v = (float)set.se_voice[k];
    switch (k) {
    case EN_SELECT:
    case EN_ALGO:
        return 0.5f + v / 128.0f;
    case EN_PRESET:
        return fm_exp2f((v - 64.0f) / 32.0f);
    case EN_K1:
    case EN_K2:
        return v / 64.0f;
    case EN_K3:
        return SE_SP_A + (v - 64.0f) / 64.0f * 0.3f;
    default:
        return 1.0f + (v - 64.0f) / 64.0f * 0.05f;
    }
}
/* DRUM ROOM: the room (bs2_fx.c) to taste, K1..K4 its time, walls, input and level, 64 as modelled; kept with the GLO
 * settings (set.droom) */
static const char *const RV_NAME[NRV] = {"ROOM", "PLATE", "HALL", "CHAMBER", "GATED"};
static const char *const RV_PN[NRV][3] = {{"DECAY", "TONE", "INPUT TONE"}, {"DECAY", "DAMPING", "PRE-DELAY"},
                                          {"DECAY", "SIZE", "PRE-DELAY"}, {"DECAY", "TONE", "EARLY"},
                                          {"LENGTH", "TONE", "DENSITY"}};
static const float RV_GAIN[NRV] = {1.0f, 1.0f, 0.85f, 0.42f, 0.2f};   /* (each type's level, to the room's: by ear and
                                              * measure, the gated's long held tail brought down) */
static uint32_t rv_type(void) { return set.rv_type < NRV ? set.rv_type : RV_ROOM; }
static uint8_t *rv_ref(uint32_t i)           /* the type's K2 + i (ROOM's: DRUM ROOM's as it was, droom) */
{
    const uint32_t t = rv_type();
    return t == RV_ROOM ? &set.droom[i] : &set.rv_par[t - 1u][i];
}
static float rv_x(uint32_t i) { return fm_exp2f(((float)*rv_ref(i) - 64.0f) / 32.0f); }   /* x0.25 .. x1 (64) .. x4 */
static float rv_u(uint32_t i) { return (float)*rv_ref(i) * (1.0f / 127.0f); }             /* 0 .. 1 */
static float rv_pre_ms(void) { const float u = rv_u(2); return 100.0f * u * u; }        /* 0 .. 25 (64) .. 100 ms */
static float rv_gate_ms(void) { return 60.0f + 540.0f * rv_u(0); }                       /* 60 .. 330 (64) .. 600 ms */
static float rv_val(uint32_t i)              /* what K2 + i shows: DECAY's seconds, a tone's x, a share 0..1, ms */
{
    const uint32_t t = rv_type();
    if (i == 0u)
        return t == RV_GATED ? rv_gate_ms() : rv_x(0) * (t == RV_ROOM ? FX_ROOM_RT : t == RV_PLATE ? 1.8f
                                                         : t == RV_HALL ? 3.0f : 1.2f);
    if (i == 2u && (t == RV_PLATE || t == RV_HALL))
        return rv_pre_ms();
    if ((i == 1u && t == RV_HALL) || (i == 2u && (t == RV_CHAMBER || t == RV_GATED)))
        return t == RV_HALL ? 0.5f + 0.5f * rv_u(1) : rv_u(2);
    return rv_x(i);                          /* (TONE, DAMPING, INPUT TONE) */
}
static void dr_apply(void)                   /* MIX REVERB's type and knobs, MASTER REVERB its level, to the bus */
{
    const uint32_t t = rv_type();
    fx_rv_t c = {t, 1.0f, 0.3f, 0.25f, FX_ROOM_WET * (float)set.droom[3] / 64.0f * RV_GAIN[t], 0.6f, 1.0f, 0.0f, 0.0f, 0u,
                 0u};
    switch (t) {
    case RV_ROOM:                            /* (as it was) */
        c.rt = rv_val(0), c.damp = fm_minf((1.0f - FX_ROOM_DAMP) * rv_x(1), 1.0f), c.in_k = FX_ROOM_IN * rv_x(2);
        break;
    case RV_PLATE:                           /* (bright, dense, swept; DAMPING up: darker) */
        c.rt = rv_val(0), c.damp = fm_minf(0.5f / rv_x(1), 1.0f), c.in_k = 0.5f, c.ap = 0.72f, c.mdep = 6.0f;
        c.pre = (uint32_t)(rv_pre_ms() * (BS2_RATE / 1000.0f));
        break;
    case RV_HALL:
        c.rt = rv_val(0), c.size = rv_val(1), c.damp = 0.3f, c.in_k = 0.25f, c.ap = 0.65f, c.mdep = 12.0f;
        c.pre = (uint32_t)(rv_pre_ms() * (BS2_RATE / 1000.0f));
        break;
    case RV_CHAMBER:
        c.rt = rv_val(0), c.damp = fm_minf(0.2f * rv_x(1), 1.0f), c.in_k = 0.15f, c.ap = 0.55f, c.early = rv_val(2);
        break;
    default:                                 /* GATED: a long dense tail, cut */
        c.rt = 2.5f, c.damp = fm_minf(0.3f * rv_x(1), 1.0f), c.in_k = 0.4f, c.ap = 0.4f + 0.35f * rv_u(2);
        c.glen = (uint32_t)(rv_gate_ms() * (BS2_RATE / 1000.0f));
        break;
    }
    c.pre = c.pre > FX_PRE_N ? FX_PRE_N : c.pre;
    fx_room_cfg(&c);
}
static void se_apply(void)
{
    static const float BEATS[5] = {0.5f, 1.0f / 3.0f, 0.25f, 1.0f / 6.0f, 0.125f};
    uint32_t i;
    se.mode = set.se_mode < 12u ? set.se_mode : 0u;
    se.rate = (float)set.se_rate * (1.0f / 127.0f), se.intensity = (float)set.se_int * (1.0f / 127.0f);
    se.echo = (float)set.se_echo * (1.0f / 127.0f), se.reverb = (float)set.se_rev * (1.0f / 127.0f);
    se.bass = (float)set.se_bass * (1.0f / 127.0f), se.treble = (float)set.se_treb * (1.0f / 127.0f);
    se.input = (float)set.se_input * (1.0f / 127.0f), se.wow = (float)set.se_wow * (1.0f / 127.0f);
    se.ig = fm_exp2f(4.0f * se.input - 2.0f);
    se_own = (float)(127u - set.se_vol_off) * (1.0f / 127.0f);
    se_v.fb = sv_val(EN_SELECT), se_v.multi = sv_val(EN_ALGO), se_v.sat = sv_val(EN_PRESET);   /* (ECHO VOICE's) */
    se_v.wow = sv_val(EN_K1), se_v.flut = sv_val(EN_K2), se_v.spa = sv_val(EN_K3), se_v.spg = SE_SP_G * sv_val(EN_K4);
    for (i = 0; i < 3u; i++) {
        const float v = (float)set.se_send[i] * (1.0f / 127.0f);
        se_send_g[i] = v * v;
    }
    se_send_g[3] = (float)set.se_send_b3 * (float)set.se_send_b3 * (1.0f / 16129.0f);
    se.sync_ms = 0.0f;
    if (set.se_sync) {
        const float bpm = ext_clock() && eng.ext_bpm > 0.0f ? eng.ext_bpm : clock_bpm();
        float ms = 60000.0f / fm_maxf(bpm, 20.0f) * BEATS[set.se_rate * 5u / 128u];
        while (ms > SE_SLOW_MS)
            ms *= 0.5f;
        while (ms < SE_FAST_MS)
            ms *= 2.0f;
        se.sync_ms = ms;
    }
}
#ifdef PLAT_HOST
static int32_t usb_pk[10];                   /* (the USB audio's channels' peaks since the tests' last look, 1..N) */
static double usb_ms[10], usb_msn;            /* (and their squares' sum, over usb_msn samples: usbrms) */
#endif
static uint32_t usb_off;                     /* the frames already rendered of the platform's block (app_render's halves) */
static inline int16_t usb_s16(float s)       /* a sample, the master's scale, as the USB audio's 16 bits (the master's >> 8) */
{
    return (int16_t)fm_clampf(s * (1.0f / 256.0f), -32768.0f, 32767.0f);
}
/* the second core's job: the organ's block and the RMI's (rmi_job: its notes all set before the job, at the block's
 * start: the keys' queue, MIDI, the parts, ROUTE); the FX bus's returns for the last block's sends (fx_job) on the
 * first, beside it (the organ the heaviest: the FX bus with it on the second, the first waited a third of its block;
 * the RMI on the first, its voices stacked on the busier core: its worst blocks over 100 %, measured) */
static volatile uint32_t c2_ticks;           /* how long it took (plat_ticks24's): the second core's load */
#if PROF_TIMING
static volatile uint32_t c2_t0, c2_t2;       /* (the profiler's: when the job started and ended, the first core's clock) */
#endif
#if BS2_B3
static float b3_mid[APP_BLOCK] PLAT_POOL, b3_side[APP_BLOCK] PLAT_POOL;   /* the organ's block: its middle, its
                                              * stereo sides (its Leslie's two microphones: left plus, right minus) */
static volatile uint32_t b3_on;              /* it sounded in the last block (sounding()) */
#endif
/* the piano's voices placed each block (rmi_c1): each sounding one to the core with less of its own work in the last
 * block (the first: the bass, the drums, the FX bus; the second: the organ), a voice's cost as measured. Halved even
 * and odd, the first core's worst blocks went over (the test song 2026-12-18: bass, piano and FX bus at once, 93-101 %,
 * the second at ~50 %) */
static uint32_t rmi_base0, rmi_base1;        /* each core's own work in the last block, the piano's left out (ticks) */
static float rmi_vc;                         /* a voice's cost (ticks a block, smoothed) */
static volatile uint32_t rmi_t1;             /* the second core's piano, the last block (ticks) */
static void rmi_place(void)                  /* the render's, the notes all set, before the guard and the job */
{
#ifdef PLAT_HOST
    rmi_c1 = 0xAAu;                          /* (the simulator's: as it was, its tests' sound the same each run) */
#else
    float e0 = (float)rmi_base0, e1 = (float)rmi_base1;
    uint32_t i, m = 0;
    if (!plat_cpu2_on() || !rmi_base1) {     /* (one core, or no measure yet) */
        rmi_c1 = 0xAAu;
        return;
    }
    for (i = 0; i < RMI_NV; i++)
        if (rmi.v[i].key != RMI_NK) {
            if (e1 < e0)
                m |= 1u << i, e1 += rmi_vc;
            else
                e0 += rmi_vc;
        }
    rmi_c1 = m;
#endif
}
static void c2_job(uint32_t n)
{
    const uint32_t t0 = plat_ticks24();
#if PROF_TIMING
    c2_t0 = t0;
#endif
#if BS2_B3
    b3_on = PLAT_FAR(b3_job)(b3_mid, b3_side, n);   /* (in RAM: through a far pointer) */
#endif
#if PROF_TIMING
    const uint32_t t1 = plat_ticks24();
    prof_c2[1] = (t1 - t0) & 0xFFFFFFu;
#endif
    const uint32_t tr = plat_ticks24();
    PLAT_FAR(rmi_job)(n, 1u);                /* (the RMI's second half: rmi_place's; in RAM) */
    rmi_t1 = (plat_ticks24() - tr) & 0xFFFFFFu;
    c2_ticks = plat_ticks24() - t0;
#if PROF_TIMING
    prof_c2[0] = (plat_ticks24() - t1) & 0xFFFFFFu;
    c2_t2 = plat_ticks24();
#endif
}
/* the overload's guard, looking ahead: the whole render's share of the last block (the first core's, its wait for the
 * second's and the mix after it: ovl_p, app_render's end) and what this block adds (each piano voice started since,
 * its measured share), at the block's start, the notes all set, before the job. Past OVL_SOFT the quietest piano voice
 * of the slower core's half fades out in a block (rmi_trim: the second core the slower, its odd ones, else the even
 * ones), or, none there, the organ's quietest wheels go (b3_cap, by OVL_WSTEP): a block at a time, so the worst never
 * comes. Under OVL_EASE for OVL_BACK_MS, the organ's wheels back a step. Its trims counted, the CPU1 readout's "~N"
 * (unheard, and as a song's loop turns it can trim each time: no message) */
#define OVL_SOFT 0.88f                       /* (the whole render: dropouts measured from about 0.95, interrupts and all) */
#define OVL_EASE 0.76f
#define OVL_KV 0.024f                        /* a piano voice's share of a block (measured: 2.38 %) */
#define OVL_KW 0.004f                        /* a struck key's wheel's share (measured 0.55 %, some already sounding) */
#define OVL_WSTEP 4u                         /* (the organ's wheels a trim) */
#define OVL_WMIN 36u                         /* (never fewer: under it, the upper drawbars gone, the organ dull and an
                                              * octave low, the user heard; and a trim can't win back the interrupts'
                                              * delay anyway) */
#define OVL_BACK_MS 250u                     /* (calm this long: the organ's wheels a step back, OVL_WBACK; all back, done) */
#define OVL_WBACK 12u
static volatile uint8_t ovl;                 /* trimming (the organ's wheels capped) */
static volatile uint32_t ovl_trims;          /* its trims since the start (the CPU1 readout's) */
static float ovl_p, ovl_w;                   /* the last block's whole share; the first core's wait for the second */
static volatile uint32_t ovl_mirror_at;      /* the screen mirror last lost a part (app_redraw: a viewer watching a
                                              * busy screen; 0: never) */
#define OVL_SOFT_MIRROR 0.84f                /* (meanwhile a little lower: the screen's and USB's interrupts cut into the
                                              * render as it streams, unseen by ovl_p; lower still trimmed every block (the
                                              * song's own load 80-90 %) yet dropouts came: they're the interrupts' delay,
                                              * not the render's length, so no lower than the song's load) */
#define OVL_MIRROR_MS 10000u                 /* (a viewer seen this recently: the animations slower too, mirroring()) */
static int mirroring(void) { return ovl_mirror_at && plat_ms() - ovl_mirror_at < OVL_MIRROR_MS; }
#define OVL_MIRROR_BUSY 0.80f                /* (a viewer watching and the render past this: the animations at 2 a second,
                                              * their streaming's interrupts kept out of the audio's way: the test song
                                              * mirrored at 85-87 %, dropouts, 2026-12-18) */
#define ANIM_MS(m) ((m) ? (ovl_p > OVL_MIRROR_BUSY ? 500u : 100u) : 33u)   /* the HOMEs' animations' frame (the scope,
                                              * the piano's bars, the echo's meter): 30 a second, 10 while a viewer
                                              * watches (the less streamed), 2 while it watches a busy render */
#ifdef PLAT_HOST
static float ovl_test;                       /* (the tests': added to the last block's share, an overload made) */
static float ovl_wtest;                      /* (and to the first core's wait for the second: the second the slower) */
#endif
static void ovl_look(uint32_t n)             /* the render's, each block's start */
{
    static uint32_t age, ok_n;
#if BS2_B3
    static uint32_t wcap = 91u;
#endif
    const uint32_t nv = rmi.age - age;       /* (the piano's voices started since the last look) */
    float est = ovl_p + (float)(nv < 8u ? nv : 8u) * OVL_KV;
#if BS2_B3
    est += (float)b3_new_wheels() * OVL_KW;  /* (and the organ's keys struck: their wheels, shared some with what sounds) */
#endif
#ifdef PLAT_HOST
    est += ovl_test;
#endif
    age = rmi.age;
    const float soft = mirroring() ? OVL_SOFT_MIRROR : OVL_SOFT;
    if (est > soft) {
#ifdef PLAT_HOST
        const uint32_t par = ovl_w + ovl_wtest > 0.02f ? 1u : 0u;   /* (the slower core's half) */
#else
        const uint32_t par = ovl_w > 0.02f ? 1u : 0u;   /* (the slower core's half) */
#endif
        uint32_t k = 1u + (uint32_t)((est - OVL_SOFT) / OVL_KV);   /* (far over: more at once, 3 at most) */
        ok_n = 0;
        k = k > 3u ? 3u : k;
        while (k > 1u && (rmi_trim(par) || rmi_trim(par ^ 1u)))
            k--, ovl_trims++;
        if (rmi_trim(par) || rmi_trim(par ^ 1u))
            ovl_trims++;
        else if (par) {                      /* (the organ's wheels only while the first core waits for the second:
                                              * the organ's is the second's; capped with the first the slower, it was
                                              * thinned for nothing, a trim a second, the test song 2026-12-18) */
#if BS2_B3
            const uint32_t w = b3_nact();    /* (under what it sounds now, not under its cap: none sounding, none cut) */
            if (w > OVL_WMIN + OVL_WSTEP && w - OVL_WSTEP < wcap) {
                wcap = w - OVL_WSTEP;
                b3_cap(wcap);
                ovl_trims++;
            }
#endif
        }
        ovl = 1;
    } else if (est < OVL_EASE && ovl && (ok_n += n) >= (uint32_t)(OVL_BACK_MS * BS2_RATE / 1000.0f)) {
        ok_n = 0;
#if BS2_B3
        wcap = wcap + OVL_WBACK < 91u ? wcap + OVL_WBACK : 91u;
        b3_cap(wcap);
        if (wcap >= 91u)
#endif
            ovl = 0;
    } else if (est >= OVL_EASE)
        ok_n = 0;
}
/* a step's samples of the bass's voice (the render's): its chain, the oscillators to the VCA limiter, into out
 * (before the scope and the volumes). In RAM (the first core's audio path, out of the flash cache's way: the chain
 * cost the same from the flash however small its code), all it calls inlined into it (flatten) */
typedef struct {
    float inc, inv, inc2, inv2, incs, invs, pw1, pw2, ring, l1, l2, ls, noise, le, ofd, dg, dm, sg, lim_th;
    uint32_t wave, wave2, subw, sync, need1, need2, awake, ofm, dist, lim;
    const int32_t *ext;                      /* Ext's samples at the step's first (NULL: none) */
    const fcoef_t *fc;                       /* the filter's for the step; Osc Filter Mod's, made each sample */
    fcoef_t *fm;
    const adsr_t *aenv;
    uint32_t rng;                            /* the noise's (back in it after) */
} vstep_t;
static PLAT_RAM_CODE __attribute__((flatten)) void voice_run(float *out, uint32_t m, vstep_t *k)
{
    const float inc = k->inc, inv = k->inv, inc2 = k->inc2, incs = k->incs;
    uint32_t j, rng = k->rng;
    for (j = 0; j < m; j++) {
        float s, o1, o2;
        uint32_t wrap = (voice.phase += inc) >= 1.0f;
        vel_now += (voice.vel - vel_now) * 0.004f;
        if (wrap)
            voice.phase -= 1.0f;
        if ((voice.phase2 += inc2) >= 1.0f)
            voice.phase2 -= 1.0f;
        if ((voice.phase_sub += incs) >= 1.0f)
            voice.phase_sub -= 1.0f;
        if (!k->awake) {
            rng = rng * 1664525u + 1013904223u;   /* (the noise's on, as if heard; sync's restarts too) */
            if (wrap && k->sync)
                voice.phase2 = voice.phase * inv * inc2;
            out[j] = 0.0f;
            continue;
        }
        o1 = k->need1 ? osc(voice.phase, inc, inv, k->wave, k->pw1) : 0.0f;
        if (wrap && k->sync)                /* hard sync: 1's wrap restarts 2 */
            o2 = k->need2 ? osc_sync(&voice.phase2, &voice.o2, voice.phase * inv, inc2, k->inv2, k->wave2, k->pw2)
                       : (voice.phase2 = voice.phase * inv * inc2, 0.0f);
        else
            o2 = k->need2 ? osc(voice.phase2, inc2, k->inv2, k->wave2, k->pw2) : 0.0f;
        rng = rng * 1664525u + 1013904223u;
        /* the mixer: 1 + 2 at their levels faded to their ring modulation (twice: as loud), the sub (its narrow
         * pulse a quarter), the noise and Ext (full scale as loud as an oscillator); 1 and 2 a sample late */
        s = 0.4f * ((1.0f - k->ring) * (k->l1 * voice.o1 + k->l2 * voice.o2) + 2.0f * k->ring * voice.o1 * voice.o2
                    + (k->ls != 0.0f ? k->ls * osc(voice.phase_sub, incs, k->invs, k->subw, 0.25f) : 0.0f)
                    + k->noise * (float)(int32_t)rng * (1.0f / 2147483648.0f)
                    + (k->ext ? k->le * (float)(k->ext[2u * j] + k->ext[2u * j + 1u]) : 0.0f));
        voice.o1 = o1;
        voice.o2 = o2;
        {
            const fcoef_t *fc = k->fc;
            if (k->ofm) {             /* Osc Filter Mod: oscillator 2 (as it is, before its level) on the cutoff,
                                              * up to 3 octaves either way (the guide gives no scale) */
                fcoef_fm(k->fm, k->fc, vm_exp2f(k->ofd * o2));
                fc = k->fm;
            }
            s = ladder(&voice.flt, fc, s);   /* (one copy: inlined) */
        }
        /* the output's coupling (a one-pole high pass at 5 Hz): what DC the filter passes (the ring's, a tanh's
         * on an uneven wave) settles while the voice runs between notes, so the amplifier's gate is no step */
        voice.dc_y = s - voice.dc_x + DC_POLE * voice.dc_y;
        voice.dc_x = s;
        s = voice.dc_y;
        /* the distortion before the VCA, the Bass Station II's: its character the same as the envelope fades */
        if (k->dist)
            s = overdrive(&voice.dist, s * k->dg) * k->dm;
        else                                 /* (off: from 0 when it comes on, no step) */
            voice.dist.x1 = voice.dist.F1 = 0.0f;
        s *= adsr_step(&voice.amp, k->aenv) * vel_now;
        voice.sag_f += (vm_fabsf(s) - voice.sag_f) * (vm_fabsf(s) > voice.sag_f ? 0.01f : 0.0003f);
        voice.sag_g += (k->sg - voice.sag_g) * 0.02f;
        s *= voice.sag_g;
        if (k->lim) {                 /* the VCA limiter: over its threshold (0 to -24 dB under full), the level
                                              * held to it; the level followed at once up, over about 50 ms down */
            float a = vm_fabsf(s);
            voice.lim_e = a > voice.lim_e ? a : voice.lim_e * 0.99955f;
            if (voice.lim_e > k->lim_th)
                s *= k->lim_th / voice.lim_e;
        }
    out[j] = s;
    }
    k->rng = rng;
}

void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    const uint32_t t_in = plat_ticks24();    /* (the overload's guard: the first core's time in the render) */
    int c2 = 1;                              /* the job (c2_job) on the second core */
    float g0;                                /* MASTER at the block's start */
    static uint32_t rng = 1u;                /* the noise's */
    static uint32_t scope_ph;                /* (the scope's every 4th) */
    static afx_t ax;                         /* AFX: the last key's (read at a block's start), or none */
    uint32_t i, j, m, wave, wave2 = patch.wave2, sync = patch.sync;
    int32_t note, cut;
    float vout[CTRL_N];                      /* (a step's of the bass's voice: voice_run's) */
    float mod[NDEST], lv[NLFO], ring = (float)patch.ring / 127.0f, noise;
    float l1 = (float)patch.lvl1 / 127.0f, l2 = (float)patch.lvl2 / 127.0f, ls = (float)patch.lvl_sub / 127.0f;
    float gl = glide_coef(patch.glide), dc = env_coef(1.2f, CTRL_RATE), sg;
    float hu = env_coef(30.0f, CTRL_RATE), hd = env_coef(60.0f, CTRL_RATE), rs = (float)patch.reso / 127.0f;
    float gain = OUT_FS * MX_HEAD;           /* (the instruments, the echo and the room at MASTER's full, under the mix's
                                              * headroom: the knob last, on the headphones and the speaker alone: plat_usb_audio_full) */
    float r1 = 12.0f * ((float)patch.range1 - RANGE_8), r2 = 12.0f * ((float)patch.range2 - RANGE_8);
    /* the distortion: a tanh after the amplifier (ADAA), into it up to 16 times, made up after it about as loud */
    float dg = 1.0f + (float)patch.dist * (15.0f / 127.0f), dm = fm_rsqrtf(1.0f + 0.25f * (dg - 1.0f));
    float ofd = (float)patch.ofm * (3.0f / 127.0f);   /* Osc Filter Mod's octaves at oscillator 2's top */
    uint32_t subw = SUB_WAVE[patch.sub_wave < NSUBW ? patch.sub_wave : SUB_SQUARE];
    /* Ext: the computer's USB audio, its two sides as one, at its level into the mixer: through the filter, the amp
     * (so a note opens it, as the Bass Station II's Ext In) and the distortion; at 0 it plays apart, after the synth */
    const int32_t *ext = plat_usb_audio_in();
    float le = (float)patch.lvl_ext * (0.5f / 127.0f / 8388608.0f);
    const float bass_vol = (float)(127u - set.bvol_off) * (1.0f / 127.0f);   /* (the bass's own Volume, for the block) */
    const float lim_th = fm_exp2f(-(float)patch.lim * (4.0f / 127.0f));   /* (the VCA limiter's threshold, the block's) */
    const int need1 = l1 != 0.0f || ring != 0.0f,   /* (an oscillator not heard not made: its level 0, no ring, no */
              need2 = l2 != 0.0f || ring != 0.0f || patch.ofm;   /* Osc Filter Mod) */
    adsr_t menv, aenv;
    fcoef_t fc, fm;
#ifdef PLAT_HOST
    float dsum = 0.0f, dabs = 0.0f;
#endif
    plat_usb_audio_route(patch.lvl_ext != 0u);   /* (from the next render) */
    se_apply();                              /* (the Space Echo's knobs, this block's) */
    dr_apply();                              /* (DRUM ROOM's) */
    if (n > APP_BLOCK) {                     /* (rmi_buf's block at most: the rest as another) */
        app_render(lr, APP_BLOCK, master_q12);
        usb_off += APP_BLOCK;
        app_render(lr + 2u * APP_BLOCK, n - APP_BLOCK, master_q12);
        usb_off -= APP_BLOCK;
        return;
    }
    const float ilv[4] = {bass_vol, (float)dt.master * (1.0f / 127.0f), (float)(127u - set.rvol_off) * (1.0f / 127.0f),
                          (float)(127u - set.b3vol_off) * (1.0f / 127.0f)}, lvd = ilv[1];   /* (each instrument's own
                                              * level: its dry's, its POST send's) */
    float ska[4], sdk[4], rka[4], rdk[4];    /* (the sends' gains at the block's end, their step a sample; the room's) */
    se_send_aim(ska, ilv);
    room_aim(rka);
    for (i = 0; i < 4u; i++)
        sdk[i] = (ska[i] - se_k[i]) / (float)n;
    for (i = 0; i < 4u; i++)
        rdk[i] = (rka[i] - room_k[i]) / (float)n;
    const int sramp = sdk[0] != 0.0f || sdk[1] != 0.0f || sdk[2] != 0.0f || sdk[3] != 0.0f || rdk[0] != 0.0f
                      || rdk[1] != 0.0f || rdk[2] != 0.0f || rdk[3] != 0.0f;   /* (a send or the room's on moving: ramped this block;
                                              * else each a constant, no work a sample) */
    midi_in();
    route_follow();
    bq_follow();                             /* (the bass's part: what the voice played, recording) */
    pq_block();                              /* (the parts: the piano's notes before the piano's block) */
    dt_block();
    rmi_block();
#if BS2_B3
    organ_block();                           /* (the organ's sound and its Leslie's speed, before its job) */
#endif
    rmi_place();                             /* (the piano's voices to the cores: before the guard, whose trims go by it) */
    ovl_look(n);                             /* (the overload's guard: this block's load ahead, the notes all set) */
#if PROF_TIMING
    const uint32_t t_job = plat_ticks24();
#endif
    const uint32_t t_job0 = plat_ticks24();  /* (rmi_place's: the first core's work from here to the wait) */
    if (!(plat_cpu2_on() && plat_cpu2_run(c2_job, n)))   /* the organ's block and the RMI's: the second core's
                                              * while the FX bus, the bass and the drums are made here, else first, here */
        c2_job(n), c2 = 0;
    const uint32_t t_r0 = plat_ticks24();
    PLAT_FAR(rmi_job)(n, 0u);                /* (the RMI's first half, beside the second core's: rmi_place's; rmi_mix
                                              * after the wait) */
    const uint32_t r0 = (plat_ticks24() - t_r0) & 0xFFFFFFu;
#if PROF_TIMING
    const uint32_t t_fx = plat_ticks24();
#endif
    PLAT_FAR(fx_job)();                      /* (the FX bus's: the last block's sends, beside the organ; in RAM) */
#if PROF_TIMING
    prof_c2[2] = (plat_ticks24() - t_fx) & 0xFFFFFFu;
#endif
    g0 = gain_now;
    dq_block();
    if (!afx_on)
        ax = (afx_t){-1, 0, 0, 0};
    else if (voice_note >= 0)
        ax = AFX[(uint32_t)(((voice_note - 53 - 12 * set.octave) % NKEYS + NKEYS) % NKEYS)];
    wave = ax.wave >= 0 ? (uint32_t)ax.wave : patch.wave1;
    cut = clamp((int32_t)patch.cutoff + ax.cut, 0, 127);
    noise = (float)clamp((int32_t)patch.noise + ax.noise, 0, 127) * (0.7f / 127.0f);
    adsr_set(&menv, att_time(patch.menv_a), dec_time((uint32_t)clamp((int32_t)patch.menv_d + ax.dec, 0, 127)),
             (float)patch.menv_s / 127.0f, rel_time(patch.menv_r), CTRL_RATE, patch.env_loop[1], patch.env_count[1],
             patch.env_fixed[1]);
    adsr_set(&aenv, att_time(patch.amp_a), dec_time((uint32_t)clamp((int32_t)patch.amp_d + ax.dec, 0, 127)),
             (float)patch.amp_s / 127.0f, rel_time(patch.amp_r), BS2_RATE, patch.env_loop[0], patch.env_count[0],
             patch.env_fixed[0]);
    for (i = 0; i < 4u; i++)                 /* (a silent filter's states would sink into denormals) */
        voice.flt.s[i] = fm_flush(voice.flt.s[i]);
    voice.flt.hs = fm_flush(voice.flt.hs);
    voice.dc_y = fm_flush(voice.dc_y);
#if PROF_TIMING
    uint32_t pv[5] = {0, 0, 0, 0, 0}, pt = 0;
#endif
    for (i = 0; i < n; i += m) {             /* a modulation step, then its samples */
#if PROF_TIMING
        pt = plat_ticks24();
#endif
        float inc = 0.0f, inc2 = 0.0f, inv, inv2, incs, invs, e, pw1, pw2, kt;
        m = n - i < CTRL_N ? n - i : CTRL_N;
        eng_run(m);
        note = voice_note;                   /* the gate, read once a step */
        if (voice_trig != voice.trig) {      /* a note-on: each envelope attacks from where it is, as its Triggering
                                              * has it (Multi: always; Single, Autoglide: not legato) */
            uint32_t leg = voice_legato;
            voice.trig = voice_trig;
            voice.vel = vel_gain(voice_vel, patch.vel_amp);
            voice.vm = vel_gain(voice_vel, patch.vel_menv);
            if (voice.amp.stage == ENV_IDLE) /* (from silence: at once, the attack as it was) */
                vel_now = voice.vel;
            if (!leg || patch.env_trig[0] == ENVT_MULTI) {
                voice.amp.stage = ENV_ATTACK;
                voice.amp.loops = 0;
            }
            if (!leg || patch.env_trig[1] == ENVT_MULTI) {
                voice.menv.stage = ENV_ATTACK;
                voice.menv.loops = 0;
            }
            if (!leg)                        /* the LFOs' keysync and delay: a note on its own */
                for (j = 0; j < NLFO; j++)
                    lfo_note(&lfo[j], patch.lfo_keysync[j], patch.lfo_delay[j]);
            /* Autoglide (either envelope's): the glide on legato notes alone, a note on its own at once */
            if (!leg && (patch.env_trig[0] == ENVT_AUTOGLIDE || patch.env_trig[1] == ENVT_AUTOGLIDE) && voice_note >= 0)
                voice.pitch = (float)voice_note;
        }
        if (note >= 0) {
            if (voice.note < 0)              /* (the first note: nothing to glide from) */
                voice.pitch = (float)note;
            voice.note = note;
        } else {
            env_release(&voice.amp);
            env_release(&voice.menv);
        }
        e = mod_step(&menv, m, mod, lv) * voice.vm;
        drift_step(dc);
        heat_step(rs, hu, hd);
        sg = sag_gain();
        mod[DEST_CUTOFF] += e * (float)patch.menv_cut;
        kt = TRK_SEMI * (voice.pitch - TRK_C3) * (float)patch.key_trk * (1.0f / 7.0f);
        filter_coefs(&fc, &patch, fm_clampf((float)cut + kt + 127.0f * mod[DEST_CUTOFF], 0.0f, 127.0f));
        if (patch.ofm)
            fm = fc;                         /* (Osc Filter Mod's: the step's, its stages each sample's) */
        if (voice.note >= 0) {               /* (held under Nyquist: PolyBLEP wants a step under half a turn) */
            float p1 = voice.pitch - 69.0f + (float)set.tune * 0.01f;
            voice.pitch += ((float)voice.note - voice.pitch) * gl;
            inc = fm_minf(440.0f * fm_exp2f((p1 + voice.drift[0] + r1 + (float)patch.coarse1 + (float)patch.fine1 * 0.01f
                                            + 12.0f * (mod[DEST_PITCH] + e * (float)patch.menv_o1)) / 12.0f) / BS2_RATE,
                          0.4f);
            inc2 = fm_minf(440.0f * fm_exp2f((p1 + voice.drift[1] + r2 + (float)patch.coarse2 + (float)patch.fine2 * 0.01f
                                              + 12.0f * (mod[DEST_OSC2] + e * (float)patch.menv_o2)) / 12.0f)
                               / BS2_RATE, 0.4f);
        }
        inv = inc > 0.0f ? 1.0f / inc : 0.0f;
        inv2 = inc2 > 0.0f ? 1.0f / inc2 : 0.0f;
        pw1 = pulse_width(wave, patch.pw1, patch.pwm1, lv[1], 63.0f * e * (float)patch.menv_pw1);
        pw2 = pulse_width(wave2, patch.pw2, patch.pwm2, lv[1], 63.0f * e * (float)patch.menv_pw2);
        scope_inc = inc;
        incs = inc * (patch.sub_oct == 2u ? 0.25f : 0.5f);
        invs = incs > 0.0f ? 1.0f / incs : 0.0f;
#ifdef PLAT_HOST
        cut_now = (int32_t)fm_clampf((float)cut + kt + 127.0f * mod[DEST_CUTOFF], 0.0f, 127.0f);
        pw1_now = (int32_t)(1000.0f * pw1);
        cents_now = (int32_t)(1200.0f * (mod[DEST_PITCH] + e * (float)patch.menv_o1));
        pitch_now = (int32_t)(100.0f * voice.pitch);
        sag_now = (int32_t)(1000.0f * sg);
#endif
        static uint32_t closed;              /* (samples the amplifier has been closed) */
        closed = voice.amp.stage == ENV_IDLE ? closed + (closed < BS2_SLEEP ? m : 0u) : 0u;
        const int awake = closed < BS2_SLEEP;   /* (asleep: the amplifier closed a second, its level exactly 0, so the
                                              * chain's output is silence: not made; the phases, the steps, MASTER's and
                                              * the velocity's slews run on. A second: notes played on keep the filter
                                              * as it was, only the first after a rest finds it settled where it was) */
#if PROF_TIMING
        PROF_V(0);
#endif
        {
            const vstep_t k0 = {inc, inv, inc2, inv2, incs, invs, pw1, pw2, ring, l1, l2, ls, noise, le, ofd, dg, dm, sg,
                                lim_th, wave, wave2, subw, sync, (uint32_t)need1, (uint32_t)need2, (uint32_t)awake,
                                patch.ofm, patch.dist, patch.lim, ext ? ext + 2u * i : 0, &fc, &fm, &aenv, rng};
            vstep_t k = k0;
            PLAT_FAR(voice_run)(vout, m, &k);
            rng = k.rng;
        }
#if PROF_TIMING
        PROF_V(1);
#endif
        for (j = 0; j < m; j++) {
            float s = vout[j];
            gain_now += (gain - gain_now) * 0.004f;                  /* ~5 ms: turning MASTER does not click */
            if (!(++scope_ph & 3u))          /* (HOME's scope: every 4th, before the volume) */
                scope_buf[scope_w++ & (SCOPE_N - 1u)] = (int8_t)fm_clampf(s * 100.0f, -127.0f, 127.0f);
            s *= BASS_MIX * gain_now;        /* (before the bass's own Volume: its PRE send's) */
            const float bp = s;
            s *= bass_vol;
#ifdef PLAT_HOST
            dsum += s;
            dabs += fm_fabsf(s);
#endif
            dq_sample();
            {
                const float g = DT_MIX * gain_now, b = s, ji = (float)(i + j),
                            dp = dt_next(g, sramp ? lvd * (room_k[0] + rdk[0] * ji) : lvd * room_k[0]) + dq_click_next() * g;   /* the drums: after the bass's chain, over its
                                                  * level (hits, it sustains), under their own MASTER VOLUME (K2): dp
                                                  * before it */
                s += dp * lvd;
                mix_bass[i + j] = b;
                mix_se[i + j] = sramp ? bp * (se_k[0] + sdk[0] * ji) + dp * (se_k[1] + sdk[1] * ji)
                                      : bp * se_k[0] + dp * se_k[1];   /* (the Space Echo's sends: PRE or POST,
                                                  * se_send_aim) */
            }
            mix_pre[i + j] = s;              /* (the RMI's yet to come: the sample and its room sends kept till then) */
            mix_send[i + j] = fx.room;
            fx.room = 0.0f;
#if PROF_TIMING
            PROF_V(4);
#endif
        }
    }
    const uint32_t t_w0 = plat_ticks24();    /* (the wait's: the guard's ovl_w) */
#if PROF_TIMING
    const uint32_t t_wait = t_w0;
#endif
    if (c2 && plat_cpu2_wait() != 0)         /* (given up: the job dropped, so here) */
        c2_job(n), c2 = 0;
    {                                        /* (rmi_place's measures for the next block) */
        const uint32_t w0 = (t_w0 - t_job0) & 0xFFFFFFu, c1 = c2_ticks & 0xFFFFFFu, r1 = c2 ? rmi_t1 : 0u;
        uint32_t k, nv = 0;
        for (k = 0; k < RMI_NV; k++)
            nv += rmi.v[k].key != RMI_NK;
        rmi_base0 = w0 > r0 ? w0 - r0 : 0u;
        rmi_base1 = !c2 ? 0u : c1 > r1 ? c1 - r1 : 1u;
        if (nv)
            rmi_vc += ((float)(r0 + r1) / (float)nv - rmi_vc) * 0.25f;
    }
    rmi_mix(n);                              /* (the RMI's two halves, both done) */
#if PROF_TIMING
    uint32_t t_back = plat_ticks24();
    const uint32_t t_back0 = t_back;         /* (the wait's end: the second core's lag after its job, the profiler's) */
#endif
    cpu2_q12 = c2 ? (cpu2_q12 * 15u + (uint32_t)((float)c2_ticks * 4096.0f * BS2_RATE
                                             / ((float)n * (float)PLAT_TICKS_PER_US * 1e6f)) + 8u) / 16u
                  : 0u;                      /* (the second core's load, smoothed as the platform's: about 16 blocks) */
    ovl_w = (float)((plat_ticks24() - t_w0) & 0xFFFFFFu) * BS2_RATE / ((float)n * (float)PLAT_TICKS_PER_US * 1e6f);
    {                                        /* the RMI: as the drums, after the bass's chain, under its own volume (MASTER
                                              * across the block as it went); then the FX bus's returns (the last
                                              * block's: fx_take), on the master */
        const float rvp = RMI_MIX * 0.3f, dg = (gain_now - g0) / (float)n;   /* (before their own volumes: lv) */
        const float rm_k = RMI_SEND * room_k[1], om_k = B3_ROOM_SEND * room_k[2], bm_k = BASS_ROOM_SEND * room_k[3];   /* (the room's sends, still: a
                                              * block's constants) */
#if BS2_B3
        const float ovp = RMI_MIX * 0.3f * (opatch.vol_soft ? 0.5f : 1.0f);   /* (the organ's VOLUME tab SOFT: 6 dB down) */
#endif
#if BS2_B3
        const uint32_t woke = rmi_woke || (b3_on && b3_ringing()) || (room_k[3] > 0.0f && voice.amp.stage != ENV_IDLE);   /* (the RMI or the organ's notes sounded: the
                                              * FX bus woken, its room; not the rotors' wind alone, for ever) */
#else
        const uint32_t woke = rmi_woke || (room_k[3] > 0.0f && voice.amp.stage != ENV_IDLE);
#endif
        uint32_t ur = 0;                     /* the USB audio's own channels (fm1.toml usb_audio_channels): the bass, the
                                              * drums, the piano, the echo's return, the organ's left and right, after
                                              * MASTER as the master's; NULL while no computer records */
        int16_t *u = PLAT_USB_CH >= 4 ? plat_usb_ch(usb_off, &ur) : 0;
        const int stems = !mirroring();      /* (a screen mirror watching: the stems silent, the master alone: their
                                              * making's time for the mirror's interrupts; a mirror app takes no stems) */
        const float inv = 1.0f / (float)n;
        float aim[NMX][2];
        mx_par_t mp;
        uint32_t uon = 0;
        float gd[NMX];
        mx_aim(aim);
        duck_gains(gd, n);
        for (i = 0; i < NMX; i++) {          /* (each strip's gains under the kick's duck: the last block's to this one's) */
            mp.g[i][0] = mx_g[i][0] * dk_g[i], mp.g[i][1] = mx_g[i][1] * dk_g[i];
            mp.dg[i][0] = (aim[i][0] * gd[i] - mp.g[i][0]) * inv, mp.dg[i][1] = (aim[i][1] * gd[i] - mp.g[i][1]) * inv;
            dk_g[i] = gd[i];
            mx_drv_set(&mp.dv[i], 0u);           /* (the strips' own drives retired: the Bestie's overdrive the mix's, bus) */
        }
        mx_drv_set(&mp.od, set.mix_odrive);
        mp.bus.in = 1.0f / (1.2f * OUT_FS * MX_HEAD), mp.bus.out = 1.2f * OUT_FS * MX_HEAD;   /* (the mix amp's rails: a
                                              * channel at noon (an instrument's note ~0.09 of full scale) clean, +6 dB
                                              * warming, +20 dB driven hard) */
        mp.fbk = (float)set.mix_fb * (FB_K / 127.0f);
        mp.fch = 0.07f * fm_exp2f(((float)set.mix_tone - 64.0f) * (4.0f / 64.0f));   /* (about 500 Hz .. 8 kHz) */
        mp.fcl = 0.125f * mp.fch;
        mp.ceil = lim_ceil() * MX_HEAD;     /* (the limiter's ceiling at the headroom's level; made up after it, mv) */
        mp.mv0 = mp.mv1 = 1.0f / MX_HEAD;    /* (the headroom made up: the line out, USB's, at full; MASTER after it, the
                                              * platform's, on the headphones and the speaker alone) */
        if (!set.mix_fb)                     /* (off: the loop empty, to start clean) */
            mx_fb_clear();
        for (i = 0; i < 4u; i++) {           /* (the channels' TREBLE and BASS: the last block's gains to this one's) */
            mp.eqb[i][0] = eq_gb[i], mp.eqt[i][0] = eq_gt[i];
            eq_gb[i] = mp.eqb[i][1] = eq_gain(set.mix_bass[i]), eq_gt[i] = mp.eqt[i][1] = eq_gain(set.mix_treb[i]);
        }
        static float rv_on = 1.0f;           /* (the reverb's return: MIX HOME's mute and solo, faded across a block) */
        const float rv0 = rv_on, drv = (mk_room_on() - rv0) / (float)n;
        rv_on = mk_room_on();
        for (i = 0; i < n; i++) {            /* the strips' sources, the USB audio's stems (the mix: mx_block, after) */
#if BS2_B3
            const float gi = g0 + dg * (float)i, rp = rmi_buf[i] * rvp * gi, op = b3_mid[i] * ovp * gi, r = rp * ilv[2],
                        o = op * ilv[3];      /* (the RMI's; the organ's middle, its own part: its own sends; rp, op
                                              * before their levels) */
            const float sd = b3_side[i] * ovp * ilv[3] * gi;   /* (the organ's sides: its Leslie in stereo) */
#else
            const float rp = rmi_buf[i] * rvp * (g0 + dg * (float)i), r = rp * ilv[2], op = 0.0f, o = 0.0f, sd = 0.0f;
#endif
            float e;
            const float fi = (float)i,
                        ret = sramp ? fx_take(i, mix_send[i] + (r * RMI_SEND * (room_k[1] + rdk[1] * fi)
                                                                + o * B3_ROOM_SEND * (room_k[2] + rdk[2] * fi)
                                                                + mix_bass[i] * BASS_ROOM_SEND * (room_k[3] + rdk[3] * fi)) * room_test,
                                              mix_se[i] + rp * (se_k[2] + sdk[2] * fi) + op * (se_k[3] + sdk[3] * fi), &e)
                                    : fx_take(i, mix_send[i] + (r * rm_k + o * om_k + mix_bass[i] * bm_k) * room_test,
                                              mix_se[i] + rp * se_k[2] + op * se_k[3], &e);
            mx_src[MXS_BASS][i] = mix_bass[i], mx_src[MXS_DRUMS][i] = mix_pre[i] - mix_bass[i], mx_src[MXS_PIANO][i] = r;
            mx_src[MXS_ORGL][i] = o + sd, mx_src[MXS_ORGR][i] = o - sd, mx_src[MXS_ECHO][i] = e, mx_src[MXS_ROOM][i] = (ret - e) * (rv0 + drv * (float)i);
            if (u && !ur)                    /* (the ring wrapped: from here) */
                u = plat_usb_ch(usb_off + i, &ur);
            if (u && !stems) {               /* (silence, not the ring's old samples again) */
                uint32_t c;
                for (c = 0; c < (uint32_t)PLAT_USB_CH; c++)
                    u[c] = 0;
            } else if (u) {
                u[0] = usb_s16(mix_bass[i] * (1.0f / MX_HEAD)), u[1] = usb_s16((mix_pre[i] - mix_bass[i]) * (1.0f / MX_HEAD));
                u[2] = usb_s16(r * (1.0f / MX_HEAD)), u[3] = usb_s16(e * (1.0f / MX_HEAD));   /* (the stems at full
                                              * scale: the headroom made up) */
#if BS2_B3
                if (PLAT_USB_CH >= 6)        /* (the organ's, its Leslie's two sides) */
                    u[4] = usb_s16((o + sd) * (1.0f / MX_HEAD)), u[5] = usb_s16((o - sd) * (1.0f / MX_HEAD));
#endif
#ifdef PLAT_HOST
                {                            /* (each channel's peak: the tests' usbpk; the master's after the mix) */
                    uint32_t c;
                    for (c = 2u; c < 2u + (uint32_t)PLAT_USB_CH; c++) {
                        const int32_t a = u[c - 2u] < 0 ? -u[c - 2u] : u[c - 2u];
                        usb_pk[c] = a > usb_pk[c] ? a : usb_pk[c];
                        usb_ms[c] += (double)a * (double)a;
                    }
                    usb_msn++;
                }
#endif
                uon = 1;
                u += PLAT_USB_CH_STRIDE, ur--;
            }
        }
#if PROF_TIMING
        const uint32_t t_mx = plat_ticks24();   /* (F: the sources, the stems; M: the mix) */
#endif
        PLAT_FAR(mx_block)(lr, n, &mp);      /* (MIX HOME's: RAM code, bs2_fx.c) */
#if PROF_TIMING
        prof_add(18, (plat_ticks24() - t_mx) & 0xFFFFFFu, n);
        t_back += (plat_ticks24() - t_mx) & 0xFFFFFFu;   /* (F without it) */
#endif
#ifdef PLAT_HOST
        for (i = 0; uon && i < n; i++) {     /* (the master's peaks, as the computer records it) */
            uint32_t c;
            for (c = 0; c < 2u; c++) {
                const int32_t a = (lr[2u * i + c] < 0 ? -lr[2u * i + c] : lr[2u * i + c]) / 256;
                usb_pk[c] = a > usb_pk[c] ? a : usb_pk[c];
                usb_ms[c] += (double)a * (double)a;
            }
        }
#else
        (void)uon;
#endif
        fx_kept(n, g0, dg, woke);
        memcpy(mx_g, aim, sizeof mx_g);
        memcpy(se_k, ska, sizeof se_k);
        memcpy(room_k, rka, sizeof room_k);
    }
    ovl_p = (float)((plat_ticks24() - t_in) & 0xFFFFFFu) * BS2_RATE / ((float)n * (float)PLAT_TICKS_PER_US * 1e6f);   /* (the
                                              * whole render's share, the mix and all: the guard's, next block) */
#if PROF_TIMING
    {
        const uint32_t t_end = plat_ticks24();
        prof_add(0, (t_job - t_in) & 0xFFFFFFu, n), prof_add(1, (t_wait - t_job) & 0xFFFFFFu, n);
        prof_add(2, (t_back0 - t_wait) & 0xFFFFFFu, n), prof_add(3, (t_end - t_back) & 0xFFFFFFu, n);   /* (W the wait
                                              * alone: t_back has the mix's added by now, M apart, for F's sake) */
        prof_add(4, prof_c2[0], n), prof_add(5, prof_c2[1], n), prof_add(6, prof_c2[2], n);
        for (uint32_t k = 0; k < 5u; k++)
            prof_add(7u + k, pv[k], n);
        for (uint32_t k = 0; k < 6u; k++)
            prof_add(12u + k, prof2[k], n), prof2[k] = 0;
        {                                    /* (the worst block: the first core's whole, P B W F and the mix) */
            const uint32_t tot = prof_cur[0] + prof_cur[1] + prof_cur[2] + prof_cur[3] + prof_cur[18];
            uint32_t nv = 0, k;
            if (tot >= prof_wst[0]) {        /* ([0] the whole, [1 + k] part k, [20] the RMI's voices, [21] the wheels,
                                              * [22] the second core's start after the hand-over, [23] the first's
                                              * wait past the job's end, % of the block) */
                const uint32_t blk = n * PLAT_TICKS_PER_US * 1000000u / 44100u;
                prof_wst[22] = c2 ? ((c2_t0 - t_job) & 0xFFFFFFu) * 100u / blk : 0u;
                prof_wst[23] = c2 ? ((t_back0 - c2_t2) & 0xFFFFFFu) * 100u / blk : 0u;
                for (k = 0; k < RMI_NV; k++)
                    nv += rmi.v[k].key != RMI_NK;
                memcpy(prof_wst + 1, prof_cur, sizeof prof_cur);
                prof_wst[0] = tot;
                prof_wst[20] = nv;
#if BS2_B3
                prof_wst[21] = b3_nact();
#endif
            }
        }
        prof_nb++;
    }
#endif
#ifdef PLAT_HOST
    {
        static float ds, da;                 /* the sums, leaking a block's 3 % */
        ds = 0.97f * ds + dsum;
        da = 0.97f * da + dabs;
        dc_now = da > 0.0f ? (int32_t)(1000.0f * fm_fabsf(ds) / da) : 0;
    }
#endif
}

void app_panic(void)                         /* (the platform's only: a restore, an update, a restart) */
{
    clk_hold = 1;
    seq_auto = 0;
    voice_note = -1;
    voice.amp.lvl = voice.menv.lvl = 0.0f;
    voice.amp.stage = voice.menv.stage = ENV_IDLE;
}

/* the first sequence: v0.7's line, C3, D#3 tied over two steps */
#define SEQ_LINE {.len = 8, .step = {48, 48, 60, 48, 51, 51, 55, 58, SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST,        \
                                          SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST,        \
                                          SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST,        \
                                          SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST, SEQ_REST},                 \
                       .leg = {1u << 4}}
static void seq_line(seqmem_t *q)
{
    static const seqmem_t T = SEQ_LINE;
    *q = T;
}
static void patch_defaults(patch_t *p)       /* the sound at first power-on: no modulation (the amounts at 0) */
{
    static const patch_t D = {
        .wave1 = WAVE_SAW, .wave2 = WAVE_SAW, .coarse2 = 0,
        .fine2 = 7,                          /* a little apart: the two saws beat */
        .sub_oct = 1, .filter = FLT_LP24, .cutoff = 100, .reso = 20, .drive = 0,
        .menv_a = 0, .menv_d = 70, .menv_s = 0, .menv_r = 50, .menv_cut = 0, .menv_o1 = 0,
        .lfo = {{.wave = LFO_TRI, .rate = 75}, {.wave = LFO_TRI, .rate = 52}},   /* (the INIT PATCH's: 7.9 Hz, 3 Hz) */
        .lfo_keysync = {0, 1},
        .arp_on = 0, .arp_mode = ARP_UP, .arp_oct = 1, .latch = 0, .gate = 50, .tempo = 120,
        .menv_o2 = 0, .pw1 = 50, .pw2 = 50, .pwm1 = 0, .pwm2 = 0, .noise = 0, .glide = 0, .rhythm = NRHY,
        .swing = 50,
        .lvl1 = 127, .lvl2 = 127, .lvl_sub = 89,   /* (the sub at 0.7: version 4's mix) */
        .sub_wave = SUB_SQUARE, .range1 = RANGE_8, .range2 = RANGE_8,
        .amp_a = 14, .amp_d = 75, .amp_s = 89, .amp_r = 64,   /* version 4's: 12 ms, 270 ms to 70 %, 360 ms */
        .dist = 0,
        .arp_retrig = 1,
        .vel_amp = 63,                       /* (a soft note quieter: as the FM-1 has always played) */
        .key_trk = 7,                        /* (full: the Bass Station II's own) */
    };
    *p = D;
    seq_line(&p->sq);
}
static void patch_fill(patch_t *p, uint32_t from)   /* the bytes from FROM on: 0 to the arp, then the defaults' */
{
    patch_t d;
    uint32_t i;
    patch_defaults(&d);
    for (i = from; i < sizeof(patch_t); i++)
        ((uint8_t *)p)[i] = i < offsetof(patch_t, arp_on) ? 0u : ((const uint8_t *)&d)[i];
}

/* --------------------------------------------------------------- settings --- */
static uint8_t *mo_mix_ref(uint32_t j);
static void mo_hand_set(settings_t *s)       /* the Space Echo's knobs and MIX HOME's in s as the hand left them, under the motion loop's */
{
    uint32_t i;
    if (mo.n)
        for (i = 0; i < MO_NSE; i++)
            ((uint8_t *)s)[MO_SE_AT[i]] = mo.hv[MO_SE + i];
    if (mo.n) {
        uint8_t *const base = (uint8_t *)&set;
        s->b3vol_off = mo.hv[MO_OVOL];       /* (the organ's volume too; MIX HOME's, the drums' level apart: theirs) */
        for (i = 0; i < MO_NMIX; i++)
            if (mo_mix_ref(i) != &dt.master)
                ((uint8_t *)s)[mo_mix_ref(i) - base] = mo.hv[MO_MIX + i];
    }
}
static int set_store(void)                   /* the settings into the store: 0 done */
{
    settings_t s = set;
    int r;
    mo_hand_set(&s);
    r = store_save(OBJ_SETTINGS, &s, sizeof s);
    if (r == 0)
        set_kept = s;
    return r;
}
int app_cpu_396(void)                        /* CPU BOOST, at the start (APP_CPU_396): the saved settings' (none, or an older
                                              * record without it: the stock 360) */
{
    uint8_t h[offsetof(settings_t, cpu_boost) + 1u];
    uint32_t magic;
    if (plat_store_head(OBJ_SETTINGS, h, sizeof h) != (int)sizeof h)
        return 0;
    memcpy(&magic, h + offsetof(settings_t, magic), sizeof magic);   /* (byte by byte: the buffer's alignment a byte's) */
    return magic == SET_MAGIC && h[offsetof(settings_t, cpu_boost)] == 1u;
}
static void settings_defaults(settings_t *s)
{
    memset(s, 0, sizeof *s);                 /* (what isn't set below: 0, the volumes full, the spares clear) */
    memset(s->mix_pan, 64, sizeof s->mix_pan);   /* (MIX HOME: every strip in the middle, the ceiling -0.3 dB) */
    memset(s->mix_lvl, 64, sizeof s->mix_lvl);   /* (its channels' levels at unity) */
    s->mix_ceil = 124;
    s->mix_tone = 64;
    s->mix_duck[MX_DRUMS] = 64;              /* (the duck off; its release, when on, about 140 ms) */
    memset(s->mix_treb, 64, sizeof s->mix_treb);   /* (the 850's tone flat; the room as before: the drums and the
                                              * piano in it, the bass and the organ not) */
    memset(s->mix_bass, 64, sizeof s->mix_bass);
    s->mix_rev[MX_DRUMS] = s->mix_rev[MX_PIANO] = 64;
    memset(s->rv_par, 64, sizeof s->rv_par);   /* (MIX REVERB's other types: each as voiced) */
    s->magic = SET_MAGIC;
    s->octave = 0;
    s->slot = 0;
    s->ble_off = 0;
    s->chan = 1;
    s->local = 1;
    s->at_out = 1;
    s->clk_out = 1;
    s->tune = 0;
    s->clock = CLK_AUTO;
    s->vcurve = VC_NORMAL;
    s->cc_chan = 1;
    s->knobs = KN_NORMAL;
    s->hints = 1;
    s->spk = s->pop = s->zoom_off = 0;           /* (spk 0: FLAT; pop 0: 1.5 s; zoom_off 0: AUTO) */
    s->dchan = s->dcc_chan = 10;            /* (the drums: GM's channel) */
    s->dswing_lock = s->dtrans_off = 0;
    s->droll = DQ_ROLL_DEF;
    s->rmi_tabs = 1u << RT_PIANO;            /* (the RMI: PIANO down, its BASS in the middle) */
    s->rmi_bass = 64;
    s->se_rate = s->se_int = s->se_echo = s->se_rev = s->se_bass = s->se_treb = s->se_input = 64;   /* (the Space
                                              * Echo: every knob at 5, as its manual's standard settings; mode 7 (head 3
                                              * and the spring), settling: 10 and 11 run away at 5) */
    s->se_mode = 6;
    s->se_wow = 13;
    memset(s->se_voice, 64, sizeof s->se_voice);   /* (ECHO VOICE: as modelled) */
    memset(s->droom, 64, sizeof s->droom);   /* (DRUM ROOM: as modelled) */
    memset(s->les, 64, sizeof s->les);       /* (the Leslie's trimmers: the 122's) */
    s->oswell_rest = 89;                     /* (KEY SWELL's rest: 70 %) */
    s->at_amt[0] = s->mw_amt[1] = 10;        /* (as the Bass Station II's Init Patch: aftertouch on the filter, the mod
                                              * wheel a vibrato; the bend an octave) */
    s->bend = 12;
    s->rmi_chan = s->rmi_cc_chan = 3;        /* (the RMI: channel 3, as before its page; ROUTE off) */                          /* (WOW: Outer Space 2's own default, a tenth) */
    {
        static const seqmem_t E = {.len = 0, .step = {SEQ_REST}};
        uint32_t i, j;
        seq_line(&s->mem[0]);
        for (i = 1; i < NSEQ; i++) {         /* (2..4 empty: recorded into) */
            s->mem[i] = E;
            for (j = 0; j < NSTEPS; j++)
                s->mem[i].step[j] = SEQ_REST;
        }
    }
}

/* the patch bank (OBJ_PATCHES): every slot's patch, saved whole. A record of another magic, version, slot count or
 * patch size (another layout of patch_t) is not read: the bank starts from the defaults; and each patch read is held
 * to its controls' ranges (patch_sane), so a damaged field cannot reach the audio as an index out of its table */
#define BANK_MAGIC 0x50325342u           /* "BS2P" */
#define BANK_VERSION 13u                 /* patch_t's layout: one more at each change (2: sync, ring; 3: arp, seq;
                                          * 4: the mod envelope's three depths, PW, noise, glide, rhythm, swing;
                                          * 5: the levels, the sub's wave, the ranges, the amp envelope, distortion;
                                          * 6: the arp's retrig, and its UPDOWN2 before PLAYED;
                                          * 7: oscillator 1's tune, the mod envelope on the widths, the velocities,
                                          * the key tracking; 8: the sequence's 32 steps and their legato;
                                          * 9: the external input's level; 10: the LFOs' depths, the Bass Station
                                          * II's places, for a destination and an amount; 11: the envelopes'
                                          * triggering, retriggering and fixed sustain; 12: the LFOs' delay, slew,
                                          * keysync and sync, their speed 8 bits, no sine; 13: Osc Filter Mod,
                                          * the VCA limiter) */
#define BANK_V1_PSIZE 24u                /* version 1's patch_t: version 2's up to the ring (sync its spare, 0) */
#define BANK_V2_PSIZE 25u                /* version 2's: version 3's up to the arp */
#define BANK_V3_PSIZE 49u                /* version 3's: version 4's up to menv_o2 (its menv_cut, menv_o1 a DEST_*
                                          * and an amount) */
#define BANK_V4_PSIZE 58u                /* version 4's: version 5's up to the levels */
#define BANK_V5_PSIZE 69u                /* version 5's: version 6's up to the arp's retrig */
#define BANK_V6_PSIZE 70u                /* version 6's: version 7's up to oscillator 1's tune */
#define BANK_V7_PSIZE 77u                /* version 7's: version 8's but the sequence's steps 17..32 and legato */
#define BANK_V8_PSIZE (BANK_V7_PSIZE + SEQ_GAP_N)   /* version 8's: version 9's up to the external input's level */
#define BANK_V9_PSIZE (BANK_V8_PSIZE + 1u)   /* version 9's: version 10's, the LFOs a destination and an amount */
#define BANK_V10_PSIZE BANK_V9_PSIZE    /* version 10's: version 11's up to the envelopes' triggering */
#define BANK_V11_PSIZE (BANK_V10_PSIZE + 8u)   /* version 11's: version 12's up to the LFOs' delay */
#define BANK_V12_PSIZE (BANK_V11_PSIZE + 10u)  /* version 12's: version 13's up to Osc Filter Mod */
#define SEQ_GAP (offsetof(patch_t, sq.step) + 16u)   /* where version 7's patches (3's on) lack those, SEQ_GAP_N */
#define SEQ_GAP_N (NSTEPS - 16u + NSTEPS / 8u)
#define V7_TIE 129u                      /* version 7's tie, a step of its own: legato from the step before now */
#define NPSLOT 32u                       /* a bank page's slots: a store object each (OBJ_PATCHES, OBJ_PATCHES1..3) */
#define NBANKP 4u                        /* the pages */
#define NSLOTS (NBANKP * NPSLOT)         /* the slots: 128, as a Bass Station II's */
#define ONSLOT 32u                           /* the organ's (bs2_organ.c) */
typedef struct {
    uint32_t magic;
    uint16_t version;
    uint8_t nslots, psize;               /* (nslots: a page's, NPSLOT) */
    patch_t p[NPSLOT];
} bank_t;
_Static_assert(sizeof(bank_t) <= PLAT_STORE_MAX, "a bank page fits a store object");
_Static_assert(offsetof(patch_t, ring) == BANK_V1_PSIZE, "version 1's patches are version 2's without the ring");
_Static_assert(offsetof(patch_t, arp_on) == BANK_V2_PSIZE, "version 2's patches are version 3's without the arp");
_Static_assert(SEQ_GAP > BANK_V2_PSIZE && SEQ_GAP <= BANK_V3_PSIZE, "the gap: in version 3's patches on, not 2's");
_Static_assert(offsetof(patch_t, menv_o2) == BANK_V3_PSIZE + SEQ_GAP_N, "version 3's: 4's without menv_o2 on");
_Static_assert(offsetof(patch_t, lvl1) == BANK_V4_PSIZE + SEQ_GAP_N, "version 4's: 5's without the levels on");
_Static_assert(offsetof(patch_t, arp_retrig) == BANK_V5_PSIZE + SEQ_GAP_N, "version 5's: 6's without retrig");
_Static_assert(offsetof(patch_t, coarse1) == BANK_V6_PSIZE + SEQ_GAP_N, "version 6's: 7's without coarse1 on");
_Static_assert(offsetof(patch_t, lvl_ext) == BANK_V8_PSIZE, "version 8's: 9's without lvl_ext");
_Static_assert(offsetof(patch_t, env_trig) == BANK_V10_PSIZE, "version 10's: 11's without the envelopes' modes");
_Static_assert(offsetof(patch_t, lfo_delay) == BANK_V11_PSIZE, "version 11's: 12's without the LFOs' delay on");
_Static_assert(offsetof(patch_t, ofm) == BANK_V12_PSIZE, "version 12's: 13's without Osc Filter Mod on");
_Static_assert(sizeof(settings_t) <= PLAT_STORE_MAX, "the settings fit a store object");
_Static_assert(sizeof(settings_t) == SET_V20_SIZE + 16u, "the settings end with no padding");
_Static_assert(offsetof(settings_t, mw_amt[3]) < 256u, "every setting a param_t's offset (a byte) reaches");
static bank_t bank[NBANKP] PLAT_POOL;
#define BANK_P(s) (bank[(s) / NPSLOT].p[(s) % NPSLOT])   /* slot s's patch */
static uint32_t bank_obj(uint32_t pg) { return pg ? OBJ_PATCHES1 + pg - 1u : OBJ_PATCHES; }   /* page pg's object */
/* the slots' names (OBJ_NAMES): a Bass Station II's 16 characters each, kept apart from the patches (so patch_t and
 * the bank's pages stay as they were); a name's unused end 0s, an empty one no name (a dump goes out by its slot) */
#define PNAME_N 16u
#define NAMES_MAGIC 0x4E325342u          /* "BS2N" */
typedef struct {
    uint32_t magic;
    char n[NSLOTS][PNAME_N];
} names_t;
_Static_assert(sizeof(names_t) <= PLAT_STORE_MAX, "the names fit a store object");
static names_t names PLAT_POOL;
static char cur_name[PNAME_N];               /* the sound's name (the edit buffer's, as patch: SAVE keeps it) */
/* PATCH NAME's letters, in K2's order (a dump's name may hold others: shown, K2 from the space) */
static const char NAME_CH[] = " ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789-.,'&+!#/()";
#define NNAME_CH (sizeof NAME_CH - 1u)
static uint32_t name_ch(char c)              /* c's place in NAME_CH (0, the space: none) */
{
    uint32_t i;
    for (i = 0; i < NNAME_CH && NAME_CH[i] != c; i++)
        ;
    return i < NNAME_CH ? i : 0u;
}
static void patch_sane(patch_t *p);          /* (the UI's: by its controls' ranges) */
static void bank_factory(void);              /* (the factory patches: after the dumps' reader) */

static uint8_t names_dirty;                  /* the names changed since they were saved (save, bank_in_step) */
static void name_put(char *d, const char *t)   /* a name from t: its first PNAME_N characters, the rest 0s */
{
    uint32_t i;
    for (i = 0; i < PNAME_N; i++)
        d[i] = *t ? *t++ : 0;
}
static void name_set(uint32_t s, const char *t)   /* slot s's name */
{
    name_put(names.n[s], t);
    names_dirty = 1;
}
static void names_load(void)                 /* (before the bank: a page made anew names its slots) */
{
    if (plat_store_load(OBJ_NAMES, &names, sizeof names) != (int)sizeof names || names.magic != NAMES_MAGIC) {
        memset(&names, 0, sizeof names);
        names.magic = NAMES_MAGIC;
    }
}
static int names_save(void)                  /* 0: kept (or nothing to keep) */
{
    if (!names_dirty)
        return 0;
    if (store_save(OBJ_NAMES, &names, sizeof names) != 0)
        return -1;
    names_dirty = 0;
    return 0;
}
static void bank_page_load(uint32_t pg)   /* page pg from its object; its INIT patches (page 0: the factory's) if none */
{
    bank_t *b = &bank[pg];
    uint32_t i, ps, v;
    int n = plat_store_load(bank_obj(pg), b, sizeof *b);
    v = b->version;
    ps = v == 1u ? BANK_V1_PSIZE : v == 2u ? BANK_V2_PSIZE : v == 3u ? BANK_V3_PSIZE : v == 4u ? BANK_V4_PSIZE
       : v == 5u ? BANK_V5_PSIZE : v == 6u ? BANK_V6_PSIZE : v == 7u ? BANK_V7_PSIZE : v == 8u ? BANK_V8_PSIZE
       : v == 9u ? BANK_V9_PSIZE : v == 10u ? BANK_V10_PSIZE : v == 11u ? BANK_V11_PSIZE : v == 12u ? BANK_V12_PSIZE : 0u;
    if (ps && n == (int)(offsetof(bank_t, p) + NPSLOT * ps) && b->magic == BANK_MAGIC && b->nslots == NPSLOT
        && b->psize == ps) {               /* an older version: each patch moved up, what it lacks filled in */
        uint8_t *o = (uint8_t *)b->p;
        uint32_t gap = ps >= SEQ_GAP && v <= 7u ? SEQ_GAP_N : 0u, j;   /* (versions 3 to 7: the sequence's 16 steps,
                                                                    * then the gap) */
        for (i = NPSLOT * ps; i-- > 0u;)     /* (the last byte first: none is overwritten unread) */
            o[i / ps * sizeof(patch_t) + i % ps + (i % ps >= SEQ_GAP ? gap : 0u)] = o[i];
        for (i = 0; i < NPSLOT; i++) {
            patch_t *q = &b->p[i];
            int8_t a = q->menv_o1;           /* the mod envelope's one destination to its three depths */
            uint32_t d = (uint8_t)q->menv_cut;
            patch_fill(q, ps + gap);
            for (j = 0; v <= 11u && j < NLFO; j++) {   /* (version 11's back:) the waves without the sine (as the triangle), the
                                              * speed's 7 bits to 8 */
                static const uint8_t W[5] = {LFO_TRI, LFO_TRI, LFO_SAW, LFO_SQUARE, LFO_SH};
                q->lfo[j].wave = W[q->lfo[j].wave < 5u ? q->lfo[j].wave : 0u];
                q->lfo[j].rate = (uint8_t)(q->lfo[j].rate * 2u);
            }
            for (j = 0; v <= 9u && j < NLFO; j++) {   /* (version 9's on back:) a destination and an amount to the
                                              * Bass Station II's depths: LFO 1 on
                                              * the pitch both oscillators', on oscillator 2 its; LFO 2 on the cutoff
                                              * the filter's (LFO 1 on the cutoff, LFO 2 on a pitch: none) */
                uint32_t to = (uint8_t)q->lfo[j].depth[0];
                int8_t amt = q->lfo[j].depth[1];
                q->lfo[j].depth[0] = (int8_t)(j ? (to == DEST_CUTOFF ? amt : 0) : (to == DEST_PITCH ? amt : 0));
                q->lfo[j].depth[1] = (int8_t)(!j && (to == DEST_PITCH || to == DEST_OSC2) ? amt : 0);
            }
            if (gap) {                       /* the steps 17..32 rests, no legato; a tie the note before, legato */
                for (j = 16u; j < NSTEPS; j++)
                    q->sq.step[j] = SEQ_REST;
                for (j = 0; j < NSTEPS / 8u; j++)
                    q->sq.leg[j] = 0;
                for (j = 0; j < 16u; j++)
                    if (q->sq.step[j] == V7_TIE && j && q->sq.step[j - 1u] != SEQ_REST) {
                        q->sq.step[j] = q->sq.step[j - 1u];
                        q->sq.leg[(j - 1u) >> 3] |= (uint8_t)(1u << ((j - 1u) & 7u));
                    } else if (q->sq.step[j] == V7_TIE)
                        q->sq.step[j] = SEQ_REST;
            }
            if (v >= 7u)
                continue;
            q->key_trk = 0;                  /* (no tracking: an older patch sounds as it did) */
            if (v >= 3u && v <= 5u && q->arp_mode >= ARP_UPDOWN2)   /* (PLAYED and RANDOM one on: UPDOWN2 before them) */
                q->arp_mode++;
            if (v >= 4u)                     /* (version 4's are three already) */
                continue;
            q->menv_cut = d == DEST_CUTOFF ? a : 0;
            q->menv_o1 = d == DEST_PITCH ? a : 0;
            q->menv_o2 = d == DEST_PITCH || d == DEST_OSC2 ? a : 0;
        }
        b->version = BANK_VERSION;
        b->psize = sizeof(patch_t);
        n = sizeof *b;
    }
    if (n != (int)sizeof *b || b->magic != BANK_MAGIC
        || b->version != BANK_VERSION || b->nslots != NPSLOT || b->psize != sizeof(patch_t)) {
        b->magic = BANK_MAGIC;
        b->version = BANK_VERSION;
        b->nslots = NPSLOT;
        b->psize = sizeof(patch_t);
        if (pg)
            for (i = 0; i < NPSLOT; i++) {
                patch_defaults(&b->p[i]);
                name_set(pg * NPSLOT + i, "INIT");
            }
        else
            bank_factory();
    }
    for (i = 0; i < NPSLOT; i++)
        patch_sane(&b->p[i]);
}

static void bank_load(void)
{
    uint32_t i;
    names_load();
    organ_load();
    for (i = 0; i < NBANKP; i++)
        bank_page_load(i);
}
static int bank_save(uint32_t s) { return store_save(bank_obj(s / NPSLOT), &bank[s / NPSLOT], sizeof(bank_t)); }   /* slot s's page */

/* a test build's (BS2_TEST_PATCHES 1): slots 24..32 hold the sounds to record (the waves, the pulse and its PWM, the
 * noise, the glide, the mod envelope on the pitches, an arp rhythm, the swing), played from slot 24 at octave 0, at
 * every power-on (unsaved: SAVE would keep them) */
#ifndef BS2_TEST_PATCHES
#define BS2_TEST_PATCHES 0
#endif
#define NTEST 9u
static void test_patches(void)
{
    patch_t *p = &BANK_P(NPSLOT - NTEST);
    uint32_t i;
    for (i = 0; i < NTEST; i++) {            /* the defaults, the filter open, no beating */
        patch_defaults(&p[i]);
        p[i].cutoff = 127;
        p[i].reso = 0;
        p[i].fine2 = 0;
    }
    p[0].wave1 = p[0].wave2 = WAVE_SINE;                                      /* 24 sine */
    p[1].wave1 = p[1].wave2 = WAVE_TRI;                                       /* 25 triangle */
    p[2].wave1 = p[2].wave2 = WAVE_PULSE;                                     /* 26 a 10 % pulse */
    p[2].pw1 = p[2].pw2 = 10;
    p[3].wave1 = p[3].wave2 = WAVE_PULSE;                                     /* 27 PWM, the two apart */
    p[3].lfo[1].rate = 40;
    p[3].pwm1 = 40;
    p[3].pwm2 = -40;
    p[4].noise = 127;                                                         /* 28 noise, the filter swept */
    p[4].cutoff = 80;
    p[4].reso = 70;
    p[4].lfo[1].rate = 30;
    p[4].lfo[1].depth[0] = 30;
    p[5].glide = 90;                                                          /* 29 glide (about 0.35 s) */
    p[6].menv_o1 = 40;                                                        /* 30 the mod env: pitch zaps */
    p[6].menv_o2 = -40;
    p[6].menv_cut = 30;
    p[6].cutoff = 70;
    p[6].menv_d = 60;
    p[7].arp_on = 1;                                                          /* 31 arp, rhythm 8 */
    p[7].rhythm = 8;
    p[7].cutoff = 90;
    p[8].arp_on = 1;                                                          /* 32 arp, swing 70 % */
    p[8].swing = 70;
    p[8].cutoff = 90;
    for (i = 0; i < NTEST; i++)
        patch_sane(&p[i]);
    set.slot = NPSLOT - NTEST;
    set.octave = 0;
}

static void set_sane(void);
static void rnd_load(void);
static void ui_start(void);
void app_init(void)
{
    if (set.droll >= DQ_NROLL)
        set.droll = DQ_ROLL_DEF;
    settings_t d;
    int n = plat_store_load(OBJ_SETTINGS, &set, sizeof set);
    uint32_t i;
    settings_defaults(&d);
    fx_init();
    rmi_init();
#if BS2_B3
    b3_init();
#endif
    dt_init();
    dq_init();
    plat_usb_audio_full(1);                  /* the USB audio's master at full (a line out: the mix's limiter its ceiling),
                                              * MASTER on the headphones and the speaker alone */
    (void)plat_cpu2_set(1);                  /* the second core, for the RMI's block (rmi_job): at power-on, before the
                                              * audio; one core if it can't */
    if (n < (int)SET_V1_SIZE || set.magic != SET_MAGIC || set.octave < -2 || set.octave > 2 || set.slot >= NSLOTS
        || set.ble_off > 1u)
        set = d;
    else                                 /* an older, shorter record: what it lacks from the defaults (the sequences
                                          * whole: before them its last byte was padding) */
        for (i = (uint32_t)n < SET_V3_SIZE && (uint32_t)n > SET_V2_SIZE ? SET_V2_SIZE : (uint32_t)n; i < sizeof set; i++)
            ((uint8_t *)&set)[i] = ((const uint8_t *)&d)[i];
    set_sane();
    set.usb_host = 0;                        /* (a device at every start: the computer's) */
    tol_init();
    set_kept = set;
    bank_load();
    rnd_load();
    if (BS2_TEST_PATCHES)
        test_patches();
    patch = BANK_P(set.slot);
    memcpy(cur_name, names.n[set.slot], PNAME_N);
    ui_start();
}

/* --------------------------------------------------------------------- UI --- */
static struct {
    char msg[2][24];                     /* a short message over the header */
    uint32_t msg_until;
    uint32_t map_until;                  /* the controls' map shown until (0: not shown) */
    uint32_t hint_until;                 /* Hints: a button's hint shown until (0: none) */
    uint32_t val_until;                  /* the knob turned last (last_enc): its value's pop-up until (0: none) */
    uint8_t last_enc;
    const char *hint;                    /* (that hint) */
    uint32_t keys, btn;                  /* held at the last input */
    uint8_t vel[NKEYS], prs[NKEYS];      /* each key's last velocity, and its pressure while held */
    uint8_t och[NKEYS];                  /* the MIDI channel each held key's note went out on, 1..16 (0: none) */
    uint8_t dno[NKEYS];                  /* the drum's note each held key sent (DT_OUT; 0: the key's own, the synth's) */
    int32_t last_key;                    /* the key pressed last: its numbers in the header */
    uint8_t looking;                     /* Bluetooth MIDI devices: REC pressed, the scan's list up (lib/btdev) */
    uint8_t hold_k, hold_live;           /* ARP, SEQ, GLO or REC down: which, and its tap or hold still to act */
    uint8_t save_to;                     /* SAVE pressed, the slot it stores to picked (1 + its number; 0: not saving) */
    uint32_t hold_at;                    /* when it went down */
    int32_t turns[NE];                   /* detents since boot, per encoder */
    uint32_t turned_at[NE];              /* when each was last turned: it shows lit for a moment */
    int8_t pdir;                         /* the MASTER's Patch buttons: the way PRESET last went, -1 down, +1 up */
    const void *org;                     /* (a param_t) the sound's control last changed (0: none since the patch came): the
                                          * MASTER's Value arrows, the way back to its saved value */
    uint32_t org_at;                     /* when it changed (0: its value no longer on the MASTER's display) */
    uint8_t page;                        /* PG_*: what the encoders set */
    uint8_t step;                        /* the sequencer's cursor: the step PRESET picks, recording writes */
    uint8_t rec_n;                       /* the steps recorded since REC (0: the next note starts a new sequence) */
    uint8_t mode;                        /* the arp's mode as last seen: REC's start */
    uint8_t redraw;
    uint8_t mix_src;                     /* SUB OSC + MIXER's switch: what its K4 sets (MS_*) */
    uint8_t osc_sel;                     /* the OSCILLATORS' Osc Select: 0 oscillator 1, 1 oscillator 2 (osc_sel_k) */
    uint8_t pw_src;                      /* their pulse width's switch: what its knob sets (PW_*) */
    uint8_t flt_classic;                 /* the FILTERS' Classic setting while Acid is on (FLT_*), for its way back */
    uint8_t lfo_delay;                   /* the LFOS' Delay/Speed switch (ALGO) at Delay: their knobs the delays */
    uint8_t name_at;                     /* PATCH NAME's cursor: the letter its K2 changes, 0..PNAME_N-1 */
    uint8_t lfo_sel;                     /* the LFO mods' LFO (SELECT): 0 LFO 1, 1 LFO 2 */
    uint8_t env_sel;                     /* the ENVELOPES' Env Select (SELECT): what the faders set, 0 the amp envelope,
                                          * 1 the mod envelope, 2 both (Amp+Mod) */
    uint32_t lit;                        /* the keys whose notes are held (notes_lit): lit, on the keys and on screen */
    uint8_t drum;                        /* Drum Something's mode (HOME held): the keys its instruments, HOME its page */
    uint8_t rmi;                         /* the RMI's mode (HOME on the drums' HOME): the keys its, HOME its page */
    uint8_t b3;                          /* the organ's (HOME on the RMI's HOME, bs2_organ.c): the keys its, HOME its page */
    uint8_t klock;                       /* the keys locked to an instrument (HOME held), KI_* + 1; 0: the mode's */
    uint8_t oview, save_who;             /* ORGAN HOME's view (1: 1 1/3', 1' and PRESET); who save_to's is (1: the
                                          * organ's, else the bass's) */
    uint8_t ofast, obrake;               /* the Leslie: tremolo (else chorale), the brake (live: ARP) */
    uint8_t ocan;                        /* the organ's CANCEL held (EDIT + OCT-): bit 0 the upper's, 1 the lower's */
    uint8_t oles;                        /* ORGAN LESLIE's view (LFO there): CABINET, ROTORS, HORN, LOW ROTOR, AMP,
                                          * NOISES, MOJO */
    uint8_t oexpr_off;                   /* the organ's swell pedal from MIDI (CC 11), upside down: 0 open */
    uint32_t okeys;                      /* the keys playing the organ, a bit each */
    uint32_t mkeys;                      /* the keys pressed as MIX HOME's mutes and solos (their release nothing) */
    uint32_t olow;                       /* those of them on its lower manual */
    uint32_t olit;                       /* the notes its upper manual sounds lit on its roll (o_up_roll's) */
    uint8_t osel2;                       /* (SEL on DRAWBARS: the other manual's views, its two after the first's) */
    uint8_t olower;                      /* the organ's manual the FM-1's keys play and its pages edit: 1 the lower
                                          * (SEL held) */
    uint8_t mix, mview, mmod, mfx;            /* MIX HOME's mode (HOME on the echo's HOME): the keys its mutes and solos;
                                          * the column its channels' K1-K4 set (PRESET), MC_*; MIX MODS', MM_* */
    uint8_t se;                          /* the Space Echo's (HOME on the RMI's): HOME its page, the keys the RMI's still
                                          * (rmi stays set: an effect has no keys of its own) */
    uint32_t rkeys;                      /* the keys sounding the RMI (their release its too) */
    uint8_t rmi_cur;                     /* PIANO PANEL's cursor: the toggle PRESET switches, RT_* then ORGAN MODE, ACCENTER (rt_cur) */
    uint32_t dt_at[NDT];                 /* when each drum was last hit (dt_flash_take): its key lit a moment */
    uint8_t dt_sel;                      /* the drum last tapped: what VOLUME and TUNING (K3, K4) set */
    uint8_t dt_fn;                       /* the function lit in the 400's LED lists (DTF_*): SEQ and ARP step them */
    uint8_t dt_step, dt_pend;            /* BUILD MODE: the step shown; a value entered, not yet ENTERed */
    int16_t dt_ent;                      /* that value */
    uint8_t dt_pat, dt_song, dt_tgt;     /* the number each list's first function shows (a cue while it runs); the one
                                          * ERASE PATTERN or COPY/APPEND TO would act on */
    uint8_t dt_b_saved, dt_b_mode, dt_b_paused;   /* TRANSPORT: the drums started the bass's sequence (its arp mode before);
                                          * they stopped its arp, to come back with them */
    uint8_t dt_was;                      /* it was running (its stopping seen: the list back at its number) */
    uint8_t dt_show;                     /* DTS_*: what the header shows for a moment, till dt_until */
    uint32_t btn_in;                     /* the buttons held now, as a press is handled (btn: ui.btn's until it's done) */
    uint16_t dt_oct_tempo;               /* the tempo before an OCT's step, and whether that was unsaved: both OCTs put them back */
    uint8_t dt_oct_dirty;
    uint32_t dt_until;
    uint32_t dt_mid;                     /* the keys at the lights' middle level (a channel's others) */
    uint8_t dt_drop;                     /* a Channel page: the header's rows down over it, a knob turning (dt_drop_step) */
    uint32_t dt_drop_at;                 /* its last step */
    uint32_t mpan_at;                    /* the camera panning from one HOME down to the next since (mpan_band; 0: not) */
    uint8_t mpan_from;                   /* the mode it pans from: 0 the synth's, 1 the drums', 2 the RMI's, 3 the
                                          * Space Echo's, 4 the organ's */
} ui PLAT_POOL;
/* Knob Zoom's camera (below, zoom_step) */
#define ZOOM_MAX 256                         /* Q8, over 1x: 2x (crisp once there: whole pixels) */
#define ZOOM_HOLD_MS 1000u                   /* the camera held on a knob after its last turn; a dive from HOME too, on
                                              * every HOME alike */
#define DFN_ZOOM_MS 2200u                    /* the camera on a drum function just picked (SEQ, ARP) */
#define ZOOM_IN_MS 64u                       /* the damping's time constants */
#define ZOOM_OUT_MS 96u
enum { ZH_NONE, ZH_DIVE, ZH_PAGE, ZH_RISE, ZH_OPEN, ZH_CLOSE };   /* zoom.home: a CC on HOME (zoom_cc_in): the camera going in, on its
                                                * section page, coming out; a section's button in (sect_open, dt_open), HOME's out (home_back) */
#define ZOOM_DIVE_MS 450u                    /* HOME's dive, the whole way in (and out: ZOOM_RISE_MS) */
#define ZOOM_RISE_MS 550u
#define ZOOM_SETTLE_Z 26                     /* the page as a section's dive lands on it: 1.1x, easing to 1x (ZOOM_OUT_MS) */
static struct {                             /* (all 0 at rest: in the pool) */
    int16_t z, x, y, tx, ty;                 /* the scale over 1x (Q8, 0: none), the focus and where it heads (panel px) */
    int16_t hx, hy;                          /* HOME's: the CC's section's middle (panel px) */
    float u, lc;                             /* the dive's way along (0 HOME, 1 its page at 2x); HOME's scale there, log2 */
    uint8_t k, pg;                           /* the encoder (+1: 0 none) and page its target is of */
    uint8_t home, g, ke;                     /* ZH_*; the CC's section page, its encoder */
    uint8_t sv[5], v[5];                     /* HOME's views (zoom_views); the CC's page's */
    uint8_t hp, dsv, dnew;                   /* the HOME it dives from; Drum Something's: its selected drum, the CC's */
    uint8_t bk;                              /* ZH_OPEN: the section's button */
    uint8_t settle;                          /* its page just landed on, a little close: the camera easing back, its map and hint after */
    uint8_t fn_ok;                           /* the drums' lit function drawn: tx, ty its LED and words */
    uint32_t fn_at;                          /* when SEQ or ARP last moved it (0: none): the camera goes to it a while */
    uint32_t at, cc_at;                      /* the last step's time; the last CC's from HOME */
} zoom PLAT_POOL;
#define ORG_SHOW_MS 1500u                    /* a control's value on the MASTER's display, after its change */
static void org_set(const void *q)           /* a control of the sound changed: the Org. Value arrows', the display's */
{
    ui.org = q;
    ui.org_at = ms_stamp();
}

static void text_cat(char *d, const char *s)
{
    while (*d)
        d++;
    while (*s)
        *d++ = *s++;
    *d = 0;
}

static void int_text(int32_t v, char *b)     /* signed, no padding */
{
    char t[12];
    int n = 0;
    uint32_t u = (uint32_t)(v < 0 ? -v : v);
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 11);
    if (v < 0)
        *b++ = '-';
    while (n)
        *b++ = t[--n];
    *b = 0;
}

void app_say(const char *a, const char *b)
{
    uint32_t i;
    char t[48];
    for (i = 0; i < 23u && a && a[i]; i++)
        ui.msg[0][i] = a[i];
    ui.msg[0][i] = 0;
    for (i = 0; i < 23u && b && b[i]; i++)
        ui.msg[1][i] = b[i];
    ui.msg[1][i] = 0;
    ui.msg_until = plat_ms() + 1300u;
    ui.redraw = 1;
    if (ann_on()) {                          /* and to a screen reader (announce.c, fm1-reader) */
        t[0] = 0;
        text_cat(t, ui.msg[0]);
        if (ui.msg[1][0]) {
            text_cat(t, " ");
            text_cat(t, ui.msg[1]);
        }
        ann_say(t, 0, ANN_NOW);
    }
}

static void octave_text(char *t)
{
    t[0] = set.octave < 0 ? '-' : '+';
    t[1] = (char)('0' + (set.octave < 0 ? -set.octave : set.octave));
    t[2] = 0;
}

/* a screen reader that has just started listening (or asks) hears the whole screen */
static void speak(void)
{
    char t[96], o[4];
    if (ann_on() && ann_where()) {
        octave_text(o);
        t[0] = 0;
        text_cat(t, APP_NAME ". OCTAVE ");
        text_cat(t, o);
        text_cat(t, ". WAVE ");
        text_cat(t, WAVE_NAME[patch.wave1]);
        if (midi_count) {                    /* the last MIDI message in, as the screen shows it */
            char h[9];
            const char *port = midi_in_text(h);
            text_cat(t, ". MIDI IN ");
            text_cat(t, port);
            text_cat(t, " ");
            text_cat(t, h);
        }
        ann_say(t, 0, ANN_NOW);
    }
    ann_tick(plat_ms());
}

static void note_name(int32_t note, char *b)
{
    static const char *const N[] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
    char o[12];
    b[0] = 0;
    text_cat(b, N[note % 12]);
    int_text(note / 12 - 1, o);
    text_cat(b, o);
}

static void octave_step(int32_t d)
{
    int32_t o = clamp(set.octave + d, -2, 2);
    char t[4];
    if (o == set.octave)
        return;
    fifo_put(&keyq, NOTE_ALL_OFF | (ui.b3 ? KEYQ_B3 : ui.rmi ? KEYQ_RMI : 0u));   /* a key held across the change would not find its
                                              * note off: the keys' instrument's (the RMI's leaves the bass's arp alone) */
    set.octave = (int8_t)o;
    set_dirty = 1;
    octave_text(t);
    app_say("OCTAVE", t);
}

int bs2_ble_off(void) { return set.ble_off; }

/* REC: a Bluetooth MIDI device (FM1B_BLE_CENTRAL, lib/btdev): look for devices, then connect to the one ALGORITHM
 * picks, then let it go */
static void ble_device_say(void)
{
    char name[21];
    if (btdev_found(btdev_pick(), name, 0))
        app_say("DEVICE", name);
    else
        app_say("BLE", "SCANNING");
}
static void ble_device_button(void)
{
    int ev;
    if (!btdev_busy() && !ui.looking) {
        ui.looking = 1;
        app_say("BLE", "SCANNING");
        return;
    }
    ev = btdev_save();
    ui.looking = 0;
    app_say(ev == BTDEV_CONNECTING ? btdev_word(ev) : "BLE", ev == BTDEV_CONNECTING ? btdev_name() : btdev_word(ev));
}

/* GLO AUDIO's Bluetooth audio (FM1B_BT_AUDIO: headphones and speakers, A2DP): ALGO picks a device, the remembered
 * ones first (the last one at the top), then the ones a search found; SEL connects it, or hangs up while there's a
 * link; past the last one, or with none listed, SEL searches; past that, a Forget for each remembered one (SEL twice) */
#if FM1B_BT_AUDIO
static uint8_t bta_cur;                      /* the device ALGO picked: remembered, then found; then a search, the forgets */
static uint32_t bta_sure;                    /* a forget's first SEL: when (plat_ms, 0: none) */
#define BTA_SURE_MS 3000u
static const char *const BTA_STATE[] = {"Off", "Searching", "Found", "None found", "Connecting", "Linked", "Setting up",
                                        "Streaming", "Refused", "No last", "Failed", "Ready"};
static uint32_t bta_count(uint32_t *known)   /* how many listed; known: how many of them remembered */
{
    char name[17];
    uint32_t k = 0, f = 0;
    while (k < 4u && plat_bta_known((int)k, name))
        k++;
    while (f < 16u && plat_bta_found((int)f, name))
        f++;
    *known = k;
    return k + f;
}
static int bta_name(uint32_t i, char *name)  /* bta_cur's name (17 bytes) -> 0: none */
{
    uint32_t k, n = bta_count(&k);
    if (i >= n)
        return 0;
    return i < k ? plat_bta_known((int)i, name) : plat_bta_found((int)(i - k), name);
}
static int bta_busy(void)                    /* a link, or one on its way */
{
    const int st = plat_bta_state();
    return st == PLAT_BTA_PAGING || st == PLAT_BTA_LINKED || st == PLAT_BTA_SETUP || st == PLAT_BTA_STREAMING;
}
static void bta_search(void)
{
    plat_bta_on(1);
    plat_bta_scan(1);
    bta_cur = 0;
    app_say("BT AUDIO", "SEARCHING");
}
static void bta_turn(int32_t e)              /* ALGO: the next device, or a search */
{
    char name[17];
    uint32_t k, n = bta_count(&k);
    if (!n) {
        if (plat_bta_state() != PLAT_BTA_SCANNING)
            bta_search();
        return;
    }
    const uint32_t m = n + 1u + k;           /* past the last one: a new search; then each remembered one's forget */
    bta_sure = 0;
    bta_cur = (uint8_t)(((int32_t)bta_cur + e % (int32_t)m + (int32_t)m) % (int32_t)m);
    if (bta_cur > n && plat_bta_known((int)(bta_cur - n - 1u), name))
        app_say("BT AUDIO FORGET", name);
    else if (bta_name(bta_cur, name))
        app_say(bta_cur < k ? "BT AUDIO KNOWN" : "BT AUDIO FOUND", name);
    else
        app_say("BT AUDIO", "SEL: NEW SEARCH");
}
static void bta_button(void)                 /* SEL */
{
    char name[17];
    uint32_t k, n;
    n = bta_count(&k);
    if (n && bta_cur > n && bta_cur <= n + k) {   /* a forget: SEL again to be sure */
        const uint32_t i = bta_cur - n - 1u, now = plat_ms() | 1u;
        if (!bta_sure || now - bta_sure > BTA_SURE_MS) {
            bta_sure = now;
            app_say("BT AUDIO", "SEL AGAIN: FORGET");
            return;
        }
        bta_sure = 0;
        (void)plat_bta_known((int)i, name);
        plat_bta_forget((int)i);
        bta_cur = 0;
        app_say("BT AUDIO FORGOT", name);
        return;
    }
    if (bta_busy()) {
        plat_bta_hangup();
        app_say("BT AUDIO", "HUNG UP");
        return;
    }
    if (!n || bta_cur >= n) {
        bta_search();
        return;
    }
    plat_bta_on(1);
    if (bta_cur < k)
        (void)plat_bta_reconnect(bta_cur);
    else
        plat_bta_pick((int)(bta_cur - k));
    app_say("BT AUDIO", bta_name(bta_cur, name) ? name : "CONNECTING");
}
#else
static void bta_turn(int32_t e) { (void)e; }
static void bta_button(void) { app_say("BT AUDIO", "NOT IN THIS BUILD"); }
#endif

/* the pages: HOME the oscillators and the filter, again their mix (the glide, the noise, the pulses' widths), ENV the
 * mod envelope (its three depths), again the amp envelope, FX the mixer's levels, the ranges and the distortion, LFO
 * LFO 1 then 2 (and its PW modulation), EDIT the patch (PRESET picks a slot and
 * plays it; SAVE stores the sound there), ARP the arpeggiator (its mode, REC and PLAY the sequencer's, its rhythm;
 * again: on / off), SEQ the sequencer (which of the four, PRESET its step, K1 the step's note, K2 its legato; again:
 * recording), GLO the global settings (MIDI, then SYS, then
 * DUMP; GLO held RND, the RND Synth's seeds: kept with the settings, not the patches). Each page's encoders by plat.h EN_*: a patch_t field each (a
 * settings_t field on the GLO pages, from PG_GMIDI on), its range, and its names when it is a choice; a page's
 * empty places set nothing */
enum { PG_OSC, PG_MIX, PG_MENV, PG_LFO1, PG_LFO2, PG_PATCH, PG_ARP, PG_SEQ, PG_AENV, PG_FX, PG_TUNE, PG_FMOD, PG_EMOD, PG_EFX, PG_XMOD, PG_AMOD, PG_HOME, PG_GMIDI, PG_GCLK, PG_GDISP, PG_GDUMP,
       PG_GRND, PG_RPAT, PG_RTRK, PG_GCONN, PG_DHOME, PG_DCH1, PG_DCH2, PG_DCH3, PG_DCH4, PG_DCH5, PG_DCH6,
       PG_DMOD, PG_DPAT, PG_DSONG, PG_DPINFO, PG_DSINFO, PG_GAUD, PG_GCTL, PG_NAME, PG_RHOME, PG_RSEL,
       PG_SHOME, PG_SIN, PG_SECHO, PG_SMOD, PG_RVIEW, PG_SVOICE, PG_DROOM, PG_ATOUCH, PG_WHEELS,
       PG_GMO, PG_OHOME, PG_OTABS, PG_OLES, PG_GCC, PG_OBARS, PG_STAPE, PG_OVIB, PG_MHOME, PG_SSEND, PG_MCH, PG_MMOD, PG_MMAS, NPAGES };                             /* (each new page last: the pages' numbers before it kept) */
static const char *const PAGE_NAME[NPAGES] = {"OSCILLATORS", "PULSE WIDTH", "TRIGGERING", "LFOS", "LFO MODS", "PATCH", "ARP",
                                              "SEQ", "ENVELOPES", "SUB OSC + MIXER", "FILTERS", "FILTERS LFO 2", "ENV MODS", "EFFECTS", "FX MODS", "ARP MODS", "BASS HOME", "GLOBAL MIDI CHANNELS", "GLOBAL CLOCK",
                                              "GLOBAL DISPLAY", "GLOBAL DUMP", "RND SEED", "RND PATCH", "RND TRACKS",
                                              "GLOBAL CONNECT", "DRUM HOME", "CHANNEL 1", "CHANNEL 2", "CHANNEL 3",
                                              "CHANNEL 4", "CHANNEL 5", "CHANNEL 6", "DRUM MODS", "PATTERN", "SONG", "PATTERN INFO", "SONG INFO", "GLOBAL AUDIO", "GLOBAL KEYS",
                                              "PATCH NAME", "PIANO HOME", "PIANO PANEL",
                                              "ECHO HOME", "ECHO INPUT", "ECHO PANEL", "ECHO MODS",
                                              "PIANO PRESETS", "ECHO VOICE", "MIX REVERB", "AFTERTOUCH", "WHEELS", "GLOBAL MOTION", "ORGAN HOME",
                                              "ORGAN PERCUSSION", "ORGAN LESLIE", "GLOBAL CC CHANNELS", "ORGAN DRAWBARS", "ECHO TAPE", "ORGAN VIBRATO", "MIX HOME", "ECHO SENDS", "MIX CHANNELS", "MIX MODS", "MIX MASTER"};
#define RND_PAGE(g) ((g) >= PG_GRND && (g) <= PG_RTRK)   /* the RND pages */
#define MIX_PAGE(g) ((g) == PG_MHOME || (g) == PG_MCH || (g) == PG_MMOD || (g) == PG_DROOM || (g) == PG_MMAS)   /* MIX HOME and its close-ups (its mode, ui.mix) */
/* the mixer's buttons: on its pages, and on GLO's with MIX the instrument (as the drums', the echo's, the organ's: FX on a
 * GLO page opened from MIX went to the bass's FX); the RND pages and GLO DUMP keep their own */
#define MIX_OWN() (MIX_PAGE(ui.page) || (ui.mix && !RND_PAGE(ui.page) && ui.page != PG_GDUMP))
#define PATCH_PAGE(g) ((g) == PG_PATCH || (g) == PG_HOME)   /* (PRESET picks the patch: the MASTER, HOME) */
#define DRUM_PAGE(g) ((g) >= PG_DHOME && (g) < PG_GAUD)        /* Drum Something's pages (HOME held: its mode, ui.drum) */
#define DCH_PAGE(g) ((g) >= PG_DCH1 && (g) <= PG_DCH6)   /* its Channel pages */
#define RMI_PAGE(g) (((g) >= PG_RHOME && (g) <= PG_RSEL) || (g) == PG_RVIEW)   /* the RMI's pages (HOME on the drums' HOME: its mode, ui.rmi) */
#define SE_PAGE(g) (((g) >= PG_SHOME && (g) <= PG_SMOD) || (g) == PG_SVOICE || (g) == PG_SSEND)    /* the Space Echo's (HOME on the RMI's HOME: its mode, ui.se) */
#define ORGAN_PAGE(g) (((g) >= PG_OHOME && (g) <= PG_OLES) || (g) == PG_OBARS || (g) == PG_OVIB)   /* the organ's (HOME on the RMI's HOME: its mode, ui.b3) */
static uint32_t mode_home(void);             /* the mode's HOME */
static void zoom_rmi(uint32_t k);            /* RMI HOME's knob: in on RMI PANEL's */
static void zoom_organ(uint32_t k);          /* ORGAN HOME's: in on its DRAWBARS (bs2_organ.c) */
static void o_sect(uint32_t g, int16_t *x, int16_t *y, float *lc);   /* (its pages' sections on its HOME) */
/* the 400's two LED lists, one number each: PATTERN's, then SONG's, BUILD MODE's own under it */
enum { DTF_PAT, DTF_REC, DTF_ERASEI, DTF_ERROR, DTF_SWING, DTF_TIME, DTF_MEAS, DTF_ERASEP, DTF_COPYP, DTF_ROLL,
       DTF_SONG, DTF_ERASES, DTF_COPYS, DTF_BUILD, DTF_BPAT, DTF_BVOL, DTF_BTEMPO, DTF_BINS, DTF_BDEL, NDTF };
enum { DTS_NONE, DTS_FN, DTS_TEMPO, DTS_VOL, DTS_TUNE, DTS_METRO, DTS_MASTER };   /* the header's moment: a function's name, the tempo over both
                                              * displays, the selected drum's level or pitch on the left one */
#define DT_SHOW_MS 2500u                     /* (past Knob Zoom's way back out: the left display seen, its knob just left) */
/* the pop-ups' time (GLO DISPLAY), its knob's places; pop_d the place, 0 and 1 swapped in the store so a record from
 * before it (0) is 1.5 s */
enum { NPOP = 5 };
static const char *const POP_NAME[NPOP] = {"OFF", "1.5 S", "2 S", "3 S", "ALWAYS"};
static uint32_t pop_d(void) { return set.pop < 2u ? 1u - set.pop : set.pop; }   /* (its own inverse) */
static const char *const SUB_NAME[NSUBW] = {"SINE", "PULSE", "SQUARE"};
static const char *const SUB_OCT_NAME[3] = {"", "-1", "-2"};   /* (the sub's octave is 1 or 2) */
static const char *const TRIG_NAME[NENVT] = {"MULTI", "SINGLE", "AUTOGLIDE"};
static const char *const SPD_SNC[2] = {"SPEED", "SYNC"};
static const char *const COUNT_NAME[17] = {"ENDLESS", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12",
                                           "13", "14", "15", "16"};
static const char *const RANGE_NAME[NRANGE] = {"16'", "8'", "4'", "2'"};
static const char *const OFF_ON[2] = {"OFF", "ON"};
enum { AT_BASS, AT_PIANO, AT_ORGAN, AT_ALL };   /* (bits: the piano's, the organ's) */
static const char *const AT_FROM[4] = {"BASS", "BASS+PIANO", "BASS+ORGAN", "ALL"};
static const char *const AUTO_OFF[2] = {"AUTO", "OFF"};
static const char *const ON_OFF[2] = {"ON", "OFF"};   /* (ble_off) */
static const char *const CHAN_NAME[CH_ALL + 1] = {"OFF", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11",
                                                  "12", "13", "14", "15", "16", "ALL"};
static const char *const CLK_NAME[NCLK] = {"AUTO", "INT", "EXT"};
#include "bs2_spk.c"                      /* what goes to the speaker: the mono sum, BASS+, OFF */
static const char *const SPK_NAME[NSPK] = {"FLAT", "BASS+", "OFF"};
void app_speaker(int32_t *lr, uint32_t n, int jack)
{
    static spk_t z PLAT_POOL;
    spk_process(&z, lr, n, set.spk, jack);
}
static const char *const VC_NAME[NVC] = {"SOFT", "NORMAL", "HARD", "OFF"};
static const char *const KN_NAME[NKN] = {"FINE", "NORMAL", "FAST", "COARSE"};
static const char *const ARP_NAME[NARPM] = {"UP", "DOWN", "UP/DN", "UP/DN2", "PLAYED", "RANDOM", "PLAY", "REC"};
typedef struct {
    const char *name;
    uint8_t off;                             /* offsetof(patch_t or settings_t, the field): int8_t when lo < 0, else
                                              * uint8_t */
    int16_t lo, hi;
    const char *const *names;
} param_t;
#define PF(f) (uint8_t)offsetof(patch_t, f)
#define SF(f) (uint8_t)offsetof(settings_t, f)
static const param_t PARAMS[NPAGES][NE] = {
    /* the Bass Station II's OSCILLATORS, oscillator 1's (Osc Select, ui.osc_sel: 2's, OSC2_P; its encoder osc_sel_k):
     * the pitch's view, then the pulse width's (Sync 1-2; its switch, ui.pw_src, and the knob it sets: PW_P) */
    [PG_OSC] = {[EN_SELECT] = {"RANGE", PF(range1), 0, NRANGE - 1, RANGE_NAME},
                [EN_ALGO] = {"WAVE", PF(wave1), 0, NWAVES - 1, WAVE_NAME},
                [EN_K1] = {"COARSE", PF(coarse1), -12, 12, 0}, [EN_K2] = {"FINE", PF(fine1), -100, 100, 0},
                [EN_K3] = {"MOD ENV", PF(menv_o1), -63, 63, 0}, [EN_K4] = {"LFO 1", PF(lfo[0].depth[0]), -63, 63, 0}},
    [PG_MIX] = {[EN_SELECT] = {"SYNC", PF(sync), 0, 1, OFF_ON}, [EN_K4] = {"PW", PF(pw1), 5, 95, 0}},
    /* the Bass Station II's ENVELOPES: PG_AENV its panel (Env Select, ui.env_sel: the faders, K1 to K4, the amp
     * envelope's or MENV_P's), PG_MENV its Triggering (Env Select again, the switch on K4: the amp envelope's or
     * TRIGM_P's) */
    [PG_MENV] = {[EN_K4] = {"TRIGGER", PF(env_trig[0]), 0, NENVT - 1, TRIG_NAME}},
    /* the Bass Station II's PORTA and LFOS, left to right: the Glide Time (SELECT); LFO 1's wave button (K1) and knob
     * (K2), LFO 2's knob (K3) and wave button (K4); each knob its speed, or its delay at the Delay/Speed switch's Delay
     * (ALGO: ui.lfo_delay), its sync value at Speed/Sync's Sync (knob_param) */
    [PG_LFO1] = {[EN_SELECT] = {"GLIDE", PF(glide), 0, 127, 0},
                 [EN_K1] = {"WAVE 1", PF(lfo[0].wave), 0, NLFOW - 1, LFO_NAME},
                 [EN_K2] = {"SPEED 1", PF(lfo[0].rate), 0, 255, 0}, [EN_K3] = {"SPEED 2", PF(lfo[1].rate), 0, 255, 0},
                 [EN_K4] = {"WAVE 2", PF(lfo[1].wave), 0, NLFOW - 1, LFO_NAME}},
    /* the LFO group's mods: LFO 1's (SELECT: which LFO, ui.lfo_sel; LFO 2's LFOM2_P), its On-Key settings on a Bass
     * Station II */
    [PG_LFO2] = {[EN_K1] = {"KEYSYNC", PF(lfo_keysync[0]), 0, 1, OFF_ON},
                 [EN_K2] = {"SYNC", PF(lfo_sync[0]), 0, 1, SPD_SNC}, [EN_K3] = {"SLEW", PF(lfo_slew[0]), 0, 127, 0}},
    /* the Bass Station II's ARPEGGIATOR: Tempo, Rhythm, its Note Mode (PLAY, REC: the sequencer's), Octaves (in PLAY
     * and REC the sequence: knob_turn); PRESET its On/Legato button, ALGO its Latch/Rest (recording: the step just
     * played legato, a rest: knob_turn). Its mods (ARP again): Seq Retrig and the swing, On-Key settings on a Bass
     * Station II */
    [PG_ARP] = {[EN_K1] = {"TEMPO", PF(tempo), 40, 240, 0}, [EN_K2] = {"RHYTHM", PF(rhythm), 1, NRHY, 0},
                [EN_K3] = {"MODE", PF(arp_mode), 0, NARPM - 1, ARP_NAME}, [EN_K4] = {"OCTAVES", PF(arp_oct), 1, 4, 0}},
    [PG_AMOD] = {[EN_K1] = {"RETRIG", PF(arp_retrig), 0, 1, OFF_ON}, [EN_K2] = {"SWING", PF(swing), 3, 97, 0}},
    /* the sequencer (SEQ), a mod: its 32 steps and the arp's rhythm in one display; the sequence (of four), its
     * length, the cursor (PRESET), the step's note and legato (K1, K2: knob_turn), the gate (the FM-1's), the rhythm */
    [PG_SEQ] = {[EN_SELECT] = {"SEQ", PF(arp_oct), 1, NSEQ, 0}, [EN_ALGO] = {"LENGTH", PF(sq.len), 0, NSTEPS, 0},
                [EN_K3] = {"GATE", PF(gate), 5, 100, 0}, [EN_K4] = {"RHYTHM", PF(rhythm), 1, NRHY, 0}},
    [PG_AENV] = {[EN_K1] = {"ATTACK", PF(amp_a), 0, 127, 0}, [EN_K2] = {"DECAY", PF(amp_d), 0, 127, 0},
                 [EN_K3] = {"SUSTAIN", PF(amp_s), 0, 127, 0}, [EN_K4] = {"RELEASE", PF(amp_r), 0, 127, 0}},
    /* (K3: the mixer's switch, ui.mix_src; K4 the level it picks, MIX_SRC) */
    [PG_FX] = {[EN_SELECT] = {"OCTAVE", PF(sub_oct), 1, 2, SUB_OCT_NAME},
               [EN_ALGO] = {"SUBWAVE", PF(sub_wave), 0, NSUBW - 1, SUB_NAME}, [EN_PRESET] = {"SUB", PF(lvl_sub), 0, 127, 0},
               [EN_K1] = {"OSC1", PF(lvl1), 0, 127, 0}, [EN_K2] = {"OSC2", PF(lvl2), 0, 127, 0}},
    /* the Bass Station II's FILTERS: SELECT, ALGO and PRESET its Type, Slope and Shape switches (the one FLT_*: knob_turn);
     * then its modulation's view: LFO 2's depth, and the key tracking (the BS2's, a setting there) */
    [PG_TUNE] = {[EN_K1] = {"DRIVE", PF(drive), 0, 127, 0}, [EN_K2] = {"MOD ENV", PF(menv_cut), -63, 63, 0},
                 [EN_K3] = {"RESO", PF(reso), 0, 127, 0}, [EN_K4] = {"CUTOFF", PF(cutoff), 0, 127, 0}},
    [PG_FMOD] = {[EN_K1] = {"LFO 2", PF(lfo[1].depth[0]), -63, 63, 0}},
    /* the mods: what this synth has that a Bass Station II's panel has not (its settings there, or none), each group's
     * last page, drawn as a plate added to the panel (mod_draw): the HOME group's, the ENV group's */
    /* the Bass Station II's EFFECTS: Distortion (before the VCA), Osc Filter Mod; the FX group's mods (the filters'
     * and the effects'): the filter's key tracking, the VCA limiter (settings on a Bass Station II) */
    [PG_EFX] = {[EN_K1] = {"DIST", PF(dist), 0, 127, 0}, [EN_K2] = {"OSC FM", PF(ofm), 0, 127, 0}},
    [PG_XMOD] = {[EN_K1] = {"KEY TRK", PF(key_trk), 0, 7, 0}, [EN_K2] = {"LIMITER", PF(lim), 0, 127, 0}},
    /* (the ENV group's: the amp envelope's, the Env Select's at Mod EMODM_P; on a Bass Station II its On-Key and
     * Function settings) */
    [PG_EMOD] = {[EN_K1] = {"VELOCITY", PF(vel_amp), -63, 63, 0}, [EN_K2] = {"RETRIG", PF(env_loop[0]), 0, 1, OFF_ON},
                 [EN_K3] = {"COUNT", PF(env_count[0]), 0, 16, COUNT_NAME},
                 [EN_K4] = {"FIXED", PF(env_fixed[0]), 0, 1, OFF_ON}},
    /* the instruments' channels, each a device of its own: their notes' on K1-K4, their CCs' on the next page's
     * (the organ's on K4 stored swapped: o_ch, knob_turn) */
    [PG_GMIDI] = {[EN_K1] = {"BASS", SF(chan), CH_OFF, CH_ALL, CHAN_NAME},
                  [EN_K2] = {"DRUMS", SF(dchan), CH_OFF, CH_ALL, CHAN_NAME},
                  [EN_K3] = {"PIANO", SF(rmi_chan), CH_OFF, CH_ALL, CHAN_NAME},
                  [EN_K4] = {"ORGAN", SF(b3_chan), CH_OFF, CH_ALL, CHAN_NAME},
                  [EN_ALGO] = {"LOWER", SF(b3_lchan), CH_OFF, CH_ALL, CHAN_NAME}},   /* (the organ's lower manual's,
                                              * stored swapped: l_ch) */
    [PG_GCC] = {[EN_K1] = {"BASS CC", SF(cc_chan), CH_OFF, CH_ALL, CHAN_NAME},
                [EN_K2] = {"DRUMS CC", SF(dcc_chan), CH_OFF, CH_ALL, CHAN_NAME},
                [EN_K3] = {"PIANO CC", SF(rmi_cc_chan), CH_OFF, CH_ALL, CHAN_NAME},
                [EN_K4] = {"ORGAN CC", SF(b3_cc_chan), CH_OFF, CH_ALL, CHAN_NAME}},
    [PG_GCONN] = {[EN_PRESET] = {"PROX", SF(prox_tgt), 0, PROX_N - 1u, PROX_NAME},
                  [EN_K1] = {"USB HOST", SF(usb_host), 0, 1, OFF_ON}, [EN_K2] = {"BLE", SF(ble_off), 0, 1, ON_OFF},
                  [EN_K3] = {"AT OUT", SF(at_out), 0, 1, OFF_ON}},
    /* the global settings by what they are about: the clock (the tempo on the display), the sound coming out, how the
     * controls answer; the settings on K3 and K4 (ENC_MAP) */
    [PG_GCLK] = {[EN_K3] = {"SEND CLK", SF(clk_out), 0, 1, OFF_ON}, [EN_K4] = {"SYNC", SF(clock), 0, NCLK - 1, CLK_NAME}},   /* (K2, the tempo: the patch's, knob_param) */
    [PG_GAUD] = {[EN_K1] = {"CPU BOOST", SF(cpu_boost), 0, 1, OFF_ON}, [EN_K2] = {"SPEAKER", SF(spk), 0, NSPK - 1, SPK_NAME},
                 [EN_K3] = {"TUNE", SF(tune), -50, 50, 0}},   /* (CPU BOOST: from the next start, app_cpu_396) */
    [PG_GCTL] = {[EN_K1] = {"VELOCITY", SF(vcurve), 0, NVC - 1, VC_NAME}, [EN_K2] = {"KNOBS", SF(knobs), 0, NKN - 1, KN_NAME},
                 [EN_K3] = {"LOCAL", SF(local), 0, 1, OFF_ON}, [EN_K4] = {"ROUTE", SF(route), 0, NROUTE - 1, ROUTE_NAME}},
    /* (K1 turned and shown as pop_d's: knob_turn, knob_text) */
    [PG_DMOD] = {[EN_K3] = {"SWING LOCK", SF(dswing_lock), 0, 1, OFF_ON},
                 [EN_K4] = {"TRANSPORT", SF(dtrans_off), 0, 1, ON_OFF}},
    [PG_RSEL] = {[EN_PRESET] = {"TOGGLE", SF(rmi_tabs), 0, (1 << NRT) - 1, 0},   /* (its turn: along the toggles) */
                 [EN_ALGO] = {"ON/OFF", SF(rmi_tabs), 0, (1 << NRT) - 1, 0},   /* (its turn: the cursor's on or off) */ [EN_K1] = {"BASS", SF(rmi_bass), 0, 127, 0},
                 [EN_K2] = {"ORGAN MODE", SF(rmi_organ), 0, 1, OFF_ON}, [EN_K3] = {"ACCENTER", SF(rmi_accent), 0, 1, OFF_ON},
                 [EN_SELECT] = {"VOL", SF(rvol_off), 0, 127, 0}, [EN_K4] = {"VOL", SF(rvol_off), 0, 127, 0}},   /* (VOL:
                                              * rvol_off turned and shown upside down, knob_turn) */
    [PG_RVIEW] = {[EN_PRESET] = {"TOGGLE", SF(rmi_tabs), 0, (1 << NRT) - 1, 0}, [EN_ALGO] = {"ON/OFF", SF(rmi_tabs), 0, (1 << NRT) - 1, 0},
                  [EN_K1] = {"BASS", SF(rmi_bass), 0, 127, 0},
                  [EN_K2] = {"ORGAN MODE", SF(rmi_organ), 0, 1, OFF_ON}, [EN_K3] = {"ACCENTER", SF(rmi_accent), 0, 1, OFF_ON},
                  [EN_SELECT] = {"VOL", SF(rvol_off), 0, 127, 0}, [EN_K4] = {"VOL", SF(rvol_off), 0, 127, 0}},   /* (PIANO
                                              * PANEL's, the dive's: home_knob_turn) */
    [PG_GDISP] = {[EN_PRESET] = {"KNOB ZOOM", SF(zoom_off), 0, 1, AUTO_OFF},
                  [EN_K1] = {"HINTS", SF(hints), 0, 1, OFF_ON}, [EN_K2] = {"POP-UPS", SF(pop), 0, NPOP - 1, 0}},
    /* the Space Echo: its HOME the knobs most played, each the same encoder on its close-up (HOME's dive: PRESET to
     * INPUT's MODE, K1-K4 to PANEL's); INPUT the left of its panel (INSTRUMENT VOLUME, MODE SELECTOR); PANEL the right
     * (the tone on SELECT and ALGO, the MODE on PRESET, the rest as HOME's); MODS what the RE-201 hasn't */
    [PG_SHOME] = {[EN_SELECT] = {"VOLUME", SF(se_vol_off), 0, 127, 0}, [EN_ALGO] = {"INPUT", SF(se_input), 0, 127, 0},
                  [EN_PRESET] = {"MODE", SF(se_mode), 0, 11, SE_MODE_NAME}, [EN_K1] = {"REPEAT RATE", SF(se_rate), 0, 127, 0},
                  [EN_K2] = {"INTENSITY", SF(se_int), 0, 127, 0}, [EN_K3] = {"ECHO VOLUME", SF(se_echo), 0, 127, 0},
                  [EN_K4] = {"REVERB VOLUME", SF(se_rev), 0, 127, 0}},
    [PG_SIN] = {[EN_SELECT] = {"VOLUME", SF(se_vol_off), 0, 127, 0}, [EN_PRESET] = {"MODE", SF(se_mode), 0, 11, SE_MODE_NAME},
                [EN_ALGO] = {"INPUT", SF(se_input), 0, 127, 0}},
    [PG_SECHO] = {[EN_SELECT] = {"VOLUME", SF(se_vol_off), 0, 127, 0}, [EN_PRESET] = {"BASS", SF(se_bass), 0, 127, 0},
                  [EN_ALGO] = {"TREBLE", SF(se_treb), 0, 127, 0},
                  [EN_K1] = {"REPEAT RATE", SF(se_rate), 0, 127, 0}, [EN_K2] = {"INTENSITY", SF(se_int), 0, 127, 0},
                  [EN_K3] = {"ECHO VOLUME", SF(se_echo), 0, 127, 0}, [EN_K4] = {"REVERB VOLUME", SF(se_rev), 0, 127, 0}},
    /* the bass's AFTERTOUCH and WHEELS (FX's mods; the settings', not the patch's) */
    [PG_ATOUCH] = {[EN_K1] = {"FILTER", SF(at_amt[0]), -63, 63, 0}, [EN_K2] = {"LFO1 PITCH", SF(at_amt[1]), -63, 63, 0},
                   [EN_K3] = {"LFO2 SPEED", SF(at_amt[2]), -63, 63, 0}, [EN_K4] = {"KEYS FROM", SF(at_from), AT_BASS, AT_ALL, AT_FROM}},
    [PG_WHEELS] = {[EN_PRESET] = {"BEND", SF(bend), -24, 24, 0}, [EN_K1] = {"MW FILTER", SF(mw_amt[0]), -63, 63, 0},
                   [EN_K2] = {"MW LFO1", SF(mw_amt[1]), -63, 63, 0}, [EN_K3] = {"MW LFO2", SF(mw_amt[2]), -63, 63, 0},
                   [EN_K4] = {"MW OSC2", SF(mw_amt[3]), -63, 63, 0}},
    [PG_SMOD] = {[EN_PRESET] = {"TEMPO SYNC", SF(se_sync), 0, 1, OFF_ON}, [EN_K1] = {"BASS SEND", SF(se_send[0]), 0, 127, 0},
                 [EN_K2] = {"DRUM SEND", SF(se_send[1]), 0, 127, 0}, [EN_K3] = {"PIANO SEND", SF(se_send[2]), 0, 127, 0},
                 [EN_K4] = {"ORGAN SEND", SF(se_send_b3), 0, 127, 0}},
    [PG_STAPE] = {[EN_K1] = {"ECHO PAN", SF(mix_pan[MX_ECHO]), 0, 127, 0}, [EN_K2] = {"WOW", SF(se_wow), 0, 127, 0}},
                                             /* (the echo's return's pan in the mix (MIX MODS' PAN the channels' alone), the
                                              * tape's WOW on K4 as it was: ENC_MAP) */
                                             /* (ECHO SENDS: knob_turn's own, the record past SF's byte) */
};
/* SUB OSC + MIXER's switch, as the Bass Station II's: what its K4 sets, from the switch's bottom (NOISE, the start) up; EXT, the
 * external input's level: the computer's USB audio (plat_usb_audio_route) */
enum { MS_NOISE, MS_RING, MS_EXT, NMS };
static const param_t MIX_SRC[NMS] = {{"NOISE", PF(noise), 0, 127, 0}, {"RING", PF(ring), 0, 127, 0}, {"EXT", PF(lvl_ext), 0, 127, 0}};
/* the OSCILLATORS' Osc Select at 2: oscillator 2's, in PARAMS[PG_OSC]'s places */
static const param_t OSC2_P[NE] = {[EN_SELECT] = {"RANGE", PF(range2), 0, NRANGE - 1, RANGE_NAME},
                                   [EN_ALGO] = {"WAVE", PF(wave2), 0, NWAVES - 1, WAVE_NAME},
                                   [EN_K1] = {"COARSE", PF(coarse2), -12, 12, 0},
                                   [EN_K2] = {"FINE", PF(fine2), -100, 100, 0},
                                   [EN_K3] = {"MOD ENV", PF(menv_o2), -63, 63, 0},
                                   [EN_K4] = {"LFO 1", PF(lfo[0].depth[1]), -63, 63, 0}};
/* the pulse width's switch, as the Bass Station II's: what its knob sets, Manual (the width, the start), Mod Env (the
 * mod envelope's depth on it), LFO 2 (its depth); for each oscillator. Its positions left to right: PW_POS */
enum { PW_MANUAL, PW_MENV, PW_LFO2, NPW };
static const char *const PW_SRC_NAME[NPW] = {"MANUAL", "MOD ENV", "LFO 2"};
static const uint8_t PW_POS[NPW] = {1, 0, 2};
static const param_t PW_P[2][NPW] = {
    {{"PW", PF(pw1), 5, 95, 0}, {"PW ENV", PF(menv_pw1), -63, 63, 0}, {"PW LFO", PF(pwm1), -63, 63, 0}},
    {{"PW", PF(pw2), 5, 95, 0}, {"PW ENV", PF(menv_pw2), -63, 63, 0}, {"PW LFO", PF(pwm2), -63, 63, 0}},
};
static const param_t LATCH_P = {"LATCH", PF(latch), 0, 1, OFF_ON};   /* (the ARP's ALGO: its Latch button) */
static const param_t MENV_P[NE] = {[EN_K1] = {"ATTACK", PF(menv_a), 0, 127, 0},   /* the mod envelope's faders */
                                   [EN_K2] = {"DECAY", PF(menv_d), 0, 127, 0},
                                   [EN_K3] = {"SUSTAIN", PF(menv_s), 0, 127, 0},
                                   [EN_K4] = {"RELEASE", PF(menv_r), 0, 127, 0}};
/* the ENV group's other pages at Env Select's Mod: the mod envelope's Triggering, its velocity, retriggering, count and
 * fixed sustain */
static const param_t TRIGM_P[NE] = {[EN_K4] = {"TRIGGER", PF(env_trig[1]), 0, NENVT - 1, TRIG_NAME}};
static const param_t EMODM_P[NE] = {[EN_K1] = {"VELOCITY", PF(vel_menv), -63, 63, 0},
                                    [EN_K2] = {"RETRIG", PF(env_loop[1]), 0, 1, OFF_ON},
                                    [EN_K3] = {"COUNT", PF(env_count[1]), 0, 16, COUNT_NAME},
                                    [EN_K4] = {"FIXED", PF(env_fixed[1]), 0, 1, OFF_ON}};
/* the LFOs' knobs at Delay, their sync values at Sync (the LFOS page's K2, K3); LFO 2's mods */
static const param_t LFOD_P[NLFO] = {{"DELAY 1", PF(lfo_delay[0]), 0, 127, 0}, {"DELAY 2", PF(lfo_delay[1]), 0, 127, 0}};
static const param_t LFOSV_P[NLFO] = {{"SYNC 1", PF(lfo_syncv[0]), 0, NSYNCV - 1, SYNC_NAME},
                                      {"SYNC 2", PF(lfo_syncv[1]), 0, NSYNCV - 1, SYNC_NAME}};
static const param_t LFOM2_P[NE] = {[EN_K1] = {"KEYSYNC", PF(lfo_keysync[1]), 0, 1, OFF_ON},
                                    [EN_K2] = {"SYNC", PF(lfo_sync[1]), 0, 1, SPD_SNC},
                                    [EN_K3] = {"SLEW", PF(lfo_slew[1]), 0, 127, 0}};
static const param_t FILT_P = {"FILTER", PF(filter), 0, NFLT - 1, FLT_NAME};   /* (the FILTERS' three switches) */
/* the sound's settings not in PARAMS (the views' other places): held to their ranges with the rest (patch_sane) */
static const param_t *const MORE_P[] = {&OSC2_P[EN_SELECT], &OSC2_P[EN_ALGO], &OSC2_P[EN_K1], &OSC2_P[EN_K2],
                                        &OSC2_P[EN_K3], &OSC2_P[EN_K4], &PW_P[0][PW_MENV], &PW_P[0][PW_LFO2],
                                        &PW_P[1][PW_MENV], &PW_P[1][PW_MANUAL], &PW_P[1][PW_LFO2], &MIX_SRC[MS_NOISE],
                                        &MIX_SRC[MS_RING], &MIX_SRC[MS_EXT], &FILT_P,
                                        &MENV_P[EN_K1], &MENV_P[EN_K2], &MENV_P[EN_K3], &MENV_P[EN_K4], &LATCH_P,
                                        &TRIGM_P[EN_K4], &EMODM_P[EN_K1], &EMODM_P[EN_K2], &EMODM_P[EN_K3],
                                        &EMODM_P[EN_K4], &LFOD_P[0], &LFOD_P[1], &LFOSV_P[0], &LFOSV_P[1],
                                        &LFOM2_P[EN_K1], &LFOM2_P[EN_K2], &LFOM2_P[EN_K3]};
/* a knob's whole name over the header, when its card's is short */
static const char *const TITLE[NPAGES][NE] = {
    [PG_OSC] = {[EN_SELECT] = "RANGE", [EN_ALGO] = "WAVEFORM", [EN_K1] = "COARSE",
                [EN_K2] = "FINE", [EN_K3] = "MOD ENV DEPTH", [EN_K4] = "LFO 1 DEPTH"},

    [PG_MIX] = {[EN_SELECT] = "SYNC 1-2"},
    [PG_FX] = {[EN_SELECT] = "SUB OSC OCTAVE", [EN_ALGO] = "SUB OSC WAVE", [EN_PRESET] = "SUB OSC LEVEL",
               [EN_K1] = "OSC 1 LEVEL", [EN_K2] = "OSC 2 LEVEL"},
    [PG_ARP] = {[EN_K1] = "ARP TEMPO", [EN_K2] = "ARP RHYTHM", [EN_K3] = "ARP NOTE MODE", [EN_K4] = "ARP OCTAVES"},
    [PG_AMOD] = {[EN_K1] = "SEQ RETRIG", [EN_K2] = "ARP SWING"},
    [PG_SEQ] = {[EN_SELECT] = "SEQUENCE", [EN_ALGO] = "SEQ LENGTH", [EN_K4] = "ARP RHYTHM"},
    [PG_TUNE] = {[EN_K1] = "OVERDRIVE", [EN_K2] = "FILTER MOD ENV DEPTH", [EN_K3] = "RESONANCE", [EN_K4] = "FREQUENCY"},
    [PG_FMOD] = {[EN_K1] = "FILTER LFO 2 DEPTH"},
    [PG_EFX] = {[EN_K1] = "DISTORTION", [EN_K2] = "OSC FILTER MOD"},
    [PG_XMOD] = {[EN_K1] = "FILTER KEY TRACKING", [EN_K2] = "VCA LIMITER"},
    [PG_ATOUCH] = {[EN_K1] = "AFTERTOUCH FILTER", [EN_K2] = "AFTERTOUCH LFO 1 PITCH", [EN_K3] = "AFTERTOUCH LFO 2 SPEED",
                   [EN_K4] = "AFTERTOUCH KEYS FROM"},
    [PG_WHEELS] = {[EN_PRESET] = "PITCH BEND RANGE", [EN_K1] = "MOD WHEEL FILTER", [EN_K2] = "MOD WHEEL LFO 1 PITCH",
                   [EN_K3] = "MOD WHEEL LFO 2 FILTER", [EN_K4] = "MOD WHEEL OSC 2 PITCH"},
    [PG_LFO1] = {[EN_SELECT] = "GLIDE TIME", [EN_K1] = "LFO 1 WAVE", [EN_K4] = "LFO 2 WAVE"},

    [PG_GMIDI] = {[EN_K1] = "BASS CHANNEL", [EN_K2] = "DRUMS CHANNEL", [EN_K3] = "PIANO CHANNEL",
                  [EN_K4] = "ORGAN CHANNEL", [EN_ALGO] = "ORGAN LOWER CHANNEL"},
    [PG_GCC] = {[EN_K1] = "BASS CC CHANNEL", [EN_K2] = "DRUMS CC CHANNEL", [EN_K3] = "PIANO CC CHANNEL",
                [EN_K4] = "ORGAN CC CHANNEL"},
    [PG_GCONN] = {[EN_PRESET] = "PROX TARGET", [EN_K1] = "USB MIDI HOST", [EN_K2] = "BLUETOOTH MIDI",
                  [EN_K3] = "AFTER TOUCH OUT"},
    [PG_GCLK] = {[EN_K3] = "SEND MIDI CLOCK", [EN_K4] = "CLOCK SYNC"},
    [PG_GCTL] = {[EN_K2] = "KNOB RESPONSE", [EN_K3] = "LOCAL CONTROL", [EN_K4] = "NOTE ROUTE"},
    [PG_GDISP] = {[EN_PRESET] = "KNOB ZOOM", [EN_K1] = "HINTS", [EN_K2] = "POP-UP TIME"},
};
static void *page_rec(uint32_t g)            /* what a page's encoders set: the sound, or the settings (GLOBAL MOTION's:
                                              * the recorder's mods, mom) */
{
    return g == PG_GMO ? (void *)&mom : g >= PG_GMIDI ? (void *)&set : (void *)&patch;
}
/* GLOBAL MOTION's encoders (knob_param: in mom, page_rec); LANES the instrument FOR picks's */
#define MF(f) (uint8_t)offsetof(__typeof__(mom), f)
static const char *const MO_FOR_NAME[1 + MO_NINST] = {"ALL", "BASS", "DRUMS", "ECHO", "ORGAN", "MIX"};
static const char *const MO_LEN_NAME[MO_NLEN] = {"AUTO", "1 BAR", "2 BARS", "4 BARS", "8 BARS", "16 BARS", "32 BARS", "64 BARS"};
static const char *const MO_SPD_NAME[3] = {"HALF", "1X", "DOUBLE"};
static const char *const MO_SM_NAME[11] = {"OFF", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10"};
static const char *const MO_LN_ALL[1] = {"ALL"};
static const char *const MO_LN_BASS[1 + MO_DVOL] = {"ALL", "FREQUENCY", "RESONANCE", "ARP RHYTHM", "ARP OCTAVES"};
static const char *const MO_LN_DRUM[5] = {"ALL", "VOLUMES", "TUNINGS", "ROLL", "PATTERNS"};
static const char *const MO_LN_ECHO[1 + MO_NSE] = {"ALL", "INTENSITY", "REPEAT RATE", "INPUT", "MODE", "REVERB",
                                                    "ECHO", "BASS SEND", "DRUM SEND", "PIANO SEND", "WOW",
                                                    "FEEDBACK", "MULTI-HEAD", "SATURATION", "WOW DEPTH", "FLUTTER",
                                                    "SPRING DRIP", "SPRING DECAY"};   /* (MO_SE_AT's) */
static const char *const MO_LN_MIX[14] = {"ALL", "LEVELS", "PANS", "DRIVES", "FEEDBACK", "TONE", "OUT DRIVE", "CEILING",
                                          "MUTES", "SOLOS", "TREBLES", "BASSES", "REVERB SENDS", "REVERB"};
static const char *const MO_LN_ORG[16] = {"ALL", "UPPER A#", "UPPER B", "LOWER A#", "LOWER B", "16'", "5 1/3'", "8'", "4'", "2 2/3'", "2'", "1 3/5'", "1 1/3'", "1'", "VOLUME", "CANCEL"};
static const param_t MO_P[NE] = {
    [EN_SELECT] = {"FOR", MF(mfor), 0, MO_NINST, MO_FOR_NAME}, [EN_PRESET] = {"CLEAR", MF(clear), 0, 0, 0},
    [EN_K1] = {"LENGTH", MF(len), 0, MO_NLEN - 1, MO_LEN_NAME}, [EN_K2] = {"SPEED", MF(speed), 0, 2, MO_SPD_NAME},
    [EN_K3] = {"SMOOTH", MF(smooth), 0, 10, MO_SM_NAME}};   /* (on K2-K4: ENC_MAP; MEMORY a meter at K1's place) */
static const param_t MO_LANE_P[1 + MO_NINST] = {{"LANES", MF(lane[0]), 0, 0, MO_LN_ALL},
                                     {"LANES", MF(lane[0]), 0, MO_DVOL, MO_LN_BASS},
                                     {"LANES", MF(lane[1]), 0, 4, MO_LN_DRUM},
                                     {"LANES", MF(lane[2]), 0, MO_NSE, MO_LN_ECHO},
                                     {"LANES", MF(lane[3]), 0, 15, MO_LN_ORG},
                                     {"LANES", MF(lane[4]), 0, 13, MO_LN_MIX}};

static int32_t param_get(const param_t *q, const void *p)
{
    const uint8_t *b = (const uint8_t *)p + q->off;
    return q->lo < 0 ? (int32_t)(int8_t)*b : (int32_t)*b;
}
static void param_put(const param_t *q, void *p, int32_t v)   /* held to its range */
{
    ((uint8_t *)p)[q->off] = (uint8_t)clamp(v, q->lo, q->hi);
}
static void seq_sane(seqmem_t *q)            /* (the steps: by the cursor's K1) */
{
    uint32_t k;
    if (q->len > NSTEPS)
        q->len = NSTEPS;
    for (k = 0; k < NSTEPS; k++)
        if (q->step[k] > SEQ_REST)
            q->step[k] = SEQ_REST;
}
static void patch_sane(patch_t *p)
{
    uint32_t g, k;
    for (g = 0; g < PG_GMIDI; g++)
        for (k = 0; k < NE; k++)
            if (PARAMS[g][k].name)
                param_put(&PARAMS[g][k], p, param_get(&PARAMS[g][k], p));
    for (k = 0; k < sizeof MORE_P / sizeof MORE_P[0]; k++)
        param_put(MORE_P[k], p, param_get(MORE_P[k], p));
    if (p->sub_oct != 2u)                    /* (1 or 2) */
        p->sub_oct = 1;
    p->arp_on = p->arp_on != 0u;             /* (the ARP button's) */
    seq_sane(&p->sq);
}

static void set_sane(void)                   /* the settings held to the GLO pages' ranges */
{
    uint32_t g, k;
    for (g = PG_GMIDI; g < NPAGES; g++)
        for (k = 0; k < NE; k++)
            if (PARAMS[g][k].name)
                param_put(&PARAMS[g][k], &set, param_get(&PARAMS[g][k], &set));
    for (k = 0; k < NSEQ; k++)
        seq_sane(&set.mem[k]);
}

/* MIDI CC in (on GLO MIDI's CC CHAN): the sound's knobs by the Bass Station II's own CC numbers (its user guide's
 * MIDI parameters list), so a controller or an editor made for it works; a number of two CCs (16:48, the cutoff) by
 * its first, the coarse one. Each a page's encoder, held to its range as a turn is: a value from the middle of 0..127
 * (64) when it goes either way, a choice's by its number (the ranges' from 63, the BS2's; a switch on at 1), else
 * 0..127 across it. Not said (a sweep would flood the screen and the reader); the patch EDITED, SAVE lit. Each the
 * setting itself, wherever its page shows it (a view's other place: OSC2_P, PW_P, MIX_SRC) */
typedef struct {
    uint8_t cc;
    const param_t *q;
} cc_map_t;
#define CCP(g, k) (&PARAMS[g][k])
static const cc_map_t CC_MAP[] = {
    {5, CCP(PG_LFO1, EN_SELECT)},   {16, CCP(PG_TUNE, EN_K4)},     {82, CCP(PG_TUNE, EN_K3)},
    {114, CCP(PG_TUNE, EN_K1)},     {29, &OSC2_P[EN_K2]},          {30, &OSC2_P[EN_K1]},
    {110, CCP(PG_MIX, EN_SELECT)},   {24, &MIX_SRC[MS_RING]},       {23, &MIX_SRC[MS_NOISE]},
    {74, &PW_P[0][PW_MANUAL]},      {79, &PW_P[1][PW_MANUAL]},     {71, CCP(PG_OSC, EN_K3)},
    {85, CCP(PG_TUNE, EN_K2)},      {76, &OSC2_P[EN_K3]},          {102, &MENV_P[EN_K1]},
    {103, &MENV_P[EN_K2]},          {104, &MENV_P[EN_K3]},         {105, &MENV_P[EN_K4]},
    {88, CCP(PG_LFO1, EN_K1)},      {18, CCP(PG_LFO1, EN_K2)},     {89, CCP(PG_LFO1, EN_K4)},
    {19, CCP(PG_LFO1, EN_K3)},      {86, &LFOD_P[0]},              {87, &LFOD_P[1]},      {73, &PW_P[0][PW_LFO2]},       {78, &PW_P[1][PW_LFO2]},
    {118, CCP(PG_ARP, EN_K3)},      {109, &LATCH_P},               {111, CCP(PG_ARP, EN_K4)},
    {119, CCP(PG_ARP, EN_K2)},      {116, CCP(PG_AMOD, EN_K2)},     {90, CCP(PG_AENV, EN_K1)},
    {91, CCP(PG_AENV, EN_K2)},      {92, CCP(PG_AENV, EN_K3)},     {93, CCP(PG_AENV, EN_K4)},
    {80, CCP(PG_FX, EN_ALGO)},      {70, CCP(PG_OSC, EN_SELECT)},  {75, &OSC2_P[EN_SELECT]},
    {20, CCP(PG_FX, EN_K1)},        {21, CCP(PG_FX, EN_K2)},       {22, CCP(PG_FX, EN_PRESET)},
    {94, CCP(PG_EFX, EN_K1)},                  {27, CCP(PG_OSC, EN_K1)},      {26, CCP(PG_OSC, EN_K2)},
    {72, &PW_P[0][PW_MENV]},        {77, &PW_P[1][PW_MENV]},       {112, CCP(PG_EMOD, EN_K1)},
    {113, &EMODM_P[EN_K1]},        {115, CCP(PG_EFX, EN_K2)},
    {17, CCP(PG_FMOD, EN_K1)},      {25, &MIX_SRC[MS_EXT]},        {28, CCP(PG_OSC, EN_K4)},
    {31, &OSC2_P[EN_K4]},           {81, CCP(PG_FX, EN_SELECT)},   {95, CCP(PG_XMOD, EN_K2)},
    /* the Space Echo (its settings, not the patch; on the piano's CC channel too): numbers MIDI leaves undefined or
     * spare, none the Bass Station II's, the piano's or the drums': its HOME's five where HOME has them (a CC there dives
     * as a turn does), the rest on their close-ups and its mods. Its BASS, TREBLE and TEMPO SYNC: none */
    {3, CCP(PG_SHOME, EN_PRESET)},  {9, CCP(PG_SHOME, EN_K1)},     {14, CCP(PG_SHOME, EN_K2)},
    {15, CCP(PG_SHOME, EN_K3)},     {8, CCP(PG_SHOME, EN_K4)},     {47, CCP(PG_SIN, EN_K1)},
    {117, CCP(PG_SMOD, EN_K4)},     {12, CCP(PG_SMOD, EN_K1)},     {13, CCP(PG_SMOD, EN_K2)},
    {107, CCP(PG_SMOD, EN_K3)},
};
static void zoom_se(uint32_t p);             /* ECHO HOME's knob: in on its close-up */
static void zoom_mix(uint32_t p);            /* MIX HOME's: in on MIX CHANNELS or MIX MASTER */
static void zoom_cc_in(const param_t *q);
static void zoom_dt_cc(uint32_t cc);
static void zoom_dt_tempo(void);
static void zoom_views(const uint8_t *v);
static void cc_apply(uint32_t cc, uint32_t v, int echo)   /* the main loop's: a CC on CC CHAN, number and value;
                                              * echo: on the piano's CC channel, the Space Echo's alone */
{
    uint32_t i;
    if ((cc == 83u || cc == 84u || cc == 106u) && !echo) {   /* the filter's Type, Shape and Slope switches (0, 1,
                                              * 2 as the Bass Station II sends them; else across 0..127), our one
                                              * FILTER (FLT_NAME): Shape and Slope a classic filter's, ACID's none */
        const uint32_t n = cc == 84u ? 3u : 2u, x = v < n ? v : v * n >> 7, f = patch.filter;
        if (cc == 83u && (x != 0) != (f == FLT_ACID)) {   /* (as the panel's Type: the classic one kept) */
            if (f != FLT_ACID)
                ui.flt_classic = (uint8_t)f;
            patch.filter = (uint8_t)(x ? FLT_ACID : ui.flt_classic);
        } else if (cc != 83u && f != FLT_ACID)
            patch.filter = (uint8_t)(cc == 84u ? x * 2u + (f & 1u) : (f & ~1u) + !x);   /* (Slope: 0 12, 1 24) */
        set_dirty = 1;
        ui.redraw = 1;
        return;
    }
    if (cc == 4u) {                          /* PROX's target (GLO CONNECT's PRESET), a setting, on the bass's and the
                                              * piano's channels: each its span of 0..127 (PROX_CCW); MIDI's Foot
                                              * Controller, a number none of the instruments uses */
        uint32_t t = 0, at = PROX_CCW[0];
        while (v >= at && t < PROX_N - 1u)
            at += PROX_CCW[++t];
        set.prox_tgt = (uint8_t)t;
        ui.redraw = 1;
        return;
    }
    if (cc == 7u && !echo) {                 /* the bass's own volume (a setting: SAVE stays dark) */
        set.bvol_off = (uint8_t)(127u - v);
        ui.redraw = 1;
        return;
    }
    if (cc == 108u && !echo) {                        /* (the arp's On: a button, no encoder) */
        patch.arp_on = v != 0u;
        ui.dt_b_saved = ui.dt_b_paused = 0;  /* (the user's now: TRANSPORT forgets what it was keeping) */
        set_dirty = 1;
        ui.redraw = 1;
        return;
    }
    for (i = 0; i < sizeof CC_MAP / sizeof CC_MAP[0] && CC_MAP[i].cc != cc; i++)
        ;
    if (i < sizeof CC_MAP / sizeof CC_MAP[0]) {
        const param_t *q = CC_MAP[i].q;
        const int glo = q >= &PARAMS[PG_GMIDI][0] && q <= &PARAMS[NPAGES - 1][NE - 1];   /* (a setting's: the Space
                                              * Echo's; OSC2_P and the like, the patch's, outside PARAMS) */
        int32_t x = (int32_t)v, span = q->hi - q->lo;
        if (echo && !glo)
            return;
        if (q->names == RANGE_NAME)
            x -= 63;
        else if (q->names && span == 1)
            x = x != 0;
        else if (!q->names && q->lo < 0)
            x = x < 64 ? q->lo * (64 - x) / 64 : q->hi * (x - 64) / 63;
        else if (!q->names)
            x = q->lo + (x * span + 63) / 127;
        param_put(q, glo ? (void *)&set : (void *)&patch, q->names ? q->lo + x : x);
        if (glo) {                           /* (ECHO HOME's knob: in on it, as turned there) */
            if (!set.zoom_off && q < &PARAMS[PG_SHOME + 1][0] && q >= &PARAMS[PG_SHOME][0]
                && (ui.page == PG_SHOME || (zoom.home && zoom.hp == PG_SHOME)))
                zoom_se((uint32_t)(q - &PARAMS[PG_SHOME][0]));
            ui.redraw = 1;
            return;
        }
        org_set(q);
        if (!set.zoom_off && (ui.page == PG_HOME || zoom.home))   /* (Knob Zoom: from HOME, into its section page:
                                              * zoom_cc_in) */
            zoom_cc_in(q);
        set_dirty = 1;
        ui.redraw = 1;
    }
}

/* a splash over the screen: the RND Synth Companion's (rsplash_draw) as its pages open; up until (0: not), RSPLASH_MS;
 * a button or a knob ends it */
#define RSPLASH_MS 1800u
static uint32_t rsplash_until, rsplash_draws;   /* (draws: how many times it was drawn, once each time it's up) */
static void rsplash_draw(void);

/* the randomizer's moment on screen (rfx_draw): when it began (0: not showing), and what its knobs land on */
static uint32_t rfx_at, rfx_seed;

/* the randomizer's dice: lo..hi; and odds in 100, the share that comes out true */
static int32_t rz_in(uint32_t *rng, int32_t lo, int32_t hi)
{
    *rng = *rng * 1664525u + 1013904223u;
    return lo + (int32_t)((*rng >> 16) % (uint32_t)(hi - lo + 1));
}
static int rz_odds(uint32_t *rng, int32_t pct) { return rz_in(rng, 0, 99) < pct; }
static int32_t rz_pm(uint32_t *rng, int32_t m) { return rz_in(rng, -m, m); }   /* -m..+m */

/* EDIT held HOLD_MS: every knob of the oscillators, their mix, the filter, both envelopes and both LFOs at random,
 * a new sound to start from (unsaved: SAVE keeps it); then each kept to a musical range, so it plays as a sound and not
 * as noise: oscillator 2 an octave, a fifth or unison and a little detuned, the pitch's modulation rare and small
 * (a vibrato), the filter mostly low-pass, open some and not screaming, the noise and the ring rare and low, the
 * envelopes a note's (heard at once, a decay, a release under a second or so) */
static void randomize(void)
{
    static const param_t *const RND_P[] = {
        CCP(PG_OSC, EN_ALGO), &OSC2_P[EN_ALGO], &OSC2_P[EN_K1], &OSC2_P[EN_K2], CCP(PG_MIX, EN_SELECT),
        CCP(PG_OSC, EN_K3), &OSC2_P[EN_K3], CCP(PG_OSC, EN_K4), &OSC2_P[EN_K4], &PW_P[0][PW_MANUAL], &PW_P[1][PW_MANUAL],
        &PW_P[0][PW_LFO2], &PW_P[1][PW_LFO2], &FILT_P, CCP(PG_LFO1, EN_SELECT), CCP(PG_TUNE, EN_K1),
        CCP(PG_TUNE, EN_K3), CCP(PG_TUNE, EN_K2), CCP(PG_FMOD, EN_K1), &MIX_SRC[MS_RING], &MIX_SRC[MS_NOISE],
        CCP(PG_TUNE, EN_K4), &MENV_P[EN_K1], &MENV_P[EN_K2], &MENV_P[EN_K3], &MENV_P[EN_K4],
        CCP(PG_EMOD, EN_K1), &EMODM_P[EN_K1], CCP(PG_AENV, EN_K1), CCP(PG_AENV, EN_K2), CCP(PG_AENV, EN_K3),
        CCP(PG_AENV, EN_K4), CCP(PG_LFO1, EN_K1), CCP(PG_LFO1, EN_K2), CCP(PG_LFO1, EN_K4), CCP(PG_LFO1, EN_K3)};
    static uint32_t rng = 1u;
    uint32_t i;
    rng ^= plat_ms();
    for (i = 0; i < sizeof RND_P / sizeof RND_P[0]; i++) {
        const param_t *q = RND_P[i];
        param_put(q, &patch, rz_in(&rng, q->lo, q->hi));
    }
    {
        static const int8_t IVL[] = {-12, -12, -7, -5, 0, 0, 0, 5, 7, 7, 12, 12};   /* oscillator 2's intervals */
        static const uint8_t FLT[] = {FLT_LP24, FLT_LP24, FLT_LP24, FLT_LP12, FLT_LP12, FLT_BP12, FLT_HP12, FLT_ACID};
        uint32_t *r = &rng;
        patch.coarse2 = IVL[rz_in(r, 0, (int32_t)sizeof IVL - 1)];
        patch.fine2 = (int8_t)rz_pm(r, 12);                      /* a chorus's detune, not a clash */
        patch.sync = (uint8_t)rz_odds(r, 20);
        patch.menv_o1 = (int8_t)(rz_odds(r, 15) ? rz_pm(r, 12) : 0);   /* a pitch blip now and then */
        patch.menv_o2 = (int8_t)(rz_odds(r, patch.sync ? 50 : 15) ? rz_pm(r, 24) : 0);   /* (the sync's sweep) */
        patch.lfo[0].depth[0] = (int8_t)(rz_odds(r, 20) ? rz_pm(r, 3) : 0);   /* a vibrato, under half a tone */
        patch.lfo[0].depth[1] = (int8_t)(rz_odds(r, 20) ? rz_pm(r, 3) : 0);
        patch.lfo[0].rate = (uint8_t)rz_in(r, 58, 72);           /* 4 .. 7 Hz (lfo_hz) */
        patch.lfo[1].rate = (uint8_t)rz_in(r, 8, 75);            /* 0.3 .. 8 Hz: a sweep, a wobble */
        patch.pw1 = (uint8_t)rz_in(r, 20, 80);
        patch.pw2 = (uint8_t)rz_in(r, 20, 80);
        patch.pwm1 = (int8_t)rz_pm(r, 30);
        patch.pwm2 = (int8_t)rz_pm(r, 30);
        patch.filter = FLT[rz_in(r, 0, (int32_t)sizeof FLT - 1)];
        patch.cutoff = (uint8_t)rz_in(r, 30, 105);
        patch.reso = (uint8_t)rz_in(r, 0, 85);
        patch.drive = (uint8_t)rz_in(r, 0, 70);
        patch.menv_cut = (int8_t)(rz_odds(r, 85) ? rz_in(r, 0, 50) : rz_in(r, -25, 0));   /* mostly opening */
        patch.lfo[1].depth[0] = (int8_t)(rz_odds(r, 40) ? rz_pm(r, 20) : 0);
        patch.ring = (uint8_t)(rz_odds(r, 20) ? rz_in(r, 0, 60) : 0);
        patch.noise = (uint8_t)(rz_odds(r, 20) ? rz_in(r, 0, 30) : 0);
        patch.glide = (uint8_t)(rz_odds(r, 25) ? rz_in(r, 0, 50) : 0);
        patch.menv_a = (uint8_t)rz_in(r, 0, 60);
        patch.menv_d = (uint8_t)rz_in(r, 20, 100);
        patch.menv_r = (uint8_t)rz_in(r, 0, 80);
        patch.amp_a = (uint8_t)(rz_odds(r, 75) ? rz_in(r, 0, 10) : rz_in(r, 0, 45));   /* mostly at once */
        patch.amp_d = (uint8_t)rz_in(r, 30, 127);
        patch.amp_s = (uint8_t)rz_in(r, 40, 127);
        patch.amp_r = (uint8_t)rz_in(r, 5, 70);
        patch.vel_amp = (int8_t)rz_in(r, 0, 50);                 /* (never inverted: a hard note silent) */
        patch.vel_menv = (int8_t)rz_in(r, 0, 50);
    }
    set_dirty = 1;
    rfx_at = ms_stamp();
    rfx_seed = rng;
    app_say("SOUND", "RANDOMIZED");
}

#include "bs2_sysex.c"                    /* Bass Station II patch dumps: bsx_import, bsx_export */
#include "presets/presets.h"              /* the factory patches: PRESETS (bs2/presets/make_presets.py) */

/* the bank at first power-on (no bank in the store, or one not read): the factory patches, a Bass Station II bank's
 * dumps each read into the defaults (what a dump lacks: the default sequence, tempo, gate), as a bank's import has
 * them */
static void bank_factory(void)
{
    char name[BSX_NAME_N + 1u];
    uint32_t i;
    for (i = 0; i < NPSLOT; i++) {           /* (page 0's: P01..P32, named as their dumps are) */
        patch_defaults(&bank[0].p[i]);
        bsx_import(PRESETS[i], sizeof PRESETS[i], &bank[0].p[i], name);
        patch_sane(&bank[0].p[i]);
        name_set(i, name);
    }
}

static void step_text(uint32_t v, char *t)   /* a step: its note, or REST */
{
    if (v == SEQ_REST) {
        t[0] = 0;
        text_cat(t, "REST");
    } else {
        note_name((int32_t)v, t);
    }
}
static uint32_t cursor(void)                 /* the sequencer's cursor, inside its length */
{
    if (ui.step >= patch.sq.len)
        ui.step = (uint8_t)(patch.sq.len ? patch.sq.len - 1u : 0u);
    return ui.step;
}
static void seq_changed(void)                /* the patch's sequence into the one it was picked from (kept: glo_keep) */
{
    set.mem[patch.arp_oct - 1u] = patch.sq;
    set_dirty = 1;
}
static void seq_pick(uint32_t n)             /* one of the four into the patch, to play and record */
{
    patch.arp_oct = (uint8_t)n;
    patch.sq = set.mem[n - 1u];
    ui.rec_n = 0;
    set_dirty = 1;
}
static void leg_put(uint32_t i, uint32_t on)
{
    uint8_t *b = &patch.sq.leg[i >> 3];
    *b = (uint8_t)(on ? *b | 1u << (i & 7u) : *b & ~(1u << (i & 7u)));
}
static void step_say(uint32_t i, const char *what)   /* "STEP 3", what */
{
    char t[24];
    t[0] = 0;
    text_cat(t, "STEP ");
    int_text((int32_t)i + 1, t + 5);
    app_say(t, what);
}
/* recording (the arp's REC): each note or rest the next step, the first since REC a new sequence (the Bass Station
 * II's: the steps as many as were played, up to NSTEPS; the rest not kept) */
static void step_enter(uint32_t v)
{
    char n[8];
    uint32_t i;
    if (ui.rec_n >= NSTEPS) {
        app_say("SEQ FULL", "32 STEPS");
        return;
    }
    if (!ui.rec_n)
        for (i = 0; i < NSTEPS / 8u; i++)
            patch.sq.leg[i] = 0;
    i = ui.rec_n++;
    patch.sq.step[i] = (uint8_t)v;
    leg_put(i, 0);
    patch.sq.len = ui.rec_n;
    ui.step = (uint8_t)i;
    seq_changed();
    step_text(v, n);
    step_say(i, n);
}
static void step_legato(void)                /* recording: the step just played legato (a tie when the next is the same
                                              * note), or not again */
{
    uint32_t i = ui.rec_n - 1u;
    if (!ui.rec_n)
        return;
    leg_put(i, !seq_leg(&patch.sq, i));
    seq_changed();
    step_say(i, seq_leg(&patch.sq, i) ? "LEGATO ON" : "LEGATO OFF");
}

static void slot_n_text(uint32_t s, char *t)   /* 01 .. 99, 100 .. 128 */
{
    uint32_t n = s + 1u, i = 0;
    if (n >= 100u)
        t[i++] = (char)('0' + n / 100u);
    t[i++] = (char)('0' + n / 10u % 10u);
    t[i++] = (char)('0' + n % 10u);
    t[i] = 0;
}
static void slot_text(char *t) { slot_n_text(set.slot, t); }
static void slot_p_text(uint32_t s, char *t)   /* slot s as the display has it: P01 .. P99, 100 .. 128 */
{
    if (s >= 99u) {
        slot_n_text(s, t);
        return;
    }
    t[0] = 'P';
    slot_n_text(s, t + 1);
}
#define SAVE_BLINK_MS 300u                   /* saving: the display's blink, on and off */
static void slot_disp(char *t)               /* the display's three digits: P01 .. P99, then 100 .. 128 (as a Bass
                                              * Station II's); saving, the slot SAVE stores to, blinking */
{
    const uint32_t to = ui.save_who ? 0u : ui.save_to;   /* (the bass's saving) */
    if (to && plat_ms() / SAVE_BLINK_MS & 1u) {
        t[0] = t[1] = t[2] = ' ';
        t[3] = 0;
        return;
    }
    slot_p_text(to ? to - 1u : set.slot, t);
}

#include "bs2_rnd.c"                      /* RND seeds: the RND Synth's, captured, kept in their table, sent back */

static void seq_keep(int now);
static int patch_switch(uint32_t s)          /* slot s's sound, at once (what was not saved is left): 1 changed */
{
    uint8_t on, mode, latch;
    if (s >= NSLOTS || s == set.slot)
        return 0;
    on = patch.arp_on, mode = patch.arp_mode, latch = patch.latch;
    seq_keep(1);                             /* (the sequence made here, kept before it goes) */
    ui.dt_b_saved = ui.dt_b_paused = 0;      /* (TRANSPORT's memory: of the sound that was) */
    set.slot = (uint8_t)s;
    patch = BANK_P(s);
    memcpy(cur_name, names.n[s], PNAME_N);
    ui.org = 0;
    ui.org_at = 0;
    if (on) {                                /* the arp or the sequencer playing: on still, as it was (the new sound's
                                              * own notes, sequence and tempo; not kept into its slot) */
        patch.arp_on = on;
        patch.arp_mode = mode;
        patch.latch = latch;
    }
    set_dirty = 1;
    ui.redraw = 1;
    return 1;
}
static void patch_pc(uint32_t p)             /* a MIDI Program Change on the bass's channel: 0..127 -> P01..P128 */
{
    char t[4];
    if (p >= NSLOTS)
        return;
    if (p != set.slot)
        ui.pdir = (int8_t)(p > set.slot ? 1 : -1);
    patch_switch(p);
    slot_text(t);
    app_say("PATCH", t);
}
static int env_page(void) { return ui.page == PG_AENV || ui.page == PG_MENV || ui.page == PG_EMOD; }   /* the ENV group's */
static const param_t *env_mod_p(void)        /* the ENV group's page's settings for the mod envelope */
{
    return ui.page == PG_AENV ? MENV_P : ui.page == PG_MENV ? TRIGM_P : EMODM_P;
}
/* what encoder k sets on this page: as its switches are (SUB OSC + MIXER's K4; the OSCILLATORS' Osc Select, their pulse
 * width's switch) */
static const param_t *knob_param(uint32_t k)
{
    if (ui.page == PG_GMO)
        return k == EN_ALGO ? &MO_LANE_P[mom.mfor] : &MO_P[k];
    if (ui.page == PG_FX && k == EN_K4)
        return &MIX_SRC[ui.mix_src];
    if (ui.page == PG_GCLK && k == EN_K2)    /* (the tempo: ARP's knob, the patch's: knob_turn, knob_text) */
        return &PARAMS[PG_ARP][EN_K1];
    if (ui.page == PG_OSC && ui.osc_sel)
        return &OSC2_P[k];
    if (ui.page == PG_MIX && k == EN_K4)
        return &PW_P[ui.osc_sel][ui.pw_src];
    if (ui.page == PG_LFO1 && (k == EN_K2 || k == EN_K3)) {   /* an LFO's knob: its delay, its sync value, its speed */
        uint32_t i = k - EN_K2;
        return ui.lfo_delay ? &LFOD_P[i] : patch.lfo_sync[i] ? &LFOSV_P[i] : &PARAMS[PG_LFO1][k];
    }
    if (ui.page == PG_LFO2 && ui.lfo_sel)
        return &LFOM2_P[k];
    if (env_page() && ui.env_sel == 1u)      /* the ENV group's at Env Select's Mod */
        return &env_mod_p()[k];
    return &PARAMS[ui.page][k];
}
/* the FM-1's encoders as each page uses them: the tables and drawings above number them as they were (EN_*: the
 * page's "logical" ones), and a page's byte moves them onto the physical ones as they sit. The knobs go right to left:
 * a page with n of K1-K4's (n < 4) uses the last n (its low bits: the shift). SELECT, ALGO and PRESET as the FM-1 has
 * them, MASTER at the top left, SELECT beside it, PRESET under MASTER, ALGO under SELECT: one control on PRESET, two
 * side by side on PRESET and ALGO, two one over the other on SELECT and ALGO, three as they lie (its high bits: EP_*) */
enum { EP_SAME, EP_SP, EP_AP, EP_ROW, EP_OSC };   /* SELECT/PRESET swapped; ALGO/PRESET swapped; logical SELECT, ALGO,
                                                * PRESET on physical PRESET, SELECT, ALGO; on ALGO, PRESET, SELECT */
static const uint8_t EP_LOG[5][3] = {{0, 1, 2}, {2, 1, 0}, {0, 2, 1}, {1, 2, 0}, {2, 0, 1}};   /* each physical's logical */
#define EMAP(p, ks) (uint8_t)((p) << 2 | (ks))
static const uint8_t ENC_MAP[NPAGES] = {
    [PG_OSC] = EMAP(EP_OSC, 0), [PG_MIX] = EMAP(EP_ROW, 0),   /* Range, Osc Select beside it, Waveform under; Osc Select,
                                                               * its switch beside, Sync under */
    [PG_FX] = EMAP(EP_AP, 0),                                  /* Octave over Wave, the Sub knob beside */
    [PG_AENV] = EMAP(EP_SP, 0), [PG_MENV] = EMAP(EP_SP, 0), [PG_EMOD] = EMAP(EP_SP, 0),   /* Env Select (Triggering beside) */
    [PG_LFO1] = EMAP(EP_SP, 0), [PG_LFO2] = EMAP(EP_SP, 1),   /* Glide, Delay/Speed beside; the mods' LFO, 3 knobs */
    [PG_GMIDI] = EMAP(EP_SAME, 0), [PG_GCC] = EMAP(EP_SAME, 0),   /* the four instruments on K1-K4 */
    [PG_GCONN] = EMAP(EP_SAME, 1),
    [PG_GCLK] = EMAP(EP_SAME, 0), [PG_GAUD] = EMAP(EP_SAME, 1), [PG_GCTL] = EMAP(EP_SAME, 0), [PG_NAME] = EMAP(EP_SAME, 1),
    [PG_SEQ] = EMAP(EP_ROW, 0),                                /* SEQ, LENGTH, STEP */
    [PG_FMOD] = EMAP(EP_SAME, 3), [PG_EFX] = EMAP(EP_SAME, 2), [PG_XMOD] = EMAP(EP_SAME, 2), [PG_ATOUCH] = EMAP(EP_SAME, 0),
    [PG_AMOD] = EMAP(EP_SAME, 2), [PG_GDISP] = EMAP(EP_SAME, 2), [PG_RPAT] = EMAP(EP_SAME, 1),
    [PG_SIN] = EMAP(EP_SAME, 0), [PG_STAPE] = EMAP(EP_SAME, 2),   /* (ECHO TAPE's PAN on K3, WOW on K4 where ECHO MODS had
                                                               * it) */
    [PG_GMO] = EMAP(EP_SAME, 1),                               /* LENGTH, SPEED, SMOOTH on K2-K4 (K1's place: MEMORY) */                               /* MODE on PRESET, INPUT on K4 */
};
static uint32_t enc_logical(uint32_t p)       /* physical encoder p: what it is on this page (NE: nothing) */
{
    const uint32_t m = ENC_MAP[ui.page], ks = m & 3u;
    if (p < EN_K1)
        return EP_LOG[m >> 2][p];
    return p >= EN_K1 + ks ? p - ks : NE;
}
static uint32_t enc_physical(uint32_t k)      /* logical encoder k: the physical one that sets it on this page */
{
    const uint32_t m = ENC_MAP[ui.page];
    uint32_t p = 0;
    if (k >= EN_K1)
        return k + (m & 3u);
    while (EP_LOG[m >> 2][p] != k)
        p++;
    return p;
}
static uint32_t osc_sel_k(void) { return ui.page == PG_OSC ? EN_PRESET : EN_ALGO; }   /* Osc Select's (PG_OSC, PG_MIX) */
static int osc_page(void) { return ui.page == PG_OSC || ui.page == PG_MIX; }
/* the encoders' settings: each turn a step, held at its ends; 0 when this page has nothing on it */
/* a knob turned fast goes further, as GLO CONTROLS' KNOBS sets: the steps a click by the time since the last (under 20,
 * 35, 60, 100 ms, else), NORMAL's so a quick spin crosses 0..127 in a turn or two and a slow one still steps by one;
 * FINE always one, COARSE two at the slowest. Only a control of 48 steps or more (not the switches and choices). A
 * wider one (the LFOs' speeds, 0..255) as a 0..127 one: each click its share of 128 (2 steps). The host's "spin"
 * exact, its "turn" (80 ms apart) one a click at NORMAL. DT_PICK: the drums' numbers and tempo, one a click at the
 * slowest whatever KNOBS says, so none is stepped over */
static const param_t DT_PICK = {"PICK", 0, 0, 127, 0};
static int32_t knob_accel(uint32_t k, int32_t e, const param_t *q)
{
    static uint32_t last[NE];
    uint32_t now = plat_ms(), gap = now - last[k];
#ifdef PLAT_HOST
    if (plat_host_exact)                     /* (and no time of its own for the next turn's) */
        return e;
#endif
    last[k] = now;
    if (!q->name || q->hi - q->lo < 48)
        return e;
    static const uint8_t MUL[NKN][5] = {{1, 1, 1, 1, 1}, {8, 4, 2, 1, 1}, {12, 8, 4, 2, 1}, {16, 12, 8, 4, 2}};
    if (q == &DT_PICK && gap >= 100u)
        return e;
    return e * ((q->hi - q->lo + 1) / 128 > 1 ? (q->hi - q->lo + 1) / 128 : 1) *
           MUL[set.knobs < NKN ? set.knobs : KN_NORMAL][gap < 20u ? 0 : gap < 35u ? 1 : gap < 60u ? 2 : gap < 100u ? 3 : 4];
}
/* a 0..127 control a page turns itself (a volume, DRUM ROOM's, ECHO VOICE's, the organ's): knob_accel's as any */
static const param_t SPAN127 = {"SPAN", 0, 0, 127, 0};
static int32_t knob_wide(uint32_t k, int32_t e) { return knob_accel(k, e, &SPAN127); }
/* Drum Something's knobs, on every one of its pages: the 400's four on K1-K4 (K3, K4 the drum last tapped's, shown on
 * the left display), PRESET the number its list's first function shows */
static void dt_show(uint32_t what)
{
    ui.dt_show = (uint8_t)what;
    ui.dt_until = (plat_ms() + DT_SHOW_MS) | 1u;
    ui.redraw = 1;
}
static void dt_refuse(const char *why)       /* (the manual's own limits, said as it happens) */
{
    ui.hint = why;
    ui.hint_until = (plat_ms() + DT_SHOW_MS) | 1u;
    ui.redraw = 1;
}
/* PRESET and ALGO are the 400's keypad and its INC/DEC, on whatever function is lit; recording, ALGO is Error Correct's,
 * whichever is lit */
static int dt_value(uint32_t k, int32_t e)
{
    dq_pat_t *p = &dqm.pat[ui.dt_pat < DQ_NPAT ? ui.dt_pat : 0];
    const uint32_t f = ui.dt_fn;
    const int none = ui.dt_pat >= DQ_NPAT, live = f == DTF_SWING;   /* (swing whenever: the 400 only stopped) */
    if (dq.run && (f == DTF_TIME || f == DTF_MEAS)) {   /* (the manual's: a length is set stopped, on an empty pattern) */
        dt_refuse("Stop to change length");
        return 0;
    }
    if (f == DTF_ROLL) {                     /* (the roll's rate: any time; kept with the settings, glo_keep) */
        set.droll = (uint8_t)clamp((int32_t)set.droll + e, 0, DQ_NROLL - 1);
        return 1;
    }
    if (dq.run && dq.rec && f != DTF_ERROR && !live)   /* (recording: only what's lit, nothing moved by chance) */
        return 0;
    if (f == DTF_PAT || (!dq.run && f == DTF_REC) || (dq.run && f < DTF_SONG && f != DTF_ERROR && !live)) {   /* running: a cue, the current one's till its end */
        if (dq.rec)
            return 0;
        ui.dt_pat = (uint8_t)clamp((int32_t)ui.dt_pat + e, 0, 99);
        ui.dt_show = DTS_NONE;
        if (dq.run) {
            dq_cmd(DQC_CUE, ui.dt_pat, 0);
            mo_pat(ui.dt_pat);               /* (the motion recorder's too) */
        }
        return 1;
    }
    if (f >= DTF_BPAT) {                     /* BUILD MODE: PRESET the step (the left display), ALGO what goes there (the right) */
        ds_song_t *t = &dsm.s[ui.dt_song < DS_NSONG ? ui.dt_song : 0];
        if (ui.dt_song >= DS_NSONG)
            return 0;
        if (k == EN_PRESET && (f == DTF_BPAT || f >= DTF_BINS)) {
            ui.dt_step = (uint8_t)clamp((int32_t)ui.dt_step + e, 0, (int32_t)(ds_end(t) < DS_NSTEP ? ds_end(t) : DS_NSTEP - 1u));
            ui.dt_pend = 0;
        } else if (f == DTF_BPAT && k == EN_ALGO) {
            const uint32_t c = t->step[ui.dt_step];
            ui.dt_ent = (int16_t)clamp((ui.dt_pend ? ui.dt_ent : c < DQ_NPAT ? (int32_t)c : 0) + e, 0, 99);
            ui.dt_pend = 1;
        } else if (f == DTF_BTEMPO && !ui.dt_step) {   /* (step 00: the song's first tempo; 0, none) */
            const int32_t at = ui.dt_pend ? ui.dt_ent : t->tempo ? dq_tempo_at(t->tempo) + 1 : 0;
            ui.dt_ent = (int16_t)clamp(at + e, 0, 91);
            ui.dt_pend = 1;
        } else if (f == DTF_BVOL || f == DTF_BTEMPO) {
            ui.dt_ent = (int16_t)clamp((ui.dt_pend ? ui.dt_ent : 0) + e, -15, 15);
            ui.dt_pend = 1;
        }
        return 1;
    }
    if (f == DTF_ERASES || f == DTF_COPYS) {
        ui.dt_tgt = (uint8_t)clamp((int32_t)ui.dt_tgt + e, 0, 98);
        return 1;
    }
    if (f >= DTF_SONG) {                     /* running: a cue, as a pattern's */
        ui.dt_song = (uint8_t)clamp((int32_t)ui.dt_song + e, 0, 99);
        ui.dt_show = DTS_NONE;
        if (dq.run && dq.in_song)
            dq_cmd(DQC_SCUE, ui.dt_song, 0);
        return 1;
    }
    if (f == DTF_ERASEP || f == DTF_COPYP) {
        ui.dt_tgt = (uint8_t)clamp((int32_t)ui.dt_tgt + e, 0, 98);
        return 1;
    }
    if (none)
        return 0;
    if (f == DTF_ERROR)
        p->ec = (uint8_t)clamp((int32_t)p->ec + e, 0, 9);
    else if (f == DTF_SWING) {
        if (!dq_can_swing(p)) {
            dt_refuse("Swing needs x/4");
            return 0;
        }
        p->swing = (uint8_t)clamp((int32_t)p->swing + e, 0, 5);
    } else if (f == DTF_TIME || f == DTF_MEAS) {
        if (p->n) {
            dt_refuse("Erase pattern first");
            return 0;
        }
        if (f == DTF_MEAS)
            p->meas = (uint8_t)clamp((int32_t)p->meas + e, 1, 99);
        else if (k == EN_PRESET)
            p->num = (uint8_t)clamp((int32_t)p->num + e, 1, 99);
        else
            p->beat = (uint8_t)clamp((int32_t)p->beat + e, 0, 7);
        p->len = dq_bar(p) * p->meas;
        if (!dq_can_swing(p))
            p->swing = 0;
    } else
        return 0;
    dq.dirty = 1;
    return 1;
}
/* GLO CONTROLS' KNOBS on the drums' too, by the bass's rule (knob_accel): a control of 48 steps or more speeds up as it's spun; the
 * few-valued (K3, K4, Swing, a beat, Error Correct) a step a click */
/* the drums' SELECT, K1 and K2 as every instrument's HOME has them: SELECT the volume (MASTER), K1 the tempo, K2 the
 * METRONOME; dt_kmap: an encoder's old place (SELECT the tempo, K1 the metronome, K2 MASTER), the code's */
static uint32_t dt_kmap(uint32_t k) { return k == EN_SELECT ? EN_K2 : k == EN_K1 ? EN_SELECT : k == EN_K2 ? EN_K1 : k; }
static int dt_knob_wide(uint32_t k)
{
    const uint32_t f = ui.dt_fn;
    if (k == EN_K1 || k == EN_K2 || k == EN_SELECT)
        return 1;
    if (k == EN_PRESET)
        return f != DTF_ERROR && f != DTF_ROLL && f != DTF_SWING && f != DTF_BVOL && (f != DTF_BTEMPO || !ui.dt_step);
    if (k == EN_ALGO)
        return f != DTF_ERROR && f != DTF_ROLL && f != DTF_SWING && f != DTF_TIME && f != DTF_BVOL && (f != DTF_BTEMPO || !ui.dt_step);
    return 0;
}
#define DT_BOTH_OCT (1u << B_OCTDN | 1u << B_OCTUP)
/* the pool's % free, as the 400's left display has it: two digits, so 99 at most (its manual's table starts at 99%) */
static uint32_t dt_mem_free(void)
{
    const uint32_t f = (DQ_HITS - dqm.used) * 100u / DQ_HITS;
    return f > 99u ? 99u : f;
}
static void dt_tempo_step(int32_t e)         /* the manual's tempos, a step a click (MIDI clock's while it leads) */
{
    if (!ext_clock()) {
        dt.tempo = DQ_TEMPO[clamp(dq_tempo_at(dt.tempo) + e, 0, 90)];
        dq.dirty = 1;
    }
    dt_show(DTS_TEMPO);
}
static int dt_turn(uint32_t k, int32_t e)
{
    if (ui.page == PG_DMOD && (k == EN_K3 || k == EN_K4)) {   /* (mods: kept with the settings, glo_keep) */
        if (k == EN_K3)
            set.dswing_lock = e > 0;
        else
            set.dtrans_off = e < 0;
        return 1;
    }
    k = dt_kmap(k);
    if (k == EN_SELECT) {
        dt_tempo_step(e);
        return 1;
    }
    if (k == EN_K1 || k == EN_K2) {
        if (k == EN_K1)
            dt.metro = (uint8_t)clamp((int32_t)dt.metro + e, 0, 127);
        else
            dt.master = (uint8_t)clamp((int32_t)dt.master + e, 0, 127);
        if (DCH_PAGE(ui.page))               /* (no knob of theirs there: on the header that drops down) */
            dt_show(k == EN_K1 ? DTS_METRO : DTS_MASTER);
    } else if (k == EN_K3) {
        dt.vol[ui.dt_sel] = (uint8_t)clamp((int32_t)dt.vol[ui.dt_sel] + e, 0, 15);
        dt_show(DTS_VOL);
    } else if (k == EN_K4) {
        dt.tune[ui.dt_sel] = (uint8_t)clamp((int32_t)dt.tune[ui.dt_sel] + e, 0, 15);
        dt_show(DTS_TUNE);
    } else if (k == EN_PRESET || k == EN_ALGO)
        return dt_value(k, e);
    else
        return 0;
    dq.dirty = 1;
    return 1;
}
static int name_turn(uint32_t k, int32_t e);
static void mo_clear(uint32_t w);
static void mo_resize(void);
static void mo_respeed(uint32_t was);
/* the piano's toggles, as SEL's cursor goes along them: the five voices, ORGAN MODE, ACCENTER (K2 and K3 too) */
#define RT_NCUR (NRT + 2u)
static uint32_t rt_cur(void) { return ui.rmi_cur < RT_NCUR ? ui.rmi_cur : 0u; }
static uint32_t rt_on(uint32_t c) { return c < NRT ? set.rmi_tabs >> c & 1u : c == NRT ? set.rmi_organ : set.rmi_accent; }
static const char *rt_name(uint32_t c) { return c < NRT ? RT_NAME[c] : c == NRT ? "ORGAN MODE" : "ACCENTER"; }
static void rt_set(uint32_t c, int on)
{
    if (c < NRT)
        set.rmi_tabs = (uint8_t)(on ? set.rmi_tabs | 1u << c : set.rmi_tabs & ~(1u << c));
    else if (c == NRT)
        set.rmi_organ = (uint8_t)(on != 0);
    else
        set.rmi_accent = (uint8_t)(on != 0);
}
static void sv_text(uint32_t k, char *t);
static void dr_text(uint32_t k, char *t);
static int mix_knob(uint32_t k, int32_t e);
static void vol_turn(uint32_t c, int32_t e);   /* (an instrument's own volume: MX_*) */
static void mix_key(uint32_t k);
static void mix_button(uint32_t k);
static uint32_t mix_lights(void);
static void mix_draw(void);
static int mix_val_text(uint32_t k, char *t);   /* (MIX HOME's and ECHO SENDS' knobs' values: 0 none) */
static const char *mix_hint(uint32_t k);
static int knob_turn(uint32_t k, int32_t e)
{
    if (MIX_PAGE(ui.page))                   /* (MIX HOME's and its close-ups': mix_knob) */
        return mix_knob(k, e);
    if (ui.page == PG_SSEND) {               /* (ECHO SENDS': each send's PRE/POST switch, K1-K4; ssend_draw) */
        static const char *const NAME[4] = {"BASS SEND", "DRUM SEND", "PIANO SEND", "ORGAN SEND"};
        if (k >= EN_K1 && k <= EN_K4) {
            set.se_pre[k - EN_K1] = (uint8_t)(e > 0);
            app_say(NAME[k - EN_K1], set.se_pre[k - EN_K1] ? "PRE" : "POST");
            ui.redraw = 1;
        }
        return 0;
    }
    if (ui.page == PG_SVOICE) {              /* (ECHO VOICE's: the voicing's scales, svoice_draw) */
        char t[12];
        e = knob_wide(k, e);
        set.se_voice[k] = (uint8_t)clamp((int32_t)set.se_voice[k] + e, 0, 127);   /* (kept as the GLO settings
                                              * are: glo_keep) */
        sv_text(k, t);
        app_say(SV_NAME[k], t);
        ui.redraw = 1;
        return 0;
    }
    if (ui.page == PG_NAME)
        return name_turn(k, e);
    if (ORGAN_PAGE(ui.page))                 /* (the organ's: said as they go) */
        return o_turn(k, e);
    if (ui.page == PG_GMO) {                 /* GLOBAL MOTION's: CLEAR turned right clears; LENGTH and SPEED act on the
                                              * loop at once */
        const param_t *q = knob_param(k);
        const uint32_t was = mom.speed;
        if (k == EN_PRESET) {
            if (e > 0)
                mo_clear(mom.mfor ? mom.mfor - 1u : MO_ALL);
            return 0;
        }
        if (!q->name)
            return 0;
        param_put(q, &mom, param_get(q, &mom) + (e > 0 ? 1 : -1));
        if (k == EN_K1)
            mo_resize();
        if (k == EN_K2 && mom.speed != was)
            mo_respeed(was);
        return 1;
    }
    if ((ui.page == PG_RSEL || ui.page == PG_RVIEW) && (k == EN_PRESET || k == EN_ALGO)) {   /* the piano's toggles:
                                              * PRESET along them (as SEL on PIANO PANEL), ALGO the cursor's, right
                                              * down (on), left up */
        uint32_t c = rt_cur();
        if (k == EN_PRESET)
            ui.rmi_cur = (uint8_t)(c = (c + (e > 0 ? 1u : RT_NCUR - 1u)) % RT_NCUR);
        else
            rt_set(c, e > 0);
        app_say(rt_name(c), rt_on(c) ? "ON" : "OFF");
        return 0;
    }
    if ((ui.page == PG_SHOME || ui.page == PG_SIN || ui.page == PG_SECHO) && k == EN_SELECT) {   /* the echo's own
                                              * volume, its returns' (kept with the GLO settings, under full) */
        vol_turn(MX_ECHO, knob_wide(k, e));
        return 0;
    }
    if ((ui.page == PG_PATCH && k == EN_SELECT) || (ui.page == PG_RSEL && (k == EN_SELECT || k == EN_K4))) {   /* (the
                                              * piano's VOL: SELECT, as every instrument's, and K4, its fader's place) */   /* the
                                              * MASTER's Volume (on HOME too): the bass's own; RMI PANEL's VOL: the RMI's
                                              * (both kept with the GLO settings, under full); the FM-1's MASTER knob is
                                              * the master over all */
        vol_turn(ui.page == PG_RSEL ? MX_PIANO : MX_BASS, knob_wide(k, e));   /* (GLO CONTROLS' Knobs: its speed-up,
                                              * as every knob's) */
        return 0;
    }
    if (ui.page == PG_GCLK && k == EN_K2) {  /* the tempo (K2: the knobs right to left), as on ARP: the patch's, MIDI
                                              * clock's while it leads */
        int r;
        ui.page = PG_ARP;
        r = knob_turn(EN_K1, e);
        ui.page = PG_GCLK;
        return r;
    }
    const param_t *q = DRUM_PAGE(ui.page) && dt_knob_wide(k) && dt_kmap(k) != EN_K1 && dt_kmap(k) != EN_K2 ? &DT_PICK
                       : (ui.page == PG_RTRK && k >= EN_K1 && rnd_row != RR_ENG) || (DRUM_PAGE(ui.page) && dt_knob_wide(k))
                       ? &SPAN127 : knob_param(k);   /* (RND TRACKS' levels and sends: as a 0..127's) */
    e = knob_accel(k, e, q);
    if (DRUM_PAGE(ui.page))                  /* Drum Something's, the same on each of its pages (said there) */
        return dt_turn(k, e);
    if (ui.page == PG_AMOD && k == EN_K2 && dt_lock_h > 0.0f) {   /* Swing Lock: this knob the running pattern's swing */
        static char w[24];
        dq_pat_t *p = &dqm.pat[dq.cur];
        char n[6];
        if (dq_can_swing(p)) {
            p->swing = (uint8_t)clamp((int32_t)p->swing + (e > 0 ? 1 : -1), 0, 5);
            dq.dirty = 1;
        }
        w[0] = 0;
        text_cat(w, "Drums' swing ");
        int_text(DQ_SWING[p->swing], n);
        text_cat(w, n);
        dt_refuse(w);
        return 0;
    }
    if (ui.page == PG_GDISP && k == EN_K2) {   /* the pop-ups' time: its place (pop_d), stored swapped */
        const uint32_t d = (uint32_t)clamp((int32_t)pop_d() + e, 0, NPOP - 1);
        set.pop = (uint8_t)(d < 2u ? 1u - d : d);
        return 1;
    }
    if (PATCH_PAGE(ui.page) && k == EN_PRESET) {   /* a slot: its sound at once (what was not saved is left) */
        uint32_t s = (uint32_t)clamp((int32_t)set.slot + e, 0, NSLOTS - 1);
        ui.pdir = (int8_t)(e < 0 ? -1 : 1);
        patch_switch(s);
        return 1;
    }
    if (ui.page == PG_ARP && k == EN_K1 && (ext_clock() || dq.run))   /* TEMPO: MIDI clock's while it leads (the patch's kept) */
        return 1;
    if (ui.page == PG_GRND && k == EN_PRESET) {   /* a seed slot: its seed shown */
        rnd_pick(e);
        return 1;
    }
    if (ui.page == PG_RPAT)                  /* the synth's locks (said there) */
        return rnd_lock_turn(k, e);
    if (ui.page == PG_RTRK)                  /* its tracks (said there) */
        return rnd_track_turn(k, e);
    if (ui.page == PG_ARP && (k == EN_PRESET || k == EN_ALGO)) {   /* On/Legato, Latch/Rest: buttons, turned (up on,
                                                                  * down off); recording, the step legato, a rest */
        if (seq_rec && e > 0) {
            if (k == EN_PRESET)
                step_legato();
            else
                step_enter(SEQ_REST);
        } else if (!seq_rec) {
            if (k == EN_PRESET) {
                patch.arp_on = e > 0;
                ui.dt_b_saved = ui.dt_b_paused = 0;
            }
            else
                patch.latch = e > 0;
            set_dirty = 1;
        }
        return 1;
    }
    if ((ui.page == PG_SEQ && k == EN_SELECT) || (ui.page == PG_ARP && k == EN_K4 && patch.arp_mode >= ARP_PLAY)) {
        seq_pick((uint32_t)clamp((int32_t)patch.arp_oct + e, 1, NSEQ));   /* (OCTAVES, the switch, picks it there) */
        return 1;
    }
    if (ui.page == PG_SEQ && k == EN_PRESET) {   /* the cursor */
        ui.step = (uint8_t)clamp((int32_t)cursor() + e, 0, patch.sq.len ? (int32_t)patch.sq.len - 1 : 0);
        return 1;
    }
    if (ui.page == PG_SEQ && (k == EN_K1 || k == EN_K2) && patch.sq.len) {   /* the step's note (REST, then the notes
                                                                             * up), its legato */
        uint32_t c = cursor(), v = patch.sq.step[c];
        int32_t x = clamp((v == SEQ_REST ? 0 : (int32_t)v + 1) + e, 0, 128);
        if (k == EN_K1)
            patch.sq.step[c] = (uint8_t)(x ? x - 1 : SEQ_REST);
        else
            leg_put(c, e > 0);
        seq_changed();
        return 1;
    }
    if (ui.page == PG_SEQ && k == EN_ALGO)   /* the length: the steps after it kept, as they were */
        ui.redraw = 1;
    if (ui.page == PG_FX && k == EN_K3) {   /* the mixer's switch: up, NOISE to RING to EXT */
        ui.mix_src = (uint8_t)clamp((int32_t)ui.mix_src + e, 0, NMS - 1);
        return 1;
    }
    if (ui.page == PG_LFO1 && k == EN_ALGO) {   /* the Delay/Speed switch: up Delay, down Speed */
        ui.lfo_delay = e < 0;
        return 1;
    }
    if (ui.page == PG_LFO2 && k == EN_SELECT) {   /* the mods' LFO */
        ui.lfo_sel = (uint8_t)clamp((int32_t)ui.lfo_sel + e, 0, 1);
        return 1;
    }
    if (env_page() && k == EN_SELECT) {      /* Env Select, on each of the ENV group's pages: Amp, Mod, Amp+Mod */
        ui.env_sel = (uint8_t)clamp((int32_t)ui.env_sel + e, 0, 2);
        return 1;
    }
    if (env_page() && ui.env_sel == 2u && q->name) {   /* Amp+Mod: the mod envelope's to the amp's, both */
        int32_t v = param_get(q, &patch) + e;
        param_put(q, &patch, v);
        param_put(&env_mod_p()[k], &patch, v);
        org_set(q);
        set_dirty = 1;
        return 1;
    }
    if (ui.page == PG_TUNE && k <= EN_PRESET) {   /* the FILTERS' Type, Slope (12 left, 24 right), Shape (LP, BP, HP) */
        uint32_t f = patch.filter, acid = f == FLT_ACID;
        if (k == EN_SELECT && (e > 0) != acid) {
            if (!acid)
                ui.flt_classic = (uint8_t)f;
            f = acid ? ui.flt_classic : FLT_ACID;
        } else if (k != EN_SELECT && !acid) {   /* (Acid: one low pass, its switches out) */
            uint32_t shape = f / 2u, d24 = !(f & 1u);
            if (k == EN_ALGO)
                d24 = e > 0;
            else
                shape = (uint32_t)clamp((int32_t)shape + e, 0, 2);
            f = shape * 2u + !d24;
        }
        patch.filter = (uint8_t)f;
        set_dirty = 1;
        return 1;
    }
    if (osc_page() && k == osc_sel_k()) {   /* Osc Select: oscillator 1, 2 */
        ui.osc_sel = (uint8_t)clamp((int32_t)ui.osc_sel + e, 0, 1);
        return 1;
    }
    if (ui.page == PG_MIX && k == EN_PRESET) {   /* the pulse width's switch: left to right, Mod Env, Manual, LFO 2 */
        static const uint8_t AT[NPW] = {PW_MENV, PW_MANUAL, PW_LFO2};
        ui.pw_src = AT[clamp((int32_t)PW_POS[ui.pw_src] + e, 0, NPW - 1)];
        return 1;
    }
    if (q->names == WAVE_NAME) {             /* an oscillator's Waveform: along the panel's LEDs (WAVE_SHOWN), not by
                                              * its number */
        uint32_t i = 0;
        while (i < NWAVES - 1u && WAVE_SHOWN[i] != (uint32_t)param_get(q, &patch))
            i++;
        param_put(q, &patch, WAVE_SHOWN[clamp((int32_t)i + e, 0, NWAVES - 1)]);
        org_set(q);
        set_dirty = 1;
        return 1;
    }
    if (!q->name)
        return 0;
    if ((ui.page == PG_GMIDI || ui.page == PG_GCC) && k == EN_K4) {   /* (the organ's: turned as its channel, stored
                                              * swapped, o_ch) */
        uint8_t *c = ui.page == PG_GCC ? &set.b3_cc_chan : &set.b3_chan;
        *c = (uint8_t)o_ch((uint32_t)clamp((int32_t)o_ch(*c) + e, CH_OFF, CH_ALL));
        return 1;
    }
    if (ui.page == PG_GMIDI && k == EN_ALGO) {   /* (the organ's lower manual's, stored swapped: l_ch) */
        set.b3_lchan = (uint8_t)l_ch((uint32_t)clamp((int32_t)l_ch(set.b3_lchan) + e, CH_OFF, CH_ALL));
        return 1;
    }
    param_put(q, page_rec(ui.page), param_get(q, page_rec(ui.page)) + e);
    if (ui.page < PG_GMIDI) {                /* (the GLO pages' keep themselves: glo_keep) */
        org_set(q);
        set_dirty = 1;
    }
    if (ui.page == PG_SEQ && k == EN_ALGO)   /* (the length: into the one picked too) */
        seq_changed();
    if (ui.page == PG_GCONN && k == EN_K2)   /* Bluetooth: at once */
        plat_ble_enable(!set.ble_off);
    if (ui.page == PG_GCONN && k == EN_K1)   /* the USB host: at once (the computer gone meanwhile) */
        plat_usb_host(set.usb_host);
    return 1;
}
static const char *knob_name(uint32_t k)
{
    if (ui.page == PG_NAME)
        return k == EN_K1 ? "CURSOR" : k == EN_K2 ? "LETTER" : k == EN_K3 ? "CLEAR" : 0;
    if (ui.page == PG_SEQ && (k == EN_PRESET || k == EN_K1 || k == EN_K2))
        return k == EN_PRESET ? "STEP" : k == EN_K1 ? "NOTE" : "LEGATO";
    if (ui.page == PG_ARP && (k == EN_PRESET || k == EN_ALGO))
        return k == EN_PRESET ? (seq_rec ? "LEGATO" : "ARP") : seq_rec ? "REST" : "LATCH";
    if (ui.page == PG_ARP && k == EN_K4 && patch.arp_mode >= ARP_PLAY)   /* (the switch: the sequence in REC, PLAY) */
        return "SEQ";
    if (DRUM_PAGE(ui.page)) {
        static const char *const N[NE] = {[EN_K1] = "METRONOME", "MASTER", "VOLUME", "TUNING"};
        if (ui.page == PG_DMOD && (k == EN_K3 || k == EN_K4))
            return k == EN_K3 ? "SWING LOCK" : "TRANSPORT";
        k = dt_kmap(k);
        if (k == EN_SELECT)
            return "TEMPO";
        if (ui.dt_fn >= DTF_BPAT && ui.dt_fn != DTF_BVOL && ui.dt_fn != DTF_BTEMPO && (k == EN_PRESET || ui.dt_fn == DTF_BPAT))
            return k == EN_PRESET ? "STEP" : "PATTERN";
        return k == EN_PRESET ? (ui.dt_fn >= DTF_SONG ? "SONG" : ui.dt_fn == DTF_PAT || ui.dt_fn == DTF_REC ? "PATTERN" : "VALUE")
               : k == EN_ALGO ? "VALUE" : N[k];
    }
    if (k == EN_PRESET && (PATCH_PAGE(ui.page) || ui.page == PG_GRND))
        return ui.page == PG_GRND ? "SEED" : "PATCH";
    if (ui.page == PG_FX && k == EN_K3)
        return "SOURCE";
    if (ui.page == PG_MIX && k == EN_PRESET)
        return "PW SOURCE";
    if (osc_page() && k == osc_sel_k())
        return "OSC SELECT";
    if (env_page() && k == EN_SELECT)
        return "ENV SELECT";
    if (ui.page == PG_LFO1 && k == EN_ALGO)
        return "DELAY/SPEED";
    if (ui.page == PG_LFO2 && k == EN_SELECT)
        return "LFO";
    if (ui.page == PG_TUNE && k <= EN_PRESET)
        return k == EN_SELECT ? "TYPE" : k == EN_ALGO ? "SLOPE" : "SHAPE";
    return knob_param(k)->name;
}
static const char *knob_title(uint32_t k)    /* over the header: the whole name (the OSCILLATORS': which, "OSC 2 FINE") */
{
    static char w[32];
    const char *t = knob_name(k) == PARAMS[ui.page][k].name ? TITLE[ui.page][k] : 0;
    if (DRUM_PAGE(ui.page))
        return knob_name(k);
    if ((ui.page == PG_LFO1 && (k == EN_K2 || k == EN_K3)) || (ui.page == PG_LFO2 && k != EN_SELECT && knob_param(k)->name)) {
        static const char *const WHAT[NE] = {[EN_K1] = "KEYSYNC", [EN_K2] = "SPEED/SYNC", [EN_K3] = "SLEW"};
        uint32_t i = ui.page == PG_LFO1 ? k - EN_K2 : ui.lfo_sel;   /* "LFO 2 DELAY", "LFO 1 SYNC", "LFO 1 SLEW" */
        w[0] = 0;
        text_cat(w, i ? "LFO 2 " : "LFO 1 ");
        text_cat(w, ui.page == PG_LFO2 ? WHAT[k] : ui.lfo_delay ? "DELAY" : patch.lfo_sync[i] ? "SYNC" : "SPEED");
        return w;
    }
    if (env_page() && k != EN_SELECT && knob_param(k)->name) {   /* "AMP ENV ATTACK", "MOD ENV TRIGGERING",
                                                                    * "AMP+MOD ENV RETRIGGER COUNT" */
        static const char *const WHAT[3][NE] = {
            {[EN_K1] = "ATTACK", [EN_K2] = "DECAY", [EN_K3] = "SUSTAIN", [EN_K4] = "RELEASE"},
            {[EN_K4] = "TRIGGERING"},
            {[EN_K1] = "VELOCITY", [EN_K2] = "RETRIGGER", [EN_K3] = "RETRIGGER COUNT", [EN_K4] = "FIXED SUSTAIN"}};
        w[0] = 0;
        text_cat(w, ui.env_sel == 1u ? "MOD ENV " : ui.env_sel ? "AMP+MOD ENV " : "AMP ENV ");
        text_cat(w, WHAT[ui.page == PG_AENV ? 0 : ui.page == PG_MENV ? 1 : 2][k]);
        return w;
    }
    if (ui.page == PG_OSC && k != EN_PRESET)
        t = TITLE[PG_OSC][k];
    else if (ui.page == PG_MIX && k == EN_K4)
        t = PW_SRC_NAME[ui.pw_src];
    else
        return t ? t : knob_name(k);
    w[0] = 0;                                /* "OSC 2 COARSE", "OSC 1 PW MOD ENV" */
    text_cat(w, ui.osc_sel ? "OSC 2 " : "OSC 1 ");
    if (ui.page == PG_MIX)
        text_cat(w, "PW ");
    text_cat(w, t);
    return w;
}
/* the tempo ARP's TEMPO shows: MIDI clock's, measured, while it leads (0: not yet, or lost), else the patch's */
static int32_t arp_tempo(void)
{
    return !ext_clock() ? (dq.run || ui.drum ? (int32_t)dt.tempo : (int32_t)patch.tempo) : eng.ext_age < EXT_HOLD ? (int32_t)eng.ext_shown : 0;
}
static void dt_digits(char *l, char *r);
static int dt_knobs_split(void)              /* PRESET the left display, ALGO the right (the rest: both the one display) */
{
    const uint32_t f = ui.dt_fn;
    return f == DTF_TIME || f == DTF_BPAT || f >= DTF_BINS;
}
static void mx_pan_text(uint32_t v, char *t);
static void knob_text(uint32_t k, char *t)
{
    const param_t *q;
    if (ui.page == PG_STAPE && k == EN_K1) {   /* (the echo's pan: L64 .. C .. R63, as MIX MODS') */
        mx_pan_text(set.mix_pan[MX_ECHO], t);
        return;
    }
    if ((MIX_PAGE(ui.page) || ui.page == PG_SSEND) && mix_val_text(k, t))   /* (their knobs: knob_turn's own) */
        return;
    if ((ui.page == PG_GMIDI || ui.page == PG_GCC) && k == EN_K4) {   /* (the organ's channel, stored swapped) */
        t[0] = 0;
        text_cat(t, CHAN_NAME[o_ch(ui.page == PG_GCC ? set.b3_cc_chan : set.b3_chan)]);
        return;
    }
    if (ui.page == PG_GMIDI && k == EN_ALGO) {
        t[0] = 0;
        text_cat(t, CHAN_NAME[l_ch(set.b3_lchan)]);
        return;
    }
    if (ui.page == PG_GCLK && k == EN_K2) {  /* (the tempo, as on ARP) */
        ui.page = PG_ARP;
        knob_text(EN_K1, t);
        ui.page = PG_GCLK;
        return;
    }
    if ((ui.page == PG_RSEL || ui.page == PG_RVIEW) && (k == EN_PRESET || k == EN_ALGO)) {   /* (the cursor's toggle,
                                              * on or off) */
        t[0] = 0;
        text_cat(t, rt_on(rt_cur()) ? "ON" : "OFF");
        return;
    }
    if ((ui.page == PG_SHOME || ui.page == PG_SIN || ui.page == PG_SECHO) && k == EN_SELECT) {   /* (the echo's own
                                              * volume, upside down) */
        int_text(127u - set.se_vol_off, t);
        return;
    }
    if ((ui.page == PG_RSEL || ui.page == PG_RVIEW) && (k == EN_SELECT || k == EN_K4)) {   /* (VOL: the RMI's volume,
                                              * rvol_off upside down) */
        int_text(127u - set.rvol_off, t);
        return;
    }
    if (ui.page == PG_PATCH && k == EN_SELECT) {   /* (the MASTER's Volume: the bass's own, bvol_off upside down; no
                                              * PARAMS entry, so knob_param has nothing to show) */
        int_text(127u - set.bvol_off, t);
        return;
    }
    if (ui.page == PG_NAME) {                /* (the cursor's place, its letter) */
        t[0] = 0;
        if (k == EN_K1)
            int_text(ui.name_at + 1u, t);
        else if (k == EN_K2)
            t[0] = name_cur()[ui.name_at] > ' ' ? name_cur()[ui.name_at] : '_', t[1] = 0;
        return;
    }
    q = knob_param(k);
    int32_t v;
    t[0] = 0;
    if (DRUM_PAGE(ui.page)) {                /* (two digits, as its displays show them; the volumes 0..127) */
        if (ui.page == PG_DMOD && (k == EN_K3 || k == EN_K4)) {
            text_cat(t, OFF_ON[k == EN_K3 ? set.dswing_lock != 0u : !set.dtrans_off]);
            return;
        }
        const uint32_t m = dt_kmap(k);
        v = m == EN_SELECT ? arp_tempo() : m == EN_K1 ? dt.metro : m == EN_K2 ? dt.master : k == EN_K3 ? dt.vol[ui.dt_sel] : k == EN_K4 ? dt.tune[ui.dt_sel] : -1;
        if (v >= 0 && k >= EN_K3) {
            t[0] = (char)('0' + v / 10);
            t[1] = (char)('0' + v % 10);
            t[2] = 0;
        } else if (v >= 0)
            int_text(v, t);
        else if (k == EN_PRESET || k == EN_ALGO) {   /* (as the displays have it) */
            char l[3], r[3];
            dt_digits(l, r);
            if (dt_knobs_split() && ui.dt_show != DTS_TEMPO) {   /* (its own display's) */
                text_cat(t, k == EN_PRESET ? l : r);
                return;
            }
            if (l[0] != ' ' || l[1] != ' ')
                text_cat(t, l);
            text_cat(t, r);
        }
        return;
    }
    if (ui.page == PG_ARP && (k == EN_PRESET || k == EN_ALGO)) {   /* the buttons: what they set (recording, its step) */
        text_cat(t, seq_rec ? (k == EN_PRESET ? "LEGATO" : "REST") : OFF_ON[k == EN_PRESET ? patch.arp_on : patch.latch]);
        return;
    }
    if (ui.page == PG_ARP && k == EN_K1 && (ext_clock() || dq.run)) {   /* MIDI clock's tempo (dashes until it is measured) */
        if (arp_tempo())
            int_text(arp_tempo(), t);
        else
            text_cat(t, "---");
        return;
    }
    if (ui.page == PG_FX && k == EN_K3) {   /* the switch */
        text_cat(t, MIX_SRC[ui.mix_src].name);
        return;
    }
    if (ui.page == PG_MIX && k == EN_PRESET) {
        text_cat(t, PW_SRC_NAME[ui.pw_src]);
        return;
    }
    if (osc_page() && k == osc_sel_k()) {
        text_cat(t, ui.osc_sel ? "2" : "1");
        return;
    }
    if (ui.page == PG_LFO1 && k == EN_ALGO) {
        text_cat(t, ui.lfo_delay ? "DELAY" : "SPEED");
        return;
    }
    if (ui.page == PG_LFO2 && k == EN_SELECT) {
        text_cat(t, ui.lfo_sel ? "LFO 2" : "LFO 1");
        return;
    }
    if (q->off == PF(lfo[0].rate) || q->off == PF(lfo[1].rate)) {   /* a speed in Hz: "7.9 HZ", "190 HZ" */
        uint32_t c = (uint32_t)(lfo_hz((uint32_t)param_get(q, &patch)) * 10.0f + 0.5f);
        int_text((int32_t)(c / 10u), t);
        if (c < 1000u) {
            char d[4] = {'.', (char)('0' + c % 10u), 0};
            text_cat(t, d);
        }
        text_cat(t, " HZ");
        return;
    }
    if (env_page() && k == EN_SELECT) {
        text_cat(t, ui.env_sel == 1u ? "MOD ENV" : ui.env_sel ? "AMP+MOD ENV" : "AMP ENV");
        return;
    }
    if (ui.page == PG_TUNE && k <= EN_PRESET) {   /* (Acid: its slope and shape fixed) */
        static const char *const SH[3] = {"LP", "BP", "HP"};
        uint32_t f = patch.filter;
        text_cat(t, k == EN_SELECT ? (f == FLT_ACID ? "ACID" : "CLASSIC") : f == FLT_ACID ? "-"
                    : k == EN_ALGO ? (f & 1u ? "12 DB" : "24 DB") : SH[f / 2u]);
        return;
    }
    if (PATCH_PAGE(ui.page) && k == EN_PRESET) {
        slot_text(t);
        return;
    }
    if (ui.page == PG_GRND && k == EN_PRESET) {
        seed_slot_text(t);
        return;
    }
    if (ui.page == PG_SEQ && k == EN_PRESET) {
        int_text((int32_t)cursor() + 1, t);
        return;
    }
    if (ui.page == PG_SEQ && (k == EN_K1 || k == EN_K2)) {
        if (!patch.sq.len)
            text_cat(t, "EMPTY");
        else if (k == EN_K1)
            step_text(patch.sq.step[cursor()], t);
        else
            text_cat(t, OFF_ON[seq_leg(&patch.sq, cursor())]);
        return;
    }
    if (ui.page == PG_GDISP && k == EN_K2) {
        text_cat(t, POP_NAME[pop_d()]);
        return;
    }
    if (ui.page == PG_GMO && k == EN_PRESET) {   /* (CLEAR: what it clears) */
        text_cat(t, MO_FOR_NAME[mom.mfor]);
        return;
    }
    if (!q->name)
        return;
    v = param_get(q, page_rec(ui.page));
    if (q->names) {
        text_cat(t, q->names[v]);
        return;
    }
    if (q->lo < 0 && v > 0)
        *t++ = '+';
    int_text(v, t);
}

#define POP_ALWAYS 0xFFFFFFFFu
static uint32_t pop_until(void)              /* a pop-up shown now: until (0: none; POP_ALWAYS: until what ends it) */
{
    static const uint16_t MS[NPOP] = {0, 1500, 2000, 3000, 0};
    const uint32_t d = pop_d();
    return d == NPOP - 1u ? POP_ALWAYS : d ? (plat_ms() + MS[d]) | 1u : 0u;
}
static void zoom_close_end(void)             /* (HOME's way back: over, a press or a knob's) */
{
    if (zoom.home == ZH_CLOSE) {
        zoom.home = ZH_NONE;
        zoom.z = 0;
        ui.redraw = 1;
    }
}
static void page_go(uint32_t g)
{
    char t[4];
    if (zoom.home && ui.page != PG_HOME)     /* (HOME's CC's page: HOME's views back) */
        zoom_views(zoom.sv);
    zoom.home = ZH_NONE;
    ui.page = (uint8_t)g;
    ui.redraw = 1;
    ui.map_until = pop_until();              /* (its controls' map for a moment: tags_draw) */
    ui.val_until = 0;
    slot_text(t);
    app_say(PAGE_NAME[g], g == PG_PATCH ? t : "");   /* (the MASTER its patch too; HOME as the other HOMEs, its name) */
}

/* SAVE, as a Bass Station II's: pressed on a bass page, the MASTER, its display blinking the slot it stores to (the
 * sound's own at first), and PRESET picks another without loading it; SAVE again stores the sound and its name there, and it's the sound's slot from then on.
 * Any other button lets it go (save_button, save_pick) */
static void save(void);
static void save_say(void)                  /* SAVE TO its slot, the bass's or the organ's */
{
    char t[8];
    slot_p_text(ui.save_to - 1u, t);
    app_say("SAVE TO", t);
    ui.msg_until = plat_ms() + 600000u;      /* (up till SAVE again, or another button) */
}
static void save_start(uint32_t who, uint32_t slot)   /* SAVE's first press: who's (1 the organ's), from its slot */
{
    ui.save_who = (uint8_t)who;
    ui.save_to = (uint8_t)(slot + 1u);
    save_say();
}
static void o_store(uint32_t s);
static void save_commit(void)                /* SAVE's second: into the slot picked */
{
    const uint32_t s = ui.save_to - 1u;
    ui.save_to = 0;
    if (ui.save_who)
        o_store(s);
    else {
        set.slot = (uint8_t)s;
        save();
    }
}
static void save_button(void)
{
    if (!ui.save_to) {
        if (ui.page != PG_PATCH)
            page_go(PG_PATCH);
        save_start(0, set.slot);
    } else
        save_commit();
}
static void save_pick(int32_t e)             /* PRESET turned while saving: the slot */
{
    ui.save_to = (uint8_t)(clamp((int32_t)ui.save_to - 1 + e, 0, (int32_t)(ui.save_who ? ONSLOT : NSLOTS) - 1) + 1);
    save_say();
}
static void name_trim(char *n)               /* (a name's spaces at the end left off) */
{
    uint32_t i;
    for (i = PNAME_N; i && n[i - 1u] <= ' '; i--)
        n[i - 1u] = 0;
}
static void save(void)                       /* the settings, and the sound into its slot */
{
    uint32_t i;
    BANK_P(set.slot) = patch;
    for (i = 0; i < MO_DVOL; i++)            /* (the knobs' own, under the motion loop's sweeps) */
        ((uint8_t *)&BANK_P(set.slot))[MO_BASS_AT[i]] = mo.hv[i];
    name_trim(cur_name);
    if (memcmp(names.n[set.slot], cur_name, PNAME_N)) {
        memcpy(names.n[set.slot], cur_name, PNAME_N);
        names_dirty = 1;
    }
    if (set_store() == 0 && bank_save(set.slot) == 0 && names_save() == 0) {
        char t[4];
        set_dirty = 0;
        slot_text(t);
        app_say("SAVED", t);
    } else {
        app_say("SAVE", "FAILED");
    }
}

/* the FM-1 silent a while: nothing sounding (no note, the amp envelope done), the sequencer stopped, the arp with
 * no notes; QUIET_MS of it. A flash write (a sector's erase) stops the audio for tens of ms: the keepers below write
 * only then, where the gap is not heard */
#define QUIET_MS 500u
static uint8_t hushed;                       /* quiet_step's: 1 when silent QUIET_MS */
static int played(void);
static int sounding(void)                    /* anything playing or ringing out (the room's tail and the Space Echo's,
                                              * its runaway as long as it rings) */
{
#if BS2_B3
    if (b3_on && b3_ringing())               /* (the organ's ring through its Leslie: not its rotors' wind, for ever) */
        return 1;
#endif
    return played() || fx_awake() || se_ringing();
}
static int played(void)                      /* anything playing (sounding's, but the room's and the echo's tails) */
{
    uint32_t i, drums = dq.run;              /* (the drums too: a write under them is a dropout; the RMI's notes) */
    for (i = 0; i < NDTCH; i++)
        drums |= dt.ch[i].drum != DT_NONE;
    for (i = 0; i < RMI_NV; i++)
        drums |= rmi.v[i].key != RMI_NK;
#if BS2_B3
    drums |= ui.okeys || b3_down();          /* (the organ's keys, the FM-1's and MIDI's) */
#endif
    return drums || ui.rkeys || eng.src != SRC_NONE || seq_auto || voice_note >= 0 || voice.amp.stage != ENV_IDLE;
}
static void quiet_step(void)                 /* the main loop's (input), before the keepers */
{
    static uint32_t loud_at;
    if (sounding()) {
        loud_at = plat_ms();
        hushed = 0;
    } else {
        hushed = plat_ms() - loud_at >= QUIET_MS;
    }
}
/* A flash write holds up the audio: the platform counts a missed deadline. In silence nothing is heard, so the count
 * shown leaves it out: what it shows is a dropout someone could hear. A write under sound still counts */
#define XR_QUIET_MS 200u
static uint32_t xr_base, xr_mark, xr_until;  /* the misses left out; the count they're from; till when (0: none now) */
static uint8_t backup_held;                  /* a backup streaming: nothing saved till it ends (app_backup_hold) */
static int store_save(uint32_t obj, const void *src, uint32_t len)
{
    int r;
    const int quiet = hushed;
    if (backup_held)                         /* (a SAVE pressed meanwhile: told it failed, nothing lost) */
        return -1;
    if (quiet && !xr_until)
        xr_mark = plat_xruns();              /* (those before it stay counted) */
    r = plat_store_save(obj, src, len);
    if (quiet)
        xr_until = (plat_ms() + XR_QUIET_MS) | 1u;
    return r;
}
/* The start's misses left out too: until XR_BOOT_MS after the panel's first frame (this one's first call), nothing
 * played. Every start showed "!1" with nothing played, at 5.4 s on the FM-1: as the 3.2 s splash ends and the panel
 * opens on the last patch */
#define XR_BOOT_MS 2000u
static uint32_t xruns_shown(void)            /* (each frame, by cpu_meter) */
{
    static uint32_t ui_at;                   /* (the panel's first frame: plat_ms, 0 before) */
    const uint32_t x = plat_xruns();
    if (!ui_at)
        ui_at = plat_ms() | 1u;
    if (plat_ms() - ui_at < XR_BOOT_MS && !played()) {
        xr_base = x;
        return 0;
    }
    if (xr_until) {
        if ((int32_t)(plat_ms() - xr_until) < 0) {
            xr_base += x - xr_mark;
            xr_mark = x;
        } else {
            xr_until = 0;
        }
    }
    return x - xr_base;
}

/* the sequence kept as it's made: its steps, which of the four, the gate, the tempo and the swing into the
 * slot's saved patch, SEQ_KEEP_MS after the last change (a run of steps or turns, one flash write) once the FM-1 is
 * quiet (a sequence edited as it plays: kept when it stops), and at once before PRESET leaves the slot; through
 * power-off without SAVE. The rest of the sound still waits for SAVE */
#define SEQ_KEEP_MS 2000u
typedef struct {
    seqmem_t sq;
    uint8_t arp_oct, gate, tempo, swing;
} seqkeep_t;
static void seq_of(const patch_t *p, seqkeep_t *k)
{
    k->sq = p->sq;
    k->arp_oct = p->arp_oct;
    k->gate = p->gate;
    k->tempo = p->tempo;
    k->swing = p->swing;
}
static int seq_same(const seqkeep_t *a, const seqkeep_t *b)
{
    const uint8_t *x = (const uint8_t *)a, *y = (const uint8_t *)b;
    uint32_t i;
    for (i = 0; i < sizeof *a; i++)
        if (x[i] != y[i])
            return 0;
    return 1;
}
static void seq_keep(int now)                /* the main loop's (input); NOW: at once (a slot change) */
{
    static seqkeep_t pend PLAT_POOL;         /* the sequence as last seen differing from the saved */
    static uint32_t pend_at;                 /* when it was (0: none waiting) */
    seqkeep_t cur, kept;
    patch_t *b = &BANK_P(set.slot);
    seq_of(&patch, &cur);
    seq_of(b, &kept);
    if (seq_same(&cur, &kept)) {
        pend_at = 0;
        return;
    }
    if (!pend_at || !seq_same(&cur, &pend)) {   /* a new change: the wait from now */
        pend = cur;
        pend_at = ms_stamp();
        if (!now)
            return;
    }
    if (!now && (plat_ms() - pend_at < SEQ_KEEP_MS || !hushed))
        return;
    b->sq = cur.sq;
    b->arp_oct = cur.arp_oct;
    b->gate = cur.gate;
    b->tempo = cur.tempo;
    b->swing = cur.swing;
    pend_at = 0;
    if (bank_save(set.slot) != 0)
        app_say("SEQ KEEP", "FAILED");
}

/* the GLO pages' settings kept as they're set: into the store's record (the octave and the slot as they were last
 * saved, SAVE's) GLO_KEEP_MS after the last change once the FM-1 is quiet, one flash write for a run of turns;
 * through power-off without SAVE, and without SAVE's writing the sound over its slot */
#define GLO_KEEP_MS 2000u
#define GLO_TAIL_MS 10000u                   /* (or so long after, nothing played: a tail that rings on, the Space Echo's
                                              * runaway, the organ's, even muted on MIX, holds it off no longer) */
static void glo_keep(void)                   /* the main loop's (input) */
{
    static settings_t pend PLAT_POOL;        /* the settings as last seen differing from the kept */
    static uint32_t pend_at;                 /* when it was (0: none waiting) */
    settings_t rec = set_kept;
    uint32_t i;
    for (i = GLO_FROM; i < sizeof set; i++)
        ((uint8_t *)&rec)[i] = ((const uint8_t *)&set)[i];
    mo_hand_set(&rec);
    if (same(&rec, &set_kept, sizeof rec)) {
        pend_at = 0;
        return;
    }
    if (!pend_at || !same(&rec, &pend, sizeof rec)) {   /* a new change: the wait from now */
        pend = rec;
        pend_at = ms_stamp();
        return;
    }
    if (plat_ms() - pend_at < GLO_KEEP_MS || (!hushed && (played() || plat_ms() - pend_at < GLO_TAIL_MS)))
        return;
    pend_at = 0;
    if (store_save(OBJ_SETTINGS, &rec, sizeof rec) == 0)
        set_kept = rec;
    else
        app_say("GLO KEEP", "FAILED");
}

/* Bass Station II patch dumps over USB. The sound's (the edit buffer's) loads into the sound (unsaved: SAVE keeps
 * it); a bank's (each "store into patch N", as a whole bank's .syx file is) into slot N, for N under NSLOTS, the
 * patches after them counted and left (a Bass Station II has 128). A bank's slots keep their own sequence, tempo and
 * gate; it is written to the store once, BANK_IN_MS after its last dump. The sound goes out as one, named by its
 * slot, from FX on the PATCH page or when a computer asks (F0 7D 42 53 32 01 F7); every slot as a bank's dumps from FX
 * on GLO DUMP or when asked (F0 7D 42 53 32 03 F7), a file that comes back into the same slots */
#define BANK_IN_MS 1000u
static uint8_t sx_out[BSX_LEN] PLAT_POOL;
#ifdef PLAT_HOST
static uint8_t sx_bank[NSLOTS][BSX_LEN];
#endif
static struct {
    uint32_t at;                             /* when the last bank dump came in */
    uint8_t n, skipped;                      /* the slots it wrote, the patches past them */
    uint8_t pages;                           /* the bank's pages it wrote into, a bit each */
} bank_in;
static void sysex_slot(uint32_t s, const patch_t *p, int32_t to, char *name)   /* one dump out, named by its slot;
                                                                             * TO: the sound's (-1) or a bank's */
{
    const char *n = s == set.slot ? cur_name : names.n[s];   /* (the playing slot's as it sounds) */
    char t[4];
    uint32_t i;
    name[0] = 0;
    for (i = 0; i < PNAME_N && n[i]; i++)
        name[i] = n[i];
    name[i] = 0;
    if (!i) {                                /* (no name: by its slot, short: a dump's holds 16) */
        text_cat(name, "Bass Smth 2 ");
        slot_n_text(s, t);
        text_cat(name, t);
    }
    bsx_export(p, name, to, sx_out);
    plat_sysex_send(sx_out, BSX_LEN);
#ifdef PLAT_HOST
    if (to >= 0 && (uint32_t)to < NSLOTS)    /* (the host's: a bank's dumps kept, for sysex_bank_out) */
        memcpy(sx_bank[to], sx_out, BSX_LEN);
#endif
}
static void sysex_send(void)
{
    char name[BSX_NAME_N + 1u];
    sysex_slot(set.slot, &patch, -1, name);
    app_say("SYSEX SENT", name);
}
static void sysex_dump_all(void)             /* GLO DUMP: every slot, a bank's dump each; the one playing as it sounds */
{
    char name[BSX_NAME_N + 1u];
    uint32_t s;
    for (s = 0; s < NSLOTS; s++)
        sysex_slot(s, s == set.slot ? &patch : &BANK_P(s), (int32_t)s, name);
    app_say("SYSEX SENT", "ALL 128");
}
static void bank_in_step(void)               /* the main loop's (input): a bank come in, written once it has ended */
{
    char t[24], v[12];
    uint32_t i;
    int bad = 0;
    if ((!bank_in.n && !bank_in.skipped) || plat_ms() - bank_in.at < BANK_IN_MS)
        return;
    int_text(bank_in.n, t);                  /* "32 IN, 96 LEFT", or "5 PATCHES" */
    text_cat(t, bank_in.skipped ? " IN, " : " PATCHES");
    if (bank_in.skipped) {
        int_text(bank_in.skipped, v);
        text_cat(t, v);
        text_cat(t, " LEFT");
    }
    for (i = 0; i < NBANKP && !bad; i++)    /* (each page a dump wrote) */
        if (bank_in.pages >> i & 1u)
            bad = bank_save(i * NPSLOT) != 0;
    if (!bad && names_save() == 0)
        app_say("BANK LOADED", t);
    else
        app_say("BANK LOAD", "FAILED");
    bank_in.n = bank_in.skipped = bank_in.pages = 0;
}
/* Backup and restore over USB (fm1-base's: device/backup.c, tools/fm1_backup.py, web/backup): everything saved. SAVE stays
 * the player's: a sound or drums changed and not saved aren't saved for it, so aren't in the backup (only what keeps itself:
 * the sequences, the GLO settings) */
int app_backup_playing(void)                 /* (a tail, an echo running away, plays on: a restore's flash writes only
                                              * cut it short); refused, what plays said on the screen */
{
    uint32_t i, dt_on = 0, rmi_on = 0;
    const char *what;
    if (!played())
        return 0;
    for (i = 0; i < NDTCH; i++)
        dt_on |= dt.ch[i].drum != DT_NONE;
    for (i = 0; i < RMI_NV; i++)
        rmi_on |= rmi.v[i].key != RMI_NK;
    what = dq.run ? "THE DRUMS RUN" : seq_auto ? "THE SEQ OR ARP RUNS" : dt_on ? "A DRUM RINGS" : rmi_on || ui.rkeys
           ? "THE PIANO PLAYS" : eng.src != SRC_NONE || voice_note >= 0 ? "A BASS NOTE PLAYS"
           : voice.amp.stage != ENV_IDLE ? "THE BASS RINGS" : "THE ORGAN PLAYS";
    app_say("STOP FIRST", what);
    return 1;
}
void app_backup_flush(void)
{
    settings_t rec = set_kept;
    uint32_t i;
    seq_keep(1);
    for (i = GLO_FROM; i < sizeof set; i++)
        ((uint8_t *)&rec)[i] = ((const uint8_t *)&set)[i];
    mo_hand_set(&rec);
    if (!same(&rec, &set_kept, sizeof rec) && store_save(OBJ_SETTINGS, &rec, sizeof rec) == 0)
        set_kept = rec;
}
void app_backup_hold(int on) { backup_held = clk_hold = (uint8_t)on; }
int app_update_begin(void)                   /* (APP_UPDATE_BEGIN: an install or update begins) */
{
    clk_hold = 1;
    return 0;
}
void app_backup_restored(void)               /* as at power-on: HOME, on the synth */
{
    app_init();
    ui.drum = ui.rmi = ui.b3 = ui.se = 0;
    zoom.home = ZH_NONE;
    zoom.z = 0;
    set_dirty = 0;
    dq.dirty = 0;
    ui.redraw = 1;
}
int app_sysex(const uint8_t *p, uint32_t n)  /* main loop: 1 = this app's */
{
    static const uint8_t ASK[5] = {0x7D, 0x42, 0x53, 0x32, 0x01};   /* 7D (non-commercial) "BS2", 1: send the sound */
    char name[BSX_NAME_N + 1u], t[24];
    int32_t to = -1;
    patch_t q = patch;
    uint32_t i;
    if (rnd_sysex(p, n))                     /* the RND Synth's */
        return 1;
    for (i = 0; i < 4u && i < n && p[i] == ASK[i]; i++)
        ;
    if (i == 4u && n == 5u && p[4] >= 0x01u && p[4] <= 0x03u) {   /* 2: the seed shown (bs2_rnd.c); 3: every slot */
        if (p[4] == 0x01u)
            sysex_send();
        else if (p[4] == 0x02u)
            rnd_send();
        else
            sysex_dump_all();
        return 1;
    }
    to = bsx_slot(p, n);
    if (to >= (int32_t)NSLOTS) {             /* a bank's patch past the FM-1's slots: counted, left */
        if (!bsx_import(p, n, &q, name))
            return 0;
        bank_in.skipped++;
        bank_in.at = plat_ms();
        return 1;
    }
    if (to >= 0)
        q = BANK_P(to);                      /* (the slot's own sequence, tempo, gate kept) */
    if (!bsx_import(p, n, &q, name))
        return 0;
    patch_sane(&q);                          /* each field held to its control's range */
    if (to < 0) {
        patch = q;
        name_put(cur_name, name);
        set_dirty = 1;
        ui.redraw = 1;
        app_say("SYSEX LOADED", name);
        return 1;
    }
    BANK_P(to) = q;
    name_set((uint32_t)to, name);
    bank_in.pages |= (uint8_t)(1u << ((uint32_t)to / NPSLOT));
    if ((uint32_t)to == set.slot) {          /* (the slot playing: its new sound now; else no redraw, a dump's time) */
        patch = q;
        memcpy(cur_name, names.n[to], PNAME_N);
        ui.redraw = 1;
    }
    bank_in.n++;
    bank_in.at = plat_ms();
    if (bank_in.n == 1u) {                   /* (said once: a word and a redraw each would cost the dumps after it
                                              * their place in the platform's one-frame queue) */
        t[0] = 0;
        text_cat(t, "BANK IN P");
        slot_n_text((uint32_t)to, t + 9);
        app_say(t, name);
    }
    return 1;
}

static uint32_t vel_curve(uint32_t v)        /* GLO KEYS' VELOCITY: a key's 1..127, softer (more for less) or harder; OFF
                                              * every key at 100 */
{
    if (set.vcurve == VC_OFF)
        return 100u;
    if (set.vcurve == VC_SOFT)
        return (uint32_t)(fm_sqrtf((float)v * 127.0f) + 0.5f);
    if (set.vcurve == VC_HARD)
        return v * v / 127u ? v * v / 127u : 1u;
    return v;
}
static void key_send(uint32_t st, uint32_t note, uint32_t v, uint32_t ch)   /* a key's message on channel ch */
{
    if (ch)
        plat_midi_send(st >> 4 | (st | (ch - 1u)) << 8 | note << 16 | v << 24, TO_USB | TO_BLE);   /* BLE: if built
                                                                                                * with it */
}

/* the notes held now (the keys' and MIDI in's, eng.down) as the keys that play them at this octave, so a note stuck on
 * (its note-off lost) is found and let go by pressing its key; *below, *above: one held under or over the keys */
static uint32_t notes_lit(const volatile uint32_t *dn, uint32_t *below, uint32_t *above)   /* the notes held in dn on
                                              * the keys, a bit each; some under them, some over */
{
    int32_t lo = 53 + 12 * set.octave, n;
    uint32_t m = 0;
    *below = *above = 0;
    for (n = 0; n < 128; n++)
        if (dn[n >> 5] >> (n & 31) & 1u) {
            if (n < lo)
                *below = 1;
            else if (n >= lo + (int32_t)NKEYS)
                *above = 1;
            else
                m |= 1u << (n - lo);
        }
    return m;
}

/* ARP, SEQ, GLO and REC: tapped, their page (REC: recording on or off, on GLO MIDI a Bluetooth device); held HOLD_MS,
 * a mode (ARP or SEQ: AFX on or off; GLO: the RND pages, held again the GLOBAL ones; EDIT: a random sound). The hold
 * acts while still held, its release then nothing */
#define HOLD_MS 1000u
/* HOME's K2: the ARP's Rhythm; K3 and K4: the FILTERS' Resonance and Frequency; from HOME and on its way to that page
 * and back: Knob Zoom's dive, as for the knob's CC (zoom_cc_in); no zoom (KNOB ZOOM OFF): HOME's own knob moves. The
 * drums' HOME: K3 and K4, the selected drum's Volume and Tuning, the dive to its Channel page (zoom_dt_cc); no zoom: as
 * on their other pages */
#define HOME_KNOB_PAGE(p) ((p) == EN_SELECT ? PG_PATCH : (p) == EN_K1 || (p) == EN_K2 ? PG_ARP : PG_TUNE)
#define MX_DIVE_PG(p) ((p) >= EN_K1 ? PG_MCH : PG_MMAS)   /* MIX HOME's knob p: its close-up (ALGO's slot the FM-1's
                                              * own volume knob's: mx_master_watch) */
#define SE_DIVE_PG(p) ((p) == EN_PRESET || (p) == EN_ALGO ? PG_SIN : PG_SECHO)   /* ECHO HOME's knob p: its close-up */
static int home_knob(uint32_t p)
{
    if (ui.mix)                              /* MIX HOME: K1-K4 MIX CHANNELS' (the same encoders there), SELECT MIX MASTER's */
        return (p >= EN_K1 || p == EN_PRESET || p == EN_ALGO)
               && (ui.page == PG_MHOME || (zoom.home && zoom.hp == PG_MHOME && zoom.g == MX_DIVE_PG(p) && zoom.ke == p));
    if (ui.b3)                               /* ORGAN HOME: its seven drawbars, DRAWBARS' (the same encoders there) */
        return p != EN_PRESET && p != EN_SELECT   /* (PRESET the preset, SELECT the volume: on HOME itself) */
               && (ui.page == PG_OHOME || (zoom.home && zoom.hp == PG_OHOME && zoom.g == PG_OBARS && zoom.ke == p));
    if (ui.se)                               /* ECHO HOME: PRESET and ALGO INPUT's MODE and INSTRUMENT VOLUME, K1-K4
                                              * PANEL's (the same encoders there); SELECT its own volume, here */
        return (p >= EN_K1 || p == EN_PRESET || p == EN_ALGO)
               && (ui.page == PG_SHOME || (zoom.home && zoom.hp == PG_SHOME && zoom.g == SE_DIVE_PG(p) && zoom.ke == p));
    if (ui.rmi)                              /* RMI HOME: PRESET, SELECT and K1-K3 RMI PANEL's (the voice, VOL, BASS,
                                              * ORGAN MODE, ACCENTER) */
        return (p == EN_SELECT || p == EN_PRESET || p == EN_ALGO || p >= EN_K1)
               && (ui.page == PG_RHOME || ui.page == PG_RVIEW || (zoom.home && (zoom.hp == PG_RHOME || zoom.hp == PG_RVIEW)
                                                                    && zoom.g == PG_RSEL && zoom.ke == p));
    if (ui.drum)                             /* (K1 the tempo: in on the displays, the SEQ page's; K3 and K4 the drum's
                                              * Channel page) */
        return (p == EN_K1 || p == EN_K3 || p == EN_K4) && !set.zoom_off
               && (ui.page == PG_DHOME || (zoom.home && zoom.hp == PG_DHOME && zoom.ke == p
                                           && (p == EN_K1 ? zoom.g == PG_DPAT : DCH_PAGE(zoom.g))));
    if (p == EN_PRESET || p == EN_ALGO)
        return 0;
    return ui.page == PG_HOME
           || (zoom.home && zoom.hp == PG_HOME && zoom.g == HOME_KNOB_PAGE(p) && zoom.ke == p);
}
static void home_knob_turn(uint32_t p, int32_t e)
{
    const uint8_t pg = ui.page;
    char t[12];
    if (ui.b3) {                             /* (DRAWBARS', in on it: said as it turns, o_turn) */
        ui.oview = 0;
        ui.page = PG_OBARS;
        (void)knob_turn(p, e);
        ui.page = pg;
        if (!set.zoom_off)
            zoom_organ(p);
        ui.redraw = 1;
        return;
    }
    if (ui.mix) {                            /* (MIX CHANNELS' LEVEL or MIX MASTER's, in on it: said as it turns, mix_knob) */
        if (p >= EN_K1)
            ui.mview = 0;                    /* (MC_VOL) */
        ui.page = (uint8_t)MX_DIVE_PG(p);
        (void)knob_turn(p, e);
        ui.page = pg;
        if (!set.zoom_off)
            zoom_mix(p);
        ui.redraw = 1;
        return;
    }
    if (ui.se) {                             /* (its close-up's, in on it) */
        ui.page = (uint8_t)SE_DIVE_PG(p);
        if (knob_turn(p, e)) {
            knob_text(p, t);
            app_say(knob_title(p), t);
        }
        ui.page = pg;
        if (!set.zoom_off)
            zoom_se(p);
        ui.redraw = 1;
        return;
    }
    if (ui.rmi) {                            /* (RMI PANEL's, in on it) */
        ui.page = PG_RSEL;
        if (knob_turn(p, e)) {
            knob_text(p, t);
            app_say(knob_title(p), t);
        }
        ui.page = pg;
        if (!set.zoom_off)
            zoom_rmi(p);
        ui.redraw = 1;
        return;
    }
    if (!ui.drum)
        ui.page = HOME_KNOB_PAGE(p);
    if (!ui.drum && p == EN_SELECT) {        /* the bass's volume (said as it turns): in on the MASTER's Volume */
        knob_turn(p, e);
        ui.page = pg;
        if (!set.zoom_off)
            zoom_cc_in(&PARAMS[PG_PATCH][EN_SELECT]);
        ui.redraw = 1;
        return;
    }
    knob_turn(p, e);
    knob_text(p, t);
    app_say(knob_title(p), t);
    ui.page = pg;
    if (ui.drum && p == EN_K1)
        zoom_dt_tempo();
    else if (ui.drum)
        zoom_dt_cc((p == EN_K3 ? DT_CC_VOL : DT_CC_TUNE) + ui.dt_sel);
    else if (!set.zoom_off)
        zoom_cc_in(&PARAMS[HOME_KNOB_PAGE(p)][p]);
    ui.redraw = 1;
}

/* Hints: a few words on what a control does, under its value as it turns (a button's at the panel's
 * foot as it's pressed) */
static const char *const HINT[NPAGES][NE] = {
    [PG_OSC] = {"Octave range", "Waveform", "Osc 1 or 2", "Pitch, semitones", "Pitch, cents", "Envelope to pitch",
                "Vibrato depth"},
    [PG_MIX] = {"Sync osc 2 to 1", "Osc 1 or 2", "What K4 sets"},
    [PG_MENV] = {"Which envelope", [EN_K4] = "How notes restart it"},
    [PG_AENV] = {"Which envelope", [EN_K1] = "Fade-in time", "Fall time", "Held level", "Fade-out time"},
    [PG_EMOD] = {"Which envelope", [EN_K1] = "Touch response", "Loop the envelope", "How many loops", "Drum-style hold"},
    [PG_LFO1] = {"Glide time", "Speed or delay", [EN_K1] = "LFO 1 shape", "LFO 1 speed", "LFO 2 speed", "LFO 2 shape"},
    [PG_LFO2] = {"Which LFO", [EN_K1] = "Restart each note", "Follow the tempo", "Smooth its edges"},
    [PG_PATCH] = {[EN_SELECT] = "Bass volume", [EN_PRESET] = "Pick a patch"},
    [PG_HOME] = {[EN_SELECT] = "Bass volume", [EN_PRESET] = "Pick a patch", [EN_K1] = "Speed, BPM", "Rhythm pattern",
                 "Filter resonance", "Filter cutoff"},
    [PG_ARP] = {[EN_ALGO] = "Hold the notes", "Arp on or off", "Speed, BPM", "Rhythm pattern", "Note order",
                "Octave span"},
    [PG_AMOD] = {[EN_K1] = "Restart every 2 bars", "Swing feel"},
    [PG_SEQ] = {"Pick a sequence", "Steps played", "Step to edit", "Step's note", "Tie to next step", "Note length",
                "Rhythm pattern"},
    [PG_FX] = {"Sub octave", "Sub waveform", "Sub level", "Osc 1 level", "Osc 2 level", "What K4 sets"},
    [PG_TUNE] = {"Classic or Acid", "12 or 24 dB slope", "Low, band, high pass", "Filter drive", "Envelope to cutoff",
                 "Filter resonance", "Filter cutoff"},
    [PG_FMOD] = {[EN_K1] = "LFO 2 to cutoff"},
    [PG_EFX] = {[EN_K1] = "Distortion amount", "Osc 2 to cutoff"},
    [PG_XMOD] = {[EN_K1] = "Cutoff follows keys", "Level limiter"},
    [PG_ATOUCH] = {[EN_K1] = "Pressure to cutoff", "Pressure: LFO 1 vibrato", "Pressure: LFO 2 faster",
                   "Piano/organ keys press bass"},
    [PG_WHEELS] = {[EN_PRESET] = "Bend range, semitones", [EN_K1] = "Mod wheel to cutoff", "Mod wheel: LFO 1 vibrato",
                   "Mod wheel: LFO 2 to cutoff", "Mod wheel to osc 2 pitch"},
    [PG_GMIDI] = {[EN_K1] = "Bass note channel", "Drums' note channel", "Piano's note channel", "Organ upper's channel",
                  [EN_ALGO] = "Organ's lower manual's channel"},
    [PG_GCC] = {[EN_K1] = "Bass CC channel", "Drums' CC channel", "Piano's CC channel", "Organ's CC channel"},
    [PG_GCONN] = {[EN_PRESET] = "Bluetooth distance turns it", [EN_K1] = "A USB MIDI device, no computer",
                  "Bluetooth MIDI", "Pressure out as MIDI"},
    [PG_GCLK] = {[EN_K2] = "Speed, BPM", [EN_K3] = "Send MIDI clock", "Clock to follow"},
    [PG_GAUD] = {[EN_K1] = "396 MHz from the next start", "The speaker's sound, or off", "Master tune"},
    [PG_GCTL] = {[EN_K1] = "Touch curve", "Knob speed-up", "Keys play the synth", "Notes piano to bass, or back"},
    [PG_NAME] = {[EN_K1] = "Which letter", "Change it", "Clear to the end"},
    [PG_RVIEW] = {"Piano's volume", "This toggle on or off", "Along the toggles", [EN_K1] = "Bass boost",
                  "No decay, as an organ", "A sharper attack", "Piano's volume"},
    [PG_RSEL] = {"Piano's volume", "This toggle on or off", "Along the toggles", [EN_K1] = "Bass boost", "No decay, as an organ",
                 "A sharper attack", "Piano's volume"},
    [PG_SHOME] = {[EN_SELECT] = "Echo's own volume", "Drive into the tape", "Heads and spring", [EN_K1] = "Tape speed: delay", "Repeats, feedback", "Echo level",
                  "Spring level"},
    [PG_SIN] = {[EN_SELECT] = "Echo's own volume", "Drive into the tape", "Heads and spring"},
    [PG_SECHO] = {[EN_SELECT] = "Echo's own volume", "Echo's highs", "Echo's lows", "Tape speed: delay", "Repeats, feedback",
                  "Echo level", "Spring level"},
    [PG_SVOICE] = {"Loop gain: runaway point", "Feedback with 2-3 heads", "Tape compression", "Slow pitch drift",
                   "Fast pitch warble", "Spring chirp", "Spring tail length"},
    [PG_DROOM] = {[EN_K1] = "Room's tail length", "Tail's brightness", "Hits' brightness in", "Room's level"},
    [PG_SMOD] = {[EN_PRESET] = "Delay on the tempo", [EN_K1] = "Bass into the echo", "Drums into the echo",
                 "Piano into the echo", "Organ into the echo"},
    [PG_SSEND] = {[EN_K1] = "Bass send: before or after its level", "Drum send: before or after its level",
                  "Piano send: before or after its level", "Organ send: before or after its level"},
    [PG_STAPE] = {[EN_K1] = "The echo's return in the mix: left to right", [EN_K2] = "Tape wobble"},
    [PG_GDISP] = {[EN_PRESET] = "Zoom on what turns", [EN_K1] = "These hints", "Pop-up time"},
    [PG_GMO] = {"Whose loop", "What records", "Right: clear it", "Loop length", "Playback speed", "Glide moves"},
    [PG_GRND] = {[EN_PRESET] = "Pick a seed slot"},
    [PG_RPAT] = {"Lock patch type", "Lock track count", [EN_K1] = "Lock root note", "Lock root octave", "Lock scale"},
    [PG_RTRK] = {[EN_PRESET] = "Pick the knobs' row"},
};
static const char *o_hint(uint32_t k);      /* (bs2_organ.c's: the organ's pages') */
static const char *hint_of(uint32_t k)       /* encoder k's here (as its page's switches are), or 0 */
{
    static const char *const PW_H[NPW] = {"Pulse width", "Envelope to width", "LFO 2 to width"};
    static const char *const MS_H[NMS] = {"Noise level", "Ring mod level", "USB audio level"};
    static const char *const ROW_H[NRR] = {"Track's engine", "Track's level", "Track's reverb"};
    static const char *const DT_H[NDTF] = {   /* PRESET's and ALGO's, on each drum function */
        [DTF_PAT] = "Pick the Pattern", [DTF_REC] = "Pick the Pattern", [DTF_ERROR] = "Timing grid, 96 = off", [DTF_SWING] = "Swing amount",
        [DTF_MEAS] = "Bars in the pattern", [DTF_ERASEP] = "Pattern to erase", [DTF_COPYP] = "Pattern to copy onto", [DTF_ROLL] = "Roll speed", [DTF_SONG] = "Pick the Song",
        [DTF_ERASES] = "Song to erase", [DTF_COPYS] = "Song to copy onto", [DTF_BUILD] = "Pick the Song", [DTF_BVOL] = "Volume change",
        [DTF_BTEMPO] = "Tempo change"};
    if (DRUM_PAGE(ui.page))
        return ui.page == PG_DMOD && k == EN_K3 ? "Bass follows Drums"
               : ui.page == PG_DMOD && k == EN_K4 ? "Drums start/stop Bass" : k == EN_K1 ? "Tempo" : k == EN_K3 || k == EN_K4 ? DT_NAME[ui.dt_sel] : k == EN_K2 ? "Click level" : k == EN_SELECT ? "Drums' level"
               : ui.dt_fn == DTF_TIME && k == EN_PRESET ? "Beats in a bar" : ui.dt_fn == DTF_TIME && k == EN_ALGO ? "The note that's a beat"
               : dt_knobs_split() && k == EN_PRESET ? "Pick the Step" : ui.dt_fn == DTF_BPAT && k == EN_ALGO ? "Pick the Pattern"
               : k == EN_PRESET || k == EN_ALGO ? DT_H[ui.dt_fn] : 0;
    if (ui.b3 && ORGAN_PAGE(ui.page))
        return o_hint(k);
    if (MIX_PAGE(ui.page))
        return mix_hint(k);
    if (ui.page == PG_MIX && k == EN_K4)
        return PW_H[ui.pw_src];
    if (ui.page == PG_FX && k == EN_K4)
        return MS_H[ui.mix_src];
    if (ui.page == PG_RTRK && k >= EN_K1)
        return ROW_H[rnd_row];
    if (ui.page == PG_LFO1 && ui.lfo_delay && (k == EN_K2 || k == EN_K3))
        return k == EN_K2 ? "LFO 1 fade-in" : "LFO 2 fade-in";
    return HINT[ui.page][k];
}
/* where a section's button goes, tapped on this page (its next page in the section: tap_page); NPAGES: no page (SEQ on
 * its page: recording) */
static uint32_t tap_page(uint32_t k)
{
    const uint32_t g = ui.page;
    switch (k) {
    case B_ENV:                              /* the envelopes; their triggering; the group's mods */
        return g == PG_AENV ? PG_MENV : g == PG_MENV ? PG_EMOD : PG_AENV;
    case B_LFO:
        return g == PG_LFO1 ? PG_LFO2 : PG_LFO1;
    case B_FX:                               /* the filters, LFO 2 on them, the effects, the group's mods */
        return g == PG_TUNE ? PG_FMOD : g == PG_FMOD ? PG_EFX : g == PG_EFX ? PG_XMOD : g == PG_XMOD ? PG_ATOUCH
               : g == PG_ATOUCH ? PG_WHEELS : PG_TUNE;
    case B_EDIT:                             /* the oscillators, their pulse width, the sub osc and the mixer */
        return g == PG_OSC ? PG_MIX : g == PG_MIX ? PG_FX : PG_OSC;
    case B_ARP:                              /* the ARPEGGIATOR, again its mods */
        return g == PG_ARP ? PG_AMOD : PG_ARP;
    case B_SEQ:
        return g == PG_SEQ ? NPAGES : PG_SEQ;
    case B_GLO:                              /* on the RND pages their next; else the global settings' */
        if (RND_PAGE(g))
            return g == PG_GRND ? PG_RPAT : g == PG_RPAT ? PG_RTRK : PG_GRND;
        return g == PG_GMIDI ? PG_GCC : g == PG_GCC ? PG_GCONN : g == PG_GCONN ? PG_GCLK : g == PG_GCLK ? PG_GCTL : g == PG_GCTL ? PG_GAUD
               : g == PG_GAUD ? PG_GDISP : g == PG_GDISP ? PG_GMO : g == PG_GMO ? PG_GDUMP : PG_GMIDI;
    }
    return NPAGES;
}

/* the drum functions' round: SEQ's and ARP's next from f (dt_button) */
static uint32_t dt_seq_next(uint32_t f)
{
    if (dq.run && dq.rec)                    /* (in the loop: what's used in it) */
        return f == DTF_REC ? DTF_ERASEI : f == DTF_ERASEI ? DTF_ERROR : f == DTF_ERROR ? DTF_SWING : f == DTF_SWING ? DTF_ROLL : DTF_REC;
    if (dq.run)                              /* (playing: the number, the swing and the roll, nothing that arms it) */
        return f == DTF_SWING ? DTF_ROLL : f == DTF_ROLL ? DTF_PAT : DTF_SWING;
    return f < DTF_ROLL ? f + 1u : DTF_PAT;
}
static uint32_t dt_arp_next(uint32_t f)
{
    if (dq.run)
        return DTF_SONG;
    if (f >= DTF_BPAT)
        return f < DTF_BDEL ? f + 1u : DTF_BPAT;
    return f >= DTF_SONG && f < DTF_BUILD ? f + 1u : DTF_SONG;
}
static uint32_t dt_glo_next(uint32_t g)      /* the settings the two share, from the drums' own */
{
    return g == PG_GMIDI ? PG_GCC : g == PG_GCC ? PG_GCONN : g == PG_GCONN ? PG_GCLK : g == PG_GCLK ? PG_GCTL
           : g == PG_GCTL ? PG_GAUD : g == PG_GAUD ? PG_GDISP : g == PG_GDISP ? PG_GMO : PG_GMIDI;
}
static const char *const DT_SHORT[NDT] = {"BASS", "SNARE", "RIM", "TOM 1", "TOM 2", "CRASH", "RIDE", "CLOSE", "OPEN",
                                          "CLAPS", "TAMB", "COW", "CABA"};   /* (a key's width) */
static const char *btn_hint(uint32_t k)      /* button k's, pressed on this page */
{
    static const char *const TAP_NAME[NPAGES] = {
        [PG_OSC] = "Oscillators", [PG_MIX] = "Pulse Width", [PG_FX] = "Sub + Mixer", [PG_AENV] = "Envelopes",
        [PG_MENV] = "Triggering", [PG_EMOD] = "Env Mods", [PG_LFO1] = "LFOs", [PG_LFO2] = "LFO Mods",
        [PG_TUNE] = "Filters", [PG_FMOD] = "Filter LFO 2", [PG_EFX] = "Effects", [PG_XMOD] = "FX Mods", [PG_ATOUCH] = "Aftertouch", [PG_WHEELS] = "Wheels",
        [PG_ARP] = "Arp", [PG_AMOD] = "Arp Mods", [PG_SEQ] = "Sequencer", [PG_GMIDI] = "MIDI Channels", [PG_GCC] = "CC Channels", [PG_GCLK] = "Clock", [PG_GAUD] = "Audio", [PG_GCTL] = "Keys", [PG_NAME] = "Patch Name", [PG_RSEL] = "Piano Panel", [PG_RVIEW] = "Piano Presets",
        [PG_GDISP] = "Display", [PG_GMO] = "Motion", [PG_GDUMP] = "Dump", [PG_OHOME] = "Organ", [PG_OBARS] = "Drawbars", [PG_OVIB] = "Vibrato", [PG_OTABS] = "Percussion",
        [PG_OLES] = "Leslie", [PG_GRND] = "RND Seed", [PG_RPAT] = "RND Patch",
        [PG_RTRK] = "RND Tracks", [PG_GCONN] = "Connect"};
    static char tap[48];                     /* "GLO tap: System, hold: RND Synth Companion" */
    uint32_t g;
    static const char *const H[NB] = {[B_HOME] = "The whole panel", "Save: PRESET picks where", [B_PLAY] = "Play or stop", [B_OCTDN] = "Octave down",
                                      "Octave up"};
    static const char *const DH[NB] = {[B_HOME] = "The whole panel", [B_PLAY] = "Play or stop", [B_SAVE] = "Save the drums", [B_OCTDN] = "Tempo down",
                                       [B_OCTUP] = "Tempo up"};
    static const char *const FN_NAME[NDTF] = {   /* a function, as its button's tap goes there */
        [DTF_PAT] = "Patterns", [DTF_REC] = "Record", [DTF_ERASEI] = "Erase Instrument", [DTF_ERROR] = "Error Correct", [DTF_SWING] = "Swing",
        [DTF_TIME] = "Time Signature", [DTF_MEAS] = "Measures", [DTF_ERASEP] = "Erase Pattern", [DTF_COPYP] = "Copy Pattern", [DTF_ROLL] = "Roll", [DTF_SONG] = "Songs",
        [DTF_ERASES] = "Erase Song", [DTF_COPYS] = "Copy Song", [DTF_BUILD] = "Build Mode", [DTF_BPAT] = "Build Pattern", [DTF_BVOL] = "Build Volume",
        [DTF_BTEMPO] = "Build Tempo", [DTF_BINS] = "Build Insert", [DTF_BDEL] = "Build Delete"};
    static const char *const FN_DO[NDTF] = {   /* what the function lit waits for, after its button's next */
        [DTF_REC] = ", PLAY: record", [DTF_ROLL] = ", PLAY: record", [DTF_ERASEI] = ", hold a drum: erase", [DTF_ERASEP] = ", SEL: erase", [DTF_COPYP] = ", SEL: copy", [DTF_ERASES] = ", SEL: erase",
        [DTF_COPYS] = ", SEL: copy", [DTF_BUILD] = ", SEL: enter", [DTF_BPAT] = ", SEL: enter", [DTF_BVOL] = ", SEL: enter", [DTF_BTEMPO] = ", SEL: enter",
        [DTF_BINS] = ", SEL: insert", [DTF_BDEL] = ", SEL: delete"};
    static const char *const SEL_H[NDTF] = {   /* SEL's, on the function lit */
        [DTF_ERASEP] = "Erase the pattern", [DTF_COPYP] = "Copy the pattern", [DTF_ERASES] = "Erase the song", [DTF_COPYS] = "Copy the song",
        [DTF_BUILD] = "Enter Build Mode", [DTF_BPAT] = "Enter, or leave Build", [DTF_BVOL] = "Enter the step", [DTF_BTEMPO] = "Enter the step",
        [DTF_BINS] = "Insert a step", [DTF_BDEL] = "Delete the step"};
    const int rec = seq_rec && ui.page == PG_SEQ;
    if (k == B_SEL && ui.page == PG_GAUD)    /* (Bluetooth audio's, in any mode) */
        return "SEL tap: BT audio connect / hang up";
    if (k == B_SEL && ui.page == PG_GCONN)   /* (PROX's, in any mode) */
        return prox_calibrating() ? "SEL tap: Keep PROX range" : "SEL tap: Calibrate PROX";
    if (k == B_HOME && ui.page == mode_home())   /* (on it: the next mode, mode_switch) */
        return ui.mix ? "HOME tap: Bass Something 2" : ui.se ? "HOME tap: Mix" : ui.drum ? "HOME tap: Piano Something 368X"
               : ui.b3 ? "HOME tap: Space Something 201" : ui.rmi ? "HOME tap: Organ Something B3"
               : "HOME tap: Drum Something 400";
    const int own = k != B_GLO && k != B_OCTDN && k != B_OCTUP;   /* (GLO and the octaves: as everywhere, below) */
    if (own && ui.b3 && (ORGAN_PAGE(ui.page) || ui.page == PG_NAME || ui.page < PG_HOME))   /* (the organ's: o_button) */
        return k == B_SEL ? (ORGAN_PAGE(ui.page) ? "SEL tap: Next panel, hold: Manual" : "SEL tap: Next panel")
               : k == B_EDIT ? (ORGAN_PAGE(ui.page) ? "EDIT tap: Vibrato, hold: A#/B" : "EDIT tap: Vibrato")
               : k == B_ARP ? "ARP tap: Leslie, hold: Brake"
               : k == B_FX ? (ui.page == PG_OVIB ? "FX tap: Upper vibrato" : "FX tap: Vibrato panel")
               : k == B_ENV ? (ui.page == PG_OTABS ? "ENV tap: Percussion on/off" : "ENV tap: Percussion panel")
               : k == B_LFO ? (ui.page == PG_OLES ? "LFO tap: Next Leslie view" : "LFO tap: Leslie panel")
               : k == B_REC ? "REC tap: Record organ, hold: Erase"
               : k == B_PLAY ? "PLAY tap: This manual's part on/off, hold: Undo" : k == B_SEQ ? "SEQ hold: Clear this manual's part"
               : k == B_SAVE ? "Save: PRESET picks where" : k == B_HOME ? "Organ Home" : 0;
    if (own && MIX_OWN() && k != B_GLO)      /* (MIX HOME's: mix_button) */
        return k == B_SEL ? "SEL tap: Channels, Mods, Master" : k == B_FX ? (ui.page == PG_DROOM ? "FX tap: Back" : "FX tap: Reverb mods") : k == B_HOME ? "Mix Home" : k == B_SAVE ? "Mix keeps itself"
               : k == B_REC ? "REC + OCT-: motion, OCT+: clear"
               : "Unused here, keys: mute / solo";
    if (own && k != B_REC && ui.se && (SE_PAGE(ui.page) || ui.page < PG_HOME))   /* (the Space Echo's: its panels,
                                              * se_button) */
        return k == B_SEL ? "SEL tap: Next panel" : k == B_HOME ? "Echo Home" : k == B_SAVE ? "Echo keeps itself"
               : "Unused here, SEL: panels";
    if (own && ui.rmi && (RMI_PAGE(ui.page) || ui.page < PG_HOME))   /* (the RMI's: its panel and mods, rmi_button) */
        return k == B_SEL ? (ui.page == PG_RSEL ? "SEL tap: Next toggle" : ui.page == PG_RVIEW ? "SEL tap: Change Piano Presets"
                             : "SEL tap: Piano Presets")
               : k == B_HOME ? "Piano Home" : k == B_REC ? "REC tap: Record piano, hold: Erase"
               : k == B_PLAY ? "PLAY tap: Piano part on/off, hold: Undo" : k == B_SEQ ? "SEQ hold: Clear the piano part" : k == B_SAVE ? "SAVE tap: Save drums + piano"
               : "Unused here, SEL: panels";
    if (ui.page == PG_HOME && (k == B_REC || k == B_PLAY || k == B_SEQ))   /* (BASS HOME's: the bass's part, as the
                                              * piano's) */
        return k == B_REC ? "REC tap: Record bass, hold: Erase" : k == B_PLAY ? "PLAY tap: Bass part on/off, hold: Undo"
               : "SEQ tap: Sequencer, hold: Clear the bass part";
    if (ui.drum && !RND_PAGE(ui.page)) {     /* (every button the drums', as dt_button: the bass's form) */
        const uint32_t f = ui.dt_fn;
        const char *to = 0, *more = 0;
        switch (k) {
        case B_SEL:
            return dq.run ? 0 : SEL_H[f];
        case B_EDIT:
            to = DT_SHORT[DCH_PAGE(ui.page) ? (ui.dt_sel + 1u) % NDT : ui.dt_sel];
            break;
        case B_SEQ:
            to = ui.page == PG_DPAT ? FN_NAME[dt_seq_next(f)] : "Patterns";
            more = ui.page == PG_DPAT && (!dq.run || f == DTF_ERASEI) ? FN_DO[f] : 0;
            break;
        case B_ARP:
            to = ui.page == PG_DSONG ? FN_NAME[dt_arp_next(f)] : "Songs";
            more = ui.page == PG_DSONG && !dq.run ? FN_DO[f] : 0;
            break;
        case B_FX:
            to = ui.page == PG_DMOD ? "Pattern Info" : ui.page == PG_DPINFO ? "Song Info" : "Drum Mods";
            break;
        case B_ENV:
            to = f == DTF_MEAS ? "Time Signature" : "Measures";
            break;
        case B_GLO:
            to = TAP_NAME[dt_glo_next(ui.page)];
            more = ", hold: RND Synth Companion";
            break;
        case B_REC:
            to = ui.page == PG_GCONN && FM1B_BLE_CENTRAL && !set.ble_off ? "Find BLE" : dq.rec == DQR_REC ? "Rec off" : "Rec on";
            more = dq.rec == DQR_ERASE ? ", hold a drum: erase" : dq.rec == DQR_REC && !dq.run ? ", PLAY: record" : ", hold: Erase";
            break;
        default:
            return DH[k];
        }
        tap[0] = 0;
        text_cat(tap, BTN_NAME[k]);
        text_cat(tap, " tap: ");
        text_cat(tap, to);
        if (more)
            text_cat(tap, more);
        return tap;
    }
    if (k == B_SEL)
        return rec ? "Tie last step" : ui.page == PG_GDUMP ? "Send this sound" : ui.page == PG_RPAT ? "Unlock everything"
               : ui.page == PG_GRND ? "Ask the RND Synth" : ui.page == PG_PATCH ? "Patch Name" : "Patch";
    if (k == B_FX && (rec || ui.page == PG_GDUMP || ui.page == PG_GRND))
        return rec ? "Rest step" : ui.page == PG_GDUMP ? "Send all 128" : "Send seed to RND";
    if (k == B_SAVE && ui.page == PG_GRND)
        return "Keep RND's patch";
    if ((g = tap_page(k)) < NPAGES || k == B_SEQ || k == B_REC) {   /* a section's (or REC): its next page (or what
                                              * a tap does), and what a hold does */
        tap[0] = 0;
        text_cat(tap, BTN_NAME[k]);
        text_cat(tap, " tap: ");
        text_cat(tap, g < NPAGES ? TAP_NAME[g] : k == B_REC && ui.page == PG_GCONN ? "Find BLE" : seq_rec ? "Rec off"
                      : "Rec on");
        if (k == B_EDIT && !ui.drum)
            text_cat(tap, ", hold: Randomize");
        else if (k == B_ARP || k == B_SEQ)
            text_cat(tap, ", hold: AFX mode");
        else if (k == B_GLO)
            text_cat(tap, RND_PAGE(ui.page) ? ", hold: Global" : ", hold: RND Synth Companion");
        return tap;
    }
    return H[k];
}

static void rec_toggle(void)                 /* recording on or off: the arp's REC, again PLAY */
{
    patch.arp_mode = seq_rec ? ARP_PLAY : ARP_REC;
    set_dirty = 1;
    app_say("REC", OFF_ON[seq_rec]);
}

static void hint_show(uint32_t k)            /* Hints: button k's, from the page it's on now */
{
    if (set.hints) {
        ui.hint = btn_hint(k);
        ui.hint_until = pop_until();
        ui.redraw = 1;
    }
}

static void dt_button(uint32_t k);
static void home_back(void);
static void dt_rec_tap(void);
static void dt_rec_erase(void);
/* TRANSPORT (DRUM MODS, on by default): the drums' run and stop reach the bass as MIDI's start and stop would: it plays its
 * sequence, or its arp if that's on, and stops with them; left as they found it */
static void dt_bass_transport(int run)
{
    if (seq_rec)
        return;
    if (run) {
        if (ui.dt_b_paused) {
            patch.arp_on = 1;
            ui.dt_b_paused = 0;
        } else if (!patch.arp_on) {
            ui.dt_b_saved = 1;
            ui.dt_b_mode = patch.arp_mode;
            patch.arp_mode = ARP_PLAY;
            patch.arp_on = 1;
            seq_auto = 1;
        } else if (patch.arp_mode == ARP_PLAY)
            seq_auto = 1;
    } else if (ui.dt_b_saved) {
        patch.arp_mode = ui.dt_b_mode;
        patch.arp_on = 0;
        seq_auto = 0;
        ui.dt_b_saved = 0;
    } else if (seq_playing()) {
        seq_auto = 0;
        patch.arp_on = 0;
    } else if (patch.arp_on && patch.arp_mode != ARP_REC) {
        patch.arp_on = 0;
        ui.dt_b_paused = 1;
    }
}
static void mode_switch(void);
static void sect_open(uint32_t g, uint32_t k);
/* who the keys play (and their roll shows): the instrument HOME held locked them to, else the mode's (the Space
 * Echo's: the piano's) */
enum { KI_BASS, KI_DRUM, KI_PIANO, KI_ORGAN, KI_MIX, NKI };   /* (KI_MIX: MIX HOME's mutes and solos, mix_key) */
static const char *const KI_NAME[NKI] = {"BASS", "DRUMS", "PIANO", "ORGAN", "MIX"};
static uint32_t key_inst(void)
{
    return ui.klock ? ui.klock - 1u : ui.mix ? KI_MIX : ui.drum ? KI_DRUM : ui.b3 ? KI_ORGAN : ui.rmi ? KI_PIANO : KI_BASS;
}
/* HOME held: the keys locked to the instrument they play now, or let go (each mode's own again) */
static void key_lock(void)
{
    ui.klock = (uint8_t)(ui.klock ? 0u : key_inst() + 1u);
    app_say(ui.klock ? "KEYS LOCKED" : "KEYS UNLOCKED", ui.klock ? KI_NAME[ui.klock - 1u] : "");
    ui.redraw = 1;
}
static uint32_t mode_ix(void)                /* the mode, as mpan_home draws it: 0 the synth's, 1 the drums', 2 the
                                              * RMI's, 3 the Space Echo's, 4 the organ's, 5 MIX HOME's */
{
    return ui.mix ? 5u : ui.se ? 3u : ui.drum ? 1u : ui.b3 ? 4u : ui.rmi ? 2u : 0u;
}
static uint32_t mode_home(void)              /* the mode's HOME */
{
    return ui.mix ? PG_MHOME : ui.se ? PG_SHOME : ui.drum ? PG_DHOME : ui.b3 ? PG_OHOME : ui.rmi ? PG_RHOME : PG_HOME;
}
/* the RMI's buttons (its mode, but HOME, REC, GLO and the octaves): SEL its panel, there the next tone tablet; SAVE:
 * nothing to (its panel keeps itself, with the GLO settings); the rest the bass's, not its */
static void rmi_button(uint32_t k)
{
    if (k == B_SEL && ui.page == PG_RSEL) {  /* (there: the cursor to the next tone tablet, the panel sliding to it) */
        ui.rmi_cur = (uint8_t)((rt_cur() + 1u) % RT_NCUR);
        ui.last_enc = EN_PRESET;
        ui.redraw = 1;
        app_say(rt_name(ui.rmi_cur), rt_on(ui.rmi_cur) ? "ON" : "OFF");
    } else if (k == B_SEL)                   /* (the toggles whole first, PIANO PRESETS; again, up close) */
        sect_open(ui.page == PG_RVIEW ? PG_RSEL : PG_RVIEW, k);
    else if (k == B_SAVE && dq.run)          /* (its parts, with the drums' patterns: a flash write stops the audio a
                                              * moment) */
        app_say("PIANO", "STOP FIRST");
    else if (k == B_SAVE) {
        const int bad = dq_save();
        app_say(bad ? "SAVE" : "DRUMS + PIANO", bad ? "FAILED" : "SAVED");
    }
    else
        app_say("PIANO", "SEL: ITS PANELS");
}
/* the Space Echo's buttons (its mode, but HOME, REC, GLO and the octaves): SEL its panels in turn, INPUT, PANEL, MODS;
 * the rest nothing (an effect: what plays is the RMI's, its keys) */
static void se_button(uint32_t k)
{
    if (k == B_SEL)
        sect_open(ui.page == PG_SIN ? PG_SECHO : ui.page == PG_SECHO ? PG_SMOD : ui.page == PG_SMOD ? PG_SSEND : ui.page == PG_SSEND ? PG_STAPE
                  : ui.page == PG_STAPE ? PG_SVOICE : PG_SIN, k);
    else if (k == B_SAVE)
        app_say("SPACE SOMETHING", "KEEPS ITSELF");
    else
        app_say("SPACE SOMETHING", "SEL: ITS PANELS");
}
/* the piano's part (bs2_dseq.c's pq): REC records into the pattern playing (stopped: the drums' pattern shown, started),
 * held erases; PLAY the part on or off (stopped: the drums started), held takes the last pass back. TRANSPORT off: PLAY
 * starts the part alone (the drums' clock running, hushed; the other part muted) and stops it alone (the clock too once
 * neither part plays) */
static uint32_t pq_target(void) { return dq.run ? dq.cur : ui.dt_pat; }
static const char *const PQ_NAME[PQ_NPART] = {"PIANO", "ORGAN", "BASS"};
static const char *const PQ_REC_SAY[PQ_NPART] = {"PIANO REC", "ORGAN REC", "BASS REC"};
static const char *pq_who(void)              /* what PLAY, its undo and SEQ held act on */
{
    return pq_p == PQ_BASS ? "BASS PART" : pq_p == PQ_PIANO ? "PIANO PART" : ui.olower ? "LOWER MANUAL" : "UPPER MANUAL";
}
static uint32_t pq_mine(void) { return pq_p == PQ_ORGAN ? 1u << ui.olower : 0u; }   /* (the organ's: the manual's bit) */
static int pq_go(void)                       /* the drums running, for recording: 0 refused */
{
    if (pq_target() >= DQ_NPAT) {
        app_say(PQ_NAME[pq_p], "99 CAN'T RECORD");
        return 0;
    }
    if (!dq.run)
        dq_cmd(DQC_RUN, ui.dt_pat, 0);
    return 1;
}
static void pq_rec_tap(void)
{
    char t[16] = "PATTERN ";
    if (pq.rec == PQR_REC) {
        pq_cmd(PQC_REC, PQR_OFF);
        app_say(PQ_REC_SAY[pq_p], "OFF");
        return;
    }
    if (!pq_go())
        return;
    pq_cmd(PQC_MUTE, 0);
    pq_cmd(PQC_REC, PQR_REC);
    t[8] = (char)('0' + pq_target() / 10u), t[9] = (char)('0' + pq_target() % 10u), t[10] = 0;
    app_say(PQ_REC_SAY[pq_p], t);
}
static void pq_erase_hold(void)
{
    if (!pq_go())
        return;
    pq_cmd(PQC_REC, PQR_ERASE);
    app_say(pq_p == PQ_BASS ? "BASS ERASE" : pq_p ? "ORGAN ERASE" : "PIANO ERASE", "HOLD KEYS");
}
static int pq_live(uint32_t p, uint32_t g, uint32_t m)   /* part p's notes in pattern g that the mute bits m let play */
{
    const uint32_t was = pq_p;
    uint32_t i;
    int r = 0;
    pq_part(p);
    for (i = 0; g < DQ_NPAT && i < pqm.n[g] && !r; i++)
        r = !(pqm.ev[pqm.start[g] + i] & PQ_PED) && !(m & pq_mbit(pqm.ev[pqm.start[g] + i]));
    pq_part(was);
    return r;
}
static int pq_sounds(uint32_t p)              /* part p playing the pattern now: something in it not muted */
{
    return dq.run && pq_live(p, dq.cur, pq_[p].mute);
}
static void pq_mute_part(uint32_t p, uint32_t m)   /* part p muted or not (pq_p left as it was) */
{
    const uint32_t was = pq_p;
    pq_part(p);
    pq_cmd(PQC_MUTE, m);
    pq_part(was);
}
static int pq_others_sound(void)             /* a part but pq_p's playing the pattern now */
{
    uint32_t p;
    for (p = 0; p < PQ_NPART; p++)
        if (p != pq_p && pq_sounds(p))
            return 1;
    return 0;
}
static void pq_both_manuals(void)            /* the drums' transport: the organ's part both manuals, unless it's off */
{
    if (pq_[1].mute != pq_full(1))
        pq_mute_part(1, 0);
}
static void pq_play_tap(void)                /* (the organ's: the manual played's notes alone, the other's left as they are) */
{
    const char *const who = pq_who();
    const uint32_t mine = pq_p == PQ_ORGAN ? 1u << ui.olower : 1u, full = pq_full(pq_p), m = pq.mute, g = dq.cur;
    if (dq.run && dq.hush) {                 /* (the drums stopped, the clock on for the parts: this part alone off or on;
                                              * the clock stopped once none plays) */
        if (pq_live(pq_p, g, m | (full & ~mine))) {
            pq_cmd(PQC_MUTE, m | mine);
            if (!pq_live(pq_p, g, m | mine) && !pq_others_sound())
                dq_cmd(DQC_STOP, 0, 0);
            app_say(who, "STOPPED");
        } else {
            pq_cmd(PQC_MUTE, m & ~mine);
            app_say(who, pq_live(pq_p, g < DQ_NPAT ? g : 0u, full & ~mine) ? "PLAYING" : "EMPTY");
        }
        return;
    }
    if (!dq.run) {
        if (ui.dt_pat < DQ_NPAT && set.dtrans_off && pq_live(pq_p, ui.dt_pat, full & ~mine)) {   /* (the part alone: the
                                              * other one muted, its own PLAY to start it) */
            pq_cmd(PQC_MUTE, full & ~mine);
            {
                uint32_t p;
                for (p = 0; p < PQ_NPART; p++)
                    if (p != pq_p)
                        pq_mute_part(p, pq_full(p));
            }
            dq_cmd(DQC_RUN, ui.dt_pat, 0);
            dq_cmd(DQC_HUSH, 1, 0);
            app_say(who, "PLAYING");
        } else if (ui.dt_pat < DQ_NPAT && !set.dtrans_off && (pqm.n[ui.dt_pat] || dqm.pat[ui.dt_pat].n)) {
            pq_cmd(PQC_MUTE, full & ~mine);
            dq_cmd(DQC_RUN, ui.dt_pat, 0);
            app_say(who, "PLAYING");
        } else
            app_say(who, "EMPTY");
        return;
    }
    pq_cmd(PQC_MUTE, m ^ mine);
    app_say(who, m & mine ? "ON" : "OFF");
}
static void mo_del(uint32_t i)               /* the motion's move i out */
{
    __builtin_memmove(&mo_ev[i], &mo_ev[i + 1u], (mo.n - i - 1u) * sizeof mo_ev[0]);
    mo.n--;
}
static uint32_t mo_bar(void);
static uint8_t *mo_mix_ref(uint32_t j)       /* MIX HOME's value j (MO_NMIX's order) */
{
    static uint8_t *const LV[4] = {&set.bvol_off, &dt.master, &set.rvol_off, &set.se_vol_off};
    static uint8_t *const MS[6] = {&set.mix_fb, &set.mix_tone, &set.mix_odrive, &set.mix_ceil, &set.mix_mute, &set.mix_solo};
    return j < 4u ? LV[j] : j < 9u ? &set.mix_pan[j - 4u] : j < 14u ? &set.mix_drive[j - 9u] : j < 20u ? MS[j - 14u]
         : j < 24u ? &set.mix_treb[j - 20u] : j < 28u ? &set.mix_bass[j - 24u] : j < 32u ? &set.mix_rev[j - 28u] : j < 35u ? rv_ref(j - 32u) : &set.droom[3];
}
static uint8_t *mo_ref(uint32_t g)           /* value g's */
{
    return g < MO_DVOL ? (uint8_t *)&patch + MO_BASS_AT[g] : g < MO_DTUNE ? &dt.vol[g - MO_DVOL]
         : g < MO_SE   ? &dt.tune[g - MO_DTUNE] : g < MO_ORG ? (uint8_t *)&set + MO_SE_AT[g - MO_SE]
         : g == MO_OVOL ? &set.b3vol_off : g == MO_OCAN ? &ui.ocan : g >= MO_MIX ? mo_mix_ref(g - MO_MIX)
         : &o_bars_of(&opatch, (g - MO_ORG) / 9u)[(g - MO_ORG) % 9u];
}
static int mo_in(uint32_t t, float a, float p) { return p >= a ? t > a && t <= p : t > a || t <= p; }   /* in (a, p] */
static void mo_put(float p, uint32_t g, uint32_t v)   /* a move in, in time's order */
{
    uint32_t i;
    if (mo.n >= MO_N)
        return;
    for (i = mo.n; i > 0u && mo_ev[i - 1u].t > (uint16_t)p; i--)
        mo_ev[i] = mo_ev[i - 1u];
    mo_ev[i].t = (uint16_t)p, mo_ev[i].tgt = (uint8_t)g, mo_ev[i].v = (uint8_t)v;
    mo.n++;
}
static void mo_roll(uint32_t g, uint32_t v)  /* the roll key's (dt_roll; let go: MO_ROLL), to record */
{
    mo.at[MO_ROLL] = plat_ms();
    mo.roll_held = g != MO_ROLL;
    if (mo.rec && mo.rq_n < 4u)
        mo.rq[mo.rq_n][0] = (uint8_t)g, mo.rq[mo.rq_n++][1] = (uint8_t)v;
}
static void mo_pat(uint32_t n)               /* a pattern cued as the drums run (dt_value), to record */
{
    mo.at[MO_ROLL + 1] = plat_ms();
    if (mo.rec && mo.rq_n < 4u)
        mo.rq[mo.rq_n][0] = MO_PAT, mo.rq[mo.rq_n++][1] = (uint8_t)n;
}
static int mo_any(const uint32_t *m)
{
    uint32_t i, a = 0;
    for (i = 0; i < MO_NW; i++)
        a |= m[i];
    return a != 0u;
}
static void mo_step(void)                    /* each look at the buttons: the motion loop recorded and played */
{
    const uint32_t now = plat_ms();
    const float pos = mo_pos;
    uint32_t i, g, rq = mo.rq_n;
    uint32_t moved[MO_NW] = {0};
    float p, a;
    mo.rq_n = 0;
    if (mo.roll_held)                        /* (the roll key held: the hand's) */
        mo.at[MO_ROLL] = now;
    for (g = 0; g < MO_ROLL; g++) {          /* a hand on one (a knob, a CC, a patch): recorded, if on; kept for SAVE */
        const uint8_t v = *mo_ref(g);
        if (v != mo.lv[g]) {
            mo.lv[g] = mo.hv[g] = v;
            mo.at[g] = now;
            MO_SET(moved, g);
            MO_CLR(mo.sm_on, g);        /* (its glide the hand's now) */
        } else if (!mo.n && !mo.rec)
            mo.hv[g] = v;
    }
    if (!mo_run || (!mo.len && !mo.rec))
        return;
    if (pos < mo.last)                       /* (the clock started again: the loop from its top) */
        mo.org = 0.0f, mo.last = 0.0f;
    if (mo.rec && !mo.len && !mo.go) {       /* the first pass: from this bar's top */
        mo.go = 1;
        mo.org = (float)((uint32_t)pos / MO_BAR * MO_BAR);
        mo.pat0 = dq.cur;
        mo.len = MO_LEN_BARS[mom.len] * MO_BAR;   /* (LENGTH set: so long from the start, its first pass overdubbed) */
    }
    if (!mo.len && mo_t(pos) >= (float)(MO_MAXBARS * MO_BAR))   /* (the longest: closed) */
        mo.len = MO_MAXBARS * MO_BAR;
    a = mo_t(mo.last), p = mo_t(pos);
    if (mo.len) {
        a -= (float)((uint32_t)a / mo.len * mo.len);
        p -= (float)((uint32_t)p / mo.len * mo.len);
    }
    mo.last = pos;
    if (mo_bar() != mo.bar_shown) {          /* (the footer's bar) */
        mo.bar_shown = (uint8_t)mo_bar();
        ui.redraw = 1;
    }
    if (mo.rec) {                            /* recording: what a hand holds, what it passes over replaced; its moves in
                                              * (of the lanes on: GLOBAL MOTION's LANES) */
        for (i = mo.n; i-- > 0u;) {
            g = MO_HELD(mo_ev[i].tgt);
            if (now - mo.at[g] < MO_TOUCH_MS && mo_in(mo_ev[i].t, a, p) && mo_lane(mo_ev[i].tgt))
                mo_del(i);
        }
        for (g = 0; g < MO_ROLL; g++)
            if (MO_BIT(moved, g) && mo_lane(g))
                mo_put(p, g, *mo_ref(g));
        for (i = 0; i < rq; i++)
            if (mo_lane(mo.rq[i][0]))
                mo_put(p, mo.rq[i][0], mo.rq[i][1]);
    }
    if (mo.len)                              /* playing: the moves it passed, of what no hand holds */
        for (i = 0; i < mo.n; i++) {
            const mo_ev_t e = mo_ev[i];
            g = MO_HELD(e.tgt);
            if (!mo_in(e.t, a, p) || now - mo.at[g] < MO_TOUCH_MS)
                continue;
            if (e.tgt == MO_PAT) {           /* (a cue, as the hand's: not while a song runs, nor stopped) */
                if (dq.run && dq.sel_song == DQ_NONE && !dq.rec) {
                    ui.dt_pat = e.v & 0x7Fu;
                    dq_cmd(DQC_CUE, e.v & 0x7Fu, 0);
                }
            } else if (e.tgt < MO_ROLL && mom.smooth && !MO_STEPPED(e.tgt)) {   /* SMOOTH: glided there (below) */
                if (!MO_BIT(mo.sm_on, e.tgt))
                    mo.sm_v[e.tgt] = (float)*mo_ref(e.tgt);
                mo.sm_to[e.tgt] = e.v;
                MO_SET(mo.sm_on, e.tgt);
            } else if (e.tgt < MO_ROLL) {
                *mo_ref(e.tgt) = mo.lv[e.tgt] = e.v;
                o_sent |= MO_INST(e.tgt) == 3u;   /* (a drawbar: to the organ) */
            }
            else if (e.tgt > MO_ROLL)        /* (its hits not recorded into the pattern: the loop's) */
                dq_cmd(DQC_ROLL, e.tgt - MO_ROLL - 1u, e.v | 1u << 8);
            else
                dq_cmd(DQC_ROLLOFF, 0, 0);
            ui.redraw = 1;
        }
    if (mo_any(mo.sm_on)) {                  /* the glides, a step on: a one-pole, SMOOTH's square times 8 ms */
        const float tau = (float)(mom.smooth * mom.smooth) * 8.0f, dt = (float)(now - mo.sm_at),
                    k = tau > 0.0f ? dt / (tau + dt) : 1.0f;
        for (g = 0; g < MO_ROLL; g++)
            if (MO_BIT(mo.sm_on, g)) {
                float d = (float)mo.sm_to[g] - mo.sm_v[g];
                mo.sm_v[g] += d * k;
                d = (float)mo.sm_to[g] - mo.sm_v[g];
                if (d < 0.5f && d > -0.5f) {
                    mo.sm_v[g] = (float)mo.sm_to[g];
                    MO_CLR(mo.sm_on, g);
                }
                *mo_ref(g) = mo.lv[g] = (uint8_t)(mo.sm_v[g] + 0.5f);
                o_sent |= MO_INST(g) == 3u;
            }
        ui.redraw = 1;
    }
    mo.sm_at = now;
}
static void mo_clear(uint32_t w)              /* instrument w's moves (MO_INST's; MO_ALL all; MO_ALL + 1 the piano's, none),
                                              * its knobs as the hand left them; said cleared, or empty */
{
    static const char *const NAME[MO_ALL + 2u] = {"BASS MOTION", "DRUM MOTION", "ECHO MOTION", "ORGAN MOTION", "MIX MOTION",
                                                  "MOTION", "PIANO MOTION"};
    uint32_t i, g, n = mo.n;
    for (i = mo.n; i-- > 0u;)
        if (w == MO_ALL || MO_INST(mo_ev[i].tgt) == w)
            mo_del(i);
    if (mo.n != n) {
        for (g = 0; g < MO_ROLL; g++)
            if (w == MO_ALL || MO_INST(g) == w) {
                *mo_ref(g) = mo.lv[g] = mo.hv[g];
                o_sent |= MO_INST(g) == 3u;
                MO_CLR(mo.sm_on, g);
            }
        if ((w == 1u || w == MO_ALL) && dq.roll_mo)
            dq_cmd(DQC_ROLLOFF, 0, 0);
    }
    if (!mo.n)
        mo.len = mo.rec = mo.go = 0;
    app_say(NAME[w], mo.n != n ? "CLEARED" : "EMPTY");
}
static void mo_cues(void)                    /* patterns cued: back to the top's for the loop's top, cued in its last
                                              * half bar after any other (a cue plays at its pattern's end; bit 7: this
                                              * one); 1: any */
{
    uint32_t i, any = 0, at = mo.len - MO_BAR / 2u;
    for (i = mo.n; i-- > 0u;)
        if (mo_ev[i].tgt == MO_PAT && mo_ev[i].v & 0x80u)
            mo_del(i);
    for (i = 0; i < mo.n; i++)
        if (mo_ev[i].tgt == MO_PAT) {
            any = 1;
            at = mo_ev[i].t + 1u > at ? mo_ev[i].t + 1u : at;
        }
    if (any) {
        mo_put((float)(at < mo.len ? at : mo.len - 1u), MO_PAT, mo.pat0 | 0x80u);
        if ((uint32_t)mo_t(mo.last) % mo.len >= at && dq.run && dq.sel_song == DQ_NONE) {   /* (past it this pass:
                                              * now, for this top) */
            ui.dt_pat = mo.pat0;
            dq_cmd(DQC_CUE, mo.pat0, 0);
        }
    }
}
static void mo_resize(void)                  /* LENGTH turned: a loop cut to it, or its bars repeated up to it (AUTO: as it
                                              * is; the first pass: closed there) */
{
    const uint32_t l = MO_LEN_BARS[mom.len] * MO_BAR, len = mo.len;
    uint32_t i, n;
    if (!l || (!len && !mo.go))
        return;
    for (i = mo.n; i-- > 0u;)
        if (mo_ev[i].t >= l)
            mo_del(i);
    if (len && l > len)
        for (i = 0, n = mo.n; i < n; i++) {
            uint32_t t;
            for (t = mo_ev[i].t + len; t < l; t += len)
                if (!(mo_ev[i].tgt == MO_PAT && mo_ev[i].v & 0x80u))
                    mo_put((float)t, mo_ev[i].tgt, mo_ev[i].v);   /* (past every old one: they stay 0..n-1) */
        }
    mo.len = l;
    if (mo.n)
        mo_cues();
}
static void mo_respeed(uint32_t was)         /* SPEED turned: the loop where it was, on at the new */
{
    const float s0 = MO_SPD[was], s1 = MO_SPD[mom.speed], pos = mo_pos;
    mo.org = pos - (pos - mo.org) * s0 / s1;
}
static void mo_cmd(int clear)                /* REC + OCT-: recording on or off; REC + OCT+: the loop cleared */
{
    char t[12];
    if (clear) {                             /* the instrument on screen's */
        mo_clear(ui.mix ? 4u : ui.drum ? 1u : ui.se ? 2u : ui.b3 ? 3u : ui.rmi ? MO_ALL + 1u : 0u);
        return;
    }
    if (!mo.rec) {
        mo.rec = 1;
        mo.go = 0;
        app_say("MOTION", mo_run ? "RECORDING" : "WAITING");
        return;
    }
    mo.rec = 0;
    if (!mo.len && mo.go) {                  /* the first pass's end: its bars, rounded up */
        float d = mo_t(mo.last);
        mo.len = ((uint32_t)d + MO_BAR - 1u) / MO_BAR * MO_BAR;
        mo.len = mo.len < MO_BAR ? MO_BAR : mo.len;
    }
    if (mo.len)
        mo_cues();
    if (!mo.n)
        mo.len = 0;
    t[0] = 0;
    int_text((int32_t)(mo.len / MO_BAR), t);
    text_cat(t, mo.len == MO_BAR ? " BAR" : " BARS");
    app_say("MOTION", mo.len ? t : "EMPTY");
}
/* REC's light for the motion recorder, its own: recording, lit with a dark blink on each beat (waiting for a clock,
 * a slow blink); a loop playing, a short flash at each bar's top, a double one at the loop's */
static uint32_t mo_light(void)
{
    const uint32_t t = (uint32_t)mo_pos, b = t % 24u;
    uint32_t p;
    if (mo.rec)
        return mo_run ? b >= 4u : plat_ms() / 250u & 1u;
    if (!mo.len || !mo_run)
        return 0;
    p = (uint32_t)mo_t(mo_pos) % mo.len;
    return p % MO_BAR < 3u || (p < 9u && p >= 6u);
}
static uint32_t mo_bar(void)                 /* the loop's bar playing (or recorded so far), from 1 */
{
    const float d = mo_t(mo_pos);
    return 1u + (mo.len ? (uint32_t)d % mo.len : (uint32_t)d) / MO_BAR;
}

/* PROX: the Bluetooth link's signal as a hand on one knob (GLO CONNECT: PRESET picks it, SEL calibrates), a controller's
 * or a phone's distance from the FM-1, touching 0 to arm's length 127, onto a value the motion recorder records (its
 * loop records PROX's moves as a hand's). The device's link first, else the computer's (plat_ble_rssi), else the
 * Bluetooth headphones' (plat_bta_rssi, the own stack's Classic link). Smoothed
 * about 0.1 s, squared (the signal falls fastest in the first inches), a dead band of a step against a still hand's
 * shimmer; a target's own range (mo_ref's byte). Calibrating: the link's lowest and highest, slower smoothed, over a
 * few sweeps (a still hold at arm's length reads lower than a sweep reaches) */
#define PROX_MS 20u                          /* a look at the link */
static int prox_rssi(void)                   /* the link's signal, dBm; 0: none */
{
    int r = plat_ble_rssi(1);
    if (!r)
        r = plat_ble_rssi(0);
#if FM1B_BT_AUDIO
    if (!r)
        r = plat_bta_rssi();
#endif
    return r;
}
#define PROX_K 0.18f                         /* a look's smoothing: 1 - e^(-20 ms / 0.1 s) */
#define PROX_NEAR 23u                        /* uncalibrated: touching, -dBm (an SP-1 2026-11-09) */
#define PROX_FAR 50u                         /* arm's length, sweeping */
#define PROX_SETTLE 1500u                    /* ms on a new target before it's turned: scrolling the list past knobs
                                              * leaves them be */
#define PROX_TAKE 6u                         /* and then only once the link has moved so far from where it was when the
                                              * target was picked: a knob picked keeps its setting till the controller
                                              * moves */
static struct {
    uint32_t at;                             /* its last look */
    float e, x, lo, hi;                      /* the smoothed signal, dBm; where it is, 0 near .. 1 far; calibrating: its
                                              * lowest, highest */
    uint32_t since;                          /* when the target last changed */
    uint8_t cal, live, v, tgt, seen, v_sel;  /* calibrating; a link read last look; the 0..127 out; the target it went to;
                                              * the target last look; the 0..127 when it was picked (255: not read yet) */
} prox;
static int prox_calibrating(void) { return prox.cal; }
static void prox_put(uint32_t g, uint32_t v)   /* value g (MO_*) at v of 0..127, in its own range */
{
    const uint32_t lo = g == MO_RHY || g == MO_AOCT ? 1u : 0u, hi = g == MO_RHY ? NRHY : g == MO_AOCT ? 4u
                      : g < MO_DVOL || g >= MO_SE ? (g == MO_SE + 3u ? 11u : 127u) : 15u;   /* (MO_SE + 3: the MODE) */
    uint8_t *p = mo_ref(g), x = (uint8_t)(lo + (v * (hi - lo) + 63u) / 127u);
    if (*p != x) {
        *p = x;
        ui.redraw = 1;
    }
}
static void prox_step(void)                  /* the main loop's (input) */
{
    const uint32_t now = plat_ms();
    int r;
    float n, f, x;
    uint32_t v;
    if (now - prox.at < PROX_MS)
        return;
    prox.at = now;
    if (prox.seen != set.prox_tgt) {
        prox.seen = set.prox_tgt;
        prox.since = now;
        prox.v_sel = 255u;
    }
    if ((!set.prox_tgt && !prox.cal) || !(r = prox_rssi())) {
        prox.live = 0;
        return;
    }
    if (!prox.live) {                        /* (a link again: from where it is, its knob at once) */
        prox.e = (float)r;
        prox.tgt = 0;
        prox.v_sel = 255u;
    }
    prox.live = 1;
    prox.e += PROX_K * (1.0f - 0.6f * prox.x) * ((float)r - prox.e);   /* (0.1 s near, deeper out to 0.25 s far:
                                              * there the signal moves least and wobbles most) */
    if (prox.cal) {                          /* (calibrating: the knob left alone; play's smoothing, so a fast sweep's
                                              * ends count) */
        prox.lo = fm_minf(prox.lo, prox.e);
        prox.hi = fm_maxf(prox.hi, prox.e);
        ui.redraw = 1;
        return;
    }
    n = -1.0f - (float)(set.prox_near ? set.prox_near : PROX_NEAR);   /* (each end a dB inside: reached, the smoothing
                                              * only nearing them) */
    f = 1.0f - (float)(set.prox_far ? set.prox_far : PROX_FAR);
    x = prox.x = fm_minf(fm_maxf((n - prox.e) / (n - f), 0.0f), 1.0f);
    v = (uint32_t)(x * x * 127.0f + 0.5f);
    if (prox.v_sel == 255u)
        prox.v_sel = (uint8_t)v;
    if (prox.tgt != set.prox_tgt && (now - prox.since < PROX_SETTLE || (v + PROX_TAKE > prox.v_sel
                                                                       && v < prox.v_sel + PROX_TAKE)))
        return;                              /* (still scrolling the list; or settled, the controller not moved yet) */
    if (v + 1u < prox.v || v > prox.v + 1u || ((v == 0u || v == 127u) && v != prox.v) || prox.tgt != set.prox_tgt) {
        prox.v = (uint8_t)v;                 /* (a step's dead band; the ends always; a new target at once) */
        prox.tgt = set.prox_tgt;
        prox_put(PROX_MO[set.prox_tgt < PROX_N ? set.prox_tgt : 0], v);
    }
}
static void prox_cal(void)                   /* SEL on GLO CONNECT: calibrating, then its range kept */
{
    char t[24], n[8];
    int r;
    if (!prox.cal) {
        if (!(r = prox_rssi())) {
            app_say("PROX", "NO BLUETOOTH LINK");
            return;
        }
        prox.cal = 1;
        prox.e = prox.hi = prox.lo = (float)r;
        prox.x = 0.0f;                       /* (calibrating: play's quickest smoothing throughout) */
        prox.live = 1;
        app_say("PROX", "SWEEP NEAR TO FAR");
        return;
    }
    prox.cal = 0;
    if (prox.hi - prox.lo < 6.0f) {          /* (barely moved: the last kept) */
        app_say("PROX", "TOO LITTLE, NOT KEPT");
        return;
    }
    set.prox_near = (uint8_t)fm_minf(-prox.hi + 0.5f, 127.0f);
    set.prox_far = (uint8_t)fm_minf(-prox.lo + 0.5f, 127.0f);
    t[0] = 0;
    text_cat(t, "NEAR -");
    int_text(set.prox_near, n);
    text_cat(t, n);
    text_cat(t, " FAR -");
    int_text(set.prox_far, n);
    text_cat(t, n);
    app_say("PROX SET", t);
}
static void hold_tap(uint32_t k)
{
    const char *const said = ui.hint;        /* (what the tap refuses, said over this) */
    if (ui.b3 && (k == B_SEL || k == B_EDIT) && ORGAN_PAGE(ui.page))   /* the organ's, tapped on its pages */
        o_button(k);
    else if (k == B_GLO && ui.drum && !RND_PAGE(ui.page))
        dt_button(k);
    else if (k == B_REC && MIX_PAGE(ui.page))   /* (MIX HOME's REC: the motion recorder's alone) */
        app_say("MOTION", "REC + OCT- RECORDS");
    else if (k == B_REC && ui.drum && (ui.page != PG_GCONN || !FM1B_BLE_CENTRAL || set.ble_off))
        dt_rec_tap();
    else if (k == B_ARP && ui.b3)            /* the organ's: its Leslie's speed */
        organ_leslie_tap();
    else if (k == B_HOME && ui.page == mode_home())   /* HOME on it: the next mode's */
        mode_switch();
    else if (k == B_HOME)                         /* HOME: the whole panel (the first page), the mode's */
        home_back();
    else if (k == B_REC && (ui.rmi || ui.b3 || ui.page == PG_HOME) && ui.page != PG_GCONN)   /* the piano's, the organ's,
                                              * BASS HOME's: its part */
        pq_rec_tap();
    else if (k == B_PLAY && (ui.rmi || ui.b3 || ui.page == PG_HOME))
        pq_play_tap();
    else if (k == B_SEQ && (ui.rmi || ui.b3))   /* (its tap: what its hold does) */
        app_say("SEQ HOLD", "CLEARS THE PART");
    else if (k == B_REC && ui.page != PG_GCONN)   /* recording, on any page (GLO CONNECT's: a Bluetooth device) */
        rec_toggle();
    else if (k == B_REC && FM1B_BLE_CENTRAL && !set.ble_off)
        ble_device_button();
    else if (k == B_REC)
        app_say("BUTTON", "REC");
    else if (tap_page(k) < NPAGES)           /* ARP, SEQ, GLO: their section's next page (tap_page) */
        sect_open(tap_page(k), k);
    else                                     /* SEQ on its page: recording */
        rec_toggle();
    if (ui.hint == said)
        hint_show(k);                        /* (its hint again from where it went: the next tap's) */
}

/* HOME tapped on HOME, or held: the next mode, the synth's, Drum Something's, the RMI's, the organ's, the Space Echo's, MIX
 * HOME's, round,
 * on its HOME. From a
 * HOME, the whole panel, the camera pans down there (mpan_band: the next HOME's panel under this one's), its map after;
 * else at once */
static void mode_switch(void)
{
    const int pan = ui.page == mode_home() && !zoom.z && !zoom.home;
    ui.mpan_from = (uint8_t)mode_ix();
    if (ui.mix)                              /* (MIX HOME's, then the synth's again) */
        ui.mix = 0;
    else if (ui.se)                          /* (the Space Echo's, then MIX HOME's: the bass's keys under it) */
        ui.se = ui.rmi = 0, ui.mix = 1;
    else if (ui.drum)
        ui.drum = 0, ui.rmi = 1;
    else if (ui.b3)                          /* (the organ's, then the Space Echo's: the RMI's keys again) */
        ui.b3 = 0, ui.rmi = ui.se = 1;
    else if (ui.rmi)                         /* (the RMI's, then the organ's: its keys) */
        ui.rmi = 0, ui.b3 = 1;
    else
        ui.drum = 1;
    page_go(mode_home());
    if (pan) {
        ui.mpan_at = ms_stamp();
        ui.map_until = 0;
    }
}

/* Drum Something's keys: its instruments from the low C up the white keys as the 400's panel has them (Bass ..
 * Tambourine, DT_*'s order; General MIDI's bass drum a C too), then Cowbell F#, Cabasa the top G; the first black key
 * ACCENT held */
static const uint8_t DT_PAD[NDT] = {7, 9, 11, 12, 14, 16, 18, 19, 21, 23, 24, 25, 26};
#define DT_ROLL_KEY 0u                       /* the lowest F: held, the selected drum rolls (dq_roll_on) */
static void dt_roll(uint32_t d, uint32_t v, uint32_t keys)
{
    static const uint8_t BK[11] = PLAT_BLACK_KEYS;
    const uint32_t b = v | (keys >> BK[0] & 1u) << 7;
    dq_cmd(DQC_ROLL, d, b);
    mo_roll(MO_ROLL + 1u + d, b);            /* (the motion recorder's too) */
}
/* the ROLL key by MIDI, on the drums' CC channel (GLO MIDI CHANNELS): CC 66 held (64 and up), the selected drum rolls,
 * at 100 (a drum's note meanwhile, d + 1: that one, at its velocity); CC 67 its rate (ROLL's list, across 0..127) */
static void dt_roll_cc(uint32_t cc, uint32_t v, uint32_t d)
{
    if (cc == 67u)
        set.droll = (uint8_t)(v * DQ_NROLL >> 7);
    else if (d)
        dt_roll(d - 1u, v, 0);
    else if (v >= 64u)
        dt_roll(ui.dt_sel, 100u, 0);
    else {
        dq_cmd(DQC_ROLLOFF, 0, 0);
        mo_roll(MO_ROLL, 0);
    }
    ui.redraw = 1;
}
static void dt_key(uint32_t k, uint32_t v, uint32_t keys)
{
    static const uint8_t BK[11] = PLAT_BLACK_KEYS;
    uint32_t i;
    if (k == DT_ROLL_KEY) {
        dt_roll(ui.dt_sel, v, keys);
        return;
    }
    for (i = 0; i < NDT; i++)
        if (DT_PAD[i] == k) {
            const uint32_t acc = keys >> BK[0] & 1u;
            if (dq.rec == DQR_ERASE)         /* (silent, as the manual: it takes the drum's hits out) */
                dq_cmd(DQC_EKEY, i, 0);
            else {
                dt_play(i, v, (int)acc);
                ui.och[k] = (uint8_t)(set.dchan == CH_ALL ? 1u : set.dchan);   /* (out at its velocity, an accent 120 up: as dt_note takes them) */
                ui.dno[k] = DT_OUT[i];
                key_send(0x90u, DT_OUT[i], acc ? (v > 120u ? v : 120u) : v < 119u ? v : 119u, ui.och[k]);
                if (dq.rec == DQR_REC && dq.run)
                    dq_cmd(DQC_HIT, i, acc);
                else if (dq.rec == DQR_REC && ui.dt_pat < DQ_NPAT) {   /* (stopped: its volume and tuning programmed) */
                    dqm.pat[ui.dt_pat].prog |= (uint16_t)(1u << i);
                    dq.dirty = 1;
                }
            }
            ui.dt_sel = (uint8_t)i;          /* (tapped: VOLUME and TUNING are its now) */
            if (keys >> DT_ROLL_KEY & 1u)    /* (and what's rolling) */
                dt_roll(i, ui.vel[DT_ROLL_KEY], keys);
            if (zoom.home && zoom.home != ZH_OPEN && zoom.home != ZH_CLOSE && zoom.hp == PG_DHOME) {   /* (on a dive: the tap's, there and back) */
                zoom.dnew = zoom.dsv = (uint8_t)i;
                if (ui.page == PG_DHOME && zoom.g != PG_DCH1 + DT_CH[i])   /* (still on HOME, another channel's: no dive) */
                    zoom.home = ZH_NONE;
            }
            if (DCH_PAGE(ui.page) && ui.page != PG_DCH1 + DT_CH[i])   /* (a Channel page: its channel's) */
                page_go(PG_DCH1 + DT_CH[i]);
        }
}

/* the keys lit in Drum Something's mode: each as it's hit; on a Channel page the drum selected, and at the lights'
 * middle level the rest of its channel */
static uint32_t dt_lit(void);
static uint32_t dt_keys_lit(uint32_t *mid)
{
    const uint32_t hit = dt_lit();
    uint32_t i, m = 0;
    *mid = 0;
    m |= ui.keys & 1u << DT_ROLL_KEY;
    for (i = 0; i < NDT; i++) {
        if (hit >> i & 1u)
            m |= 1u << DT_PAD[i];
        if (DCH_PAGE(ui.page) && DT_CH[i] == ui.page - PG_DCH1) {
            if (i == ui.dt_sel)
                m |= 1u << DT_PAD[i];
            else
                *mid |= 1u << DT_PAD[i];
        }
    }
    return m;
}

/* Drum Something's buttons, on all its pages and its GLO's: none does what it does for the synth */
static void dt_fn_go(uint32_t f)
{
    ui.dt_fn = (uint8_t)f;
    dt_show(DTS_FN);
    zoom.fn_at = ms_stamp();
    zoom.fn_ok = 0;
}
static void dt_list(uint32_t f)              /* the pattern list's: its function, and what that arms */
{
    if (f == DTF_ERASEP || f == DTF_COPYP)
        ui.dt_tgt = ui.dt_pat < DQ_NPAT ? ui.dt_pat : 0;
    if (ui.dt_pat < DQ_NPAT && !((f == DTF_SWING || f == DTF_ROLL) && dq.run))   /* (at the swing or the roll as it runs: recording or not, as it was) */
        dq.rec = f == DTF_REC || f == DTF_ERROR || f == DTF_ROLL ? DQR_REC : f == DTF_ERASEI ? DQR_ERASE : DQR_OFF;
    dt_fn_go(f);
}
static void dt_copied(uint32_t f, int added)  /* SEL on COPY / APPEND TO, done: said, back at list's number f (refused: said,
                                              * still on the function) */
{
    static char done[14];
    const char two[3] = {(char)('0' + ui.dt_tgt / 10u), (char)('0' + ui.dt_tgt % 10u), 0};
    done[0] = 0;
    text_cat(done, added ? "Added to " : "Copied to ");
    text_cat(done, two);
    dt_fn_go(f);
    dt_refuse(done);
}
static void dt_copy(void)
{
    const char *const no = dq_copy_no(ui.dt_pat, ui.dt_tgt);
    if (no) {
        dt_refuse(no);
        return;
    }
    dt_copied(DTF_PAT, dqm.pat[ui.dt_tgt].n != 0u);
    dq_cmd(DQC_COPY, ui.dt_pat, ui.dt_tgt);
}
static void dt_copy_song(void)
{
    const char *const no = ds_copy_no(ui.dt_song, ui.dt_tgt);
    const int added = ds_end(&dsm.s[ui.dt_tgt]) != 0u;
    if (no) {
        dt_refuse(no);
        return;
    }
    ds_copy(ui.dt_song, ui.dt_tgt);
    dt_copied(DTF_SONG, added);
}
static void dt_rec_tap(void)                 /* REC: recording on or off, it plays on; from Erase, back to recording */
{
    if (ui.dt_pat >= DQ_NPAT) {
        dt_refuse("99 can't record");
        return;
    }
    dq.rec = dq.rec == DQR_REC ? DQR_OFF : DQR_REC;
    dt_fn_go(dq.rec ? DTF_REC : DTF_PAT);
}
static void dt_rec_erase(void)               /* REC held: Erase Instrument (a tap, recording again) */
{
    if (ui.dt_pat >= DQ_NPAT) {
        dt_refuse("99 can't record");
        return;
    }
    dq.rec = DQR_ERASE;
    dt_fn_go(DTF_ERASEI);
}
/* ENTER on a song function: stopped, the main loop owns the songs */
static void dt_song_enter(uint32_t f)
{
    ds_song_t *t = &dsm.s[ui.dt_song];
    const uint32_t end = ds_end(t);
    uint32_t i;
    switch (f) {
    case DTF_BUILD:
        ui.dt_step = 0;
        ui.dt_pend = 0;
        dt_fn_go(DTF_BPAT);
        break;
    case DTF_BPAT:                           /* a value in: that step, the next; none: out */
        if (!ui.dt_pend) {
            dt_fn_go(DTF_SONG);
            break;
        }
        if (ui.dt_step == end && end + 1u < DS_NSTEP)   /* (the end moves on) */
            t->step[end + 1u] = DS_END;
        if (ui.dt_step < DS_NSTEP - 1u || t->step[ui.dt_step] != DS_END) {
            t->step[ui.dt_step] = (uint8_t)ui.dt_ent;
            if (ui.dt_step < DS_NSTEP - 1u)
                ui.dt_step++;
        }
        ui.dt_pend = 0;
        dq.dirty = 1;
        dt_show(DTS_FN);
        break;
    case DTF_BVOL:
    case DTF_BTEMPO:
        if (ui.dt_pend && f == DTF_BTEMPO && !ui.dt_step)
            t->tempo = ui.dt_ent ? DQ_TEMPO[ui.dt_ent - 1] : 0;
        else if (ui.dt_pend && (ui.dt_step || f == DTF_BVOL) && ui.dt_step < DS_NSTEP - 1u) {
            if (ui.dt_step == end)
                t->step[end + 1u] = DS_END;
            t->step[ui.dt_step] = (uint8_t)((f == DTF_BVOL ? DS_VOL : DS_TEMPO) | ((uint32_t)ui.dt_ent & 0x1Fu));
            ui.dt_step++;
        }
        ui.dt_pend = 0;
        dq.dirty = 1;
        dt_fn_go(DTF_BPAT);
        break;
    case DTF_BINS:                           /* a blank step here (filled, or ignored as it plays) */
        if (end + 1u < DS_NSTEP) {
            for (i = end + 1u; i > ui.dt_step; i--)
                t->step[i] = t->step[i - 1u];
            t->step[ui.dt_step] = DS_EMPTY;
            dq.dirty = 1;
        }
        dt_fn_go(DTF_BPAT);
        break;
    case DTF_BDEL:
        if (ui.dt_step < end) {
            for (i = ui.dt_step; i + 1u < DS_NSTEP; i++)
                t->step[i] = t->step[i + 1u];
            t->step[DS_NSTEP - 1u] = DS_END;
            dq.dirty = 1;
        }
        dt_fn_go(DTF_BPAT);
        break;
    default:
        break;
    }
}
static void dt_open(uint32_t g, uint32_t k);
static void dt_button(uint32_t k)
{
    uint32_t f = ui.dt_fn;
    switch (k) {
    case B_EDIT:                             /* the Channel pages: the selected drum's, then the next drum; a new page only at
                                              * the next channel */
        if (DCH_PAGE(ui.page)) {
            const uint32_t c = DT_CH[ui.dt_sel];
            ui.dt_sel = (uint8_t)((ui.dt_sel + 1u) % NDT);
            if (DT_CH[ui.dt_sel] == c) {
                ui.redraw = 1;
                break;
            }
        }
        dt_open(PG_DCH1 + DT_CH[ui.dt_sel], k);
        break;
    case B_SEQ:                              /* the 400's SELECT PATTERN FUNCTIONS: running in RECORD MODE, round what's
                                              * used in the loop (Record, Erase Instrument, Error Correct, and Swing, ours);
                                              * stopped, RECORD MODE and those two arm it */
        zoom.fn_at = ms_stamp();         /* (each press: the camera on the function lit) */
        zoom.fn_ok = 0;
        if (ui.page != PG_DPAT) {            /* first, its page: the list as it is (from the songs', the number) */
            ui.dt_pend = 0;
            if (f >= DTF_SONG)
                dt_fn_go(DTF_PAT);
            dt_open(PG_DPAT, k);
        } else
            dt_list(dt_seq_next(f));
        break;
    case B_ARP:                              /* its SELECT SONG FUNCTIONS (BUILD MODE: its own five); not while it runs: only
                                              * the number */
        ui.dt_pend = 0;
        zoom.fn_at = ms_stamp();
        zoom.fn_ok = 0;
        if (ui.page != PG_DSONG) {           /* first, its page: the list as it is (from the patterns', the number) */
            if (f < DTF_SONG) {
                if (!dq.run)
                    dq.rec = DQR_OFF;
                ui.dt_tgt = ui.dt_song < DS_NSONG ? ui.dt_song : 0;
                dt_fn_go(DTF_SONG);
            }
            dt_open(PG_DSONG, k);
        } else if (dq.run || f >= DTF_BPAT)
            dt_fn_go(dt_arp_next(f));
        else {
            if (f < DTF_SONG)
                dq.rec = DQR_OFF;
            ui.dt_tgt = ui.dt_song < DS_NSONG ? ui.dt_song : 0;
            dt_fn_go(dt_arp_next(f));
        }
        break;
    case B_SEL:                              /* its ENTER; what the two digits do on the 400: erase, copy or append
                                              * (stopped), back at the number */
        if (dq.run)
            break;
        if (f == DTF_COPYS)
            dt_copy_song();
        else if (f == DTF_ERASES) {          /* (its target's, whichever song is shown: 99's too) */
            dsong_clear(&dsm.s[ui.dt_tgt]);
            dq.dirty = 1;
            dt_fn_go(DTF_SONG);
        } else if (f >= DTF_SONG && ui.dt_song < DS_NSONG)
            dt_song_enter(f);
        else if (f == DTF_ERASEP) {
            dq_cmd(DQC_ERASE, ui.dt_tgt, 0);
            dt_fn_go(DTF_PAT);
        } else if (f == DTF_COPYP)
            dt_copy();
        break;
    case B_PLAY:                             /* RUN/STOP: an empty pattern won't run but in RECORD MODE; a function that
                                              * needs it stopped gives way to the number. TRANSPORT off, the piano's
                                              * part playing: the drums alone stopped (hushed, the clock on for it) and
                                              * started again on its beat */
        if (dq.run && dq.hush) {
            dq_cmd(DQC_HUSH, 0, 0);
            app_say("DRUMS", "PLAYING");
        } else if (dq.run && set.dtrans_off && (pq_sounds(0) || pq_sounds(1))) {
            dq_cmd(DQC_HUSH, 1, 0);
            app_say("DRUMS", "STOPPED");
        } else if (dq.run)
            dq_cmd(DQC_STOP, 0, 0);
        else if (f >= DTF_SONG) {            /* song functions lit: the song (BUILD MODE: ENTER out first) */
            if (f >= DTF_BPAT)
                dt_refuse("Press SEL to leave Build");
            else if (ui.dt_song >= DS_NSONG || !ds_end(&dsm.s[ui.dt_song]))
                dt_refuse("That song is empty");
            else {
                ui.dt_fn = DTF_SONG;
                pq_both_manuals();
                dq_cmd(DQC_SONG, ui.dt_song, 0);
            }
        } else if (ui.dt_pat < DQ_NPAT && (dq.rec || dqm.pat[ui.dt_pat].n || pq_n(ui.dt_pat))) {
            if (f > DTF_SWING && f < DTF_ROLL)
                ui.dt_fn = DTF_PAT;
            pq_both_manuals();
            dq_cmd(DQC_RUN, ui.dt_pat, 0);
        }
        break;
    case B_SAVE:                             /* the drums' memory (a flash write stops the audio a moment: stopped) */
        if (dq.run)
            dt_refuse("Stop first");
        else if (dq_save() == 0)
            app_say("DRUMS", "SAVED");
        else
            app_say("SAVE", "FAILED");
        break;
    case B_OCTDN:                            /* TEMPO, SLOWER and FASTER (the one clock's, MIDI's while it leads) */
    case B_OCTUP:
        if (!dq.run && (ui.btn_in & DT_BOTH_OCT) == DT_BOTH_OCT) {   /* both, stopped: the 400's INC + DEC, % memory remaining
                                              * on the left display while held; the first one's step undone */
            static char t[20];
            if (ui.btn >> (k == B_OCTUP ? B_OCTDN : B_OCTUP) & 1u) {
                dt.tempo = ui.dt_oct_tempo;
                dq.dirty = ui.dt_oct_dirty;
            }
            ui.dt_show = DTS_NONE;
            t[0] = 0;
            int_text((int32_t)dt_mem_free(), t), text_cat(t, "% memory free");
            dt_refuse(t);
            break;
        }
        ui.dt_oct_tempo = dt.tempo;
        ui.dt_oct_dirty = dq.dirty;
        dt_tempo_step(k == B_OCTUP ? 1 : -1);
        break;
    case B_FX:                               /* the mods, then the plates with more to read */
        page_go(ui.page == PG_DMOD ? PG_DPINFO : ui.page == PG_DPINFO ? PG_DSINFO : PG_DMOD);
        break;
    case B_ENV:                              /* the pattern's length, straight there: its bars, again its time signature */
        if (dq.run)
            dt_refuse("Stop to change length");
        else if (ui.dt_pat < DQ_NPAT) {
            dt_list(f == DTF_MEAS ? DTF_TIME : DTF_MEAS);
            if (dqm.pat[ui.dt_pat].n)
                dt_refuse("Has notes: erase to change");
        }
        break;
    case B_GLO:                              /* the settings the two share, from the drums' own (no DUMP: only the
                                              * synth's so far) */
        page_go(dt_glo_next(ui.page));
        break;
    default:
        break;
    }
    ui.redraw = 1;
}

static int dt_blink(void) { return dq.run && dt_pos < 4.0f; }   /* the 400's blink on each loop's first beat */
/* REC's light: recording, steady (PLAY has the beat); erasing, two quick pulses each beat (stopped: on the clock's time) */
static float dt_beat_phase(void)             /* where in its beat the running pattern is, 0..1 */
{
    const dq_pat_t *p = &dqm.pat[dq.cur < DQ_NPAT ? dq.cur : 0];
    const float bt = (float)(96u / DQ_BEAT[p->beat]), b = dt_pos / bt;
    return b - (float)(uint32_t)b;
}
static int dt_play_light(void) { return dq.run && !dq.hush && dt_beat_phase() < 0.3f; }   /* PLAY: the tempo, a pulse each beat */
static int dt_rec_light(void)
{
    float ph;
    if (dq.rec != DQR_ERASE)
        return dq.rec == DQR_REC;
    ph = dq.run ? dt_beat_phase() : (float)(plat_ms() % 600u) / 600.0f;
    return ph < 0.12f || (ph >= 0.24f && ph < 0.36f);
}
static void hold_step(uint32_t btn)
{
    if (!ui.hold_live)
        return;
    if (!(btn >> ui.hold_k & 1u)) {
        ui.hold_live = 0;
        hold_tap(ui.hold_k);
    } else if (plat_ms() - ui.hold_at >= HOLD_MS) {
        ui.hold_live = 0;
        if (ui.hold_k == B_HOME)
            key_lock();
        else if (ui.hold_k == B_REC && ui.drum) {
            dt_rec_erase();
            if (dq.rec == DQR_ERASE)
                hint_show(B_REC);
        }
        else if (ui.hold_k == B_EDIT && ui.b3 && ORGAN_PAGE(ui.page))   /* (the organ's: the manual's other preset
                                              * key, A# or B) */
            organ_ab();
        else if (ui.hold_k == B_SEL && ui.b3)   /* (the organ's: its other manual) */
            organ_manual();
        else if (ui.hold_k == B_EDIT)
            randomize();
        else if (ui.hold_k == B_ARP && ui.b3)   /* (the organ's: its Leslie's brake) */
            organ_brake();
        else if (ui.hold_k == B_REC && (ui.rmi || ui.b3 || ui.page == PG_HOME))
            pq_erase_hold();
        else if (ui.hold_k == B_SEQ && (ui.rmi || ui.b3 || ui.page == PG_HOME)) {   /* (the piano's, the organ's, BASS
                                              * HOME's: the pattern's part, whole) */
            if (pq_target() < DQ_NPAT) {
                pq_cmd(PQC_CLEAR, pq_target() | pq_mine() << 8);   /* (the organ's: the manual played's notes alone) */
                app_say(pq_who(), "CLEARED");
            }
        } else if (ui.hold_k == B_PLAY) {      /* (the part's last pass taken back) */
            pq_cmd(PQC_UNDO, pq_mine());     /* (the organ's: the manual played's notes alone) */
            app_say(pq_p == PQ_PIANO ? "PIANO" : pq_who(), "LAST PASS UNDONE");
        }
        else if (ui.hold_k == B_REC)         /* (the drums' alone: the synth's REC acts on release) */
            ;
        else if (ui.hold_k != B_GLO) {
            afx_on = (uint8_t)!afx_on;
            app_say("AFX", OFF_ON[afx_on]);
        } else if (RND_PAGE(ui.page))
            page_go(PG_GMIDI);
        else {                               /* the RND pages (bs2_rnd.c), the synth asked how it is as they open;
                                              * their splash first (rsplash_draw) */
            rnd_ask();
            page_go(PG_GRND);
            rsplash_until = plat_ms() + RSPLASH_MS;
        }
    }
}

/* the buttons that do something in this mode (the rest dark, not glowing): the bass's and the drums' every one; the
 * piano's SEL, SAVE, HOME, GLO, REC, PLAY, SEQ and the octaves; the Space Echo's SEL, HOME, GLO, REC and the octaves
 * (rmi_button, se_button: the others only say so). An RND page's: every one (the bass's, there) */
static uint32_t btn_live(void)
{
    const uint32_t all = (1u << NB) - 1u, oct = 1u << B_OCTDN | 1u << B_OCTUP,
                   both = 1u << B_SEL | 1u << B_HOME | 1u << B_GLO | 1u << B_REC | oct;
    if (MIX_PAGE(ui.page))                   /* (MIX HOME's: SEL its panels, FX MIX REVERB, HOME, GLO, REC; the octaves only for the keys a lock
                                              * holds to an instrument) */
        return 1u << B_SEL | 1u << B_FX | 1u << B_HOME | 1u << B_GLO | 1u << B_REC | 1u << B_PLAY | (ui.klock && ui.klock != KI_MIX + 1u ? oct : 0u);   /* (REC: the motion
                                              * recorder's) */
    if (!ui.rmi || ui.drum || RND_PAGE(ui.page))
        return all;
    return ui.se ? both : both | 1u << B_SAVE | 1u << B_PLAY | 1u << B_SEQ;
}
/* plat_leds, with the glow on btn_live's only: PLAY green, red while it records */
static void leds_out(uint32_t buttons, uint32_t keys)
{
    const uint32_t play = 1u << B_PLAY;
    uint32_t b = buttons, dim = btn_live() & ~buttons;
    if (!((ui.drum && dq.rec) || ((ui.rmi || ui.b3) && pq.rec))) {
        b = (b & ~play) | (buttons & play ? LED_PLAY_GREEN : 0u);
        dim = (dim & ~play) | (dim & play ? LED_PLAY_GREEN : 0u);
    }
    plat_lights(b, keys, dim, 0, 2);
}

static void input(void)
{
    pq_part(ui.b3 ? PQ_ORGAN : !ui.rmi && !ui.drum && !ui.se ? PQ_BASS : PQ_PIANO);   /* (the part REC and PLAY act on:
                                              * the organ's in its mode, the bass's in its, else the piano's) */
    uint32_t keys, btn = plat_buttons(), k, lit, below, above, mid, mid_b;
    const uint32_t ki = key_inst();          /* (who the keys play) */
    static uint8_t mid_was;                  /* (the lights' middle level set last time: let go once) */
    int32_t e;
    touch_poll();                            /* the sensed keys' presses, velocities and pressure */
    keys = touch_keys();
    for (k = 0; k < NKEYS; k++) {            /* key 0 is F3 (MIDI 53) */
        uint32_t bit = 1u << k, v;
        int32_t note = 53 + (int32_t)k + 12 * set.octave;
        if ((keys & bit) && !(ui.keys & bit)) {
            v = vel_curve(touch_vel(k));
            ui.vel[k] = (uint8_t)v;
            ui.prs[k] = 0;
            ui.last_key = (int32_t)k;
            if (ki == KI_MIX) {              /* MIX HOME's: its mutes and solos (locked there: on any page) */
                ui.mkeys |= bit;
                mix_key(k);
                continue;
            }
            if (ki == KI_DRUM) {             /* Drum Something's: its instruments (dt_key) */
                dt_key(k, v, keys);
                continue;
            }
            if (ki == KI_ORGAN) {            /* the organ's: its notes (out on its channel) */
                const uint32_t oc = ui.olower ? l_ch(set.b3_lchan) : o_ch(set.b3_chan);   /* (the manual SEL held
                                              * chose) */
                ui.okeys |= bit;
                ui.olow = ui.olower ? ui.olow | bit : ui.olow & ~bit;
                fifo_put(&keyq, b3_key(ui.olower, (uint32_t)clamp(note, 0, 127)) | v << 8 | KEYQ_B3);
                ui.och[k] = (uint8_t)(oc == CH_ALL ? 1u : oc);
                key_send(0x90u, (uint32_t)note, v, ui.och[k]);
                continue;
            }
            if (ki == KI_PIANO) {            /* the RMI's: its notes (out on its channel, GLO RMI's) */
                ui.rkeys |= bit;
                fifo_put(&keyq, (uint32_t)note | v << 8 | KEYQ_RMI);
                ui.och[k] = (uint8_t)(set.rmi_chan == CH_ALL ? 1u : set.rmi_chan);
                key_send(0x90u, (uint32_t)note, v, ui.och[k]);
                continue;
            }
            if (set.local)                   /* (LOCAL off: MIDI out alone) */
                fifo_put(&keyq, (uint32_t)note | v << 8);
            if (seq_rec)
                step_enter((uint32_t)note);
            ui.och[k] = (uint8_t)(set.chan == CH_ALL ? 1u : set.chan);
            key_send(0x90u, (uint32_t)note, v, ui.och[k]);
        } else if (!(keys & bit) && (ui.keys & bit) && (ui.mkeys & bit))   /* (a mute's or a solo's key: nothing) */
            ui.mkeys &= ~bit;
        else if (!(keys & bit) && (ui.keys & bit)) {
            ui.prs[k] = 0;
            if (k == DT_ROLL_KEY) {          /* (in either mode: HOME may have left the drums while it rolled) */
                dq_cmd(DQC_ROLLOFF, 0, 0);
                mo_roll(MO_ROLL, 0);
            }
            fifo_put(&keyq, (ui.okeys & bit ? b3_key((ui.olow & bit) != 0u, (uint32_t)clamp(note, 0, 127)) : (uint32_t)note)
                            | (ui.rkeys & bit ? KEYQ_RMI : 0u) | (ui.okeys & bit ? KEYQ_B3 : 0u));   /* (LOCAL
                                              * turned off while it was held: still let go; the RMI's or the organ's,
                                              * its: the mode may have changed) */
            ui.rkeys &= ~bit;
            ui.okeys &= ~bit;
            key_send(0x80u, ui.dno[k] ? ui.dno[k] : (uint32_t)note, 0, ui.och[k]);
            ui.och[k] = ui.dno[k] = 0;
        } else if ((keys & bit) && touch_pressure(k) != ui.prs[k]) {   /* pressure: poly aftertouch */
            ui.prs[k] = touch_pressure(k);
            ui.redraw = 1;
            if (set.at_out && !ui.dno[k])
                key_send(0xA0u, (uint32_t)note, ui.prs[k], ui.och[k]);
        }
    }
    {                                        /* the bass's pressure (AFTERTOUCH): its held keys' most (the piano's or
                                              * the organ's too by KEYS FROM, its K4) */
        uint32_t m = 0, mo = 0, mr = 0;
        for (k = 0; k < NKEYS; k++)
            if (!(keys >> k & 1u))
                ;
            else if (ui.rkeys >> k & 1u)
                mr = ui.prs[k] > mr ? ui.prs[k] : mr;
            else if (ui.okeys >> k & 1u)
                mo = ui.prs[k] > mo ? ui.prs[k] : mo;
            else
                m = ui.prs[k] > m ? ui.prs[k] : m;
        at_okeys = mo;
        mo = set.at_from & AT_ORGAN ? mo : 0u;
        mr = set.at_from & AT_PIANO ? mr : 0u;
        m = mr > m ? mr : m;
        at_keys = ki == KI_DRUM || ki == KI_MIX || !set.local ? 0u : mo > m ? mo : m;
    }
    {                                        /* the organ's CANCEL: while EDIT and OCT- are held, the manual's keys none;
                                              * a motion loop playing moves it too (MO_OCAN), so the hand's at its
                                              * edges alone then */
        static uint8_t was;
        const uint32_t c = ui.b3 && ORGAN_PAGE(ui.page) && (btn >> B_EDIT & 1u) && (btn >> B_OCTDN & 1u) ? 1u << ui.olower : 0u,
                       o = mo_run && mo.len ? (c != was ? (ui.ocan & ~was) | c : ui.ocan) : c;
        was = (uint8_t)c;
        if (o != ui.ocan)
            ui.redraw = 1;
        ui.ocan = (uint8_t)o;
    }
    ui.btn_in = btn;
    for (k = 0; k < NB; k++) {               /* a button pressed: its name, and what it does here */
        uint32_t bit = 1u << k;
        const char *said;
        if (!(btn & bit) || (ui.btn & bit))
            continue;
        rsplash_until = 0;                   /* (the RND splash: over) */
        ui.mpan_at = ui.mpan_at ? 1u : 0u;   /* (the camera's pan: over, app_frame's next look) */
        if (zoom.home == ZH_OPEN) {          /* (a press as it dives: there at once) */
            zoom.z = 0;
            page_go(zoom.g);
        }
        zoom_close_end();
        zoom.settle = 0;
        if (ui.b3 && ORGAN_PAGE(ui.page) && (btn >> B_EDIT & 1u) && (k == B_OCTDN || k == B_OCTUP)) {   /* EDIT +
                                              * OCT: the organ's preset keys, OCT+ A#+B, OCT- CANCEL while held (EDIT's
                                              * own tap and hold let go) */
            if (ui.hold_live && ui.hold_k == B_EDIT)
                ui.hold_live = 0;
            if (k == B_OCTUP)
                organ_both();
            else
                o_manual_say();
            continue;
        }
        if (ui.hold_live && ui.hold_k == B_REC && (k == B_OCTDN || k == B_OCTUP)) {   /* REC + OCT-/+: the motion
                                              * recorder, REC's own tap and hold let go (no hint: the motion's said) */
            ui.hold_live = 0;
            mo_cmd(k == B_OCTUP);
            continue;
        }
        if (ui.save_to && k != B_SAVE) {   /* (saving: another button lets it go, and does
                                              * nothing else) */
            ui.save_to = 0;
            app_say("SAVE", "CANCELLED");
            continue;
        }
        hint_show(k);                        /* (Hints: what it does, from the page it's pressed on) */
        said = ui.hint;
        if (k == B_SEL && ui.page == PG_GCONN)   /* GLO CONNECT's, in any mode: PROX calibrated */
            prox_cal();
        else if (k == B_SEL && ui.page == PG_GAUD)   /* GLO AUDIO's, in any mode: Bluetooth audio */
            bta_button();
        else if (MIX_OWN() && k != B_HOME && k != B_GLO && k != B_REC && k != B_OCTDN && k != B_OCTUP)
            mix_button(k);                   /* (REC: its hold, the motion recorder's REC + OCT-/+) */
        else if (ui.drum && k != B_HOME && k != B_REC && k != B_GLO
            && !(RND_PAGE(ui.page) && (k == B_SEL || k == B_FX || k == B_SAVE)))   /* (the RND pages keep their own) */
            dt_button(k);
        else if (ui.se && k != B_HOME && k != B_REC && k != B_GLO && k != B_OCTDN && k != B_OCTUP && !RND_PAGE(ui.page)
                 && ui.page != PG_GDUMP)
            se_button(k);
        else if (ui.b3 && k != B_HOME && k != B_REC && k != B_PLAY && k != B_SEQ && k != B_GLO && k != B_OCTDN && k != B_OCTUP && k != B_ARP
                 && !((k == B_SEL || k == B_EDIT) && ORGAN_PAGE(ui.page))   /* (on its pages, their holds: hold_step) */
                 && !RND_PAGE(ui.page) && ui.page != PG_GDUMP)
            o_button(k);
        else if (ui.rmi && k != B_HOME && k != B_REC && k != B_GLO && k != B_OCTDN && k != B_OCTUP && k != B_PLAY
                 && k != B_SEQ && !RND_PAGE(ui.page) && ui.page != PG_GDUMP)
            rmi_button(k);
        else if (k == B_ARP || k == B_SEQ || k == B_GLO || k == B_REC || k == B_HOME || k == B_EDIT
                 || ((ui.rmi || ui.b3 || ui.page == PG_HOME) && k == B_PLAY)   /* (the piano's, the organ's, BASS HOME's
                                              * part: not the bass's sequence) */
                 || (ui.b3 && k == B_SEL && ORGAN_PAGE(ui.page))) {   /* on release, or once held
                                              * HOLD_MS (hold_step) */
            ui.hold_k = (uint8_t)k;
            ui.hold_live = 1;
            ui.hold_at = plat_ms();
        } else if (k == B_OCTDN)
            octave_step(-1);
        else if (k == B_OCTUP)
            octave_step(1);
        else if (seq_rec && ui.page == PG_SEQ && k == B_FX)   /* recording, on SEQ: FX a rest (the Bass Station
                                              * II's REST), SEL the step before legato (its LEGATO); elsewhere their
                                              * own, so REC left on doesn't take them */
            step_enter(SEQ_REST);
        else if (seq_rec && ui.page == PG_SEQ && k == B_SEL)
            step_legato();
        else if (k == B_SEL && ui.page == PG_GDUMP)   /* GLO DUMP's: the sound out as a Bass Station II patch dump */
            sysex_send();
        else if (k == B_SEL && ui.page == PG_RPAT)   /* every lock let go */
            rnd_free_all();
        else if (k == B_SEL && ui.page == PG_GRND) {   /* the synth asked again */
            rnd_ask();
            app_say("RND", "ASKED");
        } else if (k == B_SEL)                   /* the MASTER: you select a patch there; again, its mod: the name */
            sect_open(ui.page == PG_PATCH ? PG_NAME : PG_PATCH, k);
        else if (k == B_SAVE && ui.page == PG_GRND)   /* the seed shown into its slot */
            rnd_store();
        else if (k == B_SAVE)
            save_button();
        else if (k == B_ENV || k == B_LFO || k == B_EDIT)   /* their section's next page (tap_page; Env Select
                                                  * stays as it is: SELECT's) */
            sect_open(tap_page(k), k);
        else if (k == B_PLAY) {              /* the sequence (the arp on, in PLAY) at its own key, or stopped */
            uint32_t run = !seq_playing();
            seq_auto = (uint8_t)run;
            if (run && (!patch.arp_on || patch.arp_mode != ARP_PLAY)) {
                patch.arp_on = 1;
                patch.arp_mode = ARP_PLAY;
                set_dirty = 1;
            } else if (!run && patch.arp_on) {
                patch.arp_on = 0;
                set_dirty = 1;
            }
            if (set.clk_out && !ext_clock())  /* (SEND CLK: start or stop to what follows the clock) */
                plat_midi_send(0x0Fu | (run ? 0xFAu : 0xFCu) << 8, TO_USB | TO_BLE);
            app_say("SEQ", run ? "PLAY" : "STOP");
        } else if (k == B_FX && ui.page == PG_GDUMP)   /* every slot's */
            sysex_dump_all();
        else if (k == B_FX && ui.page == PG_GRND)    /* the seed shown, as the RND Synth's SysEx */
            rnd_send();
        else if (k == B_FX)                      /* the filters, LFO 2 on them, the effects, the group's mods */
            sect_open(tap_page(k), k);
        else {
            app_say("BUTTON", BTN_NAME[k]);
        }
        if (ui.hint == said && (k == B_ENV || k == B_LFO || k == B_EDIT || k == B_FX || (ui.drum && (k == B_ARP || k == B_SEQ))))   /* (a section's:
                                                  * its hint again from the page it went to, the next tap's; what a button
                                                  * refused stays) */
            hint_show(k);
    }
    prox_step();                             /* (before the motion's look: PROX's moves a hand's) */
    mo_step();
    hold_step(btn);
    if (ui.dt_was && !dq.run) {              /* stopped (STOP, or an empty cue): out of RECORD MODE, the number */
        dq.rec = DQR_OFF;
        dq.full = 0;
        if (ui.dt_fn < DTF_SONG)
            ui.dt_fn = DTF_PAT;
        ui.redraw = 1;
    }
    if (ui.dt_was != dq.run && set.clk_out && !ext_clock())   /* (SEND CLK: the drums the master, start and stop out) */
        plat_midi_send(0x0Fu | (dq.run ? 0xFAu : 0xFCu) << 8, TO_USB | TO_BLE);
    if (ui.dt_was != dq.run && !set.dtrans_off      /* (not the sequence over the bass's part: recording it, or its
                                              * notes in the pattern) */
        && !(dq.run && (pq_[PQ_BASS].rec || pq_live(PQ_BASS, dq.cur, pq_[PQ_BASS].mute))))
        dt_bass_transport(dq.run);
    ui.dt_was = dq.run;
    dq.sel = ui.dt_pat;
    dq.sel_song = ui.dt_fn >= DTF_SONG && ui.dt_song < DS_NSONG && ds_end(&dsm.s[ui.dt_song]) ? ui.dt_song : DQ_NONE;
    {                                        /* the drums' keys held: what Erase Instrument takes out as it passes */
        uint32_t h = 0;
        for (k = 0; k < NDT; k++)
            if (ui.drum && keys >> DT_PAD[k] & 1u)
                h |= 1u << k;
        dq.held = h;
    }
    if (dt_cc_last) {                        /* the drums' CCs: from their HOME, Knob Zoom's dive to the drum's channel */
        const uint32_t c = dt_cc_last;
        dt_cc_last = 0;
        ui.redraw = 1;
        if (ui.drum && !set.zoom_off && (ui.page == PG_DHOME || zoom.home))
            zoom_dt_cc(c);
    }
    for (k = 0; k < NE; k++) {               /* an encoder turned (physical k): what it sets, and its count */
        char t[12];
        uint32_t l;
        if ((e = plat_enc((int)k)) == 0)
            continue;
        ui.turns[k] += e;
        rsplash_until = 0;
        ui.mpan_at = ui.mpan_at ? 1u : 0u;
        if (zoom.home == ZH_OPEN) {          /* (a section's page on its way: there at once, the knob's) */
            zoom.z = 0;
            page_go(zoom.g);
        }
        zoom_close_end();
        if (ui.save_to && k == EN_PRESET) {  /* (saving: PRESET the slot it stores to, on any page) */
            save_pick(e);
            continue;
        }
        if (ui.page == PG_MMAS && enc_logical(k) >= EN_K1 && enc_logical(k) <= EN_K4)
            continue;                        /* (MIX MASTER: K1-K4 nothing, no pop-up; only SELECT and the FM-1's knob) */
        if (home_knob(k)) {
            home_knob_turn(k, e);
            continue;
        }
        if ((l = enc_logical(k)) >= NE)      /* (none on this page) */
            continue;
        ui.turned_at[l] = plat_ms();
        zoom.fn_at = 0;                      /* (a knob: the camera on it) */
        zoom.home = ZH_NONE;                 /* (HOME's CC's page: kept, the user's now) */
        ui.map_until = ui.hint_until = 0;    /* (a knob turned: the map goes, and a button's hint; its value stays) */
        zoom.settle = 0;
        ui.last_enc = (uint8_t)l;
        ui.val_until = pop_until();
        ui.redraw = 1;
        if (l == EN_ALGO && FM1B_BT_AUDIO && ui.page == PG_GAUD)
            bta_turn(e);
        else if (l == EN_ALGO && FM1B_BLE_CENTRAL && ui.looking && ui.page == PG_GCONN) {
            btdev_choose(btdev_pick() + e);
            ble_device_say();
        } else if (knob_turn(l, e)) {
            knob_text(l, t);
            app_say(knob_title(l), t);
        }
    }
#if PROF_TIMING
    {                                        /* the render's parts, every 2 s: "P B W F" the first core's, "R O X" the
                                              * second's, "c o l a d" B's, each now/most % of a block */
        static uint32_t at;
        if (plat_ms() - at >= 2000u && prof_nb) {
            static const char K[19] = {'P', 'B', 'W', 'F', 'R', 'O', 'X', 'c', 'v', 'l', 'a', 'd', 'g', 's', 'L', 't', 'p', 'r', 'M'};
            static const uint8_t LN[19] = {0, 0, 0, 0, 1, 1, 1, 2, 2, 2, 3, 3, 4, 4, 4, 5, 5, 5, 6};   /* (each line 23 characters at most) */
            char t[7][24], *q;
            uint32_t k;
            at = plat_ms();
            for (k = 0; k < 19u; k++) {
                const int first = !k || LN[k] != LN[k - 1u];
                q = t[LN[k]] + (first ? 0 : __builtin_strlen(t[LN[k]]));
                if (first)
                    *q = 0;
                q[0] = K[k], q[1] = 0;
                int_text((int32_t)(prof_sum[k] / prof_nb), q + 1);
                text_cat(q, "/");
                int_text((int32_t)prof_pk[k], q + __builtin_strlen(q));
                text_cat(q, " ");
                prof_sum[k] = prof_pk[k] = 0;
            }
            prof_nb = 0;
            app_say(t[0], t[1]);
            app_say(t[2], t[3]);
            app_say(t[4], t[5]);
            app_say(t[6], "");
            {                                /* the worst block of the 2 s, all its parts at once: "Z" its whole (the
                                              * first core's), then as above; n the RMI's voices, w the organ's wheels */
                static const uint8_t WK[18] = {0, 1, 2, 3, 4, 19, 5, 6, 7, 9, 12, 13, 15, 16, 20, 21, 22, 23};
                static const char WC[18] = {'Z', 'P', 'B', 'W', 'F', 'M', 'R', 'O', 'X', 'v', 'd', 'g', 'L', 't', 'n', 'w',
                                            's', 'e'};
                char w[4][24];
                for (k = 0; k < 18u; k++) {
                    const uint32_t ln = k < 6u ? 0u : k < 11u ? 1u : k < 16u ? 2u : 3u, ix = WK[k];
                    const uint32_t v = prof_wst[ix];
                    q = w[ln] + (k == 0u || k == 6u || k == 11u || k == 16u ? 0 : __builtin_strlen(w[ln]));
                    q[0] = WC[k], q[1] = 0;
                    int_text((int32_t)v, q + 1);
                    text_cat(q, " ");
                }
                {                            /* (and the dropouts since the start: "x") */
                    char *const q3 = w[3] + __builtin_strlen(w[3]);
                    q3[0] = 'x';
                    int_text((int32_t)plat_xruns(), q3 + 1);
                }
                app_say(w[0], w[1]);
                app_say(w[2], w[3]);
                prof_ble(w[0], w[1]);
                prof_ble(w[2], w[3]);
                memset(prof_wst, 0, sizeof prof_wst);
            }
        }
    }
#endif
    if (ui.b3) {                             /* (the organ's swell pedal moving: its head's) */
        static uint8_t sw = 127;
        static uint32_t up;                  /* (and the keys on its upper manual's roll) */
        if (o_swell != sw && ORGAN_PAGE(ui.page))
            sw = o_swell, ui.redraw = 1;
        if (o_up_roll() != up)
            up = o_up_roll(), ui.redraw = 1;
    }
    if (ui.page == PG_OLES && ui.oles != 2u && ui.oles != 3u) {   /* (ORGAN LESLIE: its rotors turning, 25 frames a
                                              * second) */
        static uint32_t at;
        if (plat_ms() - at >= 40u) {
            at = plat_ms();
            ui.redraw = 1;
        }
    }
    {                                        /* saving: the display's blink (slot_disp) */
        static uint8_t blink;
        const uint8_t b = ui.save_to && plat_ms() / SAVE_BLINK_MS & 1u;
        if (b != blink) {
            blink = b;
            ui.redraw = 1;
        }
    }
    if (patch.arp_mode != ui.mode) {         /* REC from its start: the next note a new sequence */
        ui.mode = patch.arp_mode;
        ui.rec_n = 0;
    }
    if (!patch.arp_on || patch.arp_mode != ARP_PLAY)   /* (PLAY's own start ends with the arp's PLAY) */
        seq_auto = 0;
    while (fifo_get(&recq, &k))              /* MIDI in's notes while recording */
        if (seq_rec)
            step_enter(k);
    while (fifo_get(&ccq, &k))               /* MIDI in's CCs on CC CHAN, and the bass's Program Changes */
        if (k & CCQ_PC)
            patch_pc(k & 0x7Fu);
        else if (k & CCQ_ORGAN)
            organ_cc(k & 0x7Fu, k >> 8 & 0x7Fu);
        else if (k & CCQ_DRUM)
            dt_roll_cc(k & 0x7Fu, k >> 8 & 0x7Fu, k >> 18);
        else
            cc_apply(k & 0x7Fu, k >> 8 & 0x7Fu, (k & CCQ_ECHO) != 0);
    if (keys != ui.keys || btn != ui.btn)
        ui.redraw = 1;
#if FM1B_BT_AUDIO
    if (ui.page == PG_GAUD) {                /* (GLO AUDIO: Bluetooth audio's state and list as they change) */
        static uint32_t was;
        uint32_t kn, now = (uint32_t)plat_bta_state() << 8 | bta_count(&kn);
        if (now != was)
            ui.redraw = 1;
        was = now;
    }
#endif
    ui.keys = keys;
    ui.btn = btn;
    quiet_step();
    if (!backup_held)
        bank_in_step();
    if (!backup_held)
        seq_keep(0);
    if (!backup_held)
        glo_keep();
    rnd_step();
    {                                        /* the mode's instrument's notes sounding (MIDI in, its part): the
                                              * organ's, on ORGAN HOME and DRAWBARS its upper manual's on its own roll
                                              * and the lower's on these; elsewhere the manual played's */
        const int roll = key_inst() == KI_ORGAN && ui.b3 && (ui.page == PG_OHOME || ui.page == PG_OBARS);
        uint32_t b, a, ol = roll ? notes_lit(b3_dn[0], &b, &a) : 0u;
        if (ol != ui.olit)
            ui.redraw = 1;
        ui.olit = ol;
        lit = notes_lit(key_inst() == KI_ORGAN ? b3_dn[roll || ui.olower] : key_inst() == KI_PIANO ? rmi_dn : eng.down,
                        &below, &above);
    }
    mid = 0;
    if (key_inst() == KI_DRUM)
        lit = dt_keys_lit(&mid);
    else if (key_inst() == KI_MIX)           /* (MIX's: its mutes and solos lit, on any page while locked there) */
        lit = mix_lights();
    if (lit != ui.lit)
        ui.redraw = 1;
    ui.lit = lit;
    btn |= mo_light() << B_REC;
    {                                        /* GLO: a slow pulse while Bluetooth has a link (a device joined, or a
                                              * computer or phone listening): glow, half, lit, half, 0.5 s each */
        const uint32_t ph = plat_ms() / 500u % 4u;
        const int bt = !set.ble_off && ((FM1B_BLE_CENTRAL && plat_ble_device() == BLE_DEV_READY) || plat_ble_connected());
        btn |= (uint32_t)(bt && ph == 2u) << B_GLO;
        mid_b = bt && (ph & 1u) ? 1u << B_GLO : 0u;
    }
    if (ui.b3)                               /* (the organ's: SAVE while not saved, ARP its Leslie fast, FX its
                                              * percussion, EDIT its vibrato) */
        leds_out(btn | (organ_dirty() ? 1u << B_SAVE : 0u) | (uint32_t)ui.ofast << B_ARP | organ_lights()
                 | (uint32_t)(dq.run && !(pq.mute >> ui.olower & 1u)) << B_PLAY | (uint32_t)(pq.rec != 0u) << B_REC,
                 keys | lit);                /* (its
                                              * part's PLAY and REC, as the piano's) */
    else if (ui.rmi && !ui.drum)             /* (the piano's part: PLAY lit as it plays, REC as it records) */
        leds_out(btn | (dq.dirty ? 1u << B_SAVE : 0u) | (uint32_t)(dq.run && !pq.mute) << B_PLAY
                  | (uint32_t)(pq.rec != 0u) << B_REC, keys | lit);
    else if (MIX_PAGE(ui.page))               /* (MIX HOME: its keys lit as they play, its mutes and solos: lit; PLAY the
                                              * drums', their beat) */
        leds_out(btn | (uint32_t)dt_play_light() << B_PLAY, keys | lit);
    else if (ui.page == PG_HOME)             /* (BASS HOME: the bass's part, as the piano's) */
        leds_out(btn | (set_dirty ? 1u << B_SAVE : 0u) | (uint32_t)patch.arp_on << B_ARP | (uint32_t)(dq.run && !pq.mute) << B_PLAY
                  | (uint32_t)(pq.rec != 0u) << B_REC | below << B_OCTDN | above << B_OCTUP, keys | lit);
    else if (ui.drum)
        leds_out(btn | (dq.dirty ? 1u << B_SAVE : 0u) | (uint32_t)dt_play_light() << B_PLAY
                  | (uint32_t)dt_rec_light() << B_REC, keys | lit);
    else
        leds_out(btn | (set_dirty ? 1u << B_SAVE : 0u) | (uint32_t)patch.arp_on << B_ARP | (uint32_t)seq_rec << B_SEQ
                  | (uint32_t)seq_rec << B_REC              | (uint32_t)seq_playing() << B_PLAY | below << B_OCTDN | above << B_OCTUP, keys | lit);   /* (OCT-, OCT+: a
                                              * note held out of the keys' reach, that way) */
    if (mid || mid_b || mid_was)             /* (a channel's other keys, GLO's pulse; none: let go once) */
        plat_lights_mid(mid_b, mid);
    mid_was = mid || mid_b;
    ui.dt_mid = mid;
}

void app_input_only(void) { input(); }

/* the screen: a small Bass Station II front panel. At the top the sections, a tab each (the page's lit cyan; ARP
 * and SEQ in cyan while they play), then the page's name (or a message for a moment) and the note. The section's
 * card: a picture of its sound (the waves, the filter's curve, the envelope, the LFO, the rhythm, the steps, the
 * mixer) beside its switches (SELECT, ALGO, PRESET), its knobs K1-K4 under them, each with its value and a slider;
 * what was just turned lit cyan. The keys and the status under it. Matte black, grey cards, Novation's cyan (the
 * Bass Station II panel's own, #3aadec: its bars, the tab you're on, what is live) */
#define P_BG RGB(18, 18, 18)                 /* the panel: matte black */
#define P_CARD RGB(38, 38, 40)               /* a section's card */
#define P_EDGE RGB(64, 64, 68)               /* its edge, a slider's notches */
#define P_LABEL RGB(150, 150, 156)           /* names */
#define P_TEXT RGB(255, 255, 255)            /* values */
#define P_CYAN RGB(58, 173, 236)             /* live: the page, a knob just turned, a curve, a level (#3aadec) */
#define P_AFX P_CYAN                         /* AFX on: its mark */
#define P_CDIM RGB(18, 54, 74)               /* under a curve; a button lit (#12364a) */
#define P_KEYW RGB(206, 206, 210)
#define P_KEYB RGB(10, 10, 10)
/* the firmware's version as shown (the splash, GLO DISPLAY): a release's "v0.6", a development build's the last release
 * and "DEV" ("v0.6 DEV": built after it; BS2_RELEASE bumped with each release) */
#define BS2_RELEASE "0.9.6"
#define VERSION_TEXT (APP_VERSION[0] >= '0' && APP_VERSION[0] <= '9' ? "v" APP_VERSION : "v" BS2_RELEASE " " APP_VERSION)
static void ui_start(void) { ui.page = PG_HOME; }   /* the first page, after the splash: HOME */

/* the tabs: the buttons, each its pages: SEL the MASTER, EDIT the oscillators and the mixer, FX the filters and the
 * effects */
enum { SEC_FX, SEC_SEL, SEC_ENV, SEC_LFO, SEC_ARP, SEC_SEQ, SEC_EDIT, SEC_GLO, NSEC };
static const char *const SEC_NAME[NSEC] = {"FX", "SEL", "ENV", "LFO", "ARP", "SEQ", "EDIT", "GLO"};
static const uint8_t PAGE_SEC[NPAGES] = {[PG_OSC] = SEC_EDIT, [PG_MIX] = SEC_EDIT, [PG_MENV] = SEC_ENV,
                                         [PG_LFO1] = SEC_LFO, [PG_LFO2] = SEC_LFO, [PG_PATCH] = SEC_SEL, [PG_NAME] = SEC_SEL, [PG_RHOME] = NSEC, [PG_OHOME] = NSEC, [PG_OBARS] = SEC_SEL, [PG_OVIB] = SEC_SEL, [PG_OTABS] = SEC_SEL, [PG_OLES] = SEC_SEL, [PG_RSEL] = SEC_SEL, [PG_RVIEW] = SEC_SEL, [PG_SVOICE] = SEC_SEL,
                                         [PG_SHOME] = NSEC, [PG_SIN] = SEC_SEL, [PG_SECHO] = SEC_SEL, [PG_SMOD] = SEC_SEL, [PG_STAPE] = SEC_SEL,
                                         [PG_ARP] = SEC_ARP, [PG_SEQ] = SEC_SEQ, [PG_AENV] = SEC_ENV, [PG_FX] = SEC_EDIT,
                                         [PG_TUNE] = SEC_FX, [PG_FMOD] = SEC_FX,
                                         [PG_EMOD] = SEC_ENV, [PG_EFX] = SEC_FX, [PG_XMOD] = SEC_FX, [PG_AMOD] = SEC_ARP, [PG_HOME] = NSEC,
                                         [PG_GMIDI] = SEC_GLO, [PG_GCC] = SEC_GLO, [PG_GCLK] = SEC_GLO, [PG_GAUD] = SEC_GLO, [PG_GCTL] = SEC_GLO, [PG_GDUMP] = SEC_GLO, [PG_GDISP] = SEC_GLO, [PG_GMO] = SEC_GLO,
                                         [PG_GRND] = SEC_GLO, [PG_RPAT] = SEC_GLO,
                                         [PG_RTRK] = SEC_GLO, [PG_GCONN] = SEC_GLO, [PG_DHOME] = NSEC,
                                         [PG_DCH1] = SEC_EDIT, [PG_DCH2] = SEC_EDIT, [PG_DCH3] = SEC_EDIT,
                                         [PG_DCH4] = SEC_EDIT, [PG_DCH5] = SEC_EDIT, [PG_DCH6] = SEC_EDIT, [PG_DMOD] = SEC_FX, [PG_DPAT] = SEC_SEQ, [PG_DSONG] = SEC_ARP, [PG_DPINFO] = SEC_FX, [PG_DSINFO] = SEC_FX,
                                         [PG_DROOM] = SEC_FX, [PG_ATOUCH] = SEC_FX, [PG_WHEELS] = SEC_FX,
                                         [PG_MHOME] = NSEC, [PG_SSEND] = SEC_SEL, [PG_MCH] = SEC_SEL, [PG_MMOD] = SEC_SEL, [PG_MMAS] = SEC_SEL};
/* the tabs span the panel's bar (x 2..235), a pixel between each; they end 3 rows over it, as its gaps are wide */
#define TAB_X(i) (2 + (int32_t)(i) * 235 / NSEC)
static uint8_t ycol[232] PLAT_POOL;          /* a picture's curve: each column's row */

static int knob_lit(uint32_t k) { return ui.turned_at[k] && plat_ms() - ui.turned_at[k] < 300u; }

#define P_KSHADOW RGB(6, 6, 6)               /* a knob's drop shadow, a slot's black */

static void disc(int32_t cx, int32_t cy, int32_t r, uint16_t c)   /* filled, a row at a time: no sqrt */
{
    int32_t dy, dx = r;
    for (dy = 0; dy <= r; dy++) {
        while (dx * dx + dy * dy > r * r + r)
            dx--;
        cv_rect(cx - dx, cy - dy, 2 * dx + 1, 1, c);
        if (dy)
            cv_rect(cx - dx, cy + dy, 2 * dx + 1, 1, c);
    }
}
static int32_t round_px(float f) { return (int32_t)(f < 0.0f ? f - 0.5f : f + 0.5f); }
static void pt_at(int32_t cx, int32_t cy, int32_t r, float a, int32_t *x, int32_t *y)   /* a: from 12 o'clock, clockwise */
{
    *x = cx + round_px(fm_sinf(a) * (float)r);
    *y = cy - round_px(fm_cosf(a) * (float)r);
}

/* The Bass Station II's panel, as bgoonz/bass-station draws it (about 10 px to its rem): a dark panel shaded across,
 * the sections' blue bar with their names, a gap where one meets the next and a blue line down its side, a blue line
 * along the bottom; the print white, the LEDs red */
#define P_SILK RGB(240, 240, 240)
#define P_BAR P_CYAN                           /* the sections' bars */
#define P_LEDON RGB(169, 18, 25)               /* #a91219, #340d17 */
#define P_LEDOFF_R RGB(52, 13, 23)
#define TALL_H 160                             /* a panel page's height: the header's second row too (screen rows
                                                * 20..179) */
#define RND_H 220                              /* the RND pages': the keys' strip theirs too (rows 20..239), room for
                                               * larger print */
static int32_t pan_h = TALL_H;                 /* the panel being drawn: its height */
static const felucca_font_t *pr_font = &FONT_T;   /* print_c's: the RND pages' FONT_XS */
static int32_t chord(int32_t r, int32_t d)   /* a circle's half height d from its middle (-1: outside) */
{
    int32_t e = r;
    if (d * d > r * r + r)
        return -1;
    while (d * d + e * e > r * r + r)
        e--;
    return e;
}
static uint16_t grey(int32_t g)
{
    g = clamp(g, 0, 250);
    return RGB(g, g, g + 4);
}
/* a disc lit from the top left: base at its middle, amp lighter and darker across it, more so at its rim */
static void shade_disc(int32_t cx, int32_t cy, int32_t r, int32_t base, int32_t amp)
{
    int32_t dx, dy;
    for (dx = -r; dx <= r; dx++)
        for (dy = -chord(r, dx); dy <= chord(r, dx); dy++) {
            int32_t t = -(dx + dy) * amp / (2 * r);
            cv_pset(cx + dx, cy + dy, grey(base + (dx * dx + dy * dy > (r - 2) * (r - 2) ? 2 * t : t)));
        }
}
/* a knob's ways: turning (its line cyan), going either way (its top dot a bar: the Bass Station II's centre), not
 * this view's (dim) */
#define KF_LIT 1u
#define KF_BIP 2u
#define KF_DIM 4u
#define KF_PLATE 8u                            /* on a mod's plate: its dots dark on the metal */
#define KF_NODOTS 16u                          /* no dots round it (a switch's: its positions printed instead) */
#define P_DIM RGB(96, 96, 100)                 /* a dim view's print */
/* a knob at cx, cy, r its skirt's radius, its line at angle a (from 12 o'clock, clockwise): the panel's dots, a ribbed
 * skirt, a raised middle, a white cap and its line */
static void knob_at(int32_t cx, int32_t cy, int32_t r, float a, uint32_t f)
{
    int32_t i, x, y, x1, y1, sx, sy, rise = r * 2 / 3, cap = r * 47 / 100;
    uint16_t silk = f & KF_PLATE ? grey(40) : f & KF_DIM ? P_DIM : P_SILK;
    for (i = 0; i < 12 && !(f & KF_NODOTS); i++)   /* every 30 degrees but straight down */
        if (i == 0 && f & KF_BIP)
            cv_rect(cx - 1, cy - r - 5, 2, 5, silk);
        else if (i != 6) {
            pt_at(cx, cy, r + 3, (float)i * (FM_PI / 6.0f), &x, &y);
            disc(x, y, 1, silk);
        }
    disc(cx + 1, cy + 2, r, P_KSHADOW);
    shade_disc(cx, cy, r, 32, 40);
    for (i = 0; i < 18; i++) {               /* the ribs turn with it */
        pt_at(cx, cy, rise, a + (float)i * (FM_PI / 9.0f), &x, &y);
        disc(x, y, 1, grey(70));
    }
    shade_disc(cx, cy, rise, 32, 90);
    shade_disc(cx, cy, cap, f & KF_DIM ? 110 : 226, 30);
    pt_at(cx, cy, cap, a, &x, &y);           /* the line, out from the cap across the middle, three pixels wide */
    pt_at(cx, cy, cap + 6, a, &x1, &y1);
    sx = (y1 > y ? y1 - y : y - y1) >= (x1 > x ? x1 - x : x - x1);
    sy = !sx;
    for (i = -1; i <= 1; i++)
        cv_line(x + i * sx, y + i * sy, x1 + i * sx, y1 + i * sy, f & KF_LIT ? P_CYAN : f & KF_DIM ? P_DIM : RGB(230, 230, 230));
}
/* turned to v of 0..span, 7 to 5 o'clock (the dots' ends) */
static void bs2_knob(int32_t cx, int32_t cy, int32_t r, int32_t v, int32_t span, uint32_t f)
{
    knob_at(cx, cy, r, ((float)v / (float)span - 0.5f) * (FM_PI * 5.0f / 3.0f), f);
}
/* a slide switch standing at x, y (its top left), n positions, pos 0 at the top: 18 wide, a silver housing round at its
 * ends, a black slot, a ribbed thumb (its rim cyan while it moves; all dim when not this view's) */
static void slide(int32_t x, int32_t y, int32_t n, int32_t pos, uint32_t f, int hz)   /* f: KF_LIT, KF_DIM; hz: lying down */
{
    int32_t len = 9 * n + 15, i, e, cx = x + (hz ? 11 + pos * 10 : 9), cy = y + (hz ? 9 : 11 + pos * 10);
    for (i = 0; i < 18; i++) {
        int32_t m = i < 17 - i ? i : 17 - i;
        uint16_t c = grey((f & KF_DIM ? 60 : 114) + (f & KF_DIM ? 40 : 93) * (m > 5 ? 5 : m) / 5);
        e = chord(9, i < 9 ? i - 9 : i - 8);
        if (hz)
            cv_rect(x + 9 - e, y + i, len - 18 + 2 * e, 1, c);
        else
            cv_rect(x + i, y + 9 - e, 1, len - 18 + 2 * e, c);
    }
    cv_rect(x + (hz ? 3 : 2), y + (hz ? 2 : 3), hz ? len - 6 : 14, hz ? 14 : len - 6, P_KSHADOW);
    disc(cx, cy, 7, f & KF_LIT ? P_CYAN : f & KF_DIM ? P_DIM : RGB(224, 226, 231));
    for (i = -6; i <= 6; i++) {
        e = chord(6, i);
        cv_rect(cx + i, cy - e, 1, 2 * e + 1, (i + 6) / 2 & 1 ? RGB(16, 17, 29) : RGB(53, 54, 65));
    }
}
static void slide_v(int32_t x, int32_t y, int32_t n, int32_t pos, uint32_t f) { slide(x, y, n, pos, f, 0); }
/* the same lying down at x, y: pos 0 at the left */
static void slide_h(int32_t x, int32_t y, int32_t n, int32_t pos, uint32_t f) { slide(x, y, n, pos, f, 1); }
static void led(int32_t cx, int32_t cy, int on)   /* a red LED: lit, it glows */
{
    if (on) {
        disc(cx, cy, 7, RGB(40, 8, 10));
        disc(cx, cy, 5, RGB(84, 12, 16));
    }
    disc(cx, cy, 4, P_KSHADOW);
    disc(cx, cy, 3, on ? P_LEDON : P_LEDOFF_R);
    if (on)
        cv_pset(cx - 1, cy - 1, RGB(225, 116, 116));
}
static void wave_icon(int32_t x, int32_t y, uint32_t w)   /* the sub's waves as printed, 10 x 7 from x, y: SUB_* */
{
    int32_t i, hi = w == SUB_PULSE ? 3 : 5;
    if (w == SUB_SINE) {
        for (i = 1; i <= 10; i++)
            cv_line(x + i - 1, y + 3 - round_px(3.0f * fm_sinf((float)(i - 1) * (FM_TWO_PI / 10.0f))), x + i,
                    y + 3 - round_px(3.0f * fm_sinf((float)i * (FM_TWO_PI / 10.0f))), P_SILK);
        return;
    }
    cv_rect(x, y, 1, 7, P_SILK);             /* up, along, down, along, up */
    cv_rect(x, y, hi, 1, P_SILK);
    cv_rect(x + hi - 1, y, 1, 7, P_SILK);
    cv_rect(x + hi - 1, y + 6, 10 - hi, 1, P_SILK);
    cv_rect(x + 9, y, 1, 7, P_SILK);
}
/* Knob Zoom: an encoder turned, the panel's camera closes in on its control (where its tag goes: tag_v) to ZOOM_MAX,
 * stays while it turns and goes back out ZOOM_HOLD_MS after the last turn; the scale and the focus each move a share
 * of the way a frame (damped, ZOOM_IN_MS / ZOOM_OUT_MS), so a second knob pans to its own. Drawn by scaling each half
 * of the panel up within the canvas itself (zoom_blow: no buffer of its own) */
static int32_t zoom_ease(int32_t v, int32_t to, uint32_t dt, uint32_t tau)   /* v a share of the way to to */
{
    const int32_t d = (to - v) * (int32_t)(dt < tau ? dt : tau) / (int32_t)tau;
    return v + (d ? d : to > v ? 1 : to < v ? -1 : 0);
}
/* HOME's Knob Zoom: a MIDI CC there dives into its control's section page, one camera move: HOME closes in on the
 * section (its middle) until it fills the screen as its page does, then that page is up (its views as the control
 * needs, the control as though its encoder turned), going on in to 2x on the control; it stays while CCs come, then
 * the same way back out to HOME, its views as they were. The scale goes in log steps along a smoothstep (zoom.u), the
 * page changing where HOME's scale is the page's 1x. A turn or a page of the user's own ends it there */
static void home_sect(uint32_t g, int16_t *x, int16_t *y, float *lc);
static void zoom_views(const uint8_t *v)
{
    ui.osc_sel = v[0], ui.env_sel = v[1], ui.mix_src = v[2], ui.pw_src = v[3], ui.lfo_delay = v[4];
}
static uint32_t zoom_find(const param_t *q, uint8_t *v, uint32_t *kp)   /* q's section page (PG_HOME: none), its
                                                * encoder, the views it needs there (from HOME's, zoom.sv) */
{
    const uint8_t pg = ui.page, was[5] = {ui.osc_sel, ui.env_sel, ui.mix_src, ui.pw_src, ui.lfo_delay};
    uint32_t g = PG_HOME, k = 0, i, ok;
    for (i = 0; i < 5u; i++)
        v[i] = zoom.sv[i];
    if (q >= &PARAMS[0][0] && q < &PARAMS[PG_HOME][0]) {   /* (a page's own: its views at their first) */
        i = (uint32_t)(q - &PARAMS[0][0]);
        g = i / NE, k = i % NE;
        v[0] = v[4] = 0;
        if (v[1] == 1u)
            v[1] = 0;
    } else if (q >= OSC2_P && q < OSC2_P + NE) {
        g = PG_OSC, k = (uint32_t)(q - OSC2_P), v[0] = 1;
    } else if (q >= MENV_P && q < MENV_P + NE) {
        g = PG_AENV, k = (uint32_t)(q - MENV_P), v[1] = 1;
    } else if (q >= EMODM_P && q < EMODM_P + NE) {
        g = PG_EMOD, k = (uint32_t)(q - EMODM_P), v[1] = 1;
    } else if (q >= MIX_SRC && q < MIX_SRC + NMS) {
        g = PG_FX, k = EN_K4, v[2] = (uint8_t)(q - MIX_SRC);
    } else if (q >= &PW_P[0][0] && q < &PW_P[0][0] + 2 * NPW) {
        i = (uint32_t)(q - &PW_P[0][0]);
        g = PG_MIX, k = EN_K4, v[0] = (uint8_t)(i / NPW), v[3] = (uint8_t)(i % NPW);
    } else if (q >= LFOD_P && q < LFOD_P + NLFO) {
        g = PG_LFO1, k = EN_K2 + (uint32_t)(q - LFOD_P), v[4] = 1;
    } else if (q == &LATCH_P) {
        g = PG_ARP, k = EN_ALGO;
    }
    zoom_views(v);                           /* (what k sets there, so: q?) */
    ui.page = (uint8_t)g;
    ok = g != PG_HOME && knob_param(k) == q;
    zoom_views(was);
    ui.page = pg;
    *kp = k;
    return ok ? g : PG_HOME;
}
static void zoom_page(void)                  /* the CC's page up, its control as though turned */
{
    zoom_views(zoom.v);
    if (zoom.hp == PG_DHOME)
        ui.dt_sel = zoom.dnew;
    ui.page = zoom.g;
    ui.redraw = 1;
    ui.turned_at[zoom.ke] = plat_ms();
    ui.last_enc = zoom.ke;
    ui.map_until = ui.hint_until = 0;
    ui.val_until = pop_until();
}
static void zoom_keep(uint32_t home)         /* a dive from this HOME about to start: its views, for the way back */
{
    zoom_close_end();
    if (zoom.home)
        return;
    zoom.sv[0] = ui.osc_sel, zoom.sv[1] = ui.env_sel, zoom.sv[2] = ui.mix_src, zoom.sv[3] = ui.pw_src,
    zoom.sv[4] = ui.lfo_delay, zoom.u = 0.0f;
    zoom.hp = (uint8_t)home, zoom.dsv = ui.dt_sel;
}
static void zoom_go(uint32_t g, uint32_t k, const uint8_t *v)   /* the CC's page g and its encoder k: in */
{
    uint32_t i;
    zoom.g = (uint8_t)g, zoom.ke = (uint8_t)k;
    for (i = 0; i < 5u; i++)
        zoom.v[i] = v[i];
    zoom.cc_at = ms_stamp();
    if (zoom.home == ZH_PAGE) {              /* (on its page: another control there, or another page, from 1x) */
        if (ui.page != g)
            zoom.z = 0;
        zoom_page();
    } else {
        zoom.home = ZH_DIVE;
    }
}
/* Every HOME's knob zoom, one way: a control turned on HOME (home), the camera dives to it, encoder k on page g, with
 * the views v there (0: HOME's own), from its box on HOME (its middle x, y; the scale, log2, it fills the screen at:
 * taken for a new dive), held while it turns, back out ZOOM_HOLD_MS after (zoom_step). The instruments say only where:
 * the synth's by its control (zoom_cc_in), the drums' by their channel (zoom_dt_cc), the RMI's by its strip (zoom_rmi) */
static void zoom_dive(uint32_t home, uint32_t g, uint32_t k, const uint8_t *v, int16_t x, int16_t y, float lc)
{
    uint8_t w[5];
    uint32_t i;
    zoom_keep(home);
    for (i = 0; i < 5u; i++)
        w[i] = v ? v[i] : zoom.sv[i];
    if (g != zoom.g || !zoom.home)
        zoom.hx = x, zoom.hy = y, zoom.lc = lc;
    zoom_go(g, k, w);
}
static void zoom_cc_in(const param_t *q)     /* a CC's control q changed (on HOME, or on the way from it) */
{
    uint8_t v[5];
    uint32_t k, g;
    int16_t x, y;
    float lc;
    if (zoom.home == ZH_OPEN)                /* (a section's page on its way: that page's) */
        return;
    zoom_keep(PG_HOME);                      /* (its views, before zoom_find reads them) */
    if ((g = zoom_find(q, v, &k)) == PG_HOME)   /* (none: as it is) */
        return;
    home_sect(g, &x, &y, &lc);
    zoom_dive(PG_HOME, g, k, v, x, y, lc);
}
static int zoom_step(uint32_t now)           /* a frame: 1 when the camera moved (the panel drawn again) */
{
    const uint32_t dt = zoom.at ? now - zoom.at : 0u, last = ui.turned_at[ui.last_enc];
    const int fn = zoom.fn_at && zoom.fn_ok && now - zoom.fn_at < DFN_ZOOM_MS;   /* (a function just picked: to read it) */
    const int aim = !set.zoom_off && zoom.pg == ui.page && ui.page != PG_RSEL   /* (PIANO PANEL slides instead) */
                    && (fn || (zoom.k == ui.last_enc + 1u && last && now - last < ZOOM_HOLD_MS));
    const int16_t z = zoom.z, x = zoom.x, y = zoom.y;
    zoom.at = now;
    if (zoom.home == ZH_OPEN || zoom.home == ZH_CLOSE) {   /* (a section's button on HOME: in on its box, its page at the
                                              * end; HOME from that page: on its box, out) */
        const int in = zoom.home == ZH_OPEN;
        const float u = fm_clampf(zoom.u + (in ? (float)dt / ZOOM_DIVE_MS : -(float)dt / ZOOM_RISE_MS), 0.0f, 1.0f);
        zoom.u = u;
        zoom.x = zoom.hx, zoom.y = zoom.hy, zoom.pg = ui.page;
        zoom.z = (int16_t)(256.0f * fm_exp2f(u * u * (2.0f - u) * zoom.lc) - 255.5f);   /* (still moving at the page's end: the cut in the move) */
        if (!in && u <= 0.0f) {
            zoom.home = ZH_NONE;
            zoom.z = 0;
            ui.map_until = pop_until();
        } else if (in && u >= 1.0f) {
            page_go(zoom.g);
            ui.map_until = 0;                /* (the map and hint: once it's settled) */
            zoom.pg = ui.page, zoom.z = ZOOM_SETTLE_Z, zoom.settle = 1;
            zoom.x = zoom.tx = DCH_PAGE(zoom.g) ? 0 : 120, zoom.y = zoom.ty = DCH_PAGE(zoom.g) ? 0 : TALL_H / 2;   /* (a Channel page: from its top left, as HOME's row lands) */
        }
        return 1;
    }
    if (zoom.home == ZH_PAGE && !aim && !(ui.turned_at[zoom.ke] && now - ui.turned_at[zoom.ke] < ZOOM_HOLD_MS))
        zoom.home = ZH_RISE;                 /* (its knob still, ZOOM_HOLD_MS: back out, on every page alike) */
    if (zoom.home == ZH_DIVE || zoom.home == ZH_RISE) {   /* (HOME's dive: along its path) */
        const int in = zoom.home == ZH_DIVE;
        float u = zoom.u + (in ? (float)dt / ZOOM_DIVE_MS : -(float)dt / ZOOM_RISE_MS), l;
        u = fm_clampf(u, 0.0f, 1.0f);
        zoom.u = u;
        l = u * u * (3.0f - 2.0f * u) * (zoom.lc + 1.0f);
        if (l < zoom.lc) {                   /* (HOME, on the section) */
            if (ui.page != zoom.hp) {
                zoom_views(zoom.sv);
                if (zoom.hp == PG_DHOME)
                    ui.dt_sel = zoom.dsv;
                ui.page = zoom.hp;
                ui.redraw = 1;
            }
            zoom.x = zoom.hx, zoom.y = zoom.hy;
        } else {                             /* (its page, on the control: where its tag is, tag_v) */
            if (ui.page != zoom.g)
                zoom_page();
            l -= zoom.lc;
            zoom.x = zoom.tx, zoom.y = zoom.ty;
        }
        zoom.z = (int16_t)(256.0f * fm_exp2f(l) - 255.5f);
        zoom.pg = ui.page;
        if (in && u >= 1.0f) {               /* (in: its page's as for a turn from now, CCs keeping it) */
            zoom.home = ZH_PAGE;
            zoom.k = (uint8_t)(zoom.ke + 1u);
            ui.turned_at[zoom.ke] = now;
            ui.last_enc = zoom.ke;
        } else if (!in && u <= 0.0f) {
            zoom.home = ZH_NONE;
            zoom.z = 0;
        }
        return zoom.z != z || zoom.x != x || zoom.y != y || ui.redraw;
    }
    if (zoom.pg != ui.page)                  /* (another page: from the whole of it) */
        zoom.z = 0, zoom.settle = 0;
    zoom.z = (int16_t)zoom_ease(zoom.z, aim ? ZOOM_MAX : 0, dt, aim ? ZOOM_IN_MS : ZOOM_OUT_MS);
    if (zoom.settle && (!zoom.z || aim)) {   /* (a section's dive settled, or the camera on to a knob or function: its map, its button's hint) */
        zoom.settle = 0;
        ui.map_until = pop_until();
        hint_show(zoom.bk);
        ui.redraw = 1;
    }
    if (!z && aim)                           /* (from the whole panel: straight at it) */
        zoom.x = zoom.tx, zoom.y = zoom.ty;
    else if (zoom.z) {
        zoom.x = (int16_t)zoom_ease(zoom.x, zoom.tx, dt, ZOOM_IN_MS);
        zoom.y = (int16_t)zoom_ease(zoom.y, zoom.ty, dt, ZOOM_IN_MS);
    }
    return zoom.z != z || (zoom.z && (zoom.x != x || zoom.y != y));
}
/* the canvas's rows (a half of the panel, its rows from the window's first) scaled up in place: screen (x, r) from
 * canvas ((x16 + x step) >> 16, (y16 + r step) >> 16), Q16, step <= 1. The window first to the left edge, then from
 * the last pixel back: each read at or before its write, so none read is written yet */
static void zoom_blow(uint32_t x16, uint32_t y16, uint32_t step)
{
    const uint32_t w = cv_w, dx = x16 >> 16, xf = x16 & 0xFFFFu, rows = ((y16 + (cv_h - 1u) * step) >> 16) + 1u;
    uint32_t r, x;
    for (r = 0; dx && r < rows; r++)
        for (x = 0; x + dx < w; x++)
            cv_px[r * w + x] = cv_px[r * w + x + dx];
    for (r = cv_h; r-- > 0;) {
        const uint16_t *s = cv_px + ((y16 + r * step) >> 16) * w;
        uint16_t *d = cv_px + r * w;
        for (x = w; x-- > 0;)
            d[x] = s[(xf + x * step) >> 16];
    }
}

/* the controls' tags, one look for both: as a page opens, for the pop-ups' time (pop_until) or until a knob turns, the map: each control
 * tagged with what sets it on the FM-1 (an encoder: cyan; a button: white); and while a control turns, its value in
 * its tag (cyan). The page's drawing says where its controls are (tag*), tags_draw puts them over it */
#define NTAGS 16
static const char *const ENC_NAME[NE] = {"SELECT", "ALGO", "PRESET", "K1", "K2", "K3", "K4"};
static struct {
    int16_t x, y, hy;                        /* (hy: its hint's y, if not 0: a mod knob's, over its label) */
    uint8_t btn, lit, low;                   /* (low: its hint under it, even near the foot) */
    const char *s, *h;                       /* (h: its hint, Hints on, lit) */
    char v[16];                              /* (lit: its value) */
} tags[NTAGS] PLAT_POOL;
static uint32_t ntags;
static void tag_at(int32_t cx, int32_t cy, const char *s, int btn)   /* centred on cx, cy: the map's alone */
{
    if (!ui.map_until || ntags >= NTAGS)
        return;
    tags[ntags].x = (int16_t)cx;
    tags[ntags].y = (int16_t)cy;
    tags[ntags].btn = (uint8_t)btn;
    tags[ntags].lit = 0;
    tags[ntags].h = 0;
    tags[ntags++].s = s;
}
static void tag_v(int32_t cx, int32_t cy, uint32_t k, const char *v)   /* encoder k's; v its value (0: knob_text's) */
{
    const int lit = knob_lit(k) || (ui.val_until && k == ui.last_enc);   /* (turning, then the pop-ups' time) */
    if (knob_lit(k) && k == ui.last_enc && (int32_t)(ui.turned_at[k] - zoom.cc_at) >= 0) {   /* (turning, since the
                                              * last CC: Knob Zoom's target) */
        zoom.tx = (int16_t)cx, zoom.ty = (int16_t)cy;
        zoom.k = (uint8_t)(k + 1u), zoom.pg = ui.page;
    }
    if ((!ui.map_until && !lit) || ntags >= NTAGS)
        return;
    tags[ntags].v[0] = 0;
    if (lit && v)
        text_cat(tags[ntags].v, v);
    else if (lit)
        knob_text(k, tags[ntags].v);
    tags[ntags].x = (int16_t)cx;
    tags[ntags].y = (int16_t)cy;
    tags[ntags].btn = tags[ntags].low = 0;
    tags[ntags].hy = 0;
    tags[ntags].lit = (uint8_t)lit;
    tags[ntags].h = lit && set.hints ? hint_of(k) : 0;
    tags[ntags++].s = ENC_NAME[enc_physical(k)];
}
static void tag(int32_t cx, int32_t cy, uint32_t k) { tag_v(cx, cy, k, 0); }   /* encoder k */
static void tag_low(void)                    /* the last tag's hint under it, near the foot too (what's over it kept) */
{
    if (ntags)
        tags[ntags - 1u].low = 1;
}
static void tag_note(const char *h)          /* the last tag's hint under it while the map shows (Hints on) */
{
    if (ui.map_until && ntags && set.hints)
        tags[ntags - 1u].h = h;
}
static void tag_sv(int32_t x, int32_t y, int32_t n, uint32_t k) { tag(x + 9, y + (9 * n + 15) / 2, k); }   /* a slide_v's */
static void tag_sh(int32_t x, int32_t y, int32_t n, uint32_t k) { tag(x + (9 * n + 15) / 2, y + 9, k); }   /* a slide_h's */
/* a hint: white on dark, its edge cyan; too wide for the screen, on two lines (split at the space nearest its middle);
 * kept on the panel (a second line past its foot: the pill up a line). Its height, its edge's in */
static int32_t hint_pill(int32_t cx, int32_t y, const char *s)
{
    char a[48], b[48];
    int32_t w = text_w(&FONT_XS, s) + 8, x, h = 15, n = (int32_t)strlen(s), i, cut = -1;
    if (w > 232 && n < 94) {                 /* (two lines: the space nearest the middle) */
        for (i = 0; i < n; i++)
            if (s[i] == ' ' && (cut < 0 || (i > n / 2 ? i - n / 2 : n / 2 - i) < (cut > n / 2 ? cut - n / 2 : n / 2 - cut)))
                cut = i;
    }
    if (cut > 0 && cut < 47 && n - cut - 1 < 47) {
        memcpy(a, s, (size_t)cut), a[cut] = 0;
        memcpy(b, s + cut + 1, (size_t)(n - cut - 1)), b[n - cut - 1] = 0;
        w = (text_w(&FONT_XS, a) > text_w(&FONT_XS, b) ? text_w(&FONT_XS, a) : text_w(&FONT_XS, b)) + 8;
        h = 30;
    }
    if (y + h + 1 > pan_h)
        y = pan_h - h - 1;
    if (y < 1)
        y = 1;
    x = clamp(cx - w / 2, 2, 238 - w);
    cv_rect(x - 1, y - 1, w + 2, h + 2, P_CYAN);
    cv_rect(x, y, w, h, RGB(16, 20, 24));
    if (h > 15) {
        cv_text(x + 4, y, &FONT_XS, a, P_SILK);
        cv_text(x + 4, y + 15, &FONT_XS, b, P_SILK);
    } else
        cv_text(x + 4, y, &FONT_XS, s, P_SILK);
    return h + 2;
}
/* a control turning: its value and hint, shown on the keys (keys_draw), off the panel and its print (the RND pages': at
 * their panel's foot); what the panel's tags found turning (pop_now, each drawing), what the keys show (pop_shown) */
static struct {
    char v[16];
    const char *h;
} pop_now, pop_shown;
static void pop_pill(int32_t y, const char *v, const char *h)   /* the value (cyan) then its hint; two lines if too wide */
{
    char a[48], b[48];
    const int32_t vw = v[0] ? text_w(&FONT_XS, v) + (h ? 6 : 0) : 0;
    int32_t w = vw + (h ? text_w(&FONT_XS, h) : 0) + 8, x, lines = 1, n = h ? (int32_t)strlen(h) : 0, i, cut = -1;
    a[0] = b[0] = 0;
    if (w > 232 && n < 94) {                 /* (the hint split at its space nearest the middle, the value on line 1) */
        for (i = 0; i < n; i++)
            if (h[i] == ' ' && (cut < 0 || (i > n / 2 ? i - n / 2 : n / 2 - i) < (cut > n / 2 ? cut - n / 2 : n / 2 - cut)))
                cut = i;
        if (cut > 0 && cut < 47 && n - cut - 1 < 47) {
            memcpy(a, h, (size_t)cut), a[cut] = 0;
            memcpy(b, h + cut + 1, (size_t)(n - cut - 1)), b[n - cut - 1] = 0;
            w = (vw + text_w(&FONT_XS, a) > text_w(&FONT_XS, b) ? vw + text_w(&FONT_XS, a) : text_w(&FONT_XS, b)) + 8;
            lines = 2;
        }
    }
    x = clamp(120 - w / 2, 2, 238 - w);
    cv_rect(x - 1, y - 1, w + 2, 15 * lines + 2, P_CYAN);
    cv_rect(x, y, w, 15 * lines, RGB(16, 20, 24));
    if (v[0])
        cv_text(x + 4, y, &FONT_XS, v, P_CYAN);
    if (h && lines > 1) {
        cv_text(x + 4 + vw, y, &FONT_XS, a, P_SILK);
        cv_text(x + 4, y + 15, &FONT_XS, b, P_SILK);
    } else if (h)
        cv_text(x + 4 + vw, y, &FONT_XS, h, P_SILK);
}
static int32_t hint_h(const char *s)          /* hint_pill's height for s */
{
    return text_w(&FONT_XS, s) + 8 > 232 ? 32 : 17;
}
/* the tags over the page, after Knob Zoom's blow-up (x16, y16, step: its window's left and top on the panel, 16.16,
 * and the panel's pixels a screen pixel; step 0: none), at the screen's own size: the map's at their controls; while a
 * control turns, its value over its hint at the panel's edge away from it (the bottom for a control in the top half,
 * else the top), off the knob and the print round it */
static void tags_draw_at(uint32_t x16, uint32_t y16, uint32_t step)
{
    uint32_t i;
    if (ui.hint_until && ui.hint && RND_PAGE(ui.page))   /* a button's hint, at the panel's foot (the RND pages': no
                                                          * keys; elsewhere on the keys, keys_draw) */
        hint_pill(120, pan_h - 26, ui.hint);
    for (i = 0; i < ntags; i++) {            /* (the map's names; else the values of what turns) */
        const int32_t tx = step ? ((int32_t)tags[i].x * 65536 - (int32_t)x16) / (int32_t)step : tags[i].x,
                      ty = step ? ((int32_t)tags[i].y * 65536 - (int32_t)y16) / (int32_t)step : tags[i].y;   /* (32-bit:
                                              * the panel's 16.16 fits; no 64-bit divide on the device) */
        const char *s = ui.map_until ? tags[i].s : tags[i].lit && tags[i].v[0] ? tags[i].v : 0;
        int32_t w, x, y = ty - 7;
        if (!ui.map_until) {                 /* a control turning: its value and hint, to the keys (pop_now, keys_draw);
                                              * the RND pages' at their panel's foot */
            const char *h = tags[i].lit ? tags[i].h : 0;
            if (!tags[i].lit || (!s && !h))
                continue;
            pop_now.v[0] = 0;
            if (s)
                memcpy(pop_now.v, s, strlen(s) + 1u < sizeof pop_now.v ? strlen(s) + 1u : sizeof pop_now.v - 1u),
                    pop_now.v[sizeof pop_now.v - 1u] = 0;
            pop_now.h = h;
            if (RND_PAGE(ui.page))
                pop_pill(pan_h - (h && text_w(&FONT_XS, h) + text_w(&FONT_XS, pop_now.v) > 216 ? 33 : 18), pop_now.v, h);
            continue;
        }
        if (!s)
            continue;
        w = text_w(&FONT_XS, s) + 6;
        x = clamp(tx - w / 2, 2, 238 - w);   /* (kept on the screen) */
        cv_rect(x - 1, y - 1, w + 2, 17, RGB(0, 0, 0));
        cv_rect(x, y, w, 15, tags[i].btn ? P_SILK : P_CYAN);
        cv_text(x + 3, y, &FONT_XS, s, RGB(0, 0, 0));
        if (tags[i].h)                       /* its hint under it (over it, near the foot): the map's, tag_note's */
            hint_pill(tx, y + 17 + hint_h(tags[i].h) < pan_h - 6 ? y + 18 : y - hint_h(tags[i].h) - 1, tags[i].h);
    }
}
static void tags_draw(void) { tags_draw_at(0u, 0u, 0u); }
static void panel_bg(void)                   /* one grey, 24: a 20-to-30 gradient banded on the 565 panel (green's steps
                                              * apart from red's and blue's: five stripes, each its own tint) */
{
    cv_rect(0, 0, 240, pan_h, grey(24));
}
/* the bar, x0 to x1, its gaps at the sections' edges (each a line down from it, its left), the line along the bottom */
static void panel_bars(int32_t x0, int32_t x1, const int32_t *edge, int32_t n)
{
    int32_t i;
    cv_rect(x0, 1, x1 - x0, 15, P_BAR);
    for (i = 0; i < n; i++) {
        cv_rect(edge[i], 1, 3, pan_h - 9, P_BAR);
        cv_rect(edge[i] + 3, 1, 3, 15, grey(20));
    }
    cv_rect(x0, pan_h - 5, x1 - x0, 3, P_BAR);
}
static void bar_text(int32_t x, int32_t y, const char *s)   /* a name in the bar: white, its capitals in the middle */
{
    cv_text(x, y, &FONT_B, s, P_SILK);
}
static void panel_head(const char *name)    /* a page's panel: its grey, the bar (one section) with its name in the middle */
{
    static const int32_t EDGE[1] = {2};
    panel_bg();
    panel_bars(2, 236, EDGE, 1);
    bar_text((10 + 236 - text_w(&FONT_B, name)) / 2, 1, name);
}
static void silk_text(int32_t cx, int32_t y, const char *s, uint16_t c)   /* centred on cx */
{
    cv_text(cx - text_w(&FONT_XS, s) / 2, y, &FONT_XS, s, c);
}
/* a knob of the panel: encoder k, its name printed under it (its value instead, cyan, while it turns; no name: only
 * then) */
static void panel_knob(int32_t cx, int32_t cy, uint32_t k, const char *name)
{
    const param_t *q = knob_param(k);
    bs2_knob(cx, cy, 20, param_get(q, page_rec(ui.page)) - q->lo, q->hi - q->lo, knob_lit(k) ? KF_LIT : 0u);
    tag(cx, cy, k);
    if (name)
        silk_text(cx, cy + 24, name, P_SILK);
}
/* SUB OSC + MIXER: the end of the OSCILLATORS section (the sub osc: its octave and wave, switches with their LEDs) and the
 * MIXER (Osc 1, Osc 2, Sub Osc and what the Ext / Ring / Noise switch picks), where the Bass Station II has them */
static void mixer_draw(void)
{
    static const int32_t EDGE[2] = {64, 233};
    static const char *const SRC[NMS] = {"Noise", "Ring", "Ext"};
    int32_t i;
    panel_bg();
    panel_bars(2, 236, EDGE, 2);
    bar_text(134, 1, "MIXER");
    cv_rect(4, 19, 46, 15, P_BAR);           /* the sub osc's own bar, its line down */
    cv_rect(4, 19, 3, 132, P_BAR);
    cv_text(10, 19, &FONT_XS, "Sub Osc", P_SILK);
    for (i = 0; i < 2; i++) {                /* the octave: -1 at the top */
        led(16, 49 + i * 18, (patch.sub_oct == 2u) == i);
        cv_text(23, 42 + i * 18, &FONT_XS, i ? "- 2" : "- 1", P_SILK);
    }
    slide_v(40, 42, 2, patch.sub_oct == 2u, knob_lit(EN_SELECT));
    tag_sv(40, 42, 2, EN_SELECT);
    silk_text(32, 78, "Octave", P_SILK);
    for (i = 0; i < NSUBW; i++) {            /* the wave: sine, narrow pulse, square */
        led(16, 107 + i * 16, patch.sub_wave == (uint32_t)i);
        wave_icon(24, 104 + i * 16, (uint32_t)i);
    }
    slide_v(40, 104, NSUBW, patch.sub_wave, knob_lit(EN_ALGO));
    tag_sv(40, 104, NSUBW, EN_ALGO);
    panel_knob(104, 47, EN_K1, "Osc 1");
    panel_knob(199, 47, EN_K2, "Osc 2");
    panel_knob(104, 111, EN_PRESET, "Sub Osc");
    panel_knob(199, 111, EN_K4, 0);
    slide_v(142, 56, NMS, NMS - 1 - ui.mix_src, knob_lit(EN_K3));   /* Ext at the top, Noise at the bottom */
    tag_sv(142, 56, NMS, EN_K3);
    for (i = 0; i < NMS; i++)
        cv_text(144, 99 + (NMS - 1 - i) * 12, &FONT_XS, SRC[i], P_SILK);
    cv_rect(151, 142, 1, 9, P_SILK);         /* the bracket from the names to their knob */
    cv_rect(151, 150, 47, 1, P_SILK);
    cv_rect(197, 142, 1, 9, P_SILK);
}

static void print_c(int32_t cx, int32_t y, const char *s, uint16_t c)   /* small print centred on cx */
{
    const felucca_font_t *f = text_w(pr_font, s) > 232 ? &FONT_T : pr_font;   /* (too wide: the small print) */
    cv_text(cx - text_w(f, s) / 2, y, f, s, c);
}
/* a panel knob with its print under it (two lines: l2 may be 0), its value in its place, cyan, while it turns: encoder
 * k's setting q, mine when this view's (else dim) */
static void print_knob(int32_t cx, int32_t cy, int32_t r, const param_t *q, uint32_t k, int mine, const char *l1,
                       const char *l2)
{
    uint32_t lit = mine && knob_lit(k);
    int32_t ly = cy + r + 4;
    bs2_knob(cx, cy, r, param_get(q, page_rec(ui.page)) - q->lo, q->hi - q->lo,
             (lit ? KF_LIT : 0u) | (q->lo < 0 ? KF_BIP : 0u) | (mine ? 0u : KF_DIM));
    if (mine)
        tag(cx, cy, k);
    print_c(cx, ly, l1, mine ? P_SILK : P_DIM);
    if (l2)
        print_c(cx, ly + 9, l2, mine ? P_SILK : P_DIM);
}
/* the FILTERS (the Bass Station II's): the Type, Slope and Shape switches with their LEDs (Slope and Shape the Classic
 * filter's, the arm from Classic to them), Overdrive and Resonance, the Mod Env and LFO 2 depths bracketed to the big
 * Frequency knob (the key tracking: the group's mods). Two views: PG_TUNE the filter's, PG_FMOD its
 * modulation's (LFO 2) */
static void filters_draw(void)
{
    static const char *const SH[3] = {"LP", "BP", "HP"};
    const int md = ui.page == PG_FMOD, acid = patch.filter == FLT_ACID;
    const uint32_t f = patch.filter, shape = acid ? 0u : f / 2u, d24 = acid || !(f & 1u);   /* (Acid's: as it rests) */
    uint16_t on = md ? P_DIM : P_SILK, cl = md || acid ? P_DIM : P_SILK;
    uint32_t i, fl = md ? KF_DIM : 0u;
    panel_head("FILTERS");
    cv_rect(7, 47, 1, 75, cl);               /* the arm: Classic's, to its slope and shape */
    cv_rect(7, 47, 4, 1, cl);
    cv_rect(7, 90, 4, 1, cl);
    cv_rect(7, 121, 14, 1, cl);
    print_c(45, 15, "Type", on);             /* Type (SELECT): Classic, Acid, an LED either side */
    print_c(22, 26, "Classic", on);
    print_c(70, 26, "Acid", on);
    led(15, 47, !acid);
    slide_h(29, 38, 2, acid, fl | (!md && knob_lit(EN_SELECT) ? KF_LIT : 0u));
    led(75, 47, acid);
    print_c(45, 58, "Slope", cl);            /* Slope (ALGO): 12 dB, 24 dB */
    print_c(22, 69, "12dB", cl);
    print_c(70, 69, "24dB", cl);
    led(15, 90, !acid && !d24);
    slide_h(29, 81, 2, (int32_t)d24, (md || acid ? KF_DIM : 0u) | (!md && knob_lit(EN_ALGO) ? KF_LIT : 0u));
    led(75, 90, !acid && d24);
    print_c(45, 101, "Shape", cl);           /* Shape (PRESET): LP, BP, HP */
    slide_h(24, 112, 3, (int32_t)shape, (md || acid ? KF_DIM : 0u) | (!md && knob_lit(EN_PRESET) ? KF_LIT : 0u));
    if (!md) {                               /* (the map: the switches the main view's) */
        tag_sh(29, 38, 2, EN_SELECT);
        tag_sh(29, 81, 2, EN_ALGO);
        tag_sh(24, 112, 3, EN_PRESET);
    }
    for (i = 0; i < 3u; i++) {
        led(28 + 17 * (int32_t)i, 137, !acid && shape == i);
        print_c(28 + 17 * (int32_t)i, 143, SH[i], cl);
    }
    print_knob(100, 40, 15, CCP(PG_TUNE, EN_K1), EN_K1, !md, "Overdrive", 0);   /* (2 px apart: their names clear) */
    print_knob(152, 40, 15, CCP(PG_TUNE, EN_K3), EN_K3, !md, "Resonance", 0);
    print_knob(102, 104, 15, CCP(PG_TUNE, EN_K2), EN_K2, !md, "Mod Env", "depth");
    print_knob(150, 104, 15, CCP(PG_FMOD, EN_K1), EN_K1, md, "LFO 2", "depth");
    cv_rect(82, 84, 5, 1, P_SILK);           /* the depths' brackets, and their line to the Frequency */
    cv_rect(82, 84, 1, 50, P_SILK);
    cv_rect(82, 133, 5, 1, P_SILK);
    cv_rect(166, 84, 5, 1, P_SILK);
    cv_rect(170, 84, 1, 50, P_SILK);
    cv_rect(166, 133, 5, 1, P_SILK);
    cv_rect(121, 104, 10, 1, P_SILK);
    cv_rect(171, 104, 12, 1, P_SILK);
    print_knob(207, 52, 24, CCP(PG_TUNE, EN_K4), EN_K4, !md, "Frequency", 0);
}
/* a fader at cx, its slot from y0 down h, at v of 0..span: the print's scale across it (a long line each half), a
 * dark slot split down its middle, a cap shaded across with a dark top and its white line (cyan while it moves) */
static void fader(int32_t cx, int32_t y0, int32_t h, int32_t v, int32_t span, uint32_t f)
{
    int32_t i, cy = y0 + h - 7 - (h - 14) * v / span;
    uint16_t silk = f & KF_DIM ? P_DIM : P_SILK;
    for (i = 0; i <= 10; i++)                /* the scale */
        cv_rect(cx - 13, y0 + 3 + (h - 7) * i / 10, 26, i % 5 ? 1 : 2, silk);
    cv_rect(cx - 5, y0, 10, h, grey(30));
    cv_rect(cx, y0, 1, h, grey(24));
    cv_rect(cx - 8, cy - 6, 19, 14, P_KSHADOW);   /* the cap: its shadow, its sides lit, its top */
    for (i = 0; i < 18; i++) {
        int32_t m = i < 17 - i ? i : 17 - i;
        cv_rect(cx - 9 + i, cy - 7, 1, 14, grey(f & KF_DIM ? 30 : 50 - 20 * (m > 4 ? 4 : m) / 4));
    }
    cv_rect(cx - 9, cy - 7, 18, 10, grey(20));
    cv_rect(cx - 9, cy - 3, 18, 2, f & KF_LIT ? P_CYAN : silk);
}
/* the ENVELOPES' Env Select (SELECT, on each of the group's pages): the switch, its names to its left; level with the
 * faders' middle (their slot 22..132) */
static void env_select(void)
{
    static const char *const SEL[3] = {"Amp Env", "Mod Env", "Amp+Mod"};
    uint32_t i;
    print_c(37, 40, "Env Select", P_SILK);
    for (i = 0; i < 3u; i++)
        cv_text(46 - text_w(&FONT_T, SEL[i]), 56 + 14 * (int32_t)i, &FONT_T, SEL[i], i == ui.env_sel ? P_SILK : P_DIM);
    slide_v(48, 56, 3, ui.env_sel, knob_lit(EN_SELECT) ? KF_LIT : 0u);
    tag_sv(48, 56, 3, EN_SELECT);
}
/* the ENVELOPES (the Bass Station II's): Env Select at the left (SELECT: Amp, Mod, Amp+Mod; what the faders set), the
 * Attack, Decay, Sustain and Release faders (K1 to K4). (Triggering: its own page, trig_draw; the velocities: the
 * group's mods) */
static void env_draw(void)
{
    static const char *const ST[4] = {"Attack", "Decay", "Sustain", "Release"};
    uint32_t i;
    panel_head("ENVELOPES");
    env_select();
    cv_rect(66, 77, 6, 1, P_SILK);           /* its line to the faders */
    for (i = 0; i < 4u; i++) {               /* the faders: K1 to K4, the envelope it picks (Amp+Mod: the amp's) */
        const param_t *q = knob_param(EN_K1 + i);
        int32_t cx = 92 + 40 * (int32_t)i;
        uint32_t lit = knob_lit(EN_K1 + i);
        fader(cx, 22, 110, param_get(q, &patch), 127, lit ? KF_LIT : 0u);
        tag(cx, 77, EN_K1 + i);
        print_c(cx, 138, ST[i], P_SILK);
    }
}
/* the ENVELOPES' Triggering, the Bass Station II's switch (K4, the switch in its column at the right): Autoglide,
 * Single, Multi (top to bottom), an LED at each, the labels left of them; of the envelope Env Select picks (Amp+Mod:
 * both, the amp's shown), as on a Bass Station II */
static void trig_draw(void)
{
    static const char *const TRIG[NENVT] = {"Multi", "Single", "Autoglide"};
    const uint32_t v = (uint32_t)param_get(knob_param(EN_K4), &patch);
    uint32_t i;
    panel_head("ENVELOPES");
    env_select();
    cv_rect(66, 77, 180 - text_w(&FONT_T, "Autoglide") - 66, 1, P_SILK);   /* Env Select's line to the switch it sets */
    print_c(180, 40, "Triggering", P_SILK);
    slide_v(203, 56, 3, (int32_t)(NENVT - 1u - v), knob_lit(EN_K4) ? KF_LIT : 0u);
    tag_sv(203, 56, 3, EN_K4);
    for (i = 0; i < NENVT; i++) {            /* (top to bottom: Autoglide, Single, Multi) */
        uint32_t w = NENVT - 1u - i;
        led(192, 67 + 10 * (int32_t)i, v == w);
        cv_text(184 - text_w(&FONT_T, TRIG[w]), 62 + 10 * (int32_t)i, &FONT_T, TRIG[w], v == w ? P_SILK : P_DIM);
    }
}
/* the mods' pages: a plate screwed onto the panel, as a modification to a Bass Station II would be: brushed aluminium,
 * its edges bevelled, a screw at each corner, its labels Dymo tape (white letters pressed into black); its knobs the
 * panel's, K1 on, the encoders the group's others are */
static void dymo(int32_t cx, int32_t y, const char *s, uint16_t c)   /* a strip of label tape centred on cx */
{
    int32_t w = text_w(&FONT_T, s) + 10, x = cx - w / 2;
    cv_rect(x + 1, y + 1, w, 12, grey(90));  /* (its shadow on the metal) */
    cv_rect(x, y, w, 12, RGB(16, 16, 20));
    cv_rect(x, y, w, 1, grey(60));
    cv_text(x + 5, y, &FONT_T, s, c);
}
/* a mod's knob on its plate, as every instrument's mods are laid: its label's tape over it, the knob at cx, ky (r its
 * skirt), its value printed under it; turning, its value popped up over it, its hint over its label */
static void mod_knob(int32_t cx, int32_t ky, int32_t r, int32_t v, int32_t span, uint32_t f, uint32_t k, const char *lbl,
                     const char *val)
{
    const int32_t ly = ky - r - 19, w = text_w(pr_font, val);
    bs2_knob(cx, ky, r, v, span, KF_PLATE | f | (knob_lit(k) ? KF_LIT : 0u));
    dymo(cx, ly, lbl, RGB(235, 235, 235));
    print_c(clamp(cx, 14 + w / 2, 226 - w / 2), ky + r + 6, val, grey(36));
    tag_v(cx, ky, k, val);
    if (ntags && tags[ntags - 1u].x == cx && tags[ntags - 1u].y == ky)   /* (its tag's, if it's shown) */
        tags[ntags - 1u].hy = (int16_t)ly;
}
static void screw(int32_t cx, int32_t cy)    /* a pan head, its cross */
{
    disc(cx + 1, cy + 1, 4, grey(80));
    shade_disc(cx, cy, 4, 175, 70);
    cv_rect(cx - 2, cy, 5, 1, grey(70));
    cv_rect(cx, cy - 2, 1, 5, grey(70));
}
static void plate(const char *grp)          /* a group's bar, the plate under it */
{
    int32_t y;
    panel_head(grp);
    cv_rect(14, 26, 220, 124, grey(8));      /* the plate: its shadow, brushed across, its edges */
    for (y = 0; y < 124; y++) {
        uint32_t h = (uint32_t)y * 2654435761u >> 27;
        cv_rect(10, 22 + y, 220, 1, grey(158 + (int32_t)(h % 16u) - (y % 3 == 0 ? 6 : 0)));
    }
    cv_rect(10, 22, 220, 1, grey(225));
    cv_rect(10, 22, 1, 124, grey(205));
    cv_rect(10, 145, 220, 1, grey(90));
    cv_rect(229, 22, 1, 124, grey(100));
    screw(18, 30);
    screw(221, 30);
    screw(18, 137);
    screw(221, 137);
}
static void mod_draw(void)
{
    static const char *const LBL[8][4] = {{"KEY TRACK", "LIMITER"}, {"VELOCITY", "RETRIGGER", "COUNT", "FIXED SUS"},
                                          {"KEYSYNC", "SPEED/SYNC", "SLEW"}, {"SEQ RETRIG", "SWING"},
                                          {"BASS SEND", "DRUM SEND", "PIANO SEND", "ORGAN SEND"},
                                          {"FILTER", "LFO1 PITCH", "LFO2 SPEED", "KEYS FROM"},
                                          {"FILTER", "LFO1 PITCH", "LFO2 FILT", "OSC2 PITCH"}, {"PAN", "WOW"}};
    static const char *const ENV_T[3] = {"ENV MOD: AMP ENV", "ENV MOD: MOD ENV", "ENV MOD: AMP+MOD"};
    const int env = ui.page == PG_EMOD ? 1 : ui.page == PG_LFO2 ? 2 : ui.page == PG_AMOD ? 3 : ui.page == PG_SMOD ? 4
                    : ui.page == PG_ATOUCH ? 5 : ui.page == PG_WHEELS ? 6 : ui.page == PG_STAPE ? 7 : 0;
    char bt[16];
    const char *grp = env == 4 || env == 7 ? "SPACE SOMETHING" : env == 1 ? "ENVELOPES" : env == 2 ? "LFOS" : env == 3 ? "ARPEGGIATOR"
                      : "FILTERS + EFFECTS";   /* (0: PG_XMOD, 5 AFTERTOUCH, 6 WHEELS) */
    uint32_t i, n = 0;
    char t[12];
    plate(grp);
    /* its title; the ENV group's: which envelope it sets, as Env Select is (SELECT), lit while it moves */
    bt[0] = 0;                               /* (WHEELS': its bend's range, on PRESET) */
    text_cat(bt, "BEND: ");
    knob_text(EN_PRESET, bt + 6);
    dymo(120, 30, env == 7 ? "TAPE" : env == 6 ? bt : env == 5 ? "AFTERTOUCH" : env == 4 ? (set.se_sync ? "TEMPO SYNC: ON" : "TEMPO SYNC: OFF") : env == 1 ? ENV_T[ui.env_sel]
                  : env == 2 ? (ui.lfo_sel ? "LFO MOD: LFO 2" : "LFO MOD: LFO 1") : env ? "ARP MODS" : "FX MODS",
         ((env == 1 || env == 2) && knob_lit(EN_SELECT)) || ((env == 4 || env == 6) && knob_lit(EN_PRESET)) ? P_CYAN : RGB(235, 235, 235));
    if (env == 1 || env == 2)                /* (its title: which envelope, which LFO; the echo's, its sync) */
        tag(120, 36, EN_SELECT);
    else if (env == 4 || env == 6)
        tag(120, 36, EN_PRESET);
    for (i = EN_K1; i <= EN_K4; i++)
        n += knob_param(i)->name != 0;
    for (i = 0; i < n; i++) {                /* its knobs, K1 on: each one's tape, its setting printed under it */
        const param_t *q = knob_param(EN_K1 + i);
        int32_t cx = 10 + 220 * (2 * (int32_t)i + 1) / (2 * (int32_t)n);
        knob_text(EN_K1 + i, t);
        mod_knob(cx, 86, n > 2u ? 16 : 20, param_get(q, page_rec(ui.page)) - q->lo, q->hi - q->lo, q->lo < 0 ? KF_BIP : 0u,
                 EN_K1 + i, LBL[env][i], t);
        if (env == 4) {                      /* (ECHO MODS: each send's PRE lamp, ECHO SENDS' switch) */
            led(cx - 10, 134, set.se_pre[i]);
            cv_text(cx - 3, 129, &FONT_T, "PRE", set.se_pre[i] ? P_SILK : P_DIM);
        }
    }
}
/* ECHO SENDS (SEL after ECHO MODS): each send's PRE/POST switch on K1-K4, its PRE lamp lit: PRE takes the send before
 * its instrument's level and MIX HOME's mute (the echo heard of a muted instrument), POST after them both */
static void ssend_draw(void)
{
    static const char *const LBL[4] = {"BASS SEND", "DRUM SEND", "PIANO SEND", "ORGAN SEND"};
    uint32_t i;
    plate("SPACE SOMETHING");
    dymo(120, 30, "SENDS: PRE / POST", RGB(235, 235, 235));
    for (i = 0; i < 4u; i++) {
        const int32_t cx = 10 + 220 * (2 * (int32_t)i + 1) / 8;
        const uint32_t v = set.se_pre[i];
        dymo(cx, 62, LBL[i], RGB(235, 235, 235));
        cv_text(cx - 20, 80, &FONT_T, "POST", v ? P_DIM : P_SILK);   /* (a slide switch, as GLOBAL's: POST left, PRE
                                              * right) */
        cv_text(cx + 20 - text_w(&FONT_T, "PRE"), 80, &FONT_T, "PRE", v ? P_SILK : P_DIM);
        slide_h(cx - 16, 91, 2, (int32_t)v, knob_lit(EN_K1 + i) ? KF_LIT : 0u);
        tag(cx, 100, EN_K1 + i);
        led(cx - 8, 124, (int)v);
        cv_text(cx - 1, 119, &FONT_T, "PRE", set.se_pre[i] ? P_SILK : P_DIM);
    }
}
/* PATCH NAME (SEL on the MASTER: the patch's mod, as the Bass Station II has no way to name one): the name's 16
 * letters, K1 the cursor, K2 its letter (NAME_CH), K3 the name cleared from the cursor on; SAVE keeps it with the
 * sound. Said whole as it changes */
static int name_turn(uint32_t k, int32_t e)
{
    char w[PNAME_N + 1u], *nm = name_cur();
    uint32_t i;
    if (k == EN_K1)
        ui.name_at = (uint8_t)clamp((int32_t)ui.name_at + e, 0, PNAME_N - 1);
    else if (k == EN_K2) {
        for (i = 0; i < ui.name_at; i++)     /* (a letter past the end: spaces up to it) */
            if (!nm[i])
                nm[i] = ' ';
        i = (uint32_t)(((int32_t)name_ch(nm[ui.name_at]) + e % (int32_t)NNAME_CH + (int32_t)NNAME_CH)
                       % (int32_t)NNAME_CH);
        nm[ui.name_at] = NAME_CH[i];
        name_changed();
    } else if (k == EN_K3) {
        for (i = ui.name_at; i < PNAME_N; i++)
            nm[i] = 0;
        name_changed();
    } else
        return 0;
    for (i = 0; i < PNAME_N && nm[i]; i++)
        w[i] = nm[i];
    w[i] = 0;
    app_say(ui.b3 ? "ORGAN NAME" : "PATCH NAME", i ? w : "NO NAME");
    return 0;
}
static void name_draw(void)
{
    static const char *const LBL[3] = {"CURSOR", "LETTER", "CLEAR"};
    char t[4] = {0}, *nm = name_cur();
    uint32_t i;
    plate(ui.b3 ? "ORGAN" : "PATCH");
    dymo(120, 30, ui.b3 ? "ORGAN NAME" : "PATCH NAME", RGB(235, 235, 235));
    for (i = 0; i < PNAME_N; i++) {          /* its letters, a cell each; the cursor's lit, underlined */
        const int32_t x = 24 + 12 * (int32_t)i;
        const int at = i == ui.name_at;
        cv_rect(x, 46, 11, 20, at ? P_CDIM : grey(28));
        t[0] = nm[i] > ' ' ? nm[i] : 0;
        t[1] = 0;
        if (t[0])
            print_c(x + 6, 50, t, at ? P_CYAN : RGB(235, 235, 235));
        if (at)
            cv_rect(x, 64, 11, 2, P_CYAN);
    }
    for (i = 0; i < 3u; i++) {               /* its knobs, each one's tape, what it sets under it */
        const int32_t cx = 10 + 220 * (2 * (int32_t)i + 1) / 6;
        const int32_t v = i == 0u ? ui.name_at : i == 1u ? (int32_t)name_ch(nm[ui.name_at]) : 0;
        const int32_t span = i == 0u ? PNAME_N - 1 : i == 1u ? (int32_t)NNAME_CH - 1 : 1;
        knob_text(EN_K1 + i, t);
        mod_knob(cx, 104, 14, v, span, 0u, EN_K1 + i, LBL[i], t);
    }
}
/* The RMI's pages, after its photos: one strip over its keys, brushed silver in bands, the BASS slider at its left,
 * seven white stop tablets between two black blocks, the VOL slider at its right; a black case, its lid's slots, a
 * silver badge. A tablet down: lit under; a slider's cap black, its name on it */
static void rmi_voice_text(char *t)          /* the tone tablets down, as a voice: "HARPSI", "PNO+HRP PP+LUTE" */
{
    uint32_t i, n = 0;
    t[0] = 0;
    for (i = 0; i < NRT; i++)
        n += set.rmi_tabs >> i & 1u;
    for (i = 0; i < NRT; i++)
        if (set.rmi_tabs >> i & 1u) {
            if (t[0])
                text_cat(t, "+");
            text_cat(t, n > 1u ? RT_ABBR[i] : RT_NAME[i]);
        }
    if (!n)
        text_cat(t, "NO TONE");
}
static uint32_t rmi_down(void)               /* the tablets down, a bit each (RT order: the voice's, ORGAN, ACCENTER) */
{
    return (set.rmi_tabs & 31u) | (set.rmi_organ ? 32u : 0u) | (set.rmi_accent ? 64u : 0u);
}
/* PIANO PANEL: the strip up close, as its photo has it (PANEL_CENTER, tools/rmi_local's measures), 0.5 a pixel
 * from x 380, y 470: too wide for the screen, so it slides (rp_vx) to what's being set, as the drums' channels do:
 * PRESET the voice's tablets, K1 the BASS slider, K2 ORGAN MODE, K3 ACCENTER, K4 the VOL slider */
#define RPX(x) ((int32_t)(((x) - 380) / 2) - rp_x)
#define RPY(y) ((int32_t)(((y) - 470) / 2))
static int32_t rp_x;                         /* (the view's left, in the strip's columns: rsel_draw's) */
static float rp_vx = -1.0f;                  /* the view sliding there (-1: not yet: at once) */
static uint8_t rp_moving;                    /* still sliding: the next frame draws it again */
static const int16_t RT_X[7][2] = {{887, 985}, {998, 1096}, {1109, 1207}, {1219, 1317}, {1328, 1426}, {1436, 1534},
                                   {1545, 1644}};
static const char *const RT_LBL[7][2] = {{"PIANO", 0}, {"PIANO", "PP"}, {"HARPSI", 0}, {"HARPSI", "PP"}, {"LUTE", 0},
                                         {"ORGAN", "MODE"}, {"ACCENTER", 0}};   /* (as the tablets' own print) */
/* a toggle: its face x..x+w from y to f, its front in shadow f to b (darker to the foot); down (d): greyer, lit */
static void tog_draw(int32_t x, int32_t y, int32_t w, int32_t f, int32_t b, int32_t d)
{
    const uint16_t face = d ? RGB(214, 213, 196) : RGB(232, 231, 212), edge = d ? RGB(192, 191, 176) : RGB(210, 209, 192);
    int32_t r;
    cv_rect(x + 1, y, w - 2, 1, face);       /* (its top corners round) */
    cv_rect(x, y + 1, w, f - y - 1, face);
    cv_rect(x, y + 1, 1, f - y - 1, edge);
    cv_rect(x + w - 1, y + 1, 1, f - y - 1, edge);
    cv_rect(x, f - 1, w, 1, RGB(244, 243, 230));
    for (r = f; r < b; r++) {
        const int32_t g = 150 - 50 * (r - f) / (b - f > 1 ? b - f : 1);
        cv_rect(x, r, w, 1, RGB(g, g, g - 6));
    }
    if (d)
        cv_rect(x + 3, f + (b - f) / 2 - 1, w - 6, 2, P_CYAN);
}
static void rmi_slider(int32_t sx, int32_t v, const char *name, uint32_t k)   /* its slot at photo x sx, its cap at v */
{
    const int32_t x = RPX(sx), y0 = RPY(484), y1 = RPY(734), h = RPY(622) - RPY(568), lit = knob_lit(k);
    const int32_t y = y1 - h / 2 - (y1 - y0 - h) * v / 127;
    const uint16_t c = lit ? P_CYAN : grey(235);
    cv_rect(x - 2, y0, 5, y1 - y0, RGB(8, 8, 8));
    cv_rect(x - 23, y - h / 2, 47, h, RGB(12, 12, 12));   /* its cap: black, its name in a white box, lit as it moves */
    cv_rect(x - 20, y - h / 2 + 3, 41, 1, c);
    cv_rect(x - 20, y + h / 2 - 4, 41, 1, c);
    cv_rect(x - 20, y - h / 2 + 3, 1, h - 6, c);
    cv_rect(x + 20, y - h / 2 + 3, 1, h - 6, c);
    cv_text(x - text_w(&FONT_T, name) / 2, y - 5, &FONT_T, name, c);
    tag(x, y + h / 2 + 6, k);
    if (k == EN_SELECT)                      /* (the VOL fader's: K4 too) */
        tag(x, y + h / 2 + 20, EN_K4);
}
static void rsel_draw(void)
{
    const uint32_t dn = rmi_down(), k = ui.last_enc, c = rt_cur();
    int32_t i, f;
    float to;
    f = k == EN_K1 ? 507 : k == EN_K4 || k == EN_SELECT ? 2028 : k == EN_K2 ? (RT_X[5][0] + RT_X[5][1]) / 2
        : k == EN_K3 ? (RT_X[6][0] + RT_X[6][1]) / 2 : (RT_X[c][0] + RT_X[c][1]) / 2;   /* (else the cursor's tablet) */
    to = fm_clampf((float)((f - 380) / 2 - 120), 0.0f, (float)((2150 - 380) / 2 - 240));
    rp_vx = rp_vx < 0.0f ? to : rp_vx + (to - rp_vx) * 0.35f;   /* (eased: a third of the way a frame) */
    rp_moving = fm_fabsf(to - rp_vx) > 0.5f;
    rp_x = (int32_t)(rp_vx + 0.5f);
    cv_rect(0, 0, 240, TALL_H, RGB(10, 11, 10));
    {                                        /* the bands, their stripes (each about 30 of the photo's rows) */
        static const int16_t TOP[3][2] = {{425, 445}, {475, 505}, {535, 555}}, LOW[3][2] = {{618, 650}, {680, 707}, {738, 769}};
        cv_rect(0, RPY(419), 240, RPY(588) - RPY(419), RGB(182, 189, 182));
        cv_rect(0, RPY(588), 240, RPY(618) - RPY(588), RGB(106, 117, 108));
        cv_rect(0, RPY(618), 240, RPY(805) - RPY(618), RGB(132, 144, 128));
        cv_rect(0, RPY(805), 240, TALL_H - RPY(805), RGB(115, 116, 113));
        for (i = 0; i < 3; i++) {
            cv_rect(0, RPY(TOP[i][0]), 240, RPY(TOP[i][1]) - RPY(TOP[i][0]), RGB(195, 203, 196));
            cv_rect(0, RPY(LOW[i][0]), 240, RPY(LOW[i][1]) - RPY(LOW[i][0]), RGB(165, 176, 166));
        }
    }
    rmi_slider(507, set.rmi_bass, "BASS", EN_K1);
    rmi_slider(2028, 127 - set.rvol_off, "VOL", EN_SELECT);
    cv_rect(RPX(778), RPY(485), RPX(1752) - RPX(778), RPY(735) - RPY(485), RGB(12, 12, 12));   /* the toggles' black
                                              * frame, its ends the black blocks */
    cv_rect(RPX(780), RPY(489), RPX(875) - RPX(780), 1, grey(60));   /* (their gloss) */
    cv_rect(RPX(1655), RPY(489), RPX(1750) - RPX(1655), 1, grey(60));
    for (i = 0; i < 7; i++) {                /* the toggles: rockers, as the photo's: an ivory face (its top corners
                                              * round, its edges a shade darker, a bright lip at its foot) over the
                                              * front in shadow; down: the face lower, greyer, the front lit */
        const int32_t x = RPX(RT_X[i][0]), w = RPX(RT_X[i][1]) - x, d = (int32_t)(dn >> i & 1u), y = RPY(491) + 4 * d;
        const int32_t f = RPY(688) + 2 * d, b = RPY(728);
        if (x > 240 || x + w < 0)
            continue;
        tog_draw(x, y, w, f, b, d);
        if (RT_LBL[i][1]) {
            cv_text(x + w / 2 - text_w(&FONT_T, RT_LBL[i][0]) / 2, RPY(568) + 2 * d, &FONT_T, RT_LBL[i][0], RGB(10, 10, 10));
            cv_text(x + w / 2 - text_w(&FONT_T, RT_LBL[i][1]) / 2, RPY(568) + 9 + 2 * d, &FONT_T, RT_LBL[i][1], RGB(10, 10, 10));
        } else
            cv_text(x + w / 2 - text_w(&FONT_T, RT_LBL[i][0]) / 2, RPY(578) + 2 * d, &FONT_T, RT_LBL[i][0], RGB(10, 10, 10));
    }
    {                                        /* the cursor: its toggle outlined (PRESET or SEL moves it, ALGO switches it) */
        const int32_t x = RPX(RT_X[c][0]), w = RPX(RT_X[c][1]) - x, y = RPY(487), h = RPY(732) - y;
        cv_rect(x - 2, y, w + 4, 2, P_CYAN);
        cv_rect(x - 2, y + h - 2, w + 4, 2, P_CYAN);
        cv_rect(x - 2, y, 2, h, P_CYAN);
        cv_rect(x + w, y, 2, h, P_CYAN);
        tag(x + w / 2, RPY(640), EN_PRESET);
        tag_note("Turn: along the toggles");
        tag(x + w / 2, RPY(560), EN_ALGO);
        tag_note("Turn: this toggle on or off");
    }
    tag((RPX(RT_X[5][0]) + RPX(RT_X[5][1])) / 2, RPY(660), EN_K2);
    tag((RPX(RT_X[6][0]) + RPX(RT_X[6][1])) / 2, RPY(660), EN_K3);
}
/* PIANO PRESETS: the toggles' section whole, BASS and VOL beside it (drawn to fit, not to the photo's scale); each
 * knob turned dives in on PIANO PANEL's, as a HOME's (zoom_rmi); SEL there, up close */
static void se_lbl(int32_t cx, int32_t y, const char *s, uint16_t c);
enum { RV_X = 32, RV_W = 176, RV_Y = 34, RV_H = 90 };   /* the toggles' row, the frame round it */
static const char *const RV_LBL[7][2] = {{"PIANO", 0}, {"PIANO", "PP"}, {"HARPSI", 0}, {"HARPSI", "PP"}, {"LUTE", 0},
                                         {"ORGAN", "MODE"}, {"ACCENT", 0}};
static int32_t rv_tx(uint32_t i) { return RV_X + (int32_t)i * RV_W / 7 + RV_W / 14; }   /* toggle i's middle */
static void rv_slider(int32_t x, int32_t v, const char *name, uint32_t k)
{
    const int32_t y0 = RV_Y, y1 = RV_Y + RV_H, h = 10, y = y1 - h / 2 - (y1 - y0 - h) * v / 127;
    const uint16_t c = knob_lit(k) ? P_CYAN : grey(235);
    cv_rect(x - 1, y0, 3, y1 - y0, RGB(8, 8, 8));
    cv_rect(x - 9, y - h / 2, 19, h, RGB(12, 12, 12));
    cv_rect(x - 7, y - h / 2 + 2, 15, 1, c);
    cv_rect(x - 7, y + h / 2 - 3, 15, 1, c);
    cv_rect(x - 7, y - h / 2 + 2, 1, h - 4, c);
    cv_rect(x + 7, y - h / 2 + 2, 1, h - 4, c);
    se_lbl(x, y1 + 6, name, P_SILK);
    tag(x, y + 12, k);
    if (k == EN_SELECT)
        tag(x, y + 26, EN_K4);
}
static void rview_draw(void)
{
    const uint32_t dn = rmi_down(), c = rt_cur();
    int32_t i;
    cv_rect(0, 0, 240, TALL_H, RGB(14, 14, 14));   /* the case's black, the silver strip, its grooves */
    cv_rect(0, 18, 240, 1, grey(70));
    for (i = 22; i < 140; i++)
        cv_rect(0, i, 240, 1, (i - 22) / 7 & 1 ? RGB(150, 162, 150) : RGB(188, 196, 188));
    cv_rect(RV_X - 8, RV_Y - 3, RV_W + 16, RV_H + 6, RGB(12, 12, 12));   /* the frame, its black ends */
    cv_rect(RV_X - 7, RV_Y - 1, 6, 1, grey(60));
    cv_rect(RV_X + RV_W + 1, RV_Y - 1, 6, 1, grey(60));
    for (i = 0; i < 7; i++) {                /* the toggles: rockers, as PIANO PANEL's (tog_draw) */
        const int32_t x = RV_X + i * RV_W / 7 + 1, w = RV_W / 7 - 2, d = (int32_t)(dn >> i & 1u), y = RV_Y + 3 * d;
        tog_draw(x, y, w, RV_Y + RV_H - 15 + d, RV_Y + RV_H, d);
        se_lbl(rv_tx((uint32_t)i), RV_Y + (RV_LBL[i][1] ? 30 : 35) + d, RV_LBL[i][0], RGB(10, 10, 10));
        if (RV_LBL[i][1])
            se_lbl(rv_tx((uint32_t)i), RV_Y + 37 + d, RV_LBL[i][1], RGB(10, 10, 10));
    }
    {                                        /* the cursor's toggle outlined (PRESET switches it, SEL there moves it) */
        const int32_t x = RV_X + (int32_t)c * RV_W / 7 - 1, w = RV_W / 7 + 2;
        cv_rect(x, RV_Y - 2, w, 2, P_CYAN);
        cv_rect(x, RV_Y + RV_H, w, 2, P_CYAN);
        cv_rect(x, RV_Y - 2, 2, RV_H + 4, P_CYAN);
        cv_rect(x + w - 2, RV_Y - 2, 2, RV_H + 4, P_CYAN);
    }
    rv_slider(12, set.rmi_bass, "BASS", EN_K1);
    rv_slider(228, 127 - set.rvol_off, "VOL", EN_SELECT);
    tag(rv_tx(c), RV_Y + 64, EN_PRESET);
    tag_note("Turn: along the toggles");
    tag(rv_tx(c), RV_Y + 48, EN_ALGO);
    tag_note("Turn: this toggle on or off");
    tag(rv_tx(5), RV_Y + 80, EN_K2);
    tag(rv_tx(6), RV_Y + 80, EN_K3);
}
/* RMI HOME (Piano Something 368X): as the other two HOMEs, its name, what plays (no display: the 368X has none); the strip
 * (PIANO PANEL's) slid down to the keys (the footer's, its keyboard); between them its notes as they ring, each a bar at
 * its key's place as tall as its level now, the most it reached falling slowly over it (rbar_paint) */
/* the piano on its legs, as FRONT2 has it (tools/rmi_face.py's: the photo at 1000 px wide, levelled; 0.45 of its
 * pixels, its axis, x 483.5, the screen's middle; the rail's foot, y 274, at row 140, the legs' tops under it). RFX
 * rounds away from the axis, so a part and its mirror (967 - x) land a pixel for a pixel */
static int32_t rfx(float x)
{
    const float v = (x - 483.5f) * 0.45f;
    return 120 + (int32_t)(v >= 0.0f ? v + 0.5f : v - 0.5f);
}
#define RFX(x) rfx((float)(x))
#define RFY(y) (140 - (int32_t)((274.0f - (float)(y)) * 0.45f + 0.5f))
static void seg_display(int32_t x, int32_t y, const char *t, uint32_t n);
enum { RB_X = 6, RB_Y = 54, RB_W = 228, RB_H = 30 };   /* the bars' place, over the front panel (the voice's line
                                                  * above them) */
static float rb_pk[RMI_NK];                  /* each key's mark: the most its level reached, falling */
static uint32_t rb_at;                       /* (when the marks last fell) */
static int rbar_live(void)                   /* a note ringing, or a mark still falling */
{
    uint32_t i;
    for (i = 0; i < RMI_NV; i++)
        if (rmi.v[i].key != RMI_NK)
            return 1;
    for (i = 0; i < RMI_NK; i++)
        if (rb_pk[i] > 0.0f)
            return 1;
    return 0;
}
static void rbar_paint(void)
{
    float lv[RMI_NK];
    uint32_t i, now = plat_ms();
    const float fall = (float)(now - rb_at) * (1.0f / 900.0f);   /* (a mark falls the whole height in 0.9 s) */
    rb_at = now;
    for (i = 0; i < RMI_NK; i++)
        lv[i] = 0.0f;
    for (i = 0; i < RMI_NV; i++) {           /* each voice's level now, on its key (0..1 over 40 dB) */
        const rmi_voice_t *v = &rmi.v[i];
        if (v->key < RMI_NK) {
            const float l = (v->g[0] + v->g[1] + v->g[2]) * v->rel * v->vg;
            const float h = l > 1e-4f ? fm_clampf(1.0f + 20.0f * fm_log2f(l) * 0.30103f / 40.0f, 0.0f, 1.0f) : 0.0f;
            lv[v->key] = fm_maxf(lv[v->key], h);
        }
    }
    cv_rect(RB_X, RB_Y + RB_H, RB_W, 1, grey(40));   /* (its floor) */
    for (i = 0; i < RMI_NK; i++) {
        const int32_t x = RB_X + (int32_t)i * (RB_W - 3) / (int32_t)(RMI_NK - 1u);
        rb_pk[i] = fm_maxf(lv[i], rb_pk[i] - fall);
        if (lv[i] > 0.0f) {
            const int32_t h = (int32_t)(lv[i] * RB_H + 0.5f);
            cv_rect(x, RB_Y + RB_H - h, 3, h, P_CDIM);
            cv_rect(x, RB_Y + RB_H - h, 3, h > 2 ? 2 : h, P_CYAN);
        }
        if (rb_pk[i] > 0.02f)                /* (its mark, falling) */
            cv_rect(x, RB_Y + RB_H - (int32_t)(rb_pk[i] * RB_H), 3, 1, P_SILK);
        else
            rb_pk[i] = 0.0f;
    }
}
static void rbar_frame(void)                 /* the bars alone, over HOME as it's drawn */
{
    cv_begin(240, RB_H + 1, P_BG);
    cv_oy = -RB_Y;
    rbar_paint();
    cv_blit(0, 20 + RB_Y);
}
/* RMI HOME's piano, its case to its legs' tops: each row's band as rmi_face measured it, the case's left edge (its
 * outline's knees; the right the left's mirror), the keys (40 white, F to C, a black key on each F G A C D), the rail's
 * straps and buckles, the legs' chrome mounts and rods (the left's lines; the right's their mirror) */
static void rmi_case(void)
{
    static const int16_t KY[11] = {160, 163, 201, 205, 210, 223, 250, 256, 263, 271, 274},
                         KX[11] = {248, 246, 242, 240, 236, 236, 229, 229, 230, 234, 238};
    static const float ROD[4][3] = {{291.2f, -0.0801f, 74}, {284.1f, -0.0291f, 188}, {321.5f, -0.1173f, 133},
                                    {327.4f, -0.0982f, 175}};   /* (x = a + b y, the photo's shade) */
    static const int16_t BK[4] = {286, 298, 370, 383};   /* (the left strap's buckles; the right's their mirror) */
    int32_t y, i;
    for (y = RFY(157); y < TALL_H; y++) {
        const float py = 274.0f - (float)(140 - y) / 0.45f;
        int32_t xl, xr;
        uint16_t c;
        if (py < 160.0f) {                   /* the lid's top, going back: grey, its seven bumps */
            cv_rect(RFX(297), y, RFX(670) - RFX(297), 1, RGB(156, 160, 159));
            for (i = 0; i < 7; i++)
                cv_rect(RFX(483.5f + 45.5f * (float)(i - 3)) - 1, y, 2, 1, grey(40));
            continue;
        }
        if (py >= 274.5f) {                  /* the legs: the mounts, then the rods splaying out */
            if (py < 287.0f) {               /* (a mount: its bright left block, its shaded right, the left's foot
                                              * higher; the right mount the left's mirror) */
                const int32_t a = RFX(256), m = RFX(271), b = RFX(301);
                const int fl = py < 283.0f, top = py < 276.5f;
                if (fl)
                    cv_rect(a, y, m - a, 1, top ? grey(235) : grey(205)), cv_rect(240 - m, y, m - a, 1, top ? grey(235) : grey(205));
                cv_rect(m, y, b - m, 1, top ? grey(200) : py < 285.0f ? grey(92) : grey(170));
                cv_rect(240 - b, y, b - m, 1, top ? grey(200) : py < 285.0f ? grey(92) : grey(170));
                cv_rect(a, y, 1, 1, grey(70)), cv_rect(239 - a, y, 1, 1, grey(70));
                continue;
            }
            for (i = 0; i < 4; i++) {        /* (a rod: its shaded edge, its bright core) */
                const int32_t x = RFX(ROD[i][0] + ROD[i][1] * py);
                cv_rect(x - 1, y, 1, 1, grey(70 + (int32_t)(ROD[i][2] * 0.3f)));
                cv_rect(x, y, 1, 1, grey(150 + (int32_t)(ROD[i][2] * 0.4f)));
                cv_rect(239 - x, y, 1, 1, grey(70 + (int32_t)(ROD[i][2] * 0.3f)));
                cv_rect(239 - x - 1, y, 1, 1, grey(150 + (int32_t)(ROD[i][2] * 0.4f)));
            }
            continue;
        }
        for (i = 0; i < 10 && py >= (float)KY[i + 1]; i++)
            ;
        {
            const float f = i < 10 ? (py - (float)KY[i]) / (float)(KY[i + 1] - KY[i]) : 1.0f;
            const float l = (float)KX[i] + f * (float)((i < 10 ? KX[i + 1] : KX[i]) - KX[i]);
            xl = RFX(l), xr = 240 - xl;
        }
        c = py < 176.0f ? (py >= 163.0f && py < 165.5f ? grey(92) : RGB(37, 38, 37))   /* the lid, its shine */
          : py < 210.0f ? RGB(37, 38, 37)                                             /* (the panel's frame) */
          : py < 223.0f ? RGB(106, 109, 106)                                          /* the strip over the keys */
          : py < 250.0f ? RGB(12, 13, 11)                                             /* the key bed's black */
          : py < 268.0f ? RGB(27, 27, 26) : RGB(44, 44, 43);                          /* the rail, lit at its foot */
        cv_rect(xl, y, xr - xl, 1, c);
        cv_rect(xl, y, 1, 1, grey(100));     /* (lit at its edges, to stand off the screen's black) */
        cv_rect(xr - 1, y, 1, 1, grey(100));
        if (py >= 176.0f && py < 210.0f) {   /* the sage panel, its grooves (5.35 photo pixels apart) */
            const float s = 0.5f + 0.5f * fm_cosf((py - 177.0f) * (6.2832f / 5.35f));
            cv_rect(RFX(253), y, RFX(714) - RFX(253), 1,
                    RGB(160 - (int32_t)(19.0f * s), 172 - (int32_t)(19.0f * s), 158 - (int32_t)(21.0f * s)));
        } else if (py >= 232.0f && py < 250.0f)   /* the keys: white, their fronts in shade */
            cv_rect(RFX(252), y, RFX(693) - RFX(252), 1, py < 242.0f ? RGB(224, 226, 214) : RGB(100, 92, 80));
    }
    cv_rect(RFX(596), RFY(216), RFX(699) - RFX(596), 2, RGB(206, 209, 200));   /* the label plate, the button */
    cv_rect(RFX(710), RFY(234), RFX(719) - RFX(710), 2, RGB(220, 220, 210));
    for (i = 1; i < 40; i++) {               /* the white keys' gaps, the black keys */
        const float x = 252.0f + (float)i * (441.0f / 40.0f);
        const int32_t k = i % 7;
        cv_rect(RFX(x), RFY(232), 1, RFY(250) - RFY(232), RGB(60, 58, 52));
        if (k == 1 || k == 2 || k == 3 || k == 5 || k == 6)
            cv_rect(RFX(x - 3.5f), RFY(232), RFX(x + 3.5f) - RFX(x - 3.5f), RFY(238) - RFY(232), RGB(18, 18, 18));
    }
    for (i = 0; i < 2; i++) {                /* the straps (their edges), the buckles' chrome frames */
        const int32_t a = RFX(BK[1]), b = RFX(BK[2]);
        const int32_t x0 = i ? 240 - b : a, w = b - a;
        cv_rect(x0, RFY(258), w, 1, grey(52));
        cv_rect(x0, RFY(268), w, 1, grey(52));
    }
    for (i = 0; i < 4; i++) {
        const int32_t a = RFX(BK[i & 2]), b = RFX(BK[(i & 2) + 1]), t = RFY(257), h = RFY(270) - t;
        const int32_t x0 = i & 1 ? 240 - b : a, w = b - a;
        cv_rect(x0, t, w, h, grey(190));
        cv_rect(x0 + 1, t + 1, w - 2, h - 2, RGB(30, 30, 30));
    }
}
static void rhome_draw(void)
{
    char vc[32];
    int32_t y;
    cv_rect(0, 0, 240, TALL_H, P_BG);
    cv_text(10, 12, &FONT_B, "PIANO", P_SILK);   /* the name; under its line the voice and its toggles (no display:
                                              * the 368X has none) */
    cv_text(cv_text(10, 30, &FONT_B, "SOMETHING", P_SILK) + 5, 30, &FONT_B, "368X", P_BAR);
    cv_rect(10, 49, 116, 2, P_BAR);
    {                                        /* (as SPACE's mode: the voice at the top right, a line each kind down:
                                              * the pianos, the harpsichords and the lute, ORGAN MODE, ACCENTER) */
        static const uint8_t G0[2] = {0, 2}, G1[2] = {2, NRT};
        static const char *const PP[NRT] = {"PIANO", "PP", "HARPSI", "PP", "LUTE"};
        uint32_t g, i;
        y = 6;
        for (g = 0; g < 2u; g++) {
            vc[0] = 0;
            for (i = G0[g]; i < G1[g]; i++)
                if (set.rmi_tabs >> i & 1u) {
                    if (vc[0])
                        text_cat(vc, " + ");
                    text_cat(vc, i == 1u || i == 3u ? (set.rmi_tabs >> (i - 1u) & 1u ? PP[i] : RT_NAME[i]) : PP[i]);
                }
            if (vc[0])
                cv_text(232 - text_w(&FONT_XS, vc), y, &FONT_XS, vc, P_CYAN), y += 12;
        }
        if (y == 6)
            cv_text(232 - text_w(&FONT_XS, "NO TONE"), y, &FONT_XS, "NO TONE", P_CYAN), y += 12;
        y += 2;
        if (set.rmi_organ)
            cv_text(232 - text_w(&FONT_T, "ORGAN MODE"), y, &FONT_T, "ORGAN MODE", P_SILK), y += 9;
        if (set.rmi_accent)
            cv_text(232 - text_w(&FONT_T, "ACCENTER"), y, &FONT_T, "ACCENTER", P_SILK);
        tag_at(232 - text_w(&FONT_XS, "SEL: PIANO PRESETS") / 2, 10, "SEL: PIANO PRESETS", 1);   /* (the toggles up
                                              * close; PRESET's own tag on the panel) */
    }
    rbar_paint();
    rmi_case();
    {                                        /* BASS and VOL: slots, caps; the toggles' block, each lit as it's down */
        const uint32_t dn = rmi_down();
        const int32_t t = RFY(182), h = RFY(204) - t, ch = RFY(199) - RFY(191);
        uint32_t i;
        cv_rect(RFX(417), t, 1, h, RGB(10, 10, 10));
        cv_rect(RFX(552), t, 1, h, RGB(10, 10, 10));
        cv_rect(RFX(413), t + (h - ch) * (127 - set.rmi_bass) / 127, RFX(421) - RFX(413), ch, RGB(10, 10, 10));
        cv_rect(RFX(549), t + (h - ch) * set.rvol_off / 127, RFX(556) - RFX(549), ch, RGB(10, 10, 10));
        cv_rect(RFX(441), RFY(182), RFX(529) - RFX(441), RFY(205) - RFY(182), RGB(12, 12, 12));
        for (i = 0; i < 7u; i++)             /* (the tabs, x 451 to 518 at 9.6 apart: each a pixel apart on screen) */
            cv_rect(RFX(451) + (int32_t)i * (RFX(518) - RFX(451) + 1) / 7, RFY(183), (RFX(518) - RFX(451) + 1) / 7 - 1,
                    RFY(201) - RFY(183), dn >> i & 1u ? P_CYAN : RGB(231, 230, 213));
        tag(RFX(485), RFY(193), EN_PRESET);
        tag_note("Turn: along the toggles");
    }
}
/* RMI HOME's knob k (K1-K4) turned: RMI PANEL's, the camera in on it from the strip, as HOME's on the bass's pages */
static void zoom_rmi(uint32_t k)             /* (its box: the toggles on the front panel; on PIANO PRESETS, the control's) */
{
    if (ui.page == PG_RVIEW || (zoom.home && zoom.hp == PG_RVIEW)) {
        const uint32_t c = rt_cur();
        const int32_t x = k == EN_K1 ? 12 : k == EN_SELECT || k == EN_K4 ? 228 : rv_tx(k == EN_K2 ? 5u : k == EN_K3 ? 6u : c);   /* (PRESET,
                                              * ALGO: the cursor's) */
        zoom_dive(PG_RVIEW, PG_RSEL, k, 0, (int16_t)clamp(x, 52, 188), RV_Y + RV_H / 2, fm_log2f(240.0f / 104.0f));
        return;
    }
    zoom_dive(PG_RHOME, PG_RSEL, k, 0, (int16_t)RFX(485), (int16_t)RFY(193), fm_log2f(240.0f / (float)(RFX(580) - RFX(390))));
}
/* SPACE ECHO's pages: the RE-201's front panel as Tone Tweakers' photo of it has it (photo 1, at 800 px wide: SP_* are
 * its pixels, tools-free: measured off a grid), drawn at each page's scale: HOME the whole case on the keys, INPUT the
 * left of the panel up close (photos 2, 3: PEAK, the VU meter, the volumes, MODE SELECTOR), PANEL the right (4, 5: the
 * tone, reverb and echo knobs, the lamp, POWER). The name and badge are this project's, as the other two HOMEs' */
static int32_t sp_k, sp_x0, sp_y0, sp_oy;    /* the page's scale (1024ths), the photo's point at the canvas's left, row sp_oy */
#define SPX(x) (((int32_t)(x) - sp_x0) * sp_k / 1024)
#define SPY(y) (((int32_t)(y) - sp_y0) * sp_k / 1024 + sp_oy)
#define SPR(r) (((int32_t)(r) * sp_k + 512) / 1024)
#define SE_GREEN RGB(58, 82, 54)               /* the panel's green, its black, the jack strip's aluminium */
#define SE_BLACK RGB(16, 17, 16)
#define SE_ALU RGB(196, 198, 194)
#define SE_VU_REF (0.35f * SE_SAT * 0.64f)     /* 0 VU: a tone's level where the tape starts to squeeze (its mean, as a VU's) */
static void se_view(uint32_t g)              /* the page's camera on the photo */
{
    if (g == PG_SHOME)                       /* the whole case, its lid seen from above to its feet (on the keys), its
                                              * axis (x 400) the screen's middle */
        sp_k = 333, sp_x0 = 30, sp_y0 = 424, sp_oy = TALL_H;
    else                                     /* the panel's left or right, the aluminium strip to the jacks */
        sp_k = 859, sp_x0 = g == PG_SIN ? 118 : 402, sp_y0 = 186, sp_oy = 0;
}
/* the panel's print, as small as the RE-201's: 3 x 5 letters (rows top down, three bits each, the left the high), 4 apart:
 * 0-9, A-Z, '.', '-', '+'; centred on cx, its top y */
static const uint16_t SE_MICRO[39] = {0x7B6F, 0x2C97, 0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39EF, 0x7292, 0x7BEF, 0x7BCE,
                                      0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x5BED, 0x7497, 0x126A,
                                      0x5BAD, 0x4927, 0x5FED, 0x6B6D, 0x2B6A, 0x6BA4, 0x2B73, 0x6BAD, 0x388E, 0x7492,
                                      0x5B6F, 0x5B6A, 0x5BFD, 0x5AAD, 0x5A92, 0x72A7, 0x0002, 0x01C0, 0x05D0};
static void se_lbl(int32_t cx, int32_t y, const char *s, uint16_t c)
{
    int32_t x = cx - ((int32_t)__builtin_strlen(s) * 4 - 1) / 2, i;
    for (; *s; s++, x += 4) {
        const char ch = *s;
        const int g = ch >= '0' && ch <= '9' ? ch - '0' : ch >= 'A' && ch <= 'Z' ? ch - 'A' + 10 : ch == '.' ? 36
                      : ch == '-' ? 37 : ch == '+' ? 38 : -1;
        for (i = 0; g >= 0 && i < 15; i++)
            if (SE_MICRO[g] >> (14 - i) & 1u)
                cv_pset(x + i % 3, y + i / 3, c);
    }
}
/* a knob as the RE-201's: its scale's 11 ticks (0..10, 7 to 5 o'clock), a ribbed chrome skirt (centre cx, cy), a white cap
 * low in it, its line at angle a; lit (its line cyan) as encoder k turns (NE: none) */
static void se_knob(int32_t cx, int32_t cy, int32_t r, float a, uint32_t k, int ticks)
{
    int32_t i, x, y, x1, y1;
    for (i = 0; i < 11 && ticks; i++) {
        pt_at(cx, cy, r + (r > 8 ? 4 : 2), ((float)i / 10.0f - 0.5f) * (FM_PI * 5.0f / 3.0f), &x, &y);
        cv_pset(x, y, P_SILK);
    }
    disc(cx + 1, cy + 2, r, P_KSHADOW);
    shade_disc(cx, cy, r, 150, 120);
    for (i = 0; i < 24 && r > 6; i++) {      /* (the ribs turn with it) */
        pt_at(cx, cy, r - 1, a + (float)i * (FM_PI / 12.0f), &x, &y);
        cv_pset(x, y, grey(80));
    }
    {                                        /* the cap: 0.66 of the skirt, seen from above sitting 0.36 r low in it
                                              * (tools/se_face.py's knob, photo 1) */
        const int32_t cr = r * 66 / 100;
        cy += r * 36 / 100;
        shade_disc(cx, cy, cr, 222, 50);
        pt_at(cx, cy, cr, a, &x, &y);
        pt_at(cx, cy, cr * 27 / 100, a, &x1, &y1);
    }
    cv_line(x1, y1, x, y, k < NE && knob_lit(k) ? P_CYAN : RGB(24, 24, 24));
    if (r > 10)
        cv_line(x1 + 1, y1, x + 1, y, k < NE && knob_lit(k) ? P_CYAN : RGB(24, 24, 24));
}
static float se_ang(uint32_t v) { return ((float)v / 127.0f - 0.5f) * (FM_PI * 5.0f / 3.0f); }   /* a 0..127's */
static float se_mode_ang(void) { return (float)(7u + set.se_mode) * (FM_PI / 6.0f); }   /* 1 at 7 o'clock .. REVERB ONLY at 6 */
/* the VU meter (its needle on se.vu: -20..+3 VU) and the PEAK lamp (se.peak); the needle's step, to know it moved */
static int32_t se_vu_step(void)
{
    const float db = se.vu > 1.0f ? 6.0206f * fm_log2f(se.vu / SE_VU_REF) : -40.0f;
    return (int32_t)(fm_clampf((db + 20.0f) / 23.0f, 0.0f, 1.0f) * 48.0f + 0.5f) * 2 + (se.peak != 0);
}
static void se_vu(void)
{
    const int32_t x0 = SPX(182), y0 = SPY(229), x1 = SPX(259), y1 = SPY(272), px = (x0 + x1) / 2, py = y1 + (y1 - y0) / 3;
    const int32_t R = (y1 - y0) * 95 / 100, st = se_vu_step();
    int32_t i, x, y, xe, ye;
    cv_rect(x0 - 1, y0 - 1, x1 - x0 + 2, y1 - y0 + 2, grey(96));
    cv_rect(x0, y0, x1 - x0, y1 - y0, RGB(20, 24, 21));
    for (i = 0; i <= 23; i++) {              /* its scale: -20..0 green, 0..+3 red */
        pt_at(px, py, R, ((float)i / 23.0f - 0.5f) * (FM_PI / 2.0f), &x, &y);
        cv_pset(x, y, i >= 20 ? RGB(220, 40, 30) : RGB(60, 190, 90));
        if (sp_k > 600) {
            cv_pset(x, y + 1, i >= 20 ? RGB(220, 40, 30) : RGB(60, 190, 90));
            if (!(i % 5) || i == 23)
                cv_rect(x, y - 2, 1, 2, P_SILK);
        }
    }
    if (sp_k > 600)
        se_lbl(px, y1 - 13, "VU", RGB(60, 190, 90));
    pt_at(px, py, R + 2, ((float)(st >> 1) / 48.0f - 0.5f) * (FM_PI / 2.0f), &xe, &ye);
    pt_at(px, py, (y1 - y0) / 3, ((float)(st >> 1) / 48.0f - 0.5f) * (FM_PI / 2.0f), &x, &y);
    cv_line(x, y > y1 - 1 ? y1 - 1 : y, xe, ye, RGB(235, 235, 235));
    cv_rect(x0, y1 - 2, x1 - x0, 2, grey(60));   /* (the needle's well) */
    disc(SPX(158), SPY(248), SPR(6), RGB(40, 8, 8));   /* PEAK: dark red, glowing when the tape's input is hot */
    disc(SPX(158), SPY(248), SPR(4), st & 1 ? RGB(255, 60, 50) : RGB(110, 20, 18));
    if (st & 1)
        disc(SPX(157), SPY(247), SPR(2) > 0 ? SPR(2) : 1, RGB(255, 190, 170));
}
static void se_jack(int32_t x, uint16_t ring)   /* a jack on the strip at photo x: its nut, its ring's colour */
{
    disc(SPX(x), SPY(364), SPR(9), ring);
    disc(SPX(x), SPY(364), SPR(7), grey(170));
    disc(SPX(x), SPY(364), SPR(4), RGB(10, 10, 10));
}
/* the case (HOME's), as tools/se_face.py measured photo 1: the lid seen from above (lit, its sides going back to its
 * back edge), the front's tolex (its outline made even: the left's and the right's mirror averaged; the right drawn as
 * the left's mirror about x 400, a pixel for a pixel), its shade on each face, its underside and feet; the tolex's
 * grain a speck here and there */
static void se_case(void)
{
    static const int16_t KY[16] = {166, 171, 177, 185, 195, 206, 222, 239, 251, 285, 306, 342, 365, 390, 399, 405},
                         KX[16] = {100, 92, 88, 84, 83, 89, 90, 92, 96, 99, 102, 105, 108, 111, 114, 119};
    static const int16_t UY[5] = {408, 410, 417, 422, 424}, UX[5] = {127, 146, 142, 143, 161};
    const int32_t m = (int32_t)(2.0f * (400.0f - (float)sp_x0) * (float)sp_k / 1024.0f + 999.5f) - 1000;
    int32_t y;
    for (y = SPY(110); y < TALL_H; y++) {
        const float py = (float)(y - sp_oy) * 1024.0f / (float)sp_k + (float)sp_y0;
        float l;
        uint16_t c;
        int32_t xl, xr, i, x;
        if (py < 166.0f) {                   /* the lid: its sides from (184, 114) to (103, 163); its back's corner */
            l = py < 114.0f ? 193.0f - (py - 110.0f) * 2.25f : 184.0f - (py - 114.0f) * (81.0f / 49.0f);
            c = py >= 163.0f ? RGB(120, 119, 121) : RGB(170, 169, 170);
        } else if (py < 405.0f) {
            for (i = 0; i < 15 && py >= (float)KY[i + 1]; i++)
                ;
            l = i < 15 ? (float)KX[i] + (py - (float)KY[i]) * (float)(KX[i + 1] - KX[i]) / (float)(KY[i + 1] - KY[i])
                       : (float)KX[15];
            c = py < 192.0f ? RGB(77, 78, 82) : py < 372.0f ? RGB(67, 68, 71) : RGB(88, 89, 91);
        } else {                             /* its foot's round corner, the underside and the feet */
            for (i = 0; i < 4 && py >= (float)UY[i + 1]; i++)
                ;
            l = py < 408.0f ? 119.0f + (py - 405.0f) * (8.0f / 3.0f)
                            : (float)UX[i] + (py - (float)UY[i]) * (float)(UX[i + 1] - UX[i]) / (float)(UY[i + 1] - UY[i]);
            c = py < 410.0f ? RGB(88, 89, 91) : RGB(52, 50, 52);
        }
        xl = SPX((int32_t)(l + 0.5f)), xr = m - xl;
        cv_rect(xl, y, xr - xl + 1, 1, c);
        for (x = xl + 1; x < xr; x += 3) {   /* (the grain: a hash of the place, steady frame to frame) */
            const uint32_t h = ((uint32_t)x * 73856093u ^ (uint32_t)y * 19349663u) * 2654435761u >> 27;
            if (h < 5u)
                cv_pset(x + (int32_t)(h & 1u), y, h < 2u ? grey(c == RGB(170, 169, 170) ? 140 : 46) : grey(c == RGB(170, 169, 170) ? 192 : 96));
        }
    }
}
/* the front panel: (whole) the case round it; the strip, the black, the green panels, the knobs (as set), the jacks */
static void se_front(int whole)
{
    static const int16_t BOX[6][2] = {{139, 197}, {202, 255}, {260, 366}, {376, 425}, {480, 566}, {575, 650}};
    const int big = sp_k > 600;
    int32_t y, i;
    if (whole)
        se_case();
    for (y = SPY(192); y < SPY(219); y++)    /* the brushed aluminium strip, the name */
        cv_rect(SPX(128), y, SPX(673) - SPX(128), 1, grey(y & 1 ? 208 : 196));
    if (big) {
        y = cv_text(SPX(150), SPY(197), &FONT_B, "SPACE SOMETHING", RGB(18, 18, 18));
        cv_text(y + 6, SPY(199), &FONT_XS, "201", RGB(18, 18, 18));
    } else
        se_lbl(SPX(150) + 43, SPY(203) - 2, "SPACE SOMETHING 201", RGB(18, 18, 18));
    cv_rect(SPX(128), SPY(219), SPX(673) - SPX(128), SPY(224) - SPY(219) > 0 ? SPY(224) - SPY(219) : 1, grey(172));
    cv_rect(SPX(128), SPY(224), SPX(673) - SPX(128), SPY(348) - SPY(224), SE_BLACK);
    cv_rect(SPX(195), SPY(282), 1, SPY(343) - SPY(282), grey(84));   /* the volumes' dividers */
    cv_rect(SPX(252), SPY(282), 1, SPY(343) - SPY(282), grey(84));
    cv_rect(SPX(309), SPY(231), SPX(401) - SPX(309), SPY(342) - SPY(231), SE_GREEN);   /* MODE SELECTOR's panel */
    cv_rect(SPX(406), SPY(231), SPX(661) - SPX(406), SPY(340) - SPY(231), SE_GREEN);   /* the right's: its frame, the */
    cv_rect(SPX(410), SPY(235), SPX(657) - SPX(410), SPY(287) - SPY(235), SE_BLACK);   /* tone's black, the lamp's corner */
    cv_rect(SPX(578), SPY(287), SPX(661) - SPX(578), SPY(342) - SPY(287), SE_BLACK);
    se_vu();
    if (big) {                               /* the print */
        se_lbl(SPX(158), SPY(256), "PEAK", P_SILK);
        se_lbl(SPX(158), SPY(263), "LEVEL", P_SILK);
        se_lbl(SPX(162), SPY(287), "MIC", P_SILK), se_lbl(SPX(162), SPY(294), "VOLUME", P_SILK);
        se_lbl(SPX(221), SPY(287), "MIC", P_SILK), se_lbl(SPX(221), SPY(294), "VOLUME", P_SILK);
        se_lbl(SPX(281), SPY(287), "INSTRUMENT", P_SILK), se_lbl(SPX(281), SPY(294), "VOLUME", P_SILK);
        se_lbl(SPX(355), SPY(236), "MODE SELECTOR", P_SILK);
        se_lbl(SPX(355), SPY(329), "REVERB", P_SILK), se_lbl(SPX(355), SPY(336), "ONLY", P_SILK);
        se_lbl(SPX(440), SPY(238), "BASS", P_SILK), se_lbl(SPX(493), SPY(238), "TREBLE", P_SILK);
        se_lbl(SPX(554), SPY(238), "REVERB VOLUME", P_SILK);
        se_lbl(SPX(438), SPY(290), "REPEAT RATE", P_SILK), se_lbl(SPX(490), SPY(290), "INTENSITY", P_SILK);
        se_lbl(SPX(549), SPY(290), "ECHO VOLUME", P_SILK), se_lbl(SPX(639), SPY(290), "POWER", P_SILK);
        se_lbl(SPX(629), SPY(303), "ON", P_SILK), se_lbl(SPX(629), SPY(330), "OFF", P_SILK);
        for (i = 0; i < 11; i++) {           /* MODE SELECTOR's ring: 1..4 REPEAT, 5..11 REVERB ECHO */
            int32_t x, yy;
            pt_at(SPX(355), SPY(290), SPR(35), (float)(7 + i) * (FM_PI / 6.0f), &x, &yy);
            se_lbl(x, yy - 3, SE_MODE_NAME[i], (uint32_t)i == set.se_mode ? P_CYAN : P_SILK);
        }
    }
    se_knob(SPX(162), SPY(322), SPR(17), se_ang(0), NE, big);   /* MIC VOLUME, both: down (nothing on them) */
    se_knob(SPX(221), SPY(323), SPR(17), se_ang(0), NE, big);
    se_knob(SPX(281), SPY(323), SPR(17), se_ang(set.se_input), ui.page == PG_SIN ? EN_ALGO : NE, big);
    se_knob(SPX(355), SPY(290), SPR(22), se_mode_ang(), ui.page == PG_SIN || ui.page == PG_SHOME ? EN_PRESET : NE, 0);
    se_knob(SPX(440), SPY(269), SPR(17), se_ang(set.se_bass), ui.page == PG_SECHO ? EN_SELECT : NE, big);
    se_knob(SPX(493), SPY(269), SPR(17), se_ang(set.se_treb), ui.page == PG_SECHO ? EN_ALGO : NE, big);
    se_knob(SPX(554), SPY(269), SPR(17), se_ang(set.se_rev), ui.page == PG_SECHO || ui.page == PG_SHOME ? EN_K4 : NE, big);
    se_knob(SPX(438), SPY(323), SPR(17), se_ang(set.se_rate), ui.page == PG_SECHO || ui.page == PG_SHOME ? EN_K1 : NE, big);
    se_knob(SPX(490), SPY(323), SPR(17), se_ang(set.se_int), ui.page == PG_SECHO || ui.page == PG_SHOME ? EN_K2 : NE, big);
    se_knob(SPX(549), SPY(323), SPR(17), se_ang(set.se_echo), ui.page == PG_SECHO || ui.page == PG_SHOME ? EN_K3 : NE, big);
    disc(SPX(596), SPY(322), SPR(6), RGB(70, 20, 50));   /* the power lamp, lit; POWER, up */
    disc(SPX(596), SPY(322), SPR(4), RGB(250, 80, 190));
    cv_rect(SPX(633), SPY(310), SPX(645) - SPX(633), SPY(330) - SPY(310), grey(70));
    disc(SPX(639), SPY(320), SPR(4), grey(200));
    cv_rect(SPX(638), SPY(306), SPR(3) > 0 ? SPR(3) : 1, SPY(320) - SPY(306), grey(220));
    cv_rect(SPX(140), SPY(348), SPX(667) - SPX(140), SPY(372) - SPY(348), SE_ALU);   /* the jack strip */
    for (i = 0; i < 6; i++) {                /* its boxes (their print left off: nothing there plays) */
        cv_rect(SPX(BOX[i][0]), SPY(350), SPX(BOX[i][1]) - SPX(BOX[i][0]), 1, grey(70));
        cv_rect(SPX(BOX[i][0]), SPY(370), SPX(BOX[i][1]) - SPX(BOX[i][0]), 1, grey(70));
        cv_rect(SPX(BOX[i][0]), SPY(350), 1, SPY(370) - SPY(350), grey(70));
        cv_rect(SPX(BOX[i][1]), SPY(350), 1, SPY(370) - SPY(350), grey(70));
    }
    se_jack(169, grey(120)), se_jack(227, grey(120)), se_jack(284, grey(120));
    se_jack(400, RGB(40, 140, 80)), se_jack(543, RGB(190, 40, 40)), se_jack(593, grey(120));
    cv_rect(SPX(336), SPY(352), SPX(346) - SPX(336), SPY(370) - SPY(352), grey(120));   /* ECHO/NORMAL, H M L */
    cv_rect(SPX(338), SPY(354), SPX(344) - SPX(338), SPY(361) - SPY(354), grey(230));
    cv_rect(SPX(494), SPY(355), SPX(507) - SPX(494), SPY(368) - SPY(355), RGB(20, 20, 20));
}
/* ECHO HOME: its name and what it does now (the mode: the heads, the spring); the whole front panel on the keys, its
 * meter live (se_vu_frame) */
static void sv_text(uint32_t k, char *t)     /* "x1.25", "0.60" */
{
    const int32_t c = (int32_t)(sv_val(k) * 100.0f + 0.5f);
    t[0] = 0;
    if (k != EN_K3)
        text_cat(t, "x");
    int_text(c / 100, t + __builtin_strlen(t));
    text_cat(t, ".");
    t[__builtin_strlen(t) + 2] = 0;
    t[__builtin_strlen(t) + 1] = (char)('0' + c % 10);
    t[__builtin_strlen(t)] = (char)('0' + c / 10 % 10);
}
static void dr_text(uint32_t k, char *t)     /* K2 + (k - K1)'s: DECAY "0.45s", a tone "x1.00", a share "50%", "25MS" */
{
    const uint32_t i = k - EN_K1, ty = rv_type();
    const float v = rv_val(i);
    const char *const n = RV_PN[ty][i];
    t[0] = 0;
    if (n[0] == 'P' || n[0] == 'L') {        /* (PRE-DELAY, LENGTH: ms) */
        int_text((int32_t)(v + 0.5f), t);
        text_cat(t, "MS");
        return;
    }
    if (n[0] == 'S' || n[0] == 'E' || (n[0] == 'D' && n[2] == 'N')) {   /* (SIZE, EARLY, DENSITY: a share) */
        int_text((int32_t)(v * 100.0f + 0.5f), t);
        text_cat(t, "%");
        return;
    }
    {
        const int32_t c = (int32_t)(v * 100.0f + 0.5f);
        if (i)
            text_cat(t, "x");
        int_text(c / 100, t + __builtin_strlen(t));
        text_cat(t, ".");
        t[__builtin_strlen(t) + 2] = 0;
        t[__builtin_strlen(t) + 1] = (char)('0' + c % 10);
        t[__builtin_strlen(t)] = (char)('0' + c / 10 % 10);
        if (!i)
            text_cat(t, "s");
    }
}
/* DRUM ROOM: the room the drums ring in, on a plate as DRUM MODS (FX again on it) */
static void droom_draw(void)
{
    uint32_t i;
    char t[12];
    const uint32_t ty = rv_type();
    plate("MIX SOMETHING");
    dymo(120, 30, "REVERB", RGB(235, 235, 235));
    mod_knob(10 + 220 / 8, 86, 16, ty, NRV - 1u, 0u, EN_K1, "TYPE", RV_NAME[ty]);   /* (K1 the type; its LEVEL MASTER
                                              * REVERB, ALGO) */
    for (i = 0; i < 3u; i++) {               /* (K2-K4: the type's own) */
        const int32_t cx = 10 + 220 * (2 * (int32_t)i + 3) / 8;
        dr_text(EN_K1 + i, t);
        mod_knob(cx, 86, 16, *rv_ref(i), 127, 0u, EN_K2 + i, RV_PN[ty][i], t);
    }
}
static void svoice_draw(void)
{
    uint32_t k;
    char t[12], n[4];
    panel_head("ECHO VOICE");
    for (k = 0; k < NE; k++) {
        const uint16_t c = knob_lit(k) ? P_CYAN : P_SILK;
        cv_text(10, 20 + (int32_t)k * 19, &FONT_XS, ENC_NAME[k], grey(150));
        cv_text(70, 20 + (int32_t)k * 19, &FONT_XS, SV_NAME[k], c);
        sv_text(k, t);
        int_text(set.se_voice[k], n);
        cv_text(170, 20 + (int32_t)k * 19, &FONT_XS, t, c);
        cv_text(214, 20 + (int32_t)k * 19, &FONT_XS, n, grey(150));
    }
}
/* MIX HOME: the Mix Something 850 (mix_draw). Its channels 1-4 the instruments (BASS, DRUMS, PIANO, ORGAN), each its
 * VOLUME, TREBLE and BASS (first-order shelves, +-15 dB, noon flat: mx_block's eq_run) and REVERB (its send into the
 * room, every instrument's now: once the drums' DRUM ROOM). The mods' bank (5-8, numbered 1-4 up close): SPACE (each
 * channel's send into the Space Echo), PAN, BEASTIE (the mix bus's: FEEDBACK, TONE, OUTPUT DRIVE, the limiter's
 * CEILING down it, a tape under each), DUCK (under the kick, by the rockers that show it). MASTER SPACE (PRESET, taped over the 850's MASTER VOLUME: the FM-1's own knob still the volume) the
 * echo's return, its own volume; MASTER REVERB (ALGO) the room's return. MIX REVERB (PG_DROOM, FX's: a plate of its own)
 * the room's DECAY, TONE, INPUT TONE on K2-K4. HOME: K1-K4 the channels' VOLUME (in on MIX CHANNELS). SEL its views in turn: MIX
 * CHANNELS' VOLUME, TREBLE, BASS, REVERB; MIX MODS' SPACE, PAN, BEASTIE, DUCK; MIX MASTER; K1-K4 the column's.
 * Channels 1-4's rockers IN as they sound (a solo puts the others OUT, over their mutes). Its keys: F3 G3 A3 B3 C4 mute
 * the strips and the reverb, an octave up solo them (MK_MUTE, MK_SOLO; KEYBOARD LOCK held: the keys the locked instrument's) */
static const char *const MX_NAME[NMX] = {"BASS", "DRUMS", "PIANO", "ORGAN", "ECHO"};
enum { MC_VOL, MC_TRE, MC_BAS, MC_REV, NMC };   /* MIX CHANNELS' columns (SEL) */
enum { MM_SPACE, MM_PAN, MM_BUS, MM_DUCK, NMM };                /* MIX MODS' (the strips' own drives retired: the Bestie's overdrive is
                                              * the mix's, its channels' LEVEL past noon) */
static const char *const MMC_NAME[NMM] = {"SPACE", "PAN", "BEASTIE", "DUCK"};   /* (BEASTIE: the mix bus's, after the
                                              * Bastl Bestie: FEEDBACK, TONE, DRIVE, CEILING down it) */
static const char *const MB_NAME[4] = {"FEEDBACK", "TONE", "OUTPUT DRIVE", "CEILING"};   /* BUS's K1-K4 */
static uint8_t *mm_ref(uint32_t j)
{
    return j == 0u ? &set.mix_fb : j == 1u ? &set.mix_tone : j == 2u ? &set.mix_odrive : &set.mix_ceil;
}
#define NMK 6u                               /* MIX HOME's keys: the five strips' and the reverb's (bit 5 of the mutes and
                                              * solos: MK_REV) */
static const char *const MK_NAME[NMK] = {"BASS", "DRUMS", "PIANO", "ORGAN", "ECHO", "REVERB"};
static const uint8_t MK_MUTE[NMK] = {0, 2, 4, 6, 7, 9}, MK_SOLO[NMK] = {12, 14, 16, 18, 19, 21};   /* (F3 to D4; an octave up,
                                              * F4 to D5: E4 left between) */
static uint32_t mx_level(uint32_t c)
{
    return c == MX_BASS ? 127u - set.bvol_off : c == MX_DRUMS ? dt.master : c == MX_PIANO ? 127u - set.rvol_off
         : c == MX_ORGAN ? 127u - set.b3vol_off : 127u - set.se_vol_off;
}
static void mx_level_set(uint32_t c, int32_t v)
{
    const uint8_t off = (uint8_t)(127 - clamp(v, 0, 127));
    if (c == MX_DRUMS)
        dt.master = (uint8_t)clamp(v, 0, 127);
    else
        *(c == MX_BASS ? &set.bvol_off : c == MX_PIANO ? &set.rvol_off : c == MX_ORGAN ? &set.b3vol_off : &set.se_vol_off) = off;
}
static void vol_turn(uint32_t c, int32_t e)  /* an instrument's own volume turned (each HOME's SELECT), and said */
{
    static const char *const SAY[NMX] = {"BASS VOLUME", "DRUMS VOLUME", "PIANO VOLUME", "ORGAN VOLUME", "ECHO OWN VOLUME"};
    char t[8];
    mx_level_set(c, (int32_t)mx_level(c) + e);
    int_text((int32_t)mx_level(c), t);
    app_say(SAY[c], t);
    ui.redraw = 1;
}
static void mx_pan_text(uint32_t v, char *t)  /* L64 .. C .. R63 */
{
    t[0] = v < 64u ? 'L' : v > 64u ? 'R' : 'C', t[1] = 0;
    if (v != 64u)
        int_text(v < 64u ? 64 - (int32_t)v : (int32_t)v - 64, t + 1);
}
static void mx_ceil_text(char *t)            /* -0.3 DB */
{
    const uint32_t d = 127u - set.mix_ceil;
    t[0] = 0;
    if (d)
        text_cat(t, "-");
    int_text((int32_t)(d / 10u), t + (d ? 1 : 0));
    text_cat(t, ".");
    int_text((int32_t)(d % 10u), t + strlen(t));
    text_cat(t, " DB");
}
/* MIX HOME's output meter: each side's peak out (mx_out_pk, after the limiter, the line out's scale), in dB under full
 * scale, falling back 24 dB a second; MX_SEGS LEDs of 3 dB from -42, the last but one to just under full scale, the
 * last (red) an over */
#define MX_SEGS 14u
static float mx_meter_db[2] = {-90.0f, -90.0f};
static uint32_t mx_meter_seg[2];
static void mx_meter_step(uint32_t dt)
{
    uint32_t s;
    for (s = 0; s < 2u; s++) {
        const float pk = mx_out_pk[s], db = pk > 1.0f ? 6.0206f * fm_log2f(pk * (1.0f / 8388608.0f)) : -90.0f;
        float d = mx_meter_db[s] - 0.024f * (float)dt;
        mx_out_pk[s] = 0.0f;
        d = db > d ? db : d;
        mx_meter_db[s] = d < -90.0f ? -90.0f : d;
        mx_meter_seg[s] = d <= -42.0f ? 0u : d >= -0.1f ? MX_SEGS : (uint32_t)((d + 42.0f) * (1.0f / 3.0f)) + 1u;
        mx_meter_seg[s] = mx_meter_seg[s] > MX_SEGS - 1u && d < -0.1f ? MX_SEGS - 1u : mx_meter_seg[s];   /* (the
                                              * red LED a true over alone: full scale, within 0.1 dB; under it the last
                                              * yellow's up to there, a ceiling held below full scale) */
    }
}
static void mx_meter_draw(int32_t x0, int32_t yb)   /* the two rows, L over R, at the header's right; yb the R row's
                                              * bottom (the cyan rule's): each row its letter's height (FONT_T's 8,
                                              * drawn 2 under its y) */
{
    uint32_t s, j;
    for (s = 0; s < 2u; s++) {
        const int32_t y = yb - 7 - (s ? 0 : 12);
        cv_text(x0 - 7, y - 2, &FONT_T, s ? "R" : "L", grey(150));
        for (j = 0; j < MX_SEGS; j++) {
            const int on = j < mx_meter_seg[s];
            const uint16_t c = j >= MX_SEGS - 1u ? (on ? RGB(240, 36, 40) : RGB(70, 14, 16))
                             : j >= MX_SEGS - 4u ? (on ? RGB(240, 200, 40) : RGB(70, 58, 14))
                             : (on ? RGB(60, 220, 80) : RGB(16, 60, 24));
            cv_rect(x0 + (int32_t)j * 6, y, 5, 8, c);
        }
    }
}
static uint8_t *mx_ref(uint32_t k)           /* what K1-K4 set here: 0 VOLUME's (mx_level's), or nothing */
{
    const uint32_t r = k - EN_K1;
    if (k < EN_K1 || k > EN_K4 || ui.page == PG_MMAS)
        return 0;
    if (ui.page == PG_DROOM)                 /* (MIX REVERB: K1 its TYPE, mix_knob's; K2-K4 the type's; its level MASTER
                                              * REVERB) */
        return r >= 1u ? rv_ref(r - 1u) : 0;
    if (ui.page != PG_MMOD)
        return ui.page != PG_MCH || ui.mview == MC_VOL ? &set.mix_lvl[r] : ui.mview == MC_TRE ? &set.mix_treb[r]
             : ui.mview == MC_BAS ? &set.mix_bass[r] : &set.mix_rev[r];
    return ui.mmod == MM_SPACE ? (r < 3u ? &set.se_send[r] : &set.se_send_b3) : ui.mmod == MM_PAN ? &set.mix_pan[r]
         : ui.mmod == MM_DUCK ? &set.mix_duck[r] : mm_ref(r);
}
static int mix_val_text(uint32_t k, char *t);
static void mx_title(uint32_t k, char *n)     /* knob k's name, as said */
{
    const uint32_t r = k - EN_K1;
    static const char *const MC_SAY[NMC] = {" LEVEL", " TREBLE", " BASS", " REVERB SEND"};
    n[0] = 0;
    if (k == EN_ALGO)
        text_cat(n, "MASTER REVERB");
    else if (k == EN_PRESET)
        text_cat(n, "MASTER SPACE");
    else if (ui.page == PG_DROOM)
        text_cat(n, "REVERB "), text_cat(n, r ? RV_PN[rv_type()][r - 1u] : "TYPE");
    else if (ui.page != PG_MMOD)
        text_cat(n, MX_NAME[r]), text_cat(n, MC_SAY[ui.page == PG_MCH ? ui.mview : MC_VOL]);
    else if (ui.mmod == MM_BUS)
        text_cat(n, r == 3u ? "LIMITER CEILING" : MB_NAME[r]);
    else if (ui.mmod == MM_DUCK)
        text_cat(n, r == MX_DRUMS ? "KICK DUCK RELEASE" : MX_NAME[r]), text_cat(n, r == MX_DRUMS ? "" : " DUCK");
    else
        text_cat(n, MX_NAME[r]), text_cat(n, ui.mmod == MM_SPACE ? " SPACE SEND" : " PAN");
}
static int mix_knob(uint32_t k, int32_t e)
{
    char t[16], n[24];
    uint8_t *v;
    e = knob_wide(k, e);
    ui.redraw = 1;
    if (k == EN_ALGO)                        /* MASTER REVERB: the room's return (its LEVEL, dr_apply) */
        set.droom[3] = (uint8_t)clamp((int32_t)set.droom[3] + e, 0, 127);
    else if (k == EN_PRESET)                 /* MASTER SPACE: the echo's return, its own volume */
        mx_level_set(MX_ECHO, (int32_t)mx_level(MX_ECHO) + e);
    else if (ui.page == PG_DROOM && k == EN_K1)   /* (the TYPE: a click a type) */
        set.rv_type = (uint8_t)clamp((int32_t)rv_type() + (e > 0 ? 1 : e < 0 ? -1 : 0), 0, NRV - 1);
    else if ((v = mx_ref(k)) != 0)
        *v = (uint8_t)clamp((int32_t)*v + e, 0, 127);
    else
        return 0;
    mx_title(k, n);
    mix_val_text(k, t);
    app_say(n, t);
    return 0;
}
static void mix_key(uint32_t k)
{
    uint32_t c, b;
    for (c = 0; c < NMK && MK_MUTE[c] != k && MK_SOLO[c] != k; c++)
        ;
    if (c == NMK) {
        app_say("MIX KEYS", "MUTE F3-D4, SOLO F4-D5");
        return;
    }
    b = 1u << c;
    if (MK_SOLO[c] == k) {
        set.mix_solo = (uint8_t)(set.mix_solo ^ b);
        app_say(MK_NAME[c], set.mix_solo & b ? "SOLO ON" : "SOLO OFF");
    } else {
        set.mix_mute = (uint8_t)(set.mix_mute ^ b);
        app_say(MK_NAME[c], set.mix_mute & b ? "MUTED" : "ON");
    }
    ui.redraw = 1;
}
static int mix_val_text(uint32_t k, char *t)   /* what knob k sets here, as its pop-up shows it */
{
    const uint32_t r = k - EN_K1;
    uint8_t *v;
    t[0] = 0;
    if (ui.page == PG_SSEND) {
        if (k < EN_K1 || k > EN_K4)
            return 0;
        text_cat(t, set.se_pre[k - EN_K1] ? "PRE" : "POST");
        return 1;
    }
    if (k == EN_ALGO || k == EN_PRESET) {    /* (MASTER REVERB, MASTER SPACE) */
        int_text(k == EN_ALGO ? (int32_t)set.droom[3] : (int32_t)mx_level(MX_ECHO), t);
        return 1;
    }
    if (ui.page == PG_DROOM) {               /* (K1 the TYPE; K2-K4 the type's) */
        if (k == EN_K1) {
            text_cat(t, RV_NAME[rv_type()]);
            return 1;
        }
        if (k < EN_K1 + 1u || k > EN_K4)
            return 0;
        dr_text(k - 1u, t);
        return 1;
    }
    if (k >= EN_K1 && k <= EN_K4 && ui.page == PG_MCH && (ui.mview == MC_TRE || ui.mview == MC_BAS)) {
        const int32_t x = *mx_ref(k), d = (int32_t)(eq_db(x) * 10.0f + (x >= 64 ? 0.5f : -0.5f));
        if (d > 0)                           /* (+15.0 DB .. FLAT .. -15.0 DB) */
            text_cat(t, "+");
        else if (d < 0)
            text_cat(t, "-");
        else {
            text_cat(t, "FLAT");
            return 1;
        }
        int_text(d < 0 ? -d / 10 : d / 10, t + strlen(t));
        text_cat(t, ".");
        int_text((d < 0 ? -d : d) % 10, t + strlen(t));
        text_cat(t, " DB");
        return 1;
    }
    if (k >= EN_K1 && k <= EN_K4 && (ui.page == PG_MHOME || (ui.page == PG_MCH && ui.mview == MC_VOL))) {
        const int32_t v = set.mix_lvl[r];     /* (the Bestie's LEVEL: OFF, -12 DB .. 0 DB at noon .. +20 DB) */
        if (!v)
            text_cat(t, "OFF");
        else {
            const float db = v >= 64 ? (float)(v - 64) * (20.0f / 63.0f) : 12.0412f * fm_log2f((float)v * (1.0f / 64.0f));
            const int32_t d = (int32_t)(db * 10.0f + (v >= 64 ? 0.5f : -0.5f));
            if (d > 0)
                text_cat(t, "+");
            else if (d < 0)
                text_cat(t, "-");
            int_text(d < 0 ? -d / 10 : d / 10, t + strlen(t));
            text_cat(t, ".");
            int_text((d < 0 ? -d : d) % 10, t + strlen(t));
            text_cat(t, " DB");
        }
        return 1;
    }
    if ((v = mx_ref(k)) == 0)
        return 0;
    if (ui.page == PG_MMOD && ui.mmod == MM_PAN)
        mx_pan_text(*v, t);
    else if (ui.page == PG_MMOD && ui.mmod == MM_DUCK && r == MX_DRUMS) {   /* (the release: 20 ms .. 1 s) */
        int_text((int32_t)(20.0f * fm_exp2f((float)*v * (5.644f / 127.0f)) + 0.5f), t);
        text_cat(t, " MS");
    } else if (ui.page == PG_MMOD && ui.mmod == MM_DUCK) {   /* (the dip at a full hit: OFF, -0.2 .. -30.0 DB) */
        const int32_t d = (int32_t)((float)*v * (DUCK_DB * 10.0f / 127.0f) + 0.5f);
        if (!*v)
            text_cat(t, "OFF");
        else {
            text_cat(t, "-");
            int_text(d / 10, t + strlen(t));
            text_cat(t, ".");
            int_text(d % 10, t + strlen(t));
            text_cat(t, " DB");
        }
    }
    else if (ui.page == PG_MMOD && ui.mmod == MM_BUS && r == 3u)
        mx_ceil_text(t);
    else
        int_text(*v, t);
    return 1;
}
static const char *mix_hint(uint32_t k)       /* its knobs' hints, by the page and column */
{
    static const char *const HC[NMC][4] = {{"Bass level: noon unity, +20 dB drives", "Drums level: noon unity, +20 dB drives",
                                            "Piano level: noon unity, +20 dB drives", "Organ level: noon unity, +20 dB drives"},
                                           {"Bass treble: noon flat", "Drums treble: noon flat", "Piano treble: noon flat",
                                            "Organ treble: noon flat"},
                                           {"Bass bass: noon flat", "Drums bass: noon flat", "Piano bass: noon flat",
                                            "Organ bass: noon flat"},
                                           {"Bass into the reverb", "Drums into the reverb", "Piano into the reverb",
                                            "Organ into the reverb"}};
    static const char *const HR[NRV][3] = {{"Reverb's tail length", "The tail's brightness", "Brightness into the reverb"},
                                           {"Reverb's tail length", "Higher: a darker plate", "The wait before it"},
                                           {"Reverb's tail length", "The hall's size", "The wait before it"},
                                           {"Reverb's tail length", "The tail's brightness", "Its first reflections"},
                                           {"How long the gate holds", "The burst's brightness", "Its thickness"}};
    static const char *const HM[NMM][4] = {{"Bass into the Space Echo", "Drums into the Space Echo", "Piano into the Space Echo",
                                            "Organ into the Space Echo"},
                                           {"Bass pan", "Drums pan", "Piano pan", "Organ pan"},
                                           {"Feedback: the mix into itself", "Feedback: the howl's pitch", "Output drive",
                                            "Limiter ceiling: the most out"},
                                           {"Bass dips under the kick", "The dip's release after a kick",
                                            "Piano dips under the kick", "Organ dips under the kick"}};
    if (k == EN_ALGO)
        return "Master Reverb: the reverb's return";
    if (k == EN_PRESET)
        return "Master Space: the Space Echo's return";
    if (ui.page == PG_DROOM)
        return k == EN_K1 ? "Reverb type: room, plate, hall, chamber, gated"
             : k >= EN_K1 + 1u && k <= EN_K4 ? HR[rv_type()][k - EN_K1 - 1u] : 0;
    if (k < EN_K1 || k > EN_K4 || ui.page == PG_MMAS)
        return 0;
    return ui.page == PG_MMOD ? HM[ui.mmod][k - EN_K1] : HC[ui.page == PG_MCH ? ui.mview : MC_VOL][k - EN_K1];
}
static void mix_button(uint32_t k)
{
    if (k == B_SEL) {                        /* its views in turn: CHANNELS' VOLUME, TREBLE, BASS, REVERB; MODS' SPACE, PAN,
                                              * DUCK, BUS; the MASTER (MIX REVERB: FX's) */
        static const char *const SAY[NMC + NMM + 1u] = {"CHANNEL LEVEL", "TREBLE", "BASS", "REVERB SENDS", "SPACE SENDS",
                                                        "PAN MODS", "BEASTIE MODS", "DUCK MODS", "MASTER"};
        uint32_t v = ui.page == PG_MCH ? ui.mview + 1u : ui.page == PG_MMOD ? NMC + ui.mmod + 1u : 0u;
        v %= NMC + NMM + 1u;
        if (v < NMC)
            ui.mview = (uint8_t)v;
        else if (v < NMC + NMM)
            ui.mmod = (uint8_t)(v - NMC);
        sect_open(v < NMC ? PG_MCH : v < NMC + NMM ? PG_MMOD : PG_MMAS, k);
        app_say("MIX", SAY[v]);
        ui.redraw = 1;
    }
    else if (k == B_FX) {                    /* MIX REVERB, the room's; again, back where it was opened from */
        if (ui.page == PG_DROOM)
            page_go(MIX_PAGE(ui.mfx) && ui.mfx != PG_DROOM ? ui.mfx : PG_MHOME);
        else {
            ui.mfx = (uint8_t)ui.page;
            page_go(PG_DROOM);
            app_say("MIX", "REVERB MODS");
        }
        ui.redraw = 1;
    }
    else if (k == B_SAVE)
        app_say("MIX", "KEEPS ITSELF");
    else if (k == B_PLAY)                    /* (the drums' RUN/STOP, as on their pages: their pattern or song, TRANSPORT
                                              * and the parts with them) */
        dt_button(B_PLAY);
    else
        app_say("MIX", "SEL: ITS PANELS");
}
static uint32_t mix_lights(void)             /* its keys lit: a strip's mute key while it plays, its solo key while soloed */
{
    uint32_t c, l = 0;
    for (c = 0; c < NMK; c++)
        l |= (uint32_t)!(set.mix_mute >> c & 1u) << MK_MUTE[c] | (uint32_t)(set.mix_solo >> c & 1u) << MK_SOLO[c];
    return l;
}
/* MIX HOME as the Mix Something 850: the front of a 1970s powered mixer as the user's photos have it (photo 1, at 1000 px
 * wide: its pixels below, measured off a grid; photo 2B up close for the knobs', rockers' and print's detail), the name
 * and badge this project's, its maker's left off. HOME the whole front on the keys as the other HOMEs' units, MIX
 * CHANNELS channels 1-4 up close, MIX MODS 5-8. 1-4 the instruments (number cyan soloed, grey left out; the rocker OUT
 * silent: muted, or another soloed), 5-8 the mods (their print ours; the rockers free); MASTER VOLUME the FM-1's, MASTER
 * REVERB the echo's; the VU meter the limiter's reduction (at rest on 0, falling left), the red lamp lit as it limits */
#define AC_CREAM RGB(222, 217, 198)
static void mx_view(uint32_t g)              /* the page's camera on the photo */
{
    if (g == PG_MHOME)
        sp_k = 284, sp_x0 = 70, sp_y0 = 412, sp_oy = TALL_H;   /* (the whole unit: its cheeks' feet, the left handle) */
    else if (g == PG_MMAS)                   /* (the master's, its rule to the end cap: photo 2C up close) */
        sp_k = 922, sp_x0 = 650, sp_y0 = 158, sp_oy = 0;
    else
        sp_k = 941, sp_x0 = g == PG_MCH ? 128 : 128 + 256, sp_y0 = 162, sp_oy = 0;   /* (MODS: CHANNELS' 256 right, as
                                              * its bank: the same framing, the faceplate's middle at its left) */
}
/* a knob as the 850's at photo px, py (pr: its skirt's radius in the photo): its scale's 11 white blocks (7 to 5
 * o'clock), a black knurled skirt seen a little from the left, a brushed chrome cap and its black line; lit (the blocks
 * and line cyan) as encoder k turns */
static void ac_knob(int32_t px, int32_t py, int32_t pr, int32_t v, uint32_t k, int bip)
{
    const int32_t cx = SPX(px), cy = SPY(py), r = SPR(pr) > 3 ? SPR(pr) : 3, big = r >= 8, off = big ? r / 8 : 0,
                  cap = r * (big ? 80 : 68) / 100;
    const float a = ((float)v / 127.0f - 0.5f) * (FM_PI * 5.0f / 3.0f);
    const int lit = k < NE && knob_lit(k);
    const uint16_t ink = lit ? P_CYAN : P_SILK, line = lit ? P_CYAN : RGB(20, 20, 20);
    int32_t i, j, x, y, x1, y1;
    if (cx + 2 * r < 0 || cx - 2 * r >= 240 || cy + 2 * r < -cv_oy || cy - 2 * r >= -cv_oy + pan_h / 2)
        return;                              /* (outside this half's rows or the screen: nothing drawn, its time saved) */
    for (i = 0; i < 11; i++) {               /* (a pan's top block taller) */
        const float t = ((float)i / 10.0f - 0.5f) * (FM_PI * 5.0f / 3.0f);
        if (big) {
            const int32_t ri = r + r / 6 + 1, ro = ri + (r * 3 / 10 < 4 ? r * 3 / 10 : 4) + 1 + (bip && i == 5) * 2;
            for (j = ri; j <= ro; j++) {     /* (a block 0.36 rad wide: the gaps between narrow, as the photo's) */
                float u;
                for (u = -0.18f; u <= 0.18f; u += 0.5f / (float)j) {
                    pt_at(cx, cy, j, t + u, &x, &y);
                    cv_pset(x, y, ink);
                }
            }
        } else {
            pt_at(cx, cy, r + 2, t, &x, &y);
            pt_at(cx, cy, r + 2 + r / 4 + (bip && i == 5), t, &x1, &y1);
            cv_line(x, y, x1, y1, ink);
        }
    }
    disc(cx + 1, cy + 2, r, P_KSHADOW);
    shade_disc(cx + off, cy, r, 26, 26);
    for (i = 0; i < 24 && r > 6; i++) {      /* the knurl, on the skirt's side the cap leaves (turning with it) */
        const float t = a + (float)i * (FM_PI / 12.0f);
        pt_at(cx + off, cy, r - 1, t, &x, &y);
        if (x > cx + off - r / 3) {
            pt_at(cx + off, cy, r - 1 - r / 6, t, &x1, &y1);
            cv_line(x, y, x1, y1, grey(62));
        }
    }
    shade_disc(cx - off, cy, cap, 192, big ? 110 : 90);   /* the cap, brushed: a ring's sheen across it */
    if (big) {
        for (i = 0; i < 64; i++) {
            pt_at(cx - off, cy, cap * 2 / 3, (float)i * (FM_PI / 32.0f), &x, &y);
            cv_pset(x, y, grey(i < 8 || i > 56 ? 228 : i > 24 && i < 40 ? 150 : 196));
        }
        disc(cx - off, cy, 1, grey(120));
    }
    pt_at(cx - off, cy, cap - (big ? 1 : 0), a, &x, &y);
    pt_at(cx - off, cy, big ? 0 : cap * 15 / 100, a, &x1, &y1);
    cv_line(x1, y1, x, y, line);
    if (big)
        cv_line(x1 + (y > y1 + 2 || y < y1 - 2), y1 + !(y > y1 + 2 || y < y1 - 2), x + (y > y1 + 2 || y < y1 - 2),
                y + !(y > y1 + 2 || y < y1 - 2), line);
}
/* a rocker at photo px, py: its black bezel, the cream rocker with its tan middle, down on the right (OUT) or left */
static void ac_rocker(int32_t px, int32_t py, int right)
{
    const int32_t w = SPR(35) > 6 ? SPR(35) : 6, h = SPR(16) > 3 ? SPR(16) : 3, x = SPX(px) - w / 2, y = SPY(py) - h / 2;
    cv_rect(x - 1, y - 1, w + 2, h + 2, grey(64));
    cv_rect(x, y, w, h, RGB(6, 6, 6));
    if (w >= 20) {                           /* (up close: the rocker inside, its halves lit apart, the tan between) */
        const int32_t ix = x + w / 6, iw = w - w / 3, iy = y + h / 5, ih = h - 2 * (h / 5), m = ix + iw / 2;
        cv_rect(ix, iy, iw / 2, ih, right ? RGB(240, 234, 216) : RGB(184, 176, 152));
        cv_rect(m, iy, iw - iw / 2, ih, right ? RGB(184, 176, 152) : RGB(240, 234, 216));
        cv_rect(m - iw / 10, iy, iw / 5, ih, RGB(176, 150, 112));
        cv_rect(ix, iy, iw, 1, RGB(252, 248, 236));
        return;
    }
    cv_rect(x + (right ? w / 2 : 0), y, w - w / 2, h, AC_CREAM);
    cv_rect(x + (right ? w / 2 : 0), y, w - w / 2, 1, RGB(252, 248, 236));
}
static void ac_alu(int32_t y0, int32_t y1)   /* a brushed strip, photo rows y0..y1, its screws */
{
    static const int16_t SCR[3] = {150, 500, 880};
    const int32_t t = SPY(y0), b = SPY(y1);
    int32_t y, i;
    for (y = t; y < b; y++)
        cv_rect(SPX(90), y, SPX(915) - SPX(90), 1, grey(186 - (y - t) * 30 / (b - t + 1) - ((y * 5 + 1) % 3 ? 0 : 10)));
    cv_rect(SPX(90), b - 1, SPX(915) - SPX(90), 1, grey(80));
    for (i = 0; i < 3; i++) {
        disc(SPX(SCR[i]), (t + b) / 2, SPR(3) > 0 ? SPR(3) : 0, grey(110));
        if (SPR(3) > 1)
            cv_rect(SPX(SCR[i]) - SPR(3), (t + b) / 2, 2 * SPR(3) + 1, 1, grey(60));
    }
}
/* the 850's body as photo 1 has it, row by row from the lid's back edge to the feet: its cream side cheeks seen from a
 * little above, each in three faces (the top, back along the lid; the slope, along the faceplate; the front, upright
 * by the 850 strip), their outer and inner edges measured off the photo (tools/ac_face.py) at its knees; outside them the page's ground */
static const int16_t AC_KY[4] = {110, 151, 345, 400},   /* (tools/ac_face.py's, photo 1) */
                     AC_SIDE[2][4] = {{159, 107, 79, 79}, {177, 131, 96, 96}};   /* (the left's: the right its mirror on
                                              * the screen, pixel for pixel, about the outer edges' middle, x 503.5) */
static void ac_cheeks(void)
{
    static const uint16_t FACE[3] = {RGB(234, 230, 214), AC_CREAM, RGB(208, 203, 184)};   /* (top lit, slope, front) */
    const int32_t t = SPY(AC_KY[0]), b = SPY(AC_KY[3]);
    const int32_t m = (int32_t)(2.0f * (503.5f - (float)sp_x0) * (float)sp_k / 1024.0f + 999.5f) - 1000;   /* (x m - x
                                              * the mirror of x) */
    int32_t y, e[4], i;
    for (y = t; y < b; y++) {
        const float py = (float)(y - sp_oy) * 1024.0f / (float)sp_k + (float)sp_y0;
        const uint32_t sg = py < (float)AC_KY[1] ? 0u : py < (float)AC_KY[2] ? 1u : 2u;
        const float f = (py - (float)AC_KY[sg]) / (float)(AC_KY[sg + 1u] - AC_KY[sg]);
        if (y < -cv_oy || y >= -cv_oy + pan_h / 2)
            continue;                        /* (this half's rows only) */
        for (i = 0; i < 2; i++)
            e[i] = SPX((int32_t)((float)AC_SIDE[i][sg] + f * (float)(AC_SIDE[i][sg + 1u] - AC_SIDE[i][sg]) + 0.5f));
        e[2] = m - e[1] + 1, e[3] = m - e[0];   /* (the right's first and last pixel) */
        cv_rect(e[0] - 64, y, 64, 1, P_BG);
        cv_rect(e[3] + 1, y, 64, 1, P_BG);
        cv_rect(e[0], y, e[1] - e[0], 1, FACE[sg]);
        cv_rect(e[2], y, e[3] - e[2] + 1, 1, FACE[sg]);
        cv_pset(e[1] - 1, y, RGB(156, 150, 132));   /* (their inner edges' shade, the face set in) */
        cv_pset(e[2], y, RGB(156, 150, 132));
        if (py >= 212.0f && py < 265.0f)     /* off the cheeks' outer edges, black: the left handle's stub, the right's
                                              * two knobs (the photo's) */
            cv_rect(e[0] - SPR(20), y, SPR(20), 1, py < 213.0f ? RGB(70, 60, 56) : RGB(30, 24, 22));
        if ((py >= 160.0f && py < 180.0f) || (py >= 367.0f && py < 389.0f))
            cv_rect(e[3] + 1, y, SPR(10), 1, RGB(24, 24, 24));
    }
}
static void mix_draw(void)
{
#define MX_BANK 256                          /* (bank 5-8: bank 1-4's, this far right on the photo) */
    static const int16_t KX[2][4] = {{181, 224, 269, 314}, {181 + MX_BANK, 224 + MX_BANK, 269 + MX_BANK, 314 + MX_BANK}},
                         RY[4] = {193, 231, 271, 311}, NX[2] = {149, 149 + MX_BANK}, RX[2] = {361, 361 + MX_BANK};
    static const char *const LBL[4] = {"VOLUME", "TREBLE", "BASS", "REVERB"};
    static const uint8_t MCOL[NMC] = {0, 1, 2, 3};   /* (VOLUME, TREBLE, BASS, REVERB: their columns) */
    char t[24];
    uint32_t c, v;
    if (ui.page == PG_DROOM) {               /* (MIX REVERB: a plate of its own, as the mods') */
        droom_draw();
        return;
    }
    const uint32_t solo = set.mix_solo & 63u, home = ui.page == PG_MHOME;
    const float gr = lim_g < 0.999f ? -6.0206f * fm_log2f(lim_g) : 0.0f;
    int32_t x, y, x1, y1;
    cv_rect(0, 0, 240, TALL_H, P_BG);
    if (home) {                              /* the name, as the other HOMEs'; the column, the ceiling, the limiter */
        cv_text(10, 12, &FONT_B, "MIX", P_SILK);
        cv_text(cv_text(10, 30, &FONT_B, "SOMETHING", P_SILK) + 5, 30, &FONT_B, "850", P_BAR);
        cv_rect(10, 49, 116, 2, P_BAR);
        t[0] = 0;
        text_cat(t, "CEILING ");
        mx_ceil_text(t + 8);
        cv_text(232 - text_w(&FONT_T, t), 6, &FONT_T, t, P_SILK);
        t[0] = 0;
        text_cat(t, "LIMIT ");
        if (gr >= 0.05f) {
            text_cat(t, "-");
            int_text((int32_t)gr, t + strlen(t));
            text_cat(t, ".");
            int_text((int32_t)(gr * 10.0f) % 10, t + strlen(t));
            text_cat(t, " DB");
        } else
            text_cat(t, "--");
        cv_text(232 - text_w(&FONT_T, t), 15, &FONT_T, t, gr >= 0.05f ? P_CYAN : grey(150));
        mx_meter_draw(232 - 6 * (int32_t)MX_SEGS + 1, 50);   /* (the R row's foot on the rule's, y 50) */
    }
    mx_view(ui.page);
    if (home) {                              /* the lid's tolex, the tolex under, the feet */
        cv_rect(SPX(120), SPY(110), SPX(900) - SPX(120), SPY(150) - SPY(110), RGB(34, 34, 34));
        cv_rect(SPX(120), SPY(110), SPX(900) - SPX(120), 1, RGB(58, 58, 58));
        cv_rect(SPX(90), SPY(380), SPX(915) - SPX(90), SPY(399) - SPY(380), RGB(26, 26, 26));
        cv_rect(SPX(118), SPY(399), SPX(138) - SPX(118), SPY(412) - SPY(399), RGB(12, 12, 12));
        cv_rect(SPX(864), SPY(399), SPX(884) - SPX(864), SPY(412) - SPY(399), RGB(12, 12, 12));
    }
    ac_alu(150, 166);
    cv_rect(SPX(100), SPY(166), SPX(915) - SPX(100), SPY(345) - SPY(166), RGB(20, 20, 20));   /* the face */
    ac_alu(345, 380);
    ac_cheeks();                             /* (over the strips' and face's ends: their edges the cheeks') */
    if (home) {
        cv_text(SPX(138), SPY(345) - 1, &FONT_T, "850", RGB(14, 14, 14));
        cv_text(SPX(872) - text_w(&FONT_T, "MIX SOMETHING"), SPY(345) - 1, &FONT_T, "MIX SOMETHING", RGB(14, 14, 14));
    }
    cv_rect(SPX(667), SPY(170), SPR(2) > 0 ? SPR(2) : 1, SPY(342) - SPY(170), grey(200));   /* the master's rule */
    for (v = 0; v < 2u && !home; v++) {      /* the print up close: the columns' names over and under (REVERB taped over:
                                              * SPACE), CHANNEL; the mods' ours */
        const uint32_t sel = v ? (uint32_t)ui.mmod : MCOL[ui.mview];
        for (c = 0; c < (v ? NMM : 4u); c++) {
            const char *s = v ? MMC_NAME[c] : LBL[c];
            const uint16_t ink = (v == (ui.page == PG_MMOD) && c == sel) ? P_CYAN : P_SILK;
            if (v)                           /* (the mods' tapes: mx_mods_tape, after) */
                continue;
            se_lbl(SPX(KX[v][c]), SPY(169), s, ink);
            se_lbl(SPX(KX[v][c]), SPY(329), s, ink);
        }
        if (!v) {
            se_lbl(SPX(RX[v]), SPY(169), "CHANNEL", P_SILK);
            se_lbl(SPX(RX[v]), SPY(329), "CHANNEL", P_SILK);
        }
    }
    const int32_t kp = home ? 12 : 10;       /* (the knobs' skirts: up close a little under the photo's, room for the
                                              * print round them) */
    if (!home) {                             /* the mods' label tape over and under their columns: SPACE, PAN,
                                              * BEASTIE (a tape under each knob: its four do different things), DUCK
                                              * (by its rockers; the drums' row its RELEASE) */
        static const char *const BT[4] = {"FEEDBACK", "TONE", "DRIVE", "CEILING"};
        for (c = 0; c < NMM; c++) {
            const uint16_t ink = ui.page == PG_MMOD && ui.mmod == c ? P_CYAN : RGB(235, 235, 235);
            dymo(SPX(KX[1][c]), SPY(169) - 4, MMC_NAME[c], ink);
            if (c != MM_BUS)
                dymo(SPX(KX[1][c]), SPY(329) - 3, MMC_NAME[c], ink);
        }
        for (c = 0; c < 4u; c++)
            dymo(SPX(KX[1][MM_BUS]), SPY(RY[c] + 18) - 3, BT[c], ui.page == PG_MMOD && ui.mmod == MM_BUS ? P_CYAN
                                                                                                     : RGB(235, 235, 235));
    }
    for (c = 0; c < 8u; c++) {               /* the channels: 1-4 the instruments, 5-8 the mods */
        const uint32_t bk = c / 4u, r = c % 4u, kr = EN_K1 + r;
        const int on = solo ? (int)(solo >> r & 1u) : !(set.mix_mute >> r & 1u);
        t[0] = (char)('1' + (home ? c : r)), t[1] = 0;   /* (up close the mods' 1-4, as the channels they're for) */
        if (home)
            se_lbl(SPX(NX[bk]), SPY(RY[r]) - 2, t, !bk && solo >> r & 1u ? P_CYAN : bk || on ? P_SILK : grey(100));
        else
            cv_text(SPX(NX[bk]) - text_w(&FONT_B, t) / 2, SPY(RY[r]) - 8, &FONT_B, t,
                    !bk && solo >> r & 1u ? P_CYAN : bk || on ? P_SILK : grey(100));
        if (!bk) {
            const int cs = ui.page != PG_MMOD && ui.page != PG_MMAS;   /* (the channels' K1-K4 here: HOME's their
                                              * VOLUME; MIX MASTER's none) */
            ac_knob(KX[0][0], RY[r], kp, set.mix_lvl[r], cs && (home || ui.mview == MC_VOL) ? kr : NE, 0);
            ac_knob(KX[0][1], RY[r], kp, set.mix_treb[r], cs && !home && ui.mview == MC_TRE ? kr : NE, 1);
            ac_knob(KX[0][2], RY[r], kp, set.mix_bass[r], cs && !home && ui.mview == MC_BAS ? kr : NE, 1);
            ac_knob(KX[0][3], RY[r], kp, set.mix_rev[r], cs && !home && ui.mview == MC_REV ? kr : NE, 0);
            ac_rocker(RX[0], RY[r] - 2, !on);   /* (OUT: silent, muted or another soloed: solo over mute) */
            if (cs)
                tag(SPX(KX[0][home ? 0u : MCOL[ui.mview]]), SPY(RY[r]), kr);
        } else {
            const int ms = ui.page == PG_MMOD;
            const uint32_t ducks = (set.mix_duck[MX_BASS] | set.mix_duck[MX_PIANO] | set.mix_duck[MX_ORGAN]) != 0u;
            /* the columns down the row: SPACE, PAN, BEASTIE (row 1-4: FEEDBACK, TONE, DRIVE, CEILING), DUCK (the drums'
             * row the release; the rocker its IN); K1-K4 the column's, a row each */
            ac_knob(KX[1][0], RY[r], kp, r < 3u ? set.se_send[r] : set.se_send_b3, ms && ui.mmod == MM_SPACE ? kr : NE, 0);
            ac_knob(KX[1][1], RY[r], kp, set.mix_pan[r], ms && ui.mmod == MM_PAN ? kr : NE, 1);
            ac_knob(KX[1][2], RY[r], kp, *mm_ref(r), ms && ui.mmod == MM_BUS ? kr : NE, 0);
            ac_knob(KX[1][3], RY[r], kp, set.mix_duck[r], ms && ui.mmod == MM_DUCK ? kr : NE, 0);
            ac_rocker(RX[1], RY[r] - 2, r == MX_DRUMS ? !ducks : !set.mix_duck[r]);   /* (IN: the strip ducked; the
                                              * drums': the kick ducking any) */
            if (ms)
                tag(SPX(KX[1][ui.mmod]), SPY(RY[r]), kr);
        }
        if (!home) {
            se_lbl(SPX(RX[bk]) - SPR(11), SPY(RY[r]) + SPR(12), "IN", P_SILK);
            se_lbl(SPX(RX[bk]) + SPR(10), SPY(RY[r]) + SPR(12), "OUT", P_SILK);
        }
    }
    if (!home && ui.page != PG_MMAS)
        return;
    {                                        /* the meter: its cream face, the black plate, the needle on the reduction */
        static const int8_t DB[10] = {-20, -10, -7, -5, -3, -1, 0, 1, 2, 3};
        const int32_t px = SPX(741), py = SPY(236), fb = SPY(211), R = SPR(54);
        float a;
        cv_rect(SPX(686) - 1, SPY(166) - 1, SPX(796) - SPX(686) + 2, SPY(248) - SPY(166) + 2, grey(90));
        cv_rect(SPX(686), SPY(166), SPX(796) - SPX(686), SPY(211) - SPY(166), AC_CREAM);
        cv_rect(SPX(686), SPY(211), SPX(796) - SPX(686), SPY(248) - SPY(211), RGB(10, 10, 10));
        for (v = 0; v < 10u && home; v++) {   /* (a VU's scale: its voltage across the arc, red past 0; up close, below) */
            a = ((fm_exp2f((float)DB[v] * 0.16610f) - 0.1f) / 1.3125f - 0.5f) * (FM_PI / 2.0f);
            pt_at(px, py, R, a, &x, &y);
            cv_pset(x, y, DB[v] > 0 ? P_LEDON : RGB(30, 30, 30));
            pt_at(px, py, R + 1, a, &x, &y);
            cv_pset(x, y, DB[v] > 0 ? P_LEDON : RGB(30, 30, 30));
        }
        for (a = (0.9f / 1.3125f - 0.5f) * (FM_PI / 2.0f); a <= FM_PI / 4.0f && home; a += 0.03f) {
            pt_at(px, py, R - 2, a, &x, &y);
            cv_pset(x, y, P_LEDON);
        }
        if (!home) {                         /* (up close, photo 2C's print: the arc black to 0, red past it, its ticks long
                                              * at the printed dB, VU each side, the plate's screw) */
            static const char *const DBN[10] = {"-20", "-10", 0, "-5", 0, 0, "0", "+1", "+2", "+3"};
            const float a0 = ((0.1f - 0.1f) / 1.3125f - 0.5f) * (FM_PI / 2.0f) + 0.0f,
                        az = ((1.0f - 0.1f) / 1.3125f - 0.5f) * (FM_PI / 2.0f), a3 = FM_PI / 4.0f;
            for (a = a0; a < a3; a += 0.02f) {
                pt_at(px, py, R, a, &x, &y);
                pt_at(px, py, R, a + 0.02f, &x1, &y1);
                cv_line(x, y, x1, y1, a < az ? RGB(30, 30, 30) : P_LEDON);
                if (a >= az) {
                    int32_t w;
                    for (w = 1; w <= SPR(3); w++) {
                        pt_at(px, py, R + w, a, &x, &y);
                        pt_at(px, py, R + w, a + 0.02f, &x1, &y1);
                        cv_line(x, y, x1, y1, P_LEDON);
                    }
                }
            }
            for (v = 0; v < 10u; v++) {
                a = ((fm_exp2f((float)DB[v] * 0.16610f) - 0.1f) / 1.3125f - 0.5f) * (FM_PI / 2.0f);
                pt_at(px, py, R, a, &x, &y);
                pt_at(px, py, R + SPR(DBN[v] ? 6 : 4), a, &x1, &y1);
                cv_line(x, y, x1, y1, DB[v] > 0 ? P_LEDON : RGB(30, 30, 30));
                if (DBN[v]) {
                    pt_at(px, py, R + SPR(11), a, &x, &y);
                    se_lbl(x, y - 2, DBN[v], DB[v] > 0 ? P_LEDON : RGB(30, 30, 30));
                }
            }
            se_lbl(SPX(696), SPY(171), "VU", RGB(30, 30, 30));
            se_lbl(SPX(786), SPY(171), "VU", P_LEDON);
            disc(SPX(741), SPY(228), SPR(4), grey(70));
            cv_rect(SPX(741) - SPR(3), SPY(228), 2 * SPR(3) + 1, 1, grey(30));
        }
        a = ((fm_exp2f(-(gr < 20.0f ? gr : 20.0f) * 0.16610f) - 0.1f) / 1.3125f - 0.5f) * (FM_PI / 2.0f);
        pt_at(px, py, R + 2, a, &x1, &y1);
        pt_at(px, py, (int32_t)((float)(py - fb + 1) / fm_cosf(a)), a, &x, &y);
        cv_line(x, y, x1, y1, RGB(20, 20, 20));
    }
    ac_knob(709, 288, 21, (int32_t)mx_level(MX_ECHO), EN_PRESET, 0);   /* MASTER SPACE (taped over MASTER VOLUME): the echo's
                                              * return */
    ac_knob(786, 288, 21, (int32_t)set.droom[3], EN_ALGO, 0);   /* MASTER REVERB: the room's return */
    tag(SPX(709), SPY(288), EN_PRESET);
    tag(SPX(786), SPY(288), EN_ALGO);
    if (!home) {                             /* (up close: its print; MASTER VOLUME taped over, SPACE) */
        dymo(SPX(709), SPY(329) - 4, "MASTER SPACE", knob_lit(EN_PRESET) ? P_CYAN : RGB(235, 235, 235));
        se_lbl(SPX(786), SPY(329), "MASTER REVERB", knob_lit(EN_ALGO) ? P_CYAN : P_SILK);
        se_lbl(SPX(847), SPY(174), "POWER", P_SILK);
        se_lbl(SPX(836), SPY(204), "OFF", P_SILK), se_lbl(SPX(858), SPY(204), "ON", P_SILK);
        se_lbl(SPX(836), SPY(253), "GND", P_SILK), se_lbl(SPX(858), SPY(253), "REV", P_SILK);
        se_lbl(SPX(847), SPY(293), "BRIGHT", P_SILK);
        se_lbl(SPX(836), SPY(325), "IN", P_SILK), se_lbl(SPX(858), SPY(325), "OUT", P_SILK);
    }
    ac_rocker(845, 192, 1);                  /* POWER on; the lamp: limiting; GND/REV, BRIGHT */
    cv_rect(SPX(828) - 1, SPY(225) - 1, SPX(862) - SPX(828) + 2, SPY(238) - SPY(225) + 2, grey(70));
    cv_rect(SPX(828), SPY(225), SPX(862) - SPX(828), SPY(238) - SPY(225), gr >= 0.05f ? RGB(240, 36, 40) : RGB(96, 14, 18));
    ac_rocker(845, 271, 1);
    ac_rocker(845, 311, 1);
}
/* MIX HOME's knob p turned: MIX CHANNELS', the camera in on channels 1-4 from the whole front */
static void zoom_mix(uint32_t p)
{
    mx_view(PG_MHOME);
    if (MX_DIVE_PG(p) == PG_MCH)
        zoom_dive(PG_MHOME, PG_MCH, p, 0, (int16_t)SPX(258), (int16_t)SPY(251), fm_log2f(240.0f / (float)(SPX(389) - SPX(128))));
    else
        zoom_dive(PG_MHOME, PG_MMAS, p, 0, (int16_t)SPX(783), (int16_t)SPY(247), fm_log2f(240.0f / (float)(SPX(910) - SPX(650))));
}
static void shome_draw(void)
{
    static const char *const HEADS[8] = {"", "HEAD 1", "HEAD 2", "HEADS 1+2", "HEAD 3", "HEADS 1+3", "HEADS 2+3", "HEADS 1+2+3"};
    const uint32_t m = set.se_mode < 12u ? set.se_mode : 0u;
    char t[24];
    cv_rect(0, 0, 240, TALL_H, P_BG);
    cv_text(10, 12, &FONT_B, "SPACE", P_SILK);
    cv_text(cv_text(10, 30, &FONT_B, "SOMETHING", P_SILK) + 5, 30, &FONT_B, "201", P_BAR);
    cv_rect(10, 49, 116, 2, P_BAR);
    t[0] = 0;
    text_cat(t, "MODE ");
    text_cat(t, SE_MODE_NAME[m]);
    cv_text(232 - text_w(&FONT_XS, t), 6, &FONT_XS, t, knob_lit(EN_PRESET) ? P_CYAN : P_CYAN);
    cv_text(232 - text_w(&FONT_T, HEADS[SE_HEADS[m]]), 20, &FONT_T, HEADS[SE_HEADS[m]], P_SILK);
    if (m >= 4u)
        cv_text(232 - text_w(&FONT_T, "SPRING"), SE_HEADS[m] ? 29 : 20, &FONT_T, "SPRING", P_SILK);
    if (set.se_sync)
        cv_text(232 - text_w(&FONT_T, "TEMPO SYNC"), 38, &FONT_T, "TEMPO SYNC", P_SILK);
    tag(232 - text_w(&FONT_XS, t) / 2, 10, EN_PRESET);
    tag_note("Turn: echo mode");
    t[0] = 0;                                /* its own volume (SELECT) */
    text_cat(t, "VOLUME ");
    int_text(127u - set.se_vol_off, t + 7);
    cv_text(232 - text_w(&FONT_T, t), 48, &FONT_T, t, P_SILK);
    tag(232 - text_w(&FONT_T, t) / 2, 52, EN_SELECT);
    se_view(PG_SHOME);
    se_front(1);
    tag(SPX(438), SPY(323), EN_K1), tag(SPX(490), SPY(323), EN_K2), tag(SPX(549), SPY(323), EN_K3);
    tag(SPX(554), SPY(269), EN_K4);
    tag(SPX(281), SPY(323), EN_ALGO);        /* (INSTRUMENT VOLUME: INPUT's, its dive) */
}
/* ECHO INPUT and ECHO PANEL: the panel's halves up close */
static void se_close_draw(void)
{
    cv_rect(0, 0, 240, TALL_H, RGB(30, 30, 30));   /* (the case round the panel's ends) */
    se_view(ui.page);
    se_front(0);
    if (ui.page == PG_SIN)
        tag(SPX(281), SPY(323), EN_ALGO), tag(SPX(355), SPY(290), EN_PRESET);
    else {
        tag(SPX(440), SPY(269), EN_PRESET), tag(SPX(493), SPY(269), EN_ALGO), tag(SPX(554), SPY(269), EN_K4);
        tag(SPX(438), SPY(323), EN_K1), tag(SPX(490), SPY(323), EN_K2), tag(SPX(549), SPY(323), EN_K3);
    }
    {                                        /* its own volume (SELECT), over the case's top right */
        char t[16] = "VOLUME ";
        int_text(127u - set.se_vol_off, t + 7);
        cv_rect(232 - text_w(&FONT_T, t) - 3, 2, text_w(&FONT_T, t) + 5, 12, RGB(30, 30, 30));
        cv_text(232 - text_w(&FONT_T, t), 3, &FONT_T, t, P_SILK);
        tag(232 - text_w(&FONT_T, t) / 2, 8, EN_SELECT);
    }
}
/* ECHO HOME's knob p turned: its close-up's, the camera in on it from the panel's half on HOME, as the other HOMEs' */
static void zoom_se(uint32_t p)
{
    const int32_t a = SE_DIVE_PG(p) == PG_SIN ? 118 : 402;
    se_view(PG_SHOME);
    zoom_dive(PG_SHOME, SE_DIVE_PG(p), p, 0, (int16_t)SPX(a + 140), (int16_t)SPY(281),
              fm_log2f(240.0f / (float)(SPX(a + 280) - SPX(a))));
}
static int32_t se_vu_was = -1;               /* the meter as last drawn (se_vu_step) */
static int se_vu_live(void) { return (ui.page == PG_SHOME || ui.page == PG_SIN) && se_vu_step() != se_vu_was; }
static void se_vu_frame(void)                /* the meter's rows alone, over the page as it's drawn */
{
    int32_t y0, y1;
    se_view(ui.page);
    y0 = SPY(226), y1 = SPY(276);
    se_vu_was = se_vu_step();
    cv_begin(240, (uint32_t)(y1 - y0), P_BG);
    cv_oy = -y0;
    if (ui.page == PG_SHOME)
        shome_draw();
    else
        se_close_draw();
    tags_draw();                             /* (the labels in its rows too: HOME's K4 sits beside the meter) */
    ntags = 0;
    cv_blit(0, 20 + y0);
}
static void osc_wave_icon(int32_t x, int32_t y, uint32_t w, uint16_t c);
/* an LFO's waves as printed by its LEDs, 8 x 7 from x, y: LFO_* (the saw falling, the S&H steps) */
static void lfo_wave_icon(int32_t x, int32_t y, uint32_t w, uint16_t c)
{
    switch (w) {
    case LFO_SAW:
        cv_rect(x, y, 1, 7, c);
        cv_line(x, y, x + 7, y + 6, c);
        return;
    case LFO_SQUARE:
        osc_wave_icon(x, y, WAVE_SQUARE, c);
        return;
    case LFO_SH:                             /* (steps: up, down, up) */
        cv_rect(x, y + 4, 3, 1, c);
        cv_rect(x + 2, y, 1, 5, c);
        cv_rect(x + 2, y, 3, 1, c);
        cv_rect(x + 4, y, 1, 7, c);
        cv_rect(x + 4, y + 6, 4, 1, c);
        return;
    default:
        osc_wave_icon(x, y, WAVE_TRI, c);
    }
}
/* PORTA and the LFOS (the Bass Station II's): the Glide Time knob (SELECT); each LFO's wave LEDs (K1, K4: its button;
 * the lit one blinking with it) and its knob (K2, K3), the Delay/Speed switch between them (ALGO), its lines to
 * them; under each knob what it sets now */
static void lfos_draw(void)
{
    static const int32_t EDGE[2] = {2, 58};
    uint32_t i, j;
    char t[12];
    panel_bg();
    panel_bars(2, 236, EDGE, 2);
    bar_text((10 + 58 - text_w(&FONT_B, "PORTA")) / 2, 1, "PORTA");
    bar_text((64 + 236 - text_w(&FONT_B, "LFOS")) / 2, 1, "LFOS");
    print_knob(31, 62, 16, CCP(PG_LFO1, EN_SELECT), EN_SELECT, 1, "Glide", "Time");
    for (i = 0; i < NLFO; i++) {
        const param_t *q = knob_param(EN_K2 + i);
        uint32_t w = patch.lfo[i].wave, lit = knob_lit(EN_K2 + i), on = lfo[i].out * lfo[i].fade > 0.0f;
        int32_t kx = i ? 182 : 114, lx = i ? 224 : 70, ix = i ? 207 : 77;
        for (j = 0; j < NLFOW; j++) {        /* its waves: an LED each, the icon beside (LFO 2's mirrored) */
            led(lx, 32 + 13 * (int32_t)j, j == w && on);
            if (j == w && !on)               /* (the lit one dark while the LFO is under 0: it blinks) */
                disc(lx, 32 + 13 * (int32_t)j, 1, P_LEDON);
            lfo_wave_icon(ix, 29 + 13 * (int32_t)j, j, knob_lit(i ? EN_K4 : EN_K1) && j == w ? P_CYAN : P_SILK);
        }
        bs2_knob(kx, 54, 17, param_get(q, &patch) - q->lo, q->hi - q->lo, lit ? KF_LIT : 0u);
        tag(kx, 54, EN_K2 + i);
        tag(lx, 52, i ? EN_K4 : EN_K1);      /* (its waves' button) */
        print_c(kx, 75, i ? "LFO 2" : "LFO 1", P_SILK);
        knob_text(EN_K2 + i, t);             /* (what it sets: its speed, sync value or delay) */
        print_c(kx, 84, t, P_DIM);
        cv_rect(kx, 96, 1, 16, P_SILK);      /* its line to the switch */
        cv_rect(i ? 157 : kx, 111, i ? kx - 156 : 139 - kx, 1, P_SILK);
    }
    print_c(148, 75, "Delay", ui.lfo_delay ? P_SILK : P_DIM);   /* the Delay/Speed switch (Delay on the LFOs' names
                                                                 * line, clear of their speeds) */
    slide_v(139, 96, 2, !ui.lfo_delay, knob_lit(EN_ALGO) ? KF_LIT : 0u);
    tag_sv(139, 96, 2, EN_ALGO);
    print_c(148, 131, "Speed", ui.lfo_delay ? P_DIM : P_SILK);
}
/* the EFFECTS (the Bass Station II's): Distortion (K1) and Osc Filter Mod (K2), its two knobs */
static void effects_draw(void)
{
    panel_head("EFFECTS");
    print_knob(72, 72, 24, CCP(PG_EFX, EN_K1), EN_K1, 1, "Distortion", 0);
    print_knob(168, 72, 24, CCP(PG_EFX, EN_K2), EN_K2, 1, "Osc Filter Mod", 0);
}
/* a seven-segment digit at x, y (16 x 28), the Bass Station II display's red: c a character (0..9, A..F, a few
 * letters more, -, space); its segments' ghosts (all 8s) dim under it, its lit ones glowing */
static uint32_t seg_mask(char c)             /* c's lit segments, gfedcba (0: blank) */
{
    static const char CH[] = "0123456789ABCDEFP-LnOtSrU";
    static const uint8_t SEG[sizeof CH - 1] = {0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F, 0x77, 0x7C,
                                               0x39, 0x5E, 0x79, 0x71, 0x73, 0x40, 0x38, 0x54, 0x3F, 0x78,
                                               0x6D, 0x50, 0x3E};   /* gfedcba */
    uint32_t i;
    for (i = 0; CH[i]; i++)
        if (CH[i] == c)
            return SEG[i];
    return 0;
}
static void seg7_at(int32_t x, int32_t y, char c, const int8_t R[7][4])   /* a digit, its segments a..g at R's x, y,
                                              * w, h */
{
    uint32_t m = seg_mask(c), i;
    for (i = 0; i < 7u; i++) {
        const int8_t *r = R[i];
        if (m >> i & 1u) {
            cv_rect(x + r[0] - 1, y + r[1] - 1, r[2] + 2, r[3] + 2, RGB(90, 18, 34));   /* (its glow) */
            cv_rect(x + r[0], y + r[1], r[2], r[3], RGB(252, 78, 112));
        } else
            cv_rect(x + r[0], y + r[1], r[2], r[3], RGB(34, 22, 26));
    }
}
static void seg7(int32_t x, int32_t y, char c)
{
    static const int8_t R[7][4] = {{3, 0, 10, 3}, {13, 2, 3, 11}, {13, 15, 3, 11}, {3, 25, 10, 3},
                                   {0, 15, 3, 11}, {0, 2, 3, 11}, {3, 12, 10, 3}};
    seg7_at(x, y, c, R);
}
static void seg7s(int32_t x, int32_t y, char c)   /* a digit as seg7's, smaller (10 x 18): the HOMEs' corner displays */
{
    static const int8_t R[7][4] = {{2, 0, 6, 2}, {8, 1, 2, 7}, {8, 10, 2, 7}, {2, 16, 6, 2},
                                   {0, 10, 2, 7}, {0, 1, 2, 7}, {2, 8, 6, 2}};
    seg7_at(x, y, c, R);
}
/* a HOME's corner display: three small digits (seg7s), its right edge at r, its top y (SEG_SW x SEG_SH), the room under
 * it the patch's name's */
#define SEG_SW 52
#define SEG_SH 30
static void seg_small(int32_t r, int32_t y, const char *t)
{
    const int32_t x = r - SEG_SW;
    uint32_t i;
    cv_rect(x, y, SEG_SW, SEG_SH, RGB(4, 4, 4));
    cv_rect(x + 3, y + 3, SEG_SW - 6, SEG_SH - 6, RGB(20, 16, 20));
    for (i = 0; i < 3u; i++)
        seg7s(x + 7 + 14 * (int32_t)i, y + 6, t[i]);
}
static void panel_button(int32_t x, int32_t y, int32_t w, int32_t h, const char *name, int lit, int turning);
/* the Bass Station II's Org. Value arrows: the way the control last changed must turn to its value saved in the
 * patch, +1 right (up), -1 left (down); 0 when it is there, or none changed */
static int org_dir(void)
{
    const param_t *q = ui.org;
    int32_t v, o;
    if (!q)
        return 0;
    v = param_get(q, &patch);
    o = param_get(q, &BANK_P(set.slot));
    return v < o ? 1 : v > o ? -1 : 0;
}
static void seg_num(int32_t v, char *t)      /* v in three digits, right to left: "  5", "-12", "120" */
{
    int32_t j = 3;
    uint32_t a = (uint32_t)(v < 0 ? -v : v);
    t[0] = t[1] = t[2] = ' ';
    do
        t[--j] = (char)('0' + a % 10u);
    while ((a /= 10u) && j);
    if (v < 0 && j)
        t[j - 1] = '-';
}
/* the MASTER (the Bass Station II's, the first page): the Volume (the FM-1's MASTER knob, shown), the name; the display
 * (the patch, P01..P32, its dot lit while it has changes not saved), the Save button and the Patch buttons (PRESET
 * picks; SAVE keeps), the Org. Value LEDs and their arrows (org_dir) */
static void master_draw(void)
{
    char t[4];
    int32_t i;
    panel_head("MASTER");
    bs2_knob(44, 56, 20, 127 - (int32_t)set.bvol_off, 127, knob_lit(EN_SELECT) ? KF_LIT : 0u);   /* Volume: the bass's own */
    print_c(44, 80, "Volume", P_SILK);
    tag(44, 56, EN_SELECT);
    cv_text(8, 106, &FONT_B, "BASS", P_SILK);   /* the name, where a Bass Station II has its maker's */
    cv_text(cv_text(8, 122, &FONT_B, "SOMETHING", P_SILK) + 5, 122, &FONT_B, "2", P_BAR);
    cv_rect(96, 22, 136, 50, RGB(4, 4, 4));  /* the display: black, its window, three digits */
    cv_rect(100, 26, 72, 42, RGB(20, 16, 20));
    slot_disp(t);
    if (ui.org_at && !(ui.save_to && !ui.save_who)) {          /* (a control just changed: its value, as the Bass Station II's, -63..127;
                                              * saving: the slot) */
        seg_num(param_get(ui.org, &patch), t);
    }
    seg7(104, 33, t[0]);
    seg7(126, 33, t[1]);
    seg7(148, 33, t[2]);
    if (set_dirty)                           /* (changes not saved: its dot) */
        disc(168, 62, 2, RGB(252, 78, 112));
    for (i = 0; i < 5; i++) {                /* the arrows, right over left, each its LED beside it */
        cv_rect(194 + i, 32 + i, 1, 9 - 2 * i, P_DIM);
        cv_rect(194 + i, 56 - i, 1, 1 + 2 * i, P_DIM);
    }
    led(214, 36, org_dir() > 0);
    led(214, 56, org_dir() < 0);
    cv_rect(140, 82, 88, 1, P_SILK);         /* Patch: its line over its buttons, the name in it */
    cv_rect(170, 78, 28, 9, grey(25));
    print_c(184, 76, "Patch", P_SILK);
    panel_button(96, 92, 36, 30, "Save", 0, 0);   /* the buttons: Save (unlit: the display's dot says), Patch down, up */
    cv_rect(140, 92, 40, 30, P_KSHADOW);
    cv_rect(142, 94, 36, 26, knob_lit(EN_PRESET) && ui.pdir < 0 ? P_CDIM : grey(34));   /* (lit: the way it went) */
    cv_rect(188, 92, 40, 30, P_KSHADOW);
    cv_rect(190, 94, 36, 26, knob_lit(EN_PRESET) && ui.pdir > 0 ? P_CDIM : grey(34));
    cv_line(151, 107, 167, 101, P_SILK);     /* their arrows */
    cv_line(151, 107, 167, 113, P_SILK);
    cv_line(167, 101, 167, 113, P_SILK);
    cv_line(217, 107, 201, 101, P_SILK);
    cv_line(217, 107, 201, 113, P_SILK);
    cv_line(201, 101, 201, 113, P_SILK);
    cv_rect(140, 134, 88, 1, P_SILK);        /* Value: the line under them, the name in it */
    cv_rect(170, 130, 28, 9, grey(25));
    print_c(184, 128, "Value", P_SILK);
    tag_at(114, 92, "SAVE", 1);
    tag(184, 107, EN_PRESET);
}
/* a panel button at x, y (w x h): its shadow, its face (lit: red, as the Bass Station II's are), its name on it */
static void panel_button(int32_t x, int32_t y, int32_t w, int32_t h, const char *name, int lit, int turning)
{
    cv_rect(x, y, w, h, P_KSHADOW);
    cv_rect(x + 2, y + 2, w - 4, h - 4, lit ? RGB(150, 26, 44) : turning ? P_CDIM : grey(34));
    print_c(x + w / 2, y + (h - pr_font->h) / 2, name, P_SILK);
}
/* a display of n digits at x, y (22n + 18 x 50): black, its window, the digits of t */
static void seg_display(int32_t x, int32_t y, const char *t, uint32_t n)
{
    uint32_t i;
    cv_rect(x, y, 22 * (int32_t)n + 18, 50, RGB(4, 4, 4));
    cv_rect(x + 4, y + 4, 22 * (int32_t)n + 10, 42, RGB(20, 16, 20));
    for (i = 0; i < n; i++)
        seg7(x + 9 + 22 * (int32_t)i, y + 11, t[i]);
}
static void cpu_text(char *t);
static void cpu2_text(char *t);
/* GLOBAL: the Bass Station II's Function settings, on the FM-1 a section of their own. Its bar, the page's own bar
 * under it at the left; at the right the audio's load (cpu_text: for testing), or what was just done while it's said */
static void section_frame(const char *bar, const char *name, const char *right, uint16_t rc)
{
    int32_t x;
    panel_head(bar);
    cv_rect(4, 19, text_w(&FONT_XS, name) + 12, 15, P_BAR);
    cv_text(10, 19, &FONT_XS, name, P_SILK);
    if (plat_ms() < ui.msg_until) {
        x = 232 - text_w(&FONT_XS, ui.msg[1]);
        cv_text(x, 20, &FONT_XS, ui.msg[1], P_CYAN);
        cv_text(x - 6 - text_w(&FONT_XS, ui.msg[0]), 20, &FONT_XS, ui.msg[0], P_SILK);
        return;
    }
    cv_text(232 - text_w(&FONT_XS, right), 20, &FONT_XS, right, rc);
}
static void glo_frame(const char *name)
{
    char t[24], t2[24];
    cpu2_text(t2);
    section_frame("GLOBAL", name, t2, P_DIM);
    if (plat_ms() >= ui.msg_until) {         /* (the first core's before it, on its line) */
        cpu_text(t);
        cv_text(232 - text_w(&FONT_XS, t2) - 8 - text_w(&FONT_XS, t), 20, &FONT_XS, t,
                xruns_shown() ? P_CYAN : P_DIM);
    }
}
/* the RND pages' (bs2_rnd.c): the RND SYNTH COMPANION bar; at the right the synth's firmware once it has answered */
static void rnd_frame_draw(const char *name)   /* at the right: the seed playing on the synth, once it has said */
{
    char t[24] = "PLAYING ";
    seed_text(rnd.seed, t + 8);
    section_frame("RND SYNTH COMPANION", name, rnd.seed != RND_EMPTY ? t : rnd.heard ? "RND" : "NOT HEARD YET",
                  rnd.heard ? P_CYAN : P_DIM);
}
/* a setting's two-way switch lying down at cx, cy (its middle): its ends' names over it (the one set white), its name
 * under it (its setting instead, cyan, while it moves) */
static void print_switch(int32_t cx, int32_t cy, uint32_t k, const char *n0, const char *n1, const char *name)
{
    const param_t *q = knob_param(k);
    int32_t v = param_get(q, page_rec(ui.page)) - q->lo;
    int lit = knob_lit(k);
    cv_text(cx - 16, cy - 20, &FONT_T, n0, v ? P_DIM : P_SILK);
    cv_text(cx + 17 - text_w(&FONT_T, n1), cy - 20, &FONT_T, n1, v ? P_SILK : P_DIM);
    slide_h(cx - 16, cy - 9, 2, v, lit ? KF_LIT : 0u);
    tag(cx, cy, k);
    print_c(cx, cy + 18, name, P_SILK);   /* (level with a GLO_ROW knob's name) */
}
/* "Bluetooth  Connected": its name at x, what it is at x + w */
static void info(int32_t x, int32_t w, int32_t y, const char *name, const char *v, uint16_t c)
{
    cv_text(x, y, &FONT_T, name, P_SILK);
    cv_text(x + w, y, &FONT_T, v, c);
}
#define GLO_ROW 124                          /* the knobs' and switches' row */
/* GLOBAL MIDI CHANNELS and GLOBAL CC CHANNELS: each instrument's channel for its notes, or for its CCs, on K1-K4:
 * Bass, Drums, Piano, Organ, each knob's channel under it */
static void glo_chan_draw(void)
{
    static const char *const NAME[4] = {"Bass", "Drums", "Piano", "Organ"};
    const int cc = ui.page == PG_GCC;
    uint32_t i;
    glo_frame(cc ? "CC Channels" : "MIDI Channels");
    cv_text(10, 46, &FONT_XS, cc ? "The channel each instrument's knobs" : "The channel each instrument plays and", P_SILK);
    cv_text(10, 61, &FONT_XS, cc ? "answer MIDI CC on." : "sends its notes on.", P_SILK);
    if (!cc) {                               /* (the organ's lower manual: ALGO) */
        char t[24] = "Organ lower (ALGO) ";
        text_cat(t, CHAN_NAME[l_ch(set.b3_lchan)]);
        cv_text(10, 74, &FONT_XS, t, P_SILK);
    }
    for (i = 0; i < 4u; i++) {
        const int32_t x = 34 + 58 * (int32_t)i;
        const param_t *q = knob_param(EN_K1 + i);
        const uint32_t v = (uint32_t)param_get(q, &set);
        print_c(x, GLO_ROW - 30, NAME[i], P_CYAN);
        if (i == 3u) {                       /* (the organ's: stored swapped, o_ch; its knob where it's shown) */
            bs2_knob(x, GLO_ROW, 14, (int32_t)o_ch(v) - q->lo, q->hi - q->lo, knob_lit(EN_K4) ? KF_LIT : 0u);
            tag(x, GLO_ROW, EN_K4);
            print_c(x, GLO_ROW + 18, CHAN_NAME[o_ch(v)], P_SILK);
        } else
            print_knob(x, GLO_ROW, 14, q, EN_K1 + i, 1, CHAN_NAME[v], 0);
    }
}
/* GLOBAL CONNECT: what the FM-1 is joined to and what goes out to it: the USB host (K1, on K2: a USB MIDI device on the
 * port instead of a computer), Bluetooth (K2, on K3; REC: a device to join) and AT Out (K3, on K4), with how each
 * stands */
static void glo_conn_draw(void)
{
    const int uh = plat_usb_host_state();
    const char *nm = plat_usb_host_name();
    char px[32] = "", nb[8];
    glo_frame("Connect");
    info(10, 64, 58, "USB", uh == USBH_CONNECTED ? (*nm ? nm : "Device") : uh == USBH_LOOKING ? "Looking" : "Computer",
         uh == USBH_CONNECTED ? P_CYAN : P_SILK);
    if (set.usb_host)
        cv_text(10, 86, &FONT_XS, "A powered hub feeds the device.", P_SILK);
    char bt[32] = "Connected ";
    const int dev = FM1B_BLE_CENTRAL && !set.ble_off && plat_ble_device() == BLE_DEV_READY && *btdev_name();
    if (dev)                                 /* a device joined: its name */
        text_cat(bt, btdev_name());
    info(10, 64, 46, "Bluetooth", set.ble_off ? "Off" : dev ? bt : plat_ble_connected() ? "Connected" : "On",
         !set.ble_off && (dev || plat_ble_connected()) ? P_CYAN : P_SILK);
    if (prox.cal)                            /* PROX: what it turns and where, or calibrating */
        text_cat(px, "Sweep near to far, SEL");
    else {
        text_cat(px, PROX_NAME[set.prox_tgt < PROX_N ? set.prox_tgt : 0]);
        if (set.prox_tgt && prox.live) {
            text_cat(px, " ");
            int_text(prox.v, nb);
            text_cat(px, nb);
        } else if (set.prox_tgt)
            text_cat(px, ", no link");
    }
    if ((prox.live || prox.cal) && !set.usb_host) {   /* (the signal now; calibrating, the range so far; else the
                                              * calibration; the USB host's note there instead) */
        char sg[40] = "Signal ";
        int_text((int32_t)(prox.e - 0.5f), nb);
        text_cat(sg, nb);
        text_cat(sg, prox.cal ? " dB, swept " : " dB, near -");
        int_text(prox.cal ? (int32_t)(prox.hi - 0.5f) : (int32_t)(set.prox_near ? set.prox_near : PROX_NEAR), nb);
        text_cat(sg, nb);
        text_cat(sg, prox.cal ? " to " : " far -");
        int_text(prox.cal ? (int32_t)(prox.lo - 0.5f) : (int32_t)(set.prox_far ? set.prox_far : PROX_FAR), nb);
        text_cat(sg, nb);
        cv_text(10, 86, &FONT_XS, sg, P_SILK);
    }
    info(10, 64, 72, "Prox", px, prox.cal || (set.prox_tgt && prox.live) ? P_CYAN : P_SILK);
    print_switch(92, GLO_ROW, EN_K1, "Off", "On", "USB Host");
    print_switch(150, GLO_ROW, EN_K2, "On", "Off", "Bluetooth");
    print_switch(208, GLO_ROW, EN_K3, "Off", "On", "AT Out");
}
/* GLOBAL CLOCK: the tempo on the display (MIDI clock's, measured, while it leads; dashes while it is awaited), what the
 * clock is doing; the Tempo under it (K2), Send Clk (K3) and Sync (K4) */
static void glo_clock_draw(void)
{
    char t[4];
    if (ext_clock() && (eng.ext_age >= EXT_HOLD || !eng.ext_shown))
        memcpy(t, "---", 3);
    else
        seg_num(ext_clock() ? eng.ext_shown : (uint32_t)arp_tempo(), t);
    glo_frame("Clock");
    seg_display(8, 40, t, 3);
    if (ext_clock())
        print_c(50, 90, eng.ext_age < EXT_HOLD ? "MIDI clock" : "Waiting for clock", P_SILK);
    info(120, 40, 52, "Clock", ext_clock() ? "MIDI in" : set.clk_out ? "Sending" : "Internal",
         ext_clock() || set.clk_out ? P_CYAN : P_SILK);
    bs2_knob(34, GLO_ROW, 14, clamp(arp_tempo() ? arp_tempo() : (int32_t)patch.tempo, 40, 240) - 40, 200,
             (knob_lit(EN_K2) ? KF_LIT : 0u) | (ext_clock() ? KF_DIM : 0u));
    tag(34, GLO_ROW, EN_K2);
    print_c(34, GLO_ROW + 18, "Tempo", P_SILK);
    print_switch(150, GLO_ROW, EN_K3, "Off", "On", "Send Clk");
    print_knob(208, GLO_ROW, 14, knob_param(EN_K4), EN_K4, 1, "Sync", 0);
}
/* GLOBAL AUDIO: CPU BOOST (K1, on K2), Speaker (K2, on K3: its three places) and Tune (K3, on K4), with what the
 * speaker's setting reaches */
static void glo_audio_draw(void)
{
    const int32_t x = 136;
    glo_frame("Audio");
#if FM1B_BT_AUDIO
    {                                        /* Bluetooth audio: its state, the device ALGO picked (SEL connects it) */
        char name[17];
        const int st = plat_bta_state();
        uint32_t k, n = bta_count(&k);
        cv_text(10, 42, &FONT_XS, "Speaker: the FM-1's own speaker alone.", P_SILK);
        info(10, 64, 58, "BT audio", st >= 0 && st <= PLAT_BTA_READY ? BTA_STATE[st] : "?",
             st == PLAT_BTA_STREAMING ? P_CYAN : P_SILK);
        const int pick = bta_cur < n, forget = n && bta_cur > n && bta_cur <= n + k;   /* past the list: a new
                                              * search, then the forgets */
        if (forget)
            (void)plat_bta_known((int)(bta_cur - n - 1u), name);
        else if (!pick || !bta_name(bta_cur, name))
        {
            name[0] = 0;
            text_cat(name, pick ? "" : n ? "New search" : "ALGO: search");
        }
        info(10, 64, 72, forget ? "Forget" : pick && bta_cur < k ? "Known" : pick ? "Found" : "Device", name, P_SILK);
        info(10, 64, 86, "SEL", forget ? "twice: forget" : bta_busy() ? "hang up" : pick ? "connect" : "search",
             P_DIM);
    }
#else
    cv_text(10, 42, &FONT_XS, "Speaker: the FM-1's own speaker alone.", P_SILK);
    cv_text(10, 57, &FONT_XS, "Headphones and USB stay stereo and flat.", P_SILK);
    cv_text(10, 72, &FONT_XS, "Tune: the master pitch, in cents.", P_SILK);
#endif
    cv_text(x - 37, GLO_ROW - 20, &FONT_T, "Flat", set.spk == SPK_FLAT ? P_SILK : P_DIM);
    cv_text(x - text_w(&FONT_T, "Bass+") / 2, GLO_ROW - 20, &FONT_T, "Bass+", set.spk == SPK_BASS ? P_SILK : P_DIM);
    cv_text(x + 37 - text_w(&FONT_T, "Off"), GLO_ROW - 20, &FONT_T, "Off", set.spk == SPK_OFF ? P_SILK : P_DIM);
    slide_h(x - 21, GLO_ROW - 9, 3, set.spk, knob_lit(EN_K2) ? KF_LIT : 0u);
    tag(x, GLO_ROW, EN_K2);
    print_c(x, GLO_ROW + 18, "Speaker", P_SILK);
    print_knob(208, GLO_ROW, 14, knob_param(EN_K3), EN_K3, 1, "Tune", 0);
    {                                        /* (396 MHz from the next start: its name "Restart" until then) */
        const int pend = (set.cpu_boost != 0) != (plat_cpu_396() != 0);
        print_switch(56, GLO_ROW, EN_K1, "Off", "On", "");
        print_c(56, GLO_ROW + 18, pend ? "Restart" : "CPU Boost", pend ? P_CYAN : P_SILK);
    }
}
/* GLOBAL KEYS: what the keys play and how the keys and knobs answer: Velocity (K1), Knobs (K2), Local (K3) and Route
 * (K4) */
static void glo_keys_draw(void)
{
    glo_frame("Keys");
    cv_text(10, 42, &FONT_XS, "Velocity: how hard for a loud note. Knobs:", P_SILK);
    cv_text(10, 57, &FONT_XS, "how far they go turned fast. Local: the", P_SILK);
    cv_text(10, 72, &FONT_XS, "keys play the synth. Route: piano to bass.", P_SILK);
    print_knob(34, GLO_ROW, 14, knob_param(EN_K1), EN_K1, 1, "Velocity", 0);
    print_knob(92, GLO_ROW, 14, knob_param(EN_K2), EN_K2, 1, "Knobs", 0);
    print_switch(150, GLO_ROW, EN_K3, "Off", "On", "Local");
    print_knob(208, GLO_ROW, 14, knob_param(EN_K4), EN_K4, 1, "Route", 0);
}
/* GLOBAL DISPLAY: Knob Zoom (PRESET), Hints (K1, on K3) and the pop-ups' time (K2, on K4: the controls' labels as a
 * page opens, a button's hint, a knob's value and hint after it turns), with what each does */
static void glo_disp_draw(void)
{
    const uint32_t lit = knob_lit(EN_K2);
    glo_frame("Display");
    cv_text(10, 42, &FONT_XS, "Pop-ups: the controls' labels as a page opens,", P_SILK);   /* (as wide as the bar) */
    cv_text(10, 57, &FONT_XS, "a knob's value as it turns. Hints add a few", P_SILK);
    cv_text(10, 72, &FONT_XS, "words on what it does.", P_SILK);
    info(10, 50, 88, "Version", VERSION_TEXT, P_CYAN);
    print_switch(34, GLO_ROW, EN_PRESET, "", "", "Knob Zoom");   /* (PRESET's, at the left as it is; its names further
                                                                 * apart: Auto is wide) */
    cv_text(34 - 24, GLO_ROW - 20, &FONT_T, "Auto", set.zoom_off ? P_DIM : P_SILK);
    cv_text(34 + 24 - text_w(&FONT_T, "Off"), GLO_ROW - 20, &FONT_T, "Off", set.zoom_off ? P_SILK : P_DIM);
    print_switch(150, GLO_ROW, EN_K1, "Off", "On", "Hints");   /* (K3's and K4's columns) */
    bs2_knob(208, GLO_ROW, 14, (int32_t)pop_d(), NPOP - 1, lit ? KF_LIT : 0u);
    tag(208, GLO_ROW, EN_K2);
    print_c(208, GLO_ROW + 18, "Pop-ups", P_SILK);
}
/* GLOBAL MOTION: the motion recorder's mods, on a plate (the Bass Station II has none): FOR (SELECT), LANES (ALGO) and
 * CLEAR (PRESET) on tape along the top; the loop's bars under them, each one's moves (FOR's) as a level, the bar playing
 * lit, the bars past the loop's end dark; along the bottom MEMORY, a ladder of five LEDs (the moves' room used, the top one
 * red), then LENGTH, SPEED and SMOOTH */
static void glo_motion_draw(void)
{
    static const int16_t CX[3] = {40, 120, 196};
    const uint32_t bars = mo.len ? mo.len / MO_BAR : mo.rec && mo.go ? mo_bar() : 0u,
                   per = bars > MO_CELLS ? (bars + MO_CELLS - 1u) / MO_CELLS : 1u,   /* (a cell's bars) */
                   now = (mo.len || mo.rec) && mo_run ? (mo_bar() - 1u) / per : MO_CELLS;
    uint8_t cnt[MO_CELLS] = {0};
    uint32_t i;
    char t[16];
    plate("GLOBAL");
    dymo(120, 26, "MOTION MODS", RGB(235, 235, 235));
    for (i = 0; i < 3u; i++) {
        t[0] = 0;
        if (i == 2u)
            text_cat(t, "CLEAR");
        else
            knob_text(EN_SELECT + i, t);
        dymo(CX[i], 42, t, knob_lit(EN_SELECT + i) ? P_CYAN : RGB(235, 235, 235));
        tag(CX[i], 48, EN_SELECT + i);
    }
    for (i = 0; i < mo.n; i++) {             /* (FOR's moves, by bar) */
        const uint32_t b = mo_ev[i].t / MO_BAR / per;
        if ((!mom.mfor || MO_INST(mo_ev[i].tgt) == mom.mfor - 1u) && b < MO_CELLS && cnt[b] < 255u)
            cnt[b]++;
    }
    for (i = 0; i < MO_CELLS; i++) {
        const int32_t x = 24 + 12 * (int32_t)i, h = !cnt[i] ? 0 : cnt[i] >= 44u ? 14 : 3 + cnt[i] / 4;   /* (one move: seen) */
        cv_rect(x, 58, 11, 16, i * per < bars ? RGB(16, 16, 20) : grey(120));
        if (i * per < bars && h)
            cv_rect(x + 2, 73 - h, 7, h, i == now ? P_SILK : P_CYAN);
        if (i == now)
            cv_rect(x, 74, 11, 2, mo.rec ? RGB(230, 40, 40) : P_CYAN);
    }
    {                                        /* MEMORY: a segment each fifth, lit from the bottom (one move: the first) */
        const uint32_t on = mo.n ? 1u + (mo.n - 1u) * 5u / MO_N : 0u;
        for (i = 0; i < 5u; i++)
            cv_rect(31, 103 - 5 * (int32_t)i, 13, 3, i >= on ? grey(110) : i == 4u ? RGB(230, 40, 40) : P_CYAN);
        dymo(37, 108, "MEMORY", RGB(235, 235, 235));
        int_text((int32_t)(mo.n * 100u / MO_N), t);
        text_cat(t, "%");
        print_c(37, 124, t, grey(36));
    }
    for (i = 0; i < 3u; i++) {
        const param_t *q = knob_param(EN_K1 + i);
        const int32_t cx = 10 + 220 * (2 * (int32_t)i + 3) / 8;
        t[0] = 0;
        knob_text(EN_K1 + i, t);
        mod_knob(cx, 113, 13, param_get(q, &mom) - q->lo, q->hi - q->lo, 0u, EN_K1 + i, q->name, t);
    }
}
/* GLOBAL DUMP: the patch on the display; SEL sends it, FX all 128, as the Bass Station II's SysEx (two buttons, as
 * the FM-1's are: FX at the left, SEL at the right) */
static void glo_dump_draw(void)
{
    char t[4];
    slot_disp(t);
    glo_frame("BS2 SysEx Dump");
    seg_display(8, 40, t, 3);
    print_c(50, 90, "Patch", P_SILK);
    cv_text(118, 44, &FONT_T, "Bass Station II", P_SILK);
    cv_text(118, 54, &FONT_T, "patch dumps, over USB", P_SILK);
    cv_text(118, 70, &FONT_T, "GLO settings save", P_DIM);
    cv_text(118, 80, &FONT_T, "themselves", P_DIM);
    panel_button(30, 108, 72, 28, "All 128", 0, 0);
    tag_at(66, 108, "FX", 1);              /* (buttons: on their top edges, their names left showing) */
    tag_at(174, 108, "SEL", 1);
    print_c(66, 139, "FX", P_SILK);
    panel_button(138, 108, 72, 28, "Sound", 0, 0);
    print_c(174, 139, "SEL", P_SILK);
}
/* RND SEED: the slot's seed on an eight-digit display (dashes: empty), its LEDs (Locks: the id holds locks; Playing:
 * it's the synth's patch now), its names (seed_words); the seed playing on the synth at the top right; what the slot is (the synth's patch as it said, when it's the one playing; else
 * its locks); the slot (PRESET), Save (SAVE: the patch playing into the slot), Send (FX: the slot's to the synth, its
 * locks first) and Ask (SEL: the synth's state asked again) */
static void lock_line(const rlock_t *l, int eng, char *t)   /* its type, root, scale held ("-": free); or engines */
{
    uint32_t i;
    t[0] = 0;
    if (eng) {
        for (i = 0; i < 4u; i++) {
            text_cat(t, i ? "  " : "");
            text_cat(t, l->eng[i] >= 0 ? RND_ENG_S[l->eng[i]] : "-");
        }
        return;
    }
    text_cat(t, l->type >= 0 ? RND_TYPE[l->type] : "ANY TYPE");
    text_cat(t, "  ");
    text_cat(t, l->root >= 0 ? RND_ROOT[l->root] : "ANY ROOT");
    text_cat(t, "  ");
    text_cat(t, l->scale >= 0 ? RND_SCALE[l->scale] : "ANY SCALE");
}
static void rnd_seed_draw(void)
{
    char s[64], v[8], *w;
    uint32_t i;
    const uint32_t seed = seeds.seed[rnd_slot], code = seeds.code[rnd_slot];
    const int live = seed != RND_EMPTY && seed == rnd.seed && code == rnd.code;
    const rlock_t l = lock_get(code);
    seed_text(seed, s);
    if (seed == RND_EMPTY)
        memcpy(s, "--------", 8);
    rnd_frame_draw("Seed");
    seg_display(4, 40, s, 8);
    led(219, 50, seed != RND_EMPTY && code != 0u);
    print_c(219, 58, "Locks", P_SILK);
    led(219, 76, live);
    print_c(219, 84, "Playing", P_SILK);
    if (seed == RND_EMPTY) {
        print_c(120, 100, "Empty: SAVE keeps", P_DIM);
        print_c(120, 115, "the patch playing", P_DIM);
    } else {                                 /* the seed's three words, under them the locks' */
        seed_words(seed, code, s);
        for (w = s, i = 0; *w; w++)
            if (*w == ' ' && ++i == 3u) {
                *w++ = 0;
                break;
            }
        print_c(120, 98, s, P_SILK);
        print_c(120, 113, w, P_SILK);
    }
    if (live && rnd.type < 3u && rnd.root < 12u && rnd.scale < NRSCALE) {   /* the patch as the synth said */
        s[0] = 0;
        text_cat(s, RND_TYPE[rnd.type]);
        text_cat(s, "  ");
        text_cat(s, RND_ROOT[rnd.root]);
        text_cat(s, " ");
        text_cat(s, RND_SCALE[rnd.scale]);
        text_cat(s, "  ");
        int_text(rnd.bpm, v);
        text_cat(s, v);
        text_cat(s, " BPM");
        print_c(120, 133, s, P_SILK);
        s[0] = 0;
        for (i = 0; i < rnd.ntr; i++) {
            text_cat(s, i ? "  " : "");
            text_cat(s, rnd.eng[i] < NENG ? RND_ENG_S[rnd.eng[i]] : "?");
        }
        print_c(120, 148, s, P_CYAN);
    } else if (seed != RND_EMPTY) {          /* another: what it holds */
        lock_line(&l, 0, s);
        print_c(120, 133, code ? s : "Nothing locked", P_SILK);
        if (code) {
            lock_line(&l, 1, s);
            print_c(120, 148, s, P_CYAN);
        }
    }
    bs2_knob(28, 178, 13, rnd_slot, NSEEDS - 1, knob_lit(EN_PRESET) ? KF_LIT : 0u);
    tag(28, 178, EN_PRESET);
    tag_at(85, 166, "SAVE", 1);
    tag_at(145, 166, "FX", 1);
    tag_at(205, 166, "SEL", 1);
    seed_slot_text(s);
    print_c(28, 195, s, P_SILK);
    panel_button(58, 166, 54, 26, "Save", 0, 0);
    print_c(85, 195, "SAVE", P_SILK);
    panel_button(118, 166, 54, 26, "Send", 0, 0);
    print_c(145, 195, "FX", P_SILK);
    panel_button(178, 166, 54, 26, "Ask", 0, 0);
    print_c(205, 195, "SEL", P_SILK);
}
/* RND PATCH: what the synth holds across new patches, grouped as the Bass Station II groups its panel: PATCH (the
 * Type and Tracks switches, SELECT and ALGO, the LED under the place set; RND: the synth picks) and KEY (Root, Octave,
 * Scale: K1-K3). By each group's name, in cyan, what the synth plays now; SEL lets every lock go */
static void rnd_switch(int32_t cx, int32_t y, uint32_t k, uint32_t n, int32_t pos, const char *const *names,
                       int32_t gap)
{
    uint32_t i;
    int32_t x0 = cx - gap * (int32_t)(n - 1u) / 2;
    slide_h(cx - (9 * (int32_t)n + 15) / 2, y, (int32_t)n, pos, knob_lit(k) ? KF_LIT : 0u);
    tag_v(cx, y + 9, k, names[pos]);
    for (i = 0; i < n; i++) {
        led(x0 + gap * (int32_t)i, y + 27, (int32_t)i == pos);
        print_c(x0 + gap * (int32_t)i, y + 34, names[i], P_SILK);
    }
}
static void rnd_knob(int32_t cx, int32_t cy, uint32_t k, int32_t v, int32_t span, const char *name, const char *val,
                     int dim)   /* its name under it, what it holds under that (cyan while it turns) */
{
    const int lit = knob_lit(k) && !dim;
    bs2_knob(cx, cy, 15, v, span, (lit ? KF_LIT : 0u) | (dim ? KF_DIM : 0u));
    tag_v(cx, cy, k, val);
    print_c(cx, cy + 19, name, dim ? P_DIM : P_SILK);
    print_c(cx, cy + 33, val, P_DIM);
}
static void rnd_patch_draw(void)
{
    static const char *const TY[4] = {"RND", "SEQ", "DRN", "JNG"};
    static const char *const TR[5] = {"RND", "1", "2", "3", "4"};
    const rlock_t l = lock_get(rnd.code);
    char t[24], v[8];
    rnd_frame_draw("Patch Locks");
    cv_rect(114, 36, 3, pan_h - 41, P_BAR);   /* PATCH | KEY */
    cv_text(8, 40, &FONT_XS, "Type", P_SILK);
    if (rnd.type < 3u)
        cv_text(110 - text_w(&FONT_XS, RND_TYPE[rnd.type]), 40, &FONT_XS, RND_TYPE[rnd.type], P_CYAN);
    rnd_switch(57, 60, EN_SELECT, 4, l.type + 1, TY, 26);
    cv_text(8, 122, &FONT_XS, "Tracks", P_SILK);
    if (rnd.ntr) {
        int_text(rnd.ntr, t);
        text_cat(t, " PLAYING");
        cv_text(110 - text_w(&FONT_XS, t), 122, &FONT_XS, t, P_CYAN);
    }
    rnd_switch(57, 142, EN_ALGO, 5, l.tracks < 0 ? 0 : l.tracks, TR, 21);
    cv_text(124, 40, &FONT_XS, "Key", P_SILK);
    if (rnd.root < 12u && rnd.scale < NRSCALE) {   /* what the synth plays: its own line */
        t[0] = 0;
        text_cat(t, RND_ROOT[rnd.root]);
        text_cat(t, " ");
        text_cat(t, RND_SCALE[rnd.scale]);
        print_c(176, 56, t, P_CYAN);
    }
    rnd_knob(148, 94, EN_K1, l.root + 1, 12, "Root", l.root < 0 ? "RANDOM" : RND_ROOT[l.root], 0);
    int_text(l.oct, v);
    rnd_knob(208, 94, EN_K2, l.oct + 3, 6, "Octave", l.root < 0 ? "-" : v, l.root < 0);
    rnd_knob(148, 160, EN_K3, l.scale + 1, NRSCALE, "Scale", l.scale < 0 ? "RANDOM" : RND_SCALE[l.scale], 0);
    panel_button(180, 148, 54, 26, "All RND", 0, 0);
    tag_at(207, 148, "SEL", 1);
    print_c(207, 178, "SEL", P_SILK);
}
/* RND TRACKS: the synth's four tracks as a mixer: Row Select at the left (PRESET: Engine, Level, Reverb: what K1-K4
 * set, as Env Select picks the ENVELOPES' faders), a strip a track (K1-K4): its number and the engine it plays (cyan;
 * dim: not playing), its engine held (RND: the synth picks), its level fader and its reverb knob; the rows K1-K4
 * don't set dim */
static void rnd_tracks_draw(void)
{
    static const char *const ROW[NRR] = {"Engine", "Level", "Reverb"};
    static const int32_t RY[NRR] = {73, 129, 188};   /* (Level: the faders' middle) */
    const rlock_t l = lock_get(rnd.code);
    uint32_t i;
    char v[16];
    rnd_frame_draw("Tracks");
    print_c(33, 40, "Row", P_SILK);
    print_c(33, 54, "Select", P_SILK);
    for (i = 0; i < NRR; i++)                /* each row's name beside it: the engines, the faders, the knobs */
        cv_text(62 - text_w(&FONT_XS, ROW[i]), RY[i], &FONT_XS, ROW[i], i == rnd_row ? P_SILK : P_DIM);
    slide_v(6, 100, NRR, rnd_row, knob_lit(EN_PRESET) ? KF_LIT : 0u);
    tag_sv(6, 100, NRR, EN_PRESET);
    cv_rect(66, 36, 3, pan_h - 41, P_BAR);   /* Row Select | the tracks */
    for (i = 0; i < 4u; i++) {
        const int32_t cx = 92 + 40 * (int32_t)i;
        const int on = i < rnd.ntr;
        const uint32_t lit = knob_lit(EN_K1 + i) ? KF_LIT : 0u;
        const char n[2] = {(char)('1' + i), 0};
        print_c(cx, 38, n, on ? P_SILK : P_DIM);
        print_c(cx, 54, on && rnd.eng[i] < NENG ? RND_ENG_S[rnd.eng[i]] : "-", on ? P_CYAN : P_DIM);
        cv_rect(cx - 19, 72, 38, 17, P_KSHADOW);   /* the engine held, on a black window */
        print_c(cx, 73, l.eng[i] < 0 ? "RND" : RND_ENG_S[l.eng[i]],
                rnd_row != RR_ENG ? P_DIM : P_SILK);
        fader(cx, 96, 80, rnd.vol[i] > 127u ? 64 : rnd.vol[i], 127, rnd_row == RR_LEVEL ? lit : KF_DIM);
        bs2_knob(cx, 195, 11, rnd.rev[i] > 127u ? 64 : rnd.rev[i], 127, rnd_row == RR_REVERB ? lit : KF_DIM);
        if (rnd_row == RR_LEVEL)                 /* (on the row they set, its value) */
            level_text(rnd.vol[i] > 127u ? 64u : rnd.vol[i], v);
        else if (rnd_row == RR_REVERB)
            reverb_text(i, rnd.rev[i] > 127u ? 64u : rnd.rev[i], v);
        tag_v(cx, rnd_row == RR_ENG ? 80 : rnd_row == RR_LEVEL ? 136 : 195, EN_K1 + i,
              rnd_row == RR_ENG ? (l.eng[i] < 0 ? "RANDOM" : RND_ENG_S[l.eng[i]]) : v);
    }
}
/* the ARPEGGIATOR (the Bass Station II's): Tempo (its LED on the beat) and Rhythm, the Note Mode knob with its modes
 * round it, Octaves (Arp Octaves, or the sequence: Seq); the On/Legato and Latch/Rest buttons (PRESET, ALGO), their
 * LEDs lit while the arp is on, latched */
static void arp_draw(void)
{
    static const char *const MODES[NARPM] = {"Up", "Dn", "UpDn 1", "UpDn 2", "Played", "Random", "Play", "Record"};
    const int run = eng.src == SRC_ARP || eng.src == SRC_SEQ;
    uint32_t i;
    int32_t x, y;
    panel_head("ARPEGGIATOR");
    if (ext_clock()) {                       /* TEMPO at MIDI clock's (the patch's until it is measured) */
        bs2_knob(30, 50, 16, clamp(arp_tempo() ? arp_tempo() : (int32_t)patch.tempo, 40, 240) - 40, 200,
                 knob_lit(EN_K1) ? KF_LIT : 0u);
        tag(30, 50, EN_K1);
        print_c(30, 79, "MIDI clock", P_SILK);
    } else
        print_knob(30, 50, 16, CCP(PG_ARP, EN_K1), EN_K1, 1, "", "Tempo");   /* (its name under its range) */
    cv_text(7, 70, &FONT_T, "40", P_SILK);   /* (clear of the panel's edge) */
    cv_text(46, 70, &FONT_T, "240", P_SILK);
    led(53, 34, run && eng.rpos % 4u == 0u);   /* (the tempo's LED: each quarter, playing) */
    print_knob(92, 50, 16, CCP(PG_ARP, EN_K2), EN_K2, 1, "", "Rhythm");
    cv_text(68, 70, &FONT_T, "1", P_SILK);
    cv_text(111, 70, &FONT_T, "32", P_SILK);
    print_knob(170, 52, 16, CCP(PG_ARP, EN_K3), EN_K3, 1, "", 0);   /* the Note Mode, its modes round it */
    for (i = 0; i < NARPM; i++) {            /* (the left's ending at the knob, the right's starting there) */
        pt_at(170, 52, 26, ((float)i / (float)(NARPM - 1u) - 0.5f) * (FM_PI * 5.0f / 3.0f), &x, &y);
        cv_text(i < NARPM / 2u ? x - text_w(&FONT_T, MODES[i]) : x, y - 6, &FONT_T, MODES[i],
                i == patch.arp_mode ? P_SILK : P_DIM);
    }
    {                                        /* Octaves, a switch: 1..4 at 7:30, 9, 10:30 and 12 o'clock, its left */
        const param_t *q = knob_param(EN_K4);   /* (Arp Octaves, or Seq) */
        uint32_t v = (uint32_t)(param_get(q, &patch) - q->lo), lit = knob_lit(EN_K4);
        knob_at(172, 120, 12, ((float)v / 3.0f - 1.0f) * (FM_PI * 3.0f / 4.0f), KF_NODOTS | (lit ? KF_LIT : 0u));
        tag(172, 120, EN_K4);
        for (i = 0; i < 4u; i++) {
            char d[2] = {(char)('1' + i), 0};
            pt_at(172, 120, 21, ((float)i / 3.0f - 1.0f) * (FM_PI * 3.0f / 4.0f), &x, &y);
            print_c(x, y - 5, d, lit && i == v ? P_CYAN : P_SILK);
        }
    }
    cv_text(196, 102, &FONT_T, "Arp", patch.arp_mode < ARP_PLAY ? P_SILK : P_DIM);
    cv_text(196, 113, &FONT_T, "Octaves", patch.arp_mode < ARP_PLAY ? P_SILK : P_DIM);
    cv_text(196, 125, &FONT_T, "Seq", patch.arp_mode >= ARP_PLAY ? P_SILK : P_DIM);
    led(12, 113, patch.arp_on);              /* On / Legato (PRESET), Latch / Rest (ALGO): their LEDs lit, as on the panel */
    panel_button(22, 103, 40, 20, "On", 0, knob_lit(EN_PRESET));
    print_c(42, 127, "Legato", P_SILK);
    panel_button(72, 103, 40, 20, "Latch", 0, knob_lit(EN_ALGO));
    tag(42, 103, EN_PRESET);
    tag(92, 103, EN_ALGO);
    led(122, 113, patch.latch);
    print_c(92, 127, "Rest", P_SILK);
}
/* the sequencer (SEQ): a mod, its plate a 32-step display: the arp's rhythm over it (its 32 16ths: a note lit, held on
 * a dash, a rest dark; where it is white), the sequence under (each step its note's height, the sequence's lowest to
 * its highest; legato joined to the next; past its length dark; playing white, the cursor marked cyan); the sequence,
 * its length and the cursor on top, the step's note, legato, the gate and the rhythm under */
static void seq_draw(void)
{
    const char *r = RHYTHM[patch.rhythm - 1u];
    uint32_t i, c = cursor(), len = patch.sq.len;
    uint32_t rnow = eng.src == SRC_ARP || eng.src == SRC_SEQ ? eng.rpos % RHY_STEPS : RHY_STEPS;
    uint32_t snow = eng.src == SRC_SEQ ? eng.scur : NSTEPS;
    int32_t lo = 127, hi = 0;
    char t[16], v[12];
    plate("SEQUENCER");
    for (i = 0; i < 3u; i++) {               /* on top: SEQ n (SELECT), LENGTH (ALGO), STEP (PRESET) */
        static const char *const N[3] = {"SEQ ", "LEN ", "STEP "};
        t[0] = 0;
        text_cat(t, N[i]);
        knob_text(EN_SELECT + i, v);
        text_cat(t, v);
        dymo(66 + 54 * (int32_t)i, 27, t, knob_lit(EN_SELECT + i) ? P_CYAN : RGB(235, 235, 235));
        tag(66 + 54 * (int32_t)i, 33, EN_SELECT + i);
    }
    cv_rect(16, 44, 208, 62, RGB(6, 4, 6));  /* the display: dark, an LED's red */
    for (i = 0; i < len; i++)
        if (patch.sq.step[i] != SEQ_REST) {
            lo = patch.sq.step[i] < lo ? patch.sq.step[i] : lo;
            hi = patch.sq.step[i] > hi ? patch.sq.step[i] : hi;
        }
    for (i = 0; i < 32u; i++) {
        int32_t x = 24 + 6 * (int32_t)i, h, s = patch.sq.step[i];
        uint16_t on = RGB(252, 78, 112), dim = RGB(110, 30, 45), off = RGB(40, 18, 24);
        if (i == rnow)                       /* the rhythm: a note, a held one, a rest */
            cv_rect(x, 48, 5, 4, P_SILK);
        else if (r[i] == 'x')
            cv_rect(x, 48, 5, 4, on);
        else if (r[i] == '-')
            cv_rect(x - 1, 49, 7, 2, dim);
        else
            cv_rect(x + 2, 50, 1, 1, off);
        if (i >= len) {                      /* the step: past the length, a rest, a note */
            cv_rect(x, 99, 5, 1, off);
            continue;
        }
        if (s == SEQ_REST) {
            cv_rect(x + 1, 98, 3, 2, i == snow ? P_SILK : dim);
        } else {
            h = 4 + (hi > lo ? (s - lo) * 38 / (hi - lo) : 19);
            cv_rect(x, 100 - h, 5, h, i == snow ? P_SILK : on);
            if (seq_leg(&patch.sq, i) && i + 1u < len)
                cv_rect(x + 5, 100 - h, 1, 2, i == snow ? P_SILK : on);
        }
        if (i == c)
            cv_rect(x, 102, 5, 2, P_CYAN);
    }
    for (i = 0; i < 4u; i++) {               /* under: NOTE (K1), LEGATO (K2), GATE (K3), RHYTHM (K4) */
        static const char *const N[4] = {"", "LEG ", "GATE ", "RHY "};
        t[0] = 0;
        text_cat(t, N[i]);
        knob_text(EN_K1 + i, v);
        text_cat(t, v);
        dymo(41 + 52 * (int32_t)i, 113, t, knob_lit(EN_K1 + i) ? P_CYAN : RGB(235, 235, 235));
        tag(41 + 52 * (int32_t)i, 133, EN_K1 + i);   /* (under its tape: its value left showing) */
    }
}
/* an oscillator's waves as printed over its LEDs, 8 x 7 from x, y: WAVE_* */
static void osc_wave_icon(int32_t x, int32_t y, uint32_t w, uint16_t c)
{
    int32_t i, hi = w == WAVE_PULSE ? 2 : 4;
    switch (w) {
    case WAVE_SINE:
        for (i = 1; i <= 8; i++)
            cv_line(x + i - 1, y + 3 - round_px(3.0f * fm_sinf((float)(i - 1) * (FM_TWO_PI / 8.0f))), x + i,
                    y + 3 - round_px(3.0f * fm_sinf((float)i * (FM_TWO_PI / 8.0f))), c);
        return;
    case WAVE_TRI:
        cv_line(x, y + 6, x + 4, y, c);
        cv_line(x + 4, y, x + 8, y + 6, c);
        return;
    case WAVE_SAW:
        cv_line(x, y + 6, x + 7, y, c);
        cv_rect(x + 7, y, 1, 7, c);
        return;
    default:                                 /* the square, the pulse narrower */
        cv_rect(x, y, 1, 7, c);
        cv_rect(x, y, hi, 1, c);
        cv_rect(x + hi - 1, y, 1, 7, c);
        cv_rect(x + hi - 1, y + 6, 9 - hi, 1, c);
        cv_rect(x + 8, y, 1, 7, c);
    }
}
/* the OSCILLATORS (the Bass Station II's, without the sub osc: SUB OSC + MIXER's): five knobs (Coarse, Fine, the pitch's Mod
 * Env and LFO 1 depths, Pulse Width), the Range and the Waveform with their LEDs, Osc Select (SEL), Sync 1-2, the pulse
 * width's switch. Two views: PG_OSC the pitch's (the width dim), PG_MIX the width's (the rest dim) */
static void osc_draw(void)
{
    static const char *const L1[5] = {"Coarse", "Fine", "Mod Env", "LFO 1", "Pulse"}, *const L2[5] = {0, 0, "depth", "depth", "Width"};
    static const char *const FT[NRANGE] = {"16'", "8'", "4'", "2'"};
    const int pw = ui.page == PG_MIX;
    const param_t *q[5];
    const param_t *op = ui.osc_sel ? OSC2_P : PARAMS[PG_OSC], *pwq = &PW_P[ui.osc_sel][ui.pw_src];
    uint32_t i, range = (uint32_t)param_get(&op[EN_SELECT], &patch), wave = (uint32_t)param_get(&op[EN_ALGO], &patch);
    uint16_t on = pw ? P_DIM : P_SILK, wo = pw ? P_SILK : P_DIM;   /* the pitch's print, the width's */
    panel_head("OSCILLATORS");
    q[0] = &op[EN_K1], q[1] = &op[EN_K2], q[2] = &op[EN_K3], q[3] = &op[EN_K4], q[4] = pwq;
    for (i = 0; i < 5u; i++) {               /* the knobs: K1 to K4 (the pitch's view), the width's K4 */
        int32_t cx = 29 + 46 * (int32_t)i, v = param_get(q[i], &patch);
        uint32_t k = i < 4u ? EN_K1 + i : EN_K4, mine = (i == 4u) == pw, lit = mine && knob_lit(k);
        bs2_knob(cx, 38, 16, v - q[i]->lo, q[i]->hi - q[i]->lo,
                 (lit ? KF_LIT : 0u) | (q[i]->lo < 0 ? KF_BIP : 0u) | (mine ? 0u : KF_DIM));
        if (mine)
            tag(cx, 38, k);
        print_c(cx, 56, L1[i], mine ? P_SILK : P_DIM);
        if (L2[i])
            print_c(cx, 65, L2[i], mine ? P_SILK : P_DIM);
    }
    cv_rect(100, 79, 1, 6, on);              /* Pitch: Mod Env and LFO 1 depth's bracket */
    cv_rect(188, 79, 1, 6, on);
    cv_rect(100, 84, 89, 1, on);
    cv_rect(144 - text_w(&FONT_T, "Pitch") / 2 - 3, 79, text_w(&FONT_T, "Pitch") + 6, 10, grey(25));
    print_c(144, 77, "Pitch", on);
    cv_text(6, 101, &FONT_T, "Range", on);   /* Range (SELECT, on ALGO: ENC_MAP): the footage's LEDs */
    for (i = 0; i < NRANGE; i++) {
        print_c(60 + 16 * (int32_t)i, 89, FT[i], on);
        led(60 + 16 * (int32_t)i, 107, range == i);
    }
    cv_text(6, 129, &FONT_T, "Waveform", on);   /* Waveform (ALGO) */
    for (i = 0; i < NWAVES; i++) {
        osc_wave_icon(56 + 14 * (int32_t)i, 120, WAVE_SHOWN[i], on);
        led(60 + 14 * (int32_t)i, 137, wave == WAVE_SHOWN[i]);
    }
    print_c(141, 90, "Osc Select", P_SILK);  /* Osc Select (osc_sel_k): both views */
    cv_text(116, 106, &FONT_T, "1", P_SILK);
    slide_h(124, 102, 2, ui.osc_sel, knob_lit(osc_sel_k()) ? KF_LIT : 0u);
    cv_text(161, 106, &FONT_T, "2", P_SILK);
    print_c(141, 124, "Sync 1-2", wo);       /* Sync 1-2 (the width's view: its SELECT) */
    led(134, 143, patch.sync);
    cv_text(143, 137, &FONT_T, "On", wo);
    if (pw && knob_lit(EN_SELECT))
        disc(134, 143, 1, P_CYAN);
    cv_text(174, 90, &FONT_T, "Mod Env", wo);   /* the width's switch (PRESET): Mod Env, Manual, LFO 2 */
    cv_rect(211, 91, 1, 9, wo);
    cv_text(236 - text_w(&FONT_T, "LFO 2"), 90, &FONT_T, "LFO 2", wo);
    slide_h(184, 104, NPW, PW_POS[ui.pw_src], (pw && knob_lit(EN_PRESET) ? KF_LIT : 0u) | (pw ? 0u : KF_DIM));
    print_c(205, 125, "Manual", wo);
    tag_sh(124, 102, 2, osc_sel_k());
    if (pw) {
        tag_sh(184, 104, NPW, EN_PRESET);
        tag(134, 143, EN_SELECT);            /* (Sync's LED) */
    } else {
        tag(84, 107, EN_SELECT);             /* Range's LEDs, Waveform's */
        tag(88, 137, EN_ALGO);
    }
}

/* ycol's first w columns as a line from x, y (row 0 its top), filled under to row h - 1 when fill is not 0 */
static void trace(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c, uint16_t fill)
{
    int32_t i;
    if (fill)
        for (i = 0; i < w; i++)
            cv_rect(x + i, y + ycol[i], 1, h - ycol[i], fill);
    for (i = 1; i < w; i++)
        cv_line(x + i - 1, y + ycol[i - 1], x + i, y + ycol[i], c);
}
static void level_col(int32_t i, float v, int32_t h)   /* -1..1 to the column's row */
{
    ycol[i] = (uint8_t)((1.0f - fm_clampf(v, -1.0f, 1.0f)) * 0.5f * (float)(h - 1) + 0.5f);
}
/* HOME's scope, between the name and the panel: the synth's output (scope_buf), two of its periods (oscillator 1's,
 * the sub's when it's in the mix: an octave or two under) from its steepest rising zero crossing, so a held note stands
 * still; scaled to its own level (a quiet sound as big), its trace with a
 * dim glow under it; a flat line in silence */
enum { SC_X = 4, SC_Y = 59, SC_W = 232, SC_H = 29 };   /* (clear of the display's edge, over the panel's) */
static int scope_live(void) { return voice.amp.stage != ENV_IDLE; }
static void scope_paint(void)
{
    static float gain = 1.0f;
    const uint32_t w = scope_w, M = SCOPE_N - 1u;
    const float inc = scope_inc;
    uint32_t i, j, span, per, start, best = 0;
    int32_t pk = 0, sl = 0;
    cv_rect(SC_X, SC_Y + SC_H / 2, SC_W, 1, grey(40));   /* (its middle) */
    if (!scope_live() || inc <= 0.0f) {
        cv_rect(SC_X, SC_Y + SC_H / 2, SC_W, 1, P_CDIM);
        return;
    }
    per = (uint32_t)clamp((int32_t)(0.25f / inc * (patch.lvl_sub ? patch.sub_oct == 2u ? 4.0f : 2.0f : 1.0f)), 24, 300);
    span = 2u * per;                         /* (at a quarter of the rate) */
    start = w - span - 64u;                  /* (the block the audio writes, behind it) */
    for (i = 0; i < per; i++) {              /* (a period back: the rising crossing that rises fastest) */
        j = start - i;
        if (scope_buf[(j - 1u) & M] < 0 && scope_buf[j & M] >= 0
            && scope_buf[(j + 2u) & M] - scope_buf[(j - 2u) & M] > sl)
            sl = scope_buf[(j + 2u) & M] - scope_buf[(j - 2u) & M], best = i;
    }
    start -= best;
    for (i = 0; i < SC_W; i++) {
        int32_t v = scope_buf[(start + i * span / SC_W) & M];
        pk = v > pk ? v : -v > pk ? -v : pk;
    }
    gain += ((pk > 6 ? 0.9f * 127.0f / (float)pk : 0.9f * 127.0f / 6.0f) - gain) * 0.3f;
    for (i = 0; i < SC_W; i++)
        level_col((int32_t)i, (float)scope_buf[(start + i * span / SC_W) & M] * gain * (1.0f / 127.0f), SC_H);
    trace(SC_X, SC_Y + 1, SC_W, SC_H, P_CDIM, 0);
    trace(SC_X, SC_Y, SC_W, SC_H, P_CYAN, 0);
}
static void scope_frame(void)                /* the scope alone, over HOME as it's drawn */
{
    cv_begin(240, SC_H + 1, P_BG);
    cv_oy = -SC_Y;
    scope_paint();
    cv_blit(0, 20 + SC_Y);
}
/* the audio's load on the GLO pages' bar (glo_frame), for testing: "CPU 34/41", now (the most of the last quarter second) and
 * the most of the last 5 s, then "!n" after any dropout since boot (the audio missed its deadline: a click) */
#define CPU_NOW_MS 250u
#define CPU_PEAK_MS 5000u
static uint32_t cpu_now, cpu_peak, cpu2_now, cpu2_peak;   /* the first core's, the second's (the RMI's block) */
static void cpu_win(uint32_t c, uint32_t now, uint32_t *win, uint32_t *at, uint32_t *peak_at, uint32_t *n, uint32_t *pk)
{
    *win = c > *win ? c : *win;
    if (now - *at >= CPU_NOW_MS) {
        *n = *win;
        *win = 0;
        *at = now;
        if (*n >= *pk || now - *peak_at >= CPU_PEAK_MS) {
            *pk = *n;
            *peak_at = now;
        }
    }
}
static int cpu_meter(uint32_t now)           /* a frame: 1 when the numbers shown changed */
{
    static uint32_t win, win_at, peak_at, win2, win2_at, peak2_at, shown, shown2;
    uint32_t was = cpu_now | cpu_peak << 8 | (xruns_shown() & 0xFFFFu) << 16,
             was2 = cpu2_now | cpu2_peak << 8 | (ovl_trims & 0xFFFFu) << 16;
    cpu_win(plat_cpu_pct(), now, &win, &win_at, &peak_at, &cpu_now, &cpu_peak);
    cpu_win((cpu2_q12 * 100u + 2048u) >> 12, now, &win2, &win2_at, &peak2_at, &cpu2_now, &cpu2_peak);
    if (was == shown && was2 == shown2)
        return 0;
    shown = was;
    shown2 = was2;
    return 1;
}
static void cpu_text(char *t)                /* "CPU0 34/41", "C0 34/41 !2": the first core (a count shown, on either
                                              * core's, both short: the line clear of the page's title) */
{
    char n[12];
    t[0] = 0;
    text_cat(t, xruns_shown() || ovl_trims ? "C0 " : "CPU0 ");
    int_text((int32_t)cpu_now, n);
    text_cat(t, n);
    text_cat(t, "/");
    int_text((int32_t)cpu_peak, n);
    text_cat(t, n);
    if (xruns_shown()) {
        text_cat(t, " !");
        int_text((int32_t)(xruns_shown() > 999u ? 999u : xruns_shown()), n);
        text_cat(t, n);
    }
}
static void cpu2_text(char *t)               /* "CPU1 30/32", "CPU1 30/32 ~4" (the guard's trims), "CPU1 OFF" (one
                                              * core): the second core */
{
    char n[12];
    t[0] = 0;
    text_cat(t, xruns_shown() || ovl_trims ? "C1 " : "CPU1 ");
    if (!plat_cpu2_on()) {
        text_cat(t, "OFF");
        return;
    }
    int_text((int32_t)cpu2_now, n);
    text_cat(t, n);
    text_cat(t, "/");
    int_text((int32_t)cpu2_peak, n);
    text_cat(t, n);
    if (ovl_trims) {                         /* (the overload's guard's trims since the start: "~N") */
        text_cat(t, " ~");
        int_text((int32_t)(ovl_trims > 999u ? 999u : ovl_trims), n);
        text_cat(t, n);
    }
}

/* HOME: the Bass Station II's whole front panel to the footer keys' scale: they are its keys and its wheels (from the
 * wheels' left edge to the keys' right end, 125.4 of bgoonz/bass-station's rem, over the footer's 224 px: 25/14 px a
 * rem), its foot on them; each control where that layout has it (in tenths of its rem: h_*) and as the sound has it.
 * Over it the name and the display, large */
#define HOME_Y 90                            /* the panel's top (its 38 rem down to the keys) */
#define HOME_L 8                             /* the panel's bars' margin, each side alike (63 .. 1293 tenths), as the
                                              * keys' (keys_draw) */
#define HL(r) ((r) * (240 - 2 * HOME_L) / 1230)   /* tenths of a rem: px */
#define HX(r) (HOME_L + HL((r) - 63))
#define HY(r) (HOME_Y + HL(r))
static void h_rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)   /* at least a pixel each way */
{
    cv_rect(HX(x), HY(y), HX(x + w) - HX(x) > 1 ? HX(x + w) - HX(x) : 1, HY(y + h) - HY(y) > 1 ? HY(y + h) - HY(y) : 1, c);
}
static void h_knob(int32_t x, int32_t y, int big, const param_t *q, int32_t v)   /* its dots' top left; v of q's range */
{
    const int32_t c = big ? 45 : 23, r = big ? 7 : 4, cap = big ? 5 : 2, cx = HX(x + c), cy = HY(y + c);
    const float a = ((float)(v - q->lo) / (float)(q->hi - q->lo) - 0.5f) * (FM_PI * 5.0f / 3.0f);
    int32_t i, x0, y0, x1, y1;
    for (i = 0; i < 12; i++)                 /* the dots (a centred one's top brighter), none straight down */
        if (i != 6) {
            pt_at(cx, cy, r + 2, (float)i * (FM_PI / 6.0f), &x0, &y0);
            cv_pset(x0, y0, i == 0 && q->lo < 0 ? P_SILK : grey(120));
        }
    disc(cx + 1, cy + 1, r, P_KSHADOW);
    shade_disc(cx, cy, r, 32, 40);
    shade_disc(cx, cy, cap, 226, 30);
    pt_at(cx, cy, cap, a, &x0, &y0);         /* its line: dark across the cap, white on the skirt */
    pt_at(cx, cy, r, a, &x1, &y1);
    cv_line(cx, cy, x0, y0, P_KSHADOW);
    cv_line(x0, y0, x1, y1, P_SILK);
}
static void h_param(int32_t x, int32_t y, int big, const param_t *q) { h_knob(x, y, big, q, param_get(q, &patch)); }
/* a slide switch of n positions (2: 3.3 rem long, 3: 4.2), bgoonz's top left before its turn; up: turned upright, pos
 * 0 at its top */
static void h_switch(int32_t x, int32_t y, int32_t n, int32_t pos, int up)
{
    const int32_t len = n == 2 ? 33 : 42, w = HL(len), cx = HX(x + len / 2), cy = HY(y + 9), t = 1 + pos * (w - 4) / (n - 1);
    const int32_t ww = up ? 3 : w, hh = up ? w : 3, x0 = cx - ww / 2, y0 = cy - hh / 2;
    cv_rect(x0, y0, ww, hh, grey(170));
    cv_rect(x0 + 1, y0 + 1, ww - 2, hh - 2, P_KSHADOW);
    cv_rect(up ? x0 : x0 + t, up ? y0 + t : y0, up ? 3 : 2, up ? 2 : 3, grey(96));
}
static void h_led(int32_t x, int32_t y, int on)   /* a bulb's top left */
{
    const int32_t cx = HX(x + 3), cy = HY(y + 3);
    if (on)
        cv_rect(cx - 1, cy - 1, 4, 4, RGB(84, 12, 16));
    cv_rect(cx, cy, 2, 2, on ? RGB(232, 40, 52) : P_LEDOFF_R);
}
static void h_button(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t face)
{
    h_rect(x, y, w, h, P_KSHADOW);
    cv_rect(HX(x) + 1, HY(y) + 1, HX(x + w) - HX(x) - 2, HY(y + h) - HY(y) - 2, face);
}
static void h_fader(int32_t x, int32_t y, int32_t v)   /* v 0..127 */
{
    const int32_t cx = HX(x + 20), y0 = HY(y), h = HL(111), cy = y0 + h - 3 - (h - 5) * v / 127;
    int32_t i;
    for (i = 0; i <= 4; i++)                 /* its scale */
        cv_rect(cx - 3, y0 + 2 + (h - 5) * i / 4, 7, 1, grey(90));
    cv_rect(cx - 1, y0, 3, h, grey(30));
    cv_rect(cx, y0, 1, h, P_KSHADOW);
    cv_rect(cx - 2, cy - 1, 5, 4, grey(56));   /* its cap, the line on it */
    cv_rect(cx - 2, cy, 5, 1, P_SILK);
}
static void h_digit_c(int32_t x, int32_t y, char c, uint16_t col)   /* a digit, 3 x 5 */
{
    static const int8_t R[7][4] = {{0, 0, 3, 1}, {2, 0, 1, 3}, {2, 2, 1, 3}, {0, 4, 3, 1},
                                   {0, 2, 1, 3}, {0, 0, 1, 3}, {0, 2, 3, 1}};   /* a..g */
    uint32_t m = seg_mask(c), i;
    for (i = 0; i < 7u; i++)
        if (m >> i & 1u)
            cv_rect(x + R[i][0], y + R[i][1], R[i][2], R[i][3], col);
}
static void h_digit(int32_t x, int32_t y, char c) { h_digit_c(x, y, c, RGB(252, 78, 112)); }   /* the display's */
/* the case's rounded ends: the face going on round them, the light on the shoulder, dark where it turns away (steps of
 * 8: no tint on the 565 panel) */
/* the case as tools/bs_face.py measured bs2.webp (the panel's layout flat, the case not): the face's black; each end
 * cheek (rounded over: a dark rim, the streak where it turns to the light, its joint with the face where the bars
 * start: the margin's 8 px, its shade per pixel from the edge in); the top corners' 9.5 px radius; and, as the photo's
 * white ground outlines it, a lit pixel round its silhouette (the screen's black otherwise swallows it) */
#define BS_FACE grey(28)
static void bs_case(void)
{
    static const uint8_t CHEEK[HOME_L] = {53, 64, 133, 56, 42, 40, 40, 40};
    int32_t y, i;
    for (y = HOME_Y; y < pan_h; y++) {
        const float d = (float)(y - HOME_Y) + 0.5f, r = 9.5f;
        const int32_t in = d < r ? (int32_t)(r - fm_sqrtf(r * r - (r - d) * (r - d)) + 0.5f) : 0;
        cv_rect(in, y, 240 - 2 * in, 1, BS_FACE);
        for (i = in; i < HOME_L; i++) {
            cv_rect(i, y, 1, 1, grey(CHEEK[i]));
            cv_rect(239 - i, y, 1, 1, grey(CHEEK[i]));
        }
        if (y == HOME_Y)                     /* (the top's rim, lit) */
            cv_rect(in, y, 240 - 2 * in, 1, grey(100));
        else {
            const int32_t pin = d - 1.0f < r ? (int32_t)(r - fm_sqrtf(r * r - (r - d + 1.0f) * (r - d + 1.0f)) + 0.5f) : 0;
            const int32_t a = pin < in ? pin : in, w = (pin > in ? pin : in) - a + 1;   /* (the corner's edge: the pixels it steps over) */
            cv_rect(a, y, w, 1, grey(100));
            cv_rect(240 - a - w, y, w, 1, grey(100));
        }
    }
}
static void home_draw(void)
{
    static const int16_t TOP_GAP[3] = {333, 753, 924}, MID_GAP[4] = {333, 402, 693, 1140};
    static const int16_t KT_GAP[7] = {395, 526, 767, 860, 940, 982, 1062};
    static const uint8_t WAVE_LED[NWAVES] = {2, 3, 0, 1, 3};   /* WAVE_*: the LEDs' sine, triangle, saw, square */
    const param_t *osc = ui.osc_sel ? OSC2_P : PARAMS[PG_OSC], *env = ui.env_sel == 1u ? MENV_P : PARAMS[PG_AENV];
    const uint32_t f = patch.filter, acid = f == FLT_ACID, trig = patch.env_trig[ui.env_sel == 1u];
    const int dir = org_dir();
    char d[4];
    int32_t i;
    /* the name, the display (as the MASTER's), what plays */
    cv_text(10, 12, &FONT_B, "BASS", P_SILK);
    cv_text(cv_text(10, 30, &FONT_B, "SOMETHING", P_SILK) + 5, 30, &FONT_B, "2", P_BAR);
    cv_rect(10, 49, 116, 2, P_BAR);
    slot_disp(d);
    if (ui.org_at)                           /* (a control just changed: its value) */
        seg_num(param_get(ui.org, &patch), d);
    seg_small(240 - HOME_L, 8, d);           /* (its right edge the panel's) */
    if (set_dirty)
        disc(240 - HOME_L - 6, 8 + SEG_SH - 6, 2, RGB(252, 78, 112));
    tag(240 - HOME_L - SEG_SW / 2, 8 + SEG_SH / 2, EN_PRESET);
    tag_note("Turn: pick a patch");
    if (cur_name[0])                         /* the patch's name under the display, its right edge the display's (as the
                                              * organ's HOME) */
        cv_text(240 - HOME_L - text_w(&FONT_XS, cur_name), 8 + SEG_SH + 3, &FONT_XS, cur_name, P_CYAN);
    scope_paint();                           /* (what plays and its tempo: the footer's) */
    /* the panel: its face, round its ends, the blue bars (their gaps, the lines down from them), the
     * keys' strip */
    bs_case();
    h_rect(63, 33, 1230, 15, P_BAR);
    h_rect(63, 190, 1230, 3, P_BAR);
    for (i = 0; i < 3; i++) {
        h_rect(TOP_GAP[i], 33, 3, 15, BS_FACE);
        h_rect(TOP_GAP[i] - 3, 48, 3, 142, P_BAR);
    }
    h_rect(63, 321, 1230, 15, P_BAR);
    for (i = 0; i < 4; i++) {
        h_rect(MID_GAP[i], 321, 3, 15, BS_FACE);
        h_rect(MID_GAP[i] - 3, 193, 3, 128, P_BAR);
    }
    h_rect(690, 51, 45, 15, P_BAR);          /* Sub Osc's */
    h_rect(690, 65, 3, 118, P_BAR);
    h_rect(63, 343, 1227, 3, P_BAR);         /* over the keys: their second functions' (from the left, as the bar
                                              * above) */
    h_rect(1287, 343, 3, 12, P_BAR);
    for (i = 0; i < 7; i++)
        h_rect(KT_GAP[i], 343, 3, 3, BS_FACE);
    h_rect(70, 146, 110, 14, P_SILK);        /* the maker's name and the model's (print too small to read) */
    h_rect(70, 168, 105, 10, P_CYAN);
    /* the MASTER: Volume, the display, the Org. Value LEDs, Save and the Patch buttons */
    {
        static const param_t VOL = {"VOLUME", 0, 0, 127, 0};   /* (the bass's own: SELECT) */
        h_knob(90, 65, 0, &VOL, 127 - (int32_t)set.bvol_off);
    }
    h_rect(175, 54, 135, 45, RGB(4, 4, 4));
    h_rect(180, 58, 75, 36, RGB(20, 16, 20));
    for (i = 0; i < 3; i++)
        h_digit(HX(185) + 4 * i, HY(62), d[i]);
    h_led(291, 62, dir > 0);
    h_led(291, 82, dir < 0);
    h_rect(223, 112, 84, 1, P_SILK);
    h_button(175, 120, 39, 18, grey(34));
    h_button(221, 120, 37, 34, knob_lit(EN_PRESET) && ui.pdir < 0 ? P_CDIM : grey(34));
    h_button(267, 120, 37, 34, knob_lit(EN_PRESET) && ui.pdir > 0 ? P_CDIM : grey(34));
    h_rect(242, 166, 46, 1, P_SILK);
    /* the OSCILLATORS (Osc Select's): Coarse, Fine, Mod Env and LFO 1 depths, Pulse Width; the Range and Waveform
     * LEDs and buttons, Osc Select, Sync 1-2's LED, the PW switch */
    for (i = 0; i < 4; i++)
        h_param(349 + 71 * i, 66, 0, &osc[EN_K1 + i]);
    h_param(633, 66, 0, &PW_P[ui.osc_sel][ui.pw_src]);
    for (i = 0; i < 4; i++) {
        h_led(350 + 13 * i, 146, i == param_get(&osc[EN_SELECT], &patch));
        h_led(420 + 13 * i, 146, i == WAVE_LED[param_get(&osc[EN_ALGO], &patch)]);
    }
    h_button(345, 167, 51, 15, grey(34));
    h_button(418, 167, 51, 15, grey(34));
    h_rect(514, 131, 1, 8, P_SILK);          /* Pitch's bracket under Mod Env and LFO 1 */
    h_rect(514, 138, 68, 1, P_SILK);
    h_rect(581, 131, 1, 8, P_SILK);
    h_switch(533, 168, 2, ui.osc_sel, 0);
    h_led(596, 172, patch.sync);
    h_rect(654, 130, 1, 10, P_SILK);
    h_switch(635, 145, 3, PW_POS[ui.pw_src], 0);
    /* SUB OSC: its octave and wave, LEDs and switches; the MIXER: Osc 1, Osc 2, Sub Osc, the switch's level */
    h_led(698, 77, patch.sub_oct == 1u);
    h_led(698, 95, patch.sub_oct == 2u);
    h_switch(744, 74, 2, patch.sub_oct - 1, 1);
    for (i = 0; i < NSUBW; i++)
        h_led(698, 135 + 16 * i, i == patch.sub_wave);
    h_switch(744, 136, 3, patch.sub_wave, 1);
    h_param(767, 58, 0, CCP(PG_FX, EN_K1));
    h_param(862, 58, 0, CCP(PG_FX, EN_K2));
    h_param(767, 126, 0, CCP(PG_FX, EN_PRESET));
    h_param(862, 126, 0, &MIX_SRC[ui.mix_src]);
    h_switch(826, 88, 3, NMS - 1 - ui.mix_src, 1);   /* (between the columns, as MIX's: bgoonz's 84.6 rem is on Osc 2) */
    h_rect(837, 174, 1, 9, P_SILK);          /* its names' bracket to their knob */
    h_rect(837, 182, 46, 1, P_SILK);
    h_rect(882, 174, 1, 9, P_SILK);
    /* the FILTERS: Type, Slope and Shape (switches, LEDs), Overdrive, Resonance, Mod Env and LFO 2 depths, Frequency */
    h_led(940, 54, !acid);
    h_led(988, 54, acid);
    h_switch(951, 70, 2, acid, 0);
    h_led(940, 95, !acid && f & 1u);
    h_led(988, 95, !acid && !(f & 1u));
    h_switch(951, 110, 2, !(f & 1u), 0);
    h_switch(948, 146, 3, acid ? 0 : f / 2u, 0);
    for (i = 0; i < 3; i++)
        h_led(948 + 17 * i, 168, !acid && (uint32_t)i == f / 2u);
    h_rect(929, 58, 1, 96, P_SILK);
    h_rect(929, 58, 9, 1, P_SILK);
    h_rect(929, 118, 17, 1, P_SILK);
    h_rect(929, 154, 14, 1, P_SILK);
    h_param(1018, 57, 0, CCP(PG_TUNE, EN_K1));
    h_param(1096, 57, 0, CCP(PG_TUNE, EN_K3));
    h_param(1018, 128, 0, CCP(PG_TUNE, EN_K2));
    h_param(1096, 128, 0, CCP(PG_FMOD, EN_K1));
    h_param(1191, 56, 1, CCP(PG_TUNE, EN_K4));
    h_rect(1009, 130, 5, 1, P_SILK);         /* the depths' brackets, their lines to Frequency */
    h_rect(1009, 130, 1, 41, P_SILK);
    h_rect(1009, 170, 5, 1, P_SILK);
    h_rect(1145, 130, 5, 1, P_SILK);
    h_rect(1150, 130, 1, 41, P_SILK);
    h_rect(1145, 170, 5, 1, P_SILK);
    h_rect(1071, 151, 19, 1, P_SILK);
    h_rect(1155, 151, 54, 1, P_SILK);
    /* the ARPEGGIATOR: Tempo, Rhythm, Note Mode, Octaves, On and Latch */
    for (i = 0; i < 3; i++)
        h_param(i ? 168 + 76 * (i - 1) : 90, 209, 0, CCP(PG_ARP, EN_K1 + i));
    h_param(244, 265, 0, CCP(PG_ARP, EN_K4));
    h_led(140, 207, patch.arp_on);
    h_led(70, 283, patch.arp_on);
    h_button(96, 280, 39, 18, patch.arp_on ? RGB(150, 26, 44) : grey(34));
    h_button(147, 280, 39, 18, patch.latch ? RGB(150, 26, 44) : grey(34));
    h_led(207, 283, patch.latch);
    /* PORTA, the LFOS (each its wave button and LEDs, its knob: speed, sync value or delay), Delay/Speed */
    h_param(343, 208, 0, CCP(PG_LFO1, EN_SELECT));
    for (i = 0; i < (int32_t)NLFO; i++) {
        int32_t j;
        h_button(i ? 662 : 411, 202, 15, 52, grey(34));
        for (j = 0; j < NLFOW; j++)
            h_led(i ? 643 : 442, 206 + 13 * j, j == patch.lfo[i].wave);
        h_param(i ? 571 : 476, 209, 0,
                ui.lfo_delay ? &LFOD_P[i] : patch.lfo_sync[i] ? &LFOSV_P[i] : CCP(PG_LFO1, EN_K2 + i));
    }
    h_switch(555, 260, 2, !ui.lfo_delay, 1);
    /* the ENVELOPES: Env Select, the four faders (the envelope it picks), Triggering (its LEDs, Autoglide at the top) */
    h_switch(730, 231, 3, ui.env_sel, 1);    /* (as far in from the section's left as Triggering from its right: bgoonz's
                                              * 78.3 rem leaves a gap) */
    h_rect(762, 250, 50, 1, P_SILK);
    for (i = 0; i < 4; i++)
        h_fader(812 + 543 * i / 10, 195, param_get(&env[EN_K1 + i], &patch));
    h_switch(1061, 231, 3, (int32_t)(NENVT - 1u - trig), 1);
    for (i = 0; i < NENVT; i++)
        h_led(1079, 232 + 13 * i, NENVT - 1u - (uint32_t)i == trig);
    /* the EFFECTS: Distortion, Osc Filter Mod */
    h_param(1160, 209, 0, CCP(PG_EFX, EN_K1));
    h_param(1233, 209, 0, CCP(PG_EFX, EN_K2));
}

static void home_sect(uint32_t g, int16_t *x, int16_t *y, float *lc)   /* page g's section on HOME: its middle, and
                                              * the scale (log2) it fills the screen at, as its page does */
{
    static const int16_t S[8][3] = {{333, 690, 33}, {690, 924, 33}, {924, 1293, 33}, {63, 333, 190},
                                    {333, 693, 190}, {693, 1140, 190}, {1140, 1293, 190}, {63, 333, 33}};   /* across, its top */
    const uint32_t i = g == PG_OSC || g == PG_MIX ? 0u : g == PG_FX ? 1u : g == PG_TUNE || g == PG_FMOD ? 2u
                       : g == PG_ARP || g == PG_AMOD || g == PG_SEQ ? 3u : g == PG_LFO1 || g == PG_LFO2 ? 4u
                       : g == PG_EFX || g == PG_XMOD || g == PG_ATOUCH || g == PG_WHEELS ? 6u : g == PG_PATCH || g == PG_NAME ? 7u : 5u;
    const int32_t w = HX(S[i][1]) - HX(S[i][0]), h = HL(S[i][2] == 33 ? 157 : 146);
    *x = (int16_t)((HX(S[i][0]) + HX(S[i][1])) / 2);
    *y = (int16_t)(HY(S[i][2]) + h / 2);
    *lc = fm_log2f(fm_minf(fm_minf(240.0f / (float)w, (float)TALL_H / (float)h), 6.0f));
    if (g == PG_AENV) {                      /* (the section's left, Env Select and the faders: 4x lands HOME's faders on
                                              * the page's) */
        *x = 155;
        *y = 136;
        *lc = fm_log2f(4.05f);
    }
}

/* a section's button: its page, the camera going in on its section if from the synth's HOME (no section for GLO's); its
 * button's hint after, from there (the next tap's) */
static void sect_open(uint32_t g, uint32_t k)
{
    const int org = ui.page == PG_OHOME && (g == PG_OBARS || g == PG_OVIB || g == PG_OTABS);   /* (the organ's HOME too) */
    if (set.zoom_off || (ui.page != PG_HOME && !org) || zoom.home || PAGE_SEC[g] == SEC_GLO) {
        page_go(g);
        return;
    }
    zoom_keep(ui.page);
    if (org)
        o_sect(g, &zoom.hx, &zoom.hy, &zoom.lc);
    else
        home_sect(g, &zoom.hx, &zoom.hy, &zoom.lc);
    zoom.g = (uint8_t)g;
    zoom.bk = (uint8_t)k;
    zoom.u = 0.0f;
    zoom.home = ZH_OPEN;
    ui.redraw = 1;
}

/* Drum Something's HOME: the drum machine's whole panel, after the Sequential Drumtraks' (black, its sections in
 * thin white frames sharing their walls, red LEDs and displays, black keys, the keypad's grey). Places are a photo's
 * pixels measured (tools/dt_face.py), its frames across 151..1348 onto HOME's 224 columns (HOME_L's margin, as the
 * BS2's panel: 0.187 px each). Its name and its two displays over it; an instrument's key lit as it plays (dt_lit) */
#define DT_FACE_G 36                         /* the plate's grey (tools/dt_case.py) */
#define DT_FACE grey(DT_FACE_G)
#define DT_LINE_G 232                        /* its frames (4.5 of the photo's pixels: nearly a whole pixel) */
#define DT_THIN grey(160)                    /* its thin lines (3 of them) */
#define DT_LIT_MS 120u                       /* a key lit after its hit */
/* a photo's x and y, to the column and row they're in: HOME's whole panel; the section pages' zoomed crops set these while
 * they draw (dt_crop) */
static int32_t dt_ux0 = 151, dt_x0 = HOME_L, dt_sx = 187, dt_vy0 = 56, dt_y0 = 47, dt_sy = 187;
static int32_t dt_px(int32_t u) { return dt_x0 + (u - dt_ux0) * dt_sx / 1000; }
static int32_t dt_py(int32_t v) { return dt_y0 + (v - dt_vy0) * dt_sy / 1000; }
static uint32_t dt_lit(void)                 /* the instruments lit: held (ui.drum's keys) or just hit (ui.dt_at) */
{
    const uint32_t now = plat_ms();
    uint32_t i, m = 0;
    for (i = 0; i < NDT; i++)
        if ((ui.dt_at[i] && now - ui.dt_at[i] < DT_LIT_MS) || (ui.drum && ui.keys >> DT_PAD[i] & 1u))
            m |= 1u << i;
    return m;
}
static void dt_frame_at(int32_t x, int32_t y, int32_t X, int32_t Y, int r3);
static void dt_frame(int32_t x0, int32_t y0, int32_t x1, int32_t y1, int r3)   /* a section's frame on the photo's
                                              * lines; its corners' arcs (r 2.3 or, r3, 3.2 px) in eighths of the line */
{
    dt_frame_at(dt_px(x0), dt_py(y0), dt_px(x1), dt_py(y1), r3);
}
static void dt_frame_at(int32_t x, int32_t y, int32_t X, int32_t Y, int r3)   /* (in the panel's pixels) */
{
    static const uint8_t A2[3][3] = {{0, 5, 8}, {5, 5, 0}, {8, 0, 0}};
    static const uint8_t A3[4][4] = {{0, 3, 6, 8}, {3, 7, 2, 0}, {6, 2, 0, 0}, {8, 0, 0, 0}};
    const int32_t r = r3 ? 3 : 2;
    int32_t i, j;
    cv_rect(x + r, y, X - x - 2 * r + 1, 1, grey(DT_LINE_G));
    cv_rect(x + r, Y, X - x - 2 * r + 1, 1, grey(DT_LINE_G));
    cv_rect(x, y + r, 1, Y - y - 2 * r + 1, grey(DT_LINE_G));
    cv_rect(X, y + r, 1, Y - y - 2 * r + 1, grey(DT_LINE_G));
    for (j = 0; j < r; j++)
        for (i = 0; i < r; i++) {
            const int32_t c = r3 ? A3[j][i] : A2[j][i];
            const uint16_t g = grey(DT_FACE_G + (DT_LINE_G - DT_FACE_G) * c / 8);
            if (c) {
                cv_pset(x + i, y + j, g);
                cv_pset(X - i, y + j, g);
                cv_pset(x + i, Y - j, g);
                cv_pset(X - i, Y - j, g);
            }
        }
}
static void dt_bkey(int32_t u, int32_t v, int lit)   /* a lower black key, its recess's top left at the photo's u, v
                                              * (57 x 56 there): the recess black, its walls a shade up, the cap, the
                                              * bright wall at its right, mitred; lit, the cap white */
{
    const int32_t x = dt_px(u), y = dt_py(v);
    cv_rect(x, y, 11, 11, RGB(0, 0, 0));
    cv_rect(x + 1, y + 1, 9, 9, grey(16));
    cv_rect(x + 2, y + 2, 6, 7, lit ? P_SILK : grey(40));
    cv_rect(x + 8, y + 2, 1, 7, lit ? P_SILK : grey(200));
    cv_pset(x + 8, y + 1, grey(96));
    cv_pset(x + 8, y + 9, grey(120));
}
static void dt_ukey(int32_t u, int32_t v)    /* an upper black key (44 x 43 there; the light's not on its wall): its
                                              * black recess, the cap, a faint right wall */
{
    const int32_t x = dt_px(u), y = dt_py(v);
    cv_rect(x, y, 8, 8, RGB(0, 0, 0));
    cv_rect(x + 1, y + 1, 6, 6, grey(48));
    cv_rect(x + 6, y + 1, 1, 6, grey(88));
}
static void dt_gkey(int32_t u, int32_t v, char c)   /* a keypad key (35 x 34 there): the recessed outer square, lit
                                              * below and at the right, the face, its digit or arrow */
{
    const int32_t x = dt_px(u), y = dt_py(v);
    int32_t i;
    cv_rect(x, y, 7, 1, grey(184));
    cv_rect(x, y + 1, 1, 6, grey(120));
    cv_rect(x + 6, y + 1, 1, 6, grey(216));
    cv_rect(x + 1, y + 6, 6, 1, grey(232));
    cv_rect(x + 1, y + 1, 5, 5, grey(176));
    cv_rect(x + 1, y + 1, 5, 1, grey(128));  /* (the groove round the face, its shadowed sides) */
    cv_rect(x + 1, y + 2, 1, 4, grey(128));
    if (c == '<' || c == '>')
        for (i = 0; i < 3; i++)
            cv_rect(c == '<' ? x + 2 + i : x + 4 - i, y + 3 - i, 1, 2 * i + 1, P_SILK);
    else
        h_digit_c(x + 2, y + 1, c, grey(224));
}
static void dt_led(int32_t u, int32_t v, int on)
{
    cv_rect(dt_px(u), dt_py(v), 2, 1, on ? RGB(255, 40, 72) : RGB(128, 16, 32));   /* (a row: they're 2.5 rows apart) */
}
static void dt_vline(int32_t u, int32_t v0, int32_t v1) { cv_rect(dt_px(u), dt_py(v0), 1, dt_py(v1) - dt_py(v0) + 1, DT_THIN); }
static void dt_hline(int32_t u0, int32_t u1, int32_t v) { cv_rect(dt_px(u0), dt_py(v), dt_px(u1) - dt_px(u0) + 1, 1, DT_THIN); }
/* a black knob at the photo's u, v (r 22.5 there), a pixel at a time: nothing but its silver side tells it from the
 * plate, the side seen from a little off top-down, brightest towards 15 degrees below the right (the photo's rim by
 * angle, base + amp * cos), thick by wide where it's lit; its shadow out at sx, sy; its short line at val of 0..10
 * (dt_knob_at: anywhere, radius R, val 0..1) */
static void dt_knob_at(float X, float Y, float R, float val, int32_t base, int32_t amp, float wide, int32_t sx, int32_t sy);
static void dt_knob(int32_t u, int32_t v, int32_t val, int32_t base, int32_t amp, float wide, int32_t sx, int32_t sy)
{
    const float X = (float)HOME_L + (float)(u - 151) * 0.187f + 0.5f, Y = 47.0f + (float)(v - 56) * 0.187f + 0.5f;
    dt_knob_at(X, Y, 4.2f, (float)val / 10.0f, base, amp, wide, sx, sy);
}
static void dt_knob_at(float X, float Y, float R, float val, int32_t base, int32_t amp, float wide, int32_t sx, int32_t sy)
{
    const float a = (val - 0.5f) * (FM_PI * 5.0f / 3.0f);
    const int32_t cx = (int32_t)X, cy = (int32_t)Y, n = (int32_t)R + 3;
    int32_t x, y, x0, y0, x1, y1;
    for (y = cy - n; y <= cy + n; y++)
        for (x = cx - n; x <= cx + n; x++) {
            const float dx = (float)x + 0.5f - X, dy = (float)y + 0.5f - Y, d = fm_sqrtf(dx * dx + dy * dy);
            const float sd = fm_sqrtf((dx - (float)sx) * (dx - (float)sx) + (dy - (float)sy) * (dy - (float)sy));
            const float c = d > 0.01f ? (dx * 0.966f + dy * 0.259f) / d : 0.0f;
            const float w = 0.5f + (c > 0.0f ? c * wide : 0.0f);
            const float rim = fm_minf(1.0f, fm_maxf(0.0f, w + 0.5f - (d > R ? d - R : R - d)));
            const float in = fm_minf(1.0f, fm_maxf(0.0f, R - d + 0.5f));
            const float sh = fm_minf(1.0f, fm_maxf(0.0f, R + 0.5f - sd));
            float g = (float)DT_FACE_G + ((float)16 - (float)DT_FACE_G) * sh;
            if (rim <= 0.0f && in <= 0.0f && sh <= 0.0f)
                continue;
            g += ((float)40 - g) * in;
            g += ((float)base + (float)amp * c - g) * rim;
            cv_pset(x, y, grey((int32_t)g));
        }
    pt_at(cx, cy, (int32_t)(R * 0.48f), a, &x0, &y0);
    pt_at(cx, cy, (int32_t)(R * 0.95f), a, &x1, &y1);
    cv_line(x0, y0, x1, y1, grey(216));
}
static void dt_digit(int32_t x, int32_t y, char c)   /* the plate's little display's digit, 5 x 6, leaning as the
                                              * photo's (the unlit segments show) */
{
    static const int8_t R[7][4] = {{1, 0, 4, 1}, {4, 0, 1, 3}, {3, 3, 1, 3}, {0, 5, 4, 1}, {0, 3, 1, 3}, {1, 0, 1, 3},
                                   {1, 3, 3, 1}};   /* a..g */
    const uint32_t m = seg_mask(c);
    uint32_t i, on;
    for (on = 0; on < 2u; on++)
        for (i = 0; i < 7u; i++)
            if (!on || (m >> i & 1u))
                cv_rect(x + R[i][0], y + R[i][1], R[i][2], R[i][3], on ? RGB(252, 60, 96) : RGB(72, 16, 24));
}
static void dt_small(int32_t u, const char *t)   /* its window (the photo's, 62 x 43, its pale left edge) and digits */
{
    const int32_t x = dt_px(u), y = dt_py(61) + 1;   /* (a row clear of the frame above) */
    cv_rect(x, y, 13, 8, RGB(32, 16, 20));
    cv_rect(x, y, 1, 8, grey(112));
    dt_digit(x + 1, y + 1, t[0]);
    dt_digit(x + 7, y + 1, t[1]);
}
static void dt_display(int32_t x, int32_t y, const char *t)   /* the 400's display: two red digits (seg7) */
{
    cv_rect(x, y, 54, 42, RGB(4, 4, 4));
    cv_rect(x + 3, y + 3, 48, 36, RGB(20, 12, 14));
    seg7(x + 6, y + 7, t[0]);
    seg7(x + 28, y + 7, t[1]);
}
/* a wooden cheek, 6 wide at x from row y0 down the panel (the 400's wooden ends, the plate's height): streaks a shade
 * apart down each column, at random but the same every draw (rfx_hash); edge its lit column, shadow its dark one by
 * the plate */
static uint32_t rfx_hash(uint32_t a, uint32_t b);
/* a walnut end cheek, as tools/dt_case.py measured the faceplate photo's (its 30 columns in 6: rounded, dark at its
 * outside, brightest past its middle, dim at the panel; the left's and the right's mirror averaged), its grain streaks
 * (6 of shade either way, 14 px long), the black gap between it and the panel. x its left column, edge its outer */
static void dt_cheek(int32_t x, int32_t y0, int32_t edge, int32_t shadow)
{
    static const uint8_t P[6][3] = {{107, 77, 53}, {132, 84, 42}, {139, 86, 41}, {145, 90, 44}, {136, 84, 40}, {119, 80, 46}};
    const int32_t h = pan_h - y0, out = edge == x ? 1 : -1;   /* (from its outer column in) */
    int32_t i, y;
    (void)shadow;
    for (i = 0; i < 6; i++) {
        const int32_t cx = edge + out * i;
        cv_rect(cx, y0, 1, h, RGB(P[i][0], P[i][1], P[i][2]));
        for (y = -7; y < (int32_t)pan_h; y += 14) {   /* (by the panel's rows: the same grain whatever y0) */
            const uint32_t r = rfx_hash((uint32_t)i, (uint32_t)(y + 14) / 14u + (uint32_t)(out > 0 ? 0 : 977));
            const int32_t at = y + (int32_t)(r % 7u), n = 7 + (int32_t)(r >> 4 & 15u) % 14, d = (r >> 8 & 1u) ? 6 : -6;
            if (at >= y0 && (r >> 9 & 3u))   /* (most rows a streak; none above the plate) */
                cv_rect(cx, at, 1, at + n > (int32_t)pan_h ? (int32_t)pan_h - at : n,
                        RGB(P[i][0] + d, P[i][1] + d * 2 / 3, P[i][2] + d / 2));
        }
    }
    cv_rect(edge + out * 6, y0, 1, h, RGB(9, 5, 5));   /* (the gap to the panel) */
}
/* the print, too small to read here: a white line for each word (the photo's x0, x1, its middle's y) */
static void dt_print(void)
{
    static const int16_t WORD[][3] = {
        {214, 270, 86}, {424, 467, 111}, {476, 509, 112}, {519, 585, 112}, {951, 994, 111}, {1006, 1058, 111},
        {1071, 1137, 111}, {442, 484, 141}, {971, 1034, 141}, {442, 478, 154}, {487, 519, 154}, {972, 1018, 154},
        {1025, 1059, 154}, {442, 528, 168}, {535, 550, 168}, {1000, 1036, 168}, {1044, 1121, 168}, {189, 220, 177},
        {262, 294, 177}, {1225, 1302, 172}, {442, 477, 182}, {485, 519, 182}, {1001, 1039, 182}, {1046, 1098, 182},
        {1239, 1288, 193}, {473, 533, 196}, {972, 1028, 196}, {473, 496, 209}, {504, 551, 209}, {972, 1001, 209},
        {1011, 1075, 210}, {473, 511, 223}, {520, 566, 223}, {972, 1001, 223}, {1009, 1074, 223}, {222, 263, 235},
        {473, 515, 236}, {972, 1010, 236}, {1024, 1075, 236}, {473, 516, 250}, {972, 1004, 251}, {1011, 1069, 251},
        {1075, 1090, 251}, {507, 546, 284}, {1238, 1287, 309}, {182, 229, 322}, {256, 300, 322}, {1239, 1287, 331},
        {435, 455, 452}, {460, 468, 452}, {541, 560, 451}, {568, 577, 451}, {682, 703, 451}, {711, 721, 451},
        {825, 846, 451}, {854, 863, 451}, {969, 989, 452}, {996, 1005, 452}, {1184, 1205, 452}, {1214, 1224, 452},
        {174, 221, 486}, {302, 346, 484}, {208, 230, 499}, {236, 311, 499}, {436, 466, 603}, {508, 548, 603},
        {586, 609, 602}, {648, 680, 603}, {720, 753, 603}, {791, 831, 603}, {865, 892, 603}, {932, 976, 603},
        {1008, 1040, 603}, {1076, 1115, 603}, {165, 228, 604}, {296, 342, 603}, {1153, 1186, 604},
        {1215, 1270, 604}, {1291, 1340, 604}, {822, 870, 621}, {968, 982, 620}, {986, 1009, 620}};
    uint32_t i;
    for (i = 0; i < sizeof WORD / sizeof WORD[0]; i++) {
        const int32_t x = dt_px(WORD[i][0]), w = dt_px(WORD[i][1]) - x;
        cv_rect(x, dt_py(WORD[i][2]), w > 0 ? w : 1, 1, grey(216));
    }
}
/* our name where the 400 has its own, right to its frames' edge, in round letters like its: 8 rows of them drawn by
 * hand, # whole, + half, . faint */
static void dt_logo(void)
{
    static const char *const R[8] = {
        " .###                                                  ##    ##",
        "   ##                                              .   ##",
        " .### ###+ ## ## #+#+#+. .### .###. #+#+#+. .###. #### ##+#. ## ##+#. .####",
        "##.## ## # ## ## ## ## # ##   ##.## ## ## # ##.##  ##  ##.## ## ##.## ##.##",
        "## ## ###. ## ## ## ## # .##. ## ## ## ## # ####.  ##  ## ## ## ## ## ## ##",
        "##.## ## # ##.## ## ## #   ## ##.## ## ## # ##     ##. ## ## ## ## ## .####",
        " ###+ ## # .#### ## ## # ###. .###. ## ## # .###+  .## ## ## ## ## ##    ##",
        "                                                                      .###.",
    };
    int32_t x, y;
    for (y = 0; y < 8; y++)
        for (x = 0; R[y][x]; x++)
            if (R[y][x] != ' ')
                cv_pset(232 - 75 + x, 104 + y, grey(R[y][x] == '#' ? 240 : R[y][x] == '+' ? 168 : 96));
}
/* the top of each of its pages: its name (for a moment the function just picked), and the two displays: the pattern's
 * number on the right, the song's on the left, as the 400; for a moment the tempo over both ("t1" "20"), or on the left
 * the level or pitch just turned */
static void dt_two(char *d, uint32_t v) { d[0] = (char)('0' + v / 10u); d[1] = (char)('0' + v % 10u); }
static void dt_digits(char *l, char *r)
{
    const uint32_t s = ui.dt_show, f = ui.dt_fn;
    const dq_pat_t *p = &dqm.pat[ui.dt_pat < DQ_NPAT ? ui.dt_pat : 0];
    const int32_t t = arp_tempo();
    l[0] = l[1] = r[0] = r[1] = ' ';
    l[2] = r[2] = 0;
    if (!dq.run && (ui.btn & DT_BOTH_OCT) == DT_BOTH_OCT) {
        dt_two(l, dt_mem_free());
        return;
    }
    if (dq.full) {                           /* (blinking on the 400) */
        if (plat_ms() / 300u % 2u) {
            l[0] = 'F', l[1] = 'U', r[0] = 'L', r[1] = 'L';
        }
        return;
    }
    if (s == DTS_METRO || s == DTS_MASTER) {  /* (0 .. 127: C the click, U the volume, then the hundreds) */
        const uint32_t v = s == DTS_METRO ? dt.metro : dt.master;
        l[0] = s == DTS_METRO ? 'C' : 'U';
        l[1] = v >= 100u ? '1' : ' ';
        dt_two(r, v % 100u);
        return;
    }
    if (s == DTS_TEMPO) {
        l[0] = 't';
        l[1] = t >= 100 ? (char)('0' + t / 100) : ' ';
        dt_two(r, (uint32_t)t % 100u);
        return;
    }
    if (f >= DTF_BPAT) {                     /* BUILD MODE: the step on the left, what's there on the right (the manual's 12) */
        const uint32_t c = dsm.s[ui.dt_song < DS_NSONG ? ui.dt_song : 0].step[ui.dt_step];
        dt_two(l, ui.dt_step);
        if (f == DTF_BTEMPO && !ui.dt_step) {
            const uint32_t b = ui.dt_pend ? (ui.dt_ent ? DQ_TEMPO[ui.dt_ent - 1] : 0u)
                               : dsm.s[ui.dt_song < DS_NSONG ? ui.dt_song : 0].tempo;
            l[0] = 't', l[1] = b >= 100u ? (char)('0' + b / 100u) : ' ';
            dt_two(r, b % 100u);
        } else if (f == DTF_BVOL || f == DTF_BTEMPO) {
            const int32_t v = ui.dt_pend ? ui.dt_ent : (c & 0xE0u) == (f == DTF_BVOL ? DS_VOL : DS_TEMPO) ? DS_VAL(c) : 0;
            l[0] = f == DTF_BVOL ? 'U' : 't', l[1] = v < 0 ? '-' : ' ';
            dt_two(r, (uint32_t)(v < 0 ? -v : v));
        } else if (ui.dt_pend && f == DTF_BPAT)
            dt_two(r, (uint32_t)ui.dt_ent);
        else if (c < DQ_NPAT + 1u)
            dt_two(r, c);
        else if (c == DS_END)
            r[0] = 'E';
        else if ((c & 0xE0u) == DS_VOL)
            r[0] = 'U';
        else if ((c & 0xE0u) == DS_TEMPO)
            r[0] = 't';
        return;
    }
    if (f == DTF_ERASES || f == DTF_COPYS)
        dt_two(l, ui.dt_tgt);
    else if (f >= DTF_SONG && dq.run && dq.in_song) {   /* (running: the step, its pattern) */
        dt_two(l, dq.sstep ? dq.sstep - 1u : 0u);
        dt_two(r, dq.cur);
    } else if (f >= DTF_SONG)
        dt_two(l, ui.dt_song);
    else if (f == DTF_ERASEI)
        r[0] = 'E', r[1] = 'r';
    else if (f == DTF_ERROR)
        l[0] = '1', l[1] = '-', dt_two(r, DQ_EC[p->ec]);
    else if (f == DTF_ROLL)
        l[0] = '1', l[1] = DQ_ROLL_T[set.droll] ? 't' : '-', dt_two(r, DQ_ROLL_N[set.droll]);
    else if (f == DTF_SWING)
        dt_two(r, DQ_SWING[p->swing]);
    else if (f == DTF_TIME)
        dt_two(l, p->num), dt_two(r, DQ_BEAT[p->beat]);
    else if (f == DTF_MEAS)
        dt_two(r, dq_bars(p) < 99u ? dq_bars(p) : 99u);
    else if (f == DTF_ERASEP || f == DTF_COPYP)
        dt_two(r, ui.dt_tgt);
    else
        dt_two(r, ui.dt_pat);
    if (s == DTS_VOL)
        dt_two(l, dt.vol[ui.dt_sel]);
    else if (s == DTS_TUNE)
        dt_two(l, dt.tune[ui.dt_sel]);
}
static void dt_head_top(void)                /* the name and the two displays, on their dark ground */
{
    static const char *const NAME[NDTF][2] = {
        {"PATTERN", "NUMBER"}, {"RECORD", "MODE"}, {"ERASE", "INSTRUMENT"}, {"ERROR", "CORRECT"}, {"SWING", "PERCENT"},
        {"TIME", "SIGNATURE"}, {"NUMBER OF", "MEASURES"}, {"ERASE", "PATTERN"}, {"COPY OR", "APPEND TO"}, {"ROLL", "RATE"}, {"SONG", "NUMBER"},
        {"ERASE", "SONG"}, {"COPY OR", "APPEND TO"}, {"BUILD", "MODE"}, {"BUILD:", "PATTERN"}, {"BUILD:", "VOLUME"},
        {"BUILD:", "TEMPO"}, {"BUILD:", "INSERT"}, {"BUILD:", "DELETE"}};
    const int fn = ui.dt_show == DTS_FN || dq.rec;   /* (recording or erasing: said all the while) */
    char l[3], r[3];
    dt_digits(l, r);
    cv_rect(0, 0, 240, 45, P_BG);
    cv_text(10, 6, &FONT_B, fn ? NAME[ui.dt_fn][0] : "DRUM", P_SILK);
    if (fn)
        cv_text(10, 24, &FONT_B, NAME[ui.dt_fn][1], P_SILK);
    else                                     /* (its model number, as the other instruments': the Drumtraks' 400) */
        cv_text(cv_text(10, 24, &FONT_B, "SOMETHING", P_SILK) + 5, 24, &FONT_B, "400", RGB(252, 60, 72));
    cv_rect(10, 42, 99, 2, RGB(252, 60, 72));
    dt_display(114, 1, l);
    dt_display(174, 1, r);
}
static void dt_head(int right)               /* (right: its right cheek too) */
{
    dt_head_top();
    cv_rect(0, 45, 240, pan_h - 45, DT_FACE);
    {                                        /* the plate's top in the shadow of the case's lip over it, its foot lit
                                              * along the case's front edge (tools/dt_case.py: its top's 19 rows, its
                                              * foot's last 3, in screen rows) */
        static const uint8_t TOP[4] = {0, 7, 8, 22};
        int32_t i;
        for (i = 0; i < 4; i++)
            cv_rect(0, 45 + i, 240, 1, grey(TOP[i]));
        cv_rect(0, pan_h - 2, 240, 1, grey(22));
        cv_rect(0, pan_h - 1, 240, 1, grey(93));
    }
    dt_cheek(0, 45, 0, 5);
    if (right)
        dt_cheek(234, 45, 239, 234);
}
/* PRESET's tag and Knob Zoom's aim: the display it shows on. K1, K2 (on the Channel pages, their knobs off the page):
 * their value in a tag while they turn, the camera staying out */
static void dt_tag_preset(void)
{
    const int left = ui.dt_fn >= DTF_SONG && ui.dt_fn != DTF_BVOL && ui.dt_fn != DTF_BTEMPO;
    tag(left || dt_knobs_split() ? 141 : 201, 22, EN_PRESET);
    if (!ui.map_until || dt_knobs_split())   /* (ALGO the same display's: no second name in the map) */
        tag(left && !dt_knobs_split() ? 141 : 201, 22, EN_ALGO);
}
static void dt_tag_away(uint32_t k, int32_t x)
{
    if (ui.map_until)
        return;
    tag(x, 62, k);
    if (zoom.k == k + 1u)
        zoom.k = 0;
}
static const int16_t DT_CH_U[NDTCH + 1] = {415, 487, 630, 773, 916, 1059, 1348};   /* its channels' frames across HOME */

static void dch_key(int32_t x, int32_t y, int lit)   /* a black key, 28 x 32: its recess, its walls, the cap, the bright
                                              * wall at its right; lit, the cap white */
{
    cv_rect(x, y, 28, 32, RGB(0, 0, 0));
    cv_rect(x + 2, y + 2, 24, 28, grey(16));
    cv_rect(x + 4, y + 4, 18, 24, lit ? P_SILK : grey(40));
    cv_rect(x + 22, y + 4, 2, 24, lit ? P_SILK : grey(200));
}
/* the two sections' pages (SEQ, ARP): the faceplate itself, closer: the section and the displays and keypad beside it, on
 * the photo's measures at 0.43 px across, 0.5 down (the print's rows want the height); its print in small capitals */
static void dt_tiny(int32_t x, int32_t y, const char *s, uint16_t c)   /* 3 x 5 capitals: the photo's print at this size */
{
    static const char CH[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789#%/";
    static const uint16_t G[sizeof CH - 1] = {   /* five rows of three bits, the top row high */
        0x2BED, 0x6BAE, 0x3923, 0x6B6E, 0x79A7, 0x79A4, 0x396B, 0x5BED, 0x7497, 0x126A, 0x5BAD, 0x4927, 0x5FED,
        0x6B6D, 0x2B6A, 0x6BA4, 0x2B7B, 0x6BAD, 0x388E, 0x7492, 0x5B6F, 0x5B6A, 0x5BFD, 0x5AAD, 0x5A92, 0x72A7,
        0x2B6A, 0x2C97, 0x62A7, 0x628E, 0x5BC9, 0x798E, 0x39AA, 0x7292, 0x2AAA, 0x2ACE, 0x5F7D, 0x52A5, 0x12A4,};
    for (; *s; s++, x += 4) {
        uint32_t i, r, b;
        for (i = 0; CH[i] && CH[i] != *s; i++)
            ;
        if (*s == ' ') {
            x -= 2;
            continue;
        }
        if (!CH[i])
            continue;
        for (r = 0; r < 5u; r++)
            for (b = 0; b < 3u; b++)
                if (G[i] >> (14u - r * 3u - b) & 1u)
                    cv_pset(x + (int32_t)b, y + (int32_t)r, c);
    }
}
static void dfn_row(int32_t led_u, int32_t text_u, int32_t v, int lit, const char *s)
{
    const int32_t y = dt_py(v);
    if (lit && zoom.fn_at) {                 /* (the camera's aim: its LED and its words together) */
        int32_t n = 0;                       /* (its words' length: no strlen on the device) */
        while (s[n])
            n++;
        zoom.tx = (int16_t)((dt_px(led_u) + dt_px(text_u) + 4 * n) / 2);
        zoom.ty = (int16_t)y;
        zoom.pg = ui.page;
        zoom.fn_ok = 1;
    }
    cv_rect(dt_px(led_u) - 2, y - 1, 5, 3, lit ? RGB(255, 40, 72) : RGB(96, 16, 32));
    dt_tiny(dt_px(text_u), y - 2, s, lit ? P_SILK : grey(190));
}
static void dfn_key(int32_t u, int32_t v, int lit)   /* an upper black key at this size: its recess, its cap, its wall */
{
    const int32_t x = dt_px(u), y = dt_py(v);
    cv_rect(x, y, 19, 19, RGB(0, 0, 0));
    cv_rect(x + 2, y + 2, 15, 15, lit ? P_SILK : grey(48));
    cv_rect(x + 14, y + 2, 3, 15, lit ? P_SILK : grey(88));
}
static void dfn_digit(int32_t x, int32_t y, char c)   /* a display's digit at this size, 10 x 14, unlit segments showing */
{
    static const int8_t R_[7][4] = {{2, 0, 8, 2}, {8, 1, 2, 6}, {7, 7, 2, 6}, {0, 12, 7, 2}, {0, 7, 2, 6}, {1, 1, 2, 6}, {2, 6, 6, 2}};   /* a..g */
    const uint32_t m = seg_mask(c);
    uint32_t i, on;
    for (on = 0; on < 2u; on++)
        for (i = 0; i < 7u; i++)
            if (!on || (m >> i & 1u))
                cv_rect(x + R_[i][0], y + R_[i][1], R_[i][2], R_[i][3], on ? RGB(252, 60, 96) : RGB(72, 16, 24));
}
/* the section's frames at this size, the photo's: two boxes sharing a wall, their lines 2 px, corners of 6, smooth, so at the
 * shared wall both rails curve into it (its Y). How much of a pixel a box's line covers: a rounded box's distance */
#define DFN_R 6.0f
#define DFN_T 2.0f
static float dfn_cover(float l, float t, float r, float b, float px, float py)
{
    const float qx = fm_fabsf(px - (l + r) * 0.5f) - (r - l) * 0.5f + DFN_R, qy = fm_fabsf(py - (t + b) * 0.5f) - (b - t) * 0.5f + DFN_R;
    const float ax = fm_maxf(qx, 0.0f), ay = fm_maxf(qy, 0.0f);
    const float d = fm_sqrtf(ax * ax + ay * ay) + fm_minf(fm_maxf(qx, qy), 0.0f) - DFN_R;   /* (0 on its outside edge, < 0 within) */
    return fm_clampf(DFN_T * 0.5f + 0.5f - fm_fabsf(d + DFN_T * 0.5f), 0.0f, 1.0f);
}
static void dfn_box(int32_t x0, int32_t y0, int32_t x1, int32_t y1)   /* one box, in the panel's pixels */
{
    const int32_t R_ = (int32_t)DFN_R;
    const uint16_t line = grey(DT_LINE_G);
    int32_t a, c, x, y;
    cv_rect(x0 + R_, y0, x1 - x0 - 2 * R_, 2, line);
    cv_rect(x0 + R_, y1 - 2, x1 - x0 - 2 * R_, 2, line);
    cv_rect(x0, y0 + R_, 2, y1 - y0 - 2 * R_, line);
    cv_rect(x1 - 2, y0 + R_, 2, y1 - y0 - 2 * R_, line);
    for (a = 0; a < 2; a++)
        for (c = 0; c < 2; c++) {
            const int32_t X = a ? x1 - R_ : x0, Y = c ? y1 - R_ : y0;
            for (y = Y; y < Y + R_; y++)
                for (x = X; x < X + R_; x++) {
                    const float k = dfn_cover((float)x0, (float)y0, (float)x1, (float)y1, (float)x + 0.5f, (float)y + 0.5f);
                    cv_pset(x, y, grey(DT_FACE_G + (int32_t)((float)(DT_LINE_G - DT_FACE_G) * k)));
                }
        }
}
static void dfn_display(int32_t x, int32_t y, const char *t)   /* a display at this size: its window, its pale left edge, two digits */
{
    cv_rect(x, y, 27, 19, RGB(32, 16, 20));
    cv_rect(x, y, 1, 19, grey(112));
    dfn_digit(x + 3, y + 2, t[0]);
    dfn_digit(x + 15, y + 2, t[1]);
}
static void dfn_chain(const int32_t *w, int32_t n, int32_t y0, int32_t y1)   /* n boxes side by side, sharing walls w[0..n], in
                                              * pixels (the walls' middles and the rails' inner rows; the last may run off the screen) */
{
    const int32_t R_ = (int32_t)DFN_R;
    const uint16_t line = grey(DT_LINE_G);
    int32_t i, x, y, c;
    for (i = 0; i <= n && w[i] - R_ - 2 < 240; i++) {
        const int32_t xa = i ? w[i] - R_ - 2 : w[i] - 1, xb = i < n ? w[i] + R_ + 1 : w[i];
        if (i < n) {                         /* the rails, between the curves */
            cv_rect(w[i] - 1 + R_, y0 - 1, w[i + 1] - w[i] + 1 - 2 * R_, 2, line);
            cv_rect(w[i] - 1 + R_, y1 - 1, w[i + 1] - w[i] + 1 - 2 * R_, 2, line);
        }
        cv_rect(w[i] - 1, y0 - 1 + R_, 2, y1 - y0 - 2 * R_, line);   /* the wall */
        for (c = 0; c < 2; c++) {            /* the curves: each pixel as the more of either box covers it */
            const int32_t Y0 = c ? y1 - R_ - 1 : y0 - 1;
            for (y = Y0; y < Y0 + R_ + 2; y++)
                for (x = xa; x <= xb; x++) {
                    const float px = (float)x + 0.5f, py = (float)y + 0.5f;
                    const float a = i ? dfn_cover((float)w[i - 1] - 1.0f, (float)y0 - 1.0f, (float)w[i] + 1.0f, (float)y1 + 1.0f, px, py) : 0.0f;
                    const float b = i < n ? dfn_cover((float)w[i] - 1.0f, (float)y0 - 1.0f, (float)w[i + 1] + 1.0f, (float)y1 + 1.0f, px, py) : 0.0f;
                    const float k = fm_maxf(a, b);
                    cv_pset(x, y, grey(DT_FACE_G + (int32_t)((float)(DT_LINE_G - DT_FACE_G) * k)));
                }
        }
    }
}
static void dfn_pair(int32_t x0, int32_t xm, int32_t x1, int32_t y0, int32_t y1)
{
    const int32_t w[3] = {x0, xm, x1};
    dfn_chain(w, 2, y0, y1);
}
static void dfn_frames(int32_t u0, int32_t um, int32_t u1)   /* the two boxes, u0..um and um..u1 across */
{
    dfn_pair(dt_px(u0), dt_px(um), dt_px(u1), dt_py(57), dt_py(350));
}
static void dfn_center(int32_t ux0)          /* the plate, its two displays, its keypad */
{
    static const char PAD[] = "123456789<0>";
    char l[3], r[3];
    int32_t i;
    (void)ux0;
    cv_rect(0, 0, 240, pan_h, DT_FACE);
    dt_digits(l, r);
    dfn_display(dt_px(660), dt_py(61) + 2, l);
    dfn_display(dt_px(770), dt_py(61) + 2, r);
    for (i = 0; i < 12; i++) {               /* 1-9, then left, 0, right */
        const int32_t x = dt_px(676 + 55 * (i % 3)), y = dt_py(133 + 54 * (i / 3) + (i / 3 == 3));
        const char c = PAD[i];
        cv_rect(x, y, 15, 15, grey(184));
        cv_rect(x, y + 1, 1, 13, grey(120));
        cv_rect(x + 14, y + 1, 1, 13, grey(216));
        cv_rect(x + 1, y + 14, 14, 1, grey(232));
        cv_rect(x + 1, y + 1, 13, 13, grey(176));
        cv_rect(x + 2, y + 2, 11, 11, grey(128));
        if (c == '<' || c == '>') {
            int32_t k;
            for (k = 0; k < 4; k++)
                cv_rect(c == '<' ? x + 5 + k : x + 9 - k, y + 7 - k, 1, 2 * k + 1, P_SILK);
        } else {
            char d[2];
            d[0] = c, d[1] = 0;
            dt_tiny(x + 6, y + 5, d, P_SILK);
        }
    }
}
static void dt_crop(int32_t u0)              /* the section page's measures: u0 at the plate's left, down the height */
{
    dt_ux0 = u0, dt_x0 = 8, dt_sx = 430, dt_vy0 = 57, dt_y0 = 7, dt_sy = 500;
}
static void dt_crop_end(void) { dt_ux0 = 151, dt_x0 = HOME_L, dt_sx = 187, dt_vy0 = 56, dt_y0 = 47, dt_sy = 187; }
static void dfn_tags(void)                   /* what turns here: PRESET and ALGO on the display they show on; the rest, in a tag */
{
    const int left = ui.dt_fn >= DTF_SONG && ui.dt_fn != DTF_BVOL && ui.dt_fn != DTF_BTEMPO;
    const int32_t y = dt_py(61) + 11, xl = dt_px(660) + 13, xr = dt_px(770) + 13;
    tag(left || dt_knobs_split() ? xl : xr, y, EN_PRESET);
    if (!ui.map_until || dt_knobs_split())
        tag(left && !dt_knobs_split() ? xl : xr, y, EN_ALGO);
    dt_tag_away(EN_SELECT, 50);
    dt_tag_away(EN_K1, 100);
    if (zoom.home && zoom.hp == PG_DHOME && zoom.g == PG_DPAT && ui.page == PG_DPAT)   /* (HOME's K1 dive: on in to the
                                              * two displays, over its tag's aim) */
        zoom.tx = (int16_t)((xl + xr) / 2), zoom.ty = (int16_t)y;
    dt_tag_away(EN_K2, 150);
    dt_tag_away(EN_K3, 100);
    dt_tag_away(EN_K4, 150);
}
/* the roll's own place on the list: a plate screwed on under the print, as a modification to the machine would be
 * (plate()'s aluminium, its Dymo tape), its LED lit as the rest; SEQ goes to it after COPY / APPEND TO */
static void dt_roll_plate(void)
{
    /* (x0: its LED under the list's) */
    const int lit = ui.dt_fn == DTF_ROLL;
    const int32_t x0 = dt_px(951) - 15, x1 = x0 + 86, y0 = dt_py(262), y1 = y0 + 37;
    int32_t y;
    char t[7] = "1/", n[4];
    int_text(DQ_ROLL_N[set.droll], n);
    text_cat(t, n);
    if (DQ_ROLL_T[set.droll])
        text_cat(t, "T");
    if (lit && zoom.fn_at) {                 /* (the camera's aim, as dfn_row's) */
        zoom.tx = (int16_t)((x0 + x1) / 2);
        zoom.ty = (int16_t)((y0 + y1) / 2);
        zoom.pg = ui.page;
        zoom.fn_ok = 1;
    }
    cv_rect(x0 + 2, y0 + 2, x1 - x0, y1 - y0, grey(8));
    for (y = y0; y < y1; y++) {
        const uint32_t h = (uint32_t)y * 2654435761u >> 27;
        cv_rect(x0, y, x1 - x0, 1, grey(158 + (int32_t)(h % 16u) - (y % 3 == 0 ? 6 : 0)));
    }
    cv_rect(x0, y0, x1 - x0, 1, grey(225));
    cv_rect(x0, y0, 1, y1 - y0, grey(205));
    cv_rect(x0, y1 - 1, x1 - x0, 1, grey(90));
    cv_rect(x1 - 1, y0, 1, y1 - y0, grey(100));
    screw(x0 + 6, (y0 + y1) / 2);
    screw(x1 - 7, (y0 + y1) / 2);
    cv_rect(x0 + 13, (y0 + y1) / 2 - 1, 5, 3, lit ? RGB(255, 40, 72) : RGB(96, 16, 32));
    dymo(x0 + 45, y0 + 3, "ROLL", RGB(235, 235, 235));   /* its label tape, as the mods' */
    dymo(x0 + 45, y0 + 19, t, lit ? P_CYAN : RGB(235, 235, 235));
}
static void dpat_draw(void)
{
    static const struct { int16_t led, text, v; uint8_t f; const char *s; } L[9] = {
        {950, 971, 141, DTF_PAT, "PATTERN #"}, {950, 971, 155, DTF_REC, "RECORD MODE"}, {978, 1000, 168, DTF_ERASEI, "ERASE INSTRUMENT"},
        {979, 1000, 183, DTF_ERROR, "ERROR CORRECT"}, {951, 972, 196, DTF_SWING, "SWING %"}, {951, 972, 210, DTF_TIME, "TIME SIGNATURE"},
        {951, 972, 223, DTF_MEAS, "# OF MEASURES"}, {951, 972, 237, DTF_ERASEP, "ERASE PATTERN"}, {951, 972, 251, DTF_COPYP, "COPY / APPEND TO"}};
    uint32_t i;
    dt_crop(643);
    dfn_center(643);
    dfn_frames(643, 852, 1166);
    dfn_key(896, 92, 0);
    dt_tiny(dt_px(951), dt_py(111) - 2, "SELECT", grey(216));
    dt_tiny(dt_px(1006) + 2, dt_py(111) - 2, "PATTERN", grey(216));
    dt_tiny(dt_px(1071) + 3, dt_py(111) - 2, "FUNCTIONS", grey(216));
    dt_vline(951, 161, 183);
    dt_hline(951, 975, 169);
    dt_hline(951, 975, 183);
    for (i = 0; i < 9u; i++)
        dfn_row(L[i].led, L[i].text, L[i].v, ui.dt_fn == L[i].f, L[i].s);
    dt_roll_plate();
    dfn_tags();
    dt_crop_end();
}
static void dsong_draw(void)
{
    static const struct { int16_t led, text, v; uint8_t f; const char *s; } L[9] = {
        {429, 442, 141, DTF_SONG, "SONG #"}, {429, 442, 154, DTF_ERASES, "ERASE SONG"}, {429, 442, 168, DTF_COPYS, "COPY / APPEND TO"},
        {429, 442, 182, DTF_BUILD, "BUILD MODE"}, {457, 473, 196, DTF_BPAT, "PATTERN #"}, {457, 473, 209, DTF_BVOL, "VOL CHANGE"},
        {457, 473, 223, DTF_BTEMPO, "TEMPO CHANGE"}, {457, 473, 236, DTF_BINS, "INSERT"}, {457, 473, 250, DTF_BDEL, "DELETE"}};
    static const int16_t TREE[5] = {197, 211, 224, 238, 251};
    uint32_t i;
    dt_crop(330);
    dfn_center(330);
    dfn_frames(330, 643, 852);
    dfn_key(373, 92, 0);
    dfn_key(453, 263, 0);
    dt_tiny(dt_px(424), dt_py(111) - 2, "SELECT", grey(216));
    dt_tiny(dt_px(476) + 6, dt_py(111) - 2, "SONG", grey(216));
    dt_tiny(dt_px(519) + 5, dt_py(111) - 2, "FUNCTIONS", grey(216));
    dt_tiny(dt_px(507), dt_py(284) - 2, "ENTER", grey(216));
    dt_vline(429, 188, 251);
    for (i = 0; i < 5u; i++)
        dt_hline(429, 452, TREE[i]);
    for (i = 0; i < 9u; i++)
        dfn_row(L[i].led, L[i].text, L[i].v, ui.dt_fn == L[i].f || (L[i].f == DTF_BUILD && ui.dt_fn >= DTF_BPAT), L[i].s);
    dfn_tags();
    dt_crop_end();
}
/* a Channel page: the faceplate's lower row, closer: PER INSTRUMENT, the channel's frame beside it, at one scale for all six so
 * VOLUME and TUNING stay put from page to page, the two displays over them; its keys the FM-1's piano keys', lit as they are;
 * the drum selected, its LED lit */
#define DCH_ACTIVE_G 64                      /* the active channel's plate (the rest: DT_FACE_G) */
#define DT_DROP_HOLD_MS 1000u                /* a knob's last turn till the header goes back up (they're endless: no letting go to see) */
#define DT_DROP_MS 150u                      /* its way, either way */
static const uint8_t DCH_AWAY[5] = {EN_PRESET, EN_ALGO, EN_SELECT, EN_K1, EN_K2};   /* K3, K4: on the page */
static int dt_drop_step(uint32_t now)        /* a frame: 1 when the header moved */
{
    const uint32_t was = ui.dt_drop, dt = now - ui.dt_drop_at;
    int32_t at = (int32_t)was, step = (int32_t)(dt * 45u / DT_DROP_MS);
    uint32_t i;
    int on = 0;
    for (i = 0; DCH_PAGE(ui.page) && i < sizeof DCH_AWAY; i++)
        on |= ui.turned_at[DCH_AWAY[i]] && now - ui.turned_at[DCH_AWAY[i]] < DT_DROP_HOLD_MS;
    if (!DCH_PAGE(ui.page)) {
        ui.dt_drop = 0;
        return 0;
    }
    if (step < 1 && !(on ? was < 45u : was > 0u))
        return 0;
    if (step < 1)                            /* (too soon for a row: the next frame's) */
        return 1;
    ui.dt_drop_at = now;
    at = on ? at + step : at - step;
    ui.dt_drop = (uint8_t)clamp(at, 0, 45);
    return ui.dt_drop != was;
}
static int32_t dch_width(uint32_t c)         /* a channel's frame: 31 a key */
{
    int32_t i, n = 0;
    for (i = 0; i < (int32_t)NDT; i++)
        n += DT_CH[i] == c;
    return 31 * n + 5;
}
static void dch_draw(void)
{
    static const uint8_t BK[11] = PLAT_BLACK_KEYS;
    const uint32_t c = ui.page - PG_DCH1, lit = dt_lit();
    const uint16_t print = grey(216);
    char t[5] = "CH 1";
    int32_t i, k, x0, X, j = 0, top, low, ky, ly, tk;
    /* the faceplate's lower row, one scale both ways, from where HOME's camera lands (dt_open): the cut unseen */
    dt_ux0 = 151, dt_x0 = 9, dt_sx = 430, dt_vy0 = 409, dt_sy = 560;
    dt_y0 = 15 + (zoom.settle ? 13 * zoom.z / ZOOM_SETTLE_Z : 0);   /* (taller, the header's rows its own, centred on the plate; as the camera lands, from where HOME's row is) */
    top = dt_py(409), low = dt_py(642), ky = dt_py(540), ly = dt_py(605);
    cv_rect(0, 0, 240, pan_h, DT_FACE);  /* the plate alone, its left cheek: PER INSTRUMENT's end of the faceplate */
    dt_cheek(0, 0, 0, 5);
    dfn_box(dt_px(151), top, 105, low);
    dt_knob_at(33.0f, (float)top + 20.0f, 12.0f, (float)dt.vol[ui.dt_sel] / 15.0f, 150, 100, 1.0f, 1, 0);
    dt_knob_at(81.0f, (float)top + 20.0f, 12.0f, (float)dt.tune[ui.dt_sel] / 15.0f, 150, 100, 1.0f, 1, 0);
    tk = top + 20;
    silk_text(33, top + 34, "VOLUME", print);
    silk_text(81, top + 34, "TUNING", print);
    dt_tiny(57 - 27, top + 50, "PER INSTRUMENT", grey(190));
    cv_rect(23, top + 45, 1, 8, grey(190));  /* its bracket, up to VOLUME and TUNING */
    cv_rect(23, top + 52, 5, 1, grey(190));
    cv_rect(91, top + 45, 1, 8, grey(190));
    cv_rect(87, top + 52, 5, 1, grey(190));
    tag(33, tk, EN_K3);
    tag(81, tk, EN_K4);
    cv_rect(31, ky - 6, 5, 3, dq.run && !dt_blink() ? RGB(255, 40, 72) : RGB(96, 16, 32));   /* RUN's LED */
    dch_key(19, ky, dq.run && !dt_blink());
    dch_key(67, ky, ui.drum && ui.keys >> BK[0] & 1u);
    silk_text(36, ly, "RUN/STOP", print);    /* (each a little right of its key: clear of the frame, of each other) */
    silk_text(83, ly, "ACCENT", print);
    x0 = c == 5u ? 108 : 127;                /* (the faceplate's gap after PER INSTRUMENT; CH 6, the widest: nearer, to fit) */
    X = x0 + dch_width(c);
    if (c == 5u)
        dfn_box(x0, top, X, low);
    else {                                   /* the channels after it, their own widths: on until the screen's edge cuts one */
        int32_t w[NDTCH + 1], m = 1;
        w[0] = x0 + 1, w[1] = X;
        for (k = (int32_t)c + 1; k < (int32_t)NDTCH; k++, m++)
            w[m + 1] = w[m] + dch_width((uint32_t)k);
        dfn_chain(w, m, top + 1, low - 1);
    }
    {                                        /* the active channel: its plate a shade lighter, to its frame's inner curve */
        static const uint8_t IN[4] = {3, 2, 1, 0};
        const int32_t l_ = x0 + 2, r_ = c == 5u ? X - 2 : X - 1, t_ = top + 2, b_ = low - 2;
        int32_t y;
        for (y = t_; y < b_; y++) {
            const int32_t e = y - t_ < 4 ? y - t_ : b_ - 1 - y < 4 ? b_ - 1 - y : 4;
            const int32_t k = e < 4 ? IN[e] : 0;
            cv_rect(l_ + k, y, r_ - l_ - 2 * k, 1, grey(DCH_ACTIVE_G));
        }
    }
    t[3] = (char)('1' + c);
    silk_text((x0 + X) / 2, top + 5, t, print);
    for (i = 0; i < (int32_t)NDT; i++)
        if (DT_CH[i] == c) {
            const int32_t kx = x0 + 4 + 31 * j++, sel = i == (int32_t)ui.dt_sel;
            cv_rect(kx + 12, ky - 6, 5, 3, sel ? RGB(255, 40, 72) : RGB(96, 16, 32));
            dch_key(kx, ky, (int)(lit >> i & 1u));
            silk_text(kx + 14, ly, DT_SHORT[i], sel ? P_SILK : grey(170));
        }
    for (k = (int32_t)c + 1; k < (int32_t)NDTCH && X < 240; X += dch_width((uint32_t)k), k++) {   /* the ones after, as the faceplate has them */
        t[3] = (char)('1' + k);
        j = 0;
        for (i = 0; i < (int32_t)NDT; i++)
            if (DT_CH[i] == (uint32_t)k) {
                const int32_t kx = X + 4 + 31 * j++;
                cv_rect(kx + 12, ky - 6, 5, 3, RGB(96, 16, 32));
                dch_key(kx, ky, (int)(lit >> i & 1u));
                silk_text(kx + 14, ly, DT_SHORT[i], grey(170));
            }
        silk_text(X + dch_width((uint32_t)k) / 2, top + 5, t, print);
    }
    for (i = 0; i < (int32_t)sizeof DCH_AWAY; i++)   /* (the camera stays out: the header says, dt_drop_step) */
        if (zoom.k == DCH_AWAY[i] + 1u)
            zoom.k = 0;
    if (ui.dt_drop) {                        /* a knob with none here turning: the header down over the plate, to say */
        const int32_t d = (int32_t)ui.dt_drop - 45;
        cv_oy += d;
        dt_head_top();
        cv_rect(0, 45, 240, 1, RGB(0, 0, 0));
        cv_oy -= d;
    }
    dt_crop_end();
}
/* FX again: plates with more to read than the faceplate shows */
static void dinfo_line(int32_t y, const char *a, const char *b)
{
    print_c(90, y, a, grey(36));
    print_c(160, y, b, grey(36));
}
static void dpinfo_draw(void)
{
    const dq_pat_t *p = &dqm.pat[ui.dt_pat < DQ_NPAT ? ui.dt_pat : 0];
    char t[14], n[6];
    plate("DRUM SOMETHING");
    dymo(120, 30, "PATTERN INFO", RGB(235, 235, 235));
    t[0] = 0;
    int_text(ui.dt_pat, t);
    dinfo_line(44, "PATTERN", t);
    t[0] = 0;
    int_text(p->num, n), text_cat(t, n), text_cat(t, "/"), int_text(DQ_BEAT[p->beat], n), text_cat(t, n);
    dinfo_line(55, "TIME", t);
    int_text((int32_t)(p->len / dq_bar(p)), t);
    if (p->len % dq_bar(p)) {                /* (appended in another time signature: a part of a bar, in tenths) */
        const char tenth[3] = {'.', (char)('0' + p->len % dq_bar(p) * 10u / dq_bar(p)), 0};
        text_cat(t, tenth);
    }
    dinfo_line(66, "BARS", t);
    t[0] = 0;
    text_cat(t, "1/"), int_text(DQ_EC[p->ec], n), text_cat(t, n);
    dinfo_line(77, "GRID", t);
    t[0] = 0;
    int_text(DQ_SWING[p->swing], n), text_cat(t, n), text_cat(t, "%");
    dinfo_line(88, "SWING", t);
    int_text(p->n, t);
    dinfo_line(99, "HITS", t);
    t[0] = 0;
    int_text((int32_t)dt_mem_free(), n), text_cat(t, n), text_cat(t, "%");
    dinfo_line(110, "MEMORY FREE", t);
}
static void dsinfo_draw(void)
{
    const uint32_t song = dq.run && dq.in_song ? dq.song : ui.dt_song < DS_NSONG ? ui.dt_song : 0u;
    const ds_song_t *t = &dsm.s[song];
    const int32_t at = dq.run && dq.in_song ? (dq.sstep ? dq.sstep - 1 : 0) : ui.dt_fn >= DTF_BPAT ? ui.dt_step : 0;
    const int32_t from = at > 2 ? at - 2 : 0;
    char w[8], n[6];
    int32_t i;
    plate("DRUM SOMETHING");
    dymo(120, 30, "SONG INFO", RGB(235, 235, 235));
    w[0] = 0;
    text_cat(w, "SONG ");
    int_text((int32_t)song, n);
    text_cat(w, n);
    print_c(120, 48, w, grey(36));
    for (i = 0; i < 6; i++) {                /* the steps round the one it's on: each its number, what's there */
        const int32_t st = from + i, x = 22 + 33 * i;
        if (st < (int32_t)DS_NSTEP) {
            const uint32_t c = t->step[st];
            int_text(st, w);
            cv_rect(x, 68, 30, 44, st == at ? RGB(0, 0, 0) : grey(60));
            cv_text(x + 3, 70, &FONT_T, w, grey(190));
            w[0] = 0;
            if (c < DQ_NPAT + 1u)
                dt_two(w, c), w[2] = 0;
            else if (c == DS_END)
                text_cat(w, "END");
            else if (c == DS_EMPTY)
                text_cat(w, "--");
            else {
                text_cat(w, (c & 0xE0u) == DS_VOL ? "V" : "T");
                int_text(DS_VAL(c), n);
                text_cat(w, n);
            }
            cv_text(x + 3, 88, &FONT_XS, w, P_SILK);
            if (c == DS_END)
                break;
        }
    }
}
static void dt_box(uint32_t g)                /* page g's box on the drums' HOME: what its page shows, to its scale: the cut hardly seen */
{
    if (g >= PG_DCH1 && g <= PG_DCH6) {      /* (a Channel page: PER INSTRUMENT and that channel, the lower row) */
        zoom.hx = 56;                        /* (so HOME's lower row lands on the page's, at 2.3x: PER INSTRUMENT and CH 1 exact) */
        zoom.hy = 127;
    } else {
        zoom.hx = (int16_t)dt_px(g == PG_DSONG ? 591 : 904);
        zoom.hy = (int16_t)dt_py(203);
    }
    zoom.lc = 1.2f;
}
/* a section's button: its page, the camera going in on its box if from the drums' HOME */
static void dt_open(uint32_t g, uint32_t k)
{
    if (set.zoom_off || ui.page != PG_DHOME || zoom.home) {
        page_go(g);
        return;
    }
    zoom_keep(PG_DHOME);
    dt_box(g);
    zoom.g = (uint8_t)g;
    zoom.bk = (uint8_t)k;
    zoom.u = 0.0f;
    zoom.home = ZH_OPEN;
    ui.redraw = 1;
}
/* HOME from another page: from a section's, its button's way in backwards: HOME up close on the section, the camera out
 * to the whole panel; a dive's, back along its path; the rest (GLO's, the drums' plates: no way in) at once */
static void home_back(void)
{
    const uint32_t g = ui.page, h = mode_home();
    ui.turned_at[ui.last_enc] = 0;           /* (a knob just turned, a function just picked: not on HOME as it lands) */
    zoom.fn_at = 0;
    if (zoom.home == ZH_DIVE || zoom.home == ZH_PAGE || zoom.home == ZH_RISE) {
        zoom.home = ZH_RISE;
        return;
    }
    if (set.zoom_off || ui.rmi || (ui.b3 && g != PG_OBARS && g != PG_OVIB && g != PG_OTABS)
        || !(ui.drum ? DCH_PAGE(g) || g == PG_DPAT || g == PG_DSONG : PAGE_SEC[g] != SEC_GLO)) {
        page_go(h);
        return;
    }
    if (ui.drum)
        dt_box(g);
    else if (ui.b3)                          /* (the organ's: its page's section on its HOME) */
        o_sect(g, &zoom.hx, &zoom.hy, &zoom.lc);
    else
        home_sect(g, &zoom.hx, &zoom.hy, &zoom.lc);
    zoom_keep(h);
    page_go(h);
    zoom.u = 1.0f;
    zoom.home = ZH_CLOSE;
    ui.map_until = 0;                        /* (its controls' map: as it lands) */
}
/* DRUM MODS: what the 400 hasn't, on a plate as the synth's mods (one so far) */
static void dmod_draw(void)
{
    plate("DRUM SOMETHING");
    dymo(120, 30, "DRUM MODS", RGB(235, 235, 235));
    mod_knob(70, 86, 20, set.dswing_lock != 0u, 1, 0u, EN_K3, "SWING LOCK", OFF_ON[set.dswing_lock != 0u]);
    mod_knob(170, 86, 20, !set.dtrans_off, 1, 0u, EN_K4, "TRANSPORT", OFF_ON[!set.dtrans_off]);
}
static void zoom_dt_cc(uint32_t cc)          /* a drum's CC (dt_cc): its channel's page, its knob */
{
    const uint32_t vol = cc >= DT_CC_VOL, d = cc - (vol ? DT_CC_VOL : DT_CC_TUNE), c = DT_CH[d];
    const int32_t x = dt_px(DT_CH_U[c]), X = dt_px(DT_CH_U[c + 1u]), h = dt_py(642) - dt_py(409);   /* (its channel's box) */
    zoom.dnew = (uint8_t)d;
    zoom_dive(PG_DHOME, PG_DCH1 + c, vol ? EN_K3 : EN_K4, 0, (int16_t)((x + X) / 2), (int16_t)(dt_py(409) + h / 2),
              fm_log2f(fm_minf(fm_minf(240.0f / (float)(X - x), (float)TALL_H / (float)h), 6.0f)));
}
static void zoom_dt_tempo(void)             /* the drums' HOME's K1, the tempo: in on its two displays and keypad, the SEQ
                                              * page's (PATTERN's) left box */
{
    const int32_t x = dt_px(643), X = dt_px(852), y = dt_py(57), h = dt_py(350) - y;
    zoom.dnew = ui.dt_sel;
    zoom_dive(PG_DHOME, PG_DPAT, EN_K1, 0, (int16_t)((x + X) / 2), (int16_t)(y + h / 2),
              fm_log2f(fm_minf(fm_minf(240.0f / (float)(X - x), (float)TALL_H / (float)h), 6.0f)));
}
static void dhome_draw(void)
{
    static const int16_t FRAME[13][5] = {                   /* (the last: its corners' wider arc) */
        {166, 57, 318, 205, 1}, {166, 205, 318, 350, 1}, {330, 57, 643, 350, 0}, {643, 57, 852, 350, 0},
        {852, 56, 1166, 350, 0}, {1180, 56, 1348, 350, 1},  /* cassette, tempo, song, display, pattern, volumes */
        {151, 409, 364, 642, 0}, {415, 409, 487, 642, 0}, {487, 409, 630, 642, 0}, {630, 409, 773, 642, 0},
        {773, 409, 916, 642, 0}, {916, 409, 1059, 642, 0}, {1059, 409, 1348, 642, 0}};   /* per instrument, CH1 .. CH6 */
    static const int16_t UKEY[7][2] = {{183, 119}, {255, 119}, {183, 263}, {255, 263}, {373, 92}, {453, 263}, {896, 92}};
    static const int16_t LED[21][2] = {
        {204, 107}, {276, 108}, {195, 519},                 /* cassette's, per instrument's */
        {429, 141}, {429, 154}, {429, 168}, {429, 182}, {457, 195}, {457, 209}, {457, 223}, {457, 236}, {457, 250},
        {950, 141}, {950, 155}, {978, 168}, {979, 183}, {951, 196}, {951, 210}, {951, 223}, {951, 237}, {951, 250}};
    static const int16_t INST[NDT] = {422, 495, 566, 638, 709, 781, 852, 924, 995, 1067, 1138, 1211, 1283};
    static const int16_t TREE[5] = {197, 211, 224, 238, 251};   /* BUILD MODE's lines */
    static const char PAD[] = "123456789<0>";
    static const uint8_t BK[11] = PLAT_BLACK_KEYS;
    const uint32_t lit = dt_lit(), fl = ui.dt_fn < DTF_SONG ? 12u + ui.dt_fn : 3u + (ui.dt_fn - DTF_SONG);
    char l[3], r[3];
    int32_t i;
    dt_digits(l, r);
    dt_head(1);                                  /* the name, the two displays; under them the plate */
    for (i = 0; i < 13; i++)
        dt_frame(FRAME[i][0], FRAME[i][1], FRAME[i][2], FRAME[i][3], FRAME[i][4]);
    dt_vline(429, 188, 285);                     /* BUILD MODE's and RECORD MODE's lines */
    for (i = 0; i < 5; i++)
        dt_hline(429, 452, TREE[i]);
    dt_hline(429, 452, 285);
    dt_vline(951, 161, 183);
    dt_hline(951, 975, 169);
    dt_hline(951, 975, 183);
    dt_vline(195, 487, 498);                     /* PER INSTRUMENT's, CYMBAL's, HI HAT's brackets */
    dt_hline(195, 205, 498);
    dt_vline(321, 487, 498);
    dt_hline(314, 321, 498);
    dt_vline(809, 608, 621);
    dt_hline(809, 819, 621);
    dt_vline(879, 610, 621);
    dt_hline(873, 879, 621);
    dt_vline(950, 606, 620);
    dt_hline(950, 965, 620);
    dt_vline(1024, 606, 620);
    dt_hline(1012, 1024, 620);
    dt_print();
    dt_logo();
    for (i = 0; i < 7; i++)
        dt_ukey(UKEY[i][0], UKEY[i][1]);
    for (i = 0; i < 21; i++)                     /* (the function picked, BUILD MODE's own over it; RUN's) */
        dt_led(LED[i][0], LED[i][1], (uint32_t)i == fl || (i == 6 && ui.dt_fn >= DTF_BPAT) || (i == 2 && dq.run && !dt_blink()));
    for (i = 0; i < 12; i++)                     /* the keypad: 1-9, then left, 0, right */
        dt_gkey(676 + 55 * (i % 3), 133 + 54 * (i / 3) + (i / 3 == 3), PAD[i]);
    dt_small(660, l);
    dt_small(770, r);
    for (i = 0; i < 11; i++) {                   /* the volumes' scales: a dot for each number, 0..10 */
        int32_t x, y;
        pt_at(dt_px(1276), dt_py(120), 8, ((float)i / 10.0f - 0.5f) * (FM_PI * 5.0f / 3.0f), &x, &y);
        cv_pset(x, y, grey(200));
        pt_at(dt_px(1276), dt_py(260), 8, ((float)i / 10.0f - 0.5f) * (FM_PI * 5.0f / 3.0f), &x, &y);
        cv_pset(x, y, grey(200));
    }
    dt_knob(1276, 120, dt.metro * 10 / 127, 178, 78, 0.5f, -2, 1);   /* METRONOME, MASTER; VOLUME, TUNING (lit from their
                                                                      * other side), the drum selected's */
    dt_knob(1276, 260, dt.master * 10 / 127, 178, 78, 0.5f, -2, 1);
    dt_knob(180, 453, dt.vol[ui.dt_sel] * 10 / 15, 150, 100, 1.0f, 1, 0);
    dt_knob(309, 453, dt.tune[ui.dt_sel] * 10 / 15, 150, 100, 1.0f, 1, 0);
    dt_bkey(168, 530, dq.run && !dt_blink());                 /* RUN/STOP, ACCENT (its key held) */
    dt_bkey(289, 530, ui.drum && ui.keys >> BK[0] & 1u);
    for (i = 0; i < (int32_t)NDT; i++)
        dt_bkey(INST[i], 530, (int)(lit >> i & 1u));
    tag(dt_px(1276), dt_py(120), EN_K2);          /* (the encoders on the panel, Knob Zoom's aims: dt_kmap's) */
    tag(dt_px(1276), dt_py(260), EN_SELECT);
    tag(dt_px(180), dt_py(453), EN_K3);
    tag(dt_px(309), dt_py(453), EN_K4);
    tag(dt_px(242), dt_py(278), EN_K1);           /* TEMPO's box */
    tag_note("Turn: tempo");
    dt_tag_preset();
}

static void head_draw(void)                  /* the section tabs (each page's panel under them) */
{
    int32_t x;
    uint32_t i;
    cv_begin(240, 20, P_BG);
    for (i = 0; i < NSEC; i++) {
        int on = PAGE_SEC[ui.page] == i, run = !ui.drum && ((i == SEC_ARP && patch.arp_on) || (i == SEC_SEQ && (seq_playing() || seq_rec)));
        int32_t w = TAB_X(i + 1) - TAB_X(i) - 1;
        x = TAB_X(i);
        cv_rect(x, 1, w, 17, on ? P_BAR : P_CARD);   /* (the one you're in: the bars' cyan, its name white) */
        cv_text(x + (w - text_w(&FONT_XS, SEC_NAME[i])) / 2, 2, &FONT_XS, SEC_NAME[i],
                on ? P_SILK : run ? P_CYAN : P_LABEL);
    }
    cv_blit(0, 0);
}

/* the randomizer at work, RFX_MS over the panel, on top of everything on it (HOME's scope waits: app_tick): a card, its four knobs whirling and stopping one after another at
 * random, a strip of label tape whose letters tumble until each lands on RANDOMIZE (cyan once they all have) */
#define RFX_MS 1000u
static uint32_t rfx_hash(uint32_t a, uint32_t b) { return ((a ^ b * 0x9E3779B9u) * 2654435761u) >> 8; }
static void rfx_draw(void)
{
    static const char W[] = "RANDOMIZE";
    const uint32_t t = plat_ms() - rfx_at;
    const int32_t w = 156, h = 76, x = 120 - w / 2, y = 80 - h / 2;   /* (the same place on every page: the screen's
                                                                        * y 100) */
    char s[sizeof W];
    uint32_t i;
    if (!rfx_at || t >= RFX_MS)
        return;
    cv_rect(x - 1, y - 1, w + 2, h + 2, P_CYAN);
    cv_rect(x, y, w, h, RGB(16, 20, 24));
    for (i = 0; i < 4u; i++) {               /* each knob swings to and fro, fast, till its turn to stop */
        const uint32_t ph = (t * (5u + i) / 4u + i * 37u) % 128u;
        const int stop = t >= 280u + 130u * i;
        bs2_knob(x + 30 + 32 * (int32_t)i, y + 28, 12, stop ? (int32_t)(rfx_hash(rfx_seed, i) % 64u)
                 : (int32_t)(ph < 64u ? ph : 127u - ph), 63, stop ? 0u : KF_LIT);
    }
    for (i = 0; i + 1u < sizeof W; i++)      /* the letters: at random, 25 times a second, till each lands */
        s[i] = t >= 300u + 60u * i ? W[i] : (char)('A' + rfx_hash(t / 40u, i) % 26u);
    s[i] = 0;
    dymo(120, y + 54, s, t >= 300u + 60u * (sizeof W - 2u) ? P_CYAN : RGB(235, 235, 235));
}

/* the camera between two HOMEs: band i of the panel, its rows s down the last mode's HOME with the next one's under it
 * (round: the synth's, the drums', the RMI's, the synth's) */
#define MPAN_MS 450u
static void mpan_home(uint32_t m)            /* mode m's HOME, drawn as though it were up */
{
    ui.drum = (uint8_t)(m == 1u), ui.rmi = (uint8_t)(m == 2u || m == 3u), ui.se = (uint8_t)(m == 3u);
    ui.b3 = (uint8_t)(m == 4u), ui.mix = (uint8_t)(m == 5u);
    ui.page = (uint8_t)mode_home();
    if (m == 5u)
        mix_draw();
    else if (m == 1u)
        dhome_draw();
    else if (m == 2u)
        rhome_draw();
    else if (m == 4u)
        ohome_draw();
    else if (m == 3u)
        shome_draw();
    else
        home_draw();
}
static void mpan_band(uint32_t i)
{
    const uint32_t page = ui.page, drum = ui.drum, rm = ui.rmi, se = ui.se, b3 = ui.b3, mx = ui.mix, to = mode_ix();
    const float u = fm_clampf((float)(plat_ms() - ui.mpan_at) / (float)MPAN_MS, 0.0f, 1.0f), e = u * u * (3.0f - 2.0f * u);
    const int32_t s = (int32_t)((float)TALL_H * e + 0.5f), top = (int32_t)i * (TALL_H / 2) + s;
    if (top < TALL_H) {
        cv_oy = -top;
        mpan_home(ui.mpan_from);
    }
    if (top + TALL_H / 2 > TALL_H) {
        cv_oy = TALL_H - top;
        cv_rect(0, 0, 240, TALL_H, P_BG);
        mpan_home(to);
    }
    ui.page = (uint8_t)page, ui.drum = (uint8_t)drum, ui.rmi = (uint8_t)rm, ui.se = (uint8_t)se, ui.b3 = (uint8_t)b3;
    ui.mix = (uint8_t)mx;
    ntags = 0;                               /* (the controls' labels: when it lands) */
}

#include "bs2_organ.c"                    /* the organ's presets, pages and buttons */

static void panel_draw(void)                 /* the page's section panel, from under the tabs: in two halves (the
                                              * canvas holds 144 rows); through Knob Zoom's camera (zoom_blow) */
{
    uint32_t i, step = 0, x16 = 0, y16 = 0;
    pop_now.v[0] = 0, pop_now.h = 0;         /* (what turns: the tags find it again) */
    pan_h = RND_PAGE(ui.page) ? RND_H : TALL_H;
    pr_font = RND_PAGE(ui.page) ? &FONT_XS : &FONT_T;
    if (zoom.z && zoom.pg == ui.page && !ui.mpan_at) {   /* (the window: around the focus, inside the panel) */
        step = (256u << 16) / (256u + (uint32_t)zoom.z);
        x16 = (uint32_t)clamp(((int32_t)zoom.x << 16) - (int32_t)(120u * step), 0, (int32_t)((240u << 16) - 240u * step));
        y16 = (uint32_t)clamp(((int32_t)zoom.y << 16) - (int32_t)(pan_h / 2u * step), 0,
                              (int32_t)((pan_h << 16) - pan_h * step));
    }
    for (i = 0; i < 2u; i++) {
        const uint32_t sy16 = y16 + i * (pan_h / 2u) * step;   /* (this half's first row in the window) */
        cv_begin(240, pan_h / 2, P_BG);
        cv_oy = step ? -(int32_t)(sy16 >> 16) : -(int32_t)i * (pan_h / 2);
        ntags = 0;
        if (ui.mpan_at)
            mpan_band(i);
        else if (ui.page == PG_FX)
            mixer_draw();
        else if (ui.page == PG_TUNE || ui.page == PG_FMOD)
            filters_draw();
        else if (ui.page == PG_AENV)
            env_draw();
        else if (ui.page == PG_MENV)
            trig_draw();
        else if (ui.page == PG_EMOD || ui.page == PG_LFO2 || ui.page == PG_XMOD || ui.page == PG_AMOD || ui.page == PG_ATOUCH
                 || ui.page == PG_WHEELS)
            mod_draw();
        else if (ui.page == PG_NAME)
            name_draw();
        else if (ui.page == PG_RVIEW)
            rview_draw();
        else if (ui.page == PG_RSEL)
            rsel_draw();
        else if (ui.page == PG_RHOME)
            rhome_draw();
        else if (ui.page == PG_SHOME)
            shome_draw();
        else if (MIX_PAGE(ui.page))
            mix_draw();
        else if (ui.page == PG_SIN || ui.page == PG_SECHO)
            se_close_draw();
        else if (ui.page == PG_SVOICE)
            svoice_draw();
        else if (ui.page == PG_SMOD || ui.page == PG_STAPE)
            mod_draw();
        else if (ui.page == PG_SSEND)
            ssend_draw();
        else if (ui.page == PG_ARP)
            arp_draw();
        else if (ui.page == PG_SEQ)
            seq_draw();
        else if (ui.page == PG_EFX)
            effects_draw();
        else if (ui.page == PG_PATCH)
            master_draw();
        else if (ui.page == PG_HOME)
            home_draw();
        else if (ui.page == PG_DHOME)
            dhome_draw();
        else if (DCH_PAGE(ui.page))
            dch_draw();
        else if (ui.page == PG_DMOD)
            dmod_draw();
        else if (ui.page == PG_DPAT)
            dpat_draw();
        else if (ui.page == PG_DSONG)
            dsong_draw();
        else if (ui.page == PG_DPINFO)
            dpinfo_draw();
        else if (ui.page == PG_DSINFO)
            dsinfo_draw();
        else if (ui.page == PG_DROOM)
            droom_draw();
        else if (ui.page == PG_LFO1)
            lfos_draw();
        else if (ui.page == PG_GMIDI || ui.page == PG_GCC)
            glo_chan_draw();
        else if (ui.page == PG_GCONN)
            glo_conn_draw();
        else if (ui.page == PG_GCLK)
            glo_clock_draw();
        else if (ui.page == PG_GAUD)
            glo_audio_draw();
        else if (ui.page == PG_GCTL)
            glo_keys_draw();
        else if (ui.page == PG_GDISP)
            glo_disp_draw();
        else if (ui.page == PG_GDUMP)
            glo_dump_draw();
        else if (ui.page == PG_GMO)
            glo_motion_draw();
        else if (ui.page == PG_OHOME)
            ohome_draw();
        else if (ui.page == PG_OBARS)
            obars_draw();
        else if (ui.page == PG_OTABS || ui.page == PG_OVIB)
            ocheek_draw(ui.page == PG_OTABS);
        else if (ui.page == PG_OLES)
            oles_draw();
        else if (ui.page == PG_GRND)
            rnd_seed_draw();
        else if (ui.page == PG_RPAT)
            rnd_patch_draw();
        else if (ui.page == PG_RTRK)
            rnd_tracks_draw();
        else
            osc_draw();
        if (step)
            zoom_blow(x16, sy16 & 0xFFFFu, step);
        cv_oy = -(int32_t)i * (pan_h / 2);   /* (over the camera's view, unzoomed) */
        tags_draw_at(x16, y16, step);        /* (the tags at the screen's size, where the camera has their controls) */
        rfx_draw();
        cv_blit(0, 20 + i * (pan_h / 2));
    }
    pr_font = &FONT_T;
}

static uint32_t o_up_roll(void)              /* the keys the organ's upper manual plays, lit on its own roll over the
                                              * footer's (ORGAN HOME's and DRAWBARS'), not on the footer's: the
                                              * footer's the lower manual's */
{
    return key_inst() == KI_ORGAN && ui.b3 && (ui.page == PG_OHOME || ui.page == PG_OBARS) ? ui.okeys & ~ui.olow & ui.keys
                                                                                          : 0u;
}
static void key_cell(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t k, uint16_t off)
{
    int32_t v, p;
    cv_rect(x, y, w, h, off);
    if (!(ui.keys >> k & 1u) || (o_up_roll() >> k & 1u)) {              /* not pressed: its note held all the same (MIDI in), filled */
        if (ui.lit >> k & 1u)
            cv_rect(x, y, w, h, P_CYAN);
        return;
    }
    v = (ui.vel[k] * h + 126) / 127;
    p = (ui.prs[k] * h + 126) / 127;
    cv_rect(x, y + h - v, w, v, P_CYAN);
    if (p)
        cv_rect(x + 2, y + h - p, w - 4, p, P_TEXT);
}

/* the battery under OCT: three bars (red, empty: none), a bolt on USB power (no charge line: charging or not), the
 * outline grey until the first reading */
static void battery_draw(int32_t x, int32_t y)
{
    int b = plat_battery(), i;
    uint16_t c = b < 0 ? P_EDGE : b == 0 ? P_LEDON : P_LABEL;
    cv_rect(x, y, 18, 1, c);
    cv_rect(x, y + 8, 18, 1, c);
    cv_rect(x, y, 1, 9, c);
    cv_rect(x + 17, y, 1, 9, c);
    cv_rect(x + 18, y + 3, 2, 3, c);
    if (b == 4) {                            /* a bolt */
        cv_line(x + 11, y + 2, x + 7, y + 4, P_CYAN);
        cv_line(x + 7, y + 4, x + 11, y + 4, P_CYAN);
        cv_line(x + 11, y + 4, x + 7, y + 6, P_CYAN);
        return;
    }
    for (i = 0; i < b && i < 3; i++)
        cv_rect(x + 2 + 5 * i, y + 2, 4, 5, P_CYAN);
}
/* what the footer shows of Bluetooth and the battery: a change redraws it */
static uint32_t ble_batt(void)
{
    return (uint32_t)(plat_ble_connected() | plat_ble_device() << 1 | (plat_battery() + 1) << 4);
}

static void keys_draw(void)                  /* the keys; the octave, the slot, the tempo, the volume; the battery,
                                              * Bluetooth, MIDI in, what plays */
{
    char t[24];
    uint32_t i, pct = plat_master() * 100u / 4096u;
    int32_t x;
    static const uint8_t WK[16] = PLAT_WHITE_KEYS, BK[11] = PLAT_BLACK_KEYS;
    /* black above white: a held key fills to its velocity (cyan), its pressure over that (white); a key whose note
     * MIDI in holds, all cyan */
    enum { KX = (240 - (16 * 14 - 1)) / 2 }; /* (the sixteen white keys in the middle: 8 px each side, as HOME_L) */
    cv_begin(240, 60, P_BG);
    for (i = 0; i < 16u; i++)
        key_cell(KX + (int32_t)i * 14, 14, 13, 14, WK[i], P_KEYW);
    for (i = 0; i < 11u; i++) {
        static const uint8_t AT[11] = {0, 1, 2, 4, 5, 7, 8, 9, 11, 12, 14};   /* the white key each one follows */
        cv_rect(KX + (int32_t)AT[i] * 14 + 7, 0, 13, 13, P_EDGE);
        key_cell(KX + (int32_t)AT[i] * 14 + 8, 0, 11, 12, BK[i], P_KEYB);
    }
    octave_text(t);
    pop_shown = pop_now;
    if (pop_now.v[0] || pop_now.h)           /* a control turning: its value and hint, here off the panel */
        pop_pill(6, pop_now.v, pop_now.h);
    else if (ui.hint_until && ui.hint)       /* a button's hint: on the keys, its middle where black meets white (off
                                              * the panel's controls and their hints) */
        hint_pill(120, 6, ui.hint);
    cv_text(4, 31, &FONT_XS, "OCT", P_LABEL);
    cv_text(30, 31, &FONT_XS, t, P_CYAN);
    slot_text(t + 1);
    t[0] = 'P';
    x = cv_text(64, 31, &FONT_XS, t, P_TEXT);
    if (set_dirty)                           /* not saved yet */
        cv_text(x + 2, 31, &FONT_XS, "*", P_CYAN);
    int_text(arp_tempo(), t);                /* the tempo: lit while the arp or the sequencer plays */
    x = cv_text(102, 31, &FONT_XS, t, patch.arp_on || seq_playing() ? P_CYAN : P_TEXT);
    cv_text(x + 4, 31, &FONT_XS, "BPM", P_LABEL);
    if (afx_on)                              /* each key its own sound */
        cv_text(150, 31, &FONT_XS, "AFX", P_AFX);
    cv_text(178, 31, &FONT_XS, "VOL", P_LABEL);
    int_text((int32_t)pct, t);
    text_cat(t, "%");
    cv_text(204, 31, &FONT_XS, t, P_CYAN);
    battery_draw(5, 49);
    x = 30;
    if (FM1B_BLE)                            /* Bluetooth: grey while it waits, lit while a computer is connected */
        x = cv_text(x, 45, &FONT_XS, "BLE", plat_ble_connected() ? P_CYAN : P_EDGE) + 6;
    if (FM1B_BLE_CENTRAL)                    /* a Bluetooth MIDI device: lit while connected */
        cv_text(x, 45, &FONT_XS, "DEV", plat_ble_device() == BLE_DEV_READY ? P_CYAN : P_EDGE);
    if (midi_count) {                        /* the last MIDI message in, and where from */
        char h[9];
        const char *port = midi_in_text(h);
        cv_text(82, 45, &FONT_XS, port, P_CYAN);
        cv_text(106, 45, &FONT_XS, h, P_TEXT);
    }
    t[0] = 0;                                /* what plays the keys, at the right: recording (its steps so far), the
                                              * sequencer, the arp */
    text_cat(t, ui.drum ? "DRUMS" : seq_rec ? "SEQ REC " : seq_playing() ? "SEQ PLAY"
                : patch.arp_on ? "ARP " : "ARP OFF");
    if (seq_rec && !ui.drum) {               /* (Drum Something's mode: its name alone, till its sequencer) */
        int_text(ui.rec_n, t + 8);
        text_cat(t, "/32");
    } else if (patch.arp_on && !seq_playing() && !ui.drum)
        text_cat(t, ARP_NAME[patch.arp_mode]);
    if (ui.klock) {                          /* the keys locked (HOME held): to whom, over it */
        t[0] = 0;
        text_cat(t, "LOCK ");
        text_cat(t, KI_NAME[ui.klock - 1u]);
    }
    if (mo.rec || mo.len) {                  /* the motion recorder, over it: recording (red) or its loop playing, the bar */
        t[0] = 0;
        text_cat(t, mo.rec && !mo_run ? "MOTION WAIT" : mo.rec ? "MOTION REC " : "MOTION ");
        if (mo_run || !mo.rec) {
            int_text((int32_t)mo_bar(), t + __builtin_strlen(t));
            if (mo.len) {
                text_cat(t, "/");
                int_text((int32_t)(mo.len / MO_BAR), t + __builtin_strlen(t));
            }
        }
        cv_text(236 - text_w(&FONT_XS, t), 45, &FONT_XS, t, mo.rec ? RGB(240, 70, 60) : P_CYAN);
    } else
        cv_text(236 - text_w(&FONT_XS, t), 45, &FONT_XS, t, seq_rec || seq_playing() || patch.arp_on ? P_CYAN : P_LABEL);
    cv_blit(0, 180);
}

static void draw(void)
{
    head_draw();
    panel_draw();
    if (!RND_PAGE(ui.page))                  /* (the RND pages': the whole screen under the tabs) */
        keys_draw();
}

/* what a section's picture shows moving (an envelope's stage, an LFO, the arp's or sequencer's step): its panel
 * drawn again when this changes */
static uint32_t live(void)
{
    switch (ui.page) {
    case PG_MHOME:
    case PG_MMAS: {                          /* (the meter's needle, a step of its sweep, 20 times a second at most; the
                                              * FM-1's volume: each frame a whole page drawn is time the buttons wait) */
        static uint32_t at, was;
        if (plat_ms() - at >= (mirroring() ? (ovl_p > OVL_MIRROR_BUSY ? 500u : 150u) : 50u)) {   /* (a viewer watching:
                                              * a third as often; a busy render too: 2 a second) */
            const uint32_t dt = plat_ms() - at;
            at = plat_ms();
            mx_meter_step(dt);
            was = (uint32_t)(fm_clampf(1.0f - lim_g, 0.0f, 1.0f) * 60.0f) | (uint32_t)plat_master() >> 6 << 8
                  | mx_meter_seg[0] << 20 | mx_meter_seg[1] << 26;
        }
        return was;
    }
    case PG_AENV:
        return ui.env_sel == 1u ? voice.menv.stage : voice.amp.stage;
    case PG_LFO1:                            /* (its wave LEDs blink as the LFOs go) */
        return plat_ms() / 50u;              /* 20 times a second */
    case PG_ARP:
        return (eng.src == SRC_ARP || eng.src == SRC_SEQ ? eng.rpos % RHY_STEPS + 1u : 0u)
               | (uint32_t)ext_clock() << 7 | (uint32_t)arp_tempo() << 8;   /* (TEMPO: MIDI clock's as it moves) */
    case PG_SEQ:
        return eng.src == SRC_SEQ ? eng.rpos + 1u : 0u;
    case PG_DHOME:                           /* (the keys lit, a moment after each hit; ACCENT) */
    case PG_DCH1:
    case PG_DCH2:
    case PG_DCH3:
    case PG_DCH4:
    case PG_DCH5:
    case PG_DCH6:
    case PG_DMOD:
    case PG_DPAT:
    case PG_DSONG:
    case PG_DPINFO:
    case PG_DSINFO:
        return dt_lit() | (ui.keys >> 1 & 1u) << 31 | (uint32_t)dt_blink() << 30 | (uint32_t)(dq.run != 0u) << 29
               | (uint32_t)(dq.full && plat_ms() / 300u % 2u) << 28;
    case PG_GCONN:
    case PG_GCLK:
        return (uint32_t)ext_clock() | (uint32_t)(eng.ext_age < EXT_HOLD) << 1 | (uint32_t)plat_ble_connected() << 2
               | (uint32_t)eng.ext_shown << 3;
    default:
        return 0;
    }
}

#ifndef PLAT_HOST                             /* the platform's screens (device/sys_text.c): the app's fonts, so FONT_S stays out */
static const felucca_font_t *app_sys_face(int face) { return face == SYS_BIG ? &APP_BIG_FONT : face == SYS_B ? &FONT_B : &FONT_XS; }
static int32_t app_sys_h(int face) { return app_sys_face(face)->h; }
static int32_t app_sys_w(int face, const char *s) { return text_w(app_sys_face(face), s); }
static void app_sys_text(int32_t x, int32_t y, int face, const char *s, uint16_t c) { cv_text(x, y, app_sys_face(face), s, c); }
#endif
#define SPLASH_SUB "Inspired by the Bass Station 2"
/* the splash's lines under the name: SPLASH_SUB's first, as the platform's splash has it; the rest in turn as the
 * block scrolls up a line at a time (splash_text), each come in where the first began: the instruments' and the
 * units' inspirations */
static const char *const SPLASH_LINES[] = {SPLASH_SUB, "Inspired by the Drumtraks 400", "Inspired by the RMI Electra-Piano 368X",
                                           "Inspired by the Hammond B-3", "Inspired by the Space Echo RE-201", "Inspired by the Acoustic 850"};
#define N_SPLASH_LINES (sizeof SPLASH_LINES / sizeof SPLASH_LINES[0])
/* the splash's ground: pure black, not the panel's matte black. The LCD keeps a faint shadow of the keys after long
 * hours of them (image retention), and a dark grey shows it; black hides it */
#define S_BG RGB(0, 0, 0)
static int splash_on;                        /* it is up (the host simulator never shows it) */

void app_splash(void)                       /* the platform's, on the panel's black and in its cyan */
{
    lcd_fill(0, 0, 240, 240, S_BG);
    cv_begin(240, APP_BIG_FONT.h, S_BG);
    cv_text((240 - text_w(&APP_BIG_FONT, APP_NAME)) / 2, 0, &APP_BIG_FONT, APP_NAME, P_CYAN);
    cv_blit(0, 92);
    cv_begin(240, FONT_XS.h, S_BG);          /* under it, in the names' grey */
    cv_text((240 - text_w(&FONT_XS, SPLASH_SUB)) / 2, 0, &FONT_XS, SPLASH_SUB, P_LABEL);
    cv_blit(0, 100 + APP_BIG_FONT.h);
    cv_begin(240, FONT_XS.h, S_BG);          /* the version, in the bottom right corner */
    cv_text(232 - text_w(&FONT_XS, VERSION_TEXT), 0, &FONT_XS, VERSION_TEXT, P_LABEL);
    cv_blit(0, 232 - FONT_XS.h);
    splash_on = 1;
}

/* the RND Synth Companion's splash, the whole screen: RND SYNTH, the RND Synth beside the FM-1 (rnd/splash.h:
 * bs2/rnd/make_splash.py, 256 colours), COMPANION, in the cyan, the three together in the middle */
#include "rnd/splash.h"
static void lz4_unpack(const uint8_t *s, uint8_t *d, uint32_t n)   /* an LZ4 block, n bytes out (ours: rnd/make_splash.py) */
{
    const uint8_t *const end = d + n;
    while (d < end) {
        const uint32_t t = *s++;
        uint32_t k = t >> 4, o;
        if (k == 15u)
            do
                k += *s;
            while (*s++ == 255u);
        while (k--)
            *d++ = *s++;
        if (d >= end)
            break;
        o = (uint32_t)s[0] | (uint32_t)s[1] << 8;
        s += 2;
        k = t & 15u;
        if (k == 15u)
            do
                k += *s;
            while (*s++ == 255u);
        for (k += 4u; k; k--, d++)
            *d = d[-(int32_t)o];
    }
}
static void rsplash_line(uint32_t y, const char *s, uint16_t c)   /* a line of the big print, centred */
{
    cv_begin(240, FONT_L.h, S_BG);
    cv_text((240 - text_w(&FONT_L, s)) / 2, 0, &FONT_L, s, c);
    cv_blit(0, y);
}
static void rsplash_draw(void)
{
    enum { GAP = 10, DX = 6 };               /* (DX: the devices right of the middle, as the FM-1's screen shows it: its
                                              * leftmost columns under the bezel) */
    const uint32_t y = (240u - RND_SPLASH_H - 2u * (FONT_L.h + GAP)) / 2u;
    uint32_t i;
    lcd_fill(0, 0, 240, 240, S_BG);
    rsplash_line(y, "RND SYNTH", P_CYAN);
    cv_begin(RND_SPLASH_W, RND_SPLASH_H, S_BG);
    {                                        /* unpacked into the canvas's own far end, then each pixel through the palette
                                              * from its start, as the panel takes it: each read before its place is written */
        const uint8_t *const b = (const uint8_t *)cv_px + 2u * RND_SPLASH_W * RND_SPLASH_H - RND_SPLASH_BYTES;
        lz4_unpack(RND_SPLASH, (uint8_t *)b, RND_SPLASH_BYTES);
        for (i = 0; i < RND_SPLASH_W * RND_SPLASH_H; i++) {
            const uint32_t v = b[i >> 1];
            cv_px[i] = RND_SPLASH_PAL[i & 1u ? v & 15u : v >> 4];
        }
    }
    cv_blit((240 - RND_SPLASH_W) / 2 + DX, y + FONT_L.h + GAP);
    rsplash_line(y + FONT_L.h + 2u * GAP + RND_SPLASH_H, "COMPANION", P_CYAN);
}

/* after the platform's start: the splash a while longer, a scope under the name whose wave morphs as the panel's OSC
 * WAVE steps (sine, triangle, saw, then a square whose width sweeps). Always SPLASH_SCOPE_MS, on the FM-1 and in the
 * emulator alike: the morph run in however long the splash had been up (as little as 0.4 s) blurred the waves */
#define SPLASH_HOLD_MS 700u                   /* the name and the first line, still, as the platform's splash */
#define SPLASH_STEP_MS 480u                   /* a line's scroll (SPLASH_MOVE_MS of it moving) and its hold (six lines
                                              * in the 3.8 s five took at 600) */
#define SPLASH_MOVE_MS 320u
#define SPLASH_SCOPE_MS (SPLASH_HOLD_MS + (N_SPLASH_LINES - 1u) * SPLASH_STEP_MS + 700u)   /* the last line, held */
#define SPLASH_PITCH ((int32_t)FONT_XS.h + 3)   /* a line's height, its gap under (six lines up: the name still on the
                                              * screen) */
/* the splash's text at ms in: the name at 92 and its lines under, the block up by a line's pitch each SPLASH_STEP_MS
 * (eased), a line shown once it has come up to where the first began; each line's strip redrawn only as it moves */
static void splash_text(uint32_t ms)
{
    static int32_t last = -1;
    const int32_t y1 = 100 + (int32_t)APP_BIG_FONT.h;   /* (the first line's row: app_splash's) */
    int32_t up = 0, i, y, bottom;
    if (ms >= SPLASH_HOLD_MS) {
        const uint32_t n = (ms - SPLASH_HOLD_MS) / SPLASH_STEP_MS, f = (ms - SPLASH_HOLD_MS) % SPLASH_STEP_MS;
        if (n >= N_SPLASH_LINES - 1u)
            up = (int32_t)(N_SPLASH_LINES - 1u) * SPLASH_PITCH;
        else {
            float a = f >= SPLASH_MOVE_MS ? 1.0f : (float)f / (float)SPLASH_MOVE_MS;
            a = a * a * (3.0f - 2.0f * a);
            up = (int32_t)n * SPLASH_PITCH + (int32_t)(a * (float)SPLASH_PITCH + 0.5f);
        }
    }
    if (up == last)
        return;
    last = up;
    cv_begin(240, y1 - 92, S_BG);            /* the name, its gap under */
    cv_text((240 - text_w(&APP_BIG_FONT, APP_NAME)) / 2, 0, &APP_BIG_FONT, APP_NAME, P_CYAN);
    cv_blit(0, 92 - up);
    bottom = y1 - up;
    for (i = 0; i < (int32_t)N_SPLASH_LINES; i++) {
        y = y1 + i * SPLASH_PITCH - up;
        cv_begin(240, (uint32_t)SPLASH_PITCH, S_BG);
        if (y <= y1)                         /* (come up to the first's row: shown) */
            cv_text((240 - text_w(&FONT_XS, SPLASH_LINES[i])) / 2, 0, &FONT_XS, SPLASH_LINES[i], P_LABEL);
        if (y >= y1 + SPLASH_PITCH)
            break;
        cv_blit(0, y);
        bottom = y + SPLASH_PITCH;
    }
    if (bottom < y1 + SPLASH_PITCH) {        /* (under the last: the rows it left) */
        cv_begin(240, (uint32_t)(y1 + SPLASH_PITCH - bottom), S_BG);
        cv_blit(0, bottom);
    }
}
static void boot_scope(float u)              /* the scope at u, 0..1 of the way through */
{
    static const uint8_t W[] = { WAVE_SINE, WAVE_TRI, WAVE_SAW, WAVE_PULSE };
    enum { SX = 20, SY = 164, SW = 200, SH = 48 };
    float pos = u * 3.999f, a = pos - fm_floorf(pos), pw = 0.5f + 0.4f * fm_sin_turns(u * 2.0f);
    uint32_t k = (uint32_t)pos, i;
    a = a * a * (3.0f - 2.0f * a);           /* each change eased */
    for (i = 0; i < SW; i++) {
        float ph = (float)i * 2.0f / (float)SW + u * 3.0f;
        ph -= fm_floorf(ph);
        level_col((int32_t)i, 0.85f * ((1.0f - a) * osc_naive(ph, W[k], pw) + a * osc_naive(ph, W[k < 3u ? k + 1u : 3u], pw)), SH);
    }
    cv_begin(SW, SH, S_BG);
    trace(0, 0, SW, SH, P_CYAN, P_CDIM);
    cv_blit(SX, SY);
}
void app_boot(void)
{
    uint32_t t0 = plat_ticks24(), t;
#ifdef PLAT_WEB
    return;                                  /* (the emulator's boot has no clock running: the platform's boot drawing the
                                              * splash, splash_on, would spin here for ever; app_frame plays it instead) */
#endif
    if (!splash_on)
        return;
    while ((t = (plat_ticks24() - t0) / (1000u * PLAT_TICKS_PER_US)) < SPLASH_SCOPE_MS) {
        uint32_t f = plat_ticks24();
        splash_text(t);
        boot_scope((float)t / (float)SPLASH_SCOPE_MS);
        while (plat_ticks24() - f < 16667u * PLAT_TICKS_PER_US)   /* ~60 frames/s, as the emulator's */
            ;
    }
    splash_on = 0;
}

/* the emulator: the platform shows no splash and its boot cannot wait, so the splash and its scope run here, a frame
 * at a time, before the panel */
#ifdef PLAT_WEB
static uint32_t web_splash_at;               /* plat_ms() when it went up; 0: done */
#endif

void app_ui_init(void)
{
    clk_hold = 0;                            /* (a restore over, done or not: the clock out again) */
    touch_on(1);                             /* velocity and pressure: the keys' readings on */
    lcd_fill(0, 0, 240, 240, P_BG);
    ui.redraw = 1;
#ifdef PLAT_WEB
    app_splash();
    web_splash_at = ms_stamp();
#endif
}

#define MIRROR_REDRAW_MS 1000u               /* the mirror's whole-screen redraws: one a second at most (the HOMEs move
                                              * all the time: asked up to each 50 ms, a whole screen each time; dropouts
                                              * heard with FM-1 Live after APP_REDRAW came in) */
void app_redraw(void)                        /* (APP_REDRAW: the screen mirror lost a part: the whole screen again,
                                              * header, panel and keys, at the next frame, a second apart at most) */
{
    static uint32_t at;
    ovl_mirror_at = plat_ms() | 1u;          /* (a viewer watching, the screen streaming: the guard's room the more) */
    if (plat_ms() - at < MIRROR_REDRAW_MS)
        return;
    at = plat_ms();
    ui.redraw = 1;
}
void app_frame(void)
{
    static uint32_t last_pct, lit_until, last_ble, last_midi, last_live, last_foot, scope_at, rfx_frame;
    static uint8_t splash_shown;             /* the RND splash drawn, while it's up */
    static int scope_was;
    static int32_t last_note = -1;
    uint32_t i, now = plat_ms(), pct = plat_master() * 100u / 4096u;
    int moved;
#ifdef PLAT_WEB
    if (web_splash_at) {                     /* the splash, then the panel */
        if (now - web_splash_at < SPLASH_SCOPE_MS) {
            splash_text(now - web_splash_at);
            boot_scope((float)(now - web_splash_at) / (float)SPLASH_SCOPE_MS);
            return;
        }
        web_splash_at = 0;
        splash_on = 0;
        lcd_fill(0, 0, 240, 240, P_BG);
        ui.redraw = 1;
    }
#endif
    input();
    speak();
    now = plat_ms();                         /* (what input just stamped: not after now) */
    if (voice_note != last_note) {           /* the note in the header: the arp's and the sequencer's change alone */
        last_note = voice_note;
        ui.redraw = 1;
    }
    if (ui.org_at && now - ui.org_at >= ORG_SHOW_MS) {   /* the MASTER's display: the patch again */
        ui.org_at = 0;
        ui.redraw = 1;
    }
    for (i = 0; i < NE; i++)                 /* an encoder's light goes out */
        if (ui.turned_at[i] && now - ui.turned_at[i] < 400u && now > lit_until)
            lit_until = ui.turned_at[i] + 300u;
    if (lit_until && now >= lit_until) {
        lit_until = 0;
        ui.redraw = 1;
    }
    if (FM1B_USB_HOST) {                     /* the USB host's news, said (one at a time: the latest) */
        static const char *const UH_WORD[] = {"", "LOOKING", "OFF", "", "NO MIDI", "LOW POWER", "LOST"};
        int m = plat_usb_host_msg();
        if (m == USBH_MSG_MIDI)
            app_say("USB DEVICE", *plat_usb_host_name() ? plat_usb_host_name() : "CONNECTED");
        else if (m > USBH_MSG_NONE && m < (int)(sizeof UH_WORD / sizeof *UH_WORD))
            app_say(m == USBH_MSG_ON || m == USBH_MSG_OFF ? "USB HOST" : "USB DEVICE", UH_WORD[m]);
        if (m != USBH_MSG_NONE)
            ui.redraw = 1;
    }
    if (FM1B_BLE_CENTRAL) {                  /* looking: a device found is named at once (REC connects to it) */
        static int found;
        int n = ui.looking ? btdev_count() : 0, ev;
        btdev_page(ui.looking && !set.ble_off);
        if (n > found && btdev_pick() < n)
            ble_device_say();
        found = n;
        while ((ev = btdev_event()) != BTDEV_NONE)   /* a device connected, given up or lost */
            if (ev == BTDEV_CONNECTED || ev == BTDEV_NO_ANSWER || ev == BTDEV_LOST)
                app_say("DEVICE", btdev_word(ev));
    }
    if (midi_count != last_midi) {
        last_midi = midi_count;
        ui.redraw = 1;
    }
    i = (uint32_t)arp_tempo() | (uint32_t)patch.arp_on << 16 | (uint32_t)patch.arp_mode << 17
        | (uint32_t)seq_playing() << 21 | (uint32_t)seq_rec << 22 | (uint32_t)afx_on << 23;
    if (i != last_foot) {                    /* the footer's tempo, what plays (MIDI clock's tempo as it moves) */
        last_foot = i;
        ui.redraw = 1;
    }
    if (ui.map_until && now >= ui.map_until) {   /* the map's moment over */
        ui.map_until = 0;
        ui.redraw = 1;
    }
    if (ui.dt_show && now >= ui.dt_until) {  /* the drums' header's moment */
        ui.dt_show = DTS_NONE;
        ui.redraw = 1;
    }
    if (ui.hint_until && now >= ui.hint_until) {   /* a button's hint's */
        ui.hint_until = 0;
        ui.redraw = 1;
    }
    if (ui.val_until && now >= ui.val_until) {   /* a knob's value's */
        ui.val_until = 0;
        ui.redraw = 1;
    }
    if (pct != last_pct || ble_batt() != last_ble || (ui.msg_until && now >= ui.msg_until)) {
        last_pct = pct;
        last_ble = ble_batt();
        if (now >= ui.msg_until)
            ui.msg_until = 0;
        ui.redraw = 1;
    }
    if (rsplash_until && (int32_t)(now - rsplash_until) >= 0) {   /* the RND splash over: the page */
        rsplash_until = 0;
        ui.redraw = 1;
    }
    if (rsplash_until) {                     /* (the RND splash up: the screen its own, drawn once as it comes, the
                                              * redraws asked meanwhile left: each a flash) */
        if (!splash_shown) {
            splash_shown = 1;
            rsplash_draws++;
            rsplash_draw();
        }
        ui.redraw = 0;
        return;
    }
    splash_shown = 0;
    if (cpu_meter(now) && ui.page >= PG_GMIDI && !DRUM_PAGE(ui.page) && !ui.redraw)   /* (the panel alone: its load in the bar) */
        panel_draw();
    {
        const uint32_t hit = dt_flash_take();   /* the drums just hit: their keys lit a moment (live) */
        for (i = 0; i < NDT; i++)
            if (hit >> i & 1u)
                ui.dt_at[i] = now | 1u;
    }
    i = live();
    moved = zoom_step(now);
    moved |= dt_drop_step(now);
    if (ui.mpan_at) {                        /* (the camera's pan: its next frame, else landed; a dive takes over) */
        moved = 1;
        if (now - ui.mpan_at >= MPAN_MS || zoom.z || zoom.home) {
            ui.mpan_at = 0;
            ui.map_until = pop_until();
            ui.redraw = 1;
        }
    }
    if (rfx_at && now - rfx_at >= RFX_MS) {  /* the randomizer's moment: over, else its next frame (30 a second) */
        rfx_at = 0;
        moved = 1;
    } else if (rfx_at && now - rfx_frame >= 33u) {
        rfx_frame = now;
        moved = 1;
    }
    if (ui.redraw) {
        ui.redraw = 0;
        draw();
    } else if (i != last_live || moved) {    /* the picture moved, or the camera: its panel alone */
        panel_draw();
    }
    for (i = 0; i < sizeof pop_now.v && pop_now.v[i] == pop_shown.v[i] && pop_now.v[i]; i++)
        ;                                    /* (the value as shown, to its end: no strcmp on the device) */
    if (!RND_PAGE(ui.page) && ((i < sizeof pop_now.v && pop_now.v[i] != pop_shown.v[i]) || pop_now.h != pop_shown.h))
        keys_draw();                         /* (what turns, its value or hint changed: the keys show it) */
    last_live = i;
    const int mir = mirroring();             /* (a viewer watching: the animations at a third of their rate) */
    if (ui.page == PG_RSEL && rp_moving)      /* (PIANO PANEL sliding: its next frame) */
        ui.redraw = 1;
    if (ui.page == PG_RHOME && !zoom.z && !rfx_at && now - scope_at >= ANIM_MS(mir) && (rbar_live() || scope_was)) {
        scope_at = now;                      /* (RMI HOME's bars: as the scope, while they move, once more after) */
        scope_was = (uint8_t)rbar_live();
        rbar_frame();
    }
    if ((ui.page == PG_SHOME || ui.page == PG_SIN) && !zoom.z && !rfx_at && !ui.mpan_at && now - scope_at >= ANIM_MS(mir)
        && se_vu_live()) {
        scope_at = now;                      /* (the Space Echo's meter: as the scope, while its needle moves) */
        se_vu_frame();
    }
    if (ui.page == PG_HOME && !zoom.z && !rfx_at && !ui.mpan_at && now - scope_at >= ANIM_MS(mir) && (scope_live() || scope_was)) {
        scope_at = now;                      /* (HOME's scope: 30 times a second while it sounds, once more after) */
        scope_was = scope_live();
        scope_frame();
    }
}

#ifdef PLAT_HOST
int app_expect(const char *what, int *got)
{
    if (!strcmp(what, "octave"))
        *got = set.octave;
    else if (!strcmp(what, "hints"))
        *got = set.hints;
    else if (!strcmp(what, "xruns"))         /* the count GLO's pages show */
        *got = (int)xruns_shown();
    else if (!strcmp(what, "spk"))
        *got = set.spk;
    else if (!strcmp(what, "zoom_off"))
        *got = set.zoom_off;
    else if (!strcmp(what, "mpan"))          /* the camera panning between the two HOMEs */
        *got = ui.mpan_at != 0u;
    else if (!strcmp(what, "rsplash"))       /* the RND Synth Companion's splash up */
        *got = rsplash_until != 0u;
    else if (!strcmp(what, "rsplash_draws"))  /* the times it has been drawn (once each time it's up: no flashes) */
        *got = (int)rsplash_draws;
    else if (!strcmp(what, "rfx"))           /* the randomizer's moment on screen */
        *got = rfx_at != 0u;
    else if (!strcmp(what, "zoom"))          /* Knob Zoom's scale over 1x (Q8: 256 2x) */
        *got = zoom.z;
    else if (!strcmp(what, "pop"))
        *got = (int)pop_d();
    else if (!strcmp(what, "wave"))
        *got = patch.wave1;
    else if (!strcmp(what, "note"))
        *got = voice_note;
    else if (!strcmp(what, "filter"))
        *got = patch.filter;
    else if (!strcmp(what, "cutoff"))
        *got = patch.cutoff;
    else if (!strcmp(what, "reso"))
        *got = patch.reso;
    else if (!strcmp(what, "drive"))
        *got = patch.drive;
    else if (!strcmp(what, "coarse2"))
        *got = patch.coarse2;
    else if (!strcmp(what, "fine2"))
        *got = patch.fine2;
    else if (!strcmp(what, "sub"))
        *got = patch.sub_oct;
    else if (!strcmp(what, "sync"))
        *got = patch.sync;
    else if (!strcmp(what, "ring"))
        *got = patch.ring;
    else if (!strcmp(what, "wave2"))
        *got = patch.wave2;
    else if (!strcmp(what, "noise"))
        *got = patch.noise;
    else if (!strcmp(what, "glide"))
        *got = patch.glide;
    else if (!strcmp(what, "pw1"))
        *got = patch.pw1;
    else if (!strcmp(what, "pw2"))
        *got = patch.pw2;
    else if (!strcmp(what, "rhythm"))
        *got = patch.rhythm;
    else if (!strcmp(what, "latch"))
        *got = patch.latch;
    else if (!strcmp(what, "retrig"))
        *got = patch.arp_retrig;
    else if (!strcmp(what, "swing"))
        *got = patch.swing;
    else if (!strcmp(what, "lvl1"))
        *got = patch.lvl1;
    else if (!strcmp(what, "lvl2"))
        *got = patch.lvl2;
    else if (!strcmp(what, "lvl_sub"))
        *got = patch.lvl_sub;
    else if (!strcmp(what, "lvl_ext"))
        *got = patch.lvl_ext;
    else if (!strcmp(what, "lfo1_o1"))
        *got = patch.lfo[0].depth[0];
    else if (!strcmp(what, "lfo1_o2"))
        *got = patch.lfo[0].depth[1];
    else if (!strcmp(what, "lfo2_cut"))
        *got = patch.lfo[1].depth[0];
    else if (!strcmp(what, "sub_wave"))
        *got = patch.sub_wave;
    else if (!strcmp(what, "range1"))
        *got = patch.range1;
    else if (!strcmp(what, "range2"))
        *got = patch.range2;
    else if (!strncmp(what, "lfo", 3) && (what[3] == '1' || what[3] == '2') && what[4] == '_') {
        /* lfo1_wave, lfo2_rate, lfo1_delay, lfo1_slew, lfo1_keysync, lfo1_sync, lfo1_syncv */
        uint32_t i = what[3] == '2';
        const char *f = what + 5;
        if (!strcmp(f, "wave"))
            *got = patch.lfo[i].wave;
        else if (!strcmp(f, "rate"))
            *got = patch.lfo[i].rate;
        else if (!strcmp(f, "delay"))
            *got = patch.lfo_delay[i];
        else if (!strcmp(f, "slew"))
            *got = patch.lfo_slew[i];
        else if (!strcmp(f, "keysync"))
            *got = patch.lfo_keysync[i];
        else if (!strcmp(f, "sync"))
            *got = patch.lfo_sync[i];
        else if (!strcmp(f, "syncv"))
            *got = patch.lfo_syncv[i];
        else if (!strcmp(f, "o1"))
            *got = patch.lfo[0].depth[0];
        else if (!strcmp(f, "o2"))
            *got = patch.lfo[0].depth[1];
        else if (!strcmp(f, "cut"))
            *got = patch.lfo[1].depth[0];
        else
            return 0;
    } else if (!strcmp(what, "eloopA") || !strcmp(what, "eloopM"))   /* the times an envelope retriggered */
        *got = what[5] == 'A' ? voice.amp.loops : voice.menv.loops;
    else if (!strncmp(what, "trig", 4) || !strncmp(what, "loop", 4) || !strncmp(what, "count", 5)
             || !strncmp(what, "fixed", 5)) {   /* trigA, trigM, loopA .. fixedM: the envelopes' modes */
        uint32_t i = what[__builtin_strlen(what) - 1] == 'M';
        *got = what[0] == 't' ? patch.env_trig[i] : what[0] == 'l' ? patch.env_loop[i] : what[0] == 'c'
               ? patch.env_count[i] : patch.env_fixed[i];
    }
    else if (!strcmp(what, "menv_a"))
        *got = patch.menv_a;
    else if (!strcmp(what, "env_sel"))       /* the ENVELOPES' Env Select (0 amp, 1 mod, 2 both) */
        *got = ui.env_sel;
    else if (!strcmp(what, "amp_a"))
        *got = patch.amp_a;
    else if (!strcmp(what, "amp_d"))
        *got = patch.amp_d;
    else if (!strcmp(what, "amp_s"))
        *got = patch.amp_s;
    else if (!strcmp(what, "amp_r"))
        *got = patch.amp_r;
    else if (!strcmp(what, "dist"))
        *got = patch.dist;
    else if (!strcmp(what, "pitch_now"))
        *got = pitch_now;
    else if (!strcmp(what, "se_mode"))       /* the Space Echo's knobs, as stored (0..11; 0..127) */
        *got = set.se_mode;
    else if (!strcmp(what, "se_in_max"))     /* the tape's input at its loudest since the last read */
        *got = (int32_t)se_in_max, se_in_max = 0.0f;   /* (a 16-bit sample's units, as at full MASTER) */
    else if (!strcmp(what, "se_out_max"))
        *got = (int32_t)se_out_max, se_out_max = 0.0f;
    else if (!strcmp(what, "se_rate"))
        *got = set.se_rate;
    else if (!strcmp(what, "se_rev"))
        *got = set.se_rev;
    else if (!strcmp(what, "se_send_drum"))  /* (its sends: the drums') */
        *got = set.se_send[1];
    else if (!strcmp(what, "rmi_tabs"))      /* the piano's tablets (RT_* bits), its volume and the bass's (as stored:
                                              * 127 - it) */
        *got = set.rmi_tabs;
    else if (!strcmp(what, "se_vol_off"))     /* the echo's own volume, upside down */
        *got = set.se_vol_off;
    else if (!strcmp(what, "se_input"))
        *got = set.se_input;
    else if (!strcmp(what, "hintscan")) {   /* (the knobs set to something with no hint, each page's: printed) */
        const uint32_t pg = ui.page, b3 = ui.b3;
        uint32_t g, k;
        *got = 0;
        for (g = 0; g < NPAGES; g++)
            for (k = 0; k < NE; k++) {
                const param_t *p;
                ui.page = (uint8_t)g, ui.b3 = ORGAN_PAGE(g) ? 1u : 0u;
                char t[32] = {0};
                p = knob_param(k);
                knob_text(k, t);
                if (((p && p->name) || t[0]) && !hint_of(k))
                    printf("  nohint page %u knob %u %s [%s]\n", (unsigned)g, (unsigned)k, p && p->name ? p->name : "-", t), (*got)++;
            }
        ui.page = (uint8_t)pg, ui.b3 = (uint8_t)b3;
    } else if (!strcmp(what, "b3vol_off"))
        *got = set.b3vol_off;
    else if (!strcmp(what, "rvol_off"))
        *got = set.rvol_off;
    else if (!strcmp(what, "bvol_off"))
        *got = set.bvol_off;
    else if (!strcmp(what, "prox"))          /* PROX: its 0..127 out, calibrating, its calibration (-dBm) */
        *got = prox.v;
    else if (!strcmp(what, "prox_tgt"))
        *got = set.prox_tgt;
    else if (!strcmp(what, "prox_cal"))
        *got = prox.cal;
    else if (!strcmp(what, "prox_near"))
        *got = set.prox_near;
    else if (!strcmp(what, "prox_far"))
        *got = set.prox_far;
    else if (!strcmp(what, "rolling"))       /* the roll: its drum + 1, 0 none */
        *got = dq.roll ? dq.roll_d + 1 : 0;
    else if (!strcmp(what, "drum"))          /* Drum Something's mode (HOME held) */
        *got = ui.drum;
    else if (!strcmp(what, "dlit"))          /* the drum HOME's instruments lit (dt_lit), a bit each */
        *got = (int)dt_lit();
    else if (!strcmp(what, "hushed"))        /* quiet long enough for a flash write */
        *got = hushed;
    else if (!strcmp(what, "dt_step"))       /* BUILD MODE's step; a song running, its next step, its pattern */
        *got = ui.dt_step;
    else if (!strcmp(what, "dt_slen"))
        *got = (int)ds_end(&dsm.s[ui.dt_song < DS_NSONG ? ui.dt_song : 0]);
    else if (!strcmp(what, "dt_sstep"))
        *got = dq.sstep;
    else if (!strcmp(what, "dt_insong"))
        *got = dq.in_song;
    else if (!strcmp(what, "dt_svol"))
        *got = dq.svol;
    else if (!strcmp(what, "dtrans_off"))    /* TRANSPORT off; the bass's arp on; its engine running */
        *got = set.dtrans_off;
    else if (!strcmp(what, "arp_on"))
        *got = patch.arp_on;
    else if (!strcmp(what, "bass_src"))
        *got = (int)eng.src;
    else if (!strcmp(what, "rec_light"))
        *got = dt_rec_light();
    else if (!strcmp(what, "dt_tempo"))      /* the drums' tempo; Swing Lock's setting, its first 8th (x100); the bass's 16th */
        *got = dt.tempo;
    else if (!strcmp(what, "dt_drop"))
        *got = ui.dt_drop;
    else if (!strcmp(what, "droll"))
        *got = set.droll;
    else if (!strcmp(what, "dswing_lock"))
        *got = set.dswing_lock;
    else if (!strcmp(what, "dt_lock"))
        *got = (int)(dt_lock_h * 100.0f + 0.5f);
    else if (!strcmp(what, "rpos"))
        *got = (int)eng.rpos;
    else if (!strcmp(what, "bass_on_drums")) {   /* the bass's place against the running pattern's, on its swing's curve: 1 if
                                              * within half a tick */
        const dq_pat_t *p = &dqm.pat[dq.cur];
        const float h = dt_lock_h > 0.0f ? dt_lock_h : 12.0f, b[4] = {0.0f, h * 0.5f, h, h + (24.0f - h) * 0.5f};
        const float at = b[eng.rpos % 4u] + eng.tick, pos = dt_pos - (float)((uint32_t)dt_pos / 24u * 24u);
        const float d = fm_fabsf(at - pos);
        (void)p;
        *got = d < 0.5f || d > 23.5f;
    }
    else if (!strcmp(what, "dt_sel"))        /* the drum selected; what K1-K4, PRESET, SEQ, ARP, PLAY and REC set */
        *got = ui.dt_sel;
    else if (!strcmp(what, "dt_vol"))
        *got = dt.vol[ui.dt_sel];
    else if (!strcmp(what, "dt_tune"))
        *got = dt.tune[ui.dt_sel];
    else if (!strcmp(what, "dt_metro"))
        *got = dt.metro;
    else if (!strcmp(what, "dt_master"))
        *got = dt.master;
    else if (!strcmp(what, "dt_fn"))
        *got = ui.dt_fn;
    else if (!strcmp(what, "dt_run"))
        *got = dq.run;
    else if (!strcmp(what, "dt_rec"))
        *got = dq.rec;
    else if (!strcmp(what, "dt_n"))          /* the pattern shown's hits, its length in ticks; the pool's; the beats */
        *got = dqm.pat[ui.dt_pat].n;
    else if (!strcmp(what, "dt_len"))
        *got = (int)dqm.pat[ui.dt_pat].len;
    else if (!strcmp(what, "dt_left")) {     /* the left display's number (-1: blank or letters) */
        char l[3], r[3];
        dt_digits(l, r);
        *got = l[0] >= '0' && l[0] <= '9' && l[1] >= '0' && l[1] <= '9' ? (l[0] - '0') * 10 + l[1] - '0' : -1;
    } else if (!strcmp(what, "dt_used"))
        *got = dqm.used;
    else if (!strcmp(what, "dt_clicks"))
        *got = (int)dq_clicks;
    else if (!strcmp(what, "dt_v0"))         /* its first hit's programmed volume (0: not programmed) */
        *got = dqm.pat[ui.dt_pat].n ? (int)DQ_V(dqm.ev[dqm.pat[ui.dt_pat].start]) : -1;
    else if (!strcmp(what, "dt_t0"))         /* the pattern shown's first hit's time */
        *got = dqm.pat[ui.dt_pat].n ? (int)DQ_T(dqm.ev[dqm.pat[ui.dt_pat].start]) : -1;
    else if (!strcmp(what, "dt_cur"))
        *got = dq.cur;
    else if (!strcmp(what, "dt_num"))
        *got = dqm.pat[ui.dt_pat].num;
    else if (!strcmp(what, "dt_meas"))
        *got = (int)dq_bars(&dqm.pat[ui.dt_pat]);
    else if (!strcmp(what, "dt_prog"))       /* the drums programmed; a hit that found no room's FULL */
        *got = dqm.pat[ui.dt_pat].prog;
    else if (!strcmp(what, "dt_full"))
        *got = dq.full;
    else if (!strcmp(what, "dt_ec"))
        *got = dqm.pat[ui.dt_pat].ec;
    else if (!strcmp(what, "dt_swing"))
        *got = dqm.pat[ui.dt_pat].swing;
    else if (!strcmp(what, "dt_pat"))
        *got = ui.dt_pat;
    else if (!strcmp(what, "dt_song"))
        *got = ui.dt_song;
    else if (!strcmp(what, "dt_mid"))
        *got = (int)ui.dt_mid;
    else if (!strcmp(what, "dt_hits"))       /* the drums' hits played so far */
        *got = dt_hits;
    else if (!strcmp(what, "dchan"))         /* GLO DRUMS: the drums' channel, their CC channel */
        *got = set.dchan;
    else if (!strcmp(what, "dcc_chan"))
        *got = set.dcc_chan;
    else if (!strcmp(what, "b3_chan"))       /* the organ's channels, as shown (stored swapped: o_ch) */
        *got = (int32_t)o_ch(set.b3_chan);
    else if (!strcmp(what, "b3_cc_chan"))
        *got = (int32_t)o_ch(set.b3_cc_chan);
    else if (!strcmp(what, "rmi_chan"))      /* GLO RMI: its channels, ROUTE */
        *got = set.rmi_chan;
    else if (!strcmp(what, "rmi_cc_chan"))
        *got = set.rmi_cc_chan;
    else if (!strcmp(what, "route"))
        *got = set.route;
    else if (!strncmp(what, "se_voice", 8) && what[8] >= '0' && what[8] <= '6' && !what[9])   /* ECHO VOICE's, by encoder */
        *got = set.se_voice[what[8] - '0'];
    else if (!strcmp(what, "rv_type"))       /* MIX REVERB's TYPE */
        *got = set.rv_type;
    else if (!strncmp(what, "rv", 2) && what[2] >= '0' && what[2] <= '2' && !what[3])   /* its K2.. as the type has them */
        *got = *rv_ref((uint32_t)(what[2] - '0'));
    else if (!strncmp(what, "droom", 5) && what[5] >= '0' && what[5] <= '3' && !what[6])   /* DRUM ROOM's, K1.. */
        *got = set.droom[what[5] - '0'];
    else if (!strcmp(what, "pq_n"))          /* the piano's part: the pattern's events, recording, off */
        *got = pqm.n[pq_target() < DQ_NPAT ? pq_target() : 0u];
    else if (!strcmp(what, "pq_rec"))
        *got = pq.rec;
    else if (!strcmp(what, "dq_hush"))
        *got = dq.hush;
    else if (!strcmp(what, "pq_mute"))
        *got = pq.mute;
    else if (!strcmp(what, "rmi_held")) {    /* the RMI's keys held, its voices' */
        uint32_t i;
        for (*got = 0, i = 0; i < RMI_NV; i++)
            *got += rmi.v[i].held != 0u;
    }
    else if (!strncmp(what, "dtune", 5) || !strncmp(what, "dvol", 4))   /* dtuneN, dvolN: drum N's (DT_*) */
        *got = what[1] == 't' ? dt.tune[atoi(what + 5) % NDT] : dt.vol[atoi(what + 4) % NDT];
    else if (!strcmp(what, "arp"))
        *got = patch.arp_on;
    else if (!strcmp(what, "arp_mode"))
        *got = patch.arp_mode;
    else if (!strcmp(what, "seq_run"))      /* the sequencer playing (or PLAY's start, before its first 16th) */
        *got = seq_playing();
    else if (!strcmp(what, "seq_len"))
        *got = patch.sq.len;
    else if (!strncmp(what, "leg", 3) && what[3] >= '0' && what[3] <= '9')   /* legN: step N's legato */
        *got = seq_leg(&patch.sq, (uint32_t)atoi(what + 3) % NSTEPS);
    else if (!strncmp(what, "mem", 3) && what[3] >= '1' && what[3] <= '4')   /* memN: sequence N's length */
        *got = set.mem[what[3] - '1'].len;
    else if (!strcmp(what, "rec"))
        *got = seq_rec;
    else if (!strcmp(what, "rec_n"))         /* the steps recorded since REC (the bottom line's SEQ REC n/32) */
        *got = ui.rec_n;
    else if (!strcmp(what, "step"))
        *got = ui.step;
    else if (!strcmp(what, "held"))
        *got = eng.nheld;
    else if (!strncmp(what, "seq", 3) && what[3] >= '0' && what[3] <= '9')   /* seqN: step N (0..31) */
        *got = patch.sq.step[atoi(what + 3) % NSTEPS];
    else if (!strcmp(what, "env"))           /* the envelopes' stages, ENV_* */
        *got = voice.amp.stage;
    else if (!strcmp(what, "menv"))
        *got = voice.menv.stage;
    else if (!strcmp(what, "page"))
        *got = ui.page;
    else if (!strcmp(what, "slot"))
        *got = set.slot;
    else if (!strcmp(what, "org_shown"))     /* the MASTER's display on a control's value, not the patch */
        *got = ui.org_at != 0u;
    else if (!strcmp(what, "org"))           /* the Org. Value arrow lit: +1 right, -1 left, 0 none */
        *got = org_dir();
    else if (!strcmp(what, "pdir"))          /* the MASTER's Patch button lit: -1 down, +1 up */
        *got = ui.pdir;
    else if (!strcmp(what, "chan"))          /* the GLO pages' settings */
        *got = set.chan;
    else if (!strcmp(what, "local"))
        *got = set.local;
    else if (!strcmp(what, "cc_chan"))
        *got = set.cc_chan;
    else if (!strcmp(what, "at_out"))
        *got = set.at_out;
    else if (!strcmp(what, "clk_out"))
        *got = set.clk_out;
    else if (!strcmp(what, "tune"))
        *got = set.tune;
    else if (!strcmp(what, "clock"))
        *got = set.clock;
    else if (!strcmp(what, "vcurve"))
        *got = set.vcurve;
    else if (!strcmp(what, "knobs"))
        *got = set.knobs;
    else if (!strcmp(what, "ble_off"))
        *got = set.ble_off;
    else if (!strcmp(what, "usb_host"))
        *got = set.usb_host;
    else if (!strcmp(what, "afx"))
        *got = afx_on;
    else if (!strcmp(what, "ext_bpm"))       /* MIDI clock's tempo as GLO CLOCK shows it (0: not measured) */
        *got = eng.ext_shown;
    else if (!strcmp(what, "tempo"))         /* the patch's TEMPO */
        *got = patch.tempo;
    else if (!strncmp(what, "usbpk", 5) && what[5] >= '1' && what[5] <= '9') {   /* (a USB audio channel's peak since the
                                              * last look, 0..32767; then again from 0) */
        *got = usb_pk[what[5] - '1'];
        usb_pk[what[5] - '1'] = 0;
    } else if (!strcmp(what, "usbpk0"))      /* (every channel's from 0) */
        __builtin_memset(usb_pk, 0, sizeof usb_pk), __builtin_memset(usb_ms, 0, sizeof usb_ms), usb_msn = 0, *got = 0;
    else if (!strncmp(what, "usbrms", 6) && what[6] >= '1' && what[6] <= '9')   /* (its RMS since usbpk0, 0..32767) */
        *got = usb_msn ? (int32_t)__builtin_sqrt(usb_ms[what[6] - '1'] / usb_msn) : 0;
    else if (!strcmp(what, "klock"))         /* the keys' lock: KI_* + 1, 0 none */
        *got = ui.klock;
    else if (!strcmp(what, "mix_pkl") || !strcmp(what, "mix_pkr")) {   /* (MIX HOME: a side's peak out since read, in
                                              * thousandths of full scale) */
        const uint32_t sd = what[6] == 'r';
        *got = (int32_t)(mx_pk[sd] * (1000.0f / OUT_FS) + 0.5f), mx_pk[sd] = 0.0f;
    } else if (!strcmp(what, "lim_min"))     /* (the limiter's least gain since read, thousandths) */
        *got = (int32_t)(lim_min * 1000.0f + 0.5f), lim_min = 1.0f;
    else if (!strcmp(what, "mix_pan0"))
        *got = set.mix_pan[0];
    else if (!strcmp(what, "mix_pan4"))      /* (the echo's return's: ECHO TAPE's PAN) */
        *got = set.mix_pan[MX_ECHO];
    else if (!strcmp(what, "splash_w")) {   /* (the splash's widest line under the name, in pixels: under 236 to fit) */
        uint32_t i;
        *got = 0;
        for (i = 0; i < N_SPLASH_LINES; i++)
            *got = text_w(&FONT_XS, SPLASH_LINES[i]) > *got ? text_w(&FONT_XS, SPLASH_LINES[i]) : *got;
    } else if (!strcmp(what, "mix_lvl0"))
        *got = set.mix_lvl[0];
    else if (!strcmp(what, "mix_treb0"))     /* (the 850's: the bass's TREBLE, BASS, REVERB send; its room send's gain now,
                                              * thousandths) */
        *got = set.mix_treb[0];
    else if (!strcmp(what, "mix_bass0"))
        *got = set.mix_bass[0];
    else if (!strcmp(what, "mix_rev0"))
        *got = set.mix_rev[0];
    else if (!strcmp(what, "room_bass"))
        *got = (int32_t)(room_k[3] * 1000.0f + 0.5f);
    else if (!strcmp(what, "ovl"))           /* (the overload's guard trimming) */
        *got = ovl;
    else if (!strcmp(what, "ovl_trims"))
        *got = (int32_t)ovl_trims;
#if BS2_B3
    else if (!strcmp(what, "b3_nact"))       /* (the organ's wheels sounding) */
        *got = (int32_t)b3_nact();
#endif
    else if (!strcmp(what, "rmi_nv")) {      /* (the RMI's voices sounding now) */
        uint32_t k, c = 0;
        for (k = 0; k < RMI_NV; k++)
            c += rmi.v[k].key != RMI_NK;
        *got = (int32_t)c;
    } else if (!strcmp(what, "duck_bass"))     /* (the bass's gain under the kick's duck, in 1/1000) */
        *got = (int32_t)(dk_g[MX_BASS] * 1000.0f + 0.5f);
    else if (!strcmp(what, "duck_piano"))
        *got = (int32_t)(dk_g[MX_PIANO] * 1000.0f + 0.5f);
    else if (!strcmp(what, "mix_mute"))
        *got = set.mix_mute;
    else if (!strcmp(what, "mix_solo"))
        *got = set.mix_solo;
    else if (!strcmp(what, "modesw"))        /* (the next mode, as HOME tapped on its HOME: tests' way round) */
        mode_switch(), *got = 0;
    else if (!strcmp(what, "olit"))          /* (the organ's upper manual's, on its roll) */
        *got = (int32_t)ui.olit;
    else if (!strcmp(what, "lit"))           /* the keys lit for the notes held (bit 0: F3 at octave 0) */
        *got = (int)ui.lit;
    else if (!strcmp(what, "seed_hi"))       /* the slot's seed, in halves (RND_EMPTY: 65535 65535) */
        *got = (int)(seeds.seed[rnd_slot] >> 16);
    else if (!strcmp(what, "seed_lo"))
        *got = (int)(seeds.seed[rnd_slot] & 0xFFFFu);
    else if (!strcmp(what, "seed_slot"))
        *got = rnd_slot;
    else if (!strcmp(what, "play_hi"))      /* the seed playing on the synth, in halves */
        *got = (int)(rnd.seed >> 16);
    else if (!strcmp(what, "play_lo"))
        *got = (int)(rnd.seed & 0xFFFFu);
    else if (!strcmp(what, "seed_code"))     /* the slot's lock code */
        *got = (int)seeds.code[rnd_slot];
    else if (!strcmp(what, "rnd_tx"))        /* messages to the synth so far */
        *got = (int)rnd_ntx;
    else if (!strncmp(what, "rnd_op", 6) || !strncmp(what, "rnd_arg", 7)) {   /* message N's op (or status), first byte */
        uint32_t i = (uint32_t)atoi(what + (what[4] == 'o' ? 6 : 7));
        *got = i < rnd_ntx && i < 64u ? rnd_tx[i][what[4] == 'o' ? 0 : 1] : -1;
    } else if (!strcmp(what, "rnd_ntr"))     /* the synth's: tracks playing, lock code */
        *got = rnd.ntr;
    else if (!strcmp(what, "rnd_code"))
        *got = (int)rnd.code;
    else if (!strcmp(what, "rpos"))          /* the arp's or sequencer's steps since it started */
        *got = (int)eng.rpos;
    else if (!strcmp(what, "fc_now"))
        *got = fc_now;
    else if (!strcmp(what, "drift1") || !strcmp(what, "drift2"))
        *got = (int32_t)(1000.0f * voice.drift[what[5] - '1']);
    else if (!strcmp(what, "drift_gap"))
        *got = (int32_t)(1000.0f * fm_fabsf(voice.drift[0] - voice.drift[1]));
    else if (!strcmp(what, "cpu_peak"))
        *got = (int32_t)cpu_peak;
    else if (!strcmp(what, "coarse1"))
        *got = patch.coarse1;
    else if (!strcmp(what, "fine1"))
        *got = patch.fine1;
    else if (!strcmp(what, "pwm1"))
        *got = patch.pwm1;
    else if (!strcmp(what, "pwm2"))
        *got = patch.pwm2;
    else if (!strcmp(what, "menv_o1"))
        *got = patch.menv_o1;
    else if (!strcmp(what, "menv_o2"))
        *got = patch.menv_o2;
    else if (!strcmp(what, "menv_cut"))
        *got = patch.menv_cut;
    else if (!strcmp(what, "menv_pw1"))
        *got = patch.menv_pw1;
    else if (!strcmp(what, "menv_pw2"))
        *got = patch.menv_pw2;
    else if (!strcmp(what, "vel_amp"))
        *got = patch.vel_amp;
    else if (!strcmp(what, "vel_menv"))
        *got = patch.vel_menv;
    else if (!strcmp(what, "key_trk"))
        *got = patch.key_trk;
    else if (!strcmp(what, "menv_gain"))
        *got = (int32_t)(1000.0f * voice.vm);
    else if (!strcmp(what, "pw1_now"))
        *got = pw1_now;
    else if (!strcmp(what, "kept_tempo"))   /* the slot's saved patch's tempo (the store's) */
        *got = BANK_P(set.slot).tempo;
    else if (!strcmp(what, "hushed"))
        *got = hushed;
    else if (!strcmp(what, "amp_lvl"))
        *got = (int32_t)(1000.0f * voice.amp.lvl);
    else if (!strcmp(what, "heat_now"))
        *got = heat_now;
    else if (!strcmp(what, "trim_now"))
        *got = trim_now;
    else if (!strcmp(what, "sag_now"))
        *got = sag_now;
    else if (!strcmp(what, "dc_now"))
        *got = dc_now;
#if BS2_B3
    else if (!strcmp(what, "sounding"))      /* anything playing or ringing (the keepers wait for it) */
        *got = sounding();
    else if (!strcmp(what, "played"))        /* anything played (a restore's STOP FIRST) */
        *got = played();
    else if (!strcmp(what, "sound_parts"))   /* (what sounds: a bit each part) */
        *got = (int32_t)(dq.run | (uint32_t)fx_awake() << 1 | (uint32_t)se_ringing() << 2 | (uint32_t)(b3_on != 0u) << 3
                         | (uint32_t)(ui.okeys != 0u) << 4 | (uint32_t)(ui.rkeys != 0u) << 5 | (uint32_t)(eng.src != SRC_NONE) << 6
                         | (uint32_t)seq_auto << 7 | (uint32_t)(voice_note >= 0) << 8 | (uint32_t)(voice.amp.stage != ENV_IDLE) << 9
                         | (uint32_t)sounding() << 10);
    else if (!strcmp(what, "b3_on"))         /* the organ: sounding; its preset; a drawbar (obar0..obar8); not saved;
                                              * its Leslie fast; the percussion's harmonic third; the vibrato on */
        *got = (int32_t)b3_on;
    else if (!strcmp(what, "b3_down"))       /* (a key of the organ's held) */
        *got = (int32_t)b3_down();
    else if (!strcmp(what, "b3_slot"))
        *got = set.b3_slot;
    else if (!strncmp(what, "obar", 4) && what[4] >= '0' && what[4] <= '8')
        *got = opatch.bar[what[4] - '0'];
    else if (!strncmp(what, "olbar", 5) && what[5] >= '0' && what[5] <= '8')   /* (the lower manual's B set) */
        *got = opatch.lbar[what[5] - '0'];
    else if (!strncmp(what, "olab", 4) && what[4] >= '0' && what[4] <= '8')   /* (its A# set) */
        *got = opatch.la[what[4] - '0'];
    else if (!strcmp(what, "olower"))
        *got = ui.olower;
    else if (!strcmp(what, "oub"))           /* (each manual's preset key: 1 B) */
        *got = opatch.ub;
    else if (!strcmp(what, "olb"))
        *got = opatch.lb;
    else if (!strcmp(what, "odirty"))
        *got = odirty;
    else if (!strncmp(what, "onoise", 6) && what[6] >= '0' && what[6] <= '3')   /* (the organ's noises: settings) */
        *got = set.b3_noise[what[6] - '0'];
    else if (!strcmp(what, "omojo"))          /* (MOJO, the preset's) */
        *got = opatch.mojo;
    else if (!strcmp(what, "omchar"))         /* (its CHARACTER) */
        *got = opatch.mchar;
    else if (!strncmp(what, "oles", 4) && what[4] >= '0' && what[4] <= '7')   /* (the preset's Leslie trimmers) */
        *got = opatch.les[what[4] - '0'];
    else if (!strcmp(what, "ofast"))
        *got = ui.ofast;
    else if (!strcmp(what, "ocan"))          /* (the organ's CANCEL held: bit 0 the upper's) */
        *got = ui.ocan;
    else if (!strcmp(what, "obrake"))
        *got = ui.obrake;
    else if (!strcmp(what, "oswell"))
        *got = o_swell;
    else if (!strcmp(what, "operc3"))
        *got = opatch.perc_3rd;
    else if (!strcmp(what, "operc"))
        *got = opatch.perc_on;
    else if (!strcmp(what, "ovib"))
        *got = opatch.vib_on;
#endif
    else if (!strcmp(what, "mo_n"))          /* the motion recorder's moves, its loop's ticks */
        *got = (int32_t)mo.n;
    else if (!strcmp(what, "mo_len"))
        *got = (int32_t)mo.len;
    else if (!strcmp(what, "mo_pos"))
        *got = (int32_t)mo_pos;
    else if (!strcmp(what, "cut_now"))
        *got = cut_now;
    else if (!strcmp(what, "ofm"))
        *got = patch.ofm;
    else if (!strcmp(what, "lim"))
        *got = patch.lim;
    else if (!strcmp(what, "cents"))
        *got = cents_now;
    else if (!strcmp(what, "cents_abs"))
        *got = cents_now < 0 ? -cents_now : cents_now;
    else if (!strcmp(what, "dirty"))
        *got = set_dirty;
    else if (!strcmp(what, "vel"))           /* the last key's velocity and pressure */
        *got = ui.vel[ui.last_key];
    else if (!strcmp(what, "prs"))
        *got = ui.prs[ui.last_key];
    else if (!strcmp(what, "atkeys"))        /* the bass's pressure from the keys (AFTERTOUCH) */
        *got = (int32_t)at_keys;
    else if (!strncmp(what, "turns", 5))    /* turnsN: encoder N's count (plat.h EN_*) */
        *got = ui.turns[atoi(what + 5) % NE];
    else {                                   /* a control on this page, by its name on the screen */
        uint32_t k;
        for (k = 0; k < NE; k++)
            if (knob_param(k)->name && !strcmp(what, knob_param(k)->name)) {
                *got = param_get(knob_param(k), page_rec(ui.page));
                return 1;
            }
        return 0;
    }
    return 1;
}

/* the host's older banks: a version V bank of the defaults, its patches PS bytes (version 3's on without the
 * sequence's gap, its tie on step 6 as the default line had it); OLD(slot, field) a field of one */
static uint32_t old_off(uint32_t off) { return off >= SEQ_GAP + SEQ_GAP_N ? off - SEQ_GAP_N : off; }
#define OLD(sl, f) r[offsetof(bank_t, p) + (sl) * ps + old_off(offsetof(patch_t, f))]
static uint8_t *bank_old(uint32_t v, uint32_t ps)
{
    static uint8_t r[sizeof(bank_t)];
    bank_t *h = (bank_t *)r;
    patch_t d;
    uint32_t i, j;
    patch_defaults(&d);
    h->magic = BANK_MAGIC;
    h->version = (uint16_t)v;
    h->nslots = NPSLOT;
    h->psize = (uint8_t)ps;
    for (i = 0; i < NPSLOT; i++) {
        for (j = 0; j < ps; j++)
            r[offsetof(bank_t, p) + i * ps + j] = ((const uint8_t *)&d)[j < SEQ_GAP || v >= 8u ? j : j + SEQ_GAP_N];
        if (v <= 7u)
            OLD(i, sq.step[5]) = V7_TIE;
    }
    return r;
}

static int host_fails;                       /* the app's own checks failed (rnd_words) */
int app_host_fails(void) { return host_fails; }
#include <time.h>
static long dt_prof_ns(void)
{
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return t.tv_sec * 1000000000L + t.tv_nsec;
}
int app_host_cmd(const char *cmd, const char *a, const char *b, const char *c, const char *d)
{
    static uint8_t syx[32768];
    FILE *fp;
    size_t n;
    (void)b, (void)c, (void)d;
    if (!strcmp(cmd, "ovl_test")) {          /* ovl_test PERCENT: added to each block's measured load (0: off) */
        ovl_test = (float)atoi(a) * 0.01f;
        printf("ok\n");
        return 1;
    }
    if (!strcmp(cmd, "ovl_wtest")) {         /* ovl_wtest PERCENT: added to the first core's wait for the second */
        ovl_wtest = (float)atoi(a) * 0.01f;
        printf("ok\n");
        return 1;
    }
    if (!strcmp(cmd, "dt_dump")) {           /* the pattern shown: its settings and hits */
        const dq_pat_t *p = &dqm.pat[ui.dt_pat];
        uint32_t i;
        printf("pattern %u: %u/%u x%u len %u ec %u swing %u, %u hits (cur %u):", ui.dt_pat, p->num, DQ_BEAT[p->beat], (unsigned)dq_bars(p), (unsigned)p->len,
               DQ_EC[p->ec], DQ_SWING[p->swing], p->n, dq.cur);
        for (i = 0; i < p->n; i++)
            printf(" %u:%s", (unsigned)DQ_T(dqm.ev[p->start + i]), DT_NAME[DQ_D(dqm.ev[p->start + i])]);
        printf("\n");
        return 1;
    }
    if (!strcmp(cmd, "song_is")) {           /* song_is TEMPO STEP..: the song shown's first tempo, its steps' raw values; a
                                              * step past its end not an end, "!" */
        const ds_song_t *t = &dsm.s[ui.dt_song < DS_NSONG ? ui.dt_song : 0];
        const char *const want = plat_host_line + __builtin_strlen("song_is ");
        static char have[512];
        size_t n = __builtin_strlen(want), at = (size_t)sprintf(have, "%u", t->tempo);
        uint32_t i;
        for (i = 0; i < ds_end(t); i++)
            at += (size_t)sprintf(have + at, " %u", t->step[i]);
        for (; i < DS_NSTEP; i++)
            if (t->step[i] != DS_END) {
                at += (size_t)sprintf(have + at, " !");
                break;
            }
        while (n && (want[n - 1] == '\n' || want[n - 1] == '\r' || want[n - 1] == ' '))
            n--;                             /* (the line's end) */
        if (__builtin_strlen(have) != n || strncmp(have, want, n)) {
            printf("FAIL song_is: %s, not %.*s\n", have, (int)n, want);
            host_fails++;
        }
        return 1;
    }
    if (!strcmp(cmd, "hint")) {              /* hint TEXT: the button's hint up is TEXT */
        const char *const want = plat_host_line + __builtin_strlen("hint ");
        size_t n = __builtin_strlen(want);
        while (n && (want[n - 1] == '\n' || want[n - 1] == '\r' || want[n - 1] == ' '))
            n--;                             /* (the line's end) */
        if (!ui.hint_until || !ui.hint || __builtin_strlen(ui.hint) != n || strncmp(ui.hint, want, n)) {
            printf("FAIL hint: %s, not %.*s\n", ui.hint_until && ui.hint ? ui.hint : "(none)", (int)n, want);
            host_fails++;
        }
        return 1;
    }
    if (!strcmp(cmd, "dt_eprom")) {          /* dt_eprom 0|1: every voice live, or from its EPROM if it has one (the A/B) */
        dt_use_eprom = (uint8_t)atoi(a);
        return 1;
    }
    if (!strcmp(cmd, "dt_export")) {         /* dt_export NAME STEP FILE: a voice's ROM, as its DAC's numbers (tools/dt_eprom.py) */
        uint32_t k;
        const uint8_t was = dt_use_eprom;
        for (k = 0; k < NDT && strcmp(a, DT_NAME[k]); k++)
            ;
        if (k < NDT) {
            dt_ch_t *ch = &dt.ch[DT_CH[k]];
            FILE *f = fopen(c, "wb");
            dt_use_eprom = 0;
            dt_hit(k, (uint32_t)atoi(b) - 1u, 255u);
            while (f && ch->k < ch->len) {
                const float x = dt_dac(dt_gen(ch));
                const signed char o = (signed char)(int32_t)(x * 127.0f + (x < 0.0f ? -0.5f : 0.5f));
                fwrite(&o, 1, 1, f);
                ch->k++;
            }
            ch->drum = DT_NONE;
            dt_use_eprom = was;
            if (f)
                fclose(f);
        }
        return 1;
    }
    if (!strcmp(cmd, "dt_bake")) {           /* dt_bake FROM TO LOW: TO's ROM made now from FROM's voice, as tools/dt_eprom.py
                                              * makes it (LOW 1: its low take too), so a tunable is heard through its
                                              * table without a build of the tables */
        uint32_t from, to, t;
        const uint8_t was = dt_use_eprom;
        for (from = 0; from < NDT && strcmp(a, DT_NAME[from]); from++)
            ;
        for (to = 0; to < NDT && strcmp(b, DT_NAME[to]); to++)
            ;
        if (from < NDT && to < NDT) {
            dt_use_eprom = 0;
            for (t = 0; t < (atoi(c) ? 2u : 1u); t++) {
                dt_ch_t *ch = &dt.ch[DT_CH[from]];
                uint32_t n = 0;
                int8_t *d;
                dt_hit(from, t ? 0u : 7u, 255u);
                d = malloc(ch->len + 1u);
                while (ch->k < ch->len) {
                    const float x = dt_dac(dt_gen(ch));
                    d[n++] = (int8_t)(int32_t)(x * 127.0f + (x < 0.0f ? -0.5f : 0.5f));
                    ch->k++;
                }
                ch->drum = DT_NONE;
                while (n && !d[n - 1u])      /* (the zeros at its end: cut, as there) */
                    n--;
                free(dt_baked[to][t].d);
                dt_baked[to][t].d = d;
                dt_baked[to][t].n = n ? n : 1u;
            }
            dt_use_eprom = was;
        }
        return 1;
    }
    if (!strcmp(cmd, "dt_prof")) {           /* each drum's cost, a block at a time, against a bass note's (the FM-1's load
                                              * is known for that: GLO's CPU meter) */
        static int32_t lr[2 * APP_BLOCK];
        uint32_t d, st, i;
        long t0, base = 0;
        fifo_put(&keyq, 60u | 100u << 8);
        for (i = 0; i < 200u; i++) {
            app_render(lr, APP_BLOCK, 2048u);
            if (i >= 100u) {
                t0 = dt_prof_ns();
                app_render(lr, APP_BLOCK, 2048u);
                base += dt_prof_ns() - t0;
            }
        }
        base /= 100;
        fifo_put(&keyq, 60u);
        for (i = 0; i < 2000u; i++)
            app_render(lr, APP_BLOCK, 2048u);
        printf("bass block %ld ns\n", base);
        for (d = 0; d < NDT; d++)
            for (st = 0; st < 16u; st += 7u + (st == 14u)) {
                long pk = 0, sum = 0, h;
                uint32_t b = 0;
                t0 = dt_prof_ns();
                dt_hit(d, st, 175u);
                h = dt_prof_ns() - t0;
                while (dt.ch[DT_CH[d]].drum != DT_NONE && b < 4000u) {
                    long e;
                    t0 = dt_prof_ns();
                    for (i = 0; i < APP_BLOCK; i++) {   /* (the room too, as it was in dt_next) */
                        float ee;
                        (void)dt_next(1.0f, 1.0f), (void)fx_next(fx.room, 0.0f, gain_now, &ee);
                        fx.room = 0.0f;
                    }
                    e = dt_prof_ns() - t0;
                    sum += e;
                    if (e > pk)
                        pk = e;
                    b++;
                }
                printf("%-8s step %2u  res %2u  hit %3ld%%  peak %3ld%%  avg %3ld%%  blocks %u\n", DT_NAME[d], st + 1u,
                       (unsigned)dt.ch[DT_CH[d]].n, h * 20 / base, pk * 20 / base, b ? sum / b * 20 / base : 0, b);
            }
        return 1;
    }
    if (!strcmp(cmd, "dt_gain")) {           /* dt_gain X: the drums' output times X (tools/dt_compare.py's: its
                                              * renders well above the host's 16-bit files' floor) */
        dt_test_gain = (float)atof(a);
        return 1;
    }
    if (!strcmp(cmd, "room_send")) {         /* room_send X: the RMI's and the organ's room send times X (tools/b3_compare.py's
                                              * 0: a reference recorded dry) */
        room_test = (float)atof(a);
        return 1;
    }
    if (!strcmp(cmd, "b3_noise")) {          /* b3_noise THUD FLOOR ROTOR MECH: the organ's noises, 0..127 each (until
                                              * their knobs: tools/b3_compare.py's) */
        b3_noise((uint32_t)atoi(a), (uint32_t)atoi(b), (uint32_t)atoi(c), (uint32_t)atoi(d));
        return 1;
    }
    if (!strcmp(cmd, "b3_direct")) {         /* b3_direct 1: the organ's preamp out, no Leslie (tools/b3_compare.py's) */
        extern uint8_t b3_test_direct;
        b3_test_direct = (uint8_t)atoi(a);
        return 1;
    }
    if (!strcmp(cmd, "drum")) {              /* drum NAME STEP [A]: a hit at tuning step STEP (1..16), full volume,
                                              * accented with A (tools/dt_compare.py's) */
        uint32_t k;
        for (k = 0; k < NDT && strcmp(a, DT_NAME[k]); k++)
            ;
        if (k == NDT || atoi(b) < 1 || atoi(b) > 16) {
            printf("FAIL drum: %s %s\n", a, b);
            host_fails++;
        } else
            fifo_put(&dtq, k | (uint32_t)(atoi(b) - 1) << 4 | (175u + (*c == 'A' ? 80u : 0u)) << 8);
        return 1;
    }
    if (!strcmp(cmd, "rnd_words")) {         /* rnd_words WORD..: the slot's names, as RND SEED shows them
                                              * (in capitals) */
        char w[64];
        const char *want = plat_host_line + __builtin_strlen("rnd_words ");
        size_t n = __builtin_strlen(want);
        while (n && (want[n - 1] == '\n' || want[n - 1] == '\r' || want[n - 1] == ' '))
            n--;                             /* (the line's end) */
        seed_words(seeds.seed[rnd_slot], seeds.code[rnd_slot], w);
        if (__builtin_strlen(w) != n || strncmp(w, want, n)) {
            printf("FAIL rnd_words: %s, not %.*s\n", w, (int)n, want);
            host_fails++;
        }
        return 1;
    }
    if (!strcmp(cmd, "sysex_in")) {          /* a .syx file: each frame, F0 and F7 off, as the platform hands it */
        size_t i, s0 = 0;
        int in = 0;
        if (!(fp = fopen(a, "rb")))
            return perror(a), 1;
        n = fread(syx, 1, sizeof syx, fp);
        fclose(fp);
        for (i = 0; i < n; i++)
            if (syx[i] == 0xF0u)
                s0 = i, in = 1;
            else if (syx[i] == 0xF7u && in) {
                in = 0;
                if (!app_sysex(syx + s0 + 1, (uint32_t)(i - s0 - 1u)))
                    printf("sysex_in %s: frame at %u not taken\n", a, (unsigned)s0);
            }
        return 1;
    }
    if (!strcmp(cmd, "bank_init")) {         /* every slot the INIT patch (the defaults: before the factory patches),
                                              * unnamed, saved and playing: what the older tests start from */
        uint32_t i;
        for (i = 0; i < NSLOTS; i++) {       /* (no names: each dump out by its slot) */
            patch_defaults(&BANK_P(i));
            name_set(i, "");
        }
        memset(cur_name, 0, PNAME_N);
        for (i = 0; i < NBANKP; i++)
            bank_save(i * NPSLOT);
        names_save();
        patch = BANK_P(set.slot);
        return 1;
    }
    if (!strcmp(cmd, "set_v2")) {            /* the settings as the firmware before the sequences saved them: 16 bytes,
                                              * the last padding (2 here, as one device had it) */
        uint8_t r[16];
        memcpy(r, &set, SET_V2_SIZE);
        r[15] = 2;
        store_save(OBJ_SETTINGS, r, sizeof r);
        return 1;
    }
    if (!strncmp(cmd, "bank_v", 6) && cmd[6] >= '3' && cmd[6] <= '8' && !cmd[7]) {   /* an older bank saved: a reboot
                                                                                    * then reads it as one */
        static const uint8_t PS[9] = {0, 0, 0, BANK_V3_PSIZE, BANK_V4_PSIZE, BANK_V5_PSIZE, BANK_V6_PSIZE, BANK_V7_PSIZE,
                                      BANK_V8_PSIZE};
        uint32_t v = (uint32_t)(cmd[6] - '0'), ps = PS[v];
        uint8_t *r = bank_old(v, ps);
        if (v == 3u) {                       /* (slot 1's mod envelope on the pitch at +40, slot 2's on oscillator 2 at
                                              * -20, its cutoff 33) */
            OLD(0, menv_cut) = DEST_PITCH;
            OLD(0, menv_o1) = 40;
            OLD(1, menv_cut) = DEST_OSC2;
            OLD(1, menv_o1) = (uint8_t)-20;
            OLD(1, cutoff) = 33;
        } else if (v == 4u) {                /* (slot 1's swing 70 and mod envelope on oscillator 2 at -30) */
            OLD(0, swing) = 70;
            OLD(0, menv_o2) = (uint8_t)-30;
        } else if (v == 5u) {                /* (slot 1's arp PLAYED and slot 2's RANDOM as version 5 had them, 3, 4) */
            OLD(0, arp_mode) = 3;
            OLD(1, arp_mode) = 4;
        } else if (v == 6u) {                /* (UPDOWN2 as version 6 had it: kept as it is; its patches untracked) */
            OLD(0, arp_mode) = ARP_UPDOWN2;
        } else if (v == 8u) {                /* (slot 1's distortion 33 and step 3 legato: kept, its Ext 0; its LFO 1 on
                                              * the pitch at 20, LFO 2 on the cutoff at -15; slot 2's LFO 1 on
                                              * oscillator 2 at 30, LFO 2 on the pitch: none) */
            uint8_t *p0 = r + offsetof(bank_t, p), *p1 = p0 + ps;
            p0[offsetof(patch_t, dist)] = 33;
            p0[offsetof(patch_t, sq.leg[0])] = 1u << 2;
            p0[offsetof(patch_t, lfo[0].depth[0])] = DEST_PITCH;
            p0[offsetof(patch_t, lfo[0].depth[1])] = 20;
            p0[offsetof(patch_t, lfo[1].depth[0])] = DEST_CUTOFF;
            p0[offsetof(patch_t, lfo[1].depth[1])] = (uint8_t)-15;
            p1[offsetof(patch_t, lfo[0].depth[0])] = DEST_OSC2;
            p1[offsetof(patch_t, lfo[0].depth[1])] = 30;
            p1[offsetof(patch_t, lfo[1].depth[0])] = DEST_PITCH;
            p1[offsetof(patch_t, lfo[1].depth[1])] = 40;
        } else {                             /* (slot 1's steps 1 and 2 ties: nothing before them to hold, rests;
                                              * its tracking kept) */
            OLD(0, sq.step[0]) = V7_TIE;
            OLD(0, sq.step[1]) = V7_TIE;
            OLD(0, key_trk) = 3;
        }
        store_save(OBJ_PATCHES, r, offsetof(bank_t, p) + NPSLOT * ps);
        return 1;
    }
    if (!strcmp(cmd, "sysex_bank_out")) {    /* the last bank sent (GLO DUMP's), into FILE: a .syx of 32 dumps */
        if (!(fp = fopen(a, "wb")))
            return perror(a), 1;
        fwrite(sx_bank, 1, sizeof sx_bank, fp);
        fclose(fp);
        return 1;
    }
    if (!strcmp(cmd, "sysex_out")) {         /* the last dump sent */
        if (!(fp = fopen(a, "wb")))
            return perror(a), 1;
        fwrite(sx_out, 1, sizeof sx_out, fp);
        fclose(fp);
        return 1;
    }
    return 0;
}
#endif
