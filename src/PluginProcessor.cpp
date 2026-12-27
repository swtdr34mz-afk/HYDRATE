/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HYDRATE) */
#include "PluginProcessor.h"
#include "SwtdGesture.h"
#include "SwtdPresets.h"
#include <algorithm>
#include "SwtdWelcome.h"
#include "WindowSize.h"
#include "Fx.h"
#include "PluginEditor.h"
#include "SwtdFolder.h"

using namespace hy;

/* ------------------------------------------------------------------------------- parameters --- */
juce::AudioProcessorValueTreeState::ParameterLayout HydrateProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int p = 0; p < NPARAM; p++) {
        const ParamDef &d = pdef(p);
        juce::NormalisableRange<float> range(d.lo, d.hi, d.step, d.skew);
        if (d.curve)                                 /* (a knob curve measured on a Hydrasynth: the host's the same) */
            range = juce::NormalisableRange<float>(d.lo, d.hi, [p](float, float, float n) { return fromNorm(p, n); },
                                                   [p](float, float, float v) { return toNorm(p, v); });
        layout.add(std::make_unique<juce::AudioParameterFloat>(
            juce::ParameterID{d.id, 1}, d.name, range, d.def,
            juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction([p](float v, int) {
                    char t[48];
                    paramText(p, v, t, sizeof t);
                    return juce::String(t);
                })
                .withValueFromStringFunction([p](const juce::String &s) {
                    const ParamDef &q = pdef(p);
                    if (q.choice)
                        for (int i = (int)q.lo; i <= (int)q.hi; i++)
                            if (s.trim().equalsIgnoreCase(q.choice[i]))
                                return (float)i;
                    return s.getFloatValue();
                })));
    }
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"voices", 1}, "Voices",
                                                            juce::StringArray{"8 Voices", "16 Voices"}, 0));
    layout.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"quality", 1}, "Quality",
                                                            juce::StringArray{"ECO (1x)", "HIGH (2x)"}, 1));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"host_sync", 1}, "Host Sync", true));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"low_split", 1}, "Low Split", false));
    layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{"split_note", 1}, "Split Note", 1, 127, 48,
        juce::AudioParameterIntAttributes().withStringFromValueFunction([](int v, int) {
            return juce::MidiMessage::getMidiNoteName(v, true, true, 3);
        })));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"spread", 1}, "Voice Spread", juce::NormalisableRange<float>(0.0f, 1.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return juce::String(juce::roundToInt(v * 100.0f)) + " %";
        })));
    layout.add(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{"volume", 1}, "Master Volume", juce::NormalisableRange<float>(0.0f, 1.0f), 0.7f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction([](float v, int) {
            return v <= 0.0001f ? juce::String("-inf") : juce::String(20.0f * std::log10(v * v * 2.0f), 1) + " dB";
        })));
    /* VCM (not part of a sound: the instrument's own voice cards, for every sound; 0 = off) */
    layout.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{ "vcm", 1 }, "VCM", juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 0.0f,
                                                           juce::AudioParameterFloatAttributes().withLabel("%")));
    /* VOICE LIMIT (not part of a sound: kept with the project; at the end of the list, so older projects and automation stay) */
    layout.add(std::make_unique<juce::AudioParameterInt>(juce::ParameterID{ "voice_limit", 1 }, "Voice Limit", 1, MAXV, MAXV,
                                                         juce::AudioParameterIntAttributes().withStringFromValueFunction(
                                                             [](int v, int) { return v >= MAXV ? juce::String("Off") : juce::String(v); })));
    return layout;
}

HydrateProcessor::HydrateProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "HYDRATE", createLayout())
{
    for (int p = 0; p < NPARAM; p++) {
        prm[p] = apvts.getParameter(pdef(p).id);
        raw[p] = apvts.getRawParameterValue(pdef(p).id);
    }
    for (auto &s : scope)
        s.store(0.0f);
    keepLegacyBank();
    loadUserPatches();
    live = factory(0);
    applyPatch(live, true);
    setupRemote();
}

/* the phone remote: the eight macros and their buttons, the filters, the envelopes, the effects, arp and glide, the
 * patches (< >) and PANIC */
void HydrateProcessor::setupRemote()
{
    using K = swtd::remote::Kind;
    for (int m = 1; m <= 8; m++)
        remote.addParam("macro" + juce::String(m), "Macro " + juce::String(m), "MACROS");
    for (int m = 1; m <= 8; m++)
        remote.addParam("macro" + juce::String(m) + "_btn", "Button " + juce::String(m), "BUTTONS", K::toggle);
    for (auto [id, label] : {std::pair{"f1_cutoff", "F1 Cutoff"}, {"f1_reso", "F1 Reso"}, {"f1_env1", "F1 Env"}, {"f1_drive", "F1 Drive"},
                             {"f2_cutoff", "F2 Cutoff"}, {"f2_reso", "F2 Reso"}, {"f2_morph", "F2 Morph"}, {"amp_level", "Level"}})
        remote.addParam(id, label, "FILTER");
    for (auto [id, label] : {std::pair{"env1_attack", "E1 Attack"}, {"env1_decay", "E1 Decay"}, {"env1_sustain", "E1 Sustain"}, {"env1_release", "E1 Release"},
                             {"env2_attack", "Amp Attack"}, {"env2_decay", "Amp Decay"}, {"env2_sustain", "Amp Sustain"}, {"env2_release", "Amp Release"}})
        remote.addParam(id, label, "ENVELOPES");
    for (auto [id, label] : {std::pair{"dly_drywet", "Delay"}, {"dly_feedback", "Feedback"}, {"rev_drywet", "Reverb"}, {"rev_time", "Rev Time"},
                             {"detune", "Detune"}, {"stereowidth", "Width"}})
        remote.addParam(id, label, "FX");
    remote.addParam("arp_on", "Arp", "PERFORM", K::toggle);
    remote.addParam("arp_latch", "Latch", "PERFORM", K::toggle);
    remote.addParam("glide", "Glide", "PERFORM", K::toggle);
    remote.addParam("arp_mode", "Arp Mode", "PERFORM", K::choice);
    remote.addParam("arp_division", "Division", "PERFORM", K::choice);
    remote.addParam("glide_time", "Glide Time", "PERFORM");
    remote.addAction("panic", "Panic", "PERFORM", [this] { panicNow(); }, K::pad);
    remote.setPresetHooks([this](int d) {
                              const int n = programCount();
                              if (n > 0)
                                  setCurrentProgram((juce::jlimit(0, n - 1, program) + d + n) % n);
                          },
                          [this] { return patchName(); });
    remote.start();
}


float HydrateProcessor::value(int p) const { return raw[p]->load(std::memory_order_relaxed); }
/* a pre- or post-FX type picked on the panel: the new effect starts from its own template (its first preset), not from
 * the six values the previous effect left behind (before, a Compressor picked after Bypass came up as a BPM ducker at
 * +6 dB) */
void HydrateProcessor::fxTypePicked(int p, float before)
{
    for (int f = 0; f < 2; f++) {
        if (p != pFx(f, FX_TYPE))
            continue;
        int t = (int)std::lround(value(p));
        if (t == (int)std::lround(before) || t == FX_BYPASS)
            return;
        float p6[6], wet = -1.0f;
        fxPreset(t, 0, p6, wet);
        setValue(pFx(f, FX_PRESET), 0.0f);
        for (int k = 0; k < 6; k++)
            setValue(pFx(f, FX_P1 + k), p6[k]);
        if (wet >= 0.0f)
            setValue(pFx(f, FX_WET), wet);
    }
}
void HydrateProcessor::setValue(int p, float v)
{
    auto *q = prm[p];
    float before = value(p);
    swtd::gestureBegin(q);
    q->setValueNotifyingHost(q->convertTo0to1(juce::jlimit(pdef(p).lo, pdef(p).hi, v)));
    swtd::gestureEnd(q);
    fxTypePicked(p, before);
}
void HydrateProcessor::setValueInGesture(int p, float v)
{
    auto *q = prm[p];
    float before = value(p);
    q->setValueNotifyingHost(q->convertTo0to1(juce::jlimit(pdef(p).lo, pdef(p).hi, v)));
    fxTypePicked(p, before);
}
float HydrateProcessor::stepValue(int l, int s) const
{
    juce::SpinLock::ScopedLockType lock(patchLock);
    return live.step[l][s];
}
void HydrateProcessor::setStep(int l, int s, float v)
{
    {
        juce::SpinLock::ScopedLockType lock(patchLock);
        live.step[l][s] = juce::jlimit(-64.0f, 64.0f, v);
    }
    stepsDirty.store(true);
}

/* ------------------------------------------------------------------------------- patches --- */
void HydrateProcessor::applyPatch(const Patch &p, bool toHost)
{
    {
        juce::SpinLock::ScopedLockType lock(patchLock);
        pending = p;
        live = p;
    }
    if (toHost)
        for (int i = 0; i < NPARAM; i++) {
            auto *q = prm[i];
            q->setValueNotifyingHost(q->convertTo0to1(juce::jlimit(pdef(i).lo, pdef(i).hi, p.v[i])));
        }
    /* (the parameters first, the flag last: no block takes the new program with the old values) */
    pendingSet.store(true);
}
void HydrateProcessor::loadPatch(const Patch &p) { applyPatch(p, true); }

void HydrateProcessor::setCurrentProgram(int index)
{
    if (index < 0 || index >= programCount())
        return;
    program = index;
    applyPatch(index < factoryCount() ? factory(index) : userPatches[(size_t)(index - factoryCount())], true);
    updateHostDisplay(ChangeDetails().withProgramChanged(true));
}
const juce::String HydrateProcessor::getProgramName(int index)
{
    if (index >= 0 && index < factoryCount())
        return juce::String(factory(index).name);
    if (index >= factoryCount() && index < programCount())
        return juce::String(userPatches[(size_t)(index - factoryCount())].name);
    return {};
}
juce::String HydrateProcessor::patchName() const
{
    juce::SpinLock::ScopedLockType lock(patchLock);
    return juce::String(live.name);
}
juce::String HydrateProcessor::patchCategory() const
{
    juce::SpinLock::ScopedLockType lock(patchLock);
    return juce::String(live.category);
}
void HydrateProcessor::setPatchName(const juce::String &n)
{
    juce::SpinLock::ScopedLockType lock(patchLock);
    std::snprintf(live.name, NAME_LEN, "%s", n.substring(0, NAME_LEN - 1).toRawUTF8());
}
Patch HydrateProcessor::currentPatch() const
{
    Patch p;
    {
        juce::SpinLock::ScopedLockType lock(patchLock);
        p = live;
    }
    for (int i = 0; i < NPARAM; i++)
        p.v[i] = value(i);
    return p;
}

/* the patches' folder: DURST/Patches (until 2.0 the plugin was called HYDRATE: the first time, the patches saved
 * under the old name are copied over, the old folder stays as it was) */
static juce::File durstFolder(const juce::File &base)
{
    auto dst = base.getChildFile("DURST").getChildFile("Patches");
    auto old = base.getChildFile("HYDRATE").getChildFile("Patches");
    if (!dst.isDirectory() && old.isDirectory())
        old.copyDirectoryTo(dst);
    return dst;
}
juce::File HydrateProcessor::patchFolder()
{
    swtd::folder::of("HYDRATE"), swtd::folder::of("DURST");   /* old Documents/<name> folders move into the main folder */
    return durstFolder(swtd::folder::root());
}
/* the second place: when Windows keeps apps out of Documents (Controlled folder access, OneDrive), patches go here */
juce::File HydrateProcessor::patchFolder2()
{
    return durstFolder(juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory));
}
void HydrateProcessor::patchToXml(const Patch &p, juce::XmlElement &x)
{
    x.setAttribute("name", juce::String(p.name));
    x.setAttribute("category", juce::String(p.category));
    x.setAttribute("version", 1);
    for (int i = 0; i < NPARAM; i++)
        x.setAttribute(pdef(i).id, (double)p.v[i]);
    juce::MemoryBlock mb(p.step, sizeof p.step);
    x.setAttribute("steps", mb.toBase64Encoding());
}
bool HydrateProcessor::patchFromXml(const juce::XmlElement &x, Patch &p)
{
    patchInit(p);
    std::snprintf(p.name, NAME_LEN, "%s", x.getStringAttribute("name", "Patch").substring(0, NAME_LEN - 1).toRawUTF8());
    std::snprintf(p.category, sizeof p.category, "%s", x.getStringAttribute("category", "User").substring(0, 11).toRawUTF8());
    for (int i = 0; i < NPARAM; i++)
        p.v[i] = juce::jlimit(pdef(i).lo, pdef(i).hi, (float)x.getDoubleAttribute(pdef(i).id, pdef(i).def));
    juce::MemoryBlock mb;
    if (mb.fromBase64Encoding(x.getStringAttribute("steps")) && mb.getSize() == sizeof p.step)
        std::memcpy(p.step, mb.getData(), sizeof p.step);
    return true;
}
/* the factory is now the INIT PATCH and three SIGNATURE sounds; a player who had DURST before keeps the rest,
 * written once as their own programs into Programs/Legacy (new players start without it). Their own programs are
 * never touched. */
void HydrateProcessor::keepLegacyBank()
{
    bool usedBefore = winsize::file("HYDRATE").existsAsFile() || swtd::folder::of("DURST").isDirectory() || swtd::folder::of("HYDRATE").isDirectory();
    if (!welcome::firstRun("HYDRATE", usedBefore))
        return;
    auto folder = patchFolder().getChildFile("Legacy");
    if (!folder.createDirectory())
        return;
    for (int i = 0; i < legacyCount(); i++) {
        juce::XmlElement x("HYDRATEPATCH");
        patchToXml(legacy(i), x);
        auto f = folder.getChildFile(juce::String(i + 1).paddedLeft('0', 3) + " "
                                     + juce::File::createLegalFileName(juce::String(legacy(i).name)) + ".hydrate");
        if (!f.existsAsFile())
            x.writeTo(f);
    }
}

void HydrateProcessor::loadUserPatches()
{
    userPatches.clear();
    juce::StringArray names;
    userCategories.clear();
    /* the player's own (every subfolder a category: Bass, Pads ...), the second folder's, the old bank (Legacy) last */
    auto all = swtd::presets::scan(patchFolder(), "*.hydrate", {"HYDRATE"});
    auto loose = (int)std::count_if(all.begin(), all.end(), [](auto &e) { return e.category.isEmpty(); });
    auto second = patchFolder2().findChildFiles(juce::File::findFiles, false, "*.hydrate");
    second.sort();
    for (int k = second.size(); --k >= 0;)
        all.insert(all.begin() + loose, {second[k], {}});
    {
        for (auto &e : all)
            if (auto &f = e.file; auto xml = juce::XmlDocument::parse(f))
                if (xml->hasTagName("HYDRATEPATCH")) {
                    Patch p;
                    if (patchFromXml(*xml, p) && !names.contains(juce::String(p.name))) {
                        names.add(juce::String(p.name));
                        userPatches.push_back(p);
                        userCategories.push_back(e.category);
                    }
                }
    }
}
int HydrateProcessor::writePatch(const juce::String &name)
{
    auto clean = name.trim().substring(0, NAME_LEN - 1);
    if (clean.isEmpty())
        return -1;
    Patch p = currentPatch();
    std::snprintf(p.name, NAME_LEN, "%s", clean.toRawUTF8());
    if (juce::String(p.category).isEmpty() || juce::String(p.category) == "Init")
        std::snprintf(p.category, sizeof p.category, "User");
    juce::XmlElement xml("HYDRATEPATCH");
    patchToXml(p, xml);
    auto fname = juce::File::createLegalFileName(clean) + ".hydrate";
    bool ok = false;
    for (auto folder : {patchFolder(), patchFolder2()}) {
        folder.createDirectory();
        auto f = folder.getChildFile(fname);
        /* written and read back: only then it counts as saved */
        if (xml.writeTo(f) && f.existsAsFile() && juce::XmlDocument::parse(f) != nullptr) {
            savedTo = f;
            ok = true;
            break;
        }
    }
    if (!ok)
        return -1;
    setPatchName(clean);
    loadUserPatches();
    for (size_t i = 0; i < userPatches.size(); i++)
        if (juce::String(userPatches[i].name) == clean) {
            program = factoryCount() + (int)i;
            updateHostDisplay(ChangeDetails().withProgramChanged(true));
            return program;
        }
    return -1;
}

/* ------------------------------------------------------------------------------- the block --- */
bool HydrateProcessor::isBusesLayoutSupported(const BusesLayout &layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void HydrateProcessor::prepareToPlay(double sampleRate, int)
{
    glide.prepare(sampleRate, prm);
    for (int i = 0; i < NPARAM; i++)
        if (params()[(size_t)i].kind == K_WAVE)
            glide.stay(i);                      /* (a wave of the list, not the ones between) */
    uiMidi.reset(sampleRate);
    engine.prepare(sampleRate);
    Patch cur = currentPatch();
    {
        juce::SpinLock::ScopedLockType lock(patchLock);
        pending = cur;
    }
    pendingSet.store(true);
    lastGain = -1.0f;
    std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
}

void HydrateProcessor::handleMidi(const juce::MidiMessage &m)
{
    /* a learned CC comes first (the fixed CCs below skip it); an MPE note's own CCs stay the note's */
    if (midiLearn.handle(m, *this, mpeOn && m.getChannel() >= 2))
        return;
    engine.setMpe(mpeOn.load());
    const int ch = m.getChannel();
    /* MPE switches itself on: the controller's MPE message (RPN 6 on channel 1), or notes held on two member
       channels (2..16) at once */
    if (ch >= 1 && ch <= 16) {
        if (m.isController()) {
            const int c = m.getControllerNumber(), v = m.getControllerValue();
            if (c == 101) mpeRpn[ch][0] = v;
            else if (c == 100) mpeRpn[ch][1] = v;
            else if (c == 6 && ch == 1 && mpeRpn[1][0] == 0 && mpeRpn[1][1] == 6) mpeOn = v > 0;
        } else if (ch >= 2 && m.isNoteOn()) {
            for (int c = 2; c <= 16; c++) if (c != ch && mpeHeld[c] > 0) mpeOn = true;
            mpeHeld[ch]++;
        } else if (ch >= 2 && m.isNoteOff() && mpeHeld[ch] > 0) mpeHeld[ch]--;
    }
    if (m.isNoteOn()) {
        if (splitLearn.exchange(false)) {          /* LOW SPLIT: the first key after switching on sets the split */
            learnedSplit.store(m.getNoteNumber());
            engine.setSplit(true, m.getNoteNumber());
        }
        engine.noteOn(m.getNoteNumber(), m.getFloatVelocity(), ch);
    }
    else if (m.isNoteOff())
        engine.noteOff(m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isPitchWheel())
        engine.bend((float)(m.getPitchWheelValue() - 8192) / 8192.0f, ch);
    else if (m.isChannelPressure())
        engine.aftertouch((float)m.getChannelPressureValue() / 127.0f, ch);
    else if (m.isAftertouch())
        engine.polyAftertouch(m.getNoteNumber(), (float)m.getAfterTouchValue() / 127.0f);
    else if (m.isSustainPedalOn() || m.isSustainPedalOff())
        engine.sustain(m.isSustainPedalOn());
    else if (m.isController()) {
        int cc = m.getControllerNumber();
        float v = (float)m.getControllerValue() / 127.0f;
        engine.cc(cc, v, ch);
        if (cc == 74 && mpeOn.load() && ch >= 2)       /* (MPE slide: the note's own, nothing else) */
            return;
        switch (cc) {
        case 1: engine.modWheel(v); break;
        case 120: engine.panic(); break;
        case 123: engine.allOff(); break;
        case 121:
            engine.bend(0.0f);
            engine.modWheel(0.0f);
            engine.aftertouch(0.0f);
            engine.sustain(false);
            break;
        default: break;
        }
    } else if (m.isAllNotesOff() || m.isAllSoundOff())
        engine.allOff();
        std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
}

void HydrateProcessor::processBlock(juce::AudioBuffer<float> &buffer, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals noDenormals;
    if (auto *vcmp = apvts.getRawParameterValue("vcm")) engine.setVcm(vcmp->load() / 100.0f);   /* (VCM) */
    const int n = buffer.getNumSamples();
    float *L = buffer.getWritePointer(0), *R = buffer.getWritePointer(buffer.getNumChannels() > 1 ? 1 : 0);

    if (pendingSet.exchange(false)) {
        Patch p;
        bool got = false;
        {
            juce::SpinLock::ScopedTryLockType lock(patchLock);   /* (never wait for the message thread here) */
            if (lock.isLocked()) {
                p = pending;
                got = true;
            }
        }
        if (!got)
            pendingSet.store(true);                              /* busy: the next block */
        else {
            engine.setPatch(p);
            for (int i = 0; i < NPARAM; i++) {
                sent[i] = p.v[i];
                glide.to(i, p.v[i], true);              /* (a whole patch: no gliding) */
            }
        }
    }
    if (stepsDirty.load()) {
        juce::SpinLock::ScopedTryLockType lock(patchLock);
        if (lock.isLocked()) {
            for (int l = 0; l < 5; l++)
                for (int s = 0; s < NSTEP; s++)
                    engine.setStep(l, s, live.step[l][s]);
            stepsDirty.store(false);
        }
    }
    for (int i = 0; i < NPARAM; i++) {
        float v = value(i);
        if (v != sent[i]) {
            if (!glide.to(i, v))
                engine.setParam(i, v);
            sent[i] = v;
        }
    }
    glide.settle([&](int i, float v) { engine.setParam(i, v); });
    int voices = apvts.getRawParameterValue("voices")->load() > 0.5f ? 16 : 8;
    engine.setVoiceLimit((int)std::lround(apvts.getRawParameterValue("voice_limit")->load()));
    engine.setVoices(voices);                    /* (nothing happens while both stay) */
    engine.setQuality(apvts.getRawParameterValue("quality")->load() > 0.5f ? 1 : 0);
    {
        int ln = learnedSplit.load();
        int sn = ln > 0 ? ln : (int)apvts.getRawParameterValue("split_note")->load();
        engine.setSplit(apvts.getRawParameterValue("low_split")->load() > 0.5f, sn);
        engine.setSpread(apvts.getRawParameterValue("spread")->load());
    }
    if (panicPending.exchange(false)) {
        engine.panic();
        std::fill(std::begin(mpeHeld), std::end(mpeHeld), 0);   /* (a lost note-off must not switch MPE on later) */
    }
    int te = tapEnv.exchange(-1);
    if (te >= 0)
        engine.tapTrigger(te);

    bool sync = apvts.getRawParameterValue("host_sync")->load() > 0.5f;
    double bpm = 0.0, ppq = 0.0;
    bool playing = false;
    if (auto *ph = getPlayHead())
        if (auto pos = ph->getPosition()) {
            if (auto b = pos->getBpm())
                bpm = *b;
            playing = pos->getIsPlaying();
            if (auto q = pos->getPpqPosition())
                ppq = *q;
        }
    engine.host(playing, ppq, bpm, sync && bpm > 10.0);

    uiMidi.removeNextBlockOfMessages(midi, n);
    keyboardState.processNextMidiBuffer(midi, 0, n, true);

    int done = 0;
    auto render = [&](int from, int len) {
        glide.render(len, [&](int i, float v) { engine.setParam(i, v); },
                     [&](int at, int k) { engine.render(L + from + at, R + from + at, k); });
    };
    for (const auto meta : midi) {
        int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > done) {
            render(done, at - done);
            done = at;
        }
        handleMidi(meta.getMessage());
    }
    if (n > done)
        render(done, n - done);

    for (int v = 0; v < MAXV; v++)
        voiceLevel[v].store(engine.voiceLevel(v), std::memory_order_relaxed);
    for (int k = 0; k < 5; k++) {
        lfoNow[k].store(engine.lfoShown(k), std::memory_order_relaxed);
        envNow[k].store(engine.envShown(k), std::memory_order_relaxed);
        envPos[k].store(engine.envPosShown(k), std::memory_order_relaxed);
        lfoPh[k].store(engine.lfoPhShown(k), std::memory_order_relaxed);
    }
    engine.publishMod();
    bpmNow.store(engine.bpmNow(), std::memory_order_relaxed);
    beatNow.store(engine.beatLed(), std::memory_order_relaxed);
    arpStep.store(engine.arpStepShown(), std::memory_order_relaxed);
    voicesNow.store(engine.voicesSounding(), std::memory_order_relaxed);
    for (int i = 0; i < 512; i++)
        scope[(size_t)i].store(engine.scopeAt(SCOPE - 512 + i), std::memory_order_relaxed);

    float vol = apvts.getRawParameterValue("volume")->load();
    float gain = vol * vol * 2.0f;
    if (lastGain < 0.0f)
        lastGain = gain;
    buffer.applyGainRamp(0, 0, n, lastGain, gain);
    if (buffer.getNumChannels() > 1)
        buffer.applyGainRamp(1, 0, n, lastGain, gain);
    lastGain = gain;
    for (int c = 2; c < buffer.getNumChannels(); c++)
        buffer.clear(c, 0, n);
}

/* ------------------------------------------------------------------------------ state --- */
void HydrateProcessor::getStateInformation(juce::MemoryBlock &destData)
{
    auto state = apvts.copyState();
    state.setProperty("program", program, nullptr);
    state.setProperty("programName", getProgramName(program), nullptr);   /* (found by name if the list changed) */
    state.setProperty("uiScale", (double)uiScale.load(), nullptr);
    state.setProperty("uiScaleSet", uiScaleSet.load(), nullptr);
    state.setProperty("mpe", mpeOn.load(), nullptr);
    midiLearn.save(state, *this);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    auto *pg = xml->createNewChildElement("HYDRATEPATCH");
    patchToXml(currentPatch(), *pg);
    copyXmlToBinary(*xml, destData);
}

void HydrateProcessor::setStateInformation(const void *data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (!xml || !xml->hasTagName(apvts.state.getType()))
        return;
    Patch p;
    bool hasPatch = false;
    if (auto *pg = xml->getChildByName("HYDRATEPATCH")) {
        hasPatch = patchFromXml(*pg, p);
        xml->removeChildElement(pg, true);
    }
    auto state = juce::ValueTree::fromXml(*xml);
    program = (int)state.getProperty("program", 0);
    if (state.hasProperty("programName")) {   /* (a preset added or removed keeps the right one) */
        const auto want = state.getProperty("programName").toString();
        if (getProgramName(program) != want)
            for (int i = 0; i < programCount(); i++)
                if (getProgramName(i) == want) {
                    program = i;
                    break;
                }
    }
    state.removeProperty("programName", nullptr);
    program = juce::jlimit(0, juce::jmax(0, programCount() - 1), program);   /* (never past the list: COMPARE reads it) */
    uiScale = (float)(double)state.getProperty("uiScale", 0.8);
    uiScaleSet = (bool)state.getProperty("uiScaleSet", false);
    mpeOn = (bool)state.getProperty("mpe", false);
    midiLearn.load(state, *this);
    apvts.replaceState(state);
    if (hasPatch) {
        for (int i = 0; i < NPARAM; i++)
            p.v[i] = value(i);
        applyPatch(p, false);
    }
}

namespace { struct UiKeep {
    juce::SharedResourcePointer<hyui::UiResources> r0;
};

} // namespace

juce::AudioProcessorEditor *HydrateProcessor::createEditor() {
    /* the drawn panel (knobs, keys, textures) kept while the plugin is loaded, not only while a window is open:
       closing and opening the editor draws nothing again (freed with this instance, on the message thread) */
    if (!uiKeep) uiKeep = std::make_shared<UiKeep>(); return new HydrateEditor(*this); }

juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new HydrateProcessor(); }
