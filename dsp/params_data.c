/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* The parameters: names, kinds and defaults (the INIT sound: OSC 1 saw at 8', the filter open, the amp env an organ
 * gate), and their short names. Tables only; the functions are in params.c. */
#include "schultz.h"

static const char *const C_OCT[] = { "32'", "16'", "8'", "4'", "2'" };
static const char *const C_FT[] = { "LP 24", "LP 12", "BP", "HP" };
static const char *const C_TRIG[] = { "SINGLE", "MULTI" };
static const char *const C_LS[] = { "TRI", "SQR", "SAW", "RAMP", "S+H", "S+G" };
static const char *const C_MS[] = { "LFO 1", "LFO 2", "FILTER ENV", "AMP ENV", "VELOCITY", "KEY", "MOD WHEEL",
                                    "AFTERTOUCH", "PITCH BEND", "RANDOM" };
static const char *const C_MD[] = { "PITCH", "OSC 1 PITCH", "OSC 2 PITCH", "OSC 3 PITCH", "PW", "SHAPE", "CUTOFF",
                                    "RESONANCE", "OSC 1 LEVEL", "OSC 2 LEVEL", "OSC 3 LEVEL", "NOISE LEVEL",
                                    "RING LEVEL", "DRIVE", "LFO 1 RATE", "LFO 2 RATE", "AMP", "FILTER ENV" };
static const char *const C_GL[] = { "OFF", "ON", "LEGATO" };
static const char *const C_VM[] = { "MONO", "PARA" };
static const char *const C_PRI[] = { "LAST", "LOW", "HIGH" };
static const char *const C_BEND[] = { "0", "1", "2", "3", "4", "5", "7", "12" };
static const char *const C_AM[] = { "UP", "DOWN", "ALT", "RANDOM", "ORDER" };
static const char *const C_AO[] = { "1", "2", "3", "4" };
static const char *const C_DIV[] = { "1", "1/2", "1/2T", "1/4.", "1/4", "1/4T", "1/8.", "1/8", "1/8T", "1/16.", "1/16",
                                     "1/16T", "1/32" };
static const char *const C_RVT[] = { "PLATE", "CATHEDRAL" };
static const char *const C_Q[] = { "ECO 1X", "HIGH 2X", "ULTRA 4X", "MAX 8X", "RENDER 8X" };

#define K(n, d) { n, PK_KNOB, 0, d, 0 }
#define B(n, d) { n, PK_BIPOLAR, 0, d, 0 }
#define S(n, d) { n, PK_SWITCH, 2, d, 0 }
#define C(n, c, d) { n, PK_CHOICE, sizeof c / sizeof c[0], d, c }

#define SLOT(i, src, dst)                                                                                      \
    [MXP(i - 1, MX_SRC)] = C("MOD " #i " SOURCE", C_MS, src),                                                    \
    [MXP(i - 1, MX_DEST)] = C("MOD " #i " DEST", C_MD, dst),                                                     \
    [MXP(i - 1, MX_AMT)] = B("MOD " #i " AMOUNT", 0.5f)

const sz_param_t SZ_PARAMS[SZ_NPARAM] = {
    [P_O1_OCT] = C("OSC 1 OCTAVE", C_OCT, OCT_8),
    [P_O1_SEMI] = B("OSC 1 SEMI", 0.5f),
    [P_O1_SHAPE] = K("OSC 1 SHAPE", 0.5f),
    [P_O1_PW] = K("OSC 1 PW", 0.0f),
    [P_O2_OCT] = C("OSC 2 OCTAVE", C_OCT, OCT_8),
    [P_O2_SEMI] = B("OSC 2 SEMI", 0.5f),
    [P_O2_DETUNE] = B("OSC 2 DETUNE", 0.5f),
    [P_O2_SHAPE] = K("OSC 2 SHAPE", 0.5f),
    [P_O2_PW] = K("OSC 2 PW", 0.0f),
    [P_O2_SYNC] = S("OSC 2 SYNC", 0),
    [P_O3_OCT] = C("OSC 3 OCTAVE", C_OCT, OCT_16),
    [P_O3_SEMI] = B("OSC 3 SEMI", 0.5f),
    [P_O3_DETUNE] = B("OSC 3 DETUNE", 0.5f),
    [P_O3_SHAPE] = K("OSC 3 SHAPE", 1.0f),
    [P_O3_PW] = K("OSC 3 PW", 0.0f),
    [P_LV_O1] = K("MIXER OSC 1", 0.7f),
    [P_LV_O2] = K("MIXER OSC 2", 0.0f),
    [P_LV_O3] = K("MIXER OSC 3", 0.0f),
    [P_LV_NOISE] = K("MIXER NOISE", 0.0f),
    [P_LV_RING] = K("MIXER RING", 0.0f),
    [P_DRIVE] = K("DRIVE", 0.0f),
    [P_CUTOFF] = K("FILTER CUTOFF", 1.0f),
    [P_RES] = K("FILTER RESONANCE", 0.0f),
    [P_FTYPE] = C("FILTER TYPE", C_FT, FT_LP24),
    [P_F_ENV] = B("FILTER ENV AMOUNT", 0.5f),
    [P_F_KEY] = K("FILTER KEYTRACK", 0.5f),
    [P_F_VEL] = K("FILTER VELOCITY", 0.0f),
    [P_F_LFO] = B("FILTER LFO 1", 0.5f),
    [P_FE_A] = K("FILTER ENV ATTACK", 0.0f),
    [P_FE_D] = K("FILTER ENV DECAY", 0.45f),
    [P_FE_S] = K("FILTER ENV SUSTAIN", 0.5f),
    [P_FE_R] = K("FILTER ENV RELEASE", 0.35f),
    [P_AE_A] = K("AMP ENV ATTACK", 0.0f),
    [P_AE_D] = K("AMP ENV DECAY", 0.45f),
    [P_AE_S] = K("AMP ENV SUSTAIN", 1.0f),
    [P_AE_R] = K("AMP ENV RELEASE", 0.25f),
    [P_A_VEL] = K("AMP VELOCITY", 0.3f),
    [P_TRIG] = C("ENV TRIGGER", C_TRIG, TR_SINGLE),
    [P_L1_RATE] = K("LFO 1 RATE", 0.5f),
    [P_L1_SHAPE] = C("LFO 1 SHAPE", C_LS, LS_TRI),
    [P_L1_SYNC] = S("LFO 1 SYNC", 0),
    [P_L1_DELAY] = K("LFO 1 DELAY", 0.0f),
    [P_L1_KEY] = S("LFO 1 KEY SYNC", 0),
    [P_L1_PITCH] = K("LFO 1 PITCH", 0.0f),
    [P_L1_PW] = K("LFO 1 PW", 0.0f),
    [P_L2_RATE] = K("LFO 2 RATE", 0.35f),
    [P_L2_SHAPE] = C("LFO 2 SHAPE", C_LS, LS_TRI),
    [P_MW_DEPTH] = K("MOD WHEEL VIBRATO", 0.3f),
    SLOT(1, MS_MW, MD_CUTOFF),
    SLOT(2, MS_LFO2, MD_PW),
    SLOT(3, MS_VEL, MD_DRIVE),
    [P_GL_TIME] = K("GLIDE TIME", 0.3f),
    [P_GL_MODE] = C("GLIDE MODE", C_GL, GL_OFF),
    [P_VMODE] = C("VOICE MODE", C_VM, VM_MONO),
    [P_PRIORITY] = C("KEY PRIORITY", C_PRI, PRI_LAST),
    [P_BEND] = C("BEND RANGE", C_BEND, 2),
    [P_AR_ON] = S("ARP ON", 0),
    [P_AR_MODE] = C("ARP MODE", C_AM, AM_UP),
    [P_AR_OCT] = C("ARP OCTAVES", C_AO, 0),
    [P_AR_DIV] = C("ARP CLOCK", C_DIV, DV_16),
    [P_AR_RATE] = K("ARP TEMPO", 0.42f),
    [P_AR_SYNC] = S("ARP SYNC", 1),
    [P_AR_GATE] = K("ARP GATE", 0.5f),
    [P_AR_LATCH] = S("ARP LATCH", 0),
    [P_AR_SWING] = K("ARP SWING", 0.5f),
    [P_VOLUME] = K("VOLUME", 0.7f),
    [P_TUNE] = B("MASTER TUNE", 0.5f),
    [P_QUALITY] = C("QUALITY", C_Q, Q_HIGH),
    [P_RV_ON] = S("SPACE ON", 0),
    [P_RV_TYPE] = C("SPACE TYPE", C_RVT, RV_PLATE),
    [P_RV_DECAY] = K("SPACE DECAY", 0.5f),
    [P_RV_MOD] = K("SPACE MODULATE", 0.35f),
    [P_RV_TONE] = K("SPACE TONE", 0.55f),
    [P_RV_MIX] = K("SPACE MIX", 0.25f),
};

#define SS(i) [MXP(i - 1, MX_SRC)] = "Mod" #i " Src", [MXP(i - 1, MX_DEST)] = "Mod" #i " Dst", [MXP(i - 1, MX_AMT)] = "Mod" #i " Amt"
const char *const SZ_SHORT[SZ_NPARAM] = {
    [P_O1_OCT] = "Osc1 Oct", [P_O1_SEMI] = "Osc1 Semi", [P_O1_SHAPE] = "Osc1 Shape", [P_O1_PW] = "Osc1 PW",
    [P_O2_OCT] = "Osc2 Oct", [P_O2_SEMI] = "Osc2 Semi", [P_O2_DETUNE] = "Osc2 Detune", [P_O2_SHAPE] = "Osc2 Shape",
    [P_O2_PW] = "Osc2 PW", [P_O2_SYNC] = "Osc2 Sync",
    [P_O3_OCT] = "Osc3 Oct", [P_O3_SEMI] = "Osc3 Semi", [P_O3_DETUNE] = "Osc3 Detune", [P_O3_SHAPE] = "Osc3 Shape",
    [P_O3_PW] = "Osc3 PW",
    [P_LV_O1] = "Mix Osc1", [P_LV_O2] = "Mix Osc2", [P_LV_O3] = "Mix Osc3", [P_LV_NOISE] = "Mix Noise",
    [P_LV_RING] = "Mix Ring", [P_DRIVE] = "Drive",
    [P_CUTOFF] = "Cutoff", [P_RES] = "Resonance", [P_FTYPE] = "Flt Type", [P_F_ENV] = "Flt Env", [P_F_KEY] = "Flt Key",
    [P_F_VEL] = "Flt Velo", [P_F_LFO] = "Flt LFO",
    [P_FE_A] = "FEnv Att", [P_FE_D] = "FEnv Dec", [P_FE_S] = "FEnv Sus", [P_FE_R] = "FEnv Rel",
    [P_AE_A] = "AEnv Att", [P_AE_D] = "AEnv Dec", [P_AE_S] = "AEnv Sus", [P_AE_R] = "AEnv Rel", [P_A_VEL] = "Amp Velo",
    [P_TRIG] = "Trigger",
    [P_L1_RATE] = "LFO1 Rate", [P_L1_SHAPE] = "LFO1 Shape", [P_L1_SYNC] = "LFO1 Sync", [P_L1_DELAY] = "LFO1 Delay",
    [P_L1_KEY] = "LFO1 KeySync", [P_L1_PITCH] = "LFO1 Pitch", [P_L1_PW] = "LFO1 PW",
    [P_L2_RATE] = "LFO2 Rate", [P_L2_SHAPE] = "LFO2 Shape", [P_MW_DEPTH] = "MW Vibrato",
    SS(1), SS(2), SS(3),
    [P_GL_TIME] = "Glide", [P_GL_MODE] = "Glide Mode", [P_VMODE] = "Voice Mode", [P_PRIORITY] = "Priority",
    [P_BEND] = "Bend Range",
    [P_AR_ON] = "Arp On", [P_AR_MODE] = "Arp Mode", [P_AR_OCT] = "Arp Oct", [P_AR_DIV] = "Arp Clock",
    [P_AR_RATE] = "Arp Tempo", [P_AR_SYNC] = "Arp Sync", [P_AR_GATE] = "Arp Gate", [P_AR_LATCH] = "Latch",
    [P_AR_SWING] = "Swing",
    [P_VOLUME] = "Volume", [P_TUNE] = "Tune", [P_QUALITY] = "Quality",
    [P_RV_ON] = "Space On", [P_RV_TYPE] = "Space Type", [P_RV_DECAY] = "Space Decay", [P_RV_MOD] = "Space Mod",
    [P_RV_TONE] = "Space Tone", [P_RV_MIX] = "Space Mix",
};
