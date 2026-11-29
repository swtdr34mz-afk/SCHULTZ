/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* The factory sounds: each INIT with a few parameters changed. */
#include "presets.h"

#define E { -1, 0 }
#define FE(a, d, s, r) { P_FE_A, a }, { P_FE_D, d }, { P_FE_S, s }, { P_FE_R, r }
#define AE(a, d, s, r) { P_AE_A, a }, { P_AE_D, d }, { P_AE_S, s }, { P_AE_R, r }
#define MOD(slot, src, dst, amt) { MXP(slot - 1, MX_SRC), src }, { MXP(slot - 1, MX_DEST), dst }, { MXP(slot - 1, MX_AMT), amt }
#define ST(x) (0.5f + (float)(x) / 24.0f)          /* SEMI in semitones */
#define CT(x) (0.5f + (float)(x) / 100.0f)         /* DETUNE in cents */

static const sz_set_t S_INIT[] = { E };

/* ------------------------------------------------------------------- BASS --- */
static const sz_set_t S_SCHULTZBASS[] = {   /* the signature: three oscillators, the low one a square, driven into the ladder */
    { P_O1_SHAPE, 0.5f }, { P_O2_SHAPE, 0.5f }, { P_O2_DETUNE, CT(9) }, { P_O3_SHAPE, 1.0f }, { P_O3_OCT, OCT_16 },
    { P_LV_O1, 0.7f }, { P_LV_O2, 0.62f }, { P_LV_O3, 0.55f }, { P_DRIVE, 0.38f },
    { P_CUTOFF, 0.34f }, { P_RES, 0.28f }, { P_F_ENV, 0.8f }, FE(0.0f, 0.5f, 0.22f, 0.32f), AE(0.0f, 0.5f, 0.85f, 0.3f), E };
static const sz_set_t S_TECHNO[] = {   /* a short, hard techno bass: two squares, the drive up */
    { P_O1_SHAPE, 0.92f }, { P_O1_PW, 0.25f }, { P_O2_SHAPE, 0.5f }, { P_O2_OCT, OCT_16 }, { P_LV_O1, 0.68f }, { P_LV_O2, 0.6f },
    { P_DRIVE, 0.62f }, { P_CUTOFF, 0.3f }, { P_RES, 0.42f }, { P_F_ENV, 0.84f }, { P_F_VEL, 0.4f },
    FE(0.0f, 0.42f, 0.0f, 0.3f), AE(0.0f, 0.46f, 0.0f, 0.32f), E };
static const sz_set_t S_ACID[] = {   /* one saw, the resonance high, slides on held notes */
    { P_O1_SHAPE, 0.5f }, { P_LV_O1, 0.72f }, { P_CUTOFF, 0.28f }, { P_RES, 0.7f }, { P_F_ENV, 0.82f }, { P_DRIVE, 0.45f },
    { P_GL_MODE, GL_LEGATO }, { P_GL_TIME, 0.3f }, { P_F_VEL, 0.5f }, { P_A_VEL, 0.4f },
    FE(0.0f, 0.4f, 0.05f, 0.32f), AE(0.0f, 0.5f, 1.0f, 0.3f), E };
static const sz_set_t S_SUBSQUARE[] = {
    { P_O1_SHAPE, 1.0f }, { P_O1_OCT, OCT_16 }, { P_O2_SHAPE, 0.0f }, { P_LV_O1, 0.66f }, { P_LV_O2, 0.4f },
    { P_CUTOFF, 0.36f }, { P_F_ENV, 0.64f }, { P_DRIVE, 0.2f }, FE(0.0f, 0.5f, 0.3f, 0.3f), AE(0.0f, 0.5f, 1.0f, 0.3f), E };
static const sz_set_t S_REESE[] = {   /* two saws apart, slowly beating */
    { P_O1_SHAPE, 0.5f }, { P_O2_SHAPE, 0.5f }, { P_O2_DETUNE, CT(22) }, { P_O3_DETUNE, CT(-14) }, { P_O3_SHAPE, 0.5f },
    { P_O3_OCT, OCT_8 }, { P_LV_O1, 0.66f }, { P_LV_O2, 0.66f }, { P_LV_O3, 0.5f }, { P_FTYPE, FT_LP12 },
    { P_CUTOFF, 0.42f }, { P_RES, 0.18f }, { P_F_ENV, 0.62f }, { P_DRIVE, 0.3f },
    FE(0.05f, 0.62f, 0.55f, 0.4f), AE(0.01f, 0.5f, 1.0f, 0.32f), E };
static const sz_set_t S_SYNCBASS[] = {
    { P_O2_SYNC, 1 }, { P_O2_SEMI, ST(12) }, { P_LV_O1, 0.3f }, { P_LV_O2, 0.7f }, { P_O3_SHAPE, 1.0f }, { P_LV_O3, 0.5f },
    { P_CUTOFF, 0.44f }, { P_RES, 0.2f }, { P_F_ENV, 0.72f }, { P_DRIVE, 0.36f }, MOD(1, MS_FENV, MD_O2, 0.74f),
    FE(0.0f, 0.46f, 0.15f, 0.3f), AE(0.0f, 0.5f, 0.9f, 0.3f), E };
static const sz_set_t S_RINGBASS[] = {   /* the ring modulator a fifth up: metal under a round bass */
    { P_O1_SHAPE, 0.2f }, { P_O2_SEMI, ST(7) }, { P_O2_SHAPE, 0.1f }, { P_LV_O1, 0.6f }, { P_LV_RING, 0.55f },
    { P_O3_SHAPE, 1.0f }, { P_LV_O3, 0.42f }, { P_CUTOFF, 0.38f }, { P_F_ENV, 0.74f }, { P_RES, 0.22f },
    FE(0.0f, 0.46f, 0.2f, 0.3f), AE(0.0f, 0.5f, 0.8f, 0.3f), E };
static const sz_set_t S_PLUCK[] = {
    { P_O1_SHAPE, 0.68f }, { P_O2_SHAPE, 0.5f }, { P_O2_DETUNE, CT(7) }, { P_LV_O1, 0.64f }, { P_LV_O2, 0.5f },
    { P_CUTOFF, 0.24f }, { P_RES, 0.4f }, { P_F_ENV, 0.84f }, { P_F_KEY, 0.7f },
    FE(0.0f, 0.43f, 0.0f, 0.3f), AE(0.0f, 0.5f, 0.0f, 0.36f), E };
static const sz_set_t S_BERLIN[] = {   /* a sequencer bass, dark, the envelope doing the work */
    { P_O1_SHAPE, 0.5f }, { P_O3_SHAPE, 0.5f }, { P_O3_OCT, OCT_16 }, { P_O3_DETUNE, CT(4) }, { P_LV_O1, 0.66f }, { P_LV_O3, 0.6f },
    { P_CUTOFF, 0.22f }, { P_RES, 0.5f }, { P_F_ENV, 0.78f }, { P_DRIVE, 0.25f }, { P_TRIG, TR_MULTI },
    FE(0.0f, 0.46f, 0.08f, 0.4f), AE(0.0f, 0.5f, 0.5f, 0.38f), { P_RV_ON, 1 }, { P_RV_MIX, 0.16f }, E };
static const sz_set_t S_FATSAW[] = {   /* all three saws, the filter wide open: big and raw */
    { P_O1_SHAPE, 0.5f }, { P_O2_SHAPE, 0.5f }, { P_O3_SHAPE, 0.5f }, { P_O2_DETUNE, CT(-11) }, { P_O3_DETUNE, CT(13) },
    { P_O3_OCT, OCT_16 }, { P_LV_O1, 0.64f }, { P_LV_O2, 0.64f }, { P_LV_O3, 0.64f }, { P_DRIVE, 0.48f },
    { P_CUTOFF, 0.46f }, { P_RES, 0.12f }, { P_F_ENV, 0.66f }, FE(0.0f, 0.55f, 0.35f, 0.34f), AE(0.0f, 0.5f, 1.0f, 0.3f), E };
static const sz_set_t S_DIRTY[] = {
    { P_O1_SHAPE, 0.86f }, { P_O1_PW, 0.5f }, { P_O2_SHAPE, 0.5f }, { P_O2_DETUNE, CT(15) }, { P_LV_O1, 0.75f },
    { P_LV_O2, 0.7f }, { P_LV_NOISE, 0.12f }, { P_DRIVE, 0.9f }, { P_CUTOFF, 0.32f }, { P_RES, 0.55f }, { P_F_ENV, 0.78f },
    FE(0.0f, 0.5f, 0.18f, 0.3f), AE(0.0f, 0.5f, 1.0f, 0.3f), E };
static const sz_set_t S_WOBBLE[] = {
    { P_O1_SHAPE, 0.5f }, { P_O2_SHAPE, 1.0f }, { P_O2_OCT, OCT_16 }, { P_LV_O1, 0.66f }, { P_LV_O2, 0.6f },
    { P_CUTOFF, 0.28f }, { P_RES, 0.45f }, { P_DRIVE, 0.5f }, { P_L1_SYNC, 1 }, { P_L1_RATE, 0.42f }, { P_F_LFO, 0.93f },
    { P_L1_KEY, 1 }, AE(0.0f, 0.5f, 1.0f, 0.3f), E };

/* ------------------------------------------------------------------- LEAD --- */
static const sz_set_t S_TRANCELEAD[] = {   /* three saws, a fifth on top, vibrato on the wheel */
    { P_O1_SHAPE, 0.5f }, { P_O2_SHAPE, 0.5f }, { P_O2_DETUNE, CT(12) }, { P_O3_SHAPE, 0.5f }, { P_O3_OCT, OCT_8 },
    { P_O3_SEMI, ST(7) }, { P_LV_O1, 0.6f }, { P_LV_O2, 0.6f }, { P_LV_O3, 0.38f }, { P_CUTOFF, 0.58f }, { P_RES, 0.18f },
    { P_F_ENV, 0.66f }, { P_DRIVE, 0.22f }, { P_GL_MODE, GL_LEGATO }, { P_GL_TIME, 0.26f }, { P_MW_DEPTH, 0.5f },
    FE(0.02f, 0.55f, 0.55f, 0.4f), AE(0.0f, 0.5f, 1.0f, 0.42f), { P_RV_ON, 1 }, { P_RV_MIX, 0.22f }, E };
static const sz_set_t S_SYNCLEAD[] = {
    { P_O2_SYNC, 1 }, { P_O2_OCT, OCT_4 }, { P_LV_O1, 0.2f }, { P_LV_O2, 0.72f }, { P_CUTOFF, 0.64f }, { P_RES, 0.14f },
    { P_DRIVE, 0.42f }, MOD(1, MS_FENV, MD_O2, 0.8f), MOD(2, MS_MW, MD_O2, 0.75f), { P_GL_MODE, GL_ON }, { P_GL_TIME, 0.2f },
    FE(0.0f, 0.56f, 0.25f, 0.4f), AE(0.0f, 0.5f, 1.0f, 0.36f), E };
static const sz_set_t S_PWMLEAD[] = {   /* a narrow square breathing under LFO 1 */
    { P_O1_SHAPE, 1.0f }, { P_O2_SHAPE, 1.0f }, { P_O2_OCT, OCT_4 }, { P_O2_DETUNE, CT(5) }, { P_LV_O1, 0.6f },
    { P_LV_O2, 0.4f }, { P_L1_PW, 0.7f }, { P_L1_RATE, 0.42f }, { P_CUTOFF, 0.6f }, { P_RES, 0.12f }, { P_F_ENV, 0.6f },
    { P_L1_PITCH, 0.0f }, { P_MW_DEPTH, 0.5f }, FE(0.05f, 0.5f, 0.6f, 0.36f), AE(0.01f, 0.5f, 1.0f, 0.36f), E };
static const sz_set_t S_SCREAM[] = {   /* the resonance and the drive both high: it screams when pushed */
    { P_O1_SHAPE, 0.5f }, { P_O2_SHAPE, 0.8f }, { P_O2_DETUNE, CT(-8) }, { P_LV_O1, 0.72f }, { P_LV_O2, 0.6f },
    { P_DRIVE, 0.82f }, { P_CUTOFF, 0.5f }, { P_RES, 0.74f }, { P_F_ENV, 0.62f }, { P_GL_MODE, GL_LEGATO },
    { P_GL_TIME, 0.22f }, MOD(1, MS_AT, MD_CUTOFF, 0.8f), { P_L1_DELAY, 0.45f }, { P_L1_PITCH, 0.28f }, { P_L1_RATE, 0.5f },
    FE(0.1f, 0.6f, 0.5f, 0.4f), AE(0.0f, 0.5f, 1.0f, 0.4f), E };
static const sz_set_t S_SOFTLEAD[] = {   /* a triangle and a whisper of noise: a flute-like lead */
    { P_O1_SHAPE, 0.0f }, { P_O2_SHAPE, 0.15f }, { P_O2_OCT, OCT_4 }, { P_LV_O1, 0.66f }, { P_LV_O2, 0.24f },
    { P_LV_NOISE, 0.18f }, { P_CUTOFF, 0.55f }, { P_F_ENV, 0.6f }, { P_L1_DELAY, 0.5f }, { P_L1_PITCH, 0.22f },
    { P_L1_RATE, 0.52f }, { P_GL_MODE, GL_LEGATO }, { P_GL_TIME, 0.18f },
    FE(0.25f, 0.5f, 0.6f, 0.4f), AE(0.25f, 0.5f, 1.0f, 0.44f), { P_RV_ON, 1 }, { P_RV_MIX, 0.24f }, E };
static const sz_set_t S_HOOVER[] = {   /* detuned pulses, the pitch dipping on each attack */
    { P_O1_SHAPE, 0.9f }, { P_O1_PW, 0.4f }, { P_O2_SHAPE, 0.9f }, { P_O2_PW, 0.55f }, { P_O2_DETUNE, CT(25) },
    { P_O3_SHAPE, 0.5f }, { P_O3_OCT, OCT_16 }, { P_O3_DETUNE, CT(-20) }, { P_LV_O1, 0.62f }, { P_LV_O2, 0.62f },
    { P_LV_O3, 0.5f }, { P_L1_PW, 0.6f }, { P_L1_RATE, 0.5f }, MOD(1, MS_FENV, MD_PITCH, 0.32f), { P_CUTOFF, 0.62f },
    { P_DRIVE, 0.3f }, { P_GL_MODE, GL_ON }, { P_GL_TIME, 0.36f }, FE(0.0f, 0.48f, 0.0f, 0.4f), AE(0.0f, 0.5f, 1.0f, 0.4f), E };

/* ------------------------------------------------------------------- PARA --- */
static const sz_set_t S_PARASTAB[] = {   /* chords through one filter: the trance stab */
    { P_VMODE, VM_PARA }, { P_O1_SHAPE, 0.5f }, { P_O2_SHAPE, 0.5f }, { P_O2_DETUNE, CT(10) }, { P_LV_O1, 0.62f },
    { P_LV_O2, 0.62f }, { P_CUTOFF, 0.42f }, { P_RES, 0.22f }, { P_F_ENV, 0.78f }, { P_TRIG, TR_MULTI },
    FE(0.0f, 0.5f, 0.1f, 0.4f), AE(0.0f, 0.55f, 0.0f, 0.46f), { P_RV_ON, 1 }, { P_RV_MIX, 0.3f }, E };
static const sz_set_t S_PARASTRINGS[] = {
    { P_VMODE, VM_PARA }, { P_O1_SHAPE, 0.5f }, { P_O2_SHAPE, 0.62f }, { P_O2_DETUNE, CT(-9) }, { P_O2_OCT, OCT_4 },
    { P_LV_O1, 0.6f }, { P_LV_O2, 0.46f }, { P_FTYPE, FT_LP12 }, { P_CUTOFF, 0.55f }, { P_RES, 0.1f }, { P_F_ENV, 0.58f },
    MOD(2, MS_LFO2, MD_PW, 0.78f), { P_O2_PW, 0.3f }, { P_L2_RATE, 0.3f }, { P_L1_PITCH, 0.12f }, { P_L1_RATE, 0.55f },
    FE(0.62f, 0.6f, 0.6f, 0.62f), AE(0.6f, 0.6f, 1.0f, 0.66f), { P_RV_ON, 1 }, { P_RV_TYPE, RV_CATHEDRAL },
    { P_RV_MIX, 0.34f }, E };
static const sz_set_t S_PARAORGAN[] = {
    { P_VMODE, VM_PARA }, { P_O1_SHAPE, 0.0f }, { P_O2_SHAPE, 0.0f }, { P_O2_OCT, OCT_4 }, { P_O3_SHAPE, 0.3f },
    { P_O3_OCT, OCT_2 }, { P_LV_O1, 0.6f }, { P_LV_O2, 0.5f }, { P_LV_O3, 0.3f }, { P_CUTOFF, 0.66f },
    { P_F_KEY, 0.3f }, { P_L1_PITCH, 0.1f }, { P_L1_RATE, 0.6f }, AE(0.02f, 0.5f, 1.0f, 0.3f), { P_RV_ON, 1 },
    { P_RV_MIX, 0.2f }, E };
static const sz_set_t S_PARAPAD[] = {   /* slow, dark, the space wide */
    { P_VMODE, VM_PARA }, { P_O1_SHAPE, 0.35f }, { P_O2_SHAPE, 0.45f }, { P_O2_DETUNE, CT(14) }, { P_LV_O1, 0.6f },
    { P_LV_O2, 0.6f }, { P_LV_NOISE, 0.08f }, { P_CUTOFF, 0.4f }, { P_RES, 0.3f }, { P_F_ENV, 0.68f },
    MOD(1, MS_LFO2, MD_CUTOFF, 0.66f), { P_L2_RATE, 0.25f }, FE(0.74f, 0.7f, 0.5f, 0.7f), AE(0.7f, 0.6f, 1.0f, 0.72f),
    { P_RV_ON, 1 }, { P_RV_TYPE, RV_CATHEDRAL }, { P_RV_DECAY, 0.7f }, { P_RV_MIX, 0.42f }, E };
static const sz_set_t S_PARAKEYS[] = {
    { P_VMODE, VM_PARA }, { P_O1_SHAPE, 0.78f }, { P_O1_PW, 0.35f }, { P_LV_O1, 0.66f }, { P_O2_SHAPE, 0.2f },
    { P_O2_OCT, OCT_4 }, { P_LV_O2, 0.3f }, { P_CUTOFF, 0.38f }, { P_F_ENV, 0.74f }, { P_TRIG, TR_MULTI },
    { P_F_VEL, 0.6f }, FE(0.0f, 0.55f, 0.15f, 0.45f), AE(0.0f, 0.62f, 0.3f, 0.48f), { P_RV_ON, 1 }, { P_RV_MIX, 0.22f }, E };

/* -------------------------------------------------------------------- ARP --- */
static const sz_set_t S_ARP16[] = {
    { P_AR_ON, 1 }, { P_AR_MODE, AM_UP }, { P_AR_OCT, 1 }, { P_AR_DIV, DV_16 }, { P_AR_GATE, 0.45f }, { P_O1_SHAPE, 0.5f },
    { P_O2_SHAPE, 0.9f }, { P_O2_OCT, OCT_4 }, { P_LV_O1, 0.66f }, { P_LV_O2, 0.36f }, { P_CUTOFF, 0.36f }, { P_RES, 0.4f },
    { P_F_ENV, 0.76f }, FE(0.0f, 0.42f, 0.05f, 0.3f), AE(0.0f, 0.5f, 0.6f, 0.3f), { P_RV_ON, 1 }, { P_RV_MIX, 0.2f }, E };
static const sz_set_t S_ARPALT[] = {
    { P_AR_ON, 1 }, { P_AR_MODE, AM_ALT }, { P_AR_OCT, 2 }, { P_AR_DIV, DV_16 }, { P_AR_GATE, 0.3f }, { P_AR_SWING, 0.58f },
    { P_O1_SHAPE, 1.0f }, { P_O1_PW, 0.6f }, { P_LV_O1, 0.7f }, { P_CUTOFF, 0.42f }, { P_RES, 0.5f }, { P_F_ENV, 0.72f },
    MOD(1, MS_LFO2, MD_CUTOFF, 0.7f), { P_L2_RATE, 0.2f }, FE(0.0f, 0.4f, 0.0f, 0.3f), AE(0.0f, 0.46f, 0.0f, 0.3f), E };
static const sz_set_t S_ARPRANDOM[] = {
    { P_AR_ON, 1 }, { P_AR_MODE, AM_RANDOM }, { P_AR_OCT, 2 }, { P_AR_DIV, DV_16 }, { P_AR_GATE, 0.25f },
    { P_O1_SHAPE, 0.0f }, { P_O2_SEMI, ST(7) }, { P_LV_O1, 0.6f }, { P_LV_RING, 0.4f }, { P_CUTOFF, 0.5f },
    { P_RES, 0.35f }, { P_F_ENV, 0.7f }, MOD(1, MS_RANDOM, MD_CUTOFF, 0.72f),
    FE(0.0f, 0.38f, 0.0f, 0.3f), AE(0.0f, 0.42f, 0.0f, 0.3f), { P_RV_ON, 1 }, { P_RV_MIX, 0.3f }, E };

/* --------------------------------------------------------------------- FX --- */
static const sz_set_t S_LASER[] = {
    { P_O1_SHAPE, 0.5f }, { P_O2_SYNC, 1 }, { P_LV_O1, 0.2f }, { P_LV_O2, 0.7f }, { P_O2_OCT, OCT_2 },
    MOD(1, MS_FENV, MD_PITCH, 0.92f), MOD(2, MS_FENV, MD_O2, 0.85f), { P_CUTOFF, 0.7f }, { P_RES, 0.3f },
    FE(0.0f, 0.5f, 0.0f, 0.45f), AE(0.0f, 0.56f, 0.0f, 0.45f), { P_RV_ON, 1 }, { P_RV_MIX, 0.3f }, E };
static const sz_set_t S_SAMPLEHOLD[] = {   /* the classic: S+H into a resonant filter */
    { P_O1_SHAPE, 0.5f }, { P_O2_SHAPE, 0.5f }, { P_O2_DETUNE, CT(8) }, { P_LV_O1, 0.64f }, { P_LV_O2, 0.6f },
    { P_CUTOFF, 0.48f }, { P_RES, 0.72f }, { P_L1_SHAPE, LS_SH }, { P_L1_RATE, 0.58f }, { P_F_LFO, 0.88f },
    AE(0.0f, 0.5f, 1.0f, 0.45f), { P_RV_ON, 1 }, { P_RV_MIX, 0.3f }, E };
static const sz_set_t S_NOISESWEEP[] = {
    { P_LV_O1, 0.0f }, { P_LV_NOISE, 0.8f }, { P_FTYPE, FT_BP }, { P_CUTOFF, 0.3f }, { P_RES, 0.7f }, { P_F_ENV, 0.9f },
    FE(0.78f, 0.75f, 0.0f, 0.7f), AE(0.5f, 0.6f, 1.0f, 0.7f), { P_RV_ON, 1 }, { P_RV_TYPE, RV_CATHEDRAL }, { P_RV_MIX, 0.4f }, E };
static const sz_set_t S_RINGBELL[] = {
    { P_O1_SHAPE, 0.0f }, { P_O2_SHAPE, 0.0f }, { P_O2_SEMI, ST(10) }, { P_O2_DETUNE, CT(13) }, { P_O2_OCT, OCT_4 },
    { P_LV_O1, 0.3f }, { P_LV_RING, 0.72f }, { P_CUTOFF, 0.75f }, { P_F_KEY, 0.8f },
    AE(0.0f, 0.68f, 0.0f, 0.62f), { P_RV_ON, 1 }, { P_RV_MIX, 0.32f }, E };
static const sz_set_t S_DRONE[] = {   /* low saws and a slow S+G wander: hold a key */
    { P_O1_OCT, OCT_32 }, { P_O2_OCT, OCT_16 }, { P_O3_OCT, OCT_16 }, { P_O1_SHAPE, 0.5f }, { P_O2_SHAPE, 0.6f },
    { P_O3_SHAPE, 0.5f }, { P_O3_SEMI, ST(7) }, { P_O2_DETUNE, CT(6) }, { P_LV_O1, 0.6f }, { P_LV_O2, 0.6f },
    { P_LV_O3, 0.5f }, { P_CUTOFF, 0.36f }, { P_RES, 0.5f }, { P_DRIVE, 0.4f }, { P_L1_SHAPE, LS_SG }, { P_L1_RATE, 0.22f },
    { P_F_LFO, 0.78f }, MOD(1, MS_LFO2, MD_SHAPE, 0.68f), { P_L2_RATE, 0.12f }, AE(0.6f, 0.5f, 1.0f, 0.75f),
    { P_RV_ON, 1 }, { P_RV_TYPE, RV_CATHEDRAL }, { P_RV_MIX, 0.36f }, E };

/* ------------------------------------------------------------------- PERC --- */
static const sz_set_t S_KICK[] = {
    { P_O1_SHAPE, 0.0f }, { P_O1_OCT, OCT_16 }, { P_LV_O1, 0.9f }, { P_CUTOFF, 0.5f }, { P_DRIVE, 0.35f },
    MOD(1, MS_AENV, MD_PITCH, 0.82f), AE(0.0f, 0.45f, 0.0f, 0.38f), { P_A_VEL, 0.5f }, E };
static const sz_set_t S_SNARE[] = {
    { P_O1_SHAPE, 0.0f }, { P_O1_OCT, OCT_8 }, { P_LV_O1, 0.45f }, { P_LV_NOISE, 0.75f }, { P_FTYPE, FT_HP },
    { P_CUTOFF, 0.52f }, { P_RES, 0.2f }, MOD(1, MS_AENV, MD_O1, 0.7f), AE(0.0f, 0.42f, 0.0f, 0.36f), E };

#define P_(n, c, s) { n, c, s }
const sz_preset_t SZ_PRESETS[] = {
    P_("INIT", "INIT", S_INIT),
    P_("SCHULTZ BASS", "BASS", S_SCHULTZBASS), P_("TECHNO DRIVE", "BASS", S_TECHNO), P_("ACID SLIDE", "BASS", S_ACID),
    P_("SUB SQUARE", "BASS", S_SUBSQUARE), P_("WIDE REESE", "BASS", S_REESE), P_("SYNC BASS", "BASS", S_SYNCBASS),
    P_("RING BASS", "BASS", S_RINGBASS), P_("PLUCK", "BASS", S_PLUCK), P_("BERLIN", "BASS", S_BERLIN),
    P_("FAT SAWS", "BASS", S_FATSAW), P_("DIRTY", "BASS", S_DIRTY), P_("WOBBLE 1/4", "BASS", S_WOBBLE),
    P_("TRANCE LEAD", "LEAD", S_TRANCELEAD), P_("SYNC LEAD", "LEAD", S_SYNCLEAD), P_("PWM LEAD", "LEAD", S_PWMLEAD),
    P_("SCREAMER", "LEAD", S_SCREAM), P_("SOFT LEAD", "LEAD", S_SOFTLEAD), P_("HOOVER", "LEAD", S_HOOVER),
    P_("PARA STAB", "PARA", S_PARASTAB), P_("PARA STRINGS", "PARA", S_PARASTRINGS), P_("PARA ORGAN", "PARA", S_PARAORGAN),
    P_("PARA PAD", "PARA", S_PARAPAD), P_("PARA KEYS", "PARA", S_PARAKEYS),
    P_("ARP 16TH", "ARP", S_ARP16), P_("ARP ALT", "ARP", S_ARPALT), P_("ARP RANDOM", "ARP", S_ARPRANDOM),
    P_("LASER", "FX", S_LASER), P_("SAMPLE + HOLD", "FX", S_SAMPLEHOLD), P_("NOISE SWEEP", "FX", S_NOISESWEEP),
    P_("RING BELL", "FX", S_RINGBELL), P_("DRONE", "FX", S_DRONE),
    P_("KICK", "PERC", S_KICK), P_("SNARE", "PERC", S_SNARE),
};
const int SZ_NPRESETS = (int)(sizeof SZ_PRESETS / sizeof SZ_PRESETS[0]);

void sz_preset_values(int i, float *out)
{
    for (int p = 0; p < SZ_NPARAM; p++) out[p] = SZ_PARAMS[p].def;
    if (i < 0 || i >= SZ_NPRESETS) return;
    for (const sz_set_t *s = SZ_PRESETS[i].set; s->p >= 0; s++) out[s->p] = s->v;
}
