/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* SCHULTZ's engine (see schultz.h). Up to eight sets of three oscillators (MONO: one, PARA: one per key) into the
 * mixer's overdrive and one ladder filter, all oversampled; the envelopes, the LFOs, the modulations, portamento and
 * the arpeggiator run once a sample at the output rate. */
#include "schultz.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#ifndef RES_TOP_CUT
#define RES_TOP_CUT 0.4f
#endif

#define PI_F 3.14159265f
#define MAXOS 8
#define NHELD 16

/* ------------------------------------------------------------------ helpers --- */
static inline float clampf(float x, float lo, float hi) { return x < lo ? lo : x > hi ? hi : x; }
static inline float tanh_f(float x)      /* a cheap tanh (to +-1 by |x| = 3) */
{
    x = clampf(x, -3.0f, 3.0f);
    return x * (27.0f + x * x) / (27.0f + 9.0f * x * x);
}
static inline float tanh_g(float x) { return fabsf(x) < 1e-4f ? 1.0f : tanh_f(x) / x; }   /* the same as a gain */
static inline float blep(float t, float dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
static inline float blamp(float t, float dt)
{
    if (t < dt) { t = t / dt - 1.0f; return -t * t * t / 3.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt + 1.0f; return t * t * t / 3.0f; }
    return 0.0f;
}
static inline uint32_t rnd(uint32_t *s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }
static inline float rndf(uint32_t *s) { return (float)(rnd(s) >> 8) * (2.0f / 16777216.0f) - 1.0f; }   /* -1..1 */
static inline float mtof(float n) { return 440.0f * exp2f((n - 69.0f) / 12.0f); }
/* an envelope phase's time: 0 under 2 ms, 127 about a minute */
static inline float etime(float v) { return 0.0015f * expf(clampf(v, 0, 127) * 0.08344f); }
/* an LFO's speed: 0 one cycle in two minutes, 16..127 in semitones up to 261.6 Hz (middle C) */
static inline float lfo_hz(float s)
{
    s = clampf(s, 0, 127);
    if (s >= 16.0f) return 261.63f * exp2f((s - 127.0f) / 12.0f);
    return 0.0008f * powf(0.4307f / 0.0008f, s / 16.0f);
}
/* a modulation's amount on a pitch, in semitones for a full source (the hardware's table: 6 a semitone, 15 a fifth,
   proportional above) */
static float amt_semis(float a)
{
    static const float A[] = { 0, 6, 8, 10, 12, 13, 14, 15 }, S[] = { 0, 1, 2, 3, 4, 5, 6, 7 };
    float m = fabsf(a), s;
    if (m >= 15.0f) s = 7.0f * m / 15.0f;
    else {
        int i = 0;
        while (i < 6 && m > A[i + 1]) i++;
        s = S[i] + (S[i + 1] - S[i]) * (m - A[i]) / (A[i + 1] - A[i]);
    }
    return a < 0 ? -s : s;
}

/* the clock's values in quarter notes: 1/1 .. 1/32, each straight, dotted and triplet */
static const float CLKQ[18] = { 4, 6, 8.0f / 3, 2, 3, 4.0f / 3, 1, 1.5f, 2.0f / 3, 0.5f, 0.75f, 1.0f / 3,
                                0.25f, 0.375f, 1.0f / 6, 0.125f, 0.1875f, 1.0f / 12 };
/* the 16 rhythms: where in a bar (in 16ths) each note starts (the manual's diagram 9) */
static const float R_ON[16][16] = {
    { 0, 2, 3, 4, 6, 7, 8, 10, 11, 12, 14, 15, -1 },
    { 0, 2, 4, 7, 8, 10, 12, 15, -1 },
    { 0, 2, 4, 6, 7, 8, 10, 12, 14, 15, -1 },
    { 0, 2, 3, 4, 6, 8, 10, 11, 12, 14, -1 },
    { 0, 2, 4, 5, 7, 8, 10, 12, 13, 15, -1 },
    { 0, 1, 3, 5, 6, 8, 9, 11, 13, 14, -1 },
    { 0, 2, 4, 6, 8, 9, 11, 13, 14, -1 },
    { 0, 2, 4, 6, 7, 9, 10, 12, 14, -1 },
    { 0, 1, 2, 4, 5, 6, 8, 9, 10, 12, 13, 14, -1 },
    { 0, 1, 3, 4, 6, 7, 9, 10, 11, 12, 13, 14, -1 },
    { 0, 1, 3, 4, 6, 7, 9, 10, 11, 12, 14, -1 },
    { 0, 1, 3, 4, 6, 8, 9, 11, 12, 14, -1 },
    { 0, 2, 4, 6, 8, 9, 11, 13, 14, 15, -1 },
    { 0, 1.333f, 2, 2.667f, 4, 5.333f, 6, 6.667f, 8, 9.333f, 10, 10.667f, 12, 13.333f, 14, 14.667f },
    { 0, 1.16f, 2, 3.16f, 4, 5.16f, 6, 7.16f, 8, 9.16f, 10, 11.16f, 12, 13.16f, 14, 15.16f },
    { 0, 2.667f, 4, 6.667f, 8, 10.667f, 12, 14.667f, -1 },
};
static int r_count(int r) { int n = 0; while (n < 16 && R_ON[r][n] >= 0.0f) n++; return n; }
/* LFO 1's clocked lengths (SPEED picks one: slow to fast), in quarter notes: 8 bars .. 1/32 */
static const float LCLK[21] = { 32, 24, 16, 12, 8, 6, 4, 3, 2, 1.5f, 4.0f / 3, 1, 0.75f, 2.0f / 3, 0.5f, 0.375f,
                                1.0f / 3, 0.25f, 0.1875f, 1.0f / 6, 0.125f };

/* the half-band decimators (polyphase IIR, Laurent de Soras' design) */
static const float HB_2[10] = { 0.035572986325f, 0.132792135946f, 0.268223042129f, 0.415490782908f, 0.554392021337f,
                                0.674172987728f, 0.772192382352f, 0.850958174092f, 0.915586680728f, 0.972370292771f };
static const float HB_4[5] = { 0.043751628948f, 0.165966743828f, 0.346406252508f, 0.569034401011f, 0.837719989175f };
static const float HB_8[5] = { 0.034100817257f, 0.133628508836f, 0.293150164894f, 0.512380466010f, 0.808321839639f };
static const float *const HB_C[3] = { HB_2, HB_4, HB_8 };
static const int HB_N[3] = { 10, 5, 5 };
typedef struct { float x[10], y[10]; } hb_t;
static inline float hb_down(hb_t *h, const float *c, int nc, float in0, float in1)
{
    float a = in1, b = in0;
    int i = 0;
    for (; i + 1 < nc; i += 2) {
        float t = (a - h->y[i]) * c[i] + h->x[i]; h->x[i] = a; h->y[i] = t; a = t;
        t = (b - h->y[i + 1]) * c[i + 1] + h->x[i + 1]; h->x[i + 1] = b; h->y[i + 1] = t; b = t;
    }
    if (i < nc) { float t = (a - h->y[i]) * c[i] + h->x[i]; h->x[i] = a; h->y[i] = t; a = t; }
    return 0.5f * (a + b);
}

/* ---------------------------------------------------------------- the parts --- */
enum { ST_IDLE, ST_ATTACK, ST_DECAY, ST_SUSTAIN, ST_RELEASE, ST_DIP };   /* ST_DIP: down to zero in ~2 ms, then the attack */
typedef struct { int stage; float lvl; } env_t;

typedef struct {
    int note, on;
    float gain;
    float c, t, r;                       /* portamento: the pitch now, its target, its rate */
    float ph[3], lp[3];
    float drift[3][2];
} slot_t;

struct sz {
    float sr, osr;
    int os, offline;
    float p[SZ_NPARAM], ps[SZ_NPARAM];
    float smooth;
    int held[NHELD], nheld;
    int sus, sustained[128];
    int latched[NHELD], nlatched, latch_fresh;
    int gate;
    float vel, bendv, mw, at, breath, ctrlx, bright;
    slot_t sl[SZ_PARA];
    int last_note;
    uint32_t seed;
    float y[4], gprev, dcx, dcy;    /* the ladder's stages and its last coefficient (< 0: none yet) */
    float shz, hpz;                 /* the Pulse's output coupling: bass shelf and low cut */
    float pk[7];
    hb_t hb[3];
    env_t env[2];
    float l1ph, l1sh, l1val, l2ph, l2val, l2fade;
    float host_bpm;
    double host_ppq, ppq;
    int host_playing;
    long arp_step;
    int arp_idx, arp_dir, arp_note, arp_gate_on, arp_first;
    double arp_off_at;
    unsigned char kcount[128];   /* how often a key is down: a DAW may start a note again before ending it */
    unsigned kagain[128];   /* when it came again (the old note-off follows at once, in a DAW) */
    unsigned keyclock;
};

/* ------------------------------------------------------------------ parameters --- */
static void set_os(sz_t *k)
{
    int q = (int)k->p[P_QUALITY];
    int os = q == Q_ECO ? 1 : q == Q_HIGH ? 2 : q == Q_ULTRA ? 4 : q == Q_MAX ? 8 : (k->offline ? 8 : 4);
    if (os != k->os) { k->os = os; k->osr = k->sr * (float)os; memset(k->hb, 0, sizeof k->hb); }
}
void sz_param(sz_t *k, int p, float v)
{
    if (p < 0 || p >= SZ_NPARAM) return;
    v = clampf(roundf(v), sz_param_min(p), sz_param_max(p));
    k->p[p] = v;
    if (SZ_PARAMS[p].kind == PK_CHOICE) k->ps[p] = v;
    if (p == P_QUALITY) set_os(k);
}
float sz_get(const sz_t *k, int p) { return p >= 0 && p < SZ_NPARAM ? k->p[p] : 0.0f; }
void sz_defaults(sz_t *k)
{
    for (int i = 0; i < SZ_NPARAM; i++) { k->p[i] = SZ_PARAMS[i].def; k->ps[i] = k->p[i]; }
    set_os(k);
}

sz_t *sz_new(float sr)
{
    sz_t *k = (sz_t *)calloc(1, sizeof(sz_t));
    if (!k) return 0;
    k->gprev = -1.0f;
    k->seed = 0x5C407A11u;
    k->arp_note = -1;
    k->bright = 0.5f;
    k->last_note = 48;
    for (int s = 0; s < SZ_PARA; s++) {
        slot_t *q = &k->sl[s];
        q->note = 48; q->c = q->t = 48.0f;
        for (int o = 0; o < 3; o++) q->ph[o] = 0.13f + 0.29f * (float)o + 0.07f * (float)s;
    }
    sz_set_rate(k, sr);
    sz_defaults(k);
    return k;
}
void sz_free(sz_t *k) { free(k); }
void sz_set_rate(sz_t *k, float sr)
{
    k->sr = sr > 1000.0f ? sr : 44100.0f;
    k->os = 0;
    set_os(k);
    k->smooth = 1.0f - expf(-1.0f / (0.006f * k->sr));
    sz_all_off(k);
}

/* ---------------------------------------------------------------------- the keys --- */
static int arp_on(const sz_t *k) { return (int)k->p[P_AR_ACTIVE] != AA_OFF; }
static int para(const sz_t *k) { return (int)k->p[P_VOICES] == VO_PARA && !arp_on(k); }

/* a new note's envelopes, by their TRIGGER: single (only from silence) or retrigger (every note); 1 from zero, 2 from
   where it is */
static void triggers(sz_t *k, int was_gate)
{
    for (int e = 0; e < 2; e++) {
        int t = (int)k->p[P_E(e, 5)];
        int retrig = t == TR_RETRIG1 || t == TR_RETRIG2;
        if (was_gate && !retrig) continue;
        /* SINGLE 1 / RETRIG 1 start from zero: a level still sounding (a release, a held note) goes there in about
           2 ms instead of at once - a jump of the VCA's envelope is a click */
        k->env[e].stage = (t == TR_SINGLE1 || t == TR_RETRIG1) && k->env[e].lvl > 0.002f ? ST_DIP : ST_ATTACK;
        if (k->env[e].stage == ST_ATTACK && (t == TR_SINGLE1 || t == TR_RETRIG1)) k->env[e].lvl = 0.0f;
    }
    int t1 = (int)k->p[P_E1_TRIG];
    if (!was_gate || t1 == TR_RETRIG1 || t1 == TR_RETRIG2) k->l2fade = 0.0f;   /* LFO 2's DELAY starts over */
    if (!was_gate && (int)k->p[P_L1_SHAPE] == L1_SH && k->p[P_L1_SPEED] < 0.5f) k->l1sh = rndf(&k->seed);
}

static void slot_set(sz_t *k, slot_t *q, int note, int legato)
{
    q->note = note;
    q->t = (float)note;
    int on = k->p[P_PORTA] > 0.5f && ((int)k->p[P_PORTA_MODE] == PM_NORMAL || legato);
    if (!on) q->c = q->t;
    float tm = 0.004f * powf(2500.0f, k->p[P_PORTA] / 127.0f);
    q->r = fabsf(q->t - q->c) / tm;
}

static void mono_assign(sz_t *k, int retrig)
{
    int notes[NHELD], n = 0;
    if (arp_on(k)) { if (k->arp_note >= 0) notes[n++] = k->arp_note; }
    else for (int i = 0; i < k->nheld; i++) notes[n++] = k->held[i];
    slot_t *q = &k->sl[0];
    if (n == 0) { k->gate = 0; return; }
    int note = notes[n - 1];                 /* the last note played */
    int was = k->gate;
    if (note != q->note || !q->on || retrig) slot_set(k, q, note, was);
    q->on = 1;
    for (int s = 1; s < SZ_PARA; s++) k->sl[s].on = 0;
    k->gate = 1;
    k->last_note = note;
    if (retrig) triggers(k, was);
}

static void para_on(sz_t *k, int note)
{
    int was = k->gate;
    if (!was) for (int s = 0; s < SZ_PARA; s++) k->sl[s].on = 0;
    int pick = -1;
    for (int s = 0; s < SZ_PARA && pick < 0; s++) if (k->sl[s].on && k->sl[s].note == note) pick = s;
    for (int s = 0; s < SZ_PARA && pick < 0; s++) if (!k->sl[s].on && k->sl[s].gain < 0.02f) pick = s;
    for (int s = 0; s < SZ_PARA && pick < 0; s++) if (!k->sl[s].on) pick = s;
    if (pick < 0) {
        int oldest = k->held[0];
        for (int s = 0; s < SZ_PARA; s++) if (k->sl[s].note == oldest) pick = s;
        if (pick < 0) pick = 0;
    }
    slot_set(k, &k->sl[pick], note, was);
    k->sl[pick].on = 1;
    k->gate = 1;
    k->last_note = note;
    triggers(k, was);
}

static void held_remove(sz_t *k, int note)
{
    for (int i = 0; i < k->nheld; i++)
        if (k->held[i] == note) {
            memmove(&k->held[i], &k->held[i + 1], sizeof(int) * (size_t)(k->nheld - i - 1));
            k->nheld--;
            return;
        }
}

static void sz_note_off_k(sz_t *k, int note);
static void sz_note_on_k(sz_t *k, int note, float vel)
{
    if (note < 0 || note > 127) return;
    k->sustained[note] = 0;
    held_remove(k, note);
    if (k->nheld >= NHELD) { memmove(&k->held[0], &k->held[1], sizeof(int) * (NHELD - 1)); k->nheld--; }
    k->held[k->nheld++] = note;
    k->vel = vel;
    if (arp_on(k)) {
        int hold = (int)k->p[P_AR_ACTIVE] == AA_HOLD;
        if (k->latch_fresh || (!hold && k->nheld == 1)) { k->nlatched = 0; k->latch_fresh = 0; }
        int dup = 0;
        for (int i = 0; i < k->nlatched; i++) if (k->latched[i] == note) dup = 1;
        if (!dup && k->nlatched < 10) k->latched[k->nlatched++] = note;   /* (up to 10 notes, as the hardware) */
        if (!k->arp_first && k->arp_note < 0) {
            k->arp_first = 1;
            if (!(k->p[P_AR_TEMPO] <= SZ_TEMPO_MID && k->host_playing)) k->ppq = 0;
            k->arp_step = -1;            /* (the first key plays at once) */
            k->arp_idx = -1; k->arp_dir = 1;
        }
        return;
    }
    if (para(k)) para_on(k, note);
    else mono_assign(k, 1);
}

static void sz_note_off_k(sz_t *k, int note)
{
    if (note < 0 || note > 127) return;
    if (k->sus) { k->sustained[note] = 1; return; }
    held_remove(k, note);
    if (arp_on(k)) {
        if (k->nheld == 0) {
            if ((int)k->p[P_AR_ACTIVE] == AA_HOLD) k->latch_fresh = 1;
            else {
                k->nlatched = 0; k->arp_first = 0;
                k->gate = 0;                    /* (the note of a patch before the arp came on, held all along: it ends) */
                for (int s2 = 0; s2 < SZ_PARA; s2++) k->sl[s2].on = 0;
            }
        } else if ((int)k->p[P_AR_ACTIVE] != AA_HOLD) {
            for (int i = 0; i < k->nlatched; i++)
                if (k->latched[i] == note) { memmove(&k->latched[i], &k->latched[i + 1], sizeof(int) * (size_t)(k->nlatched - i - 1)); k->nlatched--; break; }
        }
        return;
    }
    if (para(k)) {
        if (k->nheld == 0) { k->gate = 0; return; }
        for (int s = 0; s < SZ_PARA; s++) if (k->sl[s].on && k->sl[s].note == note) k->sl[s].on = 0;
        return;
    }
    if (k->nheld > 0) mono_assign(k, 0);    /* back to the key still held (as a monosynth: no new attack) */
    else k->gate = 0;
}

void sz_sustain(sz_t *k, int on)
{
    k->sus = on;
    if (!on) for (int n = 0; n < 128; n++) if (k->sustained[n]) { k->sustained[n] = 0; sz_note_off(k, n); }
}
void sz_bend(sz_t *k, float v) { k->bendv = clampf(v, -1, 1); }
void sz_pressure(sz_t *k, float v) { k->at = clampf(v, 0, 1); }
void sz_brightness(sz_t *k, float v) { k->bright = clampf(v, 0, 1); }
void sz_cc(sz_t *k, int cc, float v)
{
    v = clampf(v, 0, 1);
    if (cc == 1) k->mw = v;
    if (cc == 2) k->breath = v;
    if (cc == (int)k->p[P_CTRLX]) k->ctrlx = v;
    if (cc == 74) k->bright = v;
}
void sz_transport(sz_t *k, float bpm, double ppq, int playing) { k->host_bpm = bpm; k->host_ppq = ppq; k->host_playing = playing; }
void sz_offline(sz_t *k, int on) { if (k->offline != on) { k->offline = on; set_os(k); } }

void sz_all_off(sz_t *k)
{
    memset(k->kcount, 0, sizeof k->kcount);
    k->nheld = 0; k->nlatched = 0; k->gate = 0; k->arp_note = -1; k->arp_first = 0; k->arp_gate_on = 0;
    memset(k->sustained, 0, sizeof k->sustained);
    for (int e = 0; e < 2; e++) { k->env[e].stage = ST_IDLE; k->env[e].lvl = 0; }
    memset(k->y, 0, sizeof k->y);
    k->gprev = -1.0f; k->dcx = k->dcy = 0;
    k->shz = k->hpz = 0;
    memset(k->hb, 0, sizeof k->hb);
    for (int s = 0; s < SZ_PARA; s++) { k->sl[s].on = 0; k->sl[s].gain = 0; k->sl[s].lp[0] = k->sl[s].lp[1] = k->sl[s].lp[2] = 0; }
}

/* ---------------------------------------------------------------- the arpeggiator --- */
static int arp_next(sz_t *k)
{
    int n = k->nlatched;
    if (n == 0) return -1;
    int notes[NHELD];
    memcpy(notes, k->latched, sizeof(int) * (size_t)n);
    int mode = (int)k->p[P_AR_MODE];
    int assign = mode >= AM_AS_UP;
    if (!assign)
        for (int i = 1; i < n; i++) for (int j = i; j > 0 && notes[j] < notes[j - 1]; j--) { int t = notes[j]; notes[j] = notes[j - 1]; notes[j - 1] = t; }
    int octs = (int)k->p[P_AR_RANGE], total = n * octs;
    if (mode == AM_RANDOM) {
        int i = (int)(rnd(&k->seed) % (uint32_t)total);
        return (int)clampf((float)(notes[i % n] + 12 * (i / n)), 0, 127);
    }
    if (k->arp_idx < 0) { k->arp_idx = 0; k->arp_dir = 1; }
    else if (mode == AM_ALT || mode == AM_AS_ALT) {
        if (total < 2) k->arp_idx = 0;
        else {
            int nx = k->arp_idx + k->arp_dir;
            if (nx >= total || nx < 0) { k->arp_dir = -k->arp_dir; nx = k->arp_idx + k->arp_dir; }
            k->arp_idx = nx;
        }
    } else k->arp_idx = (k->arp_idx + 1) % total;
    int i = k->arp_idx;
    if (mode == AM_DOWN || mode == AM_AS_DOWN) i = total - 1 - i;
    return (int)clampf((float)(notes[i % n] + 12 * (i / n)), 0, 127);
}

static float clock_bpm(const sz_t *k)
{
    if (k->p[P_AR_TEMPO] <= SZ_TEMPO_MID) return k->host_bpm > 1.0f ? k->host_bpm : 120.0f;
    return k->p[P_AR_TEMPO];
}

static void arp_tick(sz_t *k)
{
    int on = arp_on(k);
    if (!on || k->nlatched == 0) {
        if (k->arp_note >= 0 || k->arp_gate_on) {
            k->arp_note = -1; k->arp_gate_on = 0; k->gate = 0;
            if (!on && k->nheld) { if (para(k)) for (int i = 0; i < k->nheld; i++) para_on(k, k->held[i]); else mono_assign(k, 1); }
        }
        k->arp_first = 0;
        return;
    }
    double pos = k->ppq;
    int clk = (int)k->p[P_AR_CLOCK];
    long step;
    double off;
    if (clk < 18) {
        double L = CLKQ[clk];
        step = (long)floor(pos / L);
        off = ((double)step + 0.5) * L;
    } else {
        int r = clk - 18, n = r_count(r);
        long bar = (long)floor(pos / 4.0);
        double in = (pos - (double)bar * 4.0) * 4.0;   /* in 16ths */
        int idx = 0;
        while (idx + 1 < n && in >= R_ON[r][idx + 1]) idx++;
        step = bar * n + idx;
        double next = idx + 1 < n ? R_ON[r][idx + 1] : 16.0;
        off = (double)bar * 4.0 + (R_ON[r][idx] + (next - R_ON[r][idx]) * 0.6) / 4.0;
    }
    if (step != k->arp_step) {
        k->arp_step = step;
        int note = arp_next(k);
        k->arp_off_at = off;
        if (note >= 0) {
            if (k->arp_gate_on) k->gate = 0;      /* (a new attack each step) */
            k->arp_note = note;
            k->arp_gate_on = 1;
            mono_assign(k, 1);
        }
    }
    if (k->arp_gate_on && pos >= k->arp_off_at) { k->arp_gate_on = 0; k->gate = 0; }
}

/* ------------------------------------------------------------------------ envelopes --- */
static float env_tick(env_t *e, const float *P, int base, float dt, int gate, float key)
{
    float kscale = exp2f((key - 64.0f) / 12.0f * P[base + 4] / 32.0f);   /* KEYTRACK: the phases longer or shorter by the note */
    if (!gate && e->stage != ST_IDLE && e->stage != ST_RELEASE) e->stage = ST_RELEASE;
    float s = P[base + 2] / 127.0f;
    switch (e->stage) {
    case ST_IDLE: break;
    case ST_DIP:
        e->lvl *= expf(-dt / 0.0006f);
        if (e->lvl < 0.002f) { e->lvl = 0.0f; e->stage = ST_ATTACK; }
        break;
    case ST_ATTACK:
        e->lvl += (1.25f - e->lvl) * (1.0f - expf(-dt / (etime(P[base]) * kscale * 0.55f)));
        if (e->lvl >= 1.0f) { e->lvl = 1.0f; e->stage = ST_DECAY; }
        break;
    case ST_DECAY:
        e->lvl = s + (e->lvl - s) * expf(-dt / (etime(P[base + 1]) * kscale * 0.25f));
        if (fabsf(e->lvl - s) < 0.001f) e->stage = ST_SUSTAIN;
        break;
    case ST_SUSTAIN: e->lvl = s; break;
    case ST_RELEASE:
        e->lvl *= expf(-dt / (etime(P[base + 3]) * kscale * 0.25f));
        if (e->lvl < 0.0003f) { e->lvl = 0; e->stage = ST_IDLE; }
        break;
    }
    return e->lvl;
}

/* one oscillator's sample: pulse (pw 0.01..0.5), saw or triangle.
 * Shapes and levels measured on a real Pulse (recordings by Gonzini Gonz, C-1..C5):
 * the square half as high as the saw (just as loud), the triangle about 4 dB louder, and the
 * triangle carries a small saw part (a little step at its bottom, the second harmonic). */
#define LV_PULSE 0.55f
#define LV_TRI   1.55f
static inline float osc_wave(float ph, float dt, int shape, float pw)
{
    switch (shape) {
    case SH_PULSE: {
        float q = ph + 1.0f - pw; q -= floorf(q);
        return ((ph < pw ? 1.0f : -1.0f) + blep(ph, dt) - blep(q, dt) - (2.0f * pw - 1.0f)) * LV_PULSE;
    }
    case SH_TRI: {
        float tri = 1.0f - 4.0f * fabsf(ph - 0.5f);
        float h = ph + 0.5f; h -= floorf(h);
        tri += 4.0f * dt * (blamp(ph, dt) - blamp(h, dt));
        return (tri - 0.035f * (2.0f * ph - 1.0f - blep(ph, dt))) * LV_TRI;
    }
    default:
        return 2.0f * ph - 1.0f - blep(ph, dt);
    }
}

/* ------------------------------------------------------------------------- render --- */
static void sources(sz_t *k, float *src, float l1, float l2)
{
    float e1 = k->env[0].lvl, e2 = k->env[1].lvl;
    float follow = k->sl[0].c + k->bendv * k->p[P_BEND];
    src[MS_OFF] = 0; src[MS_LFO1] = l1; src[MS_LFO1_MW] = l1 * k->mw; src[MS_LFO1_AT] = l1 * k->at; src[MS_LFO2] = l2;
    src[MS_LFO2_ENV1] = l2 * e1; src[MS_ENV1] = e1; src[MS_ENV2] = e2; src[MS_VEL] = k->vel;
    src[MS_KEY] = ((float)k->last_note - 60.0f) / 90.0f; src[MS_FOLLOW] = (follow - 60.0f) / 90.0f;
    src[MS_BEND] = k->bendv; src[MS_MW] = k->mw; src[MS_AT] = k->at; src[MS_BREATH] = k->breath; src[MS_CTRLX] = k->ctrlx;
}
/* a modulation into a pitch, in semitones: KEYTRACK and PITCH FOLLOW linear (45: 1:1), the rest by the table */
static float pitch_mod(int s, float amt, const float *src)
{
    if (s == MS_KEY || s == MS_FOLLOW) return amt * 2.0f * src[s];
    return amt_semis(amt) * src[s];
}

void sz_render(sz_t *k, float *L, float *R, int n)
{
    k->keyclock += (unsigned)n;
    const float dt = 1.0f / k->sr;
    const int os = k->os;
    const float odt = 1.0f / k->osr;
    for (int i = 0; i < n; i++) {
        for (int p = 0; p < SZ_NPARAM; p++) k->ps[p] += (k->p[p] - k->ps[p]) * k->smooth;
        const float *P = k->ps;
        float bpm = clock_bpm(k);
        if (k->p[P_AR_TEMPO] <= SZ_TEMPO_MID && k->host_playing) k->ppq = k->host_ppq + (double)i * (double)k->host_bpm / 60.0 * (double)dt;
        else k->ppq += (double)bpm / 60.0 * (double)dt;
        arp_tick(k);

        /* the sources (the LFOs of the sample before for the matrix's own speed modulation) */
        float src[NMS];
        sources(k, src, k->l1val, k->l2val);
        /* the matrix: first what goes to MOD 1's amount, then everything */
        float d[NMD];
        memset(d, 0, sizeof d);
        float amt[SZ_UNITS];
        for (int u = 0; u < SZ_UNITS; u++) amt[u] = P[MUP(u, MU_AMT)];
        for (int u = 1; u < SZ_UNITS; u++)
            if ((int)k->p[MUP(u, MU_DEST)] == MD_MOD1_AMT) amt[0] += amt[u] * 2.0f * src[(int)k->p[MUP(u, MU_SRC)]];
        amt[0] = clampf(amt[0], -64, 63);
        for (int u = 0; u < SZ_UNITS; u++) {
            int s = (int)k->p[MUP(u, MU_SRC)], dst = (int)k->p[MUP(u, MU_DEST)];
            if (s == MS_OFF || dst == MD_MOD1_AMT) continue;
            if (dst <= MD_O3_PITCH) d[dst] += pitch_mod(s, amt[u], src);
            else d[dst] += amt[u] * 2.0f * src[s];
        }
        /* LFO 1: free (SPEED, modulated) or clocked (SPEED picks a length, the phase follows the clock) */
        int l1s = (int)k->p[P_L1_SHAPE];
        float l1;
        {
            int clk = l1s >= L1_TRI_CLK;
            if (clk) {
                int idx = (int)clampf(P[P_L1_SPEED] * 21.0f / 128.0f, 0, 20);
                double ph = k->ppq / LCLK[idx];
                k->l1ph = (float)(ph - floor(ph));
            } else {
                float hz = lfo_hz(P[P_L1_SPEED] + d[MD_L1_SPEED]);
                float before = k->l1ph;
                k->l1ph += hz * dt;
                if (k->l1ph >= 1.0f) k->l1ph -= floorf(k->l1ph);
                if (k->l1ph < before && !(l1s == L1_SH && P[P_L1_SPEED] < 0.5f)) k->l1sh = rndf(&k->seed);
            }
            float p = k->l1ph;
            int sh = clk ? (l1s == L1_TRI_CLK ? L1_TRI : l1s == L1_SAW_CLK ? L1_SAW : L1_PULSE) : l1s;
            switch (sh) {
            case L1_SINE: l1 = sinf(2.0f * PI_F * p); break;
            case L1_TRI: l1 = 1.0f - 4.0f * fabsf(p - 0.5f); break;
            case L1_SAW: l1 = 1.0f - 2.0f * p; break;
            case L1_PULSE: l1 = p < 0.5f ? 1.0f : -1.0f; break;
            default: l1 = k->l1sh; break;
            }
            k->l1val = l1;
        }
        /* LFO 2: a triangle, fading in after DELAY */
        float l2;
        {
            k->l2ph += lfo_hz(P[P_L2_SPEED]) * dt;
            if (k->l2ph >= 1.0f) k->l2ph -= floorf(k->l2ph);
            float dl = k->p[P_L2_DELAY] < 0.5f ? 0.0f : 0.002f * powf(30000.0f, (P[P_L2_DELAY] - 1.0f) / 126.0f);
            k->l2fade = dl <= 0.0f ? 1.0f : clampf(k->l2fade + dt / dl, 0, 1);
            l2 = (1.0f - 4.0f * fabsf(k->l2ph - 0.5f)) * k->l2fade;
            k->l2val = l2;
        }
        sources(k, src, l1, l2);

        float key = (float)k->last_note;
        float e1 = env_tick(&k->env[0], P, P_E1_A, dt, k->gate, key);
        float e2 = env_tick(&k->env[1], P, P_E2_A, dt, k->gate, key);

        /* the pitches */
        float common = pitch_mod((int)k->p[P_PM_SRC], P[P_PM_AMT], src) + d[MD_PITCH] + k->bendv * P[P_BEND] +
                       12.0f * log2f(P[P_MASTER] / 440.0f);
        float base[3];
        static const int SEMI[3] = { P_O1_SEMI, P_O2_SEMI, P_O3_SEMI }, TUNE[3] = { P_O1_TUNE, P_O2_TUNE, P_O3_TUNE };
        for (int o = 0; o < 3; o++) base[o] = P[SEMI[o]] + P[TUNE[o]] / 64.0f + common + d[MD_O1_PITCH + o];
        int key2 = k->p[P_O2_KEY] > 0.5f;
        int sh[3] = { (int)k->p[P_O1_SHAPE], (int)k->p[P_O2_SHAPE], (int)k->p[P_O3_SHAPE] };
        float pw1 = 0.01f + 0.49f * clampf(P[P_O1_PW] + d[MD_PW1], 0, 127) / 127.0f;
        float pw2 = 0.01f + 0.49f * clampf(P[P_O2_PW] + d[MD_PW2], 0, 127) / 127.0f;

        /* portamento, each slot's fade */
        int npl = 0;
        const float fade = 1.0f - expf(-dt / 0.003f);
        for (int s = 0; s < SZ_PARA; s++) {
            slot_t *q = &k->sl[s];
            q->gain += ((q->on ? 1.0f : 0.0f) - q->gain) * fade;
            if (q->gain < 1e-4f && !q->on) { q->gain = 0; continue; }
            npl++;
            float dd = q->t - q->c;
            if (fabsf(dd) > 1e-6f) {
                float st = q->r * dt;
                q->c = fabsf(dd) <= st ? q->t : q->c + (dd > 0 ? st : -st);
            }
            for (int o = 0; o < 3; o++) {
                const float a = 2.0f * PI_F * 0.2f * dt;   /* (slower, as OBERBUERGERMEISTER: never a jitter) */
                q->drift[o][0] += (rndf(&k->seed) * 11.0f - q->drift[o][0]) * a;
                q->drift[o][1] += (q->drift[o][0] - q->drift[o][1]) * a;
            }
        }
        float pscale = npl > 1 ? 1.0f / (1.0f + 0.32f * (float)(npl - 1)) : 1.0f;

        /* the mixer: 40 on one oscillator reaches the overdrive */
        float g[3] = { clampf(P[P_MX_O1] + d[MD_O1_LVL], 0, 127) / 40.0f, clampf(P[P_MX_O2] + d[MD_O2_LVL], 0, 127) / 40.0f,
                       clampf(P[P_MX_O3] + d[MD_O3_LVL], 0, 127) / 40.0f };
        float gn = clampf(P[P_MX_NOISE] + d[MD_NOISE], 0, 127) / 40.0f;

        /* the cutoff in semitones (57 with KEYTRACK 32: the note's pitch); CC 74 moves it around the knob */
        float vs = P[P_F_VEL] / 64.0f;
        float velf = vs >= 0 ? 1.0f - vs * (1.0f - k->vel) : 1.0f + vs * k->vel;
        float fk = para(k) ? (float)k->last_note : k->sl[0].c;
        float semis = P[P_CUTOFF] + 3.0f + (fk - 60.0f) * P[P_F_KEY] / 32.0f + P[P_F_ENV] / 64.0f * 120.0f * e1 * velf +
                      P[P_F_MOD] * 2.0f * src[(int)k->p[P_F_MODSRC]] + d[MD_CUTOFF] + (k->bright - 0.5f) * 72.0f;
        float hz = clampf(mtof(clampf(semis, -10.0f, 136.0f)), 8.0f, 0.42f * k->osr);
        /* the ladder's coefficient, prewarped: cutoff and the resonance's pitch stay where the knob says, at every QUALITY */
        const float gT = tanf(PI_F * hz * odt), g0 = k->gprev < 0.0f ? gT : k->gprev;
        k->gprev = gT;
        float kres = 1.52f * clampf((P[P_RES] + d[MD_RES]) / 127.0f, 0, 1);
        {   /* the resonance gives out towards the very top, as an analogue filter's does: no piercing whistle with
             * CUTOFF and RESONANCE all the way up (from 10 kHz to 17.5 kHz; below as before) */
            float tt = clampf((log2f(hz) - 13.29f) * (1.0f / 0.81f), 0, 1);
            kres *= 1.0f - RES_TOP_CUT * tt * (2.0f - tt);
        }

        float dts[SZ_PARA][3];
        for (int s = 0; s < SZ_PARA; s++) {
            slot_t *q = &k->sl[s];
            if (q->gain <= 0.0f) continue;
            for (int o = 0; o < 3; o++) {
                float nn = (o == 1 && !key2 ? 60.0f : q->c) + base[o] + q->drift[o][1] * 0.024f;
                dts[s][o] = clampf(mtof(nn), 1.0f, o == 2 ? 4250.0f : 8500.0f) * odt;
            }
        }
        const float edge = 1.0f - expf(-2.0f * PI_F * 14000.0f * odt);
        /* measured on the hardware: +4 dB below about 90 Hz, a gentle low cut at 6 Hz. It gives the
           saw its dip after the reset and the square its bowed tops (and the bass its weight). */
        const float shc = 1.0f - expf(-2.0f * PI_F * 90.0f * odt), hpc = 1.0f - expf(-2.0f * PI_F * 6.0f * odt);
        float acc[MAXOS];
        for (int ss = 0; ss < os; ss++) {
            float mx = 0.0f;
            for (int s = 0; s < SZ_PARA; s++) {
                slot_t *q = &k->sl[s];
                if (q->gain <= 0.0f) continue;
                /* OSC 3 first: it is SYNC's master and XMOD's partner */
                float d3 = dts[s][2];
                float o3 = osc_wave(q->ph[2], d3, sh[2], 0.5f);
                float sq3 = q->ph[2] < 0.5f ? 1.0f : -1.0f;
                q->ph[2] += d3;
                int wrap = 0; float frac = 0;
                if (q->ph[2] >= 1.0f) { q->ph[2] -= 1.0f; wrap = 1; frac = q->ph[2] / d3; }
                float d2 = dts[s][1];
                float o2 = sh[1] == SH_XMOD ? -((q->ph[1] < pw2 ? 1.0f : -1.0f) * sq3) * LV_PULSE : osc_wave(q->ph[1], d2, sh[1], pw2);
                q->ph[1] += d2;
                if (k->p[P_O2_SYNC] > 0.5f && wrap) q->ph[1] = frac * d2;
                if (q->ph[1] >= 1.0f) q->ph[1] -= floorf(q->ph[1]);
                float d1 = dts[s][0];
                float o1 = osc_wave(q->ph[0], d1, sh[0], pw1);
                q->ph[0] += d1;
                if (q->ph[0] >= 1.0f) q->ph[0] -= 1.0f;
                float ov[3] = { o1, o2, o3 };
                for (int o = 0; o < 3; o++) { q->lp[o] += (ov[o] - q->lp[o]) * edge; ov[o] = q->lp[o]; }
                mx += (ov[0] * g[0] + ov[1] * g[1] + ov[2] * g[2]) * q->gain;
            }
            mx *= pscale;
            k->shz += (mx - k->shz) * shc;
            mx = (mx + 0.63f * k->shz) * 0.925f;
            k->hpz += (mx - k->hpz) * hpc;
            mx -= k->hpz;
            {   /* pink noise (Paul Kellet's filter on white) */
                float w = rndf(&k->seed), *b = k->pk;
                b[0] = 0.99886f * b[0] + w * 0.0555179f; b[1] = 0.99332f * b[1] + w * 0.0750759f;
                b[2] = 0.96900f * b[2] + w * 0.1538520f; b[3] = 0.86650f * b[3] + w * 0.3104856f;
                b[4] = 0.55000f * b[4] + w * 0.5329522f; b[5] = -0.7616f * b[5] - w * 0.0168980f;
                float pink = (b[0] + b[1] + b[2] + b[3] + b[4] + b[5] + b[6] + w * 0.5362f) * 0.2f;
                b[6] = w * 0.115926f;
                mx += pink * gn * 1.4f;
            }
            /* the mixer's output into the filter: slightly saturated by 40, flowing into total distortion */
            float x = tanh_f(mx * 0.95f + 0.04f) - 0.03998f;
            /* the ladder: four zero-delay one-pole stages, the feedback solved in the same sample. Each transistor pair's
             * tanh is taken as a gain (tanh(x) / x) from its stage's state; the input's, which works hardest, is solved twice */
            float gg = g0 + (gT - g0) * ((float)(ss + 1) / (float)os);   /* (the coefficient glides over the sub-samples) */
            float G = gg / (1.0f + gg), ia = 1.0f / (1.0f + gg);
            float t1 = tanh_g(k->y[0]), t2 = tanh_g(k->y[1]), t3 = tanh_g(k->y[2]);
            float xi = x * 0.75f * (1.0f + 1.9f * kres), kq = 4.0f * kres;
            float S = ia * (k->y[3] + G * t3 * (k->y[2] + G * t2 * (k->y[1] + G * t1 * k->y[0])));
            float Gp = G * G * G * G * t1 * t2 * t3;
            float e = xi - kq * (Gp * xi + S) / (1.0f + kq * Gp), t0 = tanh_g(e);
            e = xi - kq * (Gp * t0 * xi + S) / (1.0f + kq * Gp * t0);
            float in = tanh_f(e), lp = 0.0f;
            const float tj[4] = { t1, t2, t3, 1.0f };
            for (int j = 0; j < 4; j++) {
                float v = (in - k->y[j]) * G;
                lp = v + k->y[j];
                k->y[j] = lp + v;
                in = lp * tj[j];
            }
            acc[ss] = lp * (1.0f + 0.5f * kres) * 1.3f;
        }
        float o;
        if (os == 1) o = acc[0];
        else {
            int m = os;
            float buf[MAXOS];
            memcpy(buf, acc, sizeof(float) * (size_t)os);
            int st = os == 8 ? 2 : os == 4 ? 1 : 0;
            while (m > 1) {
                for (int j = 0; j < m / 2; j++) buf[j] = hb_down(&k->hb[st], HB_C[st], HB_N[st], buf[2 * j], buf[2 * j + 1]);
                m /= 2; st--;
            }
            o = buf[0];
        }
        float dc = o - k->dcx + 0.9995f * k->dcy;
        k->dcx = o; k->dcy = dc;
        /* the VCA: ENV 2, VOLUME, VELO SENS, PANNING */
        float va = P[P_A_VEL] / 64.0f;
        float velv = va >= 0 ? 1.0f - va * (1.0f - k->vel) : 1.0f + va * k->vel;
        float vol = clampf(P[P_VOLUME] + d[MD_VOLUME], 0, 127) / 127.0f;
        float out = tanh_f(dc * e2 * velv * 1.1f) / 1.1f * vol * vol * 1.25f;
        float pan = clampf((P[P_PAN] + d[MD_PAN]) / 64.0f, -1, 1);
        float a = (pan + 1.0f) * 0.25f * PI_F;
        L[i] = out * cosf(a) * 1.4142f;
        R[i] = out * sinf(a) * 1.4142f;
    }
    if (k->host_playing) k->host_ppq += (double)n * (double)k->host_bpm / 60.0 * (double)dt;
}

/* ----------------------------------------------------------------------- the panel --- */
int sz_sounding(const sz_t *k, int *notes, int max)
{
    if (k->env[1].stage == ST_IDLE) return 0;
    int c = 0;
    for (int s = 0; s < SZ_PARA && c < max; s++) if (k->sl[s].gain > 0.5f) notes[c++] = k->sl[s].note;
    return c;
}
float sz_env(const sz_t *k, int which) { return k->env[which & 1].lvl; }
float sz_lfo(const sz_t *k, int which) { return which ? k->l2val : k->l1val; }

/* the same note again before its end (a DAW's next chord sharing a note, its note-on before the old note-off): the key
   counts twice, and the old note-off does not cut the new note (in the arpeggio or a voice) */
void sz_note_on(sz_t *k, int note, float vel)
{
    if (vel <= 0.0f) { sz_note_off(k, note); return; }
    if (note < 0 || note > 127) { sz_note_on_k(k, note, vel); return; }
    int k_ = (note);
    if (k->kcount[k_] > 0) k->kagain[k_] = k->keyclock;
    if (k->kcount[k_] < 255) k->kcount[k_]++;
    sz_note_on_k(k, note, vel);
}
void sz_note_off(sz_t *k, int note)
{
    if (note < 0 || note > 127) { sz_note_off_k(k, note); return; }
    int k_ = (note);
    if (k->kcount[k_] > 1 && k->keyclock - k->kagain[k_] < 1024u) { k->kcount[k_]--; return; }
    k->kcount[k_] = 0;
    sz_note_off_k(k, note);
}
