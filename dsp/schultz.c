/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* SCHULTZ's engine (see schultz.h). Up to eight sets of three oscillators (MONO: one, PARA: one per key) into one
 * mixer, the DRIVE stage and one ladder filter, all oversampled; the envelopes, the LFOs, glide and the arpeggiator
 * run once a sample at the output rate. */
#include "schultz.h"
#include "fx.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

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
static inline float blep(float t, float dt)   /* PolyBLEP: the step's correction at phase t */
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}
static inline float blamp(float t, float dt)  /* PolyBLAMP: the kink's correction (the triangle's corners) */
{
    if (t < dt) { t = t / dt - 1.0f; return -t * t * t / 3.0f; }
    if (t > 1.0f - dt) { t = (t - 1.0f) / dt + 1.0f; return t * t * t / 3.0f; }
    return 0.0f;
}
static inline uint32_t rnd(uint32_t *s) { *s ^= *s << 13; *s ^= *s >> 17; *s ^= *s << 5; return *s; }
static inline float rndf(uint32_t *s) { return (float)(rnd(s) >> 8) * (2.0f / 16777216.0f) - 1.0f; }   /* -1..1 */
static inline float mtof(float n) { return 440.0f * exp2f((n - 69.0f) / 12.0f); }
static inline float ktime(float v) { return 0.001f * powf(10000.0f, v); }          /* 1 ms .. 10 s */
static inline float bip(float v) { return (v - 0.5f) * 2.0f; }                    /* -1..1 */
static inline float curve2(float e) { return e * fabsf(e); }                       /* fine near the middle */

/* the clock divisions in quarter notes */
static const float DIVQ[NDV] = { 4, 2, 4.0f / 3.0f, 1.5f, 1, 2.0f / 3.0f, 0.75f, 0.5f, 1.0f / 3.0f, 0.375f, 0.25f,
                                 1.0f / 6.0f, 0.125f };

/* the half-band decimators (polyphase IIR, Laurent de Soras' design), 2 to 1: 2x, 4x and 8x to the stage below */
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
enum { ST_IDLE, ST_ATTACK, ST_DECAY, ST_SUSTAIN, ST_RELEASE };
typedef struct { int stage; float lvl; } env_t;
typedef struct { float ph, sh, sg, target, val; } lfo_t;

/* one key's three oscillators (MONO uses the first) */
typedef struct {
    int note, on;                        /* on: the key is held (or the last chord rings out) */
    float gain;                          /* fades in and out (no clicks as keys come and go in PARA) */
    float c, t, r;                       /* glide: the pitch now, its target, LCT's rate */
    float ph[3], lp[3];                  /* the oscillators' phases, their edges */
    float drift[3][2];                   /* each oscillator's slow analog wander */
} slot_t;

struct sz {
    float sr, osr;
    int os, offline;
    float p[SZ_NPARAM], ps[SZ_NPARAM];   /* the parameters, and the knobs smoothed */
    float smooth;
    /* the keys */
    int held[NHELD], nheld;              /* in the order played */
    int sus, sustained[128];
    int latched[NHELD], nlatched, latch_fresh;
    int gate;
    float vel, bendv, mw, at, bright, rand_note;
    slot_t sl[SZ_PARA];
    int last_note;
    uint32_t seed;
    float y[4], fbz, dcx, dcy;           /* the ladder, the DC blocker */
    hb_t hb[3];
    env_t fe, ae;
    lfo_t lfo[2];
    float lfo_fade;                      /* LFO 1's DELAY: from 0 at a new phrase to 1 */
    /* the clock */
    float host_bpm;
    double host_ppq, ppq;
    int host_playing;
    /* the arpeggiator */
    long arp_step;
    int arp_idx, arp_dir, arp_note, arp_gate_on, arp_first;
    double arp_off_at;
    fx_t *fx;
    int fx_trig;
};

/* ------------------------------------------------------------------ parameters --- */
static void set_os(sz_t *k)
{
    int q = (int)k->p[P_QUALITY];
    int os = q == Q_ECO ? 1 : q == Q_HIGH ? 2 : q == Q_ULTRA ? 4 : q == Q_MAX ? 8 : (k->offline ? 8 : 4);
    if (os != k->os) {
        k->os = os;
        k->osr = k->sr * (float)os;
        memset(k->hb, 0, sizeof k->hb);
    }
}

void sz_param(sz_t *k, int p, float v)
{
    if (p < 0 || p >= SZ_NPARAM) return;
    v = clampf(v, 0.0f, sz_param_max(p));
    k->p[p] = v;
    if (SZ_PARAMS[p].kind == PK_CHOICE || SZ_PARAMS[p].kind == PK_SWITCH) k->ps[p] = v;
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
    k->seed = 0x5C407A11u;
    k->arp_note = -1;
    k->bright = 0.5f;
    k->last_note = 48;
    for (int s = 0; s < SZ_PARA; s++) {
        slot_t *q = &k->sl[s];
        q->note = 48; q->c = q->t = 48.0f;
        for (int o = 0; o < 3; o++) q->ph[o] = 0.13f + 0.29f * (float)o + 0.07f * (float)s;   /* (free-running, not in step) */
    }
    k->fx = fx_new(sr > 1000.0f ? sr : 44100.0f);
    sz_set_rate(k, sr);
    sz_defaults(k);
    return k;
}
void sz_free(sz_t *k) { if (k) { fx_free(k->fx); free(k); } }

void sz_set_rate(sz_t *k, float sr)
{
    k->sr = sr > 1000.0f ? sr : 44100.0f;
    k->os = 0;
    set_os(k);
    k->smooth = 1.0f - expf(-1.0f / (0.004f * k->sr));
    if (k->fx) fx_set_rate(k->fx, k->sr);
    sz_all_off(k);
}

/* ---------------------------------------------------------------------- the keys --- */
static int arp_active(const sz_t *k) { return k->p[P_AR_ON] > 0.5f; }
static int para(const sz_t *k) { return (int)k->p[P_VMODE] == VM_PARA && !arp_active(k); }

static void env_trigger(sz_t *k, env_t *e) { e->stage = ST_ATTACK; (void)k; }

static void triggers(sz_t *k, int was_gate)
{
    if (!was_gate || (int)k->p[P_TRIG] == TR_MULTI) {
        env_trigger(k, &k->fe);
        env_trigger(k, &k->ae);
        k->fx_trig = 1;
    }
    if (!was_gate) {
        k->lfo_fade = 0.0f;
        k->rand_note = rndf(&k->seed);
        if (k->p[P_L1_KEY] > 0.5f) { k->lfo[0].ph = 0; k->lfo[0].sh = rndf(&k->seed); }
    }
}

/* a slot's new note (glide from where it was) */
static void slot_set(sz_t *k, slot_t *q, int note, int legato)
{
    q->note = note;
    q->t = (float)note;
    int gm = (int)k->p[P_GL_MODE];
    int glide = gm == GL_ON || (gm == GL_LEGATO && legato);
    if (!glide) q->c = q->t;
    q->r = fabsf(q->t - q->c) / (0.001f * powf(5000.0f, k->p[P_GL_TIME]));
}

/* MONO: the note the oscillators play, from the keys held (or the arpeggiator's note) */
static void mono_assign(sz_t *k, int retrig)
{
    int notes[NHELD], n = 0;
    if (arp_active(k)) { if (k->arp_note >= 0) notes[n++] = k->arp_note; }
    else for (int i = 0; i < k->nheld; i++) notes[n++] = k->held[i];
    slot_t *q = &k->sl[0];
    if (n == 0) { k->gate = 0; return; }
    int pri = (int)k->p[P_PRIORITY];
    int lo = notes[0], hi = notes[0];
    for (int i = 1; i < n; i++) { if (notes[i] < lo) lo = notes[i]; if (notes[i] > hi) hi = notes[i]; }
    int note = pri == PRI_LOW ? lo : pri == PRI_HIGH ? hi : notes[n - 1];
    int was = k->gate;
    if (note != q->note || !q->on || retrig) slot_set(k, q, note, was);
    q->on = 1;
    for (int s = 1; s < SZ_PARA; s++) k->sl[s].on = 0;
    k->gate = 1;
    k->last_note = note;
    if (retrig) triggers(k, was);
}

/* PARA: a new key takes a free slot (or the oldest one) */
static void para_on(sz_t *k, int note)
{
    int was = k->gate;
    if (!was)                            /* a new chord: the old one's slots are free again */
        for (int s = 0; s < SZ_PARA; s++) k->sl[s].on = 0;
    int pick = -1;
    for (int s = 0; s < SZ_PARA && pick < 0; s++) if (k->sl[s].on && k->sl[s].note == note) pick = s;
    for (int s = 0; s < SZ_PARA && pick < 0; s++) if (!k->sl[s].on && k->sl[s].gain < 0.02f) pick = s;
    for (int s = 0; s < SZ_PARA && pick < 0; s++) if (!k->sl[s].on) pick = s;
    if (pick < 0) {                      /* all eight held: the oldest key gives its slot up */
        int oldest = k->held[0];
        for (int s = 0; s < SZ_PARA; s++) if (k->sl[s].note == oldest) pick = s;
        if (pick < 0) pick = 0;
    }
    slot_t *q = &k->sl[pick];
    /* glide in PARA: from the note this slot played last */
    slot_set(k, q, note, was);
    q->on = 1;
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

void sz_note_on(sz_t *k, int note, float vel)
{
    if (note < 0 || note > 127) return;
    k->sustained[note] = 0;
    held_remove(k, note);
    if (k->nheld >= NHELD) { memmove(&k->held[0], &k->held[1], sizeof(int) * (NHELD - 1)); k->nheld--; }
    k->held[k->nheld++] = note;
    k->vel = vel;
    if (arp_active(k)) {
        if (k->latch_fresh || (k->p[P_AR_LATCH] < 0.5f && k->nheld == 1)) { k->nlatched = 0; k->latch_fresh = 0; }
        int dup = 0;
        for (int i = 0; i < k->nlatched; i++) if (k->latched[i] == note) dup = 1;
        if (!dup && k->nlatched < NHELD) k->latched[k->nlatched++] = note;
        if (!k->arp_first && k->arp_note < 0) {   /* the first key starts the pattern now */
            k->arp_first = 1;
            if (!(k->p[P_AR_SYNC] > 0.5f && k->host_playing)) { k->ppq = 0; k->arp_step = -1; }
            k->arp_idx = -1; k->arp_dir = 1;
        }
        return;
    }
    if (para(k)) para_on(k, note);
    else mono_assign(k, 1);
}

void sz_note_off(sz_t *k, int note)
{
    if (note < 0 || note > 127) return;
    if (k->sus) { k->sustained[note] = 1; return; }
    held_remove(k, note);
    if (arp_active(k)) {
        if (k->nheld == 0) {
            if (k->p[P_AR_LATCH] > 0.5f) k->latch_fresh = 1;
            else { k->nlatched = 0; k->arp_first = 0; }
        } else if (k->p[P_AR_LATCH] < 0.5f) {
            for (int i = 0; i < k->nlatched; i++)
                if (k->latched[i] == note) { memmove(&k->latched[i], &k->latched[i + 1], sizeof(int) * (size_t)(k->nlatched - i - 1)); k->nlatched--; break; }
        }
        return;
    }
    if (para(k)) {
        if (k->nheld == 0) { k->gate = 0; return; }   /* the last key: the chord rings out in the release */
        for (int s = 0; s < SZ_PARA; s++) if (k->sl[s].on && k->sl[s].note == note) k->sl[s].on = 0;
        return;
    }
    if (k->nheld > 0) {
        int keep = k->sl[0].note;
        mono_assign(k, 0);               /* back to the key still held, no new attack (as a monosynth) */
        if (keep != k->sl[0].note && (int)k->p[P_TRIG] == TR_MULTI) { env_trigger(k, &k->fe); env_trigger(k, &k->ae); }
    } else k->gate = 0;
}

void sz_sustain(sz_t *k, int on)
{
    k->sus = on;
    if (!on)
        for (int n = 0; n < 128; n++)
            if (k->sustained[n]) { k->sustained[n] = 0; sz_note_off(k, n); }
}
void sz_bend(sz_t *k, float v) { k->bendv = clampf(v, -1, 1); }
void sz_modwheel(sz_t *k, float v) { k->mw = clampf(v, 0, 1); }
void sz_pressure(sz_t *k, float v) { k->at = clampf(v, 0, 1); }
void sz_brightness(sz_t *k, float v) { k->bright = clampf(v, 0, 1); }
void sz_transport(sz_t *k, float bpm, double ppq, int playing)
{
    k->host_bpm = bpm;
    k->host_ppq = ppq;
    k->host_playing = playing;
}
void sz_offline(sz_t *k, int on) { if (k->offline != on) { k->offline = on; set_os(k); } }

void sz_all_off(sz_t *k)
{
    k->nheld = 0; k->nlatched = 0; k->gate = 0; k->arp_note = -1; k->arp_first = 0; k->arp_gate_on = 0;
    memset(k->sustained, 0, sizeof k->sustained);
    k->fe.stage = k->ae.stage = ST_IDLE; k->fe.lvl = k->ae.lvl = 0;
    memset(k->y, 0, sizeof k->y);
    k->fbz = k->dcx = k->dcy = 0;
    memset(k->hb, 0, sizeof k->hb);
    for (int s = 0; s < SZ_PARA; s++) { k->sl[s].on = 0; k->sl[s].gain = 0; k->sl[s].lp[0] = k->sl[s].lp[1] = k->sl[s].lp[2] = 0; }
    if (k->fx) fx_clear(k->fx);
}

/* ---------------------------------------------------------------- the arpeggiator --- */
static int arp_next(sz_t *k)
{
    int n = k->nlatched;
    if (n == 0) return -1;
    int notes[NHELD];
    memcpy(notes, k->latched, sizeof(int) * (size_t)n);
    int mode = (int)k->p[P_AR_MODE];
    if (mode != AM_ORDER)                                   /* sorted, low to high */
        for (int i = 1; i < n; i++) for (int j = i; j > 0 && notes[j] < notes[j - 1]; j--) { int t = notes[j]; notes[j] = notes[j - 1]; notes[j - 1] = t; }
    int octs = (int)k->p[P_AR_OCT] + 1, total = n * octs;
    if (mode == AM_RANDOM) {
        int i = (int)(rnd(&k->seed) % (uint32_t)total);
        return (int)clampf((float)(notes[i % n] + 12 * (i / n)), 0, 127);
    }
    if (k->arp_idx < 0) { k->arp_idx = 0; k->arp_dir = 1; }
    else if (mode == AM_ALT) {                              /* up and down, the ends not twice */
        if (total < 2) k->arp_idx = 0;
        else {
            int nx = k->arp_idx + k->arp_dir;
            if (nx >= total || nx < 0) { k->arp_dir = -k->arp_dir; nx = k->arp_idx + k->arp_dir; }
            k->arp_idx = nx;
        }
    } else k->arp_idx = (k->arp_idx + 1) % total;
    int i = k->arp_idx;
    if (mode == AM_DOWN) i = total - 1 - i;
    return (int)clampf((float)(notes[i % n] + 12 * (i / n)), 0, 127);
}

static float clock_bpm(const sz_t *k)
{
    if (k->p[P_AR_SYNC] > 0.5f && k->host_bpm > 1.0f) return k->host_bpm;
    return 40.0f + 200.0f * k->p[P_AR_RATE];
}

static void arp_tick(sz_t *k)
{
    int on = arp_active(k);
    if (!on || k->nlatched == 0) {
        if (k->arp_note >= 0 || k->arp_gate_on) {
            k->arp_note = -1; k->arp_gate_on = 0;
            k->gate = 0;
            if (!on && k->nheld) { if (para(k)) for (int i = 0; i < k->nheld; i++) para_on(k, k->held[i]); else mono_assign(k, 1); }
        }
        k->arp_first = 0;
        return;
    }
    double L = DIVQ[(int)k->p[P_AR_DIV]];
    double pos = k->ppq;
    double pair = floor(pos / (2.0 * L)), in = pos - pair * 2.0 * L;
    double sw = clampf(k->p[P_AR_SWING], 0.1f, 0.9f);
    long step = (long)pair * 2 + (in >= L * 2.0 * sw ? 1 : 0);
    if (step != k->arp_step) {
        k->arp_step = step;
        int note = arp_next(k);
        double gl = clampf(k->p[P_AR_GATE], 0.02f, 1.0f);
        k->arp_off_at = pos + L * gl * (gl >= 0.999f ? 2.0 : 1.0);
        if (note >= 0) {
            int was = k->arp_gate_on;
            k->arp_note = note;
            k->arp_gate_on = 1;
            if (was) k->gate = (int)k->p[P_GL_MODE] == GL_LEGATO && gl >= 0.999f;   /* (a new attack each step, unless legato) */
            mono_assign(k, 1);
        }
    }
    if (k->arp_gate_on && pos >= k->arp_off_at && k->p[P_AR_GATE] < 0.999f) { k->arp_gate_on = 0; k->gate = 0; }
}

/* ------------------------------------------------------------------------ envelopes --- */
static float env_tick(env_t *e, const float *adsr, float dt, int gate)
{
    if (!gate && e->stage != ST_IDLE && e->stage != ST_RELEASE) e->stage = ST_RELEASE;
    switch (e->stage) {
    case ST_IDLE: break;
    case ST_ATTACK:
        /* an RC charging towards a little past the top: fast at the start, as an analog attack is */
        e->lvl += (1.25f - e->lvl) * (1.0f - expf(-dt / (ktime(adsr[0]) * 0.55f)));
        if (e->lvl >= 1.0f) { e->lvl = 1.0f; e->stage = ST_DECAY; }
        break;
    case ST_DECAY: {
        float s = adsr[2];
        e->lvl = s + (e->lvl - s) * expf(-dt / (ktime(adsr[1]) * 0.25f));
        if (fabsf(e->lvl - s) < 0.001f) e->stage = ST_SUSTAIN;
        break;
    }
    case ST_SUSTAIN: e->lvl = adsr[2]; break;
    case ST_RELEASE:
        e->lvl *= expf(-dt / (ktime(adsr[3]) * 0.25f));
        if (e->lvl < 0.0003f) { e->lvl = 0; e->stage = ST_IDLE; }
        break;
    }
    return e->lvl;
}

/* ----------------------------------------------------------------------- the LFOs --- */
static float lfo_tick(sz_t *k, int m, float hz, float dt)
{
    lfo_t *l = &k->lfo[m];
    l->ph += hz * dt;
    if (l->ph >= 1.0f) { l->ph -= floorf(l->ph); l->sh = rndf(&k->seed); l->target = rndf(&k->seed); }
    float p = l->ph;
    /* S+G: the random steps glided (a smooth wander) */
    l->sg += (l->target - l->sg) * clampf(hz * dt * 4.0f, 0.0f, 1.0f);
    switch ((int)k->p[m ? P_L2_SHAPE : P_L1_SHAPE]) {
    case LS_TRI: l->val = 1.0f - 4.0f * fabsf(p - 0.5f); break;
    case LS_SQR: l->val = p < 0.5f ? 1.0f : -1.0f; break;
    case LS_SAW: l->val = 1.0f - 2.0f * p; break;
    case LS_RAMP: l->val = 2.0f * p - 1.0f; break;
    case LS_SH: l->val = l->sh; break;
    default: l->val = l->sg; break;
    }
    return l->val;
}

/* one oscillator's sample: SHAPE triangle (0) - saw (0.5) - square (1), the square narrowed by pw (0.5 .. 0.05) */
static inline float osc_wave(float ph, float dt, float shape, float pw)
{
    float saw = 2.0f * ph - 1.0f - blep(ph, dt);
    saw += 0.06f * (saw * saw - 0.3333f);                    /* (an analog ramp's slight curve) */
    if (shape < 0.5f) {
        float tri = 1.0f - 4.0f * fabsf(ph - 0.5f);
        float h = ph + 0.5f; h -= floorf(h);
        tri += 4.0f * dt * (blamp(ph, dt) - blamp(h, dt));
        float x = shape * 2.0f;
        return tri * (1.0f - x) + saw * x;
    }
    float q = ph + 1.0f - pw; q -= floorf(q);
    float sq = (ph < pw ? 1.0f : -1.0f) + blep(ph, dt) - blep(q, dt) - (2.0f * pw - 1.0f);
    float x = (shape - 0.5f) * 2.0f;
    return saw * (1.0f - x) + sq * x * 0.82f;
}

/* ------------------------------------------------------------------------- render --- */
typedef struct {
    float pitch, op[3], pw, shape, cutoff, res, lv[3], noise, ring, drive, lrate[2], amp, fenv;
} modsum_t;

static float msrc(sz_t *k, int s, const float *lfo, float fenv, float aenv)
{
    switch (s) {
    case MS_LFO1: return lfo[0];
    case MS_LFO2: return lfo[1];
    case MS_FENV: return fenv;
    case MS_AENV: return aenv;
    case MS_VEL: return k->vel;
    case MS_KEY: return ((float)k->last_note - 60.0f) / 24.0f;
    case MS_MW: return k->mw;
    case MS_AT: return k->at;
    case MS_BEND: return k->bendv;
    default: return k->rand_note;
    }
}

void sz_render(sz_t *k, float *L, float *R, int n)
{
    const float dt = 1.0f / k->sr;
    const int os = k->os;
    const float odt = 1.0f / k->osr;
    for (int i = 0; i < n; i++) {
        for (int p = 0; p < SZ_NPARAM; p++) k->ps[p] += (k->p[p] - k->ps[p]) * k->smooth;
        const float *P = k->ps;
        /* the clock */
        float bpm = clock_bpm(k);
        if (k->p[P_AR_SYNC] > 0.5f && k->host_playing) k->ppq = k->host_ppq + (double)i * (double)k->host_bpm / 60.0 * (double)dt;
        else k->ppq += (double)bpm / 60.0 * (double)dt;
        arp_tick(k);

        /* the envelopes (the matrix reads the values of the sample before) */
        float fenv = k->fe.lvl, aenv = k->ae.lvl;
        /* the LFOs */
        modsum_t ms;
        memset(&ms, 0, sizeof ms);
        float lv[2] = { k->lfo[0].val, k->lfo[1].val };
        for (int s = 0; s < SZ_SLOTS; s++) {
            int dst = (int)k->p[MXP(s, MX_DEST)];
            if (dst != MD_L1RATE && dst != MD_L2RATE) continue;
            float v = msrc(k, (int)k->p[MXP(s, MX_SRC)], lv, fenv, aenv) * bip(P[MXP(s, MX_AMT)]);
            ms.lrate[dst == MD_L2RATE] += v;
        }
        float hz1;
        if (k->p[P_L1_SYNC] > 0.5f) {    /* SYNC: the rate knob picks a clock division (left: slow) */
            int d = (int)lroundf(P[P_L1_RATE] * (float)(NDV - 1));
            hz1 = bpm / 60.0f / DIVQ[d];
        } else hz1 = 0.05f * powf(1000.0f, P[P_L1_RATE]);
        hz1 *= exp2f(ms.lrate[0] * 4.0f);
        float hz2 = 0.05f * powf(1000.0f, P[P_L2_RATE]) * exp2f(ms.lrate[1] * 4.0f);
        float l1 = lfo_tick(k, 0, hz1, dt), l2 = lfo_tick(k, 1, hz2, dt);
        {   /* LFO 1's DELAY: it fades in after a new phrase starts */
            float d = 5.0f * P[P_L1_DELAY] * P[P_L1_DELAY];
            k->lfo_fade = d < 0.001f ? 1.0f : clampf(k->lfo_fade + dt / d, 0.0f, 1.0f);
            l1 *= k->lfo_fade;
        }
        float lfo[2] = { l1, l2 };
        for (int s = 0; s < SZ_SLOTS; s++) {
            int dst = (int)k->p[MXP(s, MX_DEST)];
            float v = msrc(k, (int)k->p[MXP(s, MX_SRC)], lfo, fenv, aenv) * curve2(bip(P[MXP(s, MX_AMT)]));
            switch (dst) {
            case MD_PITCH: ms.pitch += v * 24.0f; break;
            case MD_O1: ms.op[0] += v * 24.0f; break;
            case MD_O2: ms.op[1] += v * 24.0f; break;
            case MD_O3: ms.op[2] += v * 24.0f; break;
            case MD_PW: ms.pw += v; break;
            case MD_SHAPE: ms.shape += v; break;
            case MD_CUTOFF: ms.cutoff += v * 6.0f; break;
            case MD_RES: ms.res += v; break;
            case MD_LV1: ms.lv[0] += v; break;
            case MD_LV2: ms.lv[1] += v; break;
            case MD_LV3: ms.lv[2] += v; break;
            case MD_NOISE: ms.noise += v; break;
            case MD_RING: ms.ring += v; break;
            case MD_DRIVE: ms.drive += v; break;
            case MD_AMP: ms.amp += v; break;
            case MD_FENV: ms.fenv += v; break;
            default: break;
            }
        }
        fenv = env_tick(&k->fe, &P[P_FE_A], dt, k->gate);
        aenv = env_tick(&k->ae, &P[P_AE_A], dt, k->gate);

        /* the pitches: vibrato (LFO 1's PITCH, and the mod wheel's), bend, tune */
        static const float BENDS[8] = { 0, 1, 2, 3, 4, 5, 7, 12 };
        float vib = l1 * (P[P_L1_PITCH] * P[P_L1_PITCH] * 12.0f + k->mw * P[P_MW_DEPTH] * 1.5f);
        float common = ms.pitch + vib + k->bendv * BENDS[(int)k->p[P_BEND]] + bip(P[P_TUNE]);
        float base[3], shape[3], pw[3];
        static const int OCT[3] = { P_O1_OCT, P_O2_OCT, P_O3_OCT }, SEMI[3] = { P_O1_SEMI, P_O2_SEMI, P_O3_SEMI };
        static const int SH[3] = { P_O1_SHAPE, P_O2_SHAPE, P_O3_SHAPE }, PWP[3] = { P_O1_PW, P_O2_PW, P_O3_PW };
        for (int o = 0; o < 3; o++) {
            base[o] = ((float)(int)k->p[OCT[o]] - 2.0f) * 12.0f + roundf(bip(k->p[SEMI[o]]) * 12.0f) + common + ms.op[o];
            if (o == 1) base[o] += bip(P[P_O2_DETUNE]) * 0.5f;
            if (o == 2) base[o] += bip(P[P_O3_DETUNE]) * 0.5f;
            shape[o] = clampf(P[SH[o]] + ms.shape * 0.5f, 0, 1);
            pw[o] = 0.5f - 0.45f * clampf(P[PWP[o]] + P[P_L1_PW] * (l1 * 0.5f + 0.5f) * 0.9f + ms.pw * 0.5f, 0, 1);
        }

        /* glide and each slot's fade */
        int npl = 0;
        const float fade = 1.0f - expf(-dt / 0.003f);
        float gt = 0.001f * powf(5000.0f, P[P_GL_TIME]);
        for (int s = 0; s < SZ_PARA; s++) {
            slot_t *q = &k->sl[s];
            float target = q->on ? 1.0f : 0.0f;
            q->gain += (target - q->gain) * fade;
            if (q->gain < 1e-4f && !q->on) { q->gain = 0; continue; }
            npl++;
            float d = q->t - q->c;
            if (d != 0.0f) {   /* glide: a constant time, an exponential approach in the last stretch (as an RC does) */
                float st = (q->r > 0.0f ? q->r : 12.0f / gt) * dt;
                float e = d * (1.0f - expf(-dt / (gt * 0.25f)));
                float mv = fabsf(e) > st ? e : (d > 0 ? st : -st);
                q->c = fabsf(d) <= fabsf(mv) ? q->t : q->c + mv;
            }
            for (int o = 0; o < 3; o++) {   /* the analog wander: white noise smoothed twice (about 2 cents) */
                const float a = 2.0f * PI_F * 0.5f * dt;
                q->drift[o][0] += (rndf(&k->seed) * 7.0f - q->drift[o][0]) * a;
                q->drift[o][1] += (q->drift[o][0] - q->drift[o][1]) * a;
            }
        }
        float pscale = npl > 1 ? 1.0f / (1.0f + 0.32f * (float)(npl - 1)) : 1.0f;

        /* the mixer's gains (5 on the knob: unity; past it the drive stage starts to bite) */
        #define LVL(v) (powf(clampf(v, 0, 1) * 1.4286f, 1.6f))
        float g[3] = { LVL(P[P_LV_O1] + ms.lv[0]), LVL(P[P_LV_O2] + ms.lv[1]), LVL(P[P_LV_O3] + ms.lv[2]) };
        float gn = LVL(P[P_LV_NOISE] + ms.noise), gr = LVL(P[P_LV_RING] + ms.ring);
        float drive = clampf(P[P_DRIVE] + ms.drive * 0.5f, 0, 1);

        /* the filter's cutoff in octaves above 20 Hz (CC 74 moves it around the knob's place) */
        float vel_f = 1.0f - P[P_F_VEL] * (1.0f - k->vel);
        float ea = clampf(bip(P[P_F_ENV]) + ms.fenv, -1, 1);
        float oct = P[P_CUTOFF] * 9.966f + (curve2(ea) * 0.6f + ea * 0.4f) * 9.0f * fenv * vel_f +
                    ((k->sl[0].c - 60.0f) / 12.0f) * P[P_F_KEY] + ms.cutoff + curve2(bip(P[P_F_LFO])) * 5.0f * l1 +
                    bip(k->bright) * 3.0f;
        if (para(k)) oct = oct - ((k->sl[0].c - 60.0f) / 12.0f) * P[P_F_KEY] + ((float)k->last_note - 60.0f) / 12.0f * P[P_F_KEY];
        float hz = 20.0f * exp2f(clampf(oct, -1.0f, 10.2f));
        hz = clampf(hz, 8.0f, 0.42f * k->osr);
        float gc = 1.0f - expf(-2.0f * PI_F * hz * odt);
        float res = clampf(P[P_RES] + ms.res * 0.5f, 0, 1);
        float kres = 1.5f * res;
        int ft = (int)k->p[P_FTYPE];

        /* the oscillators' frequencies, per slot */
        float dts[SZ_PARA][3];
        for (int s = 0; s < SZ_PARA; s++) {
            slot_t *q = &k->sl[s];
            if (q->gain <= 0.0f) continue;
            for (int o = 0; o < 3; o++)
                dts[s][o] = clampf(mtof(q->c + base[o] + q->drift[o][1] * 0.024f), 1.0f, 0.45f * k->osr) * odt;
        }

        const float edge = 1.0f - expf(-2.0f * PI_F * 14000.0f * odt);   /* (the VCOs' edges, a hair rounded) */
        float acc[MAXOS];
        for (int ss = 0; ss < os; ss++) {
            float mx = 0.0f;
            for (int s = 0; s < SZ_PARA; s++) {
                slot_t *q = &k->sl[s];
                if (q->gain <= 0.0f) continue;
                float ov[3];
                int wrap = 0; float frac = 0;
                for (int o = 0; o < 3; o++) {
                    float d1 = dts[s][o];
                    float w = osc_wave(q->ph[o], d1, shape[o], pw[o]);
                    q->lp[o] += (w - q->lp[o]) * edge;
                    ov[o] = q->lp[o];
                    q->ph[o] += d1;
                    if (o == 0 && q->ph[0] >= 1.0f) { q->ph[0] -= 1.0f; wrap = 1; frac = q->ph[0] / d1; }
                    else if (o == 1 && k->p[P_O2_SYNC] > 0.5f && wrap) q->ph[1] = frac * d1;   /* SYNC: OSC 2 starts over with OSC 1 */
                    if (q->ph[o] >= 1.0f) q->ph[o] -= floorf(q->ph[o]);
                }
                float ring = ov[0] * ov[1];
                mx += (ov[0] * g[0] + ov[1] * g[1] + ov[2] * g[2] + ring * gr * 1.2f) * q->gain;
            }
            mx *= pscale;
            mx += rndf(&k->seed) * gn * 0.8f;
            /* DRIVE: the mixer pushed into the filter - up to a raw, asymmetric overdrive */
            float gd = 1.0f + drive * drive * 9.0f;
            float x = mx * 0.5f * gd;
            x = tanh_f(x + 0.12f * drive) - tanh_f(0.12f * drive);
            x *= 1.0f / (0.5f + 0.5f * sqrtf(gd));
            /* the ladder: four stages, the feedback from the fourth */
            float fb = 0.5f * (k->y[3] + k->fbz);
            k->fbz = k->y[3];
            float xin = x * 0.8f;
            float u = tanh_f(xin * (1.0f + 1.1f * kres) - 4.0f * kres * (fb - 0.2f * xin));
            k->y[0] += gc * (u - k->y[0]); float t0 = tanh_f(k->y[0]);
            k->y[1] += gc * (t0 - k->y[1]); float t1 = tanh_f(k->y[1]);
            k->y[2] += gc * (t1 - k->y[2]);
            k->y[3] += gc * (tanh_f(k->y[2]) - k->y[3]);
            float fo;
            switch (ft) {
            case FT_LP12: fo = k->y[1] * 0.9f; break;
            case FT_BP: fo = (k->y[1] - k->y[3]) * 2.2f; break;
            case FT_HP: fo = (u - 2.0f * k->y[0] + k->y[1]) * 0.9f; break;
            default: fo = k->y[3]; break;
            }
            acc[ss] = fo * (1.0f + 0.5f * kres) * 1.25f;
        }
        /* down to the output rate */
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
        /* the VCA */
        float vel_a = 1.0f - P[P_A_VEL] * (1.0f - k->vel);
        float amp = aenv * vel_a * clampf(1.0f + ms.amp, 0.0f, 2.0f);
        float vol = P[P_VOLUME];
        float vca = tanh_f(dc * amp * 1.1f) / 1.1f;
        float out = vca * vol * vol * 1.6f;
        fx_params_t fp;
        memset(&fp, 0, sizeof fp);
        fp.rv_on = k->p[P_RV_ON] > 0.5f; fp.rv_type = (int)k->p[P_RV_TYPE];
        fp.rv_decay = P[P_RV_DECAY]; fp.rv_mod = P[P_RV_MOD]; fp.rv_hicut = P[P_RV_TONE]; fp.rv_mix = P[P_RV_MIX];
        fp.rv_pre = 0.08f; fp.rv_size = 0.75f; fp.rv_rate = 0.35f; fp.rv_locut = 0.4f;
        if (fp.rv_on) fx_tick(k->fx, &fp, out, &L[i], &R[i], k->fx_trig);
        else { L[i] = out; R[i] = out; }
        k->fx_trig = 0;
    }
    if (k->host_playing) k->host_ppq += (double)n * (double)k->host_bpm / 60.0 * (double)dt;
}

/* ----------------------------------------------------------------------- the panel --- */
int sz_sounding(const sz_t *k, int *notes, int max)
{
    if (k->ae.stage == ST_IDLE) return 0;
    int c = 0;
    for (int s = 0; s < SZ_PARA && c < max; s++) if (k->sl[s].gain > 0.5f) notes[c++] = k->sl[s].note;
    return c;
}
float sz_env(const sz_t *k, int which) { return which ? k->ae.lvl : k->fe.lvl; }
float sz_lfo(const sz_t *k, int which) { return k->lfo[which & 1].val; }
