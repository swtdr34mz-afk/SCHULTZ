/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* The hardware's program dump (SysEx), as its manual's appendix lists it: F0 3E 0B <device> <00 program | 01 bulk>
 * <program> then 69 bytes of sound (6..74), a checksum (the sum of 6..74, bit 7 cleared) and F7 - 77 bytes.
 * Real dumps differ from the appendix in one place: in a bulk dump (01) bytes 65 and 66 come swapped - the cutoff
 * mod amount first, then its source (seen in the same sounds dumped singly and in a bulk, OS 2.01). */
#include "schultz.h"

/* the dump's bytes 6..74, in order: the parameter and how its byte maps to it */
enum { RAW, OFF64, TUNE, RANGE1, TEMPO, CLOCK, SKIP };
static const struct { int p, how; } MAP[69] = {
    { P_O1_SEMI, OFF64 }, { P_O1_TUNE, TUNE }, { P_O1_SHAPE, RAW }, { P_O1_PW, RAW },
    { P_O2_SEMI, OFF64 }, { P_O2_TUNE, TUNE }, { P_O2_SHAPE, RAW }, { P_O2_PW, RAW }, { P_O2_KEY, RAW }, { P_O2_SYNC, RAW },
    { P_O3_SEMI, OFF64 }, { P_O3_TUNE, TUNE }, { P_O3_SHAPE, RAW },
    { P_MX_O1, RAW }, { P_MX_O2, RAW }, { P_MX_O3, RAW }, { P_MX_NOISE, RAW },
    { P_L1_SPEED, RAW }, { P_L1_SHAPE, RAW }, { P_L2_SPEED, RAW }, { P_L2_DELAY, RAW },
    { P_E1_A, RAW }, { P_E1_D, RAW }, { P_E1_S, RAW }, { P_E1_R, RAW }, { P_E1_KEY, OFF64 }, { P_E1_TRIG, RAW },
    { P_E2_A, RAW }, { P_E2_D, RAW }, { P_E2_S, RAW }, { P_E2_R, RAW }, { P_E2_KEY, OFF64 }, { P_E2_TRIG, RAW },
    { P_PM_AMT, OFF64 }, { P_PM_SRC, RAW }, { P_PORTA, RAW }, { P_PORTA_MODE, RAW }, { P_BEND, RAW },
    { MUP(0, MU_SRC), RAW }, { MUP(0, MU_AMT), OFF64 }, { MUP(0, MU_DEST), RAW },
    { MUP(1, MU_SRC), RAW }, { MUP(1, MU_AMT), OFF64 }, { MUP(1, MU_DEST), RAW },
    { MUP(2, MU_SRC), RAW }, { MUP(2, MU_AMT), OFF64 }, { MUP(2, MU_DEST), RAW },
    { MUP(3, MU_SRC), RAW }, { MUP(3, MU_AMT), OFF64 }, { MUP(3, MU_DEST), RAW },
    { P_AR_ACTIVE, RAW }, { P_AR_RANGE, RANGE1 }, { P_AR_CLOCK, CLOCK }, { P_AR_TEMPO, TEMPO }, { P_AR_MODE, RAW },
    { P_CUTOFF, RAW }, { P_F_KEY, OFF64 }, { P_F_ENV, OFF64 }, { P_F_VEL, OFF64 }, { P_F_MODSRC, RAW }, { P_F_MOD, OFF64 }, { P_RES, RAW },
    { P_VOLUME, RAW }, { P_A_VEL, OFF64 }, { P_PAN, OFF64 },
    { -1, SKIP }, { -1, SKIP }, { -1, SKIP }, { -1, SKIP },   /* (external level, CV 2 source / amount, reserved) */
};

/* the clock: the dump has 32 values - 16 note values (1/1 .. 1/32) and the rhythms r1..r16; SCHULTZ has two more
   note values (1/32 dotted, triplet) before the rhythms */
static int clamp(int v, int lo, int hi) { return v < lo ? lo : v > hi ? hi : v; }

int sz_sysex_decode(const unsigned char *m, int len, float *v)
{
    if (len < 77 || m[0] != 0xF0 || m[1] != 0x3E || m[2] != 0x0B || (m[4] != 0x00 && m[4] != 0x01) || m[76] != 0xF7) return -1;
    unsigned char d[69];
    for (int i = 0; i < 69; i++) d[i] = m[6 + i] & 0x7F;
    {   /* the cutoff mod: source and amount, in the order this dump has them (a source is 0..15, an amount mostly not) */
        int swap = m[4] == 0x01;
        if (d[59 + swap] > 15 && d[60 - swap] <= 15) swap = !swap;
        if (swap) { unsigned char t = d[59]; d[59] = d[60]; d[60] = t; }
    }
    for (int i = 0; i < 69; i++) {
        int b = d[i], p = MAP[i].p, x;
        switch (MAP[i].how) {
        case OFF64: x = b - 64; break;
        case TUNE: x = (b - 64) / 2 - ((b - 64) < 0 && ((b - 64) & 1) ? 1 : 0); break;   /* 0..127 -> -32..+31 */
        case RANGE1: x = b + 1; break;
        case TEMPO: x = b == 0 ? SZ_TEMPO_MID : 48 + (b - 1) * 2; break;
        case CLOCK: x = b < 16 ? b : b + 2; break;
        case SKIP: continue;
        default: x = b; break;
        }
        if (sz_param_info(p)->kind == PK_CHOICE && x > (int)sz_param_max(p) && p != P_PORTA_MODE) x = 0;   /* (unknown: the first) */
        v[p] = (float)clamp(x, (int)sz_param_min(p), (int)sz_param_max(p));
    }
    return m[5];
}

int sz_sysex_encode(const float *v, int program, unsigned char *m)
{
    m[0] = 0xF0; m[1] = 0x3E; m[2] = 0x0B; m[3] = 0x00; m[4] = 0x00; m[5] = (unsigned char)clamp(program, 0, 99);
    int sum = 0;
    for (int i = 0; i < 69; i++) {
        int p = MAP[i].p, x = p >= 0 ? (int)(v[p] < 0 ? v[p] - 0.5f : v[p] + 0.5f) : 0, b;
        switch (MAP[i].how) {
        case OFF64: b = x + 64; break;
        case TUNE: b = x * 2 + 64; break;
        case RANGE1: b = x - 1; break;
        case TEMPO: b = x <= SZ_TEMPO_MID ? 0 : 1 + (x - 48 + 1) / 2; break;
        case CLOCK: b = x < 16 ? x : x < 18 ? 15 : x - 2; break;
        case SKIP: b = 0; break;
        default: b = x; break;
        }
        m[6 + i] = (unsigned char)clamp(b, 0, 127);
        sum += m[6 + i];
    }
    m[75] = (unsigned char)(sum & 0x7F);
    m[76] = 0xF7;
    return 77;
}
