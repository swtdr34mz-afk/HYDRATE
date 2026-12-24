/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HYDRATE) */
/* HYDRATE as a plugin (VST3) and a standalone app: the engine (dsp/Engine.h), every patch parameter for the host
 * (automation, saved with the project), the factory patches and the user's own as the host's programs, MIDI in
 * (notes, velocity, poly and channel aftertouch, pitch bend, mod wheel, breath, expression, sustain, any CC for the
 * mod matrix), the host's tempo and position for the arp, the synced LFOs, envelopes and delay. */
#pragma once
#include <memory>
#include "../common/SwtdGlide.h"
#include "SwtdGesture.h"
#include <juce_audio_utils/juce_audio_utils.h>
#include <atomic>
#include "Engine.h"
#include "SwtdMidiLearn.h"
#include "Presets.h"
#include "SwtdRemote.h"
#include "HwLink.h"
#include "HwLinkTable.h"

class HydrateProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    std::shared_ptr<void> uiKeep;   /* (the editor's drawn parts, see createEditor) */
private:
public:
    swtd::MidiLearn midiLearn;                   /* the plugin's own MIDI learn (saved with the project) */
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    HydrateProcessor();
    ~HydrateProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &layouts) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;

    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "DURST"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    /* A VST3 host (Cubase, FL Studio) sizes its program parameter when the plugin opens: a patch saved later lay
     * past that size, so the host answered the save with another patch. The VST3 host is told a fixed number
     * of slots instead; the slots past the real patches are empty. */
    static constexpr int HOST_PROGRAMS = 1024;
    int getNumPrograms() override { return wrapperType == wrapperType_VST3 ? juce::jmax(HOST_PROGRAMS, programCount()) : programCount(); }
    int programCount() const { return hy::factoryCount() + (int)userPatches.size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &destData) override;
    void setStateInformation(const void *data, int sizeInBytes) override;

    /* the patch's parameters */
    juce::AudioProcessorValueTreeState apvts;
    juce::RangedAudioParameter *param(int p) const { return prm[p]; }
    float value(int p) const;                  /* in its unit */
    /* HW LINK: the knobs turn a real Hydrasynth (src/HwLink.h); a knob goes as its travel, a step as its step */
    hw::HwLink hwLink{hw::DEVICE, "DURST", hw::table(), [this](int p) {
        return hw::stepped(p) ? value(p) - hy::pdef(p).lo : param(p)->getValue();
    }};
    void setValue(int p, float v);             /* (from the editor: a whole gesture) */
    void beginEdit(int p) { swtd::gestureBegin(prm[p]); }
    void endEdit(int p) { swtd::gestureEnd(prm[p]); }
    void setValueInGesture(int p, float v);
    void fxTypePicked(int p, float before);   /* (a new FX type: its template) */
    /* the step LFOs' steps (in the patch, not host parameters) */
    float stepValue(int lfo, int s) const;
    void setStep(int lfo, int s, float v);

    /* the editor's buttons that act on the engine */
    void tapEnvelope(int e) { tapEnv.store(e); }
    void panicNow() { panicPending.store(true); }
    std::atomic<bool> splitLearn{false};          /* LOW SPLIT waits for a key */
    std::atomic<int> learnedSplit{0};             /* that key, until the editor has put it in the parameter */

    /* what the engine shows */
    std::atomic<float> voiceLevel[hy::MAXV] = {};
    std::atomic<float> lfoNow[5] = {}, envNow[5] = {}, envPos[5] = {}, lfoPh[5] = {};
    float modShown(int p) const { return engine.modShown(p); }   /* (where the modulation has a knob now, -1: nowhere) */
    std::atomic<float> bpmNow{120.0f};
    std::atomic<bool> beatNow{false};
    std::atomic<int> arpStep{-1};
    std::atomic<int> voicesNow{0};
    bool liveWave(int o, float *y128) const { return engine.liveWave(o, y128); }   /* the display's LIVE wave */
    float scopeCopy(int i) const { return scope[(size_t)(i & 511)].load(std::memory_order_relaxed); }
    juce::MidiKeyboardState keyboardState;
    juce::MidiMessageCollector uiMidi;
    std::atomic<float> uiScale{0.8f};
    std::atomic<bool> uiScaleSet{false};
    std::atomic<bool> mpeOn{false};               /* MPE: each note its own bend, pressure and slide (saved with the project) */
    int mpeHeld[17] = {}, mpeRpn[17][2] = {};   /* (MPE detection) */

    /* patches */
    juce::String patchName() const;
    juce::String patchCategory() const;
    void setPatchName(const juce::String &);
    hy::Patch currentPatch() const;
    void loadPatch(const hy::Patch &p);        /* (the editor's INIT, RANDOM: a whole patch) */
    std::vector<hy::Patch> userPatches;
    std::vector<juce::String> userCategories;   /* the subfolder each one is in ("" = none) */
    static juce::File patchFolder();
    static juce::File patchFolder2();
    juce::File savedTo;                          /* where the last SAVE went */
    void loadUserPatches();
    void keepLegacyBank();
    /* the folder read again (after an import): the sound playing keeps its number */
    void rescanUser()
    {
        auto cur = getProgramName(program);
        loadUserPatches();
        if (getProgramName(program) != cur)
            for (int i = programCount(); --i >= 0;)
                if (getProgramName(i) == cur) {
                    program = i;
                    break;
                }
        updateHostDisplay(ChangeDetails().withProgramChanged(true));
    }
    int writePatch(const juce::String &name);

private:
    hy::Engine engine;
    juce::RangedAudioParameter *prm[hy::NPARAM] = {};
    std::atomic<float> *raw[hy::NPARAM] = {};
    float sent[hy::NPARAM] = {};
    swtd::Glide glide;                       /* knobs on their way: no steps, no clicks */
    int sentVoices = -1;
    int program = 0;
    float lastGain = -1.0f;
    std::atomic<bool> panicPending{false};
    std::atomic<int> tapEnv{-1};
    std::array<std::atomic<float>, 512> scope{};

    mutable juce::SpinLock patchLock;
    hy::Patch pending, live;                   /* live: the name, the steps (the editor's and the saves') */
    std::atomic<bool> pendingSet{false}, stepsDirty{false};

    void handleMidi(const juce::MidiMessage &m);
    void applyPatch(const hy::Patch &p, bool toHost);
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    static void patchToXml(const hy::Patch &p, juce::XmlElement &x);
    static bool patchFromXml(const juce::XmlElement &x, hy::Patch &p);

public:
    /* the phone remote (swtd-remote/): the main controls from a phone on the Wi-Fi */
    swtd::remote::Remote remote{"DURST", juce::Colour(0xff38d6c8), this};

private:
    void setupRemote();

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(HydrateProcessor)
};
