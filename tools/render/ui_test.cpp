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
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
