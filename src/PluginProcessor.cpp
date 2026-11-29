/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

/* ------------------------------------------------------------------------------- parameters --- */
juce::String szValueText(int i, float v)
{
    char t[32];
    sz_value_text(i, v, t, (int)sizeof t);
    return juce::String(t);
}

juce::AudioProcessorValueTreeState::ParameterLayout SzProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    float def[SZ_NPARAM];
    sz_preset_values(0, def);
    for (int i = 0; i < SZ_NPARAM; i++) {
        const sz_param_t *d = sz_param_info(i);
        juce::ParameterID id{ paramId(i), 1 };
        if (d->kind == PK_CHOICE) {
            juce::StringArray ch;
            for (int k = 0; k < d->count; k++) ch.add(d->choice[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d->name, ch, (int)def[i]));
        } else if (d->kind == PK_SWITCH) {
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d->name, juce::StringArray{ "OFF", "ON" }, def[i] > 0.5f ? 1 : 0));
        } else {
            layout.add(std::make_unique<juce::AudioParameterFloat>(
                id, d->name, juce::NormalisableRange<float>(0.0f, 1.0f), def[i],
                juce::AudioParameterFloatAttributes().withStringFromValueFunction([i](float v, int) { return szValueText(i, v); })));
        }
    }
    return layout;
}

SzProcessor::SzProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SCHULTZ", createLayout())
{
    for (int i = 0; i < SZ_NPARAM; i++) {
        params.push_back(apvts.getParameter(paramId(i)));
        raw.push_back(apvts.getRawParameterValue(paramId(i)));
        sent[i] = -1.0f;
    }
    engine = sz_new(44100.0f);
    uiScale.store(lastScale());
    loadUserPresets();
}

/* the size last used, in Documents/SCHULTZ/settings.xml (beside the presets): a new instance opens at it */
static juce::File settingsFile()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("SCHULTZ").getChildFile("settings.xml");
}
float SzProcessor::lastScale()
{
    if (auto xml = juce::XmlDocument::parse(settingsFile()))
        return (float)juce::jlimit(0.4, 1.5, xml->getDoubleAttribute("uiScale", 0.7));
    return 0.7f;
}
void SzProcessor::rememberScale(float s)
{
    juce::XmlElement xml("SCHULTZSETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    xml.setAttribute("uiScale", (double)juce::jlimit(0.4f, 1.5f, s));
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

SzProcessor::~SzProcessor() { sz_free(engine); }

bool SzProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() ||
           layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void SzProcessor::prepareToPlay(double sampleRate, int)
{
    sz_set_rate(engine, (float)sampleRate);
    for (int i = 0; i < SZ_NPARAM; i++) sent[i] = -1.0f;
    sendParams(true);
    keyboardState.reset();
}

void SzProcessor::sendParams(bool all)
{
    for (int i = 0; i < SZ_NPARAM; i++) {
        float v = raw[(size_t)i]->load();
        if (all || v != sent[i]) { sz_param(engine, i, v); sent[i] = v; }
    }
}

/* ------------------------------------------------------------------------------------ MIDI --- */
void SzProcessor::handleMidi(const juce::MidiMessage &m)
{
    if (m.isNoteOn()) sz_note_on(engine, m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff()) sz_note_off(engine, m.getNoteNumber());
    else if (m.isPitchWheel()) sz_bend(engine, (float)(m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isChannelPressure()) sz_pressure(engine, (float)m.getChannelPressureValue() / 127.0f);
    else if (m.isAftertouch()) sz_pressure(engine, (float)m.getAfterTouchValue() / 127.0f);
    else if (m.isController()) {
        int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 1) sz_modwheel(engine, (float)v / 127.0f);
        else if (cc == 64) sz_sustain(engine, v >= 64);
        else if (cc == 74) sz_brightness(engine, (float)v / 127.0f);   /* (around the CUTOFF knob: the knob itself stays) */
        else if (cc == 121) { sz_bend(engine, 0); sz_modwheel(engine, 0); sz_pressure(engine, 0); sz_brightness(engine, 0.5f); }
        else if (cc == 120 || cc == 123) sz_all_off(engine);
    } else if (m.isAllNotesOff()) sz_all_off(engine);
}

void SzProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer(midi, 0, n, true);
    sendParams(false);
    sz_offline(engine, isNonRealtime() ? 1 : 0);
    {
        float bpm = 0.0f; double ppq = 0.0; bool playing = false;
        if (auto *ph = getPlayHead())
            if (auto pos = ph->getPosition()) {
                if (auto b = pos->getBpm()) bpm = (float)*b;
                if (auto q = pos->getPpqPosition()) ppq = *q;
                playing = pos->getIsPlaying();
            }
        sz_transport(engine, bpm, ppq, playing ? 1 : 0);
    }
    if (panicRequest.exchange(0)) sz_all_off(engine);

    float *l = buffer.getWritePointer(0);
    float *r = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    std::vector<float> tmp;
    if (!r) { tmp.resize((size_t)n); r = tmp.data(); }
    int pos = 0;
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) { sz_render(engine, l + pos, r + pos, at - pos); pos = at; }
        handleMidi(meta.getMessage());
    }
    if (pos < n) sz_render(engine, l + pos, r + pos, n - pos);
    for (int c = 2; c < buffer.getNumChannels(); c++) buffer.clear(c, 0, n);
    int nn[SZ_PARA];
    voices.store(sz_sounding(engine, nn, SZ_PARA));
    envF.store(sz_env(engine, 0)); envA.store(sz_env(engine, 1));
    lfo1.store(sz_lfo(engine, 0)); lfo2.store(sz_lfo(engine, 1));
    int w = scopeW.load();
    for (int i = 0; i < n; i++) { scope[w] = l[i]; w = (w + 1) & (SCOPE - 1); }
    scopeW.store(w);
}

/* -------------------------------------------------------------------------------- programs --- */
static bool keptOnProgramChange(int i) { return i == P_QUALITY || i == P_VOLUME; }   /* (settings, not sound) */

void SzProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= getNumPrograms()) return;
    program = index;
    std::vector<float> v((size_t)SZ_NPARAM);
    if (index < SZ_NPRESETS) sz_preset_values(index, v.data());
    else v = userPresets[(size_t)(index - SZ_NPRESETS)].v;
    for (int i = 0; i < SZ_NPARAM; i++) {
        if (keptOnProgramChange(i)) continue;
        auto *p = params[(size_t)i];
        p->setValueNotifyingHost(p->convertTo0to1(v[(size_t)i]));
    }
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}

const juce::String SzProcessor::getProgramName(int index)
{
    if (index >= 0 && index < SZ_NPRESETS) return SZ_PRESETS[index].name;
    if (index >= SZ_NPRESETS && index < getNumPrograms()) return userPresets[(size_t)(index - SZ_NPRESETS)].name;
    return {};
}

juce::File SzProcessor::presetFolder()
{
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("SCHULTZ").getChildFile("Presets");
}

void SzProcessor::loadUserPresets()
{
    userPresets.clear();
    auto files = presetFolder().findChildFiles(juce::File::findFiles, false, "*.schultz");
    files.sort();
    float def[SZ_NPARAM];
    sz_preset_values(0, def);
    for (auto &f : files)
        if (auto xml = juce::XmlDocument::parse(f)) {
            if (!xml->hasTagName("SCHULTZPRESET")) continue;
            UserPreset u;
            u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
            u.v.resize((size_t)SZ_NPARAM);
            for (int i = 0; i < SZ_NPARAM; i++)
                u.v[(size_t)i] = juce::jlimit(0.0f, sz_param_max(i), (float)xml->getDoubleAttribute("p" + juce::String(i), def[i]));
            userPresets.push_back(std::move(u));
        }
}

int SzProcessor::savePreset(const juce::String &name)
{
    auto clean = name.trim().toUpperCase().substring(0, 20);
    if (clean.isEmpty()) return -1;
    juce::XmlElement xml("SCHULTZPRESET");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 1);
    for (int i = 0; i < SZ_NPARAM; i++) xml.setAttribute("p" + juce::String(i), (double)value(i));
    auto folder = presetFolder();
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".schultz"))) return -1;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean) {
            program = SZ_NPRESETS + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ----------------------------------------------------------------------------------- state --- */
void SzProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("program", program);
    xml->setAttribute("uiScale", (double)uiScale.load());
    copyXmlToBinary(*xml, dest);
}

void SzProcessor::setStateInformation(const void *data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    program = juce::jlimit(0, getNumPrograms() - 1, xml->getIntAttribute("program", 0));
    uiScale.store((float)juce::jlimit(0.4, 1.5, xml->getDoubleAttribute("uiScale", (double)lastScale())));
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor *SzProcessor::createEditor() { return new SzEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new SzProcessor(); }
