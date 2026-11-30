# SCHULTZ

A mono analogue-modelling synthesizer by **swtdr34mz**, after a German 2U rack mono synth of 1996, its front and its
parameters as that instrument has them: three oscillators (pulse with PW, saw, triangle; cross modulation and sync),
a mixer that overdrives the filter, one self-oscillating 24 dB ladder, two envelopes with four trigger modes, two LFOs,
pitch and cutoff modulation, four mod units (16 sources x 16 destinations), portamento and an arpeggiator with 16
rhythms. Added: a PARA mode (up to 8 keys through the one filter).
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

Wie an der Hardware: Die Parameter liegen in einer Matrix aus sechs Zeilen; die sechs Endlos-Regler darunter
bearbeiten die gewählte Zeile.

- **Zeile wählen:** MODE drücken (Shift + MODE: eine Zeile zurück) oder auf die Zeile bzw. ihre LED klicken.
- **SHIFT:** die Regler bearbeiten die orange gedruckten Parameter (die LED der Zeile blinkt). In der ENV-Zeile
  schaltet SHIFT auf ENV 2.
- **Anzeige:** zeigt beim Drehen den Wert, sonst das Programm (`P.07`, nach einer Änderung `E.07`). Klick auf die
  Anzeige: alle Programme als Liste.
- **Direkt:** Klick auf einen gedruckten Parameter wählt ihn, Ziehen ändert ihn (Shift: fein), Doppelklick setzt ihn
  zurück. **Rechtsklick** auf einen Regler oder Parameter: das Menü der DAW (MIDI Learn, Automation …).

- **Tooltips:** mit der Maus über einem Regler stehen bleiben: sein Name und eine Zeile, was er tut. Das **?** öffnet das Handbuch und schaltet die Tooltips aus und wieder an (für alle swtdr34mz-Plugins).
- **MOD:** SELECT wählt eine der vier Mod-Einheiten, SOURCE / AMOUNT / DESTINATION gehören zu ihr. Die Nummern der
  Quellen und Ziele stehen im orangen Oval.
- **ARP:** ACTIVE OFF / ON / HOLD, RANGE 1–10 Oktaven, TEMPO 48–300 oder `MId` (Tempo der DAW), CLOCK Notenwerte und
  die Rhythmen r1–r16, MODE UP / DOWN / ALT / RANDOM und ASSIGN (in Spielreihenfolge).
- **GLB:** MASTERTUNE, CONTROL X (die CC-Nummer der Quelle 15), VOICES MONO / PARA, QUALITY (Oversampling).
- **MIDI CC 74** verschiebt den Cutoff um die Reglerstellung herum (64 = genau die Stellung); der Regler bleibt frei.
- **▼ Store / ▲ Compare:** Programm zurück / vor. **Shift + Store** speichert den Sound unter einem Namen
  (`Dokumente/SCHULTZ/Presets`, eine `.schultz` je Sound).
- **Die Fader-Sektion unten** (wie bei JD-NEIN): jeder Parameter direkt, ohne Menü – Fader für Werte (ziehen, Shift:
  fein, Doppelklick: Grundwert, Mausrad), LED-Listen für wenige Auswahlwerte (anklicken), rote Anzeigefenster für
  lange Listen wie Quellen, Ziele und Clock (Klick: Liste, Mausrad: weiter). Rechtsklick: das Menü der DAW. Front und
  Fader zeigen immer dieselben Werte.
- **Die Leiste oben:** ◀ ▶ Programm zurück / vor, Klick auf den Namen: alle Programme als Liste, **STORE** speichert
  den Sound, **LOAD .SYX / .MID** lädt Sounds der Hardware (Program Dumps als SysEx- oder MIDI-Datei: ein Sound wird
  sofort gespielt, mehrere werden zu einer Bank: ein eigener Ordner in `Dokumente/SCHULTZ/Presets` und eine eigene
  Gruppe in der Liste; jeder Ordner dort ist eine Bank, die eigenen Sounds bleiben unter USER), **SAVE AS .SYX** schreibt den Sound als Program
  Dump (für die Hardware oder zum Teilen). Program Dumps, die per MIDI ankommen, werden ebenfalls gespielt.
- **Ansicht:** **FULL** (Front und Fader), **RACK** (nur die Front wie an der Hardware) oder **FADERS** (nur die
  Fader – dann darf das Fenster größer sein). Jede Ansicht merkt sich ihre eigene Größe.
- **Fenstergröße:** **A- / A+** in der Leiste oder an der Ecke ziehen (40–200 %); sie wird mit dem Projekt gespeichert.

## The engine

- `dsp/schultz.h` — the interface: one `sz_t` per plugin instance (no globals).
- `dsp/schultz.c` — oscillators, mixer overdrive, ladder, envelopes, LFOs, modulations, PARA, portamento, arpeggiator.
- `dsp/params_data.c`, `dsp/params.c` — the parameters; `dsp/presets.c` — the factory sounds

Test it: `cd tests && mkdir -p out && cc -O2 -o demo demo.c ../dsp/*.c -lm && ./demo`

Unofficial and independent: SCHULTZ is its own instrument, not made, endorsed or supported by any synthesizer maker.

License: MPL-2.0.

## Phone remote

**PHONE** (on the rack, right of the encoders): switch it on and scan the QR code with your phone (same Wi-Fi). The phone gets the filter, both envelopes, the mix as faders, the arpeggiator, portamento, LFO 1, ALL OFF and the programs (< >).
Nothing to install; *New link* makes old codes stop working. Windows may ask once about network access: allow it for
private networks.
**EDIT** on the phone makes it your own page: hide controls, add any other control of the plugin, move and rename them, pick knob / fader / list and make your own tabs (saved on this computer; **DEFAULT** brings the original back).

