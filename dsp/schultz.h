/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* SCHULTZ: a mono analogue-modelling synthesizer after a German 2U rack mono synth of 1996, its parameters as that
 * instrument has them (in its units: 0..127, -64..+63, semitones), arranged in the same 6 x 6 matrix:
 *
 *   OSC1  Semitone / Tune   Shape / PW         OSC2  Semitone / Tune   Shape / PW      OSC3  Semitone / Tune   Shape
 *         LFO1 Speed / Shape  LFO2 Speed / Delay  Sync / Keytrack   MIX  Osc 1   Osc 2   Osc 3 / Noise
 *   ENV1/2  Attack   Decay   Sustain   Release   Keytrack   Trigger
 *         Pitch Mod / Source   Portamento / Mode   MOD  Select   Source   Amount   Destination
 *   ARP   Active / Range   Tempo / Clock   Mode      Pitchbend Scale   GLB  Mastertune / Control X   Voices / Quality
 *   VCF   Cutoff / Keytrack   Env1 Sens / Velo Sens   Cutoff Mod / Source   Resonance   VCA  Volume / Velo Sens   Panning
 *
 *   sources   OSC 1 and 2: pulse (PW 1..50 %), saw, triangle; OSC 2 also XMOD (its square XOR OSC 3's), SYNC (slave to
 *             OSC 3), KEYTRACK on / off; OSC 3: pulse, saw, triangle, an octave lower at the top; pink NOISE
 *   mixer     four levels that overdrive the filter's input from about 40 (one oscillator) or 30 (several)
 *   filter    one 24 dB transistor ladder, self-oscillating; cutoff in semitone steps (57 with KEYTRACK 32: the note)
 *   EGs       ENV 1 (the filter's) and ENV 2 (the VCA's): ADSR, KEYTRACK, TRIGGER single 1 / 2, retrigger 1 / 2
 *   mod       LFO 1 (sine, triangle, saw, pulse, S+H; triangle, saw and pulse also clocked), LFO 2 (triangle, DELAY),
 *             PITCH MOD and CUTOFF MOD with a source each, four matrix units (16 sources x 16 destinations)
 *   arp       OFF / ON / HOLD, RANGE 1..10 octaves, TEMPO 48..300 or MID (the host), note values and 16 rhythms,
 *             UP / DOWN / ALT / RANDOM and the three ASSIGN modes (the order played)
 *   added     VOICES: MONO, or PARA (up to 8 keys, each its own three oscillators, through the one filter); QUALITY
 *
 * One sz_t is one instance (one plugin): no globals. All calls from one thread (the audio thread). */
#pragma once
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* ------------------------------------------------------------- the parameters --- */
enum { MU_SRC, MU_AMT, MU_DEST, MU_COUNT };
#define SZ_UNITS 4
#define MUP(u, f) (P_MOD1 + (u) * MU_COUNT + (f))
enum {
    P_O1_SEMI = 0, P_O1_TUNE, P_O1_SHAPE, P_O1_PW,                                          /* OSC1 */
    P_O2_SEMI, P_O2_TUNE, P_O2_SHAPE, P_O2_PW, P_O2_SYNC, P_O2_KEY,                         /* OSC2 */
    P_O3_SEMI, P_O3_TUNE, P_O3_SHAPE,                                                       /* OSC3 */
    P_L1_SPEED, P_L1_SHAPE, P_L2_SPEED, P_L2_DELAY,                                         /* LFOs */
    P_MX_O1, P_MX_O2, P_MX_O3, P_MX_NOISE,                                                  /* MIX */
    P_E1_A, P_E1_D, P_E1_S, P_E1_R, P_E1_KEY, P_E1_TRIG,                                    /* ENV1 */
    P_E2_A, P_E2_D, P_E2_S, P_E2_R, P_E2_KEY, P_E2_TRIG,                                    /* ENV2 */
    P_PM_AMT, P_PM_SRC, P_PORTA, P_PORTA_MODE,                                              /* pitch mod, portamento */
    P_MOD1, P_MOD_END = P_MOD1 + SZ_UNITS * MU_COUNT - 1,                                   /* MOD 1..4 */
    P_AR_ACTIVE, P_AR_RANGE, P_AR_TEMPO, P_AR_CLOCK, P_AR_MODE,                             /* ARP */
    P_BEND, P_MASTER, P_CTRLX, P_VOICES, P_QUALITY,                                         /* GLB */
    P_CUTOFF, P_F_KEY, P_F_ENV, P_F_VEL, P_F_MOD, P_F_MODSRC, P_RES,                        /* VCF */
    P_VOLUME, P_A_VEL, P_PAN,                                                               /* VCA */
    SZ_NPARAM
};
#define P_E(env, i) ((env) ? P_E2_A + (i) : P_E1_A + (i))   /* i: 0 A, 1 D, 2 S, 3 R, 4 KEY, 5 TRIG */

enum { PK_INT, PK_CHOICE };
typedef struct {
    const char *name;                    /* "OSC 1 SEMITONE" */
    uint8_t kind;
    int16_t min, max;                    /* the range (a choice: 0 .. count - 1) */
    int16_t def;                         /* the default (INIT) */
    const char *const *choice;           /* PK_CHOICE: the names */
    const char *const *led;              /* PK_CHOICE: what the 3-digit display shows */
} sz_param_t;
extern const sz_param_t SZ_PARAMS[SZ_NPARAM];
const sz_param_t *sz_param_info(int p);
float sz_param_min(int p);
float sz_param_max(int p);
void sz_value_text(int p, float v, char *out, int len);   /* in words, for the host: "Sawtooth", "-12 semitones" */
void sz_value_led(int p, float v, char *out, int len);    /* as the 3-digit display shows it: "SAU", "-12" ('.' after a digit lights its point) */

/* the choices */
enum { SH_PULSE, SH_SAW, SH_TRI, SH_XMOD };
enum { L1_SINE, L1_TRI, L1_SAW, L1_PULSE, L1_SH, L1_TRI_CLK, L1_SAW_CLK, L1_PULSE_CLK, NL1 };
enum { TR_SINGLE1, TR_SINGLE2, TR_RETRIG1, TR_RETRIG2 };
enum { MS_OFF, MS_LFO1, MS_LFO1_MW, MS_LFO1_AT, MS_LFO2, MS_LFO2_ENV1, MS_ENV1, MS_ENV2, MS_VEL, MS_KEY, MS_FOLLOW,
       MS_BEND, MS_MW, MS_AT, MS_BREATH, MS_CTRLX, NMS };
enum { MD_PITCH, MD_O1_PITCH, MD_O2_PITCH, MD_O3_PITCH, MD_PW1, MD_PW2, MD_O1_LVL, MD_O2_LVL, MD_O3_LVL, MD_NOISE,
       MD_CUTOFF, MD_RES, MD_VOLUME, MD_PAN, MD_L1_SPEED, MD_MOD1_AMT, NMD };
enum { PM_NORMAL, PM_FINGERED };
enum { AA_OFF, AA_ON, AA_HOLD };
enum { AM_UP, AM_DOWN, AM_ALT, AM_RANDOM, AM_AS_UP, AM_AS_DOWN, AM_AS_ALT, NAM };
#define SZ_NCLOCK 34                     /* 18 note values (1/1 .. 1/32, dotted and triplet), then the rhythms r1..r16 */
#define SZ_TEMPO_MID 47                  /* TEMPO at 47: "Mid", the host's tempo */
enum { VO_MONO, VO_PARA };
enum { Q_ECO, Q_HIGH, Q_ULTRA, Q_MAX, Q_RENDER, NQ };
#define SZ_PARA 8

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
void sz_cc(sz_t *k, int cc, float v);            /* 1 mod wheel, 2 breath, CONTROL X's number, 74: see below; 0..1 */
void sz_pressure(sz_t *k, float v);              /* 0..1 */
/* MIDI CC 74 (brightness): it moves the cutoff around where the knob stands (64: no change), the knob itself stays */
void sz_brightness(sz_t *k, float v);            /* 0..1 */
void sz_transport(sz_t *k, float bpm, double ppq, int playing);
void sz_offline(sz_t *k, int on);
void sz_all_off(sz_t *k);
void sz_render(sz_t *k, float *l, float *r, int n);

/* the hardware's program dump (SysEx, 77 bytes): decode fills in the sound's parameters (the rest of v stays) and
   gives the program number (-1: not a program dump); encode writes one */
#define SZ_SYSEX_LEN 77
int sz_sysex_decode(const unsigned char *msg, int len, float *v);
int sz_sysex_encode(const float *v, int program, unsigned char *msg);

/* for the panel */
int sz_sounding(const sz_t *k, int *notes, int max);
float sz_env(const sz_t *k, int which);
float sz_lfo(const sz_t *k, int which);

#ifdef __cplusplus
}
#endif
