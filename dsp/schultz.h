/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* SCHULTZ: a mono / paraphonic analogue-modelling synthesizer in the spirit of a small German desktop mono synth
 * from the nineties and its 2013 successor: three oscillators, a mixer that can be driven hard, one filter, two
 * envelopes, two LFOs, a small mod matrix, glide and an arpeggiator.
 *
 *   sources   OSC 1, 2, 3: OCTAVE 32'..2', SEMI (+-12), SHAPE (triangle - saw - square, the square then narrows with PW),
 *             PW; OSC 2 and 3 DETUNE (+-50 ct); OSC 2 SYNC (to OSC 1); RING (OSC 1 x OSC 2); white NOISE
 *   mixer     five levels; DRIVE overdrives the filter's input (the grit the hardware is known for)
 *   filter    one transistor-style ladder: LP 24, LP 12, BP, HP (self-oscillating), ENV (bipolar), KEY, VELO, LFO 1
 *   EGs       FILTER ENV and AMP ENV (ADSR), single or multi trigger, AMP VELO
 *   mod       LFO 1 (TRI, SQR, SAW, RAMP, S+H, S+G; SYNC to the host, DELAY, KEY SYNC) to PITCH, PW and CUTOFF;
 *             LFO 2; the mod wheel adds LFO 1 to the pitch; three matrix slots (any source, any destination)
 *   voices    MONO (last / low / high note) or PARA: up to 8 keys, each its own three oscillators, through the one
 *             filter and the one VCA (the envelopes shared, as a paraphonic synth's are)
 *   glide     OFF, ON, LEGATO;   arp  UP, DOWN, ALT, RANDOM, ORDER, 1..4 octaves, LATCH, SYNC, SWING
 *
 * One sz_t is one instance (one plugin): no globals. Parameters are floats in their own units (a knob 0..1, a choice
 * or a switch its index). All calls from one thread (the audio thread). The synth is mono; the SPACE reverb after it
 * (dsp/fx.h) makes it stereo. */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------- the parameters --- */
enum { MX_SRC, MX_DEST, MX_AMT, MX_COUNT };
#define SZ_SLOTS 3
#define MXP(s, f) (P_MX1 + (s) * MX_COUNT + (f))
enum {
    P_O1_OCT = 0, P_O1_SEMI, P_O1_SHAPE, P_O1_PW,                                    /* OSC 1 */
    P_O2_OCT, P_O2_SEMI, P_O2_DETUNE, P_O2_SHAPE, P_O2_PW, P_O2_SYNC,                /* OSC 2 */
    P_O3_OCT, P_O3_SEMI, P_O3_DETUNE, P_O3_SHAPE, P_O3_PW,                           /* OSC 3 */
    P_LV_O1, P_LV_O2, P_LV_O3, P_LV_NOISE, P_LV_RING, P_DRIVE,                       /* MIXER */
    P_CUTOFF, P_RES, P_FTYPE, P_F_ENV, P_F_KEY, P_F_VEL, P_F_LFO,                    /* FILTER */
    P_FE_A, P_FE_D, P_FE_S, P_FE_R,                                                  /* FILTER ENV */
    P_AE_A, P_AE_D, P_AE_S, P_AE_R, P_A_VEL, P_TRIG,                                 /* AMP ENV */
    P_L1_RATE, P_L1_SHAPE, P_L1_SYNC, P_L1_DELAY, P_L1_KEY, P_L1_PITCH, P_L1_PW,     /* LFO 1 */
    P_L2_RATE, P_L2_SHAPE, P_MW_DEPTH,                                               /* LFO 2, the wheel */
    P_MX1, P_MX_END = P_MX1 + SZ_SLOTS * MX_COUNT - 1,                               /* the matrix */
    P_GL_TIME, P_GL_MODE,                                                            /* GLIDE */
    P_VMODE, P_PRIORITY, P_BEND,                                                     /* VOICES */
    P_AR_ON, P_AR_MODE, P_AR_OCT, P_AR_DIV, P_AR_RATE, P_AR_SYNC, P_AR_GATE, P_AR_LATCH, P_AR_SWING,   /* ARP */
    P_VOLUME, P_TUNE, P_QUALITY,                                                     /* OUTPUT */
    P_RV_ON, P_RV_TYPE, P_RV_DECAY, P_RV_MOD, P_RV_TONE, P_RV_MIX,                   /* SPACE */
    SZ_NPARAM
};

enum { PK_KNOB, PK_BIPOLAR, PK_CHOICE, PK_SWITCH };
typedef struct {
    const char *name;                    /* "OSC 1 SHAPE" */
    uint8_t kind;
    uint8_t count;                       /* PK_CHOICE: the choices */
    float def;                           /* the default (INIT) */
    const char *const *choice;           /* PK_CHOICE: their names */
} sz_param_t;
extern const sz_param_t SZ_PARAMS[SZ_NPARAM];
extern const char *const SZ_SHORT[SZ_NPARAM];
const sz_param_t *sz_param_info(int p);
float sz_param_max(int p);               /* 1 for a knob or a switch, count - 1 for a choice */
void sz_value_text(int p, float v, char *out, int len);   /* the value as the panel shows it: "2.45 kHz" */
void sz_param_short(int p, char *out, int len);

/* the choices */
enum { OCT_32, OCT_16, OCT_8, OCT_4, OCT_2 };
enum { FT_LP24, FT_LP12, FT_BP, FT_HP };
enum { TR_SINGLE, TR_MULTI };
enum { LS_TRI, LS_SQR, LS_SAW, LS_RAMP, LS_SH, LS_SG, NLS };
enum { MS_LFO1, MS_LFO2, MS_FENV, MS_AENV, MS_VEL, MS_KEY, MS_MW, MS_AT, MS_BEND, MS_RANDOM, NMS };
enum { MD_PITCH, MD_O1, MD_O2, MD_O3, MD_PW, MD_SHAPE, MD_CUTOFF, MD_RES, MD_LV1, MD_LV2, MD_LV3, MD_NOISE, MD_RING,
       MD_DRIVE, MD_L1RATE, MD_L2RATE, MD_AMP, MD_FENV, NMD };
enum { GL_OFF, GL_ON, GL_LEGATO };
enum { VM_MONO, VM_PARA };
enum { PRI_LAST, PRI_LOW, PRI_HIGH };
enum { AM_UP, AM_DOWN, AM_ALT, AM_RANDOM, AM_ORDER };
enum { Q_ECO, Q_HIGH, Q_ULTRA, Q_MAX, Q_RENDER, NQ };
enum { RV_PLATE, RV_CATHEDRAL };
/* clock divisions: 1 .. 1/32 */
enum { DV_1, DV_2, DV_2T, DV_4D, DV_4, DV_4T, DV_8D, DV_8, DV_8T, DV_16D, DV_16, DV_16T, DV_32, NDV };
#define SZ_PARA 8                         /* PARA: the keys at once */

/* ----------------------------------------------------------------- the engine --- */
typedef struct sz sz_t;
sz_t *sz_new(float sample_rate);
void sz_free(sz_t *k);
void sz_set_rate(sz_t *k, float sample_rate);   /* (silences) */
void sz_param(sz_t *k, int p, float v);
float sz_get(const sz_t *k, int p);
void sz_defaults(sz_t *k);

void sz_note_on(sz_t *k, int note, float vel);   /* a MIDI note, vel 0..1 */
void sz_note_off(sz_t *k, int note);
void sz_sustain(sz_t *k, int on);
void sz_bend(sz_t *k, float v);                  /* -1..1 */
void sz_modwheel(sz_t *k, float v);              /* 0..1 */
void sz_pressure(sz_t *k, float v);              /* 0..1 */
/* MIDI CC 74 (brightness): it moves the cutoff around where the knob stands (64: no change), the knob itself stays */
void sz_brightness(sz_t *k, float v);            /* 0..1 */
/* the host's transport, each block: its tempo, where it is (quarter notes) and whether it plays */
void sz_transport(sz_t *k, float bpm, double ppq, int playing);
void sz_offline(sz_t *k, int on);
void sz_all_off(sz_t *k);
void sz_render(sz_t *k, float *l, float *r, int n);

/* for the panel */
int sz_sounding(const sz_t *k, int *notes, int max);   /* the notes playing now (0 when silent) */
float sz_env(const sz_t *k, int which);          /* 0 the filter env, 1 the amp env */
float sz_lfo(const sz_t *k, int which);          /* -1..1 */

#ifdef __cplusplus
}
#endif
