/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HYDRATE) */
#include "ClassicPanel.h"
#include "SwtdGesture.h"
#include "VoiceLimit.h"
#include "ui/Lcd.h"
#include "PatchFolderIO.h"
#include "SwtdPresets.h"
#include "ShapePreview.h"
#include "WindowSize.h"
#include "Fx.h"
#include "Waves.h"
#include "Wheel.h"
#include <map>

using namespace hyui;
using namespace hy;

namespace classic
{
using Panel = HydratePanel;

namespace
{
/* the panel's places (W x H = 1714 x 1060) */
constexpr float DX = -404;
constexpr float EX = 190;                       /* (the room MASTER CONTROL and MODULE SELECT got: as wide as the other looks' display) */                      /* (MAIN SYSTEMS and MASTER CONTROL: from their first place) */
const juce::Rectangle<float> R_ARP(1004 - 490, 14, 506, 592), R_MAIN(666 + DX, 14, 240, 592), R_MC(918 + DX + 518, 14, 478 + EX, 592),
    ACID_FC(14, 620, 486, 426), ACID_MS(512, 620, 998 + EX, 426), ACID_SETUP(22, 336, 226, 270), ACID_DISP(930 + DX + 518, 210, 404 + EX, 158),
    ACID_SMALL(282, 204, 200, 112);
const float ARPX[4] = {1094 - 490, 1208 - 490, 1322 - 490, 1432 - 490};
constexpr float MCW = (404 + EX - 4) / 4.0f;   /* (a display field's width; the encoders and buttons stand over and under it) */
const float MCX[4] = {930 + DX + 518 + 2 + MCW * 0.5f, 930 + DX + 518 + 2 + MCW * 1.5f, 930 + DX + 518 + 2 + MCW * 2.5f, 930 + DX + 518 + 2 + MCW * 3.5f};
const float FCX[5] = {104, 254, 404, 154, 304};
const float FCY[5] = {738, 738, 738, 906, 906};
constexpr float FCS = 92;                       /* the filter knobs' size */
/* module select: the columns and rows of the diagram */
const float MSC[9] = {562, 670, 778, 896, 1010, 1122, 1232, 1344, 1452};
constexpr float MBW = 136, MBH = 42;
/* its rows: the envelopes, osc 1, filter 1, the mixer's line, filter 2, osc 3, the LFOs */
constexpr float Y_ENV = 690, Y_O1 = 760, Y_F1 = 788, Y_MID = 830, Y_F2 = 872, Y_O3 = 900, Y_LFO = 1000;
struct MsPlace {
    int module;
    float cx, cy;
    const char *text;
};
/* MODULE SELECT as a screen: six columns of entries (sources, mutants, mix/filter/amp, effects, envelopes, LFOs);
 * a click on an entry opens its module, the open one lit */
const juce::Rectangle<float> R_SCR(534, 658, 954 + EX, 370);
constexpr float SCW = (954.0f + EX) / 6.0f, SCY0 = 728, SCDY = 58;
bool original() { return skin == Skin::original; }
/* ORIGINAL stands on a grid of its own. Outer margin 14, gutters 12, 14 inside a section; the top row's sections share
 * their lines: knobs 104, buttons and value windows 172, names 203, displays 230 to 416, button rows 382 + 46 k (474:
 * also the lower encoder buttons), the last line 548. The bottom row: MODULE SELECT nine equal columns and five equal rows,
 * FILTER CONTROLS three equal columns. (MASTER CONTROL and ARPEGGIATOR: where they are built, not where they are shown.) */
namespace og
{
const juce::Rectangle<float> FC(14, 620, 488, 426), MS(514, 620, 1186, 426), SETUP(14, 302, 236, 304), DISP(1050, 234, 562, 178), SMALL(280, 234, 204, 112);
constexpr float L1 = 104, L2 = 172, L3 = 203, B0 = 382, BD = 46, LAST = 548;
inline float ax(int c) { return 572.0f + 130.0f * (float)c; }            /* ARPEGGIATOR's columns, 88 wide */
constexpr float AY[2] = {104, 297};                                      /* its knob rows; the window 68, the name 99 below */
inline juce::Rectangle<float> window(int i) { return juce::Rectangle<float>(0, 0, 88, 26).withCentre({ax(i % 4), AY[i / 4] + 68.0f}); }
inline float fx(int c) { return 104.7f + 153.3f * (float)c; }            /* FILTER CONTROLS' columns */
constexpr float FY[2] = {742, 926};
inline float mx(int c) { return 576.0f + 132.75f * (float)c; }           /* MODULE SELECT's columns and rows, buttons 96 x 34 */
inline float my(int row) { return 702.0f + 72.0f * (float)row; }
constexpr float BW = 96, BH = 34;
const int ARPP[8] = {P_AR_TEMPO, P_AR_RATCHET, P_AR_CHANCE, P_AR_GATE, P_AR_MODE, P_AR_OCT, P_AR_DIV, P_AR_SWING};
}
#define R_FC (original() ? og::FC : ACID_FC)
#define R_MS (original() ? og::MS : ACID_MS)
#define R_SETUP (original() ? og::SETUP : ACID_SETUP)
#define R_DISP (original() ? og::DISP : ACID_DISP)
#define R_SMALL (original() ? og::SMALL : ACID_SMALL)
inline float dispW() { return original() ? (562.0f - 4.0f) / 4.0f : MCW; }      /* (a display field's width) */
inline float dispX(int c) { return original() ? 1052.0f + dispW() * ((float)c + 0.5f) : MCX[c]; }
inline float dispY(int row) { return original() ? (row ? 104.0f : 27.0f) : row ? 68.0f : 20.0f; }
inline juce::Point<float> voiceLed(int v) { return original() ? juce::Point<float>(36.0f + (float)v * 12.8f, 576.0f) : juce::Point<float>(50.0f + (float)v * 11.2f, 588.0f); }
inline juce::Point<float> stepLed(int i) { return original() ? juce::Point<float>(534.0f + (float)i * 22.4f, 541.0f) : juce::Point<float>(R_ARP.getX() + 30.0f + (float)i * 29.7f, 588.0f); }
inline float scX(int c) { return 534 + SCW * ((float)c + 0.5f); }

/* ------------------------------------------------------------------------------ LAYOUT --- */
/* The top row's three columns (MAIN SYSTEMS, ARPEGGIATOR, MASTER CONTROL) in the user's order and each at the user's
 * size: swapped by dragging, sized with the mouse wheel (or + / -) in LAYOUT. The row always fills its width: a column
 * made larger takes the room from the other two. A column larger than at first makes the row taller; the bottom row
 * (FILTERS, MODULATION) then moves down and gets smaller to fit. The panel is built and drawn as at first: each
 * region is drawn through its own transform, the mouse mapped back. Kept for every instance (layout.txt). */
namespace
{
const juce::Rectangle<float> &colRect(int c)
{
    static const juce::Rectangle<float> R[3] = {R_MAIN, R_ARP, R_MC};
    return R[juce::jlimit(0, 2, c)];
}
constexpr float ROW = 613.0f, GAP = 12.0f, SMIN = 0.7f, SMAX = 1.3f;
int order[3] = {0, 1, 2};                       /* (left to right: which column) */
float scl[3] = {1.0f, 1.0f, 1.0f};              /* (each column's size) */
int orderFor = -1;                              /* (the look whose layout is loaded: ACID and ORIGINAL each keep their own) */
juce::File layoutFile() { return winsize::file("HYDRATE").getSiblingFile(original() ? "layout-original.txt" : "layout.txt"); }
/* the look's first layout. ORIGINAL: MAIN SYSTEMS, MASTER CONTROL, ARPEGGIATOR, as on the first panel */
void firstOrder()
{
    order[0] = 0; order[1] = original() ? 2 : 1; order[2] = original() ? 1 : 2;
    scl[0] = scl[1] = scl[2] = 1.0f;
}
/* a column's strip as built: the column, half the gaps beside it, the whole top row */
juce::Rectangle<float> colBand(int c) { auto r = colRect(c); return {r.getX() - GAP * 0.5f, 0.0f, r.getWidth() + GAP, ROW}; }
float rowX0() { return colBand(0).getX(); }
float rowW() { return colBand(2).getRight() - rowX0(); }
float baseW() { float w = 0; for (int c = 0; c < 3; c++) w += colBand(c).getWidth(); return w; }
void loadOrder()
{
    orderFor = (int)skin;
    firstOrder();
    auto t = juce::StringArray::fromTokens(layoutFile().existsAsFile() ? layoutFile().loadFileAsString().trim() : juce::String(), " ", "");
    auto s = t.size() > 0 ? t[0] : juce::String();
    if (s.length() == 3 && s.containsChar('0') && s.containsChar('1') && s.containsChar('2'))
        for (int k = 0; k < 3; k++) order[k] = s[k] - '0';
    if (t.size() == 4) {
        float w = 0;
        for (int c = 0; c < 3; c++) w += colBand(c).getWidth() * t[c + 1].getFloatValue();
        bool ok = std::fabs(w - rowW()) < 4.0f;
        for (int c = 0; c < 3; c++) ok &= t[c + 1].getFloatValue() >= SMIN - 0.001f && t[c + 1].getFloatValue() <= SMAX + 0.001f;
        if (ok)
            for (int c = 0; c < 3; c++) scl[c] = t[c + 1].getFloatValue();
    }
}
void saveOrder()
{
    layoutFile().getParentDirectory().createDirectory();
    juce::String s = juce::String(order[0]) + juce::String(order[1]) + juce::String(order[2]);
    for (int c = 0; c < 3; c++) s << " " << juce::String(scl[c], 4);
    layoutFile().replaceWithText(s);
}
bool sized() { for (int c = 0; c < 3; c++) if (std::fabs(scl[c] - 1.0f) > 0.001f) return true; return false; }
bool orderMoved()
{
    if (orderFor != (int)skin) loadOrder();
    return order[0] != 0 || order[1] != 1 || order[2] != 2 || sized();
}
/* column c to size s: the other two share what is left alike; false when that leaves them too small or too large */
bool resize(int c, float s)
{
    s = juce::jlimit(SMIN, SMAX, s);
    float rest = 0.0f;
    for (int k = 0; k < 3; k++) if (k != c) rest += colBand(k).getWidth();
    float o = (rowW() - colBand(c).getWidth() * s) / rest;
    if (o < SMIN - 0.001f || o > SMAX + 0.001f)
        return false;
    for (int k = 0; k < 3; k++) scl[k] = k == c ? s : o;
    return true;
}
float rowH() { float h = ROW; for (int c = 0; c < 3; c++) h = juce::jmax(h, ROW * scl[c]); return h; }
/* regions: 0..2 the columns, 3 the bottom row, 4 the rest (the name, SETUP: never moved) */
constexpr int NREG = 5;
juce::Rectangle<float> regBuilt(int i)
{
    if (i < 3) return colBand(i);
    if (i == 3) return {0.0f, ROW, (float)HydratePanel::W, (float)HydratePanel::H - ROW};
    return {0.0f, 0.0f, rowX0(), ROW};
}
juce::AffineTransform regT(int i)
{
    if (orderFor != (int)skin) loadOrder();
    if (i < 3) {
        float x = rowX0();
        for (int k = 0; k < 3 && order[k] != i; k++) x += colBand(order[k]).getWidth() * scl[order[k]];
        auto b = colBand(i);
        return juce::AffineTransform::translation(-b.getX(), 0.0f).scaled(scl[i]).translated(x, 0.0f);
    }
    if (i == 3) {
        float s = ((float)HydratePanel::H - rowH()) / ((float)HydratePanel::H - ROW);
        return juce::AffineTransform::translation(-(float)HydratePanel::W * 0.5f, -ROW).scaled(s)
            .translated((float)HydratePanel::W * 0.5f, rowH());
    }
    return {};
}
juce::Rectangle<float> regNow(int i) { return regBuilt(i).transformedBy(regT(i)); }
int regOf(juce::Point<float> builtAt)
{
    for (int i = 0; i < NREG; i++)
        if (regBuilt(i).contains(builtAt)) return i;
    return 4;
}
/* the columns now (for LAYOUT's marks and drags) */
juce::Rectangle<float> colNow(int c) { return colRect(c).transformedBy(regT(c)); }
/* where a point of the panel as built is shown now, and back (a place between the regions: nowhere) */
juce::Point<float> toBuilt(juce::Point<float> shown)
{
    if (!orderMoved()) return shown;
    for (int i = 0; i < NREG; i++)
        if (regNow(i).contains(shown)) return shown.transformedBy(regT(i).inverted());
    return {-9999.0f, -9999.0f};
}
/* LAYOUT: a column's - (k 0) and + (k 1) */
juce::Rectangle<float> sizeBtn(int c, int k)
{
    auto r = colNow(c);
    return juce::Rectangle<float>(0, 0, 34, 34).withCentre({r.getCentreX() + (k == 0 ? -52.0f : 52.0f), r.getBottom() - 38.0f});
}
juce::Point<float> shownPt(juce::Point<float> p) { return p.transformedBy(regT(regOf(p))); }
juce::Rectangle<float> shownRect(juce::Rectangle<float> r) { return r.transformedBy(regT(regOf(r.getCentre()))); }
}

inline float scY(int r) { return SCY0 + SCDY * (float)r; }
const char *const SCHEAD[6] = {"SOURCES", "MUTANTS", "MIX / FILTER", "EFFECTS", "ENVELOPES", "LFOS"};
const MsPlace MSP[] = {
    {Panel::M_OSC1, scX(0), scY(0), "OSC 1"},   {Panel::M_OSC2, scX(0), scY(1), "OSC 2"},   {Panel::M_OSC3, scX(0), scY(2), "OSC 3"},
    {Panel::M_RING, scX(0), scY(3), "RING-NOISE"},
    {Panel::M_MUT1, scX(1), scY(0), "MUTANT 1"}, {Panel::M_MUT2, scX(1), scY(1), "MUTANT 2"}, {Panel::M_MUT3, scX(1), scY(2), "MUTANT 3"},
    {Panel::M_MUT4, scX(1), scY(3), "MUTANT 4"},
    {Panel::M_MIXER, scX(2), scY(0), "MIXER"},  {Panel::M_F1, scX(2), scY(1), "FILTER 1"}, {Panel::M_F2, scX(2), scY(2), "FILTER 2"},
    {Panel::M_AMP, scX(2), scY(3), "AMP"},
    {Panel::M_PREFX, scX(3), scY(0), "PRE-FX"}, {Panel::M_DELAY, scX(3), scY(1), "DELAY"}, {Panel::M_REVERB, scX(3), scY(2), "REVERB"},
    {Panel::M_POSTFX, scX(3), scY(3), "POST-FX"},
    {Panel::M_ENV1, scX(4), scY(0), "ENV 1"},     {Panel::M_ENV1 + 1, scX(4), scY(1), "ENV 2"}, {Panel::M_ENV1 + 2, scX(4), scY(2), "ENV 3"},
    {Panel::M_ENV1 + 3, scX(4), scY(3), "ENV 4"}, {Panel::M_ENV1 + 4, scX(4), scY(4), "ENV 5"},
    {Panel::M_LFO1, scX(5), scY(0), "LFO 1"},     {Panel::M_LFO1 + 1, scX(5), scY(1), "LFO 2"}, {Panel::M_LFO1 + 2, scX(5), scY(2), "LFO 3"},
    {Panel::M_LFO1 + 3, scX(5), scY(3), "LFO 4"}, {Panel::M_LFO1 + 4, scX(5), scY(4), "LFO 5"}};
/* ORIGINAL's MODULE SELECT: the signal flow - {column, row, name} (MSP's order) */
struct FlowPlace { int c, row; const char *text; };
const FlowPlace FLOW[] = {
    {0, 1, "OSC 1"}, {0, 2, "OSC 2"}, {0, 3, "OSC 3"}, {0, 4, "RING-NOISE"},
    {1, 1, "MUTANT 1"}, {2, 1, "MUTANT 2"}, {1, 2, "MUTANT 3"}, {2, 2, "MUTANT 4"},
    {3, 2, "MIXER"}, {4, 1, "FILTER 1"}, {4, 3, "FILTER 2"}, {5, 2, "AMP"},
    {6, 2, "PRE-FX"}, {7, 1, "DELAY"}, {7, 3, "REVERB"}, {8, 2, "POST-FX"},
    {4, 0, "ENV 1"}, {5, 0, "ENV 2"}, {6, 0, "ENV 3"}, {7, 0, "ENV 4"}, {8, 0, "ENV 5"},
    {4, 4, "LFO 1"}, {5, 4, "LFO 2"}, {6, 4, "LFO 3"}, {7, 4, "LFO 4"}, {8, 4, "LFO 5"}};
static_assert(std::size(FLOW) == std::size(MSP));
juce::Rectangle<float> msRect(const MsPlace &m) { return {m.cx - MBW / 2, m.cy - MBH / 2, MBW, MBH}; }

bool bipolarKind(const ParamDef &d)
{
    return d.kind == K_BIP || d.kind == K_PAN || d.kind == K_SEMI || d.kind == K_CENT || (d.lo < 0 && d.hi > 0 && d.kind != K_WAVE);
}
} // namespace

/* =========================================================================== entries === */
Panel::Entry Panel::param(int p, const juce::String &label, bool bpmText)
{
    Entry e;
    const ParamDef &d = pdef(p);
    e.param = p;
    e.label = label.isNotEmpty() ? label : juce::String(d.shortName);
    /* a time shown as a division while its module's BPM Sync is on */
    int bpmP = -1;
    if (bpmText) {
        if (p >= P_ENV1 && p < P_ENV1 + 5 * EN_N)
            bpmP = pEnv((p - P_ENV1) / EN_N, EN_BPM);
        else if (p >= P_LFO1 && p < P_LFO1 + 5 * LF_N)
            bpmP = pLfo((p - P_LFO1) / LF_N, LF_BPM);
    }
    e.text = [this, p, bpmP] {
        char t[48];
        paramText(p, proc.value(p), t, sizeof t, bpmP >= 0 && proc.value(bpmP) > 0.5f);
        return juce::String(t);
    };
    e.getN = [this, p] { return toNorm(p, proc.value(p)); };
    e.setN = [this, p](float n) { proc.setValueInGesture(p, fromNorm(p, n)); };
    e.begin = [this, p] { proc.beginEdit(p); };
    e.end = [this, p] { proc.endEdit(p); };
    e.stepN = d.step > 0.0f && d.hi > d.lo ? d.step / (d.hi - d.lo) : 0.0f;
    e.defN = toNorm(p, d.def);
    e.bip = bipolarKind(d);
    if (d.kind == K_ONOFF) {
        e.press = [this, p] { proc.setValue(p, proc.value(p) > 0.5f ? 0.0f : 1.0f); };
        e.lit = [this, p] { return proc.value(p) > 0.5f; };
    }
    return e;
}
Panel::Entry Panel::fxEntry(int post, int k)
{
    int type = (int)proc.value(pFx(post, FX_TYPE));
    Entry e;
    const char *nm = fxParamName(type, k);
    if (!nm || !nm[0])
        return e;
    int p = pFx(post, FX_P1 + k);
    e = param(p, nm);
    e.text = [this, p, post, k] {
        char t[48];
        fxParamText((int)proc.value(pFx(post, FX_TYPE)), k, proc.value(p), t, sizeof t);
        return juce::String(t);
    };
    e.bip = false;
    return e;
}
Panel::Entry Panel::stepEntry(int l, int s)
{
    Entry e;
    e.label = "Step" + juce::String(s + 1);
    bool semi = proc.value(pLfo(l, LF_SEMILOCK)) > 0.5f;
    e.text = [this, l, s, semi] {
        float v = proc.stepValue(l, s);
        if (semi) {
            int st = (int)std::lround(v / 5.0f);
            bool exact = std::fabs(v - (float)st * 5.0f) < 0.05f;
            return juce::String(st > 0 ? "+" : "") + juce::String(st) + "semi" + (exact ? "" : "*");
        }
        return juce::String(v, 1);
    };
    e.getN = [this, l, s] { return (proc.stepValue(l, s) + 64.0f) / 128.0f; };
    e.setN = [this, l, s, semi](float n) {
        float v = n * 128.0f - 64.0f;
        if (semi)
            v = std::round(v / 5.0f) * 5.0f;
        proc.setStep(l, s, v);
    };
    e.stepN = semi ? 5.0f / 128.0f : 1.0f / 128.0f;
    e.defN = 0.5f;
    e.bip = true;
    return e;
}

int Panel::pages()
{
    auto V = [&](int p) { return proc.value(p); };
    switch (module) {
    case M_OSC1: case M_OSC2: return V(pOsc(module - M_OSC1, OS_MODE)) > 0.5f ? 2 : 1;
    case M_MUT1: case M_MUT2: case M_MUT3: case M_MUT4: return (int)V(pMut(module - M_MUT1, MT_MODE)) == MU_PWASM ? 2 : 1;
    case M_MIXER: return 3;
    case M_F1: return 2;
    case M_PREFX: case M_POSTFX: return (int)V(pFx(module == M_POSTFX, FX_TYPE)) == FX_COMP ? 2 : 1;
    case M_VOICE: return 4;
    case M_ARP: return 2;
    case M_MACRO: return macroSel < 0 ? 1 : 4;
    case M_MOD: return NMOD / 4;
    default: break;
    }
    if (module >= M_ENV1 && module < M_ENV1 + 5)
        return 3;
    if (module >= M_LFO1 && module < M_LFO1 + 5) {
        int l = module - M_LFO1;
        if ((int)V(pLfo(l, LF_WAVE)) == LW_STEP)
            return 2 + ((int)V(pLfo(l, LF_STEPS)) + 7) / 8;
        return 2;
    }
    return 1;
}

std::vector<Panel::Entry> Panel::entries()
{
    std::vector<Entry> e(8);
    auto V = [&](int p) { return proc.value(p); };
    int pg = juce::jlimit(0, juce::jmax(0, pages() - 1), page);
    switch (module) {
    case M_HOME:
        for (int m = 0; m < NMACRO; m++) {
            Entry x = param(P_MC_VAL1 + m);
            x.label = MACRO_NAME[juce::jlimit(0, NMACRONAME - 1, (int)V(P_MC_NAME1 + m))];
            bool any = false;
            for (int j = 0; j < NMACRODST; j++)
                any = any || V(pMacroDst(m, j, MR_DST)) > 0.5f;
            if (!any)
                x.text = [] { return juce::String("-"); };
            x.press = [this, m] { proc.setValue(P_MC_BTN1 + m, proc.value(P_MC_BTN1 + m) > 0.5f ? 0.0f : 1.0f); };
            x.lit = [this, m] { return proc.value(P_MC_BTN1 + m) > 0.5f; };
            e[(size_t)m] = x;
        }
        break;
    case M_OSC1: case M_OSC2: case M_OSC3: {
        int o = module - M_OSC1;
        bool scan = o < 2 && V(pOsc(o, OS_MODE)) > 0.5f;
        if (pg == 0) {
            if (o < 2)
                e[0] = param(pOsc(o, OS_MODE));
            e[1] = param(scan ? pOsc(o, OS_SCAN) : pOsc(o, OS_WAVE));
            e[2] = param(pOsc(o, OS_SEMI));
            e[3] = param(pOsc(o, OS_CENT));
            if (scan) {
                Entry w;
                w.label = "Wavelist";
                w.text = [] { return juce::String("Edit..."); };
                w.press = [this] { page = 1; };
                e[5] = w;
            }
            e[6] = param(pOsc(o, OS_BITS));
            e[7] = param(pOsc(o, OS_KT));
        } else
            for (int w = 0; w < 8; w++)
                e[(size_t)w] = param(pOsc(o, OS_WAV1 + w));
        break;
    }
    case M_MUT1: case M_MUT2: case M_MUT3: case M_MUT4: {
        int m = module - M_MUT1, mode = (int)V(pMut(m, MT_MODE));
        if (pg == 0) {
            e[0] = param(pMut(m, MT_MODE));
            if (mode == MU_FM)
                e[1] = param(pMut(m, MT_FMSRC));
            if (mode == MU_SYNC)
                e[1] = param(pMut(m, MT_SYNCSRC));
            bool ratio = mode != MU_STACK && mode != MU_PHAZ && !(mode == MU_FM && (int)V(pMut(m, MT_FMSRC)) > FS_TRI);
            if (ratio)
                e[2] = param(pMut(m, MT_RATIO));
            e[3] = param(pMut(m, MT_DEPTH));
            if (mode == MU_SYNC)
                e[4] = param(pMut(m, MT_WINDOW));
            if (mode != MU_STACK)
                e[5] = param(pMut(m, MT_FB));
            if (mode == MU_PWASM) {
                Entry w;
                w.label = "Custom";
                w.text = [] { return juce::String("Edit..."); };
                w.press = [this] { page = 1; };
                e[6] = w;
            }
            e[7] = param(pMut(m, MT_WET));
        } else
            for (int w = 0; w < 8; w++)
                e[(size_t)w] = param(pMut(m, MT_WARP1 + w));
        break;
    }
    case M_RING:
        e[0] = param(P_RN_SRC1);
        e[1] = param(P_RN_SRC2);
        e[2] = param(P_RN_DEPTH);
        e[3] = param(P_MX_VOL1 + 3, "Ring Vol");
        e[4] = param(P_RN_NOISE);
        e[5] = param(P_MX_VOL1 + 4, "Noise Vol");
        break;
    case M_MIXER:
        if (pg == 0) {
            e[0] = param(P_MX_VOL1); e[1] = param(P_MX_VOL1 + 1); e[2] = param(P_MX_VOL1 + 2);
            e[4] = param(P_MX_VOL1 + 3); e[5] = param(P_MX_VOL1 + 4);
        } else if (pg == 1) {
            e[0] = param(P_MX_PAN1); e[1] = param(P_MX_PAN1 + 1); e[2] = param(P_MX_PAN1 + 2);
            e[4] = param(P_MX_FR1); e[5] = param(P_MX_FR1 + 1); e[6] = param(P_MX_FR1 + 2);
        } else {
            e[0] = param(P_MX_PAN1 + 3); e[1] = param(P_MX_PAN1 + 4); e[3] = param(P_MX_ROUTE);
            e[4] = param(P_MX_FR1 + 3); e[5] = param(P_MX_FR1 + 4);
        }
        break;
    case M_F1: {
        bool vow = (int)V(P_F1_TYPE) == F1_VOWEL;
        if (pg == 0) {
            e[0] = param(P_F1_TYPE);
            if (vow)
                e[1] = param(P_F1_CTRL);
            e[2] = param(P_F1_CUT, vow ? "Vowel" : "Cutoff");
            e[3] = param(P_F1_RES);
            e[4] = param(P_F1_ENV); e[5] = param(P_F1_LFO); e[6] = param(P_F1_VEL); e[7] = param(P_F1_KT);
        } else {
            e[0] = param(P_MX_ROUTE, "Route");
            e[2] = param(P_F1_DRIVE);
            e[3] = param(P_F1_DRVPOST);
            if (vow)
                e[4] = param(P_F1_VOWORD);
        }
        break;
    }
    case M_F2:
        e[0] = param(P_F2_TYPE); e[1] = param(P_F2_MORPH); e[2] = param(P_F2_CUT); e[3] = param(P_F2_RES);
        e[4] = param(P_F2_ENV); e[5] = param(P_F2_LFO); e[6] = param(P_F2_VEL); e[7] = param(P_F2_KT);
        break;
    case M_AMP:
        e[4] = param(P_AMP_ENV2); e[5] = param(P_AMP_LFO2); e[6] = param(P_AMP_VEL); e[7] = param(P_AMP_LEVEL);
        break;
    case M_PREFX: case M_POSTFX: {
        int post = module == M_POSTFX;
        int type = (int)V(pFx(post, FX_TYPE));
        if (pg == 0) {
            e[0] = param(pFx(post, FX_TYPE));
            if (type != FX_BYPASS && fxPresetCount(type) > 1) {
                int pp = pFx(post, FX_PRESET);
                Entry x = param(pp, "Preset");
                int n = fxPresetCount(type);
                x.text = [this, pp, post] {
                    int t = (int)proc.value(pFx(post, FX_TYPE));
                    return juce::String(fxPresetName(t, juce::jlimit(0, fxPresetCount(t) - 1, (int)proc.value(pp))));
                };
                x.getN = [this, pp, n] { return juce::jlimit(0.0f, 1.0f, proc.value(pp) / (float)juce::jmax(1, n - 1)); };
                x.setN = [this, pp, n, post](float v) {
                    int i = juce::jlimit(0, n - 1, (int)std::lround(v * (float)(n - 1)));
                    if (i == (int)proc.value(pp))
                        return;
                    proc.setValueInGesture(pp, (float)i);
                    /* a preset: its template into the parameters */
                    float p6[6], wet;
                    fxPreset((int)proc.value(pFx(post, FX_TYPE)), i, p6, wet);
                    for (int k = 0; k < 6; k++)
                        proc.setValue(pFx(post, FX_P1 + k), p6[k]);
                };
                x.stepN = 1.0f / (float)juce::jmax(1, n - 1);
                e[1] = x;
            }
            for (int k = 0; k < 5; k++)
                e[(size_t)(2 + k)] = fxEntry(post, k);
            if (type != FX_BYPASS)
                e[7] = param(pFx(post, FX_WET));
        } else
            e[0] = fxEntry(post, 5);
        break;
    }
    case M_DELAY: {
        bool bpm = V(P_DL_BPM) > 0.5f;
        e[0] = param(P_DL_TYPE); e[1] = param(bpm ? P_DL_SYNC : P_DL_TIME, "Time"); e[2] = param(P_DL_FB);
        e[3] = param(P_DL_WTONE); e[5] = param(P_DL_BPM); e[6] = param(P_DL_FTONE); e[7] = param(P_DL_WET);
        break;
    }
    case M_REVERB:
        e[0] = param(P_RV_TYPE); e[1] = param(P_RV_PRE); e[2] = param(P_RV_TIME); e[3] = param(P_RV_TONE);
        e[4] = param(P_RV_FREEZE); e[5] = param(P_RV_HIDAMP); e[6] = param(P_RV_LODAMP); e[7] = param(P_RV_WET);
        break;
    case M_VOICE:
        if (pg == 0) {
            e[0] = param(P_VO_POLY); e[1] = param(P_VO_DENSITY); e[2] = param(P_VO_DETUNE); e[3] = param(P_VO_AFEEL);
            e[4] = param(P_VO_RPHASE); e[5] = param(P_VO_STMODE); e[6] = param(P_VO_WIDTH); e[7] = param(P_VO_WARM);
        } else if (pg == 1) {
            e[0] = param(P_VO_PB); e[1] = param(P_VO_VIBAMT); e[2] = param(P_VO_VIBBPM);
            e[3] = param(V(P_VO_VIBBPM) > 0.5f ? P_VO_VIBSYNC : P_VO_VIBRATE, "Vib Rate");
            e[4] = param(P_VO_GLIDE);
            if (V(P_VO_GLIDE) > 0.5f) {
                e[5] = param(P_VO_GTIME); e[6] = param(P_VO_GCURVE); e[7] = param(P_VO_GLEGATO);
            }
        } else if (pg == 2) {
            e[0] = param(P_VO_KEY); e[1] = param(P_VO_SCALE); e[2] = voiceLimitEntry<Entry>(proc.apvts); e[4] = param(P_VO_SUSPED);
            Entry w;
            w.label = "VoiceMod";
            w.text = [] { return juce::String("Edit..."); };
            w.press = [this] { page = 3; };
            e[6] = w;
            e[7] = param(P_VO_SNAP);
        } else
            for (int v = 0; v < NVMOD; v++)
                e[(size_t)v] = param(P_VO_VMOD1 + v);
        break;
    case M_ARP:
        if (pg == 0) {
            e[0] = param(P_AR_TEMPO); e[1] = param(P_AR_DIV); e[2] = param(P_AR_SWING); e[3] = param(P_AR_GATE);
            e[4] = param(P_AR_OCTMODE); e[5] = param(P_AR_OCT); e[6] = param(P_AR_MODE); e[7] = param(P_AR_LEN);
            e[7].text = [this] { int l = (int)proc.value(P_AR_LEN); return l <= 0 ? juce::String("Default") : juce::String(l); };
        } else {
            e[1] = param(P_AR_PHRASE); e[2] = param(P_AR_RATCHET); e[3] = param(P_AR_CHANCE);
            e[4] = param(P_AR_CLKLOCK); e[5] = param(P_AR_OFFSET); e[6] = param(P_AR_LATCH); e[7] = param(P_AR_ON, "Arp");
        }
        break;
    case M_MACRO:
        if (macroSel < 0) {
            for (int m = 0; m < NMACRO; m++) {
                Entry x;
                x.label = MACRO_NAME[juce::jlimit(0, NMACRONAME - 1, (int)V(P_MC_NAME1 + m))] + juce::String(" ") + juce::String(m + 1);
                x.text = [] { return juce::String("Edit..."); };
                x.press = [this, m] {
                    macroSel = m;
                    page = 0;
                };
                e[(size_t)m] = x;
            }
        } else {
            int m = macroSel;
            if (pg <= 1)
                for (int i = 0; i < 4; i++) {
                    int d = pg * 4 + i;
                    e[(size_t)i] = param(pMacroDst(m, d, MR_DST), "Des " + juce::String(d + 1));
                    e[(size_t)(4 + i)] = param(pMacroDst(m, d, MR_DEPTH), "Depth " + juce::String(d + 1));
                }
            else if (pg == 2)
                for (int d = 0; d < 8; d++)
                    e[(size_t)d] = param(pMacroDst(m, d, MR_BTN), "BtnVal " + juce::String(d + 1));
            else {
                e[0] = param(P_MC_NAME1 + m, "Name");
                e[1] = param(P_MC_VAL1 + m, "Knob");
                e[2] = param(P_MC_BTN1 + m, "Button");
            }
        }
        break;
    case M_MOD:
        for (int i = 0; i < 4; i++) {
            int s = pg * 4 + i;
            int ps = pMod(s, MM_SRC), pd = pMod(s, MM_DST);
            Entry x;
            x.label = "Mod " + juce::String(s + 1) + (modDst[s] ? " DEST" : " SRC");   /* (what the knob sets now: its button switches) */
            x.text = [this, ps] { return juce::String(srcName((int)proc.value(ps))); };
            x.text2 = [this, pd] {
                char t[48];
                paramText(pd, proc.value(pd), t, sizeof t);
                return juce::String(t);
            };
            x.editSecond = modDst[s];
            int p = modDst[s] ? pd : ps;
            x.param = p;
            x.getN = [this, p] { return toNorm(p, proc.value(p)); };
            x.setN = [this, p](float n) { proc.setValueInGesture(p, fromNorm(p, n)); };
            x.begin = [this, p] { proc.beginEdit(p); };
            x.end = [this, p] { proc.endEdit(p); };
            x.stepN = 1.0f / juce::jmax(1.0f, pdef(p).hi - pdef(p).lo);
            x.press = [this, s] { modDst[s] = !modDst[s]; };
            x.lit = [this, s] { return modDst[s]; };
            e[(size_t)i] = x;
            e[(size_t)(4 + i)] = param(pMod(s, MM_DEPTH), "Depth " + juce::String(s + 1));
        }
        break;
    default:
        if (module >= M_ENV1 && module < M_ENV1 + 5) {
            int en = module - M_ENV1;
            if (pg == 0) {
                e[0] = param(pEnv(en, EN_ATK), {}, true); e[1] = param(pEnv(en, EN_DEC), {}, true);
                e[2] = param(pEnv(en, EN_SUS)); e[3] = param(pEnv(en, EN_REL), {}, true);
                e[4] = param(pEnv(en, EN_DLY), {}, true); e[5] = param(pEnv(en, EN_HLD), {}, true);
                e[6] = param(pEnv(en, EN_QUANT)); e[7] = param(pEnv(en, EN_BPM));
                e[6].text = [this, en] { int q = (int)proc.value(pEnv(en, EN_QUANT)); return q < 2 ? juce::String("Off") : juce::String(q); };
            } else if (pg == 1) {
                e[0] = param(pEnv(en, EN_ACRV)); e[1] = param(pEnv(en, EN_DCRV)); e[3] = param(pEnv(en, EN_RCRV));
                e[4] = param(pEnv(en, EN_LEGATO)); e[5] = param(pEnv(en, EN_RESET)); e[6] = param(pEnv(en, EN_FREE));
                e[7] = param(pEnv(en, EN_LOOP));
                e[7].text = [this, en] {
                    int l = (int)proc.value(pEnv(en, EN_LOOP));
                    return l <= 0 ? juce::String("Off") : l >= 50 ? juce::String("Infinite") : juce::String(l + 1);
                };
            } else {
                for (int t = 0; t < 4; t++)
                    if (!(en == 1 && t == 0))
                        e[(size_t)t] = param(pEnv(en, EN_TRIG1 + t));
                if (en == 1) {
                    Entry x;
                    x.label = "TrigSrc1";
                    x.text = [] { return juce::String("Note On"); };
                    e[0] = x;
                    e[0].getN = [] { return 0.0f; };
                }
                Entry tap;
                tap.label = "Tap Trig";
                tap.text = [] { return juce::String("Tap"); };
                tap.press = [this, en] { proc.tapEnvelope(en); };
                e[4] = tap;
            }
        } else if (module >= M_LFO1 && module < M_LFO1 + 5) {
            int l = module - M_LFO1;
            bool bpm = V(pLfo(l, LF_BPM)) > 0.5f, step = (int)V(pLfo(l, LF_WAVE)) == LW_STEP;
            if (pg == 0) {
                e[0] = param(pLfo(l, LF_WAVE)); e[1] = param(bpm ? pLfo(l, LF_SYNC) : pLfo(l, LF_RATE), "Rate");
                e[2] = param(pLfo(l, LF_BPM)); e[3] = param(pLfo(l, LF_TRIG)); e[4] = param(pLfo(l, LF_DLY), {}, true);
                e[5] = param(pLfo(l, LF_FADE), {}, true); e[6] = param(pLfo(l, LF_PHASE)); e[7] = param(pLfo(l, LF_LEVEL));
            } else if (pg == 1) {
                if (step)
                    e[0] = param(pLfo(l, LF_STEPS));
                e[1] = param(pLfo(l, LF_SMOOTH)); e[2] = param(pLfo(l, LF_QUANT)); e[3] = param(pLfo(l, LF_ONESHOT));
                e[2].text = [this, l] { int q = (int)proc.value(pLfo(l, LF_QUANT)); return q < 2 ? juce::String("Off") : juce::String(q); };
                if (step) {
                    e[6] = param(pLfo(l, LF_SEMILOCK));
                    Entry x;
                    x.label = "Step Edit";
                    x.text = [] { return juce::String("Edit..."); };
                    x.press = [this] { page = 2; };
                    e[7] = x;
                }
            } else {
                int n = (int)V(pLfo(l, LF_STEPS));
                for (int i = 0; i < 8; i++) {
                    int s = (pg - 2) * 8 + i;
                    if (s < n)
                        e[(size_t)i] = stepEntry(l, s);
                }
            }
        }
        break;
    }
    return e;
}

juce::String Panel::moduleName(Module m) const
{
    static const char *const N[] = {"HOME", "OSC 1", "OSC 2", "OSC 3", "MUTANT 1", "MUTANT 2", "MUTANT 3", "MUTANT 4", "RING-NOISE",
                                    "MIXER", "FILTER 1", "FILTER 2", "AMP", "PRE-FX", "DELAY", "REVERB", "POST-FX", "ENV 1",
                                    "ENV 2", "ENV 3", "ENV 4", "ENV 5", "LFO 1", "LFO 2", "LFO 3", "LFO 4", "LFO 5", "VOICE",
                                    "ARP EDIT", "MACRO ASSIGN", "MOD MATRIX"};
    return N[m];
}
void Panel::open(Module m, int pg)
{
    if (m == module && pg == 0 && m != M_HOME && m != M_MACRO)
        page = (page + 1) % juce::jmax(1, pages());   /* (the module's button again: its next page) */
    else {
        module = m;
        page = pg;
    }
    touched = -1;
    repaint();
}

/* ============================================================================ build === */
Panel::Ctl &Panel::knob(int p, float cx, float cy, float size, const juce::String &label)
{
    Ctl c;
    c.kind = Ctl::KNOB;
    c.r = {cx - size / 2, cy - size / 2, size, size};
    c.label = label;
    if (p >= 0) {
        c.hp = proc.param(p);
        c.par = [p] { return p; };
        Entry e = param(p);
        c.getN = e.getN;
        c.setN = e.setN;
        c.begin = e.begin;
        c.end = e.end;
        c.stepN = e.stepN;
        c.defN = e.defN;
        c.bip = e.bip;
    }
    ctls.push_back(c);
    return ctls.back();
}
Panel::Ctl &Panel::button(juce::Rectangle<float> r, const juce::String &text, std::function<void()> click, std::function<bool()> on,
                          Lit lit, float textSize)
{
    Ctl c;
    c.kind = Ctl::BUTTON;
    c.r = r;
    c.label = text;
    c.click = std::move(click);
    c.on = std::move(on);
    c.lit = lit;
    c.textSize = textSize;
    ctls.push_back(c);
    return ctls.back();
}

void Panel::build()
{
    ctls.clear();
    ctls.reserve(160);
    auto *P = &proc;
    /* MASTER VOLUME */
    {
        auto *vol = proc.apvts.getParameter("volume");
        Ctl &c = knob(-1, 134, 268, 66, "MASTER VOLUME");
        c.hp = vol;
        c.getN = [vol] { return vol->getValue(); };
        c.setN = [vol](float n) { vol->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, n)); };
        c.begin = [vol] { swtd::gestureBegin(vol); };
        c.end = [vol] { swtd::gestureEnd(vol); };
        c.defN = 0.7f;
    }
    /* VOICE SPREAD: the voices apart in the stereo field, a little in pitch and filter */
    {
        auto *sp = proc.apvts.getParameter("spread");
        Ctl &c = knob(-1, 134, 172, 66, "VOICE SPREAD");
        c.hp = sp;
        c.getN = [sp] { return sp->getValue(); };
        c.setN = [sp](float n) { sp->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, n)); };
        c.begin = [sp] { swtd::gestureBegin(sp); };
        c.end = [sp] { swtd::gestureEnd(sp); };
        c.defN = 0.0f;
    }
    /* SETUP */
    auto apv = [P](const char *id) { return P->apvts.getParameter(id); };
    auto setAp = [](juce::RangedAudioParameter *q, float n) {
        swtd::gestureBegin(q);
        q->setValueNotifyingHost(n);
        swtd::gestureEnd(q);
    };
    auto *voices = apv("voices"), *quality = apv("quality"), *hostSync = apv("host_sync");
    button({44, 392, 82, 32}, "8 VOICES", [=] { setAp(voices, 0.0f); }, [voices] { return voices->getValue() < 0.5f; }, Lit::white, 11.5f).hp = voices;
    button({142, 392, 82, 32}, "16 VOICES", [=] { setAp(voices, 1.0f); }, [voices] { return voices->getValue() >= 0.5f; }, Lit::white, 11.5f).hp = voices;
    button({44, 456, 82, 32}, "ECO", [=] { setAp(quality, 0.0f); }, [quality] { return quality->getValue() < 0.5f; }, Lit::white, 11.5f).hp = quality;
    button({142, 456, 82, 32}, "HIGH", [=] { setAp(quality, 1.0f); }, [quality] { return quality->getValue() >= 0.5f; }, Lit::white, 11.5f).hp = quality;
    button({44, 520, 82, 32}, "HOST\nSYNC", [=] { setAp(hostSync, hostSync->getValue() > 0.5f ? 0.0f : 1.0f); },
           [hostSync] { return hostSync->getValue() > 0.5f; }, Lit::blue, 11.0f).hp = hostSync;
    button({142, 520, 82, 32}, "PANIC", [P] { P->panicNow(); }, [] { return false; }, Lit::orange, 11.5f);
    /* the look: from ACID on to LIQUID (the SKIN button runs LIQUID - METAL - Y2K - ACID) */
    layoutIdx = (int)ctls.size();
    button({184, 160, 60, 24}, "LAYOUT", [this] { setLayoutMode(!layoutMode); }, [this] { return layoutMode; }, Lit::orange, 11.0f);
    skinIdx = (int)ctls.size();
    button({184, 254, 60, 24}, "SKIN", [this] {
        if (layoutMode) {                         /* (RESET: the first order) */
            firstOrder();
            saveOrder();
            relayout();
            repaint();
            return;
        }
        int k = ((int)skin + 1) % NSKIN;
        setSkin((Skin)k);
        winsize::rememberSkin("HYDRATE", k);
        background = juce::Image();
        repaint();
        if (onSkin) onSkin();
    }, [] { return false; }, Lit::white, 11.5f);

    /* ARPEGGIATOR */
    knob(P_AR_TEMPO, ARPX[0], 118, 64, "TEMPO");
    knob(P_AR_RATCHET, ARPX[1], 118, 64, "RATCHET");
    knob(P_AR_CHANCE, ARPX[2], 118, 64, "CHANCE");
    knob(P_AR_GATE, ARPX[3], 118, 64, "GATE");
    knob(P_AR_MODE, ARPX[0], 330, 60, "MODE");
    knob(P_AR_OCT, ARPX[1], 330, 60, "OCTAVE");
    knob(P_AR_DIV, ARPX[2], 330, 60, "DIVISION");
    knob(P_AR_SWING, ARPX[3], 330, 60, "SWING");
    auto tog = [P](int p) { return [P, p] { P->setValue(p, P->value(p) > 0.5f ? 0.0f : 1.0f); }; };
    auto isOn = [P](int p) { return [P, p] { return P->value(p) > 0.5f; }; };
    button({ARPX[0] - 32, 448, 64, 32}, "ON", tog(P_AR_ON), isOn(P_AR_ON), Lit::blue, 12.0f).hp = P->param(P_AR_ON);
    button({ARPX[0] - 24, 490, 48, 20}, "EDIT", [this] { open(M_ARP); }, [this] { return module == M_ARP; }, Lit::orange, 10.5f);
    button({ARPX[1] - 32, 448, 64, 32}, "LATCH", tog(P_AR_LATCH), isOn(P_AR_LATCH), Lit::blue, 12.0f).hp = P->param(P_AR_LATCH);
    button({ARPX[2] - 32, 448, 64, 32}, "TRIPLET", [P] {
        static const int STRAIGHT[] = {0, 1, 1, 3, 3, 5, 5, 7, 7, 9, 9, 11}, TRIP[] = {2, 2, 2, 4, 4, 6, 6, 8, 8, 10, 10, 10};
        int d = juce::jlimit(0, NARPDIV - 1, (int)P->value(P_AR_DIV));
        bool trip = d == 2 || d == 4 || d == 6 || d == 8 || d == 10;
        P->setValue(P_AR_DIV, (float)(trip ? STRAIGHT[d] : TRIP[d]));
    }, [P] { int d = (int)P->value(P_AR_DIV); return d == 2 || d == 4 || d == 6 || d == 8 || d == 10; }, Lit::blue, 12.0f).hp = P->param(P_AR_DIV);
    button({ARPX[3] - 32, 448, 64, 32}, "TAP\nTEMPO", [this, P] {
        double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
        if (!taps.empty() && now - taps.back() > 2.0)
            taps.clear();
        taps.push_back(now);
        if (taps.size() > 4)
            taps.erase(taps.begin());
        if (taps.size() >= 3) {
            double span = (taps.back() - taps.front()) / (double)(taps.size() - 1);
            P->setValue(P_AR_TEMPO, (float)juce::jlimit(30.0, 300.0, 60.0 / span));
        }
    }, [P] { return P->beatNow.load(); }, Lit::blue, 11.0f);

    /* MAIN SYSTEMS: one centre line, two equal columns below the display */
    {
        Ctl c;
        c.kind = Ctl::ENCODER;
        c.r = {382 - 52, 116 - 52, 104, 104};
        ctls.push_back(c);
    }
    constexpr float CL = 282, CR = 388, CW = 94, FW = 200;
    button({CL, 334, CW, 32}, juce::String::fromUTF8("\xe2\x97\x80"), [this] { stepProgram(-1); }, [] { return false; }, Lit::white, 13.0f);
    button({CR, 334, CW, 32}, juce::String::fromUTF8("\xe2\x96\xb6"), [this] { stepProgram(1); }, [] { return false; }, Lit::white, 13.0f);
    button({CL, 396, CW, 32}, "BROWSE", [this] {
        auto r = getScreenBounds();
        auto at = shownPt(rectOf("BROWSE").getBottomLeft());
        programMenu(r.withSize(10, 10).translated((int)(at.x * getTransform().mat00), (int)(at.y * getTransform().mat00)));
    }, [] { return false; }, Lit::orange, 11.5f);
    button({CR, 396, CW, 32}, "SAVE", [this] { saveDialog(); }, [] { return false; }, Lit::orange, 11.5f);
    button({CL, 440, CW, 32}, "INIT", [this] {
        auto sc = getTransform().mat00;
        auto o = getScreenBounds().getTopLeft();
        auto at = shownRect(rectOf("INIT"));
        initMenu({o.x + (int)(at.getX() * sc), o.y + (int)(at.getBottom() * sc), (int)(at.getWidth() * sc), 2}, false);
    }, [] { return false; }, Lit::white, 11.5f);
    button({CR, 440, CW, 32}, "RANDOM", [this] {
        /* one press, one new sound; with SHIFT on a module page: only that module */
        if (juce::ModifierKeys::currentModifiers.isShiftDown() && module != M_HOME && module != M_MACRO && module != M_MOD) {
            randomModule();
            return;
        }
        proc.loadPatch(randomPatch(juce::Random::getSystemRandom().nextInt()));
        repaint();
    }, [] { return false; }, Lit::white, 11.5f);
    button({CL, 486, FW, 40}, "HOME", [this] { open(M_HOME); }, [this] { return module == M_HOME; }, Lit::white, 15.0f);
    {
        auto *ls = apv("low_split");
        button({CL, 540, FW, 32}, "LOW SPLIT", [=] {
            bool on = ls->getValue() < 0.5f;
            setAp(ls, on ? 1.0f : 0.0f);
            P->splitLearn.store(on);              /* on: the next key you play is the split */
        }, [ls, P] {
            if (P->splitLearn.load())             /* blinking while it waits for the key */
                return (juce::Time::getMillisecondCounter() / 300) % 2 == 0;
            return ls->getValue() > 0.5f;
        }, Lit::blue, 12.0f).hp = ls;
    }

    /* MASTER CONTROL: eight encoders, eight buttons, the display's fields */
    for (int i = 0; i < 8; i++) {
        float cx = MCX[i % 4], cy = i < 4 ? 92.0f : 512.0f;
        Ctl c;
        c.kind = Ctl::MKNOB;
        c.index = i;
        c.r = {cx - 31, cy - 31, 62, 62};
        c.ring = true;
        ctls.push_back(c);
        Ctl b;
        b.kind = Ctl::BUTTON;
        b.index = i;
        b.r = {cx - 30, i < 4 ? 154.0f : 408.0f, 60, 26};
        b.lit = Lit::white;
        b.click = [this, i] {
            auto es = entries();
            if (es[(size_t)i].press) {
                es[(size_t)i].press();
                touched = i;
                repaint();
            }
        };
        b.on = [this, i] {
            auto es = entries();
            const Entry &e = es[(size_t)i];
            return e.lit ? e.lit() : e.valid();
        };
        ctls.push_back(b);
        Ctl cell;
        cell.kind = Ctl::CELL;
        cell.index = i;
        cell.r = {R_DISP.getX() + 2 + (float)(i % 4) * MCW, R_DISP.getY() + 18.0f + (i < 4 ? 0.0f : 70.0f), MCW, 68};
        ctls.push_back(cell);
    }
    float rx = 1342 + DX + 518 + EX;
    button({rx, 66, 46, 30}, "EXIT", [this] {
        if (module == M_MACRO && macroSel >= 0)
            macroSel = -1, page = 0;
        else if (page > 0)
            page = 0;
        else
            module = M_HOME;
        repaint();
    }, [] { return false; }, Lit::white, 11.5f);
    button({rx, 136, 46, 30}, "VOICE", [this] { open(M_VOICE); }, [this] { return module == M_VOICE; }, Lit::orange, 11.5f);
    button({rx, 222, 46, 38}, juce::String::fromUTF8("\xe2\x96\xb2"), [this] {
        page = (page + pages() - 1) % pages();
        repaint();
    }, [] { return false; }, Lit::white, 14.0f);
    button({rx, 268, 46, 38}, juce::String::fromUTF8("\xe2\x96\xbc"), [this] {
        page = (page + 1) % pages();
        repaint();
    }, [] { return false; }, Lit::white, 14.0f);
    /* PHONE: the phone remote's QR code (lit while the remote is on) */
    button({rx, 342, 46, 34}, "PHONE", [this] { proc.remote.showPanel(*this, rectOf("PHONE").toNearestInt()); },
           [this] { return proc.remote.isEnabled(); }, Lit::blue, 10.0f);
    button({rx, 404, 46, 40}, "MACRO\nASSIGN", [this] {
        macroSel = -1;
        open(M_MACRO);
    }, [this] { return module == M_MACRO; }, Lit::orange, 10.0f);
    button({rx, 486, 46, 40}, "MOD\nMATRIX", [this] { open(M_MOD); }, [this] { return module == M_MOD; }, Lit::orange, 10.0f);

    /* FILTER CONTROLS: the five knobs on filter 1 or filter 2 */
    for (int k = 0; k < 5; k++) {
        static const char *const L[5] = {"CUTOFF", "RESONANCE", "DRIVE / MORPH", "ENV 1", "LFO 1"};
        Ctl &c = knob(-1, FCX[k], FCY[k], FCS, L[k]);
        auto pick = [this, k]() -> int {
            static const int F1[5] = {P_F1_CUT, P_F1_RES, P_F1_DRIVE, P_F1_ENV, P_F1_LFO};
            static const int F2[5] = {P_F2_CUT, P_F2_RES, P_F2_MORPH, P_F2_ENV, P_F2_LFO};
            return filterSel ? F2[k] : F1[k];
        };
        c.par = pick;
        c.getN = [this, pick] { int p = pick(); return toNorm(p, proc.value(p)); };
        c.setN = [this, pick](float n) { int p = pick(); proc.setValueInGesture(p, fromNorm(p, n)); };
        c.begin = [this, pick] { proc.beginEdit(pick()); };
        c.end = [this, pick] { proc.endEdit(pick()); };
        c.defN = k >= 3 ? 0.5f : k == 0 ? 1.0f : 0.0f;
        c.bip = k >= 3;
    }
    button({408, 864, 72, 44}, "FILTER\n1", [this] { filterSel = 0; repaint(); }, [this] { return filterSel == 0; }, Lit::blue, 12.5f);
    button({408, 922, 72, 44}, "FILTER\n2", [this] { filterSel = 1; repaint(); }, [this] { return filterSel == 1; }, Lit::blue, 12.5f);

    /* MODULE SELECT */
    msFirst = (int)ctls.size();
    for (const auto &m : MSP) {
        int mod = m.module;
        button(msRect(m), m.text, [this, mod] { open((Module)mod); }, [this, mod] { return module == mod; }, Lit::orange, 11.0f);
    }
    placeModules();
}

/* every control where this look has it: as built (ACID), or on ORIGINAL's grid */
void Panel::placeModules()
{
    using R = juce::Rectangle<float>;
    if (asBuilt.empty())
        for (const auto &c : ctls) asBuilt.push_back({c.r, c.label, c.textSize});
    for (size_t i = 0; i < ctls.size(); i++) {
        ctls[i].r = asBuilt[i].r;
        ctls[i].label = asBuilt[i].label;
        ctls[i].textSize = asBuilt[i].text;
    }
    if (!original())
        return;
    for (size_t i = 0; i < std::size(FLOW); i++) {
        Ctl &c = ctls[(size_t)msFirst + i];
        c.r = R(0, 0, og::BW, og::BH).withCentre({og::mx(FLOW[i].c), og::my(FLOW[i].row)});
        c.label = FLOW[i].text;
        c.textSize = 12.5f;
    }
    auto put = [this](const char *label, float cx, float cy, float w, float h, float text = 12.0f, const char *print = nullptr) {
        for (int i = 0; i < msFirst; i++) {
            Ctl &c = ctls[(size_t)i];
            if (c.label != juce::String::fromUTF8(label)) continue;
            c.r = R(0, 0, w, h).withCentre({cx, cy});
            if (c.kind == Ctl::BUTTON) c.textSize = text;
            if (print) c.label = print;
            return;
        }
        jassertfalse;                                    /* (a label renamed in build()) */
    };
    /* left: the two knobs and what belongs under them in SETUP's two columns */
    constexpr float SL = 76, SR = 188;
    put("VOICE SPREAD", SL, 165, 60, 60);
    put("MASTER VOLUME", SR, 165, 60, 60);
    put("LAYOUT", SL, 249, 96, 34);
    put("SKIN", SR, 249, 96, 34);
    put("8 VOICES", SL, 382, 96, 34);
    put("16 VOICES", SR, 382, 96, 34);
    put("ECO", SL, 451, 96, 34);
    put("HIGH", SR, 451, 96, 34);
    put("HOST\nSYNC", SL, 520, 96, 34, 12.0f, "HOST SYNC");
    put("PANIC", SR, 520, 96, 34);
    /* MAIN SYSTEMS: five equal rows */
    constexpr float ML = 326, MR = 438, MM = 382;
    auto row = [](int k) { return og::B0 + og::BD * (float)k; };
    put("\xe2\x97\x80", ML, row(0), 100, 34, 13.0f);
    put("\xe2\x96\xb6", MR, row(0), 100, 34, 13.0f);
    put("BROWSE", ML, row(1), 100, 34);
    put("SAVE", MR, row(1), 100, 34);
    put("INIT", ML, row(2), 100, 34);
    put("RANDOM", MR, row(2), 100, 34);
    put("HOME", MM, row(3), 212, 34, 13.0f);
    put("LOW SPLIT", MM, row(4), 212, 34, 13.0f);
    /* ARPEGGIATOR: knob, value window, name; the buttons in the same four columns */
    static const char *const AK[8] = {"TEMPO", "RATCHET", "CHANCE", "GATE", "MODE", "OCTAVE", "DIVISION", "SWING"};
    for (int i = 0; i < 8; i++)
        put(AK[i], og::ax(i % 4), og::AY[i / 4], 64, 64);
    put("ON", og::ax(0), row(2), 88, 34);
    put("LATCH", og::ax(1), row(2), 88, 34);
    put("TRIPLET", og::ax(2), row(2), 88, 34);
    put("TAP\nTEMPO", og::ax(3), row(2), 88, 34, 12.0f, "TAP TEMPO");
    put("EDIT", og::ax(3), og::LAST, 88, 34);
    /* MASTER CONTROL: mirrored about the display's middle (323) */
    constexpr float RX = 1658;
    put("EXIT", RX, og::L1, 56, 38);
    put("VOICE", RX, og::L2, 56, 38);
    put("\xe2\x96\xb2", RX, 249, 56, 38, 14.0f);
    put("\xe2\x96\xbc", RX, 311, 56, 38, 14.0f);
    put("PHONE", RX, 397, 56, 38, 11.5f);
    put("MACRO\nASSIGN", RX, 474, 56, 38, 10.5f);
    put("MOD\nMATRIX", RX, og::LAST, 56, 38, 10.5f);
    /* FILTER CONTROLS */
    put("CUTOFF", og::fx(0), og::FY[0], FCS, FCS);
    put("RESONANCE", og::fx(1), og::FY[0], FCS, FCS);
    put("DRIVE / MORPH", og::fx(2), og::FY[0], FCS, FCS);
    put("ENV 1", og::fx(0), og::FY[1], FCS, FCS);
    put("LFO 1", og::fx(1), og::FY[1], FCS, FCS);
    put("FILTER\n1", og::fx(2), og::FY[1] - 23, 96, 34, 12.5f, "FILTER 1");
    put("FILTER\n2", og::fx(2), og::FY[1] + 23, 96, 34, 12.5f, "FILTER 2");
    for (auto &c : ctls) {
        if (c.kind == Ctl::ENCODER)
            c.r = R(0, 0, 104, 104).withCentre({MM, 118});
        else if (c.kind == Ctl::MKNOB)
            c.r = R(0, 0, 62, 62).withCentre({dispX(c.index % 4), c.index < 4 ? og::L1 : og::LAST});
        else if (c.kind == Ctl::CELL)
            c.r = R(R_DISP.getX() + 2 + (float)(c.index % 4) * dispW(), R_DISP.getY() + dispY(c.index / 4) - 2.0f, dispW(), 76);
        else if (c.kind == Ctl::BUTTON && c.index >= 0)
            c.r = R(0, 0, 60, 26).withCentre({dispX(c.index % 4), c.index < 4 ? og::L2 : 474.0f});
    }
}

/* another look: its layout, its module buttons, its pictures */
void Panel::skinChanged()
{
    if (shownSkin == (int)skin)
        return;
    shownSkin = (int)skin;
    if (layoutMode) setLayoutMode(false);
    placeModules();
    background = plain = zoomCache = juce::Image();
    repaint();
}

/* ============================================================================ panel === */
HydratePanel::HydratePanel(HydrateProcessor &p) : proc(p)
{
    setLookAndFeel(&look);
    setOpaque(true);
    build();
    startTimerHz(60);
}
HydratePanel::~HydratePanel()
{
    stopTimer();
    if (saveWin != nullptr) {
        saveWin->exitModalState(0);
        saveWin.reset();
    }
    setLookAndFeel(nullptr);
}

void Panel::timerCallback()
{
    motion();
    if (++tick & 1u)                                     /* (all the rest: 30 times a second) */
        return;
    /* LOW SPLIT: the key the processor learned goes into the parameter (saved with the project) */
    if (int ln = proc.learnedSplit.load(); ln > 0) {
        auto *q = proc.apvts.getParameter("split_note");
        swtd::gestureBegin(q);
        q->setValueNotifyingHost(q->convertTo0to1((float)ln));
        swtd::gestureEnd(q);
        proc.learnedSplit.store(0);
    }
    /* OSC page: a knob after the oscillators (filter, amp, FX, mixer ...) moved, by hand, MIDI or automation:
       the display shows the output's scope for a moment, so the change can be seen */
    {
        double ps = 0.0;
        for (int q = P_RN_SRC1; q < P_ENV1; q++)
            ps += (double)proc.value(q) * (double)(q % 89 + 1);
        if (postInit && ps != postSig)
            scopeUntil = juce::Time::getMillisecondCounter() + 1500;
        postSig = ps;
        postInit = true;
    }
    /* repaint when anything shown changed */
    double s = (juce::Time::getMillisecondCounter() < scopeUntil ? 59.0 : 0.0) + (juce::Time::getMillisecondCounter() < flashUntil ? 977.0 : 0.0) + (double)module * 7.0 + (double)page * 131.0 + (double)macroSel * 17.0 + (double)filterSel * 3.0 + touched * 0.37;
    int k = 0;
    for (auto &c : ctls) {
        k++;
        if (c.kind == Ctl::KNOB && c.getN)
            s += c.getN() * (double)(k * 13 % 97 + 1);
        else if (c.kind == Ctl::BUTTON && c.on)
            s += c.on() ? (double)(k % 53 + 1) * 1.7 : 0.0;
    }
    auto es = entries();
    for (size_t i = 0; i < 8; i++)
        mkPar[i] = i < es.size() ? es[i].param : -1;
    for (size_t i = 0; i < es.size(); i++) {
        if (es[i].getN)
            s += es[i].getN() * (double)(i * 31 + 7);
        if (es[i].text)
            s += (double)es[i].text().hashCode() * 1e-9 * (double)(i + 1);
        if (es[i].text2)
            s += (double)es[i].text2().hashCode() * 1e-9 * (double)(i + 3);
    }
    double live = 0.0;
    for (int v = 0; v < MAXV; v++)
        live += std::floor(proc.voiceLevel[v].load() * 12.0f) * (double)(v + 1) * 0.11;
    live += (double)proc.arpStep.load() * 0.013;
    s += (double)proc.patchName().hashCode() * 1e-7;
    if (proc.voicesNow.load() > 0 || proc.scopeCopy(0) != 0.0f)
        live += proc.scopeCopy(100) * 1000.0 + proc.scopeCopy(300);
    for (int l = 0; l < 5; l++)
        live += proc.lfoNow[l].load() * 0.3 + proc.lfoPh[l].load() * 0.07 + proc.envPos[l].load() * 0.011;
    /* only what moves by itself (voices, arp, scope, LFOs): just those places, not the whole panel */
    if (s != sig) {
        sig = s;
        liveSig = live;
        repaint();
    } else if (live != liveSig) {
        liveSig = live;
        repaintLive();
    }
}

void Panel::motion()
{
    if (!isShowing() && tick != 0)
        return;
    const double now = juce::Time::getMillisecondCounterHiRes();
    const bool plays = proc.voicesNow.load() > 0;
    dotDrawn.resize(ctls.size(), -1.0f);
    for (size_t i = 0; i < ctls.size(); i++) {
        const Ctl &c = ctls[i];
        const int p = c.kind == Ctl::KNOB && c.par ? c.par() : c.kind == Ctl::MKNOB && c.index >= 0 && c.index < 8 ? mkPar[c.index] : -1;
        if (p >= 0 && p < NPARAM)
            (void)plays, (void)now;   /* (the red mod dot is gone again: nothing to follow) */
        const float at = dotOf(p);
        if (at == dotDrawn[i] || (at >= 0.0f && dotDrawn[i] >= 0.0f && std::fabs(at - dotDrawn[i]) < 0.0012f))
            continue;                                    /* (only what moves is drawn again) */
        dotDrawn[i] = at;
        auto r = c.r.expanded(24.0f);
        if (orderMoved())                                /* (LAYOUT: the section stands elsewhere) */
            for (int k = 0; k < NREG; k++)
                if (regBuilt(k).contains(c.r.getCentre())) {
                    r = r.transformedBy(regT(k));
                    break;
                }
        repaint(r.getSmallestIntegerContainer());
    }
    /* the ENV / LFO picture's point */
    const int envI = module >= M_ENV1 && module < M_ENV1 + 5 ? module - M_ENV1 : -1;
    const int lfoI = module >= M_LFO1 && module < M_LFO1 + 5 ? module - M_LFO1 : -1;
    if (markModule != (int)module) {
        markModule = (int)module;
        mark.clear();
    }
    float x = -1.0f;
    if (envI >= 0 || lfoI >= 0) {
        auto nrm = [this](int q) { const ParamDef &d = pdef(q); return d.hi > d.lo ? (proc.value(q) - d.lo) / (d.hi - d.lo) : 0.0f; };
        x = envI >= 0 ? shape::envelopeX(envI, proc.envPos[envI].load(), nrm) : shape::lfoX(lfoI, proc.lfoPh[lfoI].load(), nrm);
    }
    mark.feed(x, now, true);
    if (mark.shown != markDrawn) {
        markDrawn = mark.shown;
        repaint(shownRect(R_SMALL.expanded(6.0f)).expanded(1.0f).getSmallestIntegerContainer());
    }
}

void Panel::repaintLive()
{
    if (layoutMode) {
        repaint();
        return;
    }
    const juce::Rectangle<float> L[] = {
        R_DISP.expanded(6.0f), R_SMALL.expanded(6.0f), R_SCR.expanded(6.0f), R_MAIN.expanded(6.0f),
        juce::Rectangle<float>(voiceLed(0), voiceLed(15)).expanded(12.0f),
        juce::Rectangle<float>(stepLed(0), stepLed(15)).expanded(12.0f)};
    for (auto &r : L)
        if (&r != &L[2] || !original())                  /* (its module buttons change with a click only) */
            repaint(shownRect(r).expanded(1.0f).getSmallestIntegerContainer());
}

int Panel::ctlAt(juce::Point<float> p) const
{
    p = toBuilt(p);
    for (int i = (int)ctls.size() - 1; i >= 0; i--) {
        const Ctl &c = ctls[(size_t)i];
        auto r = c.kind == Ctl::KNOB || c.kind == Ctl::MKNOB || c.kind == Ctl::ENCODER ? c.r.expanded(6.0f) : c.r;
        if (r.contains(p))
            return layoutMode && i != layoutIdx && i != skinIdx ? -1 : i;   /* (LAYOUT: only LAYOUT and RESET) */
    }
    return -1;
}

/* a control's host parameter: its own, or the parameter of the display field it stands for */
juce::AudioProcessorParameter *Panel::hostParamFor(const Ctl &c)
{
    if (c.hp)
        return c.hp;
    if (c.par)                                               /* (the filter knobs: filter 1's or filter 2's) */
        return proc.param(c.par());
    if ((c.kind == Ctl::MKNOB || c.kind == Ctl::CELL) && c.index >= 0) {
        auto es = entries();
        if ((size_t)c.index < es.size() && es[(size_t)c.index].param >= 0)
            return proc.param(es[(size_t)c.index].param);
        if ((size_t)c.index < es.size() && es[(size_t)c.index].host != nullptr)
            return es[(size_t)c.index].host;
    }
    return nullptr;
}

swtd::Found Panel::tipAt(juce::Point<float> p)
{
    swtd::Found f;
    int i = ctlAt(p);
    if (i >= 0) { f.param = hostParamFor(ctls[(size_t)i]); f.label = ctls[(size_t)i].label; }
    return f;
}

/* right click: the host's menu for that parameter (MIDI Learn, automation ...); never a change of value */
bool Panel::hostMenu(const juce::MouseEvent &ev)
{
    if (!ev.mods.isPopupMenu())
        return false;
    int i = ctlAt(ev.position);
    if (i >= 0)
        if (auto *prm = hostParamFor(ctls[(size_t)i]))
            if (auto *editor = findParentComponentOfClass<juce::AudioProcessorEditor>())
                if (auto *ctx = editor->getHostContext())
                    if (auto menu = ctx->getContextMenuForParameter(prm))
                        menu->showNativeMenu(editor->getMouseXYRelative());
    return true;
}

void Panel::mouseDown(const juce::MouseEvent &ev)
{
    if (hostMenu(ev)) {
        active = -1;
        pressed = false;
        return;
    }
    active = ctlAt(ev.position);
    pressed = true;
    if (layoutMode && active < 0) {                      /* (LAYOUT: a column picked up) */
        pressed = false;
        for (int c = 0; c < 3; c++)
            for (int k = 0; k < 2; k++)
                if (sizeBtn(c, k).expanded(4.0f).contains(ev.position)) {
                    if (resize(c, scl[c] + (k == 0 ? -0.05f : 0.05f))) { saveOrder(); relayout(); }
                    return;
                }
        dragDx = 0.0f;
        for (int c = 0; c < 3; c++)
            if (colNow(c).contains(ev.position)) dragCol = c;
        repaint();
        return;
    }
    dragAcc = 0.0f;
    encAcc = 0;
    if (active < 0) {
        int t = tabAt(ev.position);
        if (t >= 0 && onSection && !ev.mods.isPopupMenu()) {
            pressed = false;
            onSection(t);
        }
        return;
    }
    Ctl &c = ctls[(size_t)active];
    switch (c.kind) {
    case Ctl::KNOB:
        if (c.getN) {
            dragStart = c.getN();
            if (c.begin)
                c.begin();
        }
        break;
    case Ctl::MKNOB: {
        auto es = entries();
        const Entry &e = es[(size_t)c.index];
        touched = c.index;
        if (e.getN) {
            dragStart = e.getN();
            if (e.begin)
                e.begin();
        }
        break;
    }
    case Ctl::BUTTON:
        if (c.click)
            c.click();
        break;
    case Ctl::CELL: {
        auto es = entries();
        const Entry &e = es[(size_t)c.index];
        touched = c.index;
        if (e.getN && (e.param >= 0 || e.host != nullptr)) {
            auto sc = getTransform().mat00;
            auto cr = shownRect(c.r);
            auto r = getScreenBounds().getTopLeft() + juce::Point<int>((int)(cr.getX() * sc), (int)(cr.getBottom() * sc));
            const auto at = juce::Rectangle<int>(r.x, r.y, (int)(cr.getWidth() * sc), 2);
            if (e.host != nullptr) voiceLimitMenu(e.host, *this, at);
            else menuFor(e, at);
        } else if (e.press)
            e.press();
        break;
    }
    default: break;
    }
    repaint();
}

void Panel::mouseDrag(const juce::MouseEvent &ev)
{
    if (layoutMode && dragCol >= 0) {
        dragDx = ev.position.x - ev.mouseDownPosition.x;
        repaint();
        return;
    }
    if (active < 0 || ev.mods.isPopupMenu())
        return;
    Ctl &c = ctls[(size_t)active];
    float dy = (float)(ev.getDistanceFromDragStartY());
    float span = ev.mods.isShiftDown() ? 1600.0f : 240.0f;
    if (c.kind == Ctl::KNOB && c.setN)
        c.setN(juce::jlimit(0.0f, 1.0f, dragStart - dy / span));
    else if (c.kind == Ctl::MKNOB) {
        auto es = entries();
        const Entry &e = es[(size_t)c.index];
        if (e.setN)
            e.setN(juce::jlimit(0.0f, 1.0f, dragStart - dy / span));
    } else if (c.kind == Ctl::ENCODER) {
        int steps = (int)(-dy / 24.0f);
        if (steps != encAcc) {
            stepProgram(steps - encAcc);
            encAcc = steps;
        }
    }
}

void Panel::mouseUp(const juce::MouseEvent &ev)
{
    if (layoutMode && dragCol >= 0) {                    /* (dropped onto another column: the two swap) */
        for (int c = 0; c < 3; c++)
            if (c != dragCol && colNow(c).contains(ev.position)) {
                int a = 0, b = 0;
                for (int k = 0; k < 3; k++) {
                    if (order[k] == dragCol) a = k;
                    if (order[k] == c) b = k;
                }
                std::swap(order[a], order[b]);
                saveOrder();
                relayout();
            }
        dragCol = -1;
        dragDx = 0.0f;
        repaint();
        return;
    }
    if (ev.mods.isPopupMenu() && active < 0)
        return;
    if (active >= 0) {
        Ctl &c = ctls[(size_t)active];
        if (c.kind == Ctl::KNOB && c.end && c.getN)
            c.end();
        else if (c.kind == Ctl::MKNOB) {
            auto es = entries();
            if (es[(size_t)c.index].end)
                es[(size_t)c.index].end();
        }
    }
    active = -1;
    pressed = false;
    repaint();
}

void Panel::mouseDoubleClick(const juce::MouseEvent &ev)
{
    if (ev.mods.isPopupMenu())
        return;
    int i = ctlAt(ev.position);
    if (i < 0)
        return;
    Ctl &c = ctls[(size_t)i];
    if (c.kind == Ctl::KNOB && c.setN) {
        if (c.begin) c.begin();
        c.setN(c.defN);
        if (c.end) c.end();
    } else if (c.kind == Ctl::MKNOB) {
        auto es = entries();
        const Entry &e = es[(size_t)c.index];
        if (e.setN) {
            if (e.begin) e.begin();
            e.setN(e.param >= 0 ? toNorm(e.param, pdef(e.param).def) : e.defN);
            if (e.end) e.end();
        }
    }
}

/* ------------------------------------------------------------------------ section zoom --- */
static juce::Rectangle<float> secArea(int i)
{
    const juce::Rectangle<float> A[] = {R_SETUP, R_MAIN, R_MC, R_ARP, R_FC, R_MS};
    return A[juce::jlimit(0, 5, i)];
}
int Panel::sectionCount() { return 6; }
juce::Rectangle<float> Panel::sectionArea(int i) { return shownRect(secArea(i)); }
juce::Rectangle<float> Panel::sectionTab(int i) { return sectionArea(i).withHeight(30.0f).reduced(5.0f, 5.0f); }
int Panel::tabAt(juce::Point<float> p) const
{
    for (int i = 0; i < sectionCount(); i++)
        if (sectionTab(i).expanded(2.0f).contains(p))
            return i;
    return -1;
}
void Panel::mouseMove(const juce::MouseEvent &ev)
{
    if (layoutMode && ctlAt(ev.position) < 0) {
        bool on = false;
        for (int c = 0; c < 3; c++) on |= colNow(c).contains(ev.position);
        setMouseCursor(on ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
        return;
    }
    setMouseCursor(ctlAt(ev.position) < 0 && tabAt(ev.position) >= 0 ? juce::MouseCursor::PointingHandCursor
                                                                       : juce::MouseCursor::NormalCursor);
}
void Panel::setZoom(juce::Rectangle<float> r, float relative)
{
    zoomR = r;
    zoomRel = r.isEmpty() ? 1.0f : juce::jmax(1.0f, relative);
    zoomCache = {};
    zoomScale = 0.0f;
    repaint();
}

juce::Point<float> Panel::cellKnob(int index) const
{
    for (const auto &c : ctls)
        if (c.kind == Ctl::MKNOB && c.index == index) return shownRect(c.r).getCentre();
    return {};
}

void Panel::mouseWheelMove(const juce::MouseEvent &ev, const juce::MouseWheelDetails &w)
{
    if (layoutMode) {                                    /* (LAYOUT: the column's size) */
        float d = (w.deltaY != 0.0f ? w.deltaY : w.deltaX) * (w.isReversed ? -1.0f : 1.0f);
        for (int c = 0; c < 3 && d != 0.0f; c++)
            if (colNow(c).contains(ev.position) && resize(c, scl[c] + (d > 0.0f ? 0.05f : -0.05f))) {
                saveOrder();
                relayout();
            }
        return;
    }
    int i = ctlAt(ev.position);
    if (i < 0)
        return;
    Ctl &c = ctls[(size_t)i];
    float dir = (w.deltaY != 0.0f ? w.deltaY : w.deltaX) > 0.0f ? 1.0f : -1.0f;
    if (w.isReversed)
        dir = -dir;
    auto turn = [&](const std::function<float()> &get, const std::function<void(float)> &set, const std::function<void()> &b,
                    const std::function<void()> &e, float stepN, int param) {
        if (!get || !set)
            return;
        const float way = wheel::names(param) ? -dir : dir;    /* (a list of names: down is the next one, as in its menu) */
        if (b) b();
        float st = stepN > 0.0f ? stepN : (ev.mods.isShiftDown() ? 0.002f : 0.012f);
        set(juce::jlimit(0.0f, 1.0f, get() + way * st + (stepN > 0.0f ? way * 0.001f : 0.0f)));
        if (e) e();
    };
    if (c.kind == Ctl::KNOB)
        turn(c.getN, c.setN, c.begin, c.end, c.stepN, c.par ? c.par() : -1);
    else if (c.kind == Ctl::MKNOB || c.kind == Ctl::CELL) {
        auto es = entries();
        const Entry &e = es[(size_t)c.index];
        touched = c.index;
        turn(e.getN, e.setN, e.begin, e.end, e.stepN, e.param);
    } else if (c.kind == Ctl::ENCODER)
        stepProgram(dir > 0 ? 1 : -1);
}

/* ============================================================================ menus === */
void Panel::menuFor(const Entry &e, juce::Rectangle<int> screen)
{
    for (int post = 0; post < 2; post++)
        if (e.param == pFx(post, FX_PRESET) && e.setN) {
            /* an FX preset: the presets of the type chosen now, set as the knob does (with its template) */
            const int t = (int)proc.value(pFx(post, FX_TYPE)), n = fxPresetCount(t);
            const int cur = (int)std::lround(proc.value(e.param));
            juce::PopupMenu m;
            for (int i = 0; i < n; i++)
                m.addItem(i + 1, fxPresetName(t, i), true, i == cur);
            auto setN = e.setN;
            m.showMenuAsync(menuOptions(screen), [setN, n](int r) {
                if (r > 0)
                    setN(n > 1 ? (float)(r - 1) / (float)(n - 1) : 0.0f);
            });
            return;
        }
    paramMenu(e.param, screen);
}

void Panel::paramMenu(int p, juce::Rectangle<int> screen)
{
    const ParamDef &d = pdef(p);
    juce::PopupMenu m;
    int cur = (int)std::lround(proc.value(p));
    auto set = [this, p](float v) { proc.setValue(p, v); };
    std::vector<float> vals;
    auto item = [&](juce::PopupMenu &menu, const juce::String &t, float v) {
        vals.push_back(v);
        menu.addItem((int)vals.size(), t, true, (int)std::lround(v) == cur);
    };
    switch (d.kind) {
    case K_WAVE: {
        if (d.lo < -1.5f)
            item(m, "OFF", -2.0f);
        if (d.lo < -0.5f)
            item(m, "Silence", -1.0f);
        for (int g = 0; g < NWGROUP; g++) {
            juce::PopupMenu sub;
            for (int w = WGROUP[g].first; w < WGROUP[g].first + WGROUP[g].count; w++)
                item(sub, waveName(w), (float)w);
            m.addSubMenu(WGROUP[g].name, sub, true, nullptr, cur >= WGROUP[g].first && cur < WGROUP[g].first + WGROUP[g].count);
        }
        break;
    }
    case K_DST: {
        const auto &D = dests();
        item(m, "Off", 0.0f);
        juce::String grp;
        juce::PopupMenu sub;
        bool tick = false;
        for (size_t i = 1; i <= D.size(); i++) {
            juce::String g = i < D.size() ? juce::String(D[i].group) : juce::String();
            if (g != grp) {
                if (grp.isNotEmpty())
                    m.addSubMenu(grp, sub, true, nullptr, tick);
                sub = juce::PopupMenu();
                tick = false;
                grp = g;
            }
            if (i < D.size()) {
                item(sub, D[i].name, (float)i);
                tick = tick || (int)i == cur;
            }
        }
        break;
    }
    case K_SRC: {
        for (int s = 0; s < SRC_CC0; s++)
            item(m, srcName(s), (float)s);
        for (int b = 0; b < 4; b++) {
            juce::PopupMenu sub;
            for (int c = b * 32; c < b * 32 + 32; c++)
                item(sub, srcName(SRC_CC0 + c), (float)(SRC_CC0 + c));
            m.addSubMenu("CC " + juce::String(b * 32) + "-" + juce::String(b * 32 + 31), sub);
        }
        break;
    }
    case K_CHOICE:
    case K_ONOFF:
        for (int i = (int)d.lo; i <= (int)d.hi; i++)
            item(m, d.choice[i], (float)i);
        break;
    case K_SYNC:
        for (int i = (int)d.lo; i <= (int)d.hi; i++)
            item(m, SYNC_NAME[i], (float)i);
        break;
    default:
        if (d.step > 0.0f && (d.hi - d.lo) / d.step <= 64.0f)
            for (float v = d.lo; v <= d.hi + 1e-3f; v += d.step) {
                char t[48];
                paramText(p, v, t, sizeof t);
                item(m, t, v);
            }
        else {
            vals.push_back(d.def);
            m.addItem(1, "Default (" + [&] { char t[48]; paramText(p, d.def, t, sizeof t); return juce::String(t); }() + ")");
        }
        break;
    }
    if (vals.empty())
        return;
    auto opts = menuOptions(screen).withMaximumNumColumns(4);
    m.showMenuAsync(opts, [set, vals](int r) {
        if (r > 0 && r <= (int)vals.size())
            set(vals[(size_t)(r - 1)]);
    });
}

void Panel::programMenu(juce::Rectangle<int> screen)
{
    juce::PopupMenu m;
    int n = proc.programCount(), cur = proc.getCurrentProgram();
    std::map<juce::String, juce::PopupMenu> cats;
    juce::PopupMenu user;
    for (int i = 0; i < n; i++) {
        if (i < factoryCount())
            cats[juce::String(factory(i).category)].addItem(i + 1, juce::String(i + 1).paddedLeft('0', 3) + "  " + proc.getProgramName(i), true, i == cur);
    }
    /* the user's patches, every subfolder of the patch folder its own category (as on the main panel) */
    swtd::presets::addGrouped(user, proc.userCategories, cur - factoryCount(), [&](juce::PopupMenu &t, int u) {
        int i = factoryCount() + u;
        t.addItem(i + 1, proc.getProgramName(i), true, i == cur);
    });
    for (auto &c : cats)
        m.addSubMenu(c.first, c.second);
    if (n > factoryCount())
        m.addSubMenu("User", user);
    m.addSeparator();
    m.addItem(10000, "Reload user patches");
    m.addItem(10001, "Open patch folder");
    m.addSeparator();
    m.addItem(10002, "MPE (each note its own bend, pressure, slide)", true, proc.mpeOn.load());
    m.addItem(10003, "HW LINK: your Hydrasynth ...", true, proc.hwLink.following());
    m.showMenuAsync(menuOptions(screen), [this, screen, here = juce::Component::SafePointer<juce::Component>(this)](int r) {
        if (r == 0 || here == nullptr) return;   /* (nothing chosen, or the window was closed under the open menu: this is gone) */
        if (r == 10003)
            juce::CallOutBox::launchAsynchronously(proc.hwLink.makePanel(), screen, nullptr);
        else if (r == 10002)
            proc.mpeOn = !proc.mpeOn.load();
        else if (r == 10000)
            proc.loadUserPatches();
        else if (r == 10001) {
            auto f = proc.savedTo.existsAsFile() ? proc.savedTo.getParentDirectory() : HydrateProcessor::patchFolder();
            f.createDirectory();
            f.startAsProcess();
        } else if (r > 0)
            proc.setCurrentProgram(r - 1);
        repaint();
    });
}
void Panel::stepProgram(int d)
{
    int n = proc.programCount();
    if (n <= 0)
        return;
    proc.setCurrentProgram(((proc.getCurrentProgram() + d) % n + n) % n);
    repaint();
}
void Panel::saveDialog()
{
    if (saveWin != nullptr)
        return;
    /* inside the plugin's window: a window of its own can open behind the host's plugin window */
    saveWin = std::make_unique<juce::AlertWindow>("SAVE", "The patch's name:", juce::MessageBoxIconType::NoIcon);
    auto *w = saveWin.get();
    w->setLookAndFeel(&look);
    w->addTextEditor("name", proc.patchName());
    w->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    pfio::addButtons(*w);   /* Folder, Import... */
    addAndMakeVisible(w);
    w->setCentrePosition(W / 2, H / 2);
    juce::Component::SafePointer<Panel> self(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([self](int r) {
        if (self == nullptr || self->saveWin == nullptr)
            return;
        if (pfio::handle(r, *self, (self->proc.savedTo.existsAsFile() ? self->proc.savedTo.getParentDirectory() : HydrateProcessor::patchFolder()), ".hydrate", "patch", [self] { if (self) { self->proc.rescanUser(); self->repaint(); } })) {
        } else if (r == 1) {
            auto name = self->saveWin->getTextEditorContents("name").trim();
            int prog = self->proc.writePatch(name);
            if (prog >= 0)
                self->flash("SAVED: " + name);
            else
                self->flash(name.isEmpty() ? "SAVE: NO NAME" : "SAVE FAILED");
        }
        juce::MessageManager::callAsync([self] {
            if (self != nullptr) {
                self->saveWin.reset();
                self->repaint();
            }
        });
    }), false);
    if (auto *ed = w->getTextEditor("name")) {
        ed->grabKeyboardFocus();
        ed->selectAll();
    }
}
void Panel::flash(const juce::String &t)
{
    flashText = t;
    flashUntil = juce::Time::getMillisecondCounter() + 3000;
    repaint();
}

static std::vector<int> moduleParams(int m)
{
    std::vector<int> v;
    auto range = [&](int a, int n) { for (int i = 0; i < n; i++) v.push_back(a + i); };
    switch (m) {
    case Panel::M_OSC1: case Panel::M_OSC2: case Panel::M_OSC3: range(pOsc(m - Panel::M_OSC1, 0), OS_N); break;
    case Panel::M_MUT1: case Panel::M_MUT2: case Panel::M_MUT3: case Panel::M_MUT4: range(pMut(m - Panel::M_MUT1, 0), MT_N); break;
    case Panel::M_RING: range(P_RN_SRC1, 4); v.push_back(P_MX_VOL1 + 3); v.push_back(P_MX_VOL1 + 4); break;
    case Panel::M_MIXER: range(P_MX_VOL1, P_MX_ROUTE - P_MX_VOL1 + 1); break;
    case Panel::M_F1: range(P_F1_TYPE, P_F1_VOWORD - P_F1_TYPE + 1); break;
    case Panel::M_F2: range(P_F2_TYPE, P_F2_KT - P_F2_TYPE + 1); break;
    case Panel::M_AMP: range(P_AMP_LFO2, 3); break;
    case Panel::M_PREFX: range(P_PREFX, FX_N); break;
    case Panel::M_POSTFX: range(P_POSTFX, FX_N); break;
    case Panel::M_DELAY: range(P_DL_TYPE, 8); break;
    case Panel::M_REVERB: range(P_RV_TYPE, 8); break;
    case Panel::M_VOICE: range(P_VO_POLY, P_VO_VMOD8 - P_VO_POLY + 1); break;
    case Panel::M_ARP: range(P_AR_ON, P_AR_CLKLOCK - P_AR_ON + 1); break;
    case Panel::M_MACRO: range(P_MC_VAL1, P_MOD1 - P_MC_VAL1); break;
    case Panel::M_MOD: range(P_MOD1, NMOD * MM_N); break;
    default:
        if (m >= Panel::M_ENV1 && m < Panel::M_ENV1 + 5) range(pEnv(m - Panel::M_ENV1, 0), EN_N);
        else if (m >= Panel::M_LFO1 && m < Panel::M_LFO1 + 5) range(pLfo(m - Panel::M_LFO1, 0), LF_N);
        break;
    }
    return v;
}

/* a menu inside the plugin's window (a separate window can open behind an always-on-top plugin window) */
juce::PopupMenu::Options Panel::menuOptions(juce::Rectangle<int> screen)
{
    auto o = juce::PopupMenu::Options().withTargetScreenArea(screen);
    if (auto *ed = findParentComponentOfClass<juce::AudioProcessorEditor>())
        o = o.withParentComponent(ed);
    return o;
}

void Panel::randomModule()
{
    juce::Random rnd;
    for (int q : moduleParams(module))
        proc.setValue(q, fromNorm(q, rnd.nextFloat()));
    repaint();
}

void Panel::initMenu(juce::Rectangle<int> screen, bool random)
{
    juce::PopupMenu m;
    m.addItem(1, random ? "Randomize the patch" : "Init the patch");
    if (module != M_HOME)
        m.addItem(2, (random ? "Randomize " : "Init ") + moduleName(module));
    m.showMenuAsync(menuOptions(screen), [this, random](int r) {
        if (r <= 0)
            return;
        juce::Random rnd;
        auto rv = [&](int p) {
            const ParamDef &d = pdef(p);
            return fromNorm(p, rnd.nextFloat()) + 0.0f * d.lo;
        };
        if (r == 1) {
            Patch p;
            patchInit(p);
            if (random) {
                for (int mod : std::initializer_list<int>{M_OSC1, M_OSC2, M_OSC3, M_MUT1, M_MUT2, M_MUT3, M_MUT4, M_RING, M_F1, M_F2, M_ENV1, M_ENV1 + 2, M_LFO1, M_LFO1 + 1, M_LFO1 + 2})
                    for (int q : moduleParams(mod))
                        p.v[q] = rv(q);
                for (int s = 0; s < 3; s++)
                    p.v[P_MX_VOL1 + s] = 40.0f + rnd.nextFloat() * 88.0f;
                p.v[P_MX_VOL1 + 3] = rnd.nextFloat() < 0.3f ? rnd.nextFloat() * 80.0f : 0.0f;
                p.v[P_MX_VOL1 + 4] = rnd.nextFloat() < 0.2f ? rnd.nextFloat() * 40.0f : 0.0f;
                p.v[pEnv(1, EN_ATK)] = rnd.nextFloat() * rnd.nextFloat() * 2.0f;
                p.v[pEnv(1, EN_DEC)] = rnd.nextFloat() * 3.0f;
                p.v[pEnv(1, EN_SUS)] = rnd.nextFloat() * 128.0f;
                p.v[pEnv(1, EN_REL)] = rnd.nextFloat() * 2.5f;
                p.v[pEnv(1, EN_DLY)] = 0.0f;
                p.v[P_F1_CUT] = 40.0f + rnd.nextFloat() * 88.0f;
                for (int s = 0; s < 4; s++) {
                    p.v[pMod(s, MM_SRC)] = (float)(1 + rnd.nextInt(SRC_LFO1U + 4));
                    p.v[pMod(s, MM_DST)] = (float)(1 + rnd.nextInt((int)dests().size() - 1));
                    p.v[pMod(s, MM_DEPTH)] = (rnd.nextFloat() - 0.5f) * 80.0f;
                }
                p.v[P_RV_WET] = rnd.nextFloat() * 40.0f;
                p.v[P_DL_WET] = rnd.nextFloat() * 30.0f;
                std::snprintf(p.name, NAME_LEN, "Random");
            }
            proc.loadPatch(p);
        } else {
            for (int q : moduleParams(module))
                proc.setValue(q, random ? rv(q) : pdef(q).def);
        }
        repaint();
    });
}

/* ============================================================================ paint === */
void Panel::paintBackground(juce::Graphics &g, float density)
{
    using namespace juce;
    drawPanel(g, Rectangle<float>(0, 0, (float)W, (float)H), density);
    drawMetal(g, Rectangle<float>(0, 0, (float)W, (float)H), density);
    /* the name */
    {
        Path drop;
        const float x = original() ? 30.0f : 34.0f, y = 30;
        drop.startNewSubPath(x + 22, y);
        drop.cubicTo(x + 34, y + 18, x + 44, y + 30, x + 44, y + 42);
        drop.cubicTo(x + 44, y + 56, x + 34, y + 64, x + 22, y + 64);
        drop.cubicTo(x + 10, y + 64, x, y + 56, x, y + 42);
        drop.cubicTo(x, y + 30, x + 10, y + 18, x + 22, y);
        drop.closeSubPath();
        g.setColour(col::title);
        g.fillPath(drop);
        g.setColour(Colour(0xff17171a));
        for (int k = 0; k < 3; k++)
            g.drawLine(x + 8, y + 36 + k * 8, x + 36, y + 36 + k * 8 - 4, 2.4f);
        g.setFont(font(Face::heavy, 34.0f).withExtraKerningFactor(0.12f));
        g.setColour(col::legend);
        g.drawText("DURST", Rectangle<float>(x + 52, 34, 170, 40), Justification::centredLeft);
        g.setFont(font(Face::label, 12.5f).withExtraKerningFactor(0.16f));
        g.setColour(col::dim);
        g.drawText("WAVE MORPHING SYNTH", Rectangle<float>(x + 54, 72, 170, 16), Justification::centredLeft);
        drawTag(g, original() ? Rectangle<float>(30, 101, 120, 24) : Rectangle<float>(96, 98, 120, 24));
    }
    if (original()) {
        paintOriginal(g, density);
        return;
    }
    drawLegend(g, "VOICE SPREAD", Rectangle<float>(54, 207, 160, 16), 12.0f);
    drawLegend(g, "MASTER VOLUME", Rectangle<float>(54, 303, 160, 16), 12.0f);
    drawWell(g, R_SETUP, "SETUP");
    drawLegend(g, "VOICES", Rectangle<float>(44, 368, 180, 18), 11.0f, Justification::centred, col::dim);
    drawLegend(g, "QUALITY", Rectangle<float>(44, 432, 180, 18), 11.0f, Justification::centred, col::dim);
    drawLegend(g, "VOICE ACTIVITY", Rectangle<float>(44, 566, 180, 14), 9.5f, Justification::centred, col::dim);

    /* ARPEGGIATOR */
    drawWell(g, R_ARP, "ARPEGGIATOR");
    static const char *const AL1[4] = {"TEMPO", "RATCHET", "CHANCE", "GATE"};
    static const char *const AL2[4] = {"MODE", "OCTAVE", "DIVISION", "SWING"};
    for (int i = 0; i < 4; i++) {
        drawLegend(g, AL1[i], Rectangle<float>(ARPX[i] - 46, 162, 92, 18), 13.0f);
        drawLegend(g, AL2[i], Rectangle<float>(ARPX[i] - 46, 400, 92, 18), 13.0f);
    }
    /* the scales beside the stepped knobs, with their leader lines */
    auto scaleL = [&](float cx, float cy, std::initializer_list<const char *> left, std::initializer_list<const char *> right,
                      float wl, float wr) {
        int i = 0;
        for (auto t : left) {
            float y = cy + 24 - (float)i * 16;
            drawLegend(g, t, Rectangle<float>(cx - 34 - wl, y - 8, wl, 13), 8.4f, Justification::centredLeft);
            g.setColour(col::dim.withAlpha(0.75f));
            g.drawLine(cx - 34 - wl, y + 6, cx - 24, y + 6, 0.8f);
            i++;
        }
        i = 0;
        for (auto t : right) {
            float y = cy - 24 + (float)i * 16;
            drawLegend(g, t, Rectangle<float>(cx + 34, y - 8, wr, 13), 8.4f, Justification::centredRight);
            g.setColour(col::dim.withAlpha(0.75f));
            g.drawLine(cx + 24, y + 6, cx + 34 + wr, y + 6, 0.8f);
            i++;
        }
    };
    scaleL(ARPX[0], 330, {"UP", "DOWN", "UP/DN", "UP & DN"}, {"ORDER", "RANDOM", "CHORD", "PHRASE"}, 46, 44);
    scaleL(ARPX[1], 330, {}, {"1", "2", "3", "4"}, 0, 5);
    scaleL(ARPX[2], 330, {"1/4", "1/8", "1/16", "1/32"}, {}, 28, 0);
    scaleL(ARPX[3], 330, {"OFF", "52%", "54%", "58%"}, {"62%", "66%", "70%", "75%"}, 30, 30);
    drawLegend(g, "SUSTAIN", Rectangle<float>(ARPX[1] - 40, 488, 80, 16), 10.0f, Justification::centred, col::title.withAlpha(0.7f));
    drawLegend(g, "ARP STEP", Rectangle<float>(R_ARP.getX(), 566, R_ARP.getWidth(), 14), 9.5f, Justification::centred, col::dim);

    /* MAIN SYSTEMS */
    drawWell(g, R_MAIN, "MAIN SYSTEMS");
    drawLegend(g, "PATCH", Rectangle<float>(332, 174, 100, 14), 10.0f, Justification::centred, col::dim);
    drawLegend(g, "-1", Rectangle<float>(282, 369, 94, 13), 10.0f, Justification::centred, col::title.withAlpha(0.8f));
    drawLegend(g, "+1", Rectangle<float>(388, 369, 94, 13), 10.0f, Justification::centred, col::title.withAlpha(0.8f));

    /* MASTER CONTROL */
    drawWell(g, R_MC, "MASTER CONTROL");
    for (int i = 0; i < 8; i++) {
        float cx = MCX[i % 4];
        drawLegend(g, juce::String(i + 1), Rectangle<float>(cx - 10, i < 4 ? 182.0f : 390.0f, 20, 16), 12.0f, Justification::centred, col::dim);
    }
    g.setColour(Colour(0xff050506));
    g.fillRoundedRectangle(R_DISP.expanded(4.0f), 5.0f);
    g.setColour(Colour(0xff2c2c30));
    g.drawRoundedRectangle(R_DISP.expanded(4.0f), 5.0f, 1.2f);
    drawLegend(g, "PAGE", Rectangle<float>(1338 + DX + 518 + EX, 310, 54, 16), 11.0f, Justification::centred, col::dim);

    /* FILTER CONTROLS */
    drawWell(g, R_FC, "FILTER CONTROLS");
    static const char *const FL[5] = {"CUTOFF", "RESONANCE", "DRIVE / MORPH", "ENV 1", "LFO 1"};
    for (int k = 0; k < 5; k++) {
        drawLegend(g, FL[k], Rectangle<float>(FCX[k] - 70, FCY[k] + FCS / 2 + 10, 140, 20), 15.0f);
        if (k >= 3) {
            drawLegend(g, "-", Rectangle<float>(FCX[k] - FCS / 2 - 8, FCY[k] + FCS / 2 - 12, 14, 16), 16.0f);
            drawLegend(g, "+", Rectangle<float>(FCX[k] + FCS / 2 - 6, FCY[k] + FCS / 2 - 12, 14, 16), 16.0f);
        }
    }

    /* MODULE SELECT: a screen - its glass, the columns' heads, faint guides; the entries are drawn live (paint) */
    drawWell(g, R_MS, "MODULE SELECT");
    lcd::glass(g, R_SCR, 8.0f);
    {
        Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(R_SCR.toNearestInt());
        g.setColour(col::oled.withAlpha(0.05f));                 /* (a fine grid on the glass) */
        for (float x = R_SCR.getX(); x < R_SCR.getRight(); x += 12.0f) g.fillRect(x, R_SCR.getY(), 1.0f, R_SCR.getHeight());
        for (float y = R_SCR.getY(); y < R_SCR.getBottom(); y += 12.0f) g.fillRect(R_SCR.getX(), y, R_SCR.getWidth(), 1.0f);
    }
    g.setFont(font(Face::mono, 15.0f));
    for (int c = 0; c < 6; c++) {
        auto hr = Rectangle<float>(scX(c) - SCW * 0.5f + 8, R_SCR.getY() + 16, SCW - 16, 22);
        g.setColour(col::oledDim);
        g.drawText(SCHEAD[c], hr, Justification::centred);
        g.fillRect(hr.getX() + 10, hr.getBottom() + 4, hr.getWidth() - 20, 1.0f);
        if (c > 0) {
            float dash[2] = {3.0f, 5.0f};
            g.setColour(col::oledDim.withAlpha(0.35f));
            g.drawDashedLine(Line<float>(scX(c) - SCW * 0.5f, R_SCR.getY() + 20, scX(c) - SCW * 0.5f, R_SCR.getBottom() - 20), dash, 2, 1.0f);
        }
    }
    drawSurface(g, Rectangle<float>(0, 0, (float)W, (float)H), density);
}

/* ORIGINAL: its print, on the grid (namespace og) */
void Panel::paintOriginal(juce::Graphics &g, float density)
{
    using namespace juce;
    auto print = [&g](const String &t, float cx, float cy, float size, Colour c = col::legend) {
        drawLegend(g, t, Rectangle<float>(0, 0, 150, 20).withCentre({cx, cy}), size, Justification::centred, c);
    };
    drawWell(g, R_SETUP, "SETUP");
    print("SPREAD", 76, 211, 13.0f);
    print("VOLUME", 188, 211, 13.0f);
    print("VOICES", 132, 354, 11.0f, col::dim);
    print("QUALITY", 132, 423, 11.0f, col::dim);
    print("SYSTEM", 132, 492, 11.0f, col::dim);
    print("VOICE ACTIVITY", 132, 555, 11.0f, col::dim);

    drawWell(g, R_MAIN, "MAIN SYSTEMS");
    print("PATCH", 382, og::L3, 13.0f);

    drawWell(g, R_MC, "MASTER CONTROL");
    for (int i = 0; i < 8; i++)
        print(String(i + 1), dispX(i % 4), i < 4 ? og::L3 : 443.0f, 13.0f);
    print("PAGE", 1658, 280, 11.0f, col::dim);

    drawWell(g, R_ARP, "ARPEGGIATOR");
    static const char *const AL[8] = {"TEMPO", "RATCHET", "CHANCE", "GATE", "MODE", "OCTAVE", "DIVISION", "SWING"};
    for (int i = 0; i < 8; i++)
        print(AL[i], og::ax(i % 4), og::AY[i / 4] + 99.0f, 13.0f);
    print("ARP STEP", og::ax(1), 562, 11.0f, col::dim);

    drawWell(g, R_FC, "FILTER CONTROLS");
    static const char *const FL[6] = {"CUTOFF", "RESONANCE", "DRIVE / MORPH", "ENV 1", "LFO 1", "SELECT"};
    for (int k = 0; k < 6; k++) {
        const float x = og::fx(k % 3), y = og::FY[k / 3];
        print(FL[k], x, y + 66.0f, 15.0f);
        if (k == 3 || k == 4) {
            print("-", x - 46.0f, y + 40.0f, 16.0f);
            print("+", x + 46.0f, y + 40.0f, 16.0f);
        }
    }

    drawWell(g, R_MS, "MODULE SELECT");
    paintFlow(g);
    g.excludeClipRegion(R_DISP.expanded(4.0f).toNearestInt());            /* (the displays' glass: clean, no lamp on it here) */
    g.excludeClipRegion(R_SMALL.expanded(4.0f).toNearestInt());
    for (int i = 0; i < 8; i++)
        g.excludeClipRegion(og::window(i).toNearestInt());
    drawSurface(g, Rectangle<float>(0, 0, (float)W, (float)H), density);
    /* the lamp's soft light on the steel, one light over the whole panel wherever its sections stand */
    for (int i = 0; i < NREG; i++) {
        Graphics::ScopedSaveState ss(g);
        g.reduceClipRegion(regBuilt(i).getSmallestIntegerContainer());
        g.addTransform(regT(i).inverted());
        lampLight(g);
    }
}

/* ORIGINAL: MODULE SELECT's signal flow, printed on the steel. Every line in the middle of a gap or of a button */
void Panel::paintFlow(juce::Graphics &g)
{
    using namespace juce;
    using og::mx;
    using og::my;
    Path p;
    auto run = [&p](std::initializer_list<Point<float>> pts) {
        bool first = true;
        for (auto q : pts) { if (first) p.startNewSubPath(q); else p.lineTo(q); first = false; }
    };
    const float bus = mx(2) + 66.375f, f0 = mx(3) + 66.375f, f1 = mx(4) + 66.375f, d0 = mx(6) + 66.375f, d1 = mx(7) + 66.375f;
    run({{mx(0), my(1)}, {bus, my(1)}, {bus, my(4)}, {mx(0), my(4)}});    /* the sources into one line, */
    run({{mx(0), my(3)}, {bus, my(3)}});
    run({{mx(0), my(2)}, {f0, my(2)}});                                   /* the mixer, */
    run({{mx(4), my(1)}, {f0, my(1)}, {f0, my(3)}, {mx(4), my(3)}});      /* the filters side by side or in a row, */
    run({{mx(4), my(1)}, {f1, my(1)}, {f1, my(3)}, {mx(4), my(3)}});
    run({{mx(4), my(1)}, {mx(4), my(3)}});
    run({{f1, my(2)}, {d0, my(2)}, {d0, my(1)}, {mx(7), my(1)}, {mx(7), my(3)}, {d1, my(3)}, {d1, my(2)}, {mx(8), my(2)}});
    g.setColour(Colour(0xffc9ccd0));
    g.strokePath(p, PathStrokeType(1.8f, PathStrokeType::mitered));
    /* the envelopes' and LFOs' bars with their names; dotted: ENV 1 and LFO 1 on the filters, ENV 2 and LFO 2 on the amp */
    for (int k = 0; k < 2; k++) {
        const float y = my(k ? 4 : 0);
        drawLegend(g, k ? "LFOS" : "ENVELOPES", Rectangle<float>(mx(4) - 196.4f, y - 10.0f, 108, 20), 13.0f, Justification::centredRight, col::title);
        g.setColour(col::title);
        const float x0 = mx(4) - 66.375f - 10.0f;
        g.fillRect(Rectangle<float>(x0, y - 2.0f, mx(8) - x0, 4.0f));
    }
    g.setColour(Colour(0xffc9ccd0).withAlpha(0.85f));
    const float dash[2] = {3.0f, 3.0f}, hh = og::BH * 0.5f;
    auto dl = [&](float x, float y0, float y1) { g.drawDashedLine(Line<float>(x, y0, x, y1), dash, 2, 1.4f); };
    dl(mx(4), my(0) + hh, my(1) - hh);
    dl(mx(5), my(0) + hh, my(2) - hh);
    dl(mx(4), my(3) + hh, my(4) - hh);
    dl(mx(5), my(2) + hh, my(4) - hh);
}

/* a studio lamp at the left, mirrored matt and wide in the steel; the far corners fall off */
void Panel::lampLight(juce::Graphics &g)
{
    using namespace juce;
    const Rectangle<float> all(-200.0f, -200.0f, (float)W + 400.0f, (float)H + 400.0f);
    ColourGradient l(Colour(0xfffff2e0).withAlpha(0.115f), W * 0.17f, H * 0.10f, Colours::transparentWhite, W * 0.80f, H * 0.62f, true);
    l.addColour(0.35, Colour(0xfffff2e0).withAlpha(0.060f));
    l.addColour(0.70, Colour(0xfffff2e0).withAlpha(0.012f));
    g.setGradientFill(l);
    g.fillRect(all);
    g.setGradientFill(ColourGradient(Colours::transparentBlack, W * 0.36f, H * 0.34f, Colours::black.withAlpha(0.40f), W * 1.04f, H * 1.10f, true));
    g.fillRect(all);
}

void Panel::paintModScreen(juce::Graphics &g)
{
    using namespace juce;
    if (original())
        return;
    g.setFont(font(Face::mono, 16.0f));
    for (const auto &m : MSP) {
        auto r = msRect(m).reduced(4.0f, 4.0f);
        bool on = module == m.module;
        if (on) {
            g.setColour(col::oled.withAlpha(0.25f));
            g.fillRoundedRectangle(r.expanded(3.0f), 6.0f);
            g.setColour(col::oled);
            g.fillRoundedRectangle(r, 4.0f);
            g.setColour(col::oledBg);
        } else {
            g.setColour(col::oled.withAlpha(0.35f));
            g.drawRoundedRectangle(r, 4.0f, 1.0f);
            g.setColour(col::oled.withAlpha(0.85f));
        }
        g.drawText(m.text, r, Justification::centred);
    }
}

void Panel::paintMainDisplay(juce::Graphics &g)
{
    using namespace juce;
    auto r = R_SMALL;
    if (!original()) {
        g.setColour(col::oledBg);
        g.fillRoundedRectangle(r.expanded(4), 4.0f);
        g.setColour(Colour(0xff2c2c30));
        g.drawRoundedRectangle(r.expanded(4), 4.0f, 1.2f);
    }
    /* the top line: the patch's number and category */
    g.setFont(font(Face::mono, 12.5f));
    g.setColour(col::oledDim);
    int prog = proc.getCurrentProgram();
    g.drawText(juce::String(prog + 1).paddedLeft('0', 3) + "  " + proc.patchCategory().toUpperCase(), r.reduced(6, 4).withHeight(14), Justification::centredLeft);
    if (juce::Time::getMillisecondCounter() < flashUntil) {
        g.setColour(Colour(0xff121214));
        g.fillRect(r.reduced(4, 2).withHeight(18));
        g.setColour(col::orangeLit);
        g.drawText(flashText, r.reduced(6, 4).withHeight(14), Justification::centredLeft);
    } else if (proc.splitLearn.load()) {
        g.setColour(col::blueLit);
        g.drawText("SPLIT: PLAY KEY", r.reduced(6, 4).withHeight(14), Justification::centredRight);
    } else if (proc.apvts.getRawParameterValue("low_split")->load() > 0.5f) {
        int sn = (int)proc.apvts.getRawParameterValue("split_note")->load();
        g.setColour(col::blueLit);
        g.drawText("SPLIT " + juce::MidiMessage::getMidiNoteName(sn, true, true, 3), r.reduced(6, 4).withHeight(14), Justification::centredRight);
    }
    /* the wave: the oscillator's when an oscillator page is open, else the output's scope */
    auto wv = Rectangle<float>(r.getX() + 6, r.getY() + 22, r.getWidth() - 12, 62);
    Path p;
    juce::Point<float> markP;
    bool hasMark = false;
    bool oscView = module >= M_OSC1 && module <= M_OSC3 &&
                   !(juce::Time::getMillisecondCounter() < scopeUntil && proc.voicesNow.load() > 0);
    /* an ENV or LFO page: the shape its settings make */
    const int envI = module >= M_ENV1 && module < M_ENV1 + 5 ? module - M_ENV1 : -1;
    const int lfoI = module >= M_LFO1 && module < M_LFO1 + 5 ? module - M_LFO1 : -1;
    if (oscView) {
        int o = module - M_OSC1;
        const WaveBank &W = WaveBank::get();
        bool scan = o < 2 && proc.value(pOsc(o, OS_MODE)) > 0.5f;
        const float *tA = nullptr, *tB = nullptr;
        float a = 0.0f;
        if (scan) {
            int list[8], n = 0;
            for (int w = 0; w < 8; w++) {
                int v = (int)proc.value(pOsc(o, OS_WAV1 + w));
                if (w == 0 && v < 0) v = 0;
                if (v >= -1) list[n++] = v;
            }
            float pos = juce::jlimit(1.0f, (float)n, proc.value(pOsc(o, OS_SCAN))) - 1.0f;
            int i = juce::jmin((int)pos, n - 1), j = juce::jmin(i + 1, n - 1);
            a = pos - (float)i;
            tA = list[i] >= 0 ? W.table(list[i], 2) : nullptr;
            tB = list[j] >= 0 ? W.table(list[j], 2) : nullptr;
        } else
            tA = W.table(juce::jlimit(0, NWAVE - 1, (int)proc.value(pOsc(o, OS_WAVE))), 2);
        /* LIVE: while a key holds a note, the wave as that voice plays it (mutants, scan, sync and all) */
        float lw[128];
        bool live = proc.liveWave(o, lw);
        float lpk = 1e-6f;
        if (live)
            for (float y : lw) lpk = juce::jmax(lpk, std::fabs(y));
        live = live && lpk > 1e-4f;   /* a silent oscillator: its still picture */
        for (int i = 0; i <= 128; i++) {
            float x = (float)i / 128.0f;
            float y = live ? lw[i & 127] / lpk : (tA ? readTab(tA, x) * (1 - a) : 0.0f) + (tB ? readTab(tB, x) * a : 0.0f);
            float px = wv.getX() + x * wv.getWidth(), py = wv.getCentreY() - y * wv.getHeight() * 0.45f;
            if (i == 0) p.startNewSubPath(px, py); else p.lineTo(px, py);
        }
    } else if (envI >= 0 || lfoI >= 0) {
        auto val = [this](int q) { return proc.value(q); };
        auto nrm = [this](int q) { const ParamDef &d = pdef(q); return d.hi > d.lo ? (proc.value(q) - d.lo) / (d.hi - d.lo) : 0.0f; };
        auto ys = envI >= 0 ? shape::envelope(envI, val, nrm) : shape::lfo(lfoI, val, nrm);
        for (int i = 0; i <= 128; i++) {
            float y = envI >= 0 ? ys[(size_t)i] * 2.0f - 1.0f : ys[(size_t)i];
            float px = wv.getX() + (float)i / 128.0f * wv.getWidth(), py = wv.getCentreY() - y * wv.getHeight() * 0.45f;
            if (i == 0) p.startNewSubPath(px, py); else p.lineTo(px, py);
        }
        /* LIVE: where the newest voice (or a free LFO) is right now */
        const float mx = mark.shown;
        if (mx >= 0.0f) {
            const float fx = juce::jlimit(0.0f, 128.0f, mx * 128.0f);
            const int i = juce::jmin(127, (int)fx);
            float y = ys[(size_t)i] + (ys[(size_t)i + 1] - ys[(size_t)i]) * (fx - (float)i);
            if (envI >= 0)
                y = y * 2.0f - 1.0f;
            markP = {wv.getX() + mx * wv.getWidth(), wv.getCentreY() - y * wv.getHeight() * 0.45f};
            hasMark = true;
        }
    } else {
        /* the scope: a cycle found at a rising zero crossing */
        int start = 0;
        for (int i = 1; i < 256; i++)
            if (proc.scopeCopy(i - 1) <= 0.0f && proc.scopeCopy(i) > 0.0f) { start = i; break; }
        float pk = 0.05f;
        for (int i = 0; i < 256; i++)
            pk = juce::jmax(pk, std::fabs(proc.scopeCopy(start + i)));
        for (int i = 0; i < 256; i++) {
            float y = proc.scopeCopy(start + i) / pk;
            float px = wv.getX() + (float)i / 255.0f * wv.getWidth(), py = wv.getCentreY() - y * wv.getHeight() * 0.45f;
            if (i == 0) p.startNewSubPath(px, py); else p.lineTo(px, py);
        }
    }
    g.setColour(col::blueLit.withAlpha(0.25f));
    g.strokePath(p, PathStrokeType(3.0f));
    g.setColour(Colour(0xffbfe4ff));
    g.strokePath(p, PathStrokeType(1.3f));
    if (hasMark) {
        /* the playhead: a faint line through the picture and a glowing point on the curve */
        g.setColour(col::blueLit.withAlpha(0.22f));
        g.drawVerticalLine((int)markP.x, wv.getY() + 14.0f, wv.getBottom());
        g.setColour(col::blueLit.withAlpha(0.45f));
        g.fillEllipse(markP.x - 5.0f, markP.y - 5.0f, 10.0f, 10.0f);
        g.setColour(Colour(0xffe8f6ff));
        g.fillEllipse(markP.x - 2.5f, markP.y - 2.5f, 5.0f, 5.0f);
    }
    g.setFont(font(Face::mono, 14.0f));
    g.setColour(col::oled);
    g.drawFittedText(proc.patchName(), Rectangle<int>((int)r.getX() + 4, (int)r.getBottom() - 24, (int)r.getWidth() - 8, 18), Justification::centred, 1, 0.7f);
}

void Panel::paintDisplay(juce::Graphics &g)
{
    using namespace juce;
    auto r = R_DISP;
    g.setFont(font(Face::mono, 12.5f));
    g.setColour(col::oledDim);
    juce::String head = moduleName(module);
    if (module == M_MACRO && macroSel >= 0)
        head += " - " + juce::String(MACRO_NAME[juce::jlimit(0, NMACRONAME - 1, (int)proc.value(P_MC_NAME1 + macroSel))]) + " " + juce::String(macroSel + 1);
    int np = pages();
    g.drawText(head, Rectangle<float>(r.getX() + 6, r.getY() + 2, 280, 14), Justification::centredLeft);
    if (np > 1)
        g.drawText("PAGE " + juce::String(juce::jmin(page, np - 1) + 1) + "/" + juce::String(np), Rectangle<float>(r.getRight() - 120, r.getY() + 2, 114, 14), Justification::centredRight);
    if (module == M_HOME) {
        g.drawText(juce::String(proc.voicesNow.load()) + " VOICES  " + juce::String(proc.bpmNow.load(), 1) + " BPM",
                   Rectangle<float>(r.getRight() - 200, r.getY() + 2, 194, 14), Justification::centredRight);
    }
    auto es = entries();
    for (int i = 0; i < 8; i++) {
        const Entry &e = es[(size_t)i];
        auto c = Rectangle<float>(r.getX() + 4 + (float)(i % 4) * dispW(), r.getY() + dispY(i / 4) + (original() || i < 4 ? 0.0f : 20.0f), dispW() - 4, 62);
        if (!e.valid() || !e.text)
            continue;
        bool sel = i == touched;
        auto box = c.reduced(4, 3);
        if (sel) {
            g.setColour(Colour(0xff3b3d42));
            g.fillRoundedRectangle(box, 3.0f);
        }
        g.setFont(font(Face::mono, 14.0f));
        g.setColour(col::oled);
        if (e.text2) {
            g.setColour(e.editSecond ? col::oledDim : col::oled);
            g.drawFittedText(e.text(), box.withHeight(18).translated(0, 10).toNearestInt(), Justification::centred, 1, 0.6f);
            g.setColour(e.editSecond ? col::oled : col::oledDim);
            g.setFont(font(Face::mono, 12.5f));
            g.drawFittedText(e.text2(), box.withTrimmedTop(30).toNearestInt(), Justification::centred, 2, 0.6f);
            g.setColour(col::oledDim);
            g.setFont(font(Face::mono, 11.5f));
            g.drawText(e.label, box.withHeight(12).translated(0, -3), Justification::centred);
            continue;
        }
        g.drawFittedText(e.label, box.withHeight(22).translated(0, 4).toNearestInt(), Justification::centred, 1, 0.6f);
        g.setColour(col::oled.withAlpha(0.65f));
        g.drawLine(box.getX() + 6, box.getY() + 29, box.getRight() - 6, box.getY() + 29, 1.0f);
        g.setFont(font(Face::mono, 16.5f));
        g.setColour(col::oled);
        g.drawFittedText(e.text(), box.withTrimmedTop(30).toNearestInt(), Justification::centred, 1, 0.55f);
    }
}

void Panel::paint(juce::Graphics &g)
{
    using namespace juce;
    if (!orderMoved() && !layoutMode) {
        fixedDensity = 0.0f;
        paintAll(g);
        return;
    }
    /* every region drawn at the window's density (one picture of the panel for all; no new one per region) */
    fixedDensity = g.getInternalContext().getPhysicalPixelScaleFactor();
    {                                                    /* (between the regions: the bare panel) */
        float d = fixedDensity;
        if (plain.isNull() || std::fabs(d - plainScale) > 0.01f) {
            plainScale = d;
            plain = Image(Image::RGB, jmax(1, (int)std::ceil(W * d)), jmax(1, (int)std::ceil(H * d)), false);
            Graphics pg(plain);
            pg.addTransform(AffineTransform::scale(d));
            if (original()) {
                drawBareSteel(pg, Rectangle<float>(0, 0, (float)W, (float)H));
                lampLight(pg);
            } else {
                drawPanel(pg, Rectangle<float>(0, 0, (float)W, (float)H), d);
                drawMetal(pg, Rectangle<float>(0, 0, (float)W, (float)H), d);
            }
        }
        g.drawImage(plain, Rectangle<float>(0, 0, (float)W, (float)H), RectanglePlacement::stretchToFit);
    }
    for (int i = 0; i < NREG; i++) {                     /* (each region at its place and size now) */
        if (i == dragCol || !g.clipRegionIntersects(regNow(i).getSmallestIntegerContainer()))
            continue;
        Graphics::ScopedSaveState s(g);
        g.reduceClipRegion(regNow(i).getSmallestIntegerContainer());
        g.addTransform(regT(i));
        g.reduceClipRegion(regBuilt(i).getSmallestIntegerContainer());
        paintAll(g);
    }
    if (!layoutMode) {
        fixedDensity = 0.0f;
        return;
    }
    /* LAYOUT: the columns marked, each with its size; the one dragged under the mouse */
    g.setColour(Colour(0x99000000));
    g.fillRect(Rectangle<float>(0, 0, (float)W, (float)H).withTrimmedTop(rowH()));
    for (int c = 0; c < 3; c++) {
        auto r = colNow(c);
        g.setColour(col::orangeLit.withAlpha(c == dragCol ? 0.25f : 0.9f));
        g.drawRoundedRectangle(r.reduced(2.0f), 6.0f, 3.0f);
        if (c == dragCol)
            continue;
        auto pill = sizeBtn(c, 0).getUnion(sizeBtn(c, 1)).expanded(6.0f);   /* (- 100% +, on a plate of its own) */
        g.setColour(Colour(0xf0101012));
        g.fillRoundedRectangle(pill, pill.getHeight() * 0.5f);
        g.setColour(col::orangeLit.withAlpha(0.6f));
        g.drawRoundedRectangle(pill, pill.getHeight() * 0.5f, 1.5f);
        for (int k = 0; k < 2; k++) {                    /* (- and +) */
            auto b = sizeBtn(c, k);
            g.setColour(Colour(0xf0101012));
            g.fillEllipse(b);
            g.setColour(col::orangeLit);
            g.drawEllipse(b, 2.0f);
            g.drawLine(b.getCentreX() - 7, b.getCentreY(), b.getCentreX() + 7, b.getCentreY(), 2.6f);
            if (k == 1)
                g.drawLine(b.getCentreX(), b.getCentreY() - 7, b.getCentreX(), b.getCentreY() + 7, 2.6f);
        }
        g.setFont(font(Face::heavy, 15.0f).withExtraKerningFactor(0.1f));
        g.drawText(String(roundToInt(scl[c] * 100.0f)) + "%", pill.withSizeKeepingCentre(60, 20), Justification::centred);
    }
    if (dragCol >= 0) {
        auto r = colNow(dragCol).translated(dragDx, 0.0f);
        Graphics::ScopedSaveState s(g);
        g.reduceClipRegion(r.getSmallestIntegerContainer());
        g.addTransform(regT(dragCol).translated(dragDx, 0.0f));
        g.beginTransparencyLayer(0.85f);
        paintAll(g);
        g.endTransparencyLayer();
    }
    if (dragCol >= 0) {
        auto r = colNow(dragCol).translated(dragDx, 0.0f);
        g.setColour(col::orangeLit);
        g.drawRoundedRectangle(r.reduced(2.0f), 6.0f, 3.0f);
    }
    {
        auto plate = Rectangle<float>(0, 0, 760, 92).withCentre({W * 0.5f, rowH() + 209.0f});
        g.setColour(Colour(0xf0101012));
        g.fillRoundedRectangle(plate, 10.0f);
        g.setColour(col::orangeLit.withAlpha(0.6f));
        g.drawRoundedRectangle(plate, 10.0f, 1.5f);
    }
    g.setColour(col::orangeLit);
    g.setFont(font(Face::heavy, 22.0f).withExtraKerningFactor(0.14f));
    g.drawText("DRAG A SECTION ONTO ANOTHER TO SWAP THEM", Rectangle<float>(0, rowH() + 177.0f, (float)W, 34), Justification::centred);
    g.setFont(font(Face::label, 15.0f).withExtraKerningFactor(0.14f));
    g.drawText("+ / - OR THE MOUSE WHEEL: A SECTION'S SIZE  -  RESET: THE FIRST LAYOUT  -  LAYOUT AGAIN: DONE",
               Rectangle<float>(0, rowH() + 217.0f, (float)W, 24), Justification::centred);
    fixedDensity = 0.0f;
}

void Panel::relayout()
{
    background = juce::Image();
    zoomCache = {};
    if (onRelayout) onRelayout();
    repaint();
}

void Panel::setLayoutMode(bool on)
{
    layoutMode = on;
    dragCol = -1;
    dragDx = 0.0f;
    if (skinIdx >= 0)
        ctls[(size_t)skinIdx].label = on ? "RESET" : "SKIN";
    repaint();
}

void Panel::paintAll(juce::Graphics &g)
{
    using namespace juce;
    float density = fixedDensity > 0.0f ? fixedDensity : g.getInternalContext().getPhysicalPixelScaleFactor();
    /* the whole panel's picture at the window's size (zoomed: at the size without the zoom, the shown section gets a
     * sharp picture of its own below; the whole panel at the zoom's size would be hundreds of megabytes) */
    float full = zoomR.isEmpty() ? density : density / zoomRel;
    if (background.isNull() || (!moving && std::fabs(full - bgScale) > 0.01f)) {
        bgScale = full;
        background = Image(Image::RGB, jmax(1, (int)std::ceil(W * full)), jmax(1, (int)std::ceil(H * full)), false);
        Graphics bg(background);
        bg.addTransform(AffineTransform::scale(full));
        paintBackground(bg, full);
    }
    g.setOpacity(1.0f);
    g.drawImage(background, Rectangle<float>(0, 0, (float)W, (float)H), RectanglePlacement::stretchToFit);
    auto zoomB = zoomR;                                  /* (the zoomed section where the panel was built) */
    if (orderMoved())
        for (int i = 0; i < NREG; i++)
            if (regNow(i).contains(zoomR.getCentre())) { zoomB = zoomR.transformedBy(regT(i).inverted()); break; }
    if (!zoomR.isEmpty() && !moving && density > bgScale * 1.02f) {
        if (!zoomCache.isValid() || std::fabs(density - zoomScale) > 0.02f) {
            zoomScale = density;
            const float zd = jmin(density, 8.0f);
            zoomCache = Image(Image::RGB, jmax(1, (int)std::ceil(zoomR.getWidth() * zd)), jmax(1, (int)std::ceil(zoomR.getHeight() * zd)), false);
            Graphics zg(zoomCache);
            zg.addTransform(AffineTransform::translation(-zoomB.getX(), -zoomB.getY()).scaled(zd));
            paintBackground(zg, zd);
        }
        g.drawImage(zoomCache, zoomB, RectanglePlacement::stretchToFit);
    }
    auto es = entries();
    for (const auto &c : ctls) {
        if (!g.clipRegionIntersects(c.r.expanded(26.0f).getSmallestIntegerContainer()))
            continue;
        switch (c.kind) {
        case Ctl::KNOB: {
            drawKnobBody(g, c.r);
            const int p = c.par ? c.par() : -1;
            const float at = c.getN ? c.getN() : 0.0f;
            /* (VOICE SPREAD and MASTER VOLUME are no patch values: lit when off their own default) */
            drawKnobPointer(g, c.r, at, p >= 0 ? std::fabs(at - moddot::initNorm(p)) > 0.002f : c.hp && std::fabs(at - c.hp->getDefaultValue()) > 0.002f);
            if (c.label.isNotEmpty() && c.r.getWidth() > 70.0f) {
            }
            break;
        }
        case Ctl::MKNOB: {
            const Entry &e = es[(size_t)c.index];
            bool ok = (bool)e.getN;
            float pos = ok ? e.getN() : 0.0f;
            drawLedRing(g, c.r.getCentre(), c.r.getWidth() * 0.5f + 12.0f, pos, e.bip, ok);
            drawKnobBody(g, c.r);
            drawKnobPointer(g, c.r, pos, ok && e.param >= 0 && std::fabs(pos - moddot::initNorm(e.param)) > 0.002f);
            break;
        }
        case Ctl::ENCODER: {
            auto ctr = c.r.getCentre();
            float R = c.r.getWidth() * 0.5f + 8.0f;
            if (original()) {                            /* (a light guide let into the steel, ice blue) */
                drawKnobBody(g, c.r);
                g.setColour(Colour(0xff08090a));
                g.drawEllipse(ctr.x - R, ctr.y - R, R * 2, R * 2, 5.0f);
                for (int i = 4; i > 0; i--) {
                    g.setColour(col::blueLit.withAlpha(0.07f));
                    g.drawEllipse(ctr.x - R, ctr.y - R, R * 2, R * 2, 2.5f + (float)i * 2.6f);
                }
                g.setColour(Colour(0xff6fb4f4));
                g.drawEllipse(ctr.x - R, ctr.y - R, R * 2, R * 2, 2.8f);
                g.setColour(Colour(0xffe2f1ff));
                g.drawEllipse(ctr.x - R, ctr.y - R, R * 2, R * 2, 1.0f);
                break;
            }
            g.setGradientFill(ColourGradient(col::blueLit.withAlpha(0.55f), ctr.x, ctr.y, col::blueLit.withAlpha(0.0f), ctr.x + R + 14, ctr.y, true));
            g.fillEllipse(ctr.x - R - 14, ctr.y - R - 14, (R + 14) * 2, (R + 14) * 2);
            g.setColour(col::orangeLit);
            g.drawEllipse(ctr.x - R, ctr.y - R, R * 2, R * 2, 3.0f);
            drawKnobBody(g, c.r);
            break;
        }
        case Ctl::BUTTON: {
            if (!original() && R_SCR.contains(c.r.getCentre()))
                break;                                   /* (the screen's entries: drawn below) */
            bool down = pressed && active >= 0 && &ctls[(size_t)active] == &c;
            bool on = c.on ? c.on() : false;
            drawButton(g, c.r, c.label, on, down, c.lit, c.textSize, c.lit != Lit::orange);
            break;
        }
        default: break;
        }
    }
    paintDisplay(g);
    paintModScreen(g);
    paintMainDisplay(g);
    /* the displays' glass: a faint reflection of the light */
    if (original()) {
        drawGlassOver(g, R_DISP.expanded(4.0f));
        drawGlassOver(g, R_SMALL.expanded(4.0f));
        g.setFont(font(Face::mono, 13.5f));              /* (the arpeggiator's value windows) */
        for (int i = 0; i < 8; i++) {
            const auto w = og::window(i);
            if (!g.clipRegionIntersects(w.getSmallestIntegerContainer())) continue;
            char t[48];
            paramText(og::ARPP[i], proc.value(og::ARPP[i]), t, sizeof t);
            g.setColour(col::oled);
            g.drawFittedText(t, w.reduced(5.0f, 2.0f).toNearestInt(), Justification::centred, 1, 0.75f);
            drawGlassOver(g, w);
        }
    } else for (auto rr : {R_DISP.expanded(4.0f), R_SMALL.expanded(4.0f)}) {
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.07f), rr.getX(), rr.getY(), Colours::transparentWhite,
                                         rr.getX() + rr.getWidth() * 0.45f, rr.getY() + rr.getHeight() * 0.6f, false));
        g.fillRoundedRectangle(rr, 5.0f);
    }
    /* the voices' LEDs, the arp's step */
    int nv = proc.apvts.getRawParameterValue("voices")->load() > 0.5f ? 16 : 8;
    for (int v = 0; v < 16; v++) {
        drawLed(g, voiceLed(v), 3.2f, v < nv ? proc.voiceLevel[v].load() * 3.0f : 0.0f, v < nv ? col::blueLit : col::dim);
    }
    int st = proc.arpStep.load();
    for (int i = 0; i < 16; i++)
        drawLed(g, stepLed(i), 3.2f, st >= 0 && st % 16 == i ? 1.0f : 0.0f, col::orangeLit);
}

/* =========================================================================== editor === */
/* the zoom's veil: the panel around the shown section darkened; a click there, on the X or ESC shows the whole panel
 * again (as does a second click on the section's name); the section itself plays as ever */
} // namespace classic
