/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DURST) */
/* The ACID skin's panel: HYDRATE's first layout (1.5.4), its sections a little rearranged (ARPEGGIATOR in the middle,
 * MASTER CONTROL on the right), drawn in the steel look lit acid green. Shown by the editor in place of the panel
 * while the skin is ACID - or ORIGINAL: the first panel as it was (MAIN SYSTEMS, MASTER CONTROL, ARPEGGIATOR, the signal
 * flow in MODULE SELECT, orange print), its parts rendered from 3D models. */
#pragma once
#include "ModDot.h"
#include "TipsText.h"
#include "PluginProcessor.h"
#include "ui/Look.h"
#include "SwtdHelp.h"
#include <functional>

namespace classic
{
class HydratePanel : public juce::Component, private juce::Timer
{
public:
    swtd::Found tipAt(juce::Point<float> p);      /* (tooltips: the control there, SwtdHelp.h) */
    static constexpr int W = 1714, H = 1060;   /* (wider than the other looks: MASTER CONTROL's display as wide as theirs) */
    explicit HydratePanel(HydrateProcessor &);
    ~HydratePanel() override;
    void paint(juce::Graphics &) override;
    void mouseDown(const juce::MouseEvent &) override;
    void mouseDrag(const juce::MouseEvent &) override;
    void mouseUp(const juce::MouseEvent &) override;
    void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override;
    void mouseMove(const juce::MouseEvent &) override;

    /* the section zoom: a click on a section's name (SETUP, MAIN SYSTEMS, ...) shows that section as large as the
     * window allows; the editor moves the panel, the panel draws the section sharp at the zoom's size */
    static int sectionCount();
    static juce::Rectangle<float> sectionArea(int i);
    static juce::Rectangle<float> sectionTab(int i);
    int tabAt(juce::Point<float> p) const;
    std::function<void(int)> onSection;
    std::function<void()> onSkin;
    void skinChanged();                                  /* (the look was set: ACID's or ORIGINAL's places and pictures) */
    std::function<void()> onRelayout;                    /* (LAYOUT changed a section's place or size) */
    void setZoom(juce::Rectangle<float> r, float relative);   /* (empty: the whole panel) */
    bool moving = false;                                 /* (the zoom animating: the pictures only stretched) */

    enum Module {
        M_HOME, M_OSC1, M_OSC2, M_OSC3, M_MUT1, M_MUT2, M_MUT3, M_MUT4, M_RING, M_MIXER, M_F1, M_F2, M_AMP, M_PREFX,
        M_DELAY, M_REVERB, M_POSTFX, M_ENV1, M_LFO1 = M_ENV1 + 5, M_VOICE = M_LFO1 + 5, M_ARP, M_MACRO, M_MOD, NMODULE
    };
    /* a field of the display: its label, its value, how a knob turns it, what its button does */
    struct Entry {
        juce::String label;
        std::function<juce::String()> text;
        std::function<juce::String()> text2;            /* a second line (the mod matrix: the destination) */
        std::function<float()> getN;                     /* 0..1 */
        std::function<void(float)> setN;
        std::function<void()> begin, end;
        std::function<void()> press;                     /* its Control button */
        std::function<bool()> lit;
        int param = -1;
        juce::RangedAudioParameter *host = nullptr;    /* no patch parameter: the instrument's (VOICE LIMIT) */
        float stepN = 0.0f, defN = 0.0f;
        bool bip = false, editSecond = false;
        bool valid() const { return (bool)getN || (bool)press; }
    };
    void open(Module m, int page = 0);
    juce::Point<float> cellKnob(int index) const;        /* the middle of display knob 0..7 as shown (tests) */
    std::vector<Entry> entries();                        /* the page shown: eight */
    int pages();

    Module module = M_HOME;
    int page = 0, macroSel = -1, touched = -1, filterSel = 0;
    bool modDst[hy::NMOD] = {};

    void pulse() { motion(); }                           /* (the snapshot tool: no timer there) */

private:
    HydrateProcessor &proc;
    hyui::Look look;
    struct Ctl {
        juce::Rectangle<float> r;
        enum Kind { KNOB, MKNOB, BUTTON, CELL, ENCODER } kind = KNOB;
        int index = -1;                                  /* MKNOB, CELL: the field */
        std::function<float()> getN;
        std::function<void(float)> setN;
        std::function<void()> begin, end, click;
        std::function<bool()> on;
        float stepN = 0.0f, defN = 0.0f;
        bool bip = false, ring = false;
        juce::String label;
        hyui::Lit lit = hyui::Lit::white;
        float textSize = 10.0f;
        std::function<int()> par;                        /* its parameter now (the mod dot; the filter knobs change theirs) */
        juce::AudioProcessorParameter *hp = nullptr;     /* its host parameter (right click: the host's menu) */
    };
    std::vector<Ctl> ctls;
    juce::AudioProcessorParameter *hostParamFor(const Ctl &c);
    bool hostMenu(const juce::MouseEvent &ev);
    juce::PopupMenu::Options menuOptions(juce::Rectangle<int> screen);
    void randomModule();
    int active = -1;
    float dragStart = 0.0f, dragAcc = 0.0f;
    bool pressed = false;
    juce::Image background;
    float bgScale = 0.0f;
    juce::Rectangle<float> zoomR;
    float zoomRel = 1.0f, zoomScale = 0.0f;
    juce::Image zoomCache;
    double sig = 0.0, liveSig = 0.0;
    void repaintLive();
    /* what moves at 60 frames a second: the mod dots, the point in the ENV / LFO picture */
    void motion();
    float dotOf(int) const { return -1.0f; }   /* (no red mod dot) */
    std::vector<moddot::Glide> dots = std::vector<moddot::Glide>((size_t)hy::NPARAM);
    std::vector<float> dotDrawn;
    moddot::Glide mark;
    float markDrawn = -1.0f;
    int markModule = -1, mkPar[8] = {-1, -1, -1, -1, -1, -1, -1, -1};
    unsigned tick = 0;
    std::vector<double> taps;
    int encAcc = 0;

    void build();
    void timerCallback() override;
    void paintBackground(juce::Graphics &, float density);
    void paintDisplay(juce::Graphics &);
    void paintModScreen(juce::Graphics &);
    void paintFlow(juce::Graphics &);
    void paintOriginal(juce::Graphics &, float density);
    struct Built { juce::Rectangle<float> r; juce::String label; float text; };
    std::vector<Built> asBuilt;                          /* (the controls as build() made them: ACID's places) */
    juce::Rectangle<float> rectOf(const char *label) const
    {
        for (size_t i = 0; i < asBuilt.size(); i++) if (asBuilt[i].label == label) return ctls[i].r;
        return {};
    }
    static void lampLight(juce::Graphics &);
    void placeModules();
    int msFirst = 0, shownSkin = -1;
    void paintMainDisplay(juce::Graphics &);
    Ctl &knob(int param, float cx, float cy, float size, const juce::String &label);
    Ctl &button(juce::Rectangle<float> r, const juce::String &text, std::function<void()> click, std::function<bool()> on,
                hyui::Lit lit = hyui::Lit::white, float textSize = 10.0f);
    Entry param(int p, const juce::String &label = {}, bool bpm = false);
    Entry fxEntry(int post, int k);
    Entry stepEntry(int lfo, int s);
    void menuFor(const Entry &e, juce::Rectangle<int> screen);
    void paramMenu(int p, juce::Rectangle<int> screen);
    void programMenu(juce::Rectangle<int> screen);
    void stepProgram(int d);
    void saveDialog();
    void initMenu(juce::Rectangle<int> screen, bool random);
    int ctlAt(juce::Point<float> p) const;
    /* LAYOUT: the top row's three columns (MAIN SYSTEMS, ARPEGGIATOR, MASTER CONTROL) in the user's order and size
     * (ClassicPanel.cpp, LAYOUT); kept for every instance (layout.txt) */
    bool layoutMode = false;
    int dragCol = -1, layoutIdx = -1, skinIdx = -1;
    float dragDx = 0.0f;
    void paintAll(juce::Graphics &);
    void setLayoutMode(bool on);
    void relayout();                                     /* (the layout changed: pictures anew, the zoom told) */
    juce::Image plain;                                   /* (the bare panel, between the regions) */
    float plainScale = 0.0f, fixedDensity = 0.0f;
    juce::String moduleName(Module m) const;
    std::unique_ptr<juce::AlertWindow> saveWin;
    juce::String flashText;
    juce::uint32 flashUntil = 0;
    /* OSC page: the sound after the oscillators changed (filter, amp, FX ...) -> show the output for a moment */
    juce::uint32 scopeUntil = 0;
    double postSig = 0.0;
    bool postInit = false;
    void flash(const juce::String &t);
};
} // namespace classic
