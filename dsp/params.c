/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* The parameters' functions (the tables: params_data.c) and the knobs' curves, shared with the engine. */
#include "schultz.h"
#include <math.h>
#include <stdio.h>

const sz_param_t *sz_param_info(int p)
{
    if (p < 0 || p >= SZ_NPARAM) return 0;
    return &SZ_PARAMS[p];
}

float sz_param_max(int p)
{
    const sz_param_t *i = sz_param_info(p);
    if (!i) return 1;
    return i->kind == PK_CHOICE ? (float)(i->count - 1) : 1.0f;
}

static void hz_text(float hz, char *out, int len)
{
    if (hz < 10.0f) snprintf(out, (size_t)len, "%.2f Hz", hz);
    else if (hz < 1000.0f) snprintf(out, (size_t)len, "%.0f Hz", hz);
    else snprintf(out, (size_t)len, "%.2f kHz", hz / 1000.0f);
}
static void time_text(float s, char *out, int len)
{
    if (s < 0.0095f) snprintf(out, (size_t)len, "%.1f ms", s * 1000.0f);
    else if (s < 1.0f) snprintf(out, (size_t)len, "%.0f ms", s * 1000.0f);
    else snprintf(out, (size_t)len, "%.2f s", s);
}

void sz_value_text(int i, float v, char *out, int len)
{
    const sz_param_t *d = sz_param_info(i);
    if (!d) { snprintf(out, (size_t)len, "?"); return; }
    if (d->kind == PK_CHOICE) {
        int k = (int)lroundf(v); k = k < 0 ? 0 : k >= d->count ? d->count - 1 : k;
        snprintf(out, (size_t)len, "%s", d->choice[k]);
        return;
    }
    if (d->kind == PK_SWITCH) { snprintf(out, (size_t)len, "%s", v > 0.5f ? "ON" : "OFF"); return; }
    switch (i) {
    case P_FE_A: case P_FE_D: case P_FE_R: case P_AE_A: case P_AE_D: case P_AE_R:
        time_text(0.001f * powf(10000.0f, v), out, len); return;
    case P_L1_DELAY: if (v < 0.001f) snprintf(out, (size_t)len, "0 ms"); else time_text(5.0f * v * v, out, len); return;
    case P_L1_RATE: case P_L2_RATE: hz_text(0.05f * powf(1000.0f, v), out, len); return;
    case P_CUTOFF: hz_text(20.0f * powf(1000.0f, v), out, len); return;
    case P_O1_SEMI: case P_O2_SEMI: case P_O3_SEMI: snprintf(out, (size_t)len, "%+d st", (int)lroundf((v - 0.5f) * 24.0f)); return;
    case P_O2_DETUNE: case P_O3_DETUNE: snprintf(out, (size_t)len, "%+.0f ct", (v - 0.5f) * 100.0f); return;
    case P_O1_SHAPE: case P_O2_SHAPE: case P_O3_SHAPE:
        snprintf(out, (size_t)len, "%s", v < 0.17f ? "TRI" : v < 0.34f ? "TRI/SAW" : v < 0.6f ? "SAW" : v < 0.83f ? "SAW/SQR" : "SQUARE");
        return;
    case P_O1_PW: case P_O2_PW: case P_O3_PW: snprintf(out, (size_t)len, "%.0f%%", 50.0f - 45.0f * v); return;
    case P_TUNE: snprintf(out, (size_t)len, "%+.0f ct", (v - 0.5f) * 200.0f); return;
    case P_GL_TIME: time_text(0.001f * powf(5000.0f, v), out, len); return;
    case P_AR_RATE: snprintf(out, (size_t)len, "%.0f BPM", 40.0f + 200.0f * v); return;
    case P_AR_GATE: case P_AR_SWING: case P_F_KEY: case P_F_VEL: case P_A_VEL: case P_L1_PW: case P_MW_DEPTH:
        snprintf(out, (size_t)len, "%.0f%%", v * 100.0f); return;
    case P_L1_PITCH: snprintf(out, (size_t)len, "%.2f st", v * v * 12.0f); return;
    case P_RV_DECAY: if (v > 0.985f) snprintf(out, (size_t)len, "HOLD"); else time_text(0.4f * powf(100.0f, v / 0.98f), out, len); return;
    case P_RV_TONE: hz_text(1200.0f * powf(15.0f, v), out, len); return;
    case P_LV_O1: case P_LV_O2: case P_LV_O3: case P_LV_NOISE: case P_LV_RING: case P_RES: case P_DRIVE: case P_VOLUME:
        snprintf(out, (size_t)len, "%.1f", v * 10.0f); return;
    default: break;
    }
    if (d->kind == PK_BIPOLAR) { snprintf(out, (size_t)len, "%+.0f", (v - 0.5f) * 200.0f); return; }
    snprintf(out, (size_t)len, "%.0f%%", v * 100.0f);
}

void sz_param_short(int p, char *out, int len)
{
    if (p < 0 || p >= SZ_NPARAM) { snprintf(out, (size_t)len, "?"); return; }
    snprintf(out, (size_t)len, "%s", SZ_SHORT[p]);
}
