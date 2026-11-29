# SCHULTZ

A mono and paraphonic analogue-modelling synthesizer by **swtdr34mz**, in the spirit of a small German desktop mono
synth from the nineties and its successor: three oscillators that morph from triangle to saw to a narrowing square, a
ring modulator, white noise, a mixer you can drive hard into one ladder filter (LP 24, LP 12, BP, HP), two envelopes,
two LFOs, a three-slot mod matrix, glide, an arpeggiator and a PARA mode that plays up to eight keys through the one
filter. A SPACE reverb after it.
VST3 for Windows, VST3 / AU for the Mac, VST3 / LV2 for Linux.

![SCHULTZ](docs/panel.png)

## Download

[Releases](https://github.com/swtdr34mz-afk/SCHULTZ/releases) → the newest → **SCHULTZ-Windows.zip**,
**SCHULTZ-macOS.zip** or **SCHULTZ-Linux.tar.gz**.

## Installieren

- **Windows:** Zip entpacken, den Ordner `SCHULTZ.vst3` nach `C:\Program Files\Common Files\VST3\` kopieren, in der
  DAW die Plugins neu einlesen. Hersteller: swtdr34mz.
- **Mac:** Zip entpacken. `SCHULTZ.vst3` nach `~/Library/Audio/Plug-Ins/VST3/`, `SCHULTZ.component` nach
  `~/Library/Audio/Plug-Ins/Components/` (Logic, Ableton als AU). Beim ersten Start meldet macOS ggf., dass der
  Entwickler nicht verifiziert ist: Systemeinstellungen → Datenschutz & Sicherheit → *Trotzdem öffnen*.
- **Linux:** `tar xzf SCHULTZ-Linux.tar.gz`; `SCHULTZ.vst3` nach `~/.vst3/`, `SCHULTZ.lv2` nach `~/.lv2/` (Bitwig,
  Reaper, Ardour). `SCHULTZ` ist die Standalone-App (JACK oder ALSA).

## Bedienung

- **Regler:** ziehen (Shift: fein), Doppelklick: Grundwert, Mausrad. **Rechtsklick:** das Menü der DAW für diesen
  Parameter (MIDI Learn, Automation …).
- **MIDI CC 74** verschiebt den Cutoff um die Stellung des CUTOFF-Reglers herum (64 = genau die Reglerstellung); der
  Regler selbst bleibt frei bedienbar.
- **OSCILLATORS:** OCTAVE 32'–2', SEMI ±12, DETUNE (OSC 2 und 3), SHAPE von Dreieck über Sägezahn zum Rechteck, PW
  macht das Rechteck schmaler. SYNC 2>1 synchronisiert OSC 2 auf OSC 1.
- **MIXER:** OSC 1–3, NOISE, RING 1x2 (OSC 1 mal OSC 2). Über 5 und mit **DRIVE** wird der Filtereingang übersteuert.
- **FILTER:** CUTOFF, RESONANCE (schwingt bis zur Selbstoszillation), TYPE LP24 / LP12 / BP / HP, ENV AMOUNT
  (bipolar), KEYTRACK, VELOCITY, LFO 1.
- **ENVELOPES:** FILTER und AMP (ADSR), AMP VELO, TRIGGER SINGLE (Legato ohne neuen Anschlag) oder MULTI.
- **LFO 1:** RATE (oder SYNC zur DAW: der Regler wählt den Notenwert), SHAPE, KEY SYNC, DELAY (blendet ein),
  > PITCH (Vibrato), > PW. **LFO 2:** RATE, SHAPE. **WHEEL VIB:** das Modrad fügt LFO-1-Vibrato hinzu.
- **VOICE:** MONO oder PARA (bis zu 8 Tasten, jede mit eigenen drei Oszillatoren, ein Filter und eine Hüllkurve für
  alle), GLIDE und GLIDE MODE (OFF / ON / LEGATO), VOLUME, TUNE.
- **ARPEGGIATOR:** ON, LATCH, SYNC (zur DAW, sonst TEMPO), MODE UP / DOWN / ALT / RND / ORDR, OCTAVES 1–4, CLOCK,
  GATE, SWING.
- **MOD MATRIX:** drei Wege, jeweils SOURCE (LFO 1, LFO 2, Hüllkurven, Velocity, Key, Modrad, Aftertouch, Pitch Bend,
  Random), DESTINATION und AMOUNT (bipolar). Taster: klicken weiter, Shift-Klick zurück.
- **SPACE:** ON, TYPE PLATE oder CATHEDRAL, DECAY (ganz rechts HOLD), MODULATE, TONE, MIX.
- **Fenstergröße:** an der Ecke ziehen; sie wird mit dem Projekt gespeichert. Ein Klick auf den Namen einer Sektion
  zeigt sie fensterfüllend.
- **QUALITY** (oben rechts): ECO 1X, HIGH 2X (Standard), ULTRA 4X, MAX 8X, RENDER 8X – das Oversampling.
- **SAVE** speichert den Sound unter einem Namen (`Dokumente/SCHULTZ/Presets`, eine `.schultz` je Sound).

## The engine

- `dsp/schultz.h` — the interface: one `sz_t` per plugin instance (no globals).
- `dsp/schultz.c` — oscillators, ring, noise, drive, ladder, envelopes, LFOs, matrix, PARA, glide, arpeggiator.
- `dsp/params_data.c`, `dsp/params.c` — the parameters; `dsp/presets.c` — the factory sounds; `dsp/fx.c` — SPACE.

Test it: `cd tests && mkdir -p out && cc -O2 -o demo demo.c ../dsp/*.c -lm && ./demo`

Unofficial and independent: SCHULTZ is its own instrument, not made, endorsed or supported by any synthesizer maker.

License: MPL-2.0.
