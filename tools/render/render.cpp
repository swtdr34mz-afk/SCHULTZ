/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* The panel as a picture (for the README, the website and checking the look without a DAW):
 *   sz_render out.png [preset number] [scale] [shift | full | rack | faders (the whole window, with its bar)]                                                      */
#include "../../src/PluginEditor.h"
#include <iostream>

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::String out = argc > 1 ? argv[1] : "panel.png";
    int preset = argc > 2 ? juce::String(argv[2]).getIntValue() : 0;
    float scale = argc > 3 ? juce::String(argv[3]).getFloatValue() : 1.0f;
    bool shift = argc > 4 && juce::String(argv[4]) == "shift";
    {
        SzProcessor proc;
        proc.setCurrentProgram(preset);
        SzEditor ed(proc);
        juce::String mode = argc > 4 ? juce::String(argv[4]) : juce::String();
        if (mode == "full" || mode == "rack" || mode == "faders") {
            ed.setView(mode == "full" ? SzProcessor::VIEW_FULL : mode == "rack" ? SzProcessor::VIEW_RACK : SzProcessor::VIEW_FADERS);
            ed.setSize((int)(sz_ui::Panel::W * scale), ed.getHeight() * (int)(sz_ui::Panel::W * scale) / ed.getWidth());
            auto img = ed.createComponentSnapshot(ed.getLocalBounds(), true, 1.0f);
            juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
            f.deleteFile();
            juce::FileOutputStream os(f);
            juce::PNGImageFormat().writeImageToStream(img, os);
            std::cout << "wrote " << out << " (" << img.getWidth() << " x " << img.getHeight() << ")\n";
            return 0;
        }
        auto &panel = ed.getPanel();
        panel.setTransform({});
        panel.shift = shift;
        auto img = panel.createComponentSnapshot(panel.getLocalBounds(), true, scale);
        juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
        f.deleteFile();
        juce::FileOutputStream os(f);
        juce::PNGImageFormat png;
        if (!png.writeImageToStream(img, os)) { std::cerr << "could not write " << out << "\n"; return 1; }
        std::cout << "wrote " << out << " (" << img.getWidth() << " x " << img.getHeight() << ")\n";
    }
    return 0;
}
