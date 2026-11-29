/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* The parameters' functions (the tables: params_data.c). */
#include "schultz.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

const sz_param_t *sz_param_info(int p)
{
    if (p < 0 || p >= SZ_NPARAM) return 0;
    return &SZ_PARAMS[p];
}
float sz_param_min(int p) { const sz_param_t *i = sz_param_info(p); return i ? (float)i->min : 0.0f; }
float sz_param_max(int p) { const sz_param_t *i = sz_param_info(p); return i ? (float)i->max : 1.0f; }

static int clampi(const sz_param_t *d, float v)
{
    int k = (int)lroundf(v);
    return k < d->min ? d->min : k > d->max ? d->max : k;
}

void sz_value_text(int p, float v, char *out, int len)
{
    const sz_param_t *d = sz_param_info(p);
    if (!d) { snprintf(out, (size_t)len, "?"); return; }
    int k = clampi(d, v);
    if (d->kind == PK_CHOICE) { snprintf(out, (size_t)len, "%s", d->choice[k]); return; }
    switch (p) {
    case P_O1_SEMI: case P_O2_SEMI: case P_O3_SEMI: snprintf(out, (size_t)len, "%+d semitones", k); return;
    case P_BEND: snprintf(out, (size_t)len, "%d semitones", k); return;
    case P_MASTER: snprintf(out, (size_t)len, "%d Hz", k); return;
    case P_CTRLX: snprintf(out, (size_t)len, "CC %d", k); return;
    case P_AR_TEMPO: if (k <= SZ_TEMPO_MID) snprintf(out, (size_t)len, "Mid (host)"); else snprintf(out, (size_t)len, "%d BPM", k); return;
    case P_AR_RANGE: snprintf(out, (size_t)len, "%d octave%s", k, k > 1 ? "s" : ""); return;
    case P_L2_DELAY: case P_PORTA: if (k == 0) { snprintf(out, (size_t)len, "Off"); return; } break;
    case P_PAN: if (k == 0) snprintf(out, (size_t)len, "Center"); else snprintf(out, (size_t)len, "%c%d", k < 0 ? 'L' : 'R', k < 0 ? -k : k); return;
    default: break;
    }
    if (d->min < 0) snprintf(out, (size_t)len, "%+d", k);
    else snprintf(out, (size_t)len, "%d", k);
}

void sz_value_led(int p, float v, char *out, int len)
{
    const sz_param_t *d = sz_param_info(p);
    if (!d) { snprintf(out, (size_t)len, "---"); return; }
    int k = clampi(d, v);
    if (d->kind == PK_CHOICE) { snprintf(out, (size_t)len, "%s", d->led[k]); return; }
    switch (p) {
    case P_AR_TEMPO: if (k <= SZ_TEMPO_MID) { snprintf(out, (size_t)len, "MId"); return; } break;
    case P_L2_DELAY: case P_PORTA: if (k == 0) { snprintf(out, (size_t)len, "oFF"); return; } break;
    case P_PAN: if (k == 0) snprintf(out, (size_t)len, "0"); else snprintf(out, (size_t)len, "%c%d", k < 0 ? 'L' : 'r', k < 0 ? -k : k); return;
    default: break;
    }
    snprintf(out, (size_t)len, "%d", k);
}
