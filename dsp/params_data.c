/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* The parameters: names, ranges, defaults (the INIT sound: OSC 1 a saw at 40, the filter open, ENV 2 an organ gate),
 * and for the choices their names and what the 3-digit display shows. Tables only; the functions are in params.c. */
#include "schultz.h"

#define NC(a) (int16_t)(sizeof a / sizeof a[0] - 1)
static const char *const N_ONOFF[] = { "Off", "On" }, *const L_ONOFF[] = { "oFF", "on" };
static const char *const N_SH3[] = { "Pulse", "Sawtooth", "Triangle" }, *const L_SH3[] = { "PUL", "SAU", "trI" };
static const char *const N_SH4[] = { "Pulse", "Sawtooth", "Triangle", "Cross Mod" }, *const L_SH4[] = { "PUL", "SAU", "trI", "CrO" };
static const char *const N_L1[] = { "Sine", "Triangle", "Sawtooth", "Pulse", "Sample & Hold", "Triangle Clock",
                                    "Sawtooth Clock", "Pulse Clock" };
static const char *const L_L1[] = { "SIn", "trI", "SAU", "PUL", "S-H", "t.CL", "S.CL", "P.CL" };
static const char *const N_TRIG[] = { "Single 1", "Single 2", "Retrigger 1", "Retrigger 2" };
static const char *const L_TRIG[] = { "S.1", "S.2", "r.1", "r.2" };
static const char *const N_SRC[] = { "Off", "LFO 1", "LFO 1 * Modwheel", "LFO 1 * Aftertouch", "LFO 2", "LFO 2 * Env 1",
                                     "Envelope 1", "Envelope 2", "Velocity", "Keytrack", "Pitch Follow", "Pitchbend",
                                     "Modwheel", "Aftertouch", "Breath Ctrl", "Control X" };
static const char *const L_SRC[] = { "S.00", "S.01", "S.02", "S.03", "S.04", "S.05", "S.06", "S.07", "S.08", "S.09",
                                     "S.10", "S.11", "S.12", "S.13", "S.14", "S.15" };
static const char *const N_DST[] = { "Pitch", "Osc 1 Pitch", "Osc 2 Pitch", "Osc 3 Pitch", "Pulsewidth 1", "Pulsewidth 2",
                                     "Osc 1 Level", "Osc 2 Level", "Osc 3 Level", "Noise Level", "Cutoff", "Resonance",
                                     "Volume", "Panning", "LFO 1 Speed", "Mod 1 Amount" };
static const char *const L_DST[] = { "d.00", "d.01", "d.02", "d.03", "d.04", "d.05", "d.06", "d.07", "d.08", "d.09",
                                     "d.10", "d.11", "d.12", "d.13", "d.14", "d.15" };
static const char *const N_PM[] = { "Normal", "Fingered" }, *const L_PM[] = { "nor", "FIn" };
static const char *const N_AA[] = { "Off", "On", "Hold" }, *const L_AA[] = { "oFF", "on", "HLd" };
static const char *const N_CLK[] = { "1/1", "1/1 dotted", "1/1 triplet", "1/2", "1/2 dotted", "1/2 triplet", "1/4",
                                     "1/4 dotted", "1/4 triplet", "1/8", "1/8 dotted", "1/8 triplet", "1/16", "1/16 dotted",
                                     "1/16 triplet", "1/32", "1/32 dotted", "1/32 triplet", "Rhythm 1", "Rhythm 2",
                                     "Rhythm 3", "Rhythm 4", "Rhythm 5", "Rhythm 6", "Rhythm 7", "Rhythm 8", "Rhythm 9",
                                     "Rhythm 10", "Rhythm 11", "Rhythm 12", "Rhythm 13", "Rhythm 14", "Rhythm 15", "Rhythm 16" };
static const char *const L_CLK[] = { "1", "1.", "1t", "2", "2.", "2t", "4", "4.", "4t", "8", "8.", "8t", "16", "16.", "16t",
                                     "32", "32.", "32t", "r 1", "r 2", "r 3", "r 4", "r 5", "r 6", "r 7", "r 8", "r 9", "r10",
                                     "r11", "r12", "r13", "r14", "r15", "r16" };
static const char *const N_AM[] = { "Up", "Down", "Alternate", "Random", "Assign Up", "Assign Down", "Assign Alternate" };
static const char *const L_AM[] = { "uP", "dn", "ALt", "rnd", "A.uP", "A.dn", "A.AL" };
static const char *const N_VO[] = { "Mono", "Para" }, *const L_VO[] = { "Mon", "PAr" };
static const char *const N_Q[] = { "Eco 1x", "High 2x", "Ultra 4x", "Max 8x", "Render 8x" };
static const char *const L_Q[] = { "1", "2", "4", "8", "r8" };

#define I(n, lo, hi, d) { n, PK_INT, lo, hi, d, 0, 0 }
#define C(n, c, l, d) { n, PK_CHOICE, 0, NC(c), d, c, l }

#define UNIT(u)                                                                                                \
    [MUP(u - 1, MU_SRC)] = C("MOD " #u " SOURCE", N_SRC, L_SRC, MS_OFF),                                         \
    [MUP(u - 1, MU_AMT)] = I("MOD " #u " AMOUNT", -64, 63, 0),                                                   \
    [MUP(u - 1, MU_DEST)] = C("MOD " #u " DESTINATION", N_DST, L_DST, MD_PITCH)

const sz_param_t SZ_PARAMS[SZ_NPARAM] = {
    [P_O1_SEMI] = I("OSC 1 SEMITONE", -48, 48, 0),
    [P_O1_TUNE] = I("OSC 1 TUNE", -32, 31, 0),
    [P_O1_SHAPE] = C("OSC 1 SHAPE", N_SH3, L_SH3, SH_SAW),
    [P_O1_PW] = I("OSC 1 PULSEWIDTH", 0, 127, 127),
    [P_O2_SEMI] = I("OSC 2 SEMITONE", -48, 48, 0),
    [P_O2_TUNE] = I("OSC 2 TUNE", -32, 31, 0),
    [P_O2_SHAPE] = C("OSC 2 SHAPE", N_SH4, L_SH4, SH_SAW),
    [P_O2_PW] = I("OSC 2 PULSEWIDTH", 0, 127, 127),
    [P_O2_SYNC] = C("OSC 2 SYNC", N_ONOFF, L_ONOFF, 0),
    [P_O2_KEY] = C("OSC 2 KEYTRACK", N_ONOFF, L_ONOFF, 1),
    [P_O3_SEMI] = I("OSC 3 SEMITONE", -48, 48, 0),
    [P_O3_TUNE] = I("OSC 3 TUNE", -32, 31, 0),
    [P_O3_SHAPE] = C("OSC 3 SHAPE", N_SH3, L_SH3, SH_SAW),
    [P_L1_SPEED] = I("LFO 1 SPEED", 0, 127, 64),
    [P_L1_SHAPE] = C("LFO 1 SHAPE", N_L1, L_L1, L1_TRI),
    [P_L2_SPEED] = I("LFO 2 SPEED", 0, 127, 50),
    [P_L2_DELAY] = I("LFO 2 DELAY", 0, 127, 0),
    [P_MX_O1] = I("MIX OSC 1", 0, 127, 40),
    [P_MX_O2] = I("MIX OSC 2", 0, 127, 0),
    [P_MX_O3] = I("MIX OSC 3", 0, 127, 0),
    [P_MX_NOISE] = I("MIX NOISE", 0, 127, 0),
    [P_E1_A] = I("ENV 1 ATTACK", 0, 127, 0),
    [P_E1_D] = I("ENV 1 DECAY", 0, 127, 60),
    [P_E1_S] = I("ENV 1 SUSTAIN", 0, 127, 64),
    [P_E1_R] = I("ENV 1 RELEASE", 0, 127, 40),
    [P_E1_KEY] = I("ENV 1 KEYTRACK", -64, 63, 0),
    [P_E1_TRIG] = C("ENV 1 TRIGGER", N_TRIG, L_TRIG, TR_SINGLE1),
    [P_E2_A] = I("ENV 2 ATTACK", 0, 127, 0),
    [P_E2_D] = I("ENV 2 DECAY", 0, 127, 60),
    [P_E2_S] = I("ENV 2 SUSTAIN", 0, 127, 127),
    [P_E2_R] = I("ENV 2 RELEASE", 0, 127, 30),
    [P_E2_KEY] = I("ENV 2 KEYTRACK", -64, 63, 0),
    [P_E2_TRIG] = C("ENV 2 TRIGGER", N_TRIG, L_TRIG, TR_SINGLE1),
    [P_PM_AMT] = I("PITCH MOD", -64, 63, 0),
    [P_PM_SRC] = C("PITCH MOD SOURCE", N_SRC, L_SRC, MS_LFO1_MW),
    [P_PORTA] = I("PORTAMENTO", 0, 127, 0),
    [P_PORTA_MODE] = C("PORTAMENTO MODE", N_PM, L_PM, PM_NORMAL),
    UNIT(1), UNIT(2), UNIT(3), UNIT(4),
    [P_AR_ACTIVE] = C("ARP ACTIVE", N_AA, L_AA, AA_OFF),
    [P_AR_RANGE] = I("ARP RANGE", 1, 10, 1),
    [P_AR_TEMPO] = I("ARP TEMPO", SZ_TEMPO_MID, 300, 120),
    [P_AR_CLOCK] = C("ARP CLOCK", N_CLK, L_CLK, 12),
    [P_AR_MODE] = C("ARP MODE", N_AM, L_AM, AM_UP),
    [P_BEND] = I("PITCHBEND SCALE", 0, 24, 2),
    [P_MASTER] = I("MASTERTUNE", 430, 450, 440),
    [P_CTRLX] = I("CONTROL X", 1, 127, 4),
    [P_VOICES] = C("VOICES", N_VO, L_VO, VO_MONO),
    [P_QUALITY] = C("QUALITY", N_Q, L_Q, Q_HIGH),
    [P_CUTOFF] = I("CUTOFF", 0, 127, 127),
    [P_F_KEY] = I("FILTER KEYTRACK", -64, 63, 16),
    [P_F_ENV] = I("ENV 1 SENS", -64, 63, 0),
    [P_F_VEL] = I("FILTER VELO SENS", -64, 63, 0),
    [P_F_MOD] = I("CUTOFF MOD", -64, 63, 0),
    [P_F_MODSRC] = C("CUTOFF MOD SOURCE", N_SRC, L_SRC, MS_LFO1),
    [P_RES] = I("RESONANCE", 0, 127, 0),
    [P_VOLUME] = I("VOLUME", 0, 127, 100),
    [P_A_VEL] = I("VCA VELO SENS", -64, 63, 0),
    [P_PAN] = I("PANNING", -64, 63, 0),
};
