/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* The window's size kept: an editor resized, closed and opened again opens at that size; the size goes with the
 * project (state saved, a new instance loads it); a new instance without a project opens at the size last used.
 *   sz_ui_test                                                                                                */
#include "../../src/PluginEditor.h"
#include <cstdio>

static int fails = 0;
static void check(bool ok, const char *what) { std::printf("  [%s] %s\n", ok ? " ok " : "FAIL", what); if (!ok) fails++; }

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const int W = sz_ui::Panel::W, H = sz_ui::Panel::H + sz_ui::Bar::H;
    juce::MemoryBlock state;
    {
        SzProcessor proc;
        { SzEditor ed(proc); ed.setView(SzProcessor::VIEW_FULL); ed.setSize(W, H); }   /* resized to 100 %, closed */
        { SzEditor ed(proc); check(ed.getWidth() == W, "opened again: the size it was left at (100 %)"); }
        { SzEditor ed(proc); ed.setSize(W * 6 / 10, H * 6 / 10); }
        proc.getStateInformation(state);                                       /* the project saved at 60 % */
    }
    {
        SzProcessor proc;
        proc.setStateInformation(state.getData(), (int)state.getSize());
        SzEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 6 / 10) <= 2, "a project loaded: its size (60 %)");
        ed.setSize(W * 9 / 10, H * 9 / 10);
    }
    {
        SzProcessor proc;                                                     /* a new instance, no project */
        SzEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 9 / 10) <= 2, "a new instance: the size last used (90 %)");
        /* the views: each its own shape and size; back to FULL at its size */
        ed.setView(SzProcessor::VIEW_FADERS);
        int fh = sz_ui::Panel::H - sz_ui::Panel::RACK_H + sz_ui::Bar::H;
        check(std::abs(ed.getHeight() * W - ed.getWidth() * fh) <= 2 * W, "FADERS: only the faders (and the bar)");
        ed.setSize(W * 13 / 10, fh * 13 / 10);
        ed.setView(SzProcessor::VIEW_RACK);
        check(std::abs(ed.getHeight() * W - ed.getWidth() * (sz_ui::Panel::RACK_H + sz_ui::Bar::H)) <= 2 * W, "RACK: only the rack's front");
        ed.setView(SzProcessor::VIEW_FADERS);
        check(std::abs(ed.getWidth() - W * 13 / 10) <= 2, "FADERS again: its own size (130 %)");
        ed.setView(SzProcessor::VIEW_FULL);
        check(std::abs(ed.getWidth() - W * 9 / 10) <= 2, "FULL again: its own size (90 %)");
    }
    {   /* a dump file: one sound loaded, a bulk of three imported as USER presets */
        SzProcessor proc;
        float v[SZ_NPARAM];
        unsigned char m[SZ_SYSEX_LEN];
        auto dir = juce::File::createTempFile("szsx");
        dir.createDirectory();
        juce::MemoryOutputStream one, three;
        for (int i = 0; i < 3; i++) { sz_preset_values(i + 1, v); sz_sysex_encode(v, i, m); m[4] = 0x01; three.write(m, SZ_SYSEX_LEN); }
        sz_preset_values(5, v); sz_sysex_encode(v, 0, m); one.write(m, SZ_SYSEX_LEN);
        dir.getChildFile("one.syx").replaceWithData(one.getData(), one.getDataSize());
        juce::MidiMessageSequence seq;                                        /* the bulk as a MIDI file */
        for (int i = 0; i < 3; i++) seq.addEvent(juce::MidiMessage::createSysExMessage((const juce::uint8 *)three.getData() + i * SZ_SYSEX_LEN + 1, SZ_SYSEX_LEN - 2), i * 100);
        juce::MidiFile mf; mf.setTicksPerQuarterNote(96); mf.addTrack(seq);
        { juce::FileOutputStream os(dir.getChildFile("zzsxtest.mid")); mf.writeTo(os); }
        check(proc.importDumps(dir.getChildFile("one.syx")).isEmpty() && proc.value(P_CUTOFF) == v[P_CUTOFF], "one dump (.syx): the sound loaded");
        int before = proc.getNumPrograms();
        auto msg = proc.importDumps(dir.getChildFile("zzsxtest.mid"));
        check(proc.getNumPrograms() == before + 3 && proc.getProgramName(proc.getCurrentProgram()) == "ZZSXTEST 01", "a bulk in a MIDI file: three USER presets");
        for (int i = 1; i <= 3; i++) SzProcessor::presetFolder().getChildFile("ZZSXTEST 0" + juce::String(i) + ".schultz").deleteFile();
        auto out = dir.getChildFile("out.syx");
        proc.exportSysex(out);
        check(out.getSize() == SZ_SYSEX_LEN, "the sound out as a .syx");
        dir.deleteRecursively();
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
