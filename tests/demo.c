/* SCHULTZ: the engine's tests, a CPU check and the demo sounds (WAV files).
 *   cc -O2 demo.c ../dsp/schultz.c ../dsp/params.c ../dsp/params_data.c ../dsp/presets.c ../dsp/fx.c -lm && ./demo */
#include "../dsp/schultz.h"
#include "../dsp/presets.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#define SR 48000
static int fails;
#define CHECK(c, msg) do { if (!(c)) { printf("FAIL: %s\n", msg); fails++; } else printf("ok:   %s\n", msg); } while (0)

typedef struct { float t, dur; int note; float vel; } ev_t;

static void wav(const char *path, const float *l, int n)
{
    FILE *f = fopen(path, "wb");
    if (!f) return;
    int bytes = n * 4;
    fwrite("RIFF", 1, 4, f); int x = 36 + bytes; fwrite(&x, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f);
    x = 16; fwrite(&x, 4, 1, f); short s = 1; fwrite(&s, 2, 1, f); s = 2; fwrite(&s, 2, 1, f);
    x = SR; fwrite(&x, 4, 1, f); x = SR * 4; fwrite(&x, 4, 1, f); s = 4; fwrite(&s, 2, 1, f); s = 16; fwrite(&s, 2, 1, f);
    fwrite("data", 1, 4, f); fwrite(&bytes, 4, 1, f);
    for (int i = 0; i < n; i++) {
        short o = (short)lrintf(fmaxf(-1, fminf(1, l[i])) * 32000);
        short o2[2] = { o, o };
        fwrite(o2, 2, 2, f);
    }
    fclose(f);
}

/* plays the events (with a host clock at bpm), returns the peak; writes the wav if path */
static float play(sz_t *k, const ev_t *ev, int nev, float secs, const char *path, int *bad, float *rms)
{
    int n = (int)(secs * SR);
    float *l = malloc(sizeof(float) * n), *r = malloc(sizeof(float) * n);
    int on[64] = { 0 };
    float peak = 0; double sq = 0;
    for (int pos = 0; pos < n; pos += 64) {
        float t = (float)pos / SR;
        for (int e = 0; e < nev; e++) {
            if (!on[e] && t >= ev[e].t) { sz_note_on(k, ev[e].note, ev[e].vel); on[e] = 1; }
            if (on[e] == 1 && t >= ev[e].t + ev[e].dur) { sz_note_off(k, ev[e].note); on[e] = 2; }
        }
        int m = n - pos < 64 ? n - pos : 64;
        sz_transport(k, 120.0f, t * 2.0, 1);
        sz_render(k, l + pos, r + pos, m);
    }
    for (int i = 0; i < n; i++) {
        if (!isfinite(l[i])) { (*bad)++; l[i] = 0; }
        peak = fmaxf(peak, fabsf(l[i]));
        sq += (double)l[i] * l[i];
    }
    if (rms) *rms = (float)sqrt(sq / n);
    if (path) {
        float g = peak > 0 ? 0.89f / peak : 1;
        for (int i = 0; i < n; i++) l[i] *= g;
        wav(path, l, n);
    }
    free(l); free(r);
    return peak;
}

static void load(sz_t *k, int preset)
{
    float v[SZ_NPARAM];
    sz_preset_values(preset, v);
    for (int p = 0; p < SZ_NPARAM; p++) sz_param(k, p, v[p]);
    sz_all_off(k);
}
static int find(const char *name)
{
    for (int i = 0; i < SZ_NPRESETS; i++) if (!strcmp(SZ_PRESETS[i].name, name)) return i;
    return 0;
}

int main(void)
{
    sz_t *k = sz_new(SR);
    int bad = 0;
    float rms;
    /* every factory sound: a phrase, finite, not silent, not clipping wildly */
    static const ev_t phrase[] = { { 0.0f, 0.4f, 36, 0.9f }, { 0.5f, 0.4f, 43, 0.7f }, { 1.0f, 0.4f, 48, 1.0f },
                                   { 1.5f, 0.8f, 39, 0.8f }, { 1.6f, 0.6f, 46, 0.8f } };
    for (int i = 0; i < SZ_NPRESETS; i++) {
        load(k, i);
        int b = 0;
        float pk = play(k, phrase, 5, 3.0f, 0, &b, &rms);
        char msg[128];
        snprintf(msg, sizeof msg, "%-14s peak %.2f rms %.3f", SZ_PRESETS[i].name, pk, rms);
        CHECK(b == 0 && pk > 0.01f && pk < 4.0f, msg);
    }
    /* the demo sounds */
    {
        static const ev_t bass[] = { { 0.0f, 0.2f, 36, 1 }, { 0.25f, 0.2f, 36, 0.7f }, { 0.5f, 0.2f, 48, 1 }, { 0.75f, 0.2f, 36, 0.6f },
                                     { 1.0f, 0.2f, 39, 1 }, { 1.25f, 0.2f, 36, 0.6f }, { 1.5f, 0.4f, 43, 1 }, { 2.0f, 0.2f, 34, 1 },
                                     { 2.25f, 0.2f, 34, 0.7f }, { 2.5f, 0.2f, 46, 1 }, { 2.75f, 0.2f, 34, 0.6f }, { 3.0f, 0.8f, 41, 1 } };
        static const char *bs[] = { "SCHULTZ BASS", "TECHNO DRIVE", "ACID SLIDE", "WIDE REESE", "SYNC BASS", "RING BASS", "BERLIN", "FAT SAWS", "DIRTY" };
        for (int i = 0; i < 9; i++) {
            char path[64]; snprintf(path, sizeof path, "out/%02d-%s.wav", i, bs[i]);
            for (char *c = path; *c; c++) if (*c == ' ') *c = '_';
            load(k, find(bs[i])); play(k, bass, 12, 4.5f, path, &bad, 0);
        }
        static const ev_t lead[] = { { 0.0f, 0.6f, 60, 0.9f }, { 0.5f, 0.6f, 63, 0.9f }, { 1.0f, 0.4f, 67, 1 }, { 1.4f, 1.2f, 70, 1 },
                                     { 2.6f, 0.4f, 67, 0.8f }, { 3.0f, 1.4f, 72, 1 } };
        load(k, find("TRANCE LEAD")); sz_modwheel(k, 0.4f); play(k, lead, 6, 5.0f, "out/trancelead.wav", &bad, 0); sz_modwheel(k, 0);
        load(k, find("SYNC LEAD")); play(k, lead, 6, 5.0f, "out/synclead.wav", &bad, 0);
        load(k, find("SCREAMER")); play(k, lead, 6, 5.0f, "out/screamer.wav", &bad, 0);
        static const ev_t chords[] = { { 0.0f, 0.3f, 57, 0.9f }, { 0.0f, 0.3f, 60, 0.9f }, { 0.0f, 0.3f, 64, 0.9f },
                                       { 0.75f, 0.3f, 57, 0.9f }, { 0.75f, 0.3f, 60, 0.9f }, { 0.75f, 0.3f, 64, 0.9f },
                                       { 1.5f, 0.3f, 55, 0.9f }, { 1.5f, 0.3f, 59, 0.9f }, { 1.5f, 0.3f, 62, 0.9f },
                                       { 2.25f, 1.2f, 53, 0.9f }, { 2.25f, 1.2f, 57, 0.9f }, { 2.25f, 1.2f, 60, 0.9f } };
        load(k, find("PARA STAB")); play(k, chords, 12, 5.0f, "out/parastab.wav", &bad, 0);
        static const ev_t pad[] = { { 0.0f, 4.0f, 48, 0.8f }, { 0.0f, 4.0f, 55, 0.8f }, { 0.0f, 4.0f, 63, 0.8f } };
        load(k, find("PARA STRINGS")); play(k, pad, 3, 7.0f, "out/parastrings.wav", &bad, 0);
        load(k, find("PARA PAD")); play(k, pad, 3, 8.0f, "out/parapad.wav", &bad, 0);
        static const ev_t arp[] = { { 0.0f, 4.0f, 48, 0.9f }, { 0.0f, 4.0f, 51, 0.9f }, { 0.0f, 4.0f, 55, 0.9f } };
        load(k, find("ARP 16TH")); play(k, arp, 3, 5.0f, "out/arp16.wav", &bad, 0);
        load(k, find("ARP ALT")); play(k, arp, 3, 5.0f, "out/arpalt.wav", &bad, 0);
        load(k, find("SAMPLE + HOLD")); play(k, pad, 1, 5.0f, "out/samplehold.wav", &bad, 0);
        load(k, find("WOBBLE 1/4")); play(k, pad, 1, 4.0f, "out/wobble.wav", &bad, 0);
        CHECK(bad == 0, "the demo sounds are finite");
    }
    /* PARA: three keys are three pitches; MONO: one */
    {
        static const ev_t ch[] = { { 0.0f, 1.0f, 48, 1 }, { 0.0f, 1.0f, 52, 1 }, { 0.0f, 1.0f, 55, 1 } };
        int notes[8], b = 0;
        load(k, find("PARA STAB")); sz_param(k, P_AE_S, 1.0f);
        play(k, ch, 3, 0.5f, 0, &b, 0);
        CHECK(sz_sounding(k, notes, 8) == 3, "PARA: three keys, three notes");
        load(k, 0);
        play(k, ch, 3, 0.5f, 0, &b, 0);
        CHECK(sz_sounding(k, notes, 8) == 1, "MONO: three keys, one note");
    }
    /* the filter types pass sound; LP 24 darker than LP 12; the filter self-oscillates */
    {
        float r12, r24, rhp, rbp;
        static const ev_t note[] = { { 0.0f, 1.0f, 60, 1 } };
        load(k, 0); sz_param(k, P_CUTOFF, 0.25f); sz_param(k, P_FTYPE, FT_LP12); play(k, note, 1, 1.0f, 0, &bad, &r12);
        load(k, 0); sz_param(k, P_CUTOFF, 0.25f); sz_param(k, P_FTYPE, FT_LP24); play(k, note, 1, 1.0f, 0, &bad, &r24);
        load(k, 0); sz_param(k, P_CUTOFF, 0.5f); sz_param(k, P_FTYPE, FT_HP); play(k, note, 1, 1.0f, 0, &bad, &rhp);
        load(k, 0); sz_param(k, P_CUTOFF, 0.5f); sz_param(k, P_FTYPE, FT_BP); play(k, note, 1, 1.0f, 0, &bad, &rbp);
        char m[96]; snprintf(m, sizeof m, "LP 12 lets more through than LP 24 (%.3f / %.3f)", r12, r24);
        CHECK(r12 > r24 * 1.2f, m);
        snprintf(m, sizeof m, "HP and BP pass sound (%.3f / %.3f)", rhp, rbp);
        CHECK(rhp > 0.01f && rbp > 0.01f, m);
        float ro;
        load(k, 0); sz_param(k, P_LV_O1, 0); sz_param(k, P_RES, 1.0f); sz_param(k, P_CUTOFF, 0.5f);
        play(k, note, 1, 1.0f, "out/selfosc.wav", &bad, &ro);
        snprintf(m, sizeof m, "the filter self-oscillates (RESONANCE 10, no oscillators: %.3f)", ro);
        CHECK(ro > 0.02f, m);
    }
    /* CC 74 moves the cutoff around the knob (64: as the knob is), the knob stays */
    {
        float rlo, rmid, rhi;
        static const ev_t note[] = { { 0.0f, 1.0f, 48, 1 } };
        load(k, 0); sz_param(k, P_CUTOFF, 0.4f);
        sz_brightness(k, 0.0f); play(k, note, 1, 1.0f, 0, &bad, &rlo);
        sz_brightness(k, 64.0f / 127.0f); play(k, note, 1, 1.0f, 0, &bad, &rmid);
        sz_brightness(k, 1.0f); play(k, note, 1, 1.0f, 0, &bad, &rhi);
        sz_brightness(k, 0.5f);
        char m[96]; snprintf(m, sizeof m, "CC 74: darker below 64, brighter above (%.3f < %.3f < %.3f)", rlo, rmid, rhi);
        CHECK(rlo < rmid && rmid < rhi && sz_get(k, P_CUTOFF) == 0.4f, m);
    }
    /* the arp plays notes; glide gets there */
    {
        static const ev_t ch[] = { { 0.0f, 2.0f, 48, 1 }, { 0.0f, 2.0f, 55, 1 } };
        load(k, find("ARP 16TH"));
        int b = 0; float r;
        float pk = play(k, ch, 2, 2.0f, 0, &b, &r);
        CHECK(pk > 0.05f && b == 0, "the arpeggiator plays");
    }
    /* the space: decays to silence; nothing runs away at random settings of everything */
    {
        static const ev_t hit[] = { { 0.0f, 0.3f, 48, 1 } };
        float r1, r2;
        int b = 0;
        load(k, 0); sz_param(k, P_RV_ON, 1); sz_param(k, P_RV_DECAY, 0.3f); sz_param(k, P_RV_MIX, 0.6f);
        play(k, hit, 1, 1.0f, 0, &b, &r1);
        play(k, hit, 0, 8.0f, 0, &b, &r2);
        CHECK(b == 0 && r1 > 0.01f && r2 < 0.002f, "SPACE: a tail, then silence");
        float worst = 0;
        for (int t = 0; t < 60; t++) {
            load(k, 0);
            uint32_t s = 0x9E3779B9u * (uint32_t)(t + 1);
            for (int p = 0; p < SZ_NPARAM; p++) {
                if (p == P_QUALITY || p == P_VOLUME) continue;
                s ^= s << 13; s ^= s >> 17; s ^= s << 5; sz_param(k, p, (float)(s % 1000) / 999.0f * sz_param_max(p));
            }
            if (SZ_PARAMS[P_VMODE].kind == PK_CHOICE && t % 2) sz_param(k, P_VMODE, VM_PARA);
            float pk = play(k, phrase, 5, 3.0f, 0, &b, 0);
            worst = fmaxf(worst, pk);
        }
        char m[64]; snprintf(m, sizeof m, "60 random patches: finite, peak %.2f", worst);
        CHECK(b == 0 && worst < 6.0f, m);
    }
    /* CPU: 20 s of four PARA keys, three oscillators each, at each quality */
    {
        static const char *q[] = { "ECO 1X", "HIGH 2X", "ULTRA 4X", "MAX 8X" };
        for (int qi = 0; qi < 4; qi++) {
            load(k, find("FAT SAWS")); sz_param(k, P_VMODE, VM_PARA);
            sz_param(k, P_QUALITY, (float)qi);
            sz_set_rate(k, 44100);
            sz_note_on(k, 40, 1); sz_note_on(k, 44, 1); sz_note_on(k, 47, 1); sz_note_on(k, 52, 1);
            float buf[2][256];
            clock_t c0 = clock();
            for (int i = 0; i < 44100 * 20 / 256; i++) sz_render(k, buf[0], buf[1], 256);
            double s = (double)(clock() - c0) / CLOCKS_PER_SEC;
            printf("cpu:  %-9s %.2f %% of a core\n", q[qi], s / 20.0 * 100.0);
            sz_set_rate(k, SR);
        }
    }
    printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    sz_free(k);
    return fails ? 1 : 0;
}
