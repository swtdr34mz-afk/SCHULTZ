/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* SCHULTZ as a plugin (VST3, AU on the Mac, LV2 and VST3 on Linux) and a standalone app: the engine
 * (dsp/schultz.h), its parameters for the host (automation, saved with the project), the factory sounds as the
 * host's programs, MIDI in (CC 74 moves the cutoff around the knob), the user's own presets. */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "schultz.h"
#include "presets.h"

class SzProcessor : public juce::AudioProcessor
{
public:
    SzProcessor();
    ~SzProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "SCHULTZ"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }

    int getNumPrograms() override { return SZ_NPRESETS + (int)userPresets.size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    /* the user's own sounds (SAVE): files in Documents/SCHULTZ/Presets, after the factory ones */
    struct UserPreset { juce::String name; std::vector<float> v; };
    std::vector<UserPreset> userPresets;
    static juce::File presetFolder();
    void loadUserPresets();
    int savePreset(const juce::String &name);

    juce::AudioProcessorValueTreeState apvts;
    static juce::String paramId(int i) { return "p" + juce::String(i); }
    juce::RangedAudioParameter *param(int i) const { return params[(size_t)i]; }
    float value(int i) const { auto *p = params[(size_t)i]; return p->convertFrom0to1(p->getValue()); }

    /* from the editor (the audio thread picks them up) */
    std::atomic<int> panicRequest{0};
    std::atomic<float> uiScale{0.85f};         /* the window's size (the panel's scale), saved with the project */
    static float lastScale();                 /* the size last used (a new instance opens at it) */
    static void rememberScale(float s);
    juce::MidiKeyboardState keyboardState;    /* (the standalone's keys, from the computer keyboard) */

    /* for the panel (written each block) */
    std::atomic<int> voices{0}, midiSeen{0};   /* (the MIDI LED) */
    std::atomic<int> edited{0};               /* the sound changed since it was loaded (the display's E.) */
    std::atomic<float> envF{0}, envA{0}, lfo1{0}, lfo2{0};
    static constexpr int SCOPE = 4096;
    float scope[SCOPE] = {};
    std::atomic<int> scopeW{0};

private:
    sz_t *engine = nullptr;
    std::vector<juce::RangedAudioParameter *> params;
    std::vector<std::atomic<float> *> raw;
    float sent[SZ_NPARAM];
    int program = 0;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleMidi(const juce::MidiMessage &m);
    void sendParams(bool all);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SzProcessor)
};
