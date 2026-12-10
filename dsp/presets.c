/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* The factory sounds: each INIT with a few parameters changed, in the hardware's own units. */
#include "presets.h"

#define E { -1, 0 }
#define E1(a, d, s, r) { P_E1_A, a }, { P_E1_D, d }, { P_E1_S, s }, { P_E1_R, r }
#define E2(a, d, s, r) { P_E2_A, a }, { P_E2_D, d }, { P_E2_S, s }, { P_E2_R, r }
#define MU(u, src, amt, dst) { MUP(u - 1, MU_SRC), src }, { MUP(u - 1, MU_AMT), amt }, { MUP(u - 1, MU_DEST), dst }
#define ARP(act, rng, clk, mode) { P_AR_ACTIVE, act }, { P_AR_RANGE, rng }, { P_AR_CLOCK, clk }, { P_AR_MODE, mode }, { P_AR_TEMPO, SZ_TEMPO_MID }

static const sz_set_t S_INIT[] = { E };

/* ------------------------------------------------------------------- BASS --- */
static const sz_set_t S_PULSEBASS[] = {   /* the classic: three saws a hair apart, the mixer just into overdrive */
    { P_MX_O1, 38 }, { P_MX_O2, 34 }, { P_O2_TUNE, 6 }, { P_O3_SHAPE, SH_PULSE }, { P_O3_SEMI, -12 }, { P_MX_O3, 34 },
    { P_CUTOFF, 30 }, { P_RES, 40 }, { P_F_ENV, 40 }, E1(0, 58, 20, 40), E2(0, 60, 110, 30), E };
static const sz_set_t S_DRIVEBASS[] = {   /* two saws an octave apart, pushed past 40 into the filter: warm grit, not fizz */
    { P_MX_O1, 72 }, { P_MX_O2, 52 }, { P_O2_SEMI, -12 }, { P_O2_TUNE, -6 }, { P_CUTOFF, 44 }, { P_RES, 46 },
    { P_F_ENV, 24 }, { P_F_KEY, 20 }, E1(0, 62, 44, 44), E2(0, 60, 116, 34), E };
static const sz_set_t S_SWEEPBASS[] = {   /* made for the cutoff: a held, resonant bass that sings when swept */
    { P_MX_O1, 42 }, { P_O2_SHAPE, SH_PULSE }, { P_O2_SEMI, -12 }, { P_O2_PW, 84 }, { P_MX_O2, 34 }, { P_CUTOFF, 34 },
    { P_RES, 100 }, { P_F_ENV, 10 }, { P_F_KEY, 24 }, { P_PORTA, 22 }, { P_PORTA_MODE, PM_FINGERED },
    E1(0, 64, 60, 44), E2(0, 60, 127, 32), E };
static const sz_set_t S_ACID[] = {
    { P_MX_O1, 46 }, { P_CUTOFF, 24 }, { P_RES, 98 }, { P_F_ENV, 44 }, { P_F_VEL, 30 }, { P_PORTA, 40 },
    { P_PORTA_MODE, PM_FINGERED }, { P_A_VEL, 20 }, E1(0, 50, 6, 40), E2(0, 60, 127, 30), E };
static const sz_set_t S_SUB[] = {
    { P_O1_SHAPE, SH_TRI }, { P_O1_SEMI, -12 }, { P_MX_O1, 44 }, { P_O2_SHAPE, SH_PULSE }, { P_MX_O2, 20 },
    { P_CUTOFF, 40 }, { P_F_ENV, 26 }, E1(0, 60, 30, 40), E2(0, 60, 127, 32), E };
static const sz_set_t S_SYNCBASS[] = {   /* OSC 2 synced to OSC 3, ENV 1 sweeping its pitch */
    { P_O2_SYNC, 1 }, { P_O2_SEMI, 12 }, { P_MX_O1, 0 }, { P_MX_O2, 44 }, { P_O3_SEMI, -12 }, { P_MX_O3, 28 },
    MU(1, MS_ENV1, 40, MD_O2_PITCH), { P_CUTOFF, 44 }, { P_RES, 30 }, { P_F_ENV, 30 }, E1(0, 56, 10, 40), E2(0, 60, 120, 30), E };
static const sz_set_t S_XMODBASS[] = {   /* cross modulation: OSC 2 XOR OSC 3, metal and growl */
    { P_O2_SHAPE, SH_XMOD }, { P_O3_SEMI, 7 }, { P_MX_O1, 30 }, { P_MX_O2, 40 }, { P_CUTOFF, 36 }, { P_RES, 50 },
    { P_F_ENV, 36 }, E1(0, 54, 14, 40), E2(0, 58, 110, 30), E };
static const sz_set_t S_PLUCK[] = {
    { P_O1_SHAPE, SH_PULSE }, { P_O1_PW, 70 }, { P_MX_O1, 40 }, { P_MX_O2, 30 }, { P_O2_TUNE, 8 }, { P_CUTOFF, 20 },
    { P_RES, 60 }, { P_F_ENV, 50 }, { P_F_KEY, 32 }, E1(0, 46, 0, 40), E2(0, 52, 0, 40), E };
static const sz_set_t S_BERLIN[] = {   /* a sequencer bass for the arp: dark, the envelope does the work */
    { P_MX_O1, 40 }, { P_O3_SEMI, -12 }, { P_O3_TUNE, 4 }, { P_MX_O3, 36 }, { P_CUTOFF, 18 }, { P_RES, 80 }, { P_F_ENV, 42 },
    { P_E1_TRIG, TR_RETRIG1 }, { P_E2_TRIG, TR_RETRIG2 }, E1(0, 50, 8, 44), E2(0, 54, 60, 40), ARP(AA_ON, 1, 12, AM_AS_UP), E };
static const sz_set_t S_FATSAWS[] = {
    { P_MX_O1, 50 }, { P_MX_O2, 50 }, { P_MX_O3, 50 }, { P_O2_TUNE, -10 }, { P_O3_TUNE, 12 }, { P_O3_SEMI, -12 },
    { P_CUTOFF, 44 }, { P_RES, 20 }, { P_F_ENV, 30 }, E1(0, 62, 40, 42), E2(0, 60, 127, 30), E };
static const sz_set_t S_WOBBLE[] = {
    { P_MX_O1, 50 }, { P_O2_SHAPE, SH_PULSE }, { P_O2_SEMI, -12 }, { P_MX_O2, 46 }, { P_CUTOFF, 28 }, { P_RES, 70 },
    { P_L1_SHAPE, L1_TRI_CLK }, { P_L1_SPEED, 80 }, { P_F_MOD, 40 }, { P_F_MODSRC, MS_LFO1 }, E2(0, 60, 127, 30), E };

/* ------------------------------------------------------------------- LEAD --- */
static const sz_set_t S_SYNCSCREAM[] = {   /* OSC 2 synced to OSC 3, held: turn OSC 2's semitone for the classic scream */
    { P_O2_SYNC, 1 }, { P_O2_SEMI, 12 }, { P_MX_O1, 0 }, { P_MX_O2, 50 }, { P_MX_O3, 18 }, { P_CUTOFF, 96 }, { P_RES, 24 },
    { P_PORTA, 26 }, { P_PORTA_MODE, PM_FINGERED }, { P_L2_DELAY, 60 }, MU(1, MS_LFO2, 8, MD_PITCH),
    E1(0, 70, 90, 50), E2(0, 60, 127, 44), E };
static const sz_set_t S_XMODMETAL[] = {   /* cross modulation held open: move OSC 3 for bells, metal and growl */
    { P_O2_SHAPE, SH_XMOD }, { P_O3_SEMI, 7 }, { P_O3_SHAPE, SH_PULSE }, { P_MX_O1, 22 }, { P_MX_O2, 46 }, { P_CUTOFF, 74 },
    { P_RES, 40 }, { P_F_ENV, 12 }, E1(0, 66, 70, 46), E2(0, 60, 127, 40), E };
static const sz_set_t S_LEAD[] = {   /* two saws and a fifth on top; LFO 2 brings the vibrato in late */
    { P_MX_O1, 36 }, { P_MX_O2, 34 }, { P_O2_TUNE, 10 }, { P_O3_SEMI, 7 }, { P_MX_O3, 22 }, { P_CUTOFF, 64 },
    { P_RES, 30 }, { P_F_ENV, 26 }, { P_PORTA, 36 }, { P_PORTA_MODE, PM_FINGERED }, { P_L2_SPEED, 66 }, { P_L2_DELAY, 70 },
    MU(1, MS_LFO2, 8, MD_PITCH), { P_PM_AMT, 10 }, E1(4, 70, 60, 50), E2(0, 60, 127, 50), E };
static const sz_set_t S_SYNCLEAD[] = {
    { P_O2_SYNC, 1 }, { P_O2_SEMI, 19 }, { P_MX_O2, 46 }, { P_MX_O1, 0 }, { P_MX_O3, 20 }, { P_CUTOFF, 74 },
    MU(1, MS_ENV1, 30, MD_O2_PITCH), MU(2, MS_MW, 40, MD_O2_PITCH), { P_PORTA, 30 }, { P_PM_AMT, 12 },
    E1(0, 66, 30, 50), E2(0, 60, 127, 44), E };
static const sz_set_t S_PWMLEAD[] = {
    { P_O1_SHAPE, SH_PULSE }, { P_O2_SHAPE, SH_PULSE }, { P_O2_SEMI, 12 }, { P_O2_TUNE, 5 }, { P_MX_O1, 38 }, { P_MX_O2, 26 },
    { P_O1_PW, 70 }, { P_O2_PW, 80 }, MU(1, MS_LFO2, 40, MD_PW1), MU(2, MS_LFO2, -36, MD_PW2), { P_L2_SPEED, 46 },
    { P_CUTOFF, 70 }, { P_F_ENV, 20 }, { P_PM_AMT, 12 }, E1(6, 64, 60, 46), E2(2, 60, 127, 46), E };
static const sz_set_t S_SCREAMER[] = {
    { P_MX_O1, 80 }, { P_MX_O2, 70 }, { P_O2_SHAPE, SH_PULSE }, { P_O2_TUNE, -8 }, { P_CUTOFF, 50 }, { P_RES, 110 },
    { P_F_ENV, 20 }, { P_F_MOD, 30 }, { P_F_MODSRC, MS_AT }, { P_PORTA, 34 }, { P_PORTA_MODE, PM_FINGERED },
    { P_L2_DELAY, 80 }, MU(1, MS_LFO2, 10, MD_PITCH), E1(10, 70, 60, 50), E2(0, 60, 127, 50), E };
static const sz_set_t S_FLUTE[] = {
    { P_O1_SHAPE, SH_TRI }, { P_MX_O1, 40 }, { P_MX_NOISE, 14 }, { P_CUTOFF, 66 }, { P_F_ENV, 16 }, { P_L2_DELAY, 76 },
    MU(1, MS_LFO2, 9, MD_PITCH), { P_L2_SPEED, 68 }, E1(40, 60, 80, 50), E2(38, 60, 127, 54), E };
static const sz_set_t S_HOOVER[] = {
    { P_O1_SHAPE, SH_PULSE }, { P_O1_PW, 50 }, { P_O2_SHAPE, SH_PULSE }, { P_O2_PW, 60 }, { P_O2_TUNE, 24 }, { P_O3_SEMI, -12 },
    { P_O3_TUNE, -20 }, { P_MX_O1, 36 }, { P_MX_O2, 36 }, { P_MX_O3, 32 }, MU(1, MS_LFO1, 40, MD_PW1), MU(2, MS_LFO1, -40, MD_PW2),
    { P_L1_SPEED, 62 }, MU(3, MS_ENV1, -30, MD_PITCH), { P_CUTOFF, 80 }, { P_PORTA, 50 }, E1(0, 56, 0, 50), E2(0, 60, 127, 50), E };
static const sz_set_t S_BRASS[] = {
    { P_MX_O1, 40 }, { P_MX_O2, 38 }, { P_O2_TUNE, 7 }, { P_CUTOFF, 34 }, { P_F_ENV, 40 }, { P_F_VEL, 30 },
    E1(34, 62, 60, 52), E2(20, 60, 120, 50), E };

/* ------------------------------------------------------------------- PARA --- */
static const sz_set_t S_PARASAWS[] = {   /* chords through one resonant filter: sweep it */
    { P_VOICES, VO_PARA }, { P_MX_O1, 34 }, { P_MX_O2, 34 }, { P_O2_TUNE, 12 }, { P_CUTOFF, 50 }, { P_RES, 62 },
    { P_F_ENV, 18 }, E1(10, 70, 70, 60), E2(12, 60, 127, 56), E };
static const sz_set_t S_PARASTAB[] = {
    { P_VOICES, VO_PARA }, { P_MX_O1, 34 }, { P_MX_O2, 34 }, { P_O2_TUNE, 10 }, { P_CUTOFF, 40 }, { P_RES, 36 },
    { P_F_ENV, 40 }, { P_E1_TRIG, TR_RETRIG1 }, E1(0, 58, 10, 54), E2(0, 62, 0, 56), E };
static const sz_set_t S_PARASTRINGS[] = {
    { P_VOICES, VO_PARA }, { P_O1_SHAPE, SH_PULSE }, { P_O1_PW, 60 }, { P_MX_O1, 32 }, { P_MX_O2, 28 }, { P_O2_SEMI, 12 },
    { P_O2_TUNE, -8 }, MU(1, MS_LFO2, 36, MD_PW1), { P_L2_SPEED, 40 }, { P_CUTOFF, 62 }, { P_F_ENV, 14 },
    E1(80, 70, 80, 80), E2(78, 70, 127, 82), E };
static const sz_set_t S_PARAORGAN[] = {
    { P_VOICES, VO_PARA }, { P_O1_SHAPE, SH_TRI }, { P_O2_SHAPE, SH_TRI }, { P_O2_SEMI, 12 }, { P_O3_SHAPE, SH_TRI },
    { P_O3_SEMI, 19 }, { P_MX_O1, 34 }, { P_MX_O2, 26 }, { P_MX_O3, 18 }, { P_CUTOFF, 80 }, E2(2, 60, 127, 36), E };
static const sz_set_t S_PARAPAD[] = {
    { P_VOICES, VO_PARA }, { P_MX_O1, 32 }, { P_MX_O2, 32 }, { P_O2_TUNE, 14 }, { P_MX_NOISE, 6 }, { P_CUTOFF, 36 },
    { P_RES, 40 }, { P_F_ENV, 30 }, { P_F_MOD, 14 }, { P_F_MODSRC, MS_LFO2 }, { P_L2_SPEED, 36 },
    E1(90, 80, 60, 86), E2(86, 70, 127, 88), E };

/* -------------------------------------------------------------------- ARP --- */
static const sz_set_t S_ARP16[] = {
    ARP(AA_ON, 2, 12, AM_UP), { P_MX_O1, 40 }, { P_O2_SHAPE, SH_PULSE }, { P_O2_SEMI, 12 }, { P_MX_O2, 22 }, { P_CUTOFF, 30 },
    { P_RES, 60 }, { P_F_ENV, 40 }, { P_E1_TRIG, TR_RETRIG1 }, E1(0, 48, 6, 40), E2(0, 54, 80, 40), E };
static const sz_set_t S_ARPRHYTHM[] = {   /* rhythm r5 with the octaves alternating */
    ARP(AA_ON, 2, 22, AM_ALT), { P_O1_SHAPE, SH_PULSE }, { P_O1_PW, 40 }, { P_MX_O1, 44 }, { P_CUTOFF, 34 }, { P_RES, 70 },
    { P_F_ENV, 40 }, { P_F_MOD, 16 }, { P_F_MODSRC, MS_LFO2 }, { P_L2_SPEED, 20 }, { P_E1_TRIG, TR_RETRIG1 },
    E1(0, 46, 0, 40), E2(0, 50, 0, 40), E };
static const sz_set_t S_ARPRANDOM[] = {
    ARP(AA_HOLD, 3, 12, AM_RANDOM), { P_O1_SHAPE, SH_TRI }, { P_O2_SHAPE, SH_XMOD }, { P_O3_SEMI, 7 }, { P_MX_O1, 30 },
    { P_MX_O2, 24 }, { P_CUTOFF, 50 }, { P_RES, 50 }, { P_F_MOD, 20 }, { P_F_MODSRC, MS_LFO1 }, { P_L1_SHAPE, L1_SH },
    { P_L1_SPEED, 88 }, { P_E1_TRIG, TR_RETRIG1 }, E1(0, 44, 0, 40), E2(0, 46, 0, 40), E };
static const sz_set_t S_SHUFFLE[] = {
    ARP(AA_ON, 1, 32, AM_AS_UP), { P_MX_O1, 42 }, { P_MX_O3, 30 }, { P_O3_SEMI, -12 }, { P_CUTOFF, 28 }, { P_RES, 76 },
    { P_F_ENV, 36 }, { P_F_VEL, 20 }, { P_E1_TRIG, TR_RETRIG1 }, E1(0, 48, 0, 40), E2(0, 52, 40, 40), E };

/* --------------------------------------------------------------------- FX --- */
static const sz_set_t S_LASER[] = {
    { P_O2_SYNC, 1 }, { P_O2_SEMI, 24 }, { P_MX_O1, 0 }, { P_MX_O2, 44 }, MU(1, MS_ENV1, 63, MD_PITCH), MU(2, MS_ENV1, 50, MD_O2_PITCH),
    { P_CUTOFF, 90 }, { P_RES, 40 }, E1(0, 60, 0, 60), E2(0, 64, 0, 60), E };
static const sz_set_t S_SAMPLEHOLD[] = {
    { P_MX_O1, 36 }, { P_MX_O2, 34 }, { P_O2_TUNE, 8 }, { P_CUTOFF, 50 }, { P_RES, 104 }, { P_L1_SHAPE, L1_SH },
    { P_L1_SPEED, 92 }, { P_F_MOD, 40 }, { P_F_MODSRC, MS_LFO1 }, E2(0, 60, 127, 50), E };
static const sz_set_t S_NOISE[] = {
    { P_MX_O1, 0 }, { P_MX_NOISE, 60 }, { P_CUTOFF, 20 }, { P_RES, 110 }, { P_F_ENV, 50 }, { P_F_KEY, 32 },
    E1(90, 90, 0, 90), E2(70, 70, 127, 90), E };
static const sz_set_t S_DRONE[] = {
    { P_O1_SEMI, -24 }, { P_O2_SEMI, -12 }, { P_O2_TUNE, 6 }, { P_O3_SEMI, -5 }, { P_MX_O1, 50 }, { P_MX_O2, 50 },
    { P_MX_O3, 44 }, { P_CUTOFF, 36 }, { P_RES, 80 }, { P_F_MOD, 30 }, { P_F_MODSRC, MS_LFO2 }, { P_L2_SPEED, 18 },
    MU(1, MS_LFO1, 20, MD_PW1), { P_L1_SPEED, 20 }, E2(70, 60, 127, 90), E };

/* ------------------------------------------------------------------- PERC --- */
static const sz_set_t S_KICK[] = {
    { P_O1_SHAPE, SH_TRI }, { P_O1_SEMI, -12 }, { P_MX_O1, 60 }, { P_CUTOFF, 70 }, MU(1, MS_ENV2, 63, MD_PITCH),
    { P_E1_D, 30 }, E2(0, 46, 0, 40), { P_A_VEL, 32 }, E };
static const sz_set_t S_SNARE[] = {
    { P_O1_SHAPE, SH_TRI }, { P_MX_O1, 30 }, { P_MX_NOISE, 56 }, { P_CUTOFF, 100 }, { P_RES, 20 },
    MU(1, MS_ENV2, 40, MD_O1_PITCH), E2(0, 44, 0, 40), E };

#define P_(n, c, s) { n, c, s }
const sz_preset_t SZ_LEGACY[] = {
    P_("INIT", "INIT", S_INIT),
    P_("SCHULTZ BASS", "BASS", S_PULSEBASS), P_("DRIVE BASS", "BASS", S_DRIVEBASS), P_("SWEEP BASS", "BASS", S_SWEEPBASS), P_("ACID SLIDE", "BASS", S_ACID),
    P_("SUB TRI", "BASS", S_SUB), P_("SYNC BASS", "BASS", S_SYNCBASS), P_("XMOD BASS", "BASS", S_XMODBASS),
    P_("PLUCK", "BASS", S_PLUCK), P_("BERLIN", "BASS", S_BERLIN), P_("FAT SAWS", "BASS", S_FATSAWS),
    P_("WOBBLE", "BASS", S_WOBBLE),
    P_("SOLO LEAD", "LEAD", S_LEAD), P_("SYNC LEAD", "LEAD", S_SYNCLEAD), P_("SYNC SCREAM", "LEAD", S_SYNCSCREAM), P_("XMOD METAL", "LEAD", S_XMODMETAL), P_("PWM LEAD", "LEAD", S_PWMLEAD),
    P_("SCREAMER", "LEAD", S_SCREAMER), P_("FLUTE", "LEAD", S_FLUTE), P_("HOOVER", "LEAD", S_HOOVER),
    P_("BRASS", "LEAD", S_BRASS),
    P_("PARA SAWS", "PARA", S_PARASAWS), P_("PARA STAB", "PARA", S_PARASTAB), P_("PARA STRINGS", "PARA", S_PARASTRINGS), P_("PARA ORGAN", "PARA", S_PARAORGAN),
    P_("PARA PAD", "PARA", S_PARAPAD),
    P_("ARP 16TH", "ARP", S_ARP16), P_("ARP RHYTHM", "ARP", S_ARPRHYTHM), P_("ARP RANDOM", "ARP", S_ARPRANDOM),
    P_("ARP SHUFFLE", "ARP", S_SHUFFLE),
    P_("LASER", "FX", S_LASER), P_("SAMPLE + HOLD", "FX", S_SAMPLEHOLD), P_("NOISE SWEEP", "FX", S_NOISE),
    P_("DRONE", "FX", S_DRONE),
    P_("KICK", "PERC", S_KICK), P_("SNARE", "PERC", S_SNARE),
};
const int SZ_NLEGACY = (int)(sizeof SZ_LEGACY / sizeof SZ_LEGACY[0]);

void sz_legacy_values(int i, float *out)
{
    for (int p = 0; p < SZ_NPARAM; p++) out[p] = SZ_PARAMS[p].def;
    if (i < 0 || i >= SZ_NLEGACY) return;
    for (const sz_set_t *s = SZ_LEGACY[i].set; s->p >= 0; s++) out[s->p] = s->v;
}

/* the factory: the INIT PATCH and three SIGNATURE sounds to learn from (PARA PAD pad, PARA STAB poly, SCHULTZ BASS bass) -
 * the rest is the player's to make. LEGACY (SZ_LEGACY): the old bank, kept as their own programs for players who had it
 * (written once to a Legacy folder), for the MPC and the tests. */
const sz_preset_t SZ_PRESETS[] = {
    P_("INIT PATCH", "INIT", S_INIT),
    P_("PARA PAD", "SIGNATURE", S_PARAPAD),
    P_("PARA STAB", "SIGNATURE", S_PARASTAB),
    P_("SCHULTZ BASS", "SIGNATURE", S_PULSEBASS),
};
const int SZ_NPRESETS = 4;
static const int SZ_PICK[4] = {0, 25, 22, 1};
void sz_preset_values(int i, float *out)
{
    sz_legacy_values(SZ_PICK[i < 0 || i >= 4 ? 0 : i], out);
}
