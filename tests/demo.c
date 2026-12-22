/* SCHULTZ: the engine's tests, a CPU check and the demo sounds (WAV files).
 *   cc -O2 demo.c ../dsp/schultz.c ../dsp/params.c ../dsp/params_data.c ../dsp/presets.c ../dsp/sysex.c -lm && ./demo */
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
    sz_legacy_values(preset, v);
    for (int p = 0; p < SZ_NPARAM; p++) sz_param(k, p, v[p]);
    sz_all_off(k);
}
static int find(const char *name)
{
    for (int i = 0; i < SZ_NLEGACY; i++) if (!strcmp(SZ_LEGACY[i].name, name)) return i;
    return 0;
}

/* the filter's resonance is in tune: at full RESONANCE it sings where CUTOFF says, at every QUALITY */
static void test_filter_tune(void)
{
    static const int Q[4] = { Q_ECO, Q_HIGH, Q_ULTRA, Q_MAX }, C[4] = { 60, 84, 96, 108 };
    float worst = 0, lo = 9, hi = 0;
    enum { N = SR };
    float *l = malloc(sizeof(float) * N * 2), *r = malloc(sizeof(float) * N * 2);
    for (int q = 0; q < 4; q++) for (int c = 0; c < 4; c++) {
        sz_t *k = sz_new(SR);
        sz_param(k, P_QUALITY, Q[q]);
        sz_param(k, P_MX_O1, 0); sz_param(k, P_MX_O2, 0); sz_param(k, P_MX_O3, 0); sz_param(k, P_MX_NOISE, 1);
        sz_param(k, P_F_ENV, 0); sz_param(k, P_F_KEY, 0); sz_param(k, P_CUTOFF, C[c]); sz_param(k, P_RES, 127);
        sz_param(k, P_E2_A, 0); sz_param(k, P_E2_S, 127);
        sz_note_on(k, 60, 1);
        sz_render(k, l, r, N * 2);
        double first = -1, last = 0, sq = 0; int nz = 0;
        for (int i = N + 1; i < N * 2; i++) {      /* the rising zero crossings: the pitch */
            sq += (double)l[i] * l[i];
            if (l[i - 1] < 0 && l[i] >= 0) {
                last = i - (double)l[i] / (l[i] - l[i - 1]);
                if (first < 0) first = last; else nz++;
            }
        }
        double hz = nz ? nz * (double)SR / (last - first) : 1, want = 440.0 * pow(2.0, (C[c] + 3 - 69) / 12.0);
        float ct = (float)fabs(1200.0 * log2(hz / want)), rms = (float)sqrt(sq / N);
        worst = fmaxf(worst, ct); lo = fminf(lo, rms); hi = fmaxf(hi, rms);
        sz_free(k);
    }
    free(l); free(r);
    printf("  filter: at most %.0f cents off, level %.3f .. %.3f\n", worst, lo, hi);
    CHECK(worst < 35.0f, "full RESONANCE sings in tune with CUTOFF at every QUALITY");
    CHECK(hi < lo * 1.12f, "and equally loud");
}

int main(void)
{
    test_filter_tune();
    CHECK(SZ_NPRESETS == 4, "factory: INIT + 3 SIGNATURE");
    sz_t *k = sz_new(SR);
    int bad = 0;
    float rms;
    /* every factory sound: a phrase, finite, not silent, not clipping wildly */
    static const ev_t phrase[] = { { 0.0f, 0.4f, 36, 0.9f }, { 0.5f, 0.4f, 43, 0.7f }, { 1.0f, 0.4f, 48, 1.0f },
                                   { 1.5f, 0.8f, 39, 0.8f }, { 1.6f, 0.6f, 46, 0.8f } };
    for (int i = 0; i < SZ_NLEGACY; i++) {
        load(k, i);
        int b = 0;
        float pk = play(k, phrase, 5, 3.0f, 0, &b, &rms);
        char msg[128];
        snprintf(msg, sizeof msg, "%-14s peak %.2f rms %.3f", SZ_LEGACY[i].name, pk, rms);
        CHECK(b == 0 && pk > 0.01f && pk < 4.0f, msg);
    }
    /* the demo sounds */
    {
        static const ev_t bass[] = { { 0.0f, 0.2f, 36, 1 }, { 0.25f, 0.2f, 36, 0.7f }, { 0.5f, 0.2f, 48, 1 }, { 0.75f, 0.2f, 36, 0.6f },
                                     { 1.0f, 0.2f, 39, 1 }, { 1.25f, 0.2f, 36, 0.6f }, { 1.5f, 0.4f, 43, 1 }, { 2.0f, 0.2f, 34, 1 },
                                     { 2.25f, 0.2f, 34, 0.7f }, { 2.5f, 0.2f, 46, 1 }, { 2.75f, 0.2f, 34, 0.6f }, { 3.0f, 0.8f, 41, 1 } };
        static const char *bs[] = { "SCHULTZ BASS", "DRIVE BASS", "ACID SLIDE", "SYNC BASS", "XMOD BASS", "FAT SAWS", "PLUCK" };
        for (int i = 0; i < 7; i++) {
            char path[64]; snprintf(path, sizeof path, "out/%02d-%s.wav", i, bs[i]);
            for (char *c = path; *c; c++) if (*c == ' ') *c = '_';
            load(k, find(bs[i])); play(k, bass, 12, 4.5f, path, &bad, 0);
        }
        static const ev_t lead[] = { { 0.0f, 0.6f, 60, 0.9f }, { 0.5f, 0.6f, 63, 0.9f }, { 1.0f, 0.4f, 67, 1 }, { 1.4f, 1.2f, 70, 1 },
                                     { 2.6f, 0.4f, 67, 0.8f }, { 3.0f, 1.4f, 72, 1 } };
        load(k, find("SOLO LEAD")); play(k, lead, 6, 5.0f, "out/sololead.wav", &bad, 0);
        load(k, find("SYNC LEAD")); sz_cc(k, 1, 0.4f); play(k, lead, 6, 5.0f, "out/synclead.wav", &bad, 0); sz_cc(k, 1, 0);
        load(k, find("SCREAMER")); play(k, lead, 6, 5.0f, "out/screamer.wav", &bad, 0);
        static const ev_t chords[] = { { 0.0f, 0.3f, 57, 0.9f }, { 0.0f, 0.3f, 60, 0.9f }, { 0.0f, 0.3f, 64, 0.9f },
                                       { 0.75f, 0.3f, 57, 0.9f }, { 0.75f, 0.3f, 60, 0.9f }, { 0.75f, 0.3f, 64, 0.9f },
                                       { 1.5f, 0.3f, 55, 0.9f }, { 1.5f, 0.3f, 59, 0.9f }, { 1.5f, 0.3f, 62, 0.9f },
                                       { 2.25f, 1.2f, 53, 0.9f }, { 2.25f, 1.2f, 57, 0.9f }, { 2.25f, 1.2f, 60, 0.9f } };
        load(k, find("PARA STAB")); play(k, chords, 12, 5.0f, "out/parastab.wav", &bad, 0);
        static const ev_t pad[] = { { 0.0f, 4.0f, 48, 0.8f }, { 0.0f, 4.0f, 55, 0.8f }, { 0.0f, 4.0f, 63, 0.8f } };
        load(k, find("PARA STRINGS")); play(k, pad, 3, 7.0f, "out/parastrings.wav", &bad, 0);
        static const ev_t arp[] = { { 0.0f, 4.0f, 48, 0.9f }, { 0.0f, 4.0f, 51, 0.9f }, { 0.0f, 4.0f, 55, 0.9f } };
        load(k, find("ARP 16TH")); play(k, arp, 3, 5.0f, "out/arp16.wav", &bad, 0);
        load(k, find("ARP RHYTHM")); play(k, arp, 3, 5.0f, "out/arprhythm.wav", &bad, 0);
        load(k, find("ARP SHUFFLE")); play(k, arp, 3, 5.0f, "out/arpshuffle.wav", &bad, 0);
        load(k, find("SAMPLE + HOLD")); play(k, pad, 1, 5.0f, "out/samplehold.wav", &bad, 0);
        load(k, find("WOBBLE")); play(k, pad, 1, 4.0f, "out/wobble.wav", &bad, 0);
        CHECK(bad == 0, "the demo sounds are finite");
    }
    /* PARA: three keys are three pitches; MONO: one */
    {
        static const ev_t ch[] = { { 0.0f, 1.0f, 48, 1 }, { 0.0f, 1.0f, 52, 1 }, { 0.0f, 1.0f, 55, 1 } };
        int notes[8], b = 0;
        load(k, find("PARA STAB")); sz_param(k, P_E2_S, 127);
        play(k, ch, 3, 0.5f, 0, &b, 0);
        CHECK(sz_sounding(k, notes, 8) == 3, "PARA: three keys, three notes");
        load(k, 0);
        play(k, ch, 3, 0.5f, 0, &b, 0);
        CHECK(sz_sounding(k, notes, 8) == 1, "MONO: three keys, one note");
    }
    /* the filter closes; it self-oscillates; the mixer overdrives */
    {
        float ropen, rclosed, ro, rclean, rdriven;
        static const ev_t note[] = { { 0.0f, 1.0f, 48, 1 } };
        load(k, 0); play(k, note, 1, 1.0f, 0, &bad, &ropen);
        load(k, 0); sz_param(k, P_CUTOFF, 20); play(k, note, 1, 1.0f, 0, &bad, &rclosed);
        char m[128]; snprintf(m, sizeof m, "CUTOFF 20 darker than 127 (%.3f < %.3f)", rclosed, ropen);
        CHECK(rclosed < ropen * 0.6f, m);
        load(k, 0); sz_param(k, P_MX_O1, 0); sz_param(k, P_RES, 127); sz_param(k, P_CUTOFF, 60);
        play(k, note, 1, 1.0f, "out/selfosc.wav", &bad, &ro);
        snprintf(m, sizeof m, "the filter self-oscillates (RESONANCE 127, no oscillators: %.3f)", ro);
        CHECK(ro > 0.02f, m);
        load(k, 0); sz_param(k, P_MX_O1, 20); play(k, note, 1, 1.0f, 0, &bad, &rclean);
        load(k, 0); sz_param(k, P_MX_O1, 120); play(k, note, 1, 1.0f, 0, &bad, &rdriven);
        snprintf(m, sizeof m, "the mixer saturates: level 120 is not 6x level 20 (%.3f / %.3f)", rdriven, rclean);
        CHECK(rdriven < rclean * 4.0f && rdriven > rclean, m);
    }
    /* CC 74 moves the cutoff around the knob (64: as the knob is), the knob stays */
    {
        float rlo, rmid, rhi;
        static const ev_t note[] = { { 0.0f, 1.0f, 48, 1 } };
        load(k, 0); sz_param(k, P_CUTOFF, 50);
        sz_brightness(k, 0.0f); play(k, note, 1, 1.0f, 0, &bad, &rlo);
        sz_brightness(k, 64.0f / 127.0f); play(k, note, 1, 1.0f, 0, &bad, &rmid);
        sz_brightness(k, 1.0f); play(k, note, 1, 1.0f, 0, &bad, &rhi);
        sz_brightness(k, 0.5f);
        char m[96]; snprintf(m, sizeof m, "CC 74: darker below 64, brighter above (%.3f < %.3f < %.3f)", rlo, rmid, rhi);
        CHECK(rlo < rmid && rmid < rhi && sz_get(k, P_CUTOFF) == 50.0f, m);
    }
    /* the arp plays notes, with every clock and rhythm */
    {
        static const ev_t ch[] = { { 0.0f, 2.0f, 48, 1 }, { 0.0f, 2.0f, 55, 1 } };
        int ok = 1;
        for (int c = 0; c < SZ_NCLOCK; c++) {
            load(k, find("ARP 16TH")); sz_param(k, P_AR_CLOCK, (float)c);
            int b = 0;
            float pk = play(k, ch, 2, 2.0f, 0, &b, 0);
            if (!(pk > 0.02f && b == 0)) { ok = 0; printf("  clock %d: peak %.3f\n", c, pk); }
        }
        CHECK(ok, "the arpeggiator plays at every clock value and rhythm");
    }
    /* nothing runs away at random settings of everything */
    {
        int b = 0;
        float worst = 0;
        for (int t = 0; t < 80; t++) {
            load(k, 0);
            uint32_t s = 0x9E3779B9u * (uint32_t)(t + 1);
            for (int p = 0; p < SZ_NPARAM; p++) {
                if (p == P_QUALITY || p == P_VOLUME) continue;
                s ^= s << 13; s ^= s >> 17; s ^= s << 5;
                float lo = sz_param_min(p), hi = sz_param_max(p);
                sz_param(k, p, lo + (float)(s % 1000) / 999.0f * (hi - lo));
            }
            float pk = play(k, phrase, 5, 3.0f, 0, &b, 0);
            worst = fmaxf(worst, pk);
        }
        char m[64]; snprintf(m, sizeof m, "80 random patches: finite, peak %.2f", worst);
        CHECK(b == 0 && worst < 6.0f, m);
    }
    /* SysEx: every factory sound out as the hardware's program dump and back - the same sound (the clock's two extra
       note values and SCHULTZ's own settings aside); the checksum; a wrong header is refused */
    {
        int bad = 0;
        for (int i = 0; i < SZ_NLEGACY; i++) {
            float a[SZ_NPARAM], b[SZ_NPARAM];
            unsigned char m[SZ_SYSEX_LEN];
            sz_legacy_values(i, a);
            sz_sysex_encode(a, i, m);
            int sum = 0;
            for (int j = 6; j < 75; j++) sum += m[j];
            if ((sum & 0x7F) != m[75]) bad++;
            for (int j = 0; j < SZ_NPARAM; j++) b[j] = -999.0f;
            if (sz_sysex_decode(m, SZ_SYSEX_LEN, b) != i) bad++;
            for (int j = 0; j < SZ_NPARAM; j++) {
                if (b[j] == -999.0f) continue;   /* (not in the dump) */
                if (j == P_AR_CLOCK && (a[j] == 16 || a[j] == 17)) continue;
                if (j == P_AR_TEMPO && a[j] > SZ_TEMPO_MID && fabsf(a[j] - b[j]) <= 1.0f) continue;   /* (2 BPM steps) */
                if (fabsf(a[j] - b[j]) > 0.01f) { bad++; printf("  sysex %s: %s %.0f -> %.0f\n", SZ_LEGACY[i].name, sz_param_info(j)->name, a[j], b[j]); }
            }
        }
        unsigned char m[SZ_SYSEX_LEN] = { 0xF0, 0x3E, 0x0C };
        float v[SZ_NPARAM];
        CHECK(bad == 0 && sz_sysex_decode(m, SZ_SYSEX_LEN, v) == -1, "sysex: every factory sound round trips");
    }
    /* no click when new keys come while the last ones still sound (SINGLE 1: the envelopes start from zero) */
    {
        load(k, find("PARA STRINGS"));
        static float b[SR / 2];
        static float rr[SR / 2];
        int ch[2][3] = { { 48, 52, 55 }, { 45, 48, 52 } };
        float worst = 0, rest = 0, prev = 0;
        for (int rep = 0; rep < 4; rep++) {
            for (int j = 0; j < 3; j++) sz_note_on(k, ch[rep & 1][j], 0.8f);
            sz_render(k, b, rr, SR / 2);
            for (int i = 0; i < SR / 2; i++) { float d = fabsf(b[i] - (i ? b[i - 1] : prev)); if (rep > 0 && i < 64) { if (d > worst) worst = d; } else if (i >= 64 && d > rest) rest = d; }
            prev = b[SR / 2 - 1];
            for (int j = 0; j < 3; j++) sz_note_off(k, ch[rep & 1][j]);
            sz_render(k, b, rr, SR / 10);
            prev = b[SR / 10 - 1];
        }
        CHECK(worst < rest, "no click when a chord comes in the last one's release");
        sz_all_off(k);
    }
    /* CPU: 20 s of four PARA keys, three oscillators each, at each quality */
    {
        static const char *q[] = { "ECO 1X", "HIGH 2X", "ULTRA 4X", "MAX 8X" };
        for (int qi = 0; qi < 4; qi++) {
            load(k, find("FAT SAWS")); sz_param(k, P_VOICES, VO_PARA);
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
    /* the amp envelope's RELEASE all the way up: the note still sounds a second after the key (a release cut short
       was a bug in SUPER GEMEIN - this keeps it from coming back) */
    {
        sz_t *w = sz_new(SR); load(w, 0);
        sz_param(w, P_E2_S, 127.0f); sz_param(w, P_E2_R, 127.0f);   /* ENV 2: the VCA's (0..127) */
        static float l[SR], r[SR];
        sz_render(w, l, r, SR / 10); sz_note_on(w, 60, 0.8f); sz_render(w, l, r, SR / 2); sz_note_off(w, 60);
        sz_render(w, l, r, SR); sz_render(w, l, r, SR / 10);
        double s2 = 0; for (int k = 0; k < SR / 10; k++) s2 += l[k] * l[k] + r[k] * r[k];
        double rms = sqrt(s2 / (SR / 5));
        printf("release max: %.4f rms a second after the key\n", rms);
        CHECK(rms > 0.001, "ENV 2 RELEASE at max: still sounds a second after the key");
        sz_free(w);
    }
    /* a patch change while keys are held: letting go ends every note (a bug SCH1T had - Phillix, Discord). Compared
       with the same keys on the new patch alone, so a patch that rings on by design does not count */
    {
        static float hl[1024], hr[1024], hv[SZ_NPARAM];
        for (int k = 0; k < SZ_NLEGACY; k++) {
            int k2 = (k + 1) % SZ_NLEGACY;
            double res[2];
            for (int pass = 0; pass < 2; pass++) {
                sz_t *w = sz_new(SR);
                sz_legacy_values(pass ? k2 : k, hv);
                for (int i = 0; i < SZ_NPARAM; i++) sz_param(w, i, hv[i]);
                double s2 = 0;
                int total = SR / 10 + (pass ? 0 : SR / 10) + SR / 20 + SR * 12 + SR / 10;
                for (int t = 0, step = 0; t < total; step++) {
                    if (step == 0) { int M = SR / 10; while (M > 0) { int m = M > 1024 ? 1024 : M; sz_render(w, hl, hr, m); M -= m; t += m; } continue; }
                    if (step == 1) { sz_note_on(w, 60, 0.8f); sz_note_on(w, 64, 0.8f); int M = SR / 10; while (M > 0) { int m = M > 1024 ? 1024 : M; sz_render(w, hl, hr, m); M -= m; t += m; } continue; }
                    if (step == 2) {
                        if (!pass) { sz_legacy_values(k2, hv); for (int i = 0; i < SZ_NPARAM; i++) sz_param(w, i, hv[i]); }
                        int M = SR / 20; while (M > 0) { int m = M > 1024 ? 1024 : M; sz_render(w, hl, hr, m); M -= m; t += m; }
                        sz_note_off(w, 60); sz_note_off(w, 64);
                        continue;
                    }
                    int m = total - t > 1024 ? 1024 : total - t;
                    sz_render(w, hl, hr, m);
                    t += m;
                    if (t > total - SR * 2)     /* (2 s, not a moment: a latched arp playing random notes - ARP RANDOM - averages out) */
                        for (int i = 0; i < m; i++) s2 += (double)hl[i] * hl[i] + (double)hr[i] * hr[i];
                }
                res[pass] = sqrt(s2 / (SR * 4));
                sz_free(w);
            }
            double a = res[0], b = res[1];
            char what[160];
            snprintf(what, sizeof what, "patch %d -> %d while keys are held: %.5f rms 12 s after the keys (%.5f without the change)", k, k2, a, b);
            if (a > b * 2.0 + 1e-4) printf("FAIL held %s\n", what);
            CHECK(a <= b * 2.0 + 5e-3, what);   /* (a hanging note is far louder than a tail dying away) */
        }
    }
    #define NOTE(n_) sz_note_on(w, n_, 0.9f)
    /* crackle and NaN check (as pluginval does): every parameter at random, presets and automation; a NaN fails */
    {
        unsigned seed = 0x1234567u;
        #define RNDU() (seed = seed * 1664525u + 1013904223u, (float)(seed >> 8) / 16777216.0f)
        #define RNDV(p_) ((float)(int)(sz_param_info(p_)->min + RNDU() * (sz_param_info(p_)->max - sz_param_info(p_)->min + 0.999f)))
        int nanAt = -1;
        static float fl[64], fr[64], pv[SZ_NPARAM];
        for (int it = 0; it < 120; it++) {
            sz_t *w = sz_new(48000.0f);
            sz_legacy_values(it % SZ_NLEGACY, pv);
            for (int i = 0; i < SZ_NPARAM; i++) sz_param(w, i, it >= 30 ? RNDV(i) : pv[i]);
            NOTE(48); NOTE(55); NOTE(60); NOTE(64);
            for (int b = 0; b < 48000 / 64; b++) {
                if (b > 100 && (b % 4) == 0) { int k = (int)(RNDU() * SZ_NPARAM) % SZ_NPARAM; sz_param(w, k, RNDV(k)); }
                sz_render(w, fl, fr, 64);
                for (int i = 0; i < 64; i++)
                    if ((!isfinite(fl[i]) || !isfinite(fr[i])) && nanAt < 0) nanAt = it;
            }
            sz_free(w);
        }
        if (nanAt >= 0) { printf("FAIL: fuzz: NaN or infinity (run %d)\n", nanAt); fails++; }
        #undef RNDU
        #undef RNDV
    }
    /* clicks: a switch while a chord sounds (a wave, the effects in and out, a cutoff jump). Measured as the hiss of
       the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's usual (the
       brighter of before and after, or a quarter of its loudest burst before) - a click stands out */
    {
        struct { const char *what; int p; float from, to; } evs[] = {
            {"WAVE", P_O1_SHAPE, 0.0f, 3.0f},
            {"CUTOFF jump", P_CUTOFF, 127.0f, 60.0f}
        };
        static float cl[48000], cr[48000], pv[SZ_NPARAM];
        float worst = 0.0f;
        const char *worstWhat = "";
        for (unsigned e = 0; e < sizeof evs / sizeof evs[0]; e++) {
            sz_t *w = sz_new(48000.0f);
            sz_legacy_values(0, pv);
            pv[evs[e].p] = evs[e].from;
            for (int i = 0; i < SZ_NPARAM; i++) sz_param(w, i, pv[i]);
            NOTE(48); NOTE(55); NOTE(60);
            const int W = 64;
            #define HF(w_) ({ double s_ = 0; for (int i_ = (w_) * W + 2; i_ < ((w_) + 1) * W; i_++) { float a_ = cl[i_] - 2 * cl[i_ - 1] + cl[i_ - 2], b_ = cr[i_] - 2 * cr[i_ - 1] + cr[i_ - 2]; s_ += a_ * a_ + b_ * b_; } s_; })
            for (int k = 0; k < 24000; k += 1000) sz_render(w, cl, cr, 1000);
            sz_render(w, cl, cr, 1777);
            double bef[64]; int nb = 0;
            for (int q = 0; q < 1777 / W; q++) bef[nb++] = HF(q);
            sz_param(w, evs[e].p, evs[e].to);
            sz_render(w, cl, cr, 4800);
            double burst = 0, aft[64]; int na = 0;
            for (int q = 0; q < 720 / W + 1; q++) if (HF(q) > burst) burst = HF(q);
            for (int q = 1440 / W; q < 3840 / W; q++) aft[na++] = HF(q);
            #undef HF
            /* the medians */
            for (int i = 0; i < nb; i++) for (int j = i + 1; j < nb; j++) if (bef[j] < bef[i]) { double t = bef[i]; bef[i] = bef[j]; bef[j] = t; }
            for (int i = 0; i < na; i++) for (int j = i + 1; j < na; j++) if (aft[j] < aft[i]) { double t = aft[i]; aft[i] = aft[j]; aft[j] = t; }
            double usual = (bef[nb / 2] > aft[na / 2] ? bef[nb / 2] : aft[na / 2]) + 1e-9;
            if (bef[nb - 1] / 4 > usual) usual = bef[nb - 1] / 4;   /* (a sharp low wave has a burst every period: a click must stand out of those) */
            float ratio = (float)(burst / usual);
            printf("  click %-16s %.1f x\n", evs[e].what, ratio);
            if (ratio > worst) { worst = ratio; worstWhat = evs[e].what; }
            sz_free(w);
        }
        printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        if (worst >= 20.0f) { printf("FAIL: a click: %s, %.1f x the sound's usual hiss\n", worstWhat, worst); fails++; }
    }
    #undef NOTE

    return fails ? 1 : 0;
}
