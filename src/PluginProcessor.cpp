/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (SCHULTZ) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "SwtdWelcome.h"
#include <cmath>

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
        static const float D[NVIEW] = { 0.85f, 1.0f, 1.0f };
        auto xml = juce::XmlDocument::parse(juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("SCHULTZ").getChildFile("settings.xml"));
        for (int i = 0; i < NVIEW; i++)
            viewScale[i].store(xml ? (float)juce::jlimit(0.4, 2.0, xml->getDoubleAttribute(i == 0 ? "uiScale" : "uiScale" + juce::String(i), D[i])) : D[i]);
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
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("SCHULTZ").getChildFile("settings.xml");
}
void SzProcessor::rememberView()
{
    juce::XmlElement xml("SCHULTZSETTINGS");
    if (auto old = juce::XmlDocument::parse(settingsFile())) xml = *old;
    for (int i = 0; i < NVIEW; i++) xml.setAttribute(i == 0 ? "uiScale" : "uiScale" + juce::String(i), (double)viewScale[i].load());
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
    else if (m.isSysEx()) {   /* a program dump from the hardware (or a librarian): it becomes the sound being played */
        auto *d = m.getRawData();
        int n = m.getRawDataSize();
        if (n >= SZ_SYSEX_LEN && d[1] == 0x3E && d[2] == 0x0B) {
            const juce::SpinLock::ScopedTryLockType lock(dumpLock);
            if (lock.isLocked()) {
                for (int i = 0; i < SZ_NPARAM; i++) dumpIn[(size_t)i] = raw[(size_t)i]->load();
                if (sz_sysex_decode(d, n, dumpIn.data()) >= 0) { dumpWaiting = true; triggerAsyncUpdate(); }
            }
        }
    }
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
        p->beginChangeGesture();
        p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(sz_param_min(i), sz_param_max(i), v[(size_t)i])));
        p->endChangeGesture();
    }
    soundArrived.store(soundArrived.load() + 1);
}

/* ------------------------------------------------------------------------------ SysEx files --- */
static void collectDumps(const juce::File &f, std::vector<std::vector<juce::uint8>> &out)
{
    juce::MemoryBlock mb;
    if (!f.loadFileAsData(mb)) return;
    auto *d = (const juce::uint8 *)mb.getData();
    size_t n = mb.getSize();
    if (n >= 4 && d[0] == 'M' && d[1] == 'T' && d[2] == 'h' && d[3] == 'd') {   /* a MIDI file: its SysEx events */
        juce::MemoryInputStream in(mb, false);
        juce::MidiFile mf;
        if (!mf.readFrom(in)) return;
        for (int t = 0; t < mf.getNumTracks(); t++)
            for (auto *e : *mf.getTrack(t))
                if (e->message.isSysEx()) {
                    auto *r = e->message.getRawData();
                    out.emplace_back(r, r + e->message.getRawDataSize());
                }
        return;
    }
    for (size_t i = 0; i < n; i++)   /* raw SysEx: every F0 .. F7 */
        if (d[i] == 0xF0) {
            size_t j = i + 1;
            while (j < n && d[j] != 0xF7) j++;
            if (j < n) out.emplace_back(d + i, d + j + 1);
            i = j;
        }
}

juce::String SzProcessor::importDumps(const juce::File &f)
{
    std::vector<std::vector<juce::uint8>> msgs;
    collectDumps(f, msgs);
    std::vector<std::vector<float>> sounds;
    std::vector<float> cur((size_t)SZ_NPARAM);
    for (int i = 0; i < SZ_NPARAM; i++) cur[(size_t)i] = value(i);
    for (auto &m : msgs) {
        auto v = cur;
        if (sz_sysex_decode(m.data(), (int)m.size(), v.data()) >= 0) sounds.push_back(std::move(v));
    }
    if (sounds.empty()) return "No SCHULTZ / Pulse sounds in this file (it needs program dumps: F0 3E 0B ...).";
    if (sounds.size() == 1) { applyValues(sounds[0]); return {}; }
    auto base = f.getFileNameWithoutExtension().toUpperCase().retainCharacters("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -_").trim().substring(0, 15).trim();
    if (base.isEmpty()) base = "SYSEX";
    auto folder = presetFolder().getChildFile(base);
    if (folder.isDirectory())   /* (the same bank again: its old files go) */
        for (auto &old : folder.findChildFiles(juce::File::findFiles, false, "*.schultz")) old.deleteFile();
    for (size_t i = 0; i < sounds.size(); i++) {
        auto name = base + " " + juce::String((int)i + 1).paddedLeft('0', 2);
        if (savePresetValues(name, sounds[i], false, base) < 0) return "Could not save the sounds in " + folder.getFullPathName();
    }
    loadUserPresets();
    for (int i = 0; i < (int)userPresets.size(); i++)
        if (userPresets[(size_t)i].bank == base) { loadSound(SZ_NPRESETS + i); break; }
    return juce::String((int)sounds.size()) + " sounds loaded as the bank " + base + " (in the list under " + base + ").";
}

bool SzProcessor::exportSysex(const juce::File &f)
{
    float v[SZ_NPARAM];
    for (int i = 0; i < SZ_NPARAM; i++) v[i] = value(i);
    unsigned char m[SZ_SYSEX_LEN];
    sz_sysex_encode(v, 0, m);
    f.deleteFile();
    return f.replaceWithData(m, SZ_SYSEX_LEN);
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
    return juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("SCHULTZ").getChildFile("Presets");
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
    auto read = [&](const juce::File &dir, const juce::String &bank) {
        auto files = dir.findChildFiles(juce::File::findFiles, false, "*.schultz");
        files.sort();
        for (auto &f : files)
            if (auto xml = juce::XmlDocument::parse(f)) {
                if (!xml->hasTagName("SCHULTZPRESET")) continue;
                UserPreset u;
                u.name = xml->getStringAttribute("name", f.getFileNameWithoutExtension());
                u.bank = bank;
                u.v.resize((size_t)SZ_NPARAM);
                for (int i = 0; i < SZ_NPARAM; i++)
                    u.v[(size_t)i] = juce::jlimit(sz_param_min(i), sz_param_max(i), (float)xml->getDoubleAttribute("p" + juce::String(i), def[i]));
                userPresets.push_back(std::move(u));
            }
    };
    read(presetFolder(), {});   /* the user's own: USER */
    auto banks = presetFolder().findChildFiles(juce::File::findDirectories, false);
    banks.sort();
    for (auto &d : banks) read(d, d.getFileName().toUpperCase());   /* each folder: a bank of its own */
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
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    xml->setAttribute("program", sound);
    xml->setAttribute("soundName", soundName(sound));
    xml->setAttribute("soundGroup", soundGroup(sound));
    xml->setAttribute("view", view.load());
    for (int i = 0; i < NVIEW; i++) xml->setAttribute(i == 0 ? "uiScale" : "uiScale" + juce::String(i), (double)viewScale[i].load());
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
        viewScale[i].store((float)juce::jlimit(0.4, 2.0, xml->getDoubleAttribute(a, (double)viewScale[i].load())));
    }
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor *SzProcessor::createEditor() { return new SzEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new SzProcessor(); }
