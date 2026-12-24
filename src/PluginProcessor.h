/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
/* SCHULTZ as a plugin (VST3, AU on the Mac, LV2 and VST3 on Linux) and a standalone app: the engine
 * (dsp/schultz.h), its parameters for the host (automation, saved with the project), the factory sounds as the
 * host's programs, MIDI in (CC 74 moves the cutoff around the knob), the user's own presets. */
#pragma once
#include <memory>
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "../common/SwtdGlide.h"
#include "schultz.h"
#include "SwtdMidiLearn.h"
#include "presets.h"
#include "SwtdRemote.h"

class SzProcessor : public juce::AudioProcessor, private juce::AsyncUpdater, public swtd::MidiLearnHost
{
public:
    std::shared_ptr<void> uiKeep;   /* (the editor's drawn parts, see createEditor) */
private:
public:
    swtd::MidiLearn midiLearn;                   /* the plugin's own MIDI learn (saved with the project) */
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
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

    /* the host's program list is the factory sounds only - it never changes size (a host keeps the count it saw at
       load: a longer list after an import made new sounds jump back to the last old one) */
    int getNumPrograms() override { return SZ_NPRESETS; }
    int getCurrentProgram() override { return hostProgram; }
    void setCurrentProgram(int index) override { if (index >= 0 && index < SZ_NPRESETS) loadSound(index); }
    const juce::String getProgramName(int index) override { return index >= 0 && index < SZ_NPRESETS ? juce::String(SZ_PRESETS[index].name) : juce::String(); }

    /* every sound: the factory ones, then the user's own (USER), then each bank (a folder in Presets) */
    int numSounds() const { return SZ_NPRESETS + (int)userPresets.size(); }
    int currentSound() const { return sound; }
    void loadSound(int index);
    juce::String soundName(int index) const;
    juce::String soundGroup(int index) const;   /* the factory category, USER or the bank's name */
    void changeProgramName(int, const juce::String &) override {}

    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    /* the user's own sounds (SAVE): files in Documents/SCHULTZ/Presets, after the factory ones */
    struct UserPreset { juce::String name, bank; std::vector<float> v; };
    std::vector<UserPreset> userPresets;
    static juce::File presetFolder();
    void loadUserPresets();
    void keepLegacyBank();
    int savePreset(const juce::String &name);
    int savePresetValues(const juce::String &name, const std::vector<float> &v, bool reload = true, const juce::String &bank = {});

    void applyValues(const std::vector<float> &v);
    std::atomic<int> soundArrived{0};          /* (a dump came in: the display shows E.) */

    /* the window: the whole front (FULL), only the rack (RACK), only the faders (FADERS) - each at its own size */
    enum { VIEW_FULL, VIEW_RACK, VIEW_FADERS, NVIEW };
    std::atomic<int> view{VIEW_FULL};
    std::atomic<float> viewScale[NVIEW];
    void rememberView();

    juce::AudioProcessorValueTreeState apvts;
    static juce::String paramId(int i) { return "p" + juce::String(i); }
    juce::RangedAudioParameter *param(int i) const { return params[(size_t)i]; }
    float value(int i) const { auto *p = params[(size_t)i]; return p->convertFrom0to1(p->getValue()); }

    /* from the editor (the audio thread picks them up) */
    std::atomic<int> panicRequest{0};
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
    swtd::Glide glide;                       /* knobs on their way: no steps, no clicks */
    int sound = 0, hostProgram = 0;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void handleMidi(const juce::MidiMessage &m);
    void handleAsyncUpdate() override;
    juce::SpinLock dumpLock;
    std::vector<float> dumpIn = std::vector<float>((size_t)SZ_NPARAM);
    bool dumpWaiting = false;
    void sendParams(bool all);

public:
    /* the phone remote (swtd-remote/): the main controls from a phone on the Wi-Fi */
    swtd::remote::Remote remote{"SCHULTZ", juce::Colour(0xffe8382f), this};

private:
    void setupRemote();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SzProcessor)
};
