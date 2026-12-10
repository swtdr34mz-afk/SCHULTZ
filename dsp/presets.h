/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
#pragma once
#include "schultz.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct { int p; float v; } sz_set_t;            /* a parameter and its value; p -1 ends a list */
typedef struct { const char *name, *category; const sz_set_t *set; } sz_preset_t;
extern const sz_preset_t SZ_PRESETS[];
extern const int SZ_NPRESETS;                 /* INIT PATCH + three SIGNATURE sounds */
extern const sz_preset_t SZ_LEGACY[];                /* the old bank (Legacy folder, MPC, tests) */
extern const int SZ_NLEGACY;
void sz_legacy_values(int i, float *out);
void sz_preset_values(int i, float *out);               /* every parameter's value in factory sound i (SZ_NPARAM) */

#ifdef __cplusplus
}
#endif
