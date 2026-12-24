/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
#include "PluginProcessor.h"
#include "SwtdGesture.h"
#include "SwtdPresets.h"
#include "PluginEditor.h"
#include "SwtdWelcome.h"
#include <cmath>
#include "SwtdFolder.h"

/* ------------------------------------------------------------------------------- parameters --- */
juce::String szValueText(int i, float v)
{
    char t[48];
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
            for (int k = 0; k <= d->max; k++) ch.add(d->choice[k]);
            layout.add(std::make_unique<juce::AudioParameterChoice>(id, d->name, ch, (int)def[i]));
        } else {
            layout.add(std::make_unique<juce::AudioParameterInt>(id, d->name, d->min, d->max, (int)def[i],
                juce::AudioParameterIntAttributes().withStringFromValueFunction([i](int v, int) { return szValueText(i, (float)v); })));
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
    {   /* the view and its sizes last used (a new instance opens as the last one closed) */
        auto xml = juce::XmlDocument::parse(swtd::folder::of("SCHULTZ").getChildFile("settings.xml"));
        for (int i = 0; i < NVIEW; i++) {   /* (0: never set - the editor then takes 70 % of the screen at most) */
            const double s = xml ? xml->getDoubleAttribute(i == 0 ? juce::String("uiScale") : "uiScale" + juce::String(i), 0.0) : 0.0;
            viewScale[i].store(s > 0.0 ? (float)juce::jlimit(0.4, 2.0, s) : 0.0f);
        }
        view.store(xml ? juce::jlimit(0, NVIEW - 1, xml->getIntAttribute("view", 0)) : 0);
    }
    keepLegacyBank();
    loadUserPresets();
    setupRemote();
}

/* the phone remote: the filter, both envelopes, the mix, the arpeggiator, portamento, ALL OFF and the programs (< >) */
void SzProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    for (auto [p, label] : {std::pair{(int)P_CUTOFF, "Cutoff"}, {(int)P_RES, "Resonance"}, {(int)P_F_ENV, "Env Amount"}, {(int)P_F_KEY, "Keytrack"},
                            {(int)P_F_MOD, "Mod Amount"}, {(int)P_PM_AMT, "Pitch Mod"}})
        remote.addParam(paramId(p), label, "FILTER");
    for (auto [p, label] : {std::pair{(int)P_E1_A, "E1 Attack"}, {(int)P_E1_D, "E1 Decay"}, {(int)P_E1_S, "E1 Sustain"}, {(int)P_E1_R, "E1 Release"},
                            {(int)P_E2_A, "E2 Attack"}, {(int)P_E2_D, "E2 Decay"}, {(int)P_E2_S, "E2 Sustain"}, {(int)P_E2_R, "E2 Release"}})
        remote.addParam(paramId(p), label, "ENVELOPES");
    for (auto [p, label] : {std::pair{(int)P_MX_O1, "Osc 1"}, {(int)P_MX_O2, "Osc 2"}, {(int)P_MX_O3, "Osc 3"}, {(int)P_MX_NOISE, "Noise"},
                            {(int)P_VOLUME, "Volume"}})
        remote.addParam(paramId(p), label, "MIX", K::fader);
    remote.addParam(paramId(P_AR_ACTIVE), "Arp", "PERFORM", K::toggle);
    remote.addParam(paramId(P_AR_TEMPO), "Arp Tempo", "PERFORM");
    remote.addParam(paramId(P_AR_RANGE), "Arp Range", "PERFORM");
    remote.addParam(paramId(P_PORTA), "Portamento", "PERFORM");
    remote.addParam(paramId(P_L1_SPEED), "LFO 1 Speed", "PERFORM");
    remote.addAction("alloff", "All Off", "PERFORM", [this] { panicRequest = 1; }, K::pad);
    remote.setPresetHooks([this](int d) {
                              const int n = numSounds();
                              if (n > 0)
                                  loadSound((juce::jlimit(0, n - 1, sound) + d + n) % n);
                          },
                          [this] { return soundName(sound); });
    remote.start();
}


/* the view and its sizes last used, in Documents/SCHULTZ/settings.xml (beside the presets) */
static juce::File settingsFile()
{
    return swtd::folder::of("SCHULTZ").getChildFile("settings.xml");
}
void SzProcessor::rememberView()
{
    juce::XmlElement xml("SCHULTZSETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    for (int i = 0; i < NVIEW; i++) if (viewScale[i].load() > 0.0f) xml.setAttribute(i == 0 ? "uiScale" : "uiScale" + juce::String(i), (double)viewScale[i].load());
    xml.setAttribute("view", view.load());
    settingsFile().getParentDirectory().createDirectory();
    xml.writeTo(settingsFile());
}

SzProcessor::~SzProcessor() { cancelPendingUpdate(); sz_free(engine); }

bool SzProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() ||
           layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void SzProcessor::prepareToPlay(double sampleRate, int)
{
    glide.prepare(sampleRate, params);
    sz_set_rate(engine, (float)sampleRate);
    for (int i = 0; i < SZ_NPARAM; i++) sent[i] = -1.0f;
    sendParams(true);
    keyboardState.reset();
}

void SzProcessor::sendParams(bool all)
{
    for (int i = 0; i < SZ_NPARAM; i++) {
        float v = raw[(size_t)i]->load();
        if (all || v != sent[i]) { if (!glide.to(i, v, all)) sz_param(engine, i, v); sent[i] = v; }
    }
    glide.settle([&](int i, float v) { sz_param(engine, i, v); });
}

/* ------------------------------------------------------------------------------------ MIDI --- */
void SzProcessor::handleMidi(const juce::MidiMessage &m)
{
    /* a learned CC comes first (the fixed CCs below skip it); an MPE note's own CCs stay the note's */
    if (midiLearn.handle(m, *this, false))
        return;
    if (m.isNoteOn()) midiSeen.store(midiSeen.load() + 1);
    if (m.isNoteOn()) sz_note_on(engine, m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff()) sz_note_off(engine, m.getNoteNumber());
    else if (m.isPitchWheel()) sz_bend(engine, (float)(m.getPitchWheelValue() - 8192) / 8192.0f);
    else if (m.isChannelPressure()) sz_pressure(engine, (float)m.getChannelPressureValue() / 127.0f);
    else if (m.isAftertouch()) sz_pressure(engine, (float)m.getAfterTouchValue() / 127.0f);
    else if (m.isController()) {
        int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (cc == 64) sz_sustain(engine, v >= 64);
        else if (cc == 121) { sz_bend(engine, 0); sz_cc(engine, 1, 0); sz_cc(engine, 2, 0); sz_pressure(engine, 0); sz_brightness(engine, 0.5f); }
        else if (cc == 120 || cc == 123) sz_all_off(engine);
        else sz_cc(engine, cc, (float)v / 127.0f);   /* (1 mod wheel, 2 breath, CONTROL X, 74 around the CUTOFF knob) */
    } else if (m.isAllNotesOff()) sz_all_off(engine);
}

void SzProcessor::handleAsyncUpdate()
{
    std::vector<float> v;
    {
        const juce::SpinLock::ScopedLockType lock(dumpLock);
        if (!dumpWaiting) return;
        v = dumpIn; dumpWaiting = false;
    }
    applyValues(v);
}

void SzProcessor::applyValues(const std::vector<float> &v)
{
    for (int i = 0; i < SZ_NPARAM; i++) {
        auto *p = params[(size_t)i];
        swtd::gestureBegin(p);
        p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(sz_param_min(i), sz_param_max(i), v[(size_t)i])));
        swtd::gestureEnd(p);
    }
    soundArrived.store(soundArrived.load() + 1);
}

void SzProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    int n = buffer.getNumSamples();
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
    auto render = [&](int from, int len) {
        glide.render(len, [&](int i, float v) { sz_param(engine, i, v); },
                     [&](int at, int k) { sz_render(engine, l + from + at, r + from + at, k); });
    };
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) { render(pos, at - pos); pos = at; }
        handleMidi(meta.getMessage());
    }
    if (pos < n) render(pos, n - pos);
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
static bool keptOnProgramChange(int i) { return i == P_QUALITY; }   /* (settings, not sound) */

void SzProcessor::loadSound(int index)
{
    if (index < 0 || index >= numSounds()) return;
    sound = index;
    std::vector<float> v((size_t)SZ_NPARAM);
    if (index < SZ_NPRESETS) sz_preset_values(index, v.data());
    else v = userPresets[(size_t)(index - SZ_NPRESETS)].v;
    for (int i = 0; i < SZ_NPARAM; i++) {
        if (keptOnProgramChange(i)) continue;
        auto *p = params[(size_t)i];
        p->setValueNotifyingHost(p->convertTo0to1(v[(size_t)i]));
    }
    if (index < SZ_NPRESETS) { hostProgram = index; updateHostDisplay(ChangeDetails().withProgramChanged(true)); }
}

juce::String SzProcessor::soundName(int index) const
{
    if (index >= 0 && index < SZ_NPRESETS) return SZ_PRESETS[index].name;
    if (index >= SZ_NPRESETS && index < numSounds()) return userPresets[(size_t)(index - SZ_NPRESETS)].name;
    return {};
}

juce::String SzProcessor::soundGroup(int index) const
{
    if (index >= 0 && index < SZ_NPRESETS) return SZ_PRESETS[index].category;
    if (index >= SZ_NPRESETS && index < numSounds()) {
        auto &b = userPresets[(size_t)(index - SZ_NPRESETS)].bank;
        return b.isEmpty() ? juce::String("USER") : b;
    }
    return {};
}

juce::File SzProcessor::presetFolder()
{
    return swtd::folder::of("SCHULTZ").getChildFile("Presets");
}

/* the factory is now the INIT PATCH and three SIGNATURE sounds; a player who had SCHULTZ before keeps the old bank,
 * written once as their own presets into Presets/Legacy (a bank of its own; new players start without it). Their own
 * presets are never touched. */
void SzProcessor::keepLegacyBank()
{
    bool usedBefore = settingsFile().existsAsFile() || presetFolder().getParentDirectory().isDirectory();
    if (!welcome::firstRun("SCHULTZ", usedBefore))
        return;
    std::vector<float> v((size_t)SZ_NPARAM);
    for (int k = 0; k < SZ_NLEGACY; k++) {
        sz_legacy_values(k, v.data());
        savePresetValues(juce::String(SZ_LEGACY[k].name), v, false, "Legacy");
    }
}

void SzProcessor::loadUserPresets()
{
    userPresets.clear();
    float def[SZ_NPARAM];
    sz_preset_values(0, def);
    auto read = [&](const juce::File &f, const juce::String &bank) {
            if (auto xml = juce::XmlDocument::parse(f)) {
                if (!xml->hasTagName("SCHULTZPRESET")) return;
                UserPreset u;
                u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
                u.bank = bank;
                u.v.resize((size_t)SZ_NPARAM);
                for (int i = 0; i < SZ_NPARAM; i++)
                    u.v[(size_t)i] = juce::jlimit(sz_param_min(i), sz_param_max(i), (float)xml->getDoubleAttribute("p" + juce::String(i), def[i]));
                userPresets.push_back(std::move(u));
            }
    };
    /* the user's own (USER) first, then each folder as a bank of its own (any depth), Legacy last */
    for (auto &e : swtd::presets::scan(presetFolder(), "*.schultz"))
        read(e.file, e.category.toUpperCase());
}

int SzProcessor::savePreset(const juce::String &name)
{
    std::vector<float> v((size_t)SZ_NPARAM);
    for (int i = 0; i < SZ_NPARAM; i++) v[(size_t)i] = value(i);
    return savePresetValues(name, v);
}

int SzProcessor::savePresetValues(const juce::String &name, const std::vector<float> &v, bool reload, const juce::String &bank)
{
    auto clean = name.trim().toUpperCase().substring(0, 20);
    if (clean.isEmpty()) return -1;
    juce::XmlElement xml("SCHULTZPRESET");
    xml.setAttribute("name", clean);
    xml.setAttribute("version", 1);
    for (int i = 0; i < SZ_NPARAM; i++) xml.setAttribute("p" + juce::String(i), (double)v[(size_t)i]);
    auto folder = bank.isEmpty() ? presetFolder() : presetFolder().getChildFile(bank);
    folder.createDirectory();
    if (!xml.writeTo(folder.getChildFile(juce::File::createLegalFileName(clean) + ".schultz"))) return -1;
    if (!reload) return 0;
    loadUserPresets();
    for (size_t i = 0; i < userPresets.size(); i++)
        if (userPresets[i].name == clean && userPresets[i].bank.isEmpty() == bank.isEmpty()) {
            sound = SZ_NPRESETS + (int)i;
            return sound;
        }
    return -1;
}

/* ----------------------------------------------------------------------------------- state --- */
void SzProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto state = apvts.copyState();
    midiLearn.save(state, *this);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("program", sound);
    xml->setAttribute("soundName", soundName(sound));
    xml->setAttribute("soundGroup", soundGroup(sound));
    xml->setAttribute("view", view.load());
    for (int i = 0; i < NVIEW; i++) if (viewScale[i].load() > 0.0f) xml->setAttribute(i == 0 ? "uiScale" : "uiScale" + juce::String(i), (double)viewScale[i].load());
    copyXmlToBinary(*xml, dest);
}

void SzProcessor::setStateInformation(const void *data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml || !xml->hasTagName(apvts.state.getType())) return;
    {   /* the sound it was on: found again by its name and group (the files may have changed since), else its number */
        auto nm = xml->getStringAttribute("soundName"), gr = xml->getStringAttribute("soundGroup");
        sound = juce::jlimit(0, numSounds() - 1, xml->getIntAttribute("program", 0));
        if (nm.isNotEmpty())
            for (int i = 0; i < numSounds(); i++)
                if (soundName(i) == nm && soundGroup(i) == gr) { sound = i; break; }
        hostProgram = sound < SZ_NPRESETS ? sound : hostProgram;
    }
    view.store(juce::jlimit(0, NVIEW - 1, xml->getIntAttribute("view", view.load())));
    for (int i = 0; i < NVIEW; i++) {
        auto a = i == 0 ? juce::String("uiScale") : "uiScale" + juce::String(i);
        if (const double s = xml->getDoubleAttribute(a, 0.0); s > 0.0) viewScale[i].store((float)juce::jlimit(0.4, 2.0, s));
    }
    auto mlState = juce::ValueTree::fromXml(*xml);
    midiLearn.load(mlState, *this);
    apvts.replaceState(mlState);
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<sz_ui::UiResources> r0;
};

} // namespace

juce::AudioProcessorEditor *SzProcessor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new SzEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new SzProcessor(); }
