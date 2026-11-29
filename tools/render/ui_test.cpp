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
    const int W = sz_ui::Panel::W;
    juce::MemoryBlock state;
    {
        SzProcessor proc;
        { SzEditor ed(proc); ed.setSize(W, sz_ui::Panel::H); }                 /* resized to 100 %, closed */
        { SzEditor ed(proc); check(ed.getWidth() == W, "opened again: the size it was left at (100 %)"); }
        { SzEditor ed(proc); ed.setSize(W * 6 / 10, sz_ui::Panel::H * 6 / 10); }
        proc.getStateInformation(state);                                       /* the project saved at 60 % */
    }
    {
        SzProcessor proc;
        proc.setStateInformation(state.getData(), (int)state.getSize());
        SzEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 6 / 10) <= 2, "a project loaded: its size (60 %)");
        ed.setSize(W * 9 / 10, sz_ui::Panel::H * 9 / 10);
    }
    {
        SzProcessor proc;                                                     /* a new instance, no project */
        SzEditor ed(proc);
        check(std::abs(ed.getWidth() - W * 9 / 10) <= 2, "a new instance: the size last used (90 %)");
    }
    std::printf(fails ? "%d FAILED\n" : "all ok\n", fails);
    return fails ? 1 : 0;
}
