/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HYDRATE) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "VoiceLimit.h"
#include "SwtdMidiLearn.h"
#include "SwtdPresets.h"
#include "ShapePreview.h"
#include "PatchFolderIO.h"
#include "WindowSize.h"
#include "Fx.h"
#include "Waves.h"
#include "Wheel.h"
#include "ui/Lcd.h"
#include <map>

using namespace hyui;
using namespace hy;
using Panel = HydratePanel;

namespace
{
/* the panel's places (W x H = 1524 x 1060): the name and PATCH and SETUP along the top; MODULES, CONTROL (the display
 * with its eight encoders in one row) and ARP in the middle; FILTER and MACROS below */
const juce::Rectangle<float> R_FDISP(32, 760, 524, 34), R_MAIN(316, 16, 556, 184), R_SETUP(884, 16, 624, 184), R_MS(16, 212, 300, 488),
    R_MC(328, 212, 800, 488), R_ARP(1140, 212, 368, 488), R_FC(16, 712, 640, 332), R_MACRO(668, 712, 840, 332),
    R_DISP(348, 252, 664, 226), R_SMALL(334, 58, 270, 128);
const float ARPX[4] = {1192, 1278, 1364, 1450};
constexpr float ARPY1 = 304, ARPY2 = 434, ARPK = 58;
constexpr float MCW = 83;                       /* CONTROL: a field's (and its encoder's) width */
inline float mcX(int i) { return R_DISP.getX() + MCW * 0.5f + MCW * (float)i; }
constexpr float MCY = 572, MCK = 50;            /* the encoders' row, their size */
const float FCX[5] = {72, 182, 292, 402, 512};
constexpr float FCY = 880, FCS = 84;            /* the filter knobs' row and size */
inline float macX(int m) { return R_MACRO.getX() + 52.5f + 105.0f * (float)m; }
constexpr float MACY = 886, MACK = 74;
/* MODULES: the modules in groups, four (or five) to a row */
struct MsPlace {
    int module;
    int row, col, cols;
    const char *text;
};
const MsPlace MSP[] = {
    {Panel::M_OSC1, 0, 0, 4, "OSC\n1"},       {Panel::M_OSC2, 0, 1, 4, "OSC\n2"},       {Panel::M_OSC3, 0, 2, 4, "OSC\n3"},
    {Panel::M_RING, 0, 3, 4, "RING\nNOISE"},  {Panel::M_MUT1, 1, 0, 4, "MUTANT\n1"},    {Panel::M_MUT2, 1, 1, 4, "MUTANT\n2"},
    {Panel::M_MUT3, 1, 2, 4, "MUTANT\n3"},    {Panel::M_MUT4, 1, 3, 4, "MUTANT\n4"},    {Panel::M_MIXER, 2, 0, 4, "MIXER"},
    {Panel::M_F1, 2, 1, 4, "FILTER\n1"},      {Panel::M_F2, 2, 2, 4, "FILTER\n2"},      {Panel::M_AMP, 2, 3, 4, "AMP"},
    {Panel::M_ENV1, 3, 0, 5, "ENV\n1"},       {Panel::M_ENV1 + 1, 3, 1, 5, "ENV\n2"},   {Panel::M_ENV1 + 2, 3, 2, 5, "ENV\n3"},
    {Panel::M_ENV1 + 3, 3, 3, 5, "ENV\n4"},   {Panel::M_ENV1 + 4, 3, 4, 5, "ENV\n5"},   {Panel::M_LFO1, 4, 0, 5, "LFO\n1"},
    {Panel::M_LFO1 + 1, 4, 1, 5, "LFO\n2"},   {Panel::M_LFO1 + 2, 4, 2, 5, "LFO\n3"},   {Panel::M_LFO1 + 3, 4, 3, 5, "LFO\n4"},
    {Panel::M_LFO1 + 4, 4, 4, 5, "LFO\n5"},   {Panel::M_PREFX, 5, 0, 4, "PRE-FX"},      {Panel::M_DELAY, 5, 1, 4, "DELAY"},
    {Panel::M_REVERB, 5, 2, 4, "REVERB"},     {Panel::M_POSTFX, 5, 3, 4, "POST-FX"}};
/* the rows' tops (the second row of the sources right under the first); their groups' legends above */
const float MSROW[6] = {272, 314, 392, 470, 548, 626};
const char *const MSGROUP[5] = {"SOURCES", "MIX - FILTERS - AMP", "ENVELOPES", "LFOS", "EFFECTS"};
const float MSGROUPY[5] = {252, 372, 450, 528, 606};
juce::Rectangle<float> msRect(const MsPlace &m)
{
    const float x0 = R_MS.getX() + 16, w = R_MS.getWidth() - 32, gap = m.cols == 5 ? 5.0f : 7.0f;
    const float bw = (w - gap * (float)(m.cols - 1)) / (float)m.cols;
    return {x0 + (bw + gap) * (float)m.col, MSROW[m.row], bw, 36};
}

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
    ctls.reserve(180);
    auto *P = &proc;
    auto apv = [P](const char *id) { return P->apvts.getParameter(id); };
    auto setAp = [](juce::RangedAudioParameter *q, float n) {
        swtd::gestureBegin(q);
        q->setValueNotifyingHost(n);
        swtd::gestureEnd(q);
    };
    auto hostKnob = [this](juce::RangedAudioParameter *q, float cx, float cy, float size, const char *label, float def) {
        Ctl &c = knob(-1, cx, cy, size, label);
        c.hp = q;
        c.getN = [q] { return q->getValue(); };
        c.setN = [q](float n) { q->setValueNotifyingHost(juce::jlimit(0.0f, 1.0f, n)); };
        c.begin = [q] { swtd::gestureBegin(q); };
        c.end = [q] { swtd::gestureEnd(q); };
        c.defN = def;
    };

    /* SETUP: voices, quality, sync, panic, the low split; VOICE SPREAD and MASTER VOLUME */
    auto *voices = apv("voices"), *quality = apv("quality"), *hostSync = apv("host_sync");
    const float SY1 = 70, SY2 = 110, SBW = 88, SBH = 32;
    button({902, SY1, SBW, SBH}, "8 VOICES", [=] { setAp(voices, 0.0f); }, [voices] { return voices->getValue() < 0.5f; }, Lit::white, 11.5f).hp = voices;
    button({902, SY2, SBW, SBH}, "16 VOICES", [=] { setAp(voices, 1.0f); }, [voices] { return voices->getValue() >= 0.5f; }, Lit::white, 11.5f).hp = voices;
    button({1004, SY1, SBW, SBH}, "ECO", [=] { setAp(quality, 0.0f); }, [quality] { return quality->getValue() < 0.5f; }, Lit::white, 11.5f).hp = quality;
    button({1004, SY2, SBW, SBH}, "HIGH", [=] { setAp(quality, 1.0f); }, [quality] { return quality->getValue() >= 0.5f; }, Lit::white, 11.5f).hp = quality;
    button({1106, SY1, SBW, SBH}, "HOST SYNC", [=] { setAp(hostSync, hostSync->getValue() > 0.5f ? 0.0f : 1.0f); },
           [hostSync] { return hostSync->getValue() > 0.5f; }, Lit::blue, 11.0f).hp = hostSync;
    button({1106, SY2, SBW, SBH}, "PANIC", [P] { P->panicNow(); }, [] { return false; }, Lit::orange, 11.5f);
    /* the look: LIQUID - METAL - Y2K, for every instance */
    button({228, 150, 76, 28}, "SKIN", [this] {
        int k = ((int)skin + 1) % NSKIN;
        setSkin((Skin)k);
        winsize::rememberSkin("HYDRATE", k);
        background = juce::Image();
        zoomCache = juce::Image();
        repaint();
        if (onSkin) onSkin();
    }, [] { return false; }, Lit::white, 11.5f);
    {
        auto *ls = apv("low_split");
        button({1208, SY1, 100, SBH}, "LOW SPLIT", [=] {
            bool on = ls->getValue() < 0.5f;
            setAp(ls, on ? 1.0f : 0.0f);
            P->splitLearn.store(on);              /* on: the next key you play is the split */
        }, [ls, P] {
            if (P->splitLearn.load())             /* blinking while it waits for the key */
                return (juce::Time::getMillisecondCounter() / 300) % 2 == 0;
            return ls->getValue() > 0.5f;
        }, Lit::blue, 11.5f).hp = ls;
    }
    hostKnob(apv("spread"), 1370, 98, 60, "VOICE SPREAD", 0.0f);
    hostKnob(apv("volume"), 1458, 98, 60, "MASTER VOLUME", 0.7f);

    /* PATCH: the display, the patch encoder, the patch keys */
    {
        Ctl c;
        c.kind = Ctl::ENCODER;
        c.r = {668 - 42, 116 - 42, 84, 84};
        ctls.push_back(c);
    }
    const float PX1 = 738, PX2 = 804, PBW = 58, PBH = 32;
    button({PX1, 58, PBW, PBH}, juce::String::fromUTF8("\xe2\x97\x80"), [this] { stepProgram(-1); }, [] { return false; }, Lit::white, 13.0f);
    button({PX2, 58, PBW, PBH}, juce::String::fromUTF8("\xe2\x96\xb6"), [this] { stepProgram(1); }, [] { return false; }, Lit::white, 13.0f);
    button({PX1, 100, PBW, PBH}, "BROWSE", [this, PX1] {
        auto r = getScreenBounds();
        programMenu(r.withSize(10, 10).translated((int)(PX1 * getTransform().mat00), (int)(134 * getTransform().mat00)));
    }, [] { return false; }, Lit::orange, 10.5f);
    button({PX2, 100, PBW, PBH}, "SAVE", [this] { saveDialog(); }, [] { return false; }, Lit::orange, 10.5f);
    button({PX1, 142, PBW, PBH}, "INIT", [this, PX1, PBW] {
        auto sc = getTransform().mat00;
        auto o = getScreenBounds().getTopLeft();
        initMenu({o.x + (int)(PX1 * sc), o.y + (int)(176 * sc), (int)(PBW * sc), 2}, false);
    }, [] { return false; }, Lit::white, 10.5f);
    button({PX2, 142, PBW, PBH}, "RANDOM", [this] {
        /* one press, one new sound; with SHIFT on a module page: only that module */
        if (juce::ModifierKeys::currentModifiers.isShiftDown() && module != M_HOME && module != M_MACRO && module != M_MOD) {
            randomModule();
            return;
        }
        proc.loadPatch(randomPatch(juce::Random::getSystemRandom().nextInt()));
        repaint();
    }, [] { return false; }, Lit::white, 10.5f);

    /* MODULES: every module's pages a press away */
    for (const auto &m : MSP) {
        int mod = m.module;
        button(msRect(m), m.text, [this, mod] { open((Module)mod); }, [this, mod] { return module == mod; }, Lit::orange, 11.0f);
    }

    /* CONTROL: the display's eight fields, a key and an encoder under each; the page keys beside */
    for (int i = 0; i < 8; i++) {
        float cx = mcX(i);
        Ctl cell;
        cell.kind = Ctl::CELL;
        cell.index = i;
        cell.r = {R_DISP.getX() + MCW * (float)i, R_DISP.getY() + 24.0f, MCW, R_DISP.getHeight() - 28.0f};
        ctls.push_back(cell);
        Ctl b;
        b.kind = Ctl::BUTTON;
        b.index = i;
        b.r = {cx - 28, 494, 56, 22};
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
        Ctl c;
        c.kind = Ctl::MKNOB;
        c.index = i;
        c.r = {cx - MCK / 2, MCY - MCK / 2, MCK, MCK};
        c.ring = true;
        ctls.push_back(c);
    }
    const float RX = 1030, RW = 82;
    button({RX, 254, RW, 36}, "HOME", [this] { open(M_HOME); }, [this] { return module == M_HOME; }, Lit::white, 13.0f);
    button({RX, 298, RW, 30}, "EXIT", [this] {
        if (module == M_MACRO && macroSel >= 0)
            macroSel = -1, page = 0;
        else if (page > 0)
            page = 0;
        else
            module = M_HOME;
        repaint();
    }, [] { return false; }, Lit::white, 11.0f);
    button({RX, 340, RW / 2 - 3, 32}, juce::String::fromUTF8("\xe2\x96\xb2"), [this] {
        page = (page + pages() - 1) % pages();
        repaint();
    }, [] { return false; }, Lit::white, 13.0f);
    button({RX + RW / 2 + 3, 340, RW / 2 - 3, 32}, juce::String::fromUTF8("\xe2\x96\xbc"), [this] {
        page = (page + 1) % pages();
        repaint();
    }, [] { return false; }, Lit::white, 13.0f);
    button({RX, 404, RW, 30}, "VOICE", [this] { open(M_VOICE); }, [this] { return module == M_VOICE; }, Lit::orange, 11.0f);
    button({RX, 442, RW, 38}, "MACRO\nASSIGN", [this] {
        macroSel = -1;
        open(M_MACRO);
    }, [this] { return module == M_MACRO; }, Lit::orange, 10.5f);
    button({RX, 488, RW, 38}, "MOD\nMATRIX", [this] { open(M_MOD); }, [this] { return module == M_MOD; }, Lit::orange, 10.5f);
    /* PHONE: the phone remote's QR code (lit while the remote is on) */
    button({RX, 560, RW, 30}, "PHONE", [this, RX, RW] { proc.remote.showPanel(*this, juce::Rectangle<float>(RX, 560, RW, 30).toNearestInt()); },
           [this] { return proc.remote.isEnabled(); }, Lit::blue, 10.5f);

    /* ARP */
    knob(P_AR_TEMPO, ARPX[0], ARPY1, ARPK, "TEMPO");
    knob(P_AR_RATCHET, ARPX[1], ARPY1, ARPK, "RATCHET");
    knob(P_AR_CHANCE, ARPX[2], ARPY1, ARPK, "CHANCE");
    knob(P_AR_GATE, ARPX[3], ARPY1, ARPK, "GATE");
    knob(P_AR_MODE, ARPX[0], ARPY2, ARPK, "MODE");
    knob(P_AR_OCT, ARPX[1], ARPY2, ARPK, "OCTAVE");
    knob(P_AR_DIV, ARPX[2], ARPY2, ARPK, "DIVISION");
    knob(P_AR_SWING, ARPX[3], ARPY2, ARPK, "SWING");
    auto tog = [P](int p) { return [P, p] { P->setValue(p, P->value(p) > 0.5f ? 0.0f : 1.0f); }; };
    auto isOn = [P](int p) { return [P, p] { return P->value(p) > 0.5f; }; };
    const float ABY = 552;
    button({ARPX[0] - 34, ABY, 68, 32}, "ON", tog(P_AR_ON), isOn(P_AR_ON), Lit::blue, 12.0f).hp = P->param(P_AR_ON);
    button({ARPX[0] - 26, ABY + 40, 52, 22}, "EDIT", [this] { open(M_ARP); }, [this] { return module == M_ARP; }, Lit::orange, 10.0f);
    button({ARPX[1] - 34, ABY, 68, 32}, "LATCH", tog(P_AR_LATCH), isOn(P_AR_LATCH), Lit::blue, 11.5f).hp = P->param(P_AR_LATCH);
    button({ARPX[2] - 34, ABY, 68, 32}, "TRIPLET", [P] {
        static const int STRAIGHT[] = {0, 1, 1, 3, 3, 5, 5, 7, 7, 9, 9, 11}, TRIP[] = {2, 2, 2, 4, 4, 6, 6, 8, 8, 10, 10, 10};
        int d = juce::jlimit(0, NARPDIV - 1, (int)P->value(P_AR_DIV));
        bool trip = d == 2 || d == 4 || d == 6 || d == 8 || d == 10;
        P->setValue(P_AR_DIV, (float)(trip ? STRAIGHT[d] : TRIP[d]));
    }, [P] { int d = (int)P->value(P_AR_DIV); return d == 2 || d == 4 || d == 6 || d == 8 || d == 10; }, Lit::blue, 11.0f).hp = P->param(P_AR_DIV);
    button({ARPX[3] - 34, ABY, 68, 32}, "TAP\nTEMPO", [this, P] {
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
    }, [P] { return P->beatNow.load(); }, Lit::blue, 10.5f);

    /* FILTER: the five knobs on filter 1 or filter 2 */
    for (int k = 0; k < 5; k++) {
        static const char *const L[5] = {"CUTOFF", "RESONANCE", "DRIVE / MORPH", "ENV 1", "LFO 1"};
        Ctl &c = knob(-1, FCX[k], FCY, FCS, L[k]);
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
    button({572, 818, 68, 46}, "FILTER\n1", [this] { filterSel = 0; repaint(); }, [this] { return filterSel == 0; }, Lit::blue, 11.5f);
    button({572, 876, 68, 46}, "FILTER\n2", [this] { filterSel = 1; repaint(); }, [this] { return filterSel == 1; }, Lit::blue, 11.5f);

    /* MACROS: the patch's eight macros, each with its button */
    for (int m = 0; m < NMACRO; m++) {
        knob(P_MC_VAL1 + m, macX(m), MACY, MACK, "");
        int bp = P_MC_BTN1 + m;
        button({macX(m) - 30, 950, 60, 26}, juce::String(m + 1), tog(bp), isOn(bp), Lit::orange, 11.5f).hp = P->param(bp);
    }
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
    if (proc.patchName().length() > 17)                          /* (a long name scrolls) */
        live += (double)(juce::Time::getMillisecondCounter() / 260u);
    if (!steelSkin() && (proc.voicesNow.load() > 0 || waterLevel > 0.01f))   /* (the water moves while it plays) */
        live += juce::Time::getMillisecondCounterHiRes();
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
        repaint(c.r.expanded(24.0f).getSmallestIntegerContainer());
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
        repaint(R_SMALL.expanded(6.0f).getSmallestIntegerContainer());
    }
}

void Panel::repaintLive()
{
    static const juce::Rectangle<float> L[] = {
        R_DISP.expanded(6.0f), R_SMALL.expanded(6.0f), R_MAIN.expanded(6.0f), R_FDISP.expanded(6.0f),
        {1206.0f, 110.0f, 104.0f, 40.0f},
        {R_ARP.getX() + 18.0f, 642.0f, 350.0f, 24.0f}};
    for (auto &r : L)
        repaint(r.getSmallestIntegerContainer());
    if (!steelSkin())                                    /* (the water moves along the bottom) */
        repaint(0, H - 360, W, 360);
}

int Panel::ctlAt(juce::Point<float> p) const
{
    for (int i = (int)ctls.size() - 1; i >= 0; i--) {
        const Ctl &c = ctls[(size_t)i];
        auto r = c.kind == Ctl::KNOB || c.kind == Ctl::MKNOB || c.kind == Ctl::ENCODER ? c.r.expanded(6.0f) : c.r;
        if (r.contains(p))
            return i;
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
    if (i < 0)
        return f;
    const Ctl &c = ctls[(size_t)i];
    f.param = hostParamFor(c);
    /* the name: its section and its label ("FILTER ENV 1", "MODULES ENV 1"), so the manual's line is the right one */
    static const char *const secName[] = {"SETUP", "PATCH", "CONTROL", "ARP", "FILTER", "MODULES", "MACROS"};
    juce::String sec;
    for (int s = 0; s < sectionCount(); ++s)
        if (sectionArea(s).contains(c.r.getCentre())) sec = secName[s];
    juce::String label = c.label.replaceCharacters("\n", " ").trim();
    if (c.kind == Ctl::ENCODER) label = "SELECT";
    else if (label == juce::String::fromUTF8("\xe2\x97\x80")) label = "PREV";
    else if (label == juce::String::fromUTF8("\xe2\x96\xb6")) label = "NEXT";
    else if (label == juce::String::fromUTF8("\xe2\x96\xb2")) label = "PAGE UP";
    else if (label == juce::String::fromUTF8("\xe2\x96\xbc")) label = "PAGE DOWN";
    if (sec == "FILTER" && label.startsWith("FILTER ")) { f.label = label + " BUTTON"; return f; }
    if (sec == "CONTROL" && (label.isEmpty() || label.containsOnly("0123456789")))
        label = juce::String(c.kind == Ctl::MKNOB ? "KNOB " : c.kind == Ctl::CELL ? "FIELD " : "BUTTON ") + juce::String(c.index >= 0 ? c.index + 1 : label.getIntValue());
    else if (sec == "MACROS") {
        int m = juce::jlimit(0, 7, (int)std::lround((c.r.getCentreX() - macX(0)) / (macX(1) - macX(0))));
        label = juce::String(c.kind == Ctl::BUTTON ? "BUTTON " : "KNOB ") + juce::String(m + 1);
    }
    if (label.isNotEmpty())
        f.label = sec.isNotEmpty() ? sec + " " + label : label;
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
            swtd::MidiLearn::showMenuFor(*this, prm);   /* MIDI Learn / Forget MIDI, then the host's menu */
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
            auto r = getScreenBounds().getTopLeft() + juce::Point<int>((int)(c.r.getX() * sc), (int)(c.r.getBottom() * sc));
            const auto at = juce::Rectangle<int>(r.x, r.y, (int)(c.r.getWidth() * sc), 2);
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
static const juce::Rectangle<float> &secArea(int i)
{
    static const juce::Rectangle<float> A[] = {R_SETUP, R_MAIN, R_MC, R_ARP, R_FC, R_MS, R_MACRO};
    return A[juce::jlimit(0, 6, i)];
}
int Panel::sectionCount() { return 7; }
juce::Rectangle<float> Panel::sectionArea(int i) { return secArea(i); }
juce::Rectangle<float> Panel::sectionTab(int i) { return secArea(i).withHeight(30.0f).reduced(5.0f, 5.0f); }
int Panel::tabAt(juce::Point<float> p) const
{
    for (int i = 0; i < sectionCount(); i++)
        if (sectionTab(i).expanded(2.0f).contains(p))
            return i;
    return -1;
}
void Panel::mouseMove(const juce::MouseEvent &ev)
{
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
        if (c.kind == Ctl::MKNOB && c.index == index) return c.r.getCentre();
    return {};
}

void Panel::mouseWheelMove(const juce::MouseEvent &ev, const juce::MouseWheelDetails &w)
{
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
    /* the user's patches, every subfolder of the patch folder its own category */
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
    {   /* VCM: each voice its own small, fixed character, as on an instrument built from voice cards */
        juce::PopupMenu vm;
        const float vcur = proc.apvts.getRawParameterValue("vcm")->load();
        for (int k = 0; k <= 4; k++)
            vm.addItem(900100 + k, k == 0 ? juce::String("OFF") : juce::String(k * 25) + " %", true, std::abs(vcur - (float)(k * 25)) < 12.5f);
        m.addSubMenu("VCM (each voice its own character)", vm);
    }
    m.showMenuAsync(menuOptions(screen), [this, screen, here = juce::Component::SafePointer<juce::Component>(this)](int r) {
        if (r == 0 || here == nullptr) return;   /* (nothing chosen, or the window was closed under the open menu: this is gone) */
        if (r >= 900100 && r <= 900104) {
            if (auto *vp = proc.apvts.getParameter("vcm")) vp->setValueNotifyingHost(vp->convertTo0to1((float)((r - 900100) * 25)));
            return;
        }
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
    /* the name: a drop, the word, what it is, the maker */
    {
        Path drop;
        float x = 30, y = 30, s = 1.25f;
        drop.startNewSubPath(x + 22 * s, y);
        drop.cubicTo(x + 34 * s, y + 18 * s, x + 44 * s, y + 30 * s, x + 44 * s, y + 42 * s);
        drop.cubicTo(x + 44 * s, y + 56 * s, x + 34 * s, y + 64 * s, x + 22 * s, y + 64 * s);
        drop.cubicTo(x + 10 * s, y + 64 * s, x, y + 56 * s, x, y + 42 * s);
        drop.cubicTo(x, y + 30 * s, x + 10 * s, y + 18 * s, x + 22 * s, y);
        drop.closeSubPath();
        g.setColour(Colours::black.withAlpha(0.35f));
        g.fillPath(drop, AffineTransform::translation(1.5f, 2.5f));
        const bool metal = steelSkin(), y2k = skin == Skin::y2k, acid = skin == Skin::acid;
        const Colour glowC = y2k ? Colour(0xffff2fd0) : Colour(0xff28d8ff);
        g.setGradientFill(ColourGradient(acid ? Colour(0xffe8ffb0) : metal ? Colour(0xfff4f6f8) : y2k ? Colour(0xffffd0f6) : Colour(0xffc8fbff), x + 12, y + 30,
                                         acid ? Colour(0xff5a8a00) : metal ? Colour(0xff6a7078) : y2k ? Colour(0xff8a1ab0) : Colour(0xff0a6f9a), x + 50, y + 80, false));
        g.fillPath(drop);
        g.setColour(Colours::white.withAlpha(0.55f));                 /* the drop's glint */
        g.fillEllipse(x + 14, y + 44, 9, 15);
        g.setColour(Colours::white.withAlpha(0.25f));
        g.strokePath(drop, PathStrokeType(1.0f));
        /* the name in liquid chrome, leaning forward, dripping */
        {
            Graphics::ScopedSaveState ss(g);
            if (!metal)
                g.addTransform(AffineTransform::shear(-0.2f, 0.0f).translated(0.2f * 60.0f, 0.0f));
            g.setFont(font(Face::heavy, 44.0f).withExtraKerningFactor(0.08f));
            GlyphArrangement ga;
            ga.addLineOfText(g.getCurrentFont(), "DURST", 97.0f, 76.0f);
            Path letters;
            ga.createPath(letters);
            /* the drips: drops running down from the letters' feet */
            const float dl[] = {13.0f, 0.0f, 20.0f, 8.0f, 15.0f};
            for (int k = 0; !metal && k < ga.getNumGlyphs() && k < 5; k++) {
                if (dl[k] <= 0.0f) continue;
                auto gb = ga.getGlyph(k).getBounds();
                juce::ignoreUnused(gb);
                float x0 = gb.getX() + gb.getWidth() * (k % 2 ? 0.7f : 0.32f), len = dl[k], w = 3.4f + (float)(k % 3) * 0.9f;
                float by = ga.getGlyph(k).getBaselineY() - 3.0f;
                len *= 0.7f;
                letters.addRoundedRectangle(x0 - w * 0.5f, by, w, len, w * 0.5f);
                letters.addEllipse(x0 - w * 0.8f, by + len - w * 0.4f, w * 1.6f, w * 1.9f);
            }
            if (metal) {                                 /* METAL: plain white print */
                g.setColour(Colours::black.withAlpha(0.6f));
                g.fillPath(letters, AffineTransform::translation(1.5f, 2.0f));
                g.setColour(Colours::white);
                g.fillPath(letters);
            } else {
            g.setColour(glowC.withAlpha(0.35f));
            g.strokePath(letters, PathStrokeType(7.0f, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour(Colour(0xff001a24).withAlpha(0.85f));
            g.fillPath(letters, AffineTransform::translation(2.0f, 3.0f));
            g.strokePath(letters, PathStrokeType(3.0f, PathStrokeType::curved, PathStrokeType::rounded));
            ColourGradient chrome(Colour(0xffffffff), 0, 44, Colour(0xffe8fcff), 0, 100, false);
            chrome.addColour(0.22, Colour(0xffeaf6fa));
            chrome.addColour(0.36, Colour(0xff8fb2c0));
            chrome.addColour(0.40, Colour(0xff02121a));
            chrome.addColour(0.50, Colour(0xff1e6f8e));
            chrome.addColour(0.62, y2k ? Colour(0xffffa8f2) : Colour(0xff9ff0ff));
            g.setGradientFill(chrome);
            g.fillPath(letters);
            g.setColour(Colours::white.withAlpha(0.8f));
            g.strokePath(letters, PathStrokeType(0.8f));
            }
        }
        g.setFont(font(Face::heavy, 13.5f).withExtraKerningFactor(0.2f));
        g.setColour(Colour(0xff001a24).withAlpha(0.6f));
        g.drawText("WAVE MORPHING SYNTH", Rectangle<float>(100, 105, 210, 18), Justification::centredLeft);
        g.setColour(Colours::white);
        g.drawText("WAVE MORPHING SYNTH", Rectangle<float>(99, 104, 210, 18), Justification::centredLeft);
        drawTag(g, Rectangle<float>(36, 150, 138, 28));
    }

    /* SETUP */
    drawWell(g, R_SETUP, "SETUP");
    drawLegend(g, "VOICES", Rectangle<float>(902, 50, 88, 16), 10.5f, Justification::centred, col::dim);
    drawLegend(g, "QUALITY", Rectangle<float>(1004, 50, 88, 16), 10.5f, Justification::centred, col::dim);
    drawLegend(g, "CLOCK", Rectangle<float>(1106, 50, 88, 16), 10.5f, Justification::centred, col::dim);
    drawLegend(g, "SPLIT", Rectangle<float>(1208, 50, 100, 16), 10.5f, Justification::centred, col::dim);
    drawLegend(g, "VOICES PLAYING", Rectangle<float>(1200, 160, 116, 14), 9.5f, Justification::centred, col::dim);
    drawLegend(g, "VOICE\nSPREAD", Rectangle<float>(1325, 134, 90, 34), 11.0f);
    drawLegend(g, "MASTER\nVOLUME", Rectangle<float>(1413, 134, 90, 34), 11.0f);

    /* PATCH */
    drawWell(g, R_MAIN, "PATCH");
    drawLegend(g, "SELECT", Rectangle<float>(624, 178, 88, 14), 10.0f, Justification::centred, col::dim);
    lcd::glass(g, R_SMALL.expanded(4.0f), 5.0f);

    /* MODULES */
    drawWell(g, R_MS, "MODULES");
    for (int k = 0; k < 5; k++)
        drawLegend(g, MSGROUP[k], Rectangle<float>(R_MS.getX() + 16, MSGROUPY[k], R_MS.getWidth() - 32, 14), 9.5f,
                   Justification::centredLeft, col::dim);

    /* CONTROL */
    drawWell(g, R_MC, "CONTROL");
    lcd::glass(g, R_DISP.expanded(4.0f), 7.0f);
    for (int i = 0; i < 8; i++)
        drawLegend(g, String(i + 1), Rectangle<float>(mcX(i) - 12, MCY + MCK / 2 + 16, 24, 16), 11.0f, Justification::centred, col::dim);
    drawLegend(g, "PAGE", Rectangle<float>(1030, 376, 82, 16), 10.0f, Justification::centred, col::dim);
    drawLegend(g, "REMOTE", Rectangle<float>(1030, 540, 82, 16), 10.0f, Justification::centred, col::dim);

    /* ARP */
    drawWell(g, R_ARP, "ARP");
    static const char *const AL1[4] = {"TEMPO", "RATCHET", "CHANCE", "GATE"};
    static const char *const AL2[4] = {"MODE", "OCTAVE", "DIVISION", "SWING"};
    for (int i = 0; i < 4; i++) {
        drawLegend(g, AL1[i], Rectangle<float>(ARPX[i] - 43, ARPY1 + ARPK / 2 + 8, 86, 16), 11.0f);
        drawLegend(g, AL2[i], Rectangle<float>(ARPX[i] - 43, ARPY2 + ARPK / 2 + 8, 86, 16), 11.0f);
    }
    drawLegend(g, "SUSTAIN", Rectangle<float>(ARPX[1] - 40, 594, 80, 16), 9.5f, Justification::centred, col::title.withAlpha(0.8f));
    drawLegend(g, "STEP", Rectangle<float>(R_ARP.getX(), 670, R_ARP.getWidth(), 14), 9.5f, Justification::centred, col::dim);

    /* FILTER */
    drawWell(g, R_FC, "FILTER");
    static const char *const FL[5] = {"CUTOFF", "RESONANCE", "DRIVE / MORPH", "ENV 1", "LFO 1"};
    for (int k = 0; k < 5; k++) {
        drawLegend(g, FL[k], Rectangle<float>(FCX[k] - 54, FCY + FCS / 2 + 12, 108, 18), 12.5f);
        if (k >= 3) {
            drawLegend(g, "-", Rectangle<float>(FCX[k] - FCS / 2 - 10, FCY + FCS / 2 - 14, 14, 16), 15.0f);
            drawLegend(g, "+", Rectangle<float>(FCX[k] + FCS / 2 - 4, FCY + FCS / 2 - 14, 14, 16), 15.0f);
        }
    }

    /* MACROS: a glass name strip over each knob */
    drawWell(g, R_MACRO, "MACROS");
    for (int m = 0; m < NMACRO; m++) {
        g.setColour(col::oledBg);
        g.fillRoundedRectangle(Rectangle<float>(macX(m) - 47, 782, 94, 30), 6.0f);
    }
    drawSurface(g, Rectangle<float>(0, 0, (float)W, (float)H), density);
}

void Panel::paintMainDisplay(juce::Graphics &g)
{
    using namespace juce;
    auto r = R_SMALL;
    lcd::glass(g, r.expanded(4), 5.0f);
    /* the top line: the patch's number and category, or a message, or the split; on the right the rate and voices */
    auto top = r.reduced(6, 4).withHeight(14);
    int prog = proc.getCurrentProgram();
    juce::String right;
    if (proc.splitLearn.load())
        right = "SPLIT: PLAY KEY";
    else if (proc.apvts.getRawParameterValue("low_split")->load() > 0.5f)
        right = "SPLIT " + juce::MidiMessage::getMidiNoteName((int)proc.apvts.getRawParameterValue("split_note")->load(), true, true, 3);
    if (juce::Time::getMillisecondCounter() < flashUntil)
        lcd::text(g, flashText, top, 1.75f, Justification::centredLeft, lcd::lit);
    else {
        lcd::text(g, juce::String(prog + 1).paddedLeft('0', 3) + " " + proc.patchCategory(), top.withWidth(top.getWidth() * 0.5f), 1.75f,
                  Justification::centredLeft, lcd::dimLit);
        if (right.isEmpty())
            right = juce::String((int)std::lround(proc.getSampleRate() / 1000.0)) + "KHZ " +
                    (proc.apvts.getRawParameterValue("voices")->load() > 0.5f ? "16" : "8") + "VOX";
        lcd::text(g, right, top.withTrimmedLeft(top.getWidth() * 0.5f), 1.75f, Justification::centredRight, lcd::lit);
    }
    /* the wave: the oscillator's when an oscillator page is open, else the output's scope */
    auto wv = Rectangle<float>(r.getX() + 6, r.getY() + 24, r.getWidth() - 12, 60);
    std::vector<float> ys;
    bool oscView = module >= M_OSC1 && module <= M_OSC3 &&
                   !(juce::Time::getMillisecondCounter() < scopeUntil && proc.voicesNow.load() > 0);
    /* an ENV or LFO page: the shape its settings make */
    const int envI = module >= M_ENV1 && module < M_ENV1 + 5 ? module - M_ENV1 : -1;
    const int lfoI = module >= M_LFO1 && module < M_LFO1 + 5 ? module - M_LFO1 : -1;
    const bool shapeView = envI >= 0 || lfoI >= 0;
    float markX = -1.0f;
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
            ys.push_back(live ? lw[i & 127] / lpk : (tA ? readTab(tA, x) * (1 - a) : 0.0f) + (tB ? readTab(tB, x) * a : 0.0f));
        }
    } else if (shapeView) {
        auto val = [this](int p) { return proc.value(p); };
        auto nrm = [this](int p) { const ParamDef &d = pdef(p); return d.hi > d.lo ? (proc.value(p) - d.lo) / (d.hi - d.lo) : 0.0f; };
        if (envI >= 0)
            for (float v : shape::envelope(envI, val, nrm)) ys.push_back(v * 2.0f - 1.0f);
        else
            ys = shape::lfo(lfoI, val, nrm);
        /* LIVE: where the newest voice (or a free LFO) is right now */
        markX = mark.shown;
    } else {
        /* the output's spectrum: 19 bands from 50 Hz to 16 kHz (Goertzel over the last 512 samples, Hann window) */
        const int NB = 19;
        double sr = juce::jmax(8000.0, proc.getSampleRate());
        for (int b = 0; b < NB; b++) {
            double f = 50.0 * std::pow(16000.0 / 50.0, (double)b / (double)(NB - 1));
            double w = juce::MathConstants<double>::twoPi * f / sr, cw = 2.0 * std::cos(w), s1 = 0, s2 = 0;
            for (int i = 0; i < 512; i++) {
                double win = 0.5 - 0.5 * std::cos(juce::MathConstants<double>::twoPi * i / 511.0);
                double s0 = proc.scopeCopy(i) * win + cw * s1 - s2;
                s2 = s1; s1 = s0;
            }
            double mag = std::sqrt(juce::jmax(0.0, s1 * s1 + s2 * s2 - cw * s1 * s2)) / 128.0;
            float db = 20.0f * std::log10((float)mag + 1e-6f);
            float lv = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
            specLev[b] = lv > specLev[b] ? lv : juce::jmax(lv, specLev[b] - 0.06f);
            specPeak[b] = specLev[b] > specPeak[b] ? specLev[b] : juce::jmax(0.0f, specPeak[b] - 0.012f);
        }
        lcd::spectrum(g, wv, specLev, specPeak, NB);
    }
    if (oscView || shapeView) {
        lcd::curve(g, wv, 3.0f, [&ys](float x) {
            float f = x * (float)(ys.size() - 1);
            int i = juce::jlimit(0, (int)ys.size() - 1, (int)f);
            return ys[(size_t)i] * 0.9f;
        });
        if (markX >= 0.0f) {
            /* the playhead: a faint column and a bright point on the curve, on the display's own dot grid */
            const float dot = 3.0f;
            int cols = juce::jmax(2, (int)(wv.getWidth() / dot)), rows = juce::jmax(3, (int)(wv.getHeight() / dot));
            /* (between the dots too: on the grid a slow envelope went in steps) */
            const float fx = juce::jlimit(0.0f, 1.0f, markX) * (float)(ys.size() - 1);
            const int i0 = juce::jmin((int)ys.size() - 2, (int)fx);
            const float v = juce::jlimit(-1.0f, 1.0f, (ys[(size_t)i0] + (ys[(size_t)i0 + 1] - ys[(size_t)i0]) * (fx - (float)i0)) * 0.9f);
            const float row = (1.0f - (v + 1.0f) * 0.5f) * (float)(rows - 1);
            const float x = wv.getX() + juce::jlimit(0.0f, 1.0f, markX) * (float)(cols - 1) * dot;
            g.setColour(lcd::lit.withAlpha(0.22f));
            for (int k = 0; k < rows; k++)
                g.fillRect(x, wv.getY() + (float)k * dot, dot * 0.8f, dot * 0.8f);
            g.setColour(lcd::glow.withAlpha(0.45f));
            g.fillEllipse(x - dot * 1.6f, wv.getY() + row * dot - dot * 1.6f, dot * 4.0f, dot * 4.0f);
            g.setColour(lcd::lit);
            g.fillRect(x - dot, wv.getY() + (row - 1.0f) * dot, dot * 2.8f, dot * 2.8f);
        }
    }
    /* the name: scrolls along when it is longer than the display, as a player's title does */
    {
        auto nr = Rectangle<float>(r.getX() + 6, r.getBottom() - 24, r.getWidth() - 12, 20);
        juce::String nm = proc.patchName().toUpperCase();
        int cells = (int)std::floor((nr.getWidth() + 2.4f) / (2.4f * 6.0f) + 0.01f);
        if (nm.length() > cells) {
            juce::String loop = nm + "  ***  ";
            int off = (int)((juce::Time::getMillisecondCounter() / 260u) % (juce::uint32)loop.length());
            juce::String shown = (loop + loop).substring(off, off + cells);
            lcd::text(g, shown, nr, 2.4f, Justification::centredLeft, lcd::lit, 1, 1.0f);
        } else
            lcd::text(g, nm, nr, 2.4f);
    }
}

/* the water in the case: its level rises with what plays, its surface moves while it plays, bubbles come up */
void Panel::paintWater(juce::Graphics &g)
{
    using namespace juce;
    float pk = 0.0f;
    for (int i = 0; i < 512; i += 4) pk = jmax(pk, std::fabs(proc.scopeCopy(i)));
    waterLevel += (jlimit(0.0f, 1.0f, pk * 1.6f) - waterLevel) * (pk * 1.6f > waterLevel ? 0.25f : 0.04f);
    if (steelSkin())
        return;
    const bool y2k = skin == Skin::y2k;
    double t = juce::Time::getMillisecondCounterHiRes() * 0.001;
    float calm = proc.voicesNow.load() > 0 || waterLevel > 0.01f ? 1.0f : 0.25f;
    /* the bubbles' own clock: it runs while the water moves, by the time that really passed (no jumps) */
    float dt = lastWaterT > 0.0 ? (float)jlimit(0.0, 0.1, t - lastWaterT) : 0.0f;
    lastWaterT = t;
    if (calm > 0.5f)
        bubbleT += dt;
    float base = (float)H - 118.0f - waterLevel * 190.0f;
    Path w;
    w.startNewSubPath(0, (float)H);
    for (float x = 0; x <= (float)W + 8; x += 8.0f) {
        float y = base + calm * (5.0f * std::sin(x * 0.012f + (float)t * 1.7f) + 3.0f * std::sin(x * 0.031f - (float)t * 2.3f)
                                 + 1.5f * std::sin(x * 0.07f + (float)t * 3.1f));
        w.lineTo(x, y);
    }
    w.lineTo((float)W + 8, (float)H);
    w.closeSubPath();
    g.setGradientFill(ColourGradient(y2k ? Colour(0x40ff4fd8) : Colour(0x3a40d8ff), 0, base, y2k ? Colour(0x7020043a) : Colour(0x6a00304a), 0, (float)H, false));
    g.fillPath(w);
    /* the surface: a bright wet line and the dark just below it */
    Path surf;
    for (float x = 0; x <= (float)W + 8; x += 8.0f) {
        float y = base + calm * (5.0f * std::sin(x * 0.012f + (float)t * 1.7f) + 3.0f * std::sin(x * 0.031f - (float)t * 2.3f)
                                 + 1.5f * std::sin(x * 0.07f + (float)t * 3.1f));
        if (x == 0) surf.startNewSubPath(x, y); else surf.lineTo(x, y);
    }
    g.setColour(Colour(0x2a001820));
    g.strokePath(surf, PathStrokeType(5.0f), AffineTransform::translation(0, 4.0f));
    g.setColour(Colour(0xccdffcff));
    g.strokePath(surf, PathStrokeType(1.6f));
    /* bubbles rising from the floor */
    /* (each rises its own fixed way at its own speed, wobbling; it fades as it reaches the surface and starts again
     * from the floor - its place depends on its clock alone, never on the moving water level) */
    Random rnd(42);
    const float travel = 330.0f;
    for (int i = 0; i < 26; i++) {
        float x = rnd.nextFloat() * (float)W, sp = 26.0f + rnd.nextFloat() * 40.0f, rad = 1.5f + rnd.nextFloat() * 4.5f, ph = rnd.nextFloat();
        float u = std::fmod(bubbleT * sp / travel + ph, 1.0f);
        float y = (float)H + 8.0f - u * travel;
        x += 5.0f * std::sin(bubbleT * (1.3f + 0.4f * (float)(i % 3)) + (float)i);
        float surf = base + 6.0f;
        if (y < surf) continue;
        float a = jlimit(0.0f, 1.0f, (y - surf) / 30.0f) * jlimit(0.0f, 1.0f, u * 8.0f);
        g.setColour((y2k ? Colour(0xffffd0f6) : Colour(0xffdffcff)).withAlpha(0.5f * a));
        g.drawEllipse(x - rad, y - rad, rad * 2, rad * 2, 0.9f);
        g.setColour(Colours::white.withAlpha(0.8f * a));
        g.fillEllipse(x - rad * 0.5f, y - rad * 0.55f, rad * 0.5f, rad * 0.4f);
    }
}

void Panel::paintDisplay(juce::Graphics &g)
{
    using namespace juce;
    auto r = R_DISP;
    lcd::glass(g, r.expanded(4.0f), 7.0f);
    /* the head line: the module, its page; on HOME the voices and the tempo */
    juce::String head = moduleName(module);
    if (module == M_MACRO && macroSel >= 0)
        head += " - " + juce::String(MACRO_NAME[juce::jlimit(0, NMACRONAME - 1, (int)proc.value(P_MC_NAME1 + macroSel))]) + " " + juce::String(macroSel + 1);
    int np = pages();
    auto headR = Rectangle<float>(r.getX() + 10, r.getY() + 6, r.getWidth() - 20, 16);
    juce::String info;
    if (np > 1)
        info = "PAGE " + juce::String(juce::jmin(page, np - 1) + 1) + "/" + juce::String(np);
    if (module == M_HOME)
        info = juce::String(proc.voicesNow.load()) + " VOICES " + juce::String(proc.bpmNow.load(), 1) + " BPM";
    lcd::text(g, head, headR.withWidth(headR.getWidth() * 0.55f), 2.0f, Justification::centredLeft);
    if (info.isNotEmpty())
        lcd::text(g, info, headR.withTrimmedLeft(headR.getWidth() * 0.55f), 2.0f, Justification::centredRight, lcd::dimLit);
    g.setColour(lcd::dimLit.withAlpha(0.35f));
    g.fillRect(Rectangle<float>(r.getX() + 8, r.getY() + 26, r.getWidth() - 16, 1.5f));
    /* eight fields, one over each key and encoder */
    auto es = entries();
    for (int i = 0; i < 8; i++) {
        auto c = Rectangle<float>(r.getX() + MCW * (float)i, r.getY() + 30.0f, MCW, r.getHeight() - 34.0f);
        if (i > 0) {
            g.setColour(lcd::dimLit.withAlpha(0.22f));
            for (float y = c.getY() + 6; y < c.getBottom() - 6; y += 4.0f)
                g.fillRect(c.getX() - 0.75f, y, 1.5f, 2.0f);
        }
        const Entry &e = es[(size_t)i];
        auto box = c.reduced(5, 4);
        if (!e.valid() || !e.text) {
            lcd::text(g, {}, box.withHeight(30), 1.6f, Justification::centred, lcd::dimLit, 2);
            continue;
        }
        if (i == touched) {
            g.setColour(lcd::glow.withAlpha(0.13f));
            g.fillRect(box);
        }
        lcd::text(g, e.label, box.withHeight(30), 1.6f, Justification::centred, lcd::dimLit, 2);
        if (e.text2) {
            lcd::text(g, e.text(), box.withTrimmedTop(40).withHeight(40), 2.0f, Justification::centred, e.editSecond ? lcd::dimLit : lcd::lit, 2);
            lcd::text(g, e.text2(), box.withTrimmedTop(88).withHeight(64), 1.7f, Justification::centred, e.editSecond ? lcd::lit : lcd::dimLit, 3);
            continue;
        }
        lcd::text(g, e.text(), box.withTrimmedTop(44).withHeight(64), 2.8f, Justification::centred, lcd::lit, 2, 0.5f);
        /* the value as a bar of blocks (bipolar: from the middle) */
        if (e.getN)
            lcd::bar(g, Rectangle<float>(box.getX() + 4, box.getBottom() - 24, box.getWidth() - 8, 8), e.getN(), e.bip, 10);
    }
}

void Panel::paint(juce::Graphics &g)
{
    using namespace juce;
    float density = g.getInternalContext().getPhysicalPixelScaleFactor();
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
    if (!zoomR.isEmpty() && !moving && density > bgScale * 1.02f) {
        if (!zoomCache.isValid() || std::fabs(density - zoomScale) > 0.02f) {
            zoomScale = density;
            const float zd = jmin(density, 8.0f);
            zoomCache = Image(Image::RGB, jmax(1, (int)std::ceil(zoomR.getWidth() * zd)), jmax(1, (int)std::ceil(zoomR.getHeight() * zd)), false);
            Graphics zg(zoomCache);
            zg.addTransform(AffineTransform::translation(-zoomR.getX(), -zoomR.getY()).scaled(zd));
            paintBackground(zg, zd);
        }
        g.drawImage(zoomCache, zoomR, RectanglePlacement::stretchToFit);
    }
    paintWater(g);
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
            g.setGradientFill(ColourGradient(col::blueLit.withAlpha(0.55f), ctr.x, ctr.y, col::blueLit.withAlpha(0.0f), ctr.x + R + 14, ctr.y, true));
            g.fillEllipse(ctr.x - R - 14, ctr.y - R - 14, (R + 14) * 2, (R + 14) * 2);
            g.setColour(col::orangeLit);
            g.drawEllipse(ctr.x - R, ctr.y - R, R * 2, R * 2, 3.0f);
            drawKnobBody(g, c.r);
            break;
        }
        case Ctl::BUTTON: {
            bool down = pressed && active >= 0 && &ctls[(size_t)active] == &c;
            bool on = c.on ? c.on() : false;
            drawButton(g, c.r, c.label, on, down, c.lit, c.textSize, c.lit != Lit::orange);
            break;
        }
        default: break;
        }
    }
    paintDisplay(g);
    paintMainDisplay(g);
    /* the filter in hand: its type, cutoff and resonance */
    {
        int t = filterSel ? P_F2_TYPE : P_F1_TYPE, cu = filterSel ? P_F2_CUT : P_F1_CUT, re = filterSel ? P_F2_RES : P_F1_RES;
        char ty[48], cv[48], rv[48];
        paramText(t, proc.value(t), ty, sizeof ty, false);
        paramText(cu, proc.value(cu), cv, sizeof cv, false);
        paramText(re, proc.value(re), rv, sizeof rv, false);
        lcd::glass(g, R_FDISP, 5.0f);
        auto fr = R_FDISP.reduced(10, 0);
        lcd::text(g, filterSel ? "FILTER 2" : "FILTER 1", fr.withWidth(110), 2.2f, Justification::centredLeft, lcd::dimLit);
        lcd::text(g, juce::String(ty) + "  CUT " + juce::String(cv) + "  RES " + juce::String(rv), fr.withTrimmedLeft(112), 2.2f,
                  Justification::centredRight, lcd::lit, 1, 0.65f);
    }
    /* the macros' names, the arp's stepped settings */
    for (int m = 0; m < NMACRO; m++) {
        auto strip = Rectangle<float>(macX(m) - 47, 782, 94, 30);
        lcd::glass(g, strip, 4.0f);
        lcd::text(g, MACRO_NAME[juce::jlimit(0, NMACRONAME - 1, (int)proc.value(P_MC_NAME1 + m))], strip.reduced(5, 2), 1.9f);
    }
    {
        const int ap[4] = {P_AR_MODE, P_AR_OCT, P_AR_DIV, P_AR_SWING};
        for (int i = 0; i < 4; i++) {
            char t[48];
            paramText(ap[i], proc.value(ap[i]), t, sizeof t, false);
            g.setFont(font(Face::mono, 13.0f));
            g.setColour(col::title);
            g.drawFittedText(t, Rectangle<int>((int)ARPX[i] - 42, (int)(ARPY2 + ARPK / 2 + 30), 84, 16), Justification::centred, 1, 0.6f);
        }
    }
    /* the displays' glass: a faint reflection of the light */
    for (auto rr : {R_DISP.expanded(4.0f), R_SMALL.expanded(4.0f), R_FDISP}) {
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.07f), rr.getX(), rr.getY(), Colours::transparentWhite,
                                         rr.getX() + rr.getWidth() * 0.45f, rr.getY() + rr.getHeight() * 0.6f, false));
        g.fillRoundedRectangle(rr, 8.0f);
    }
    /* the voices' LEDs (two rows of eight), the arp's step */
    int nv = proc.apvts.getRawParameterValue("voices")->load() > 0.5f ? 16 : 8;
    for (int v = 0; v < 16; v++) {
        Point<float> pt(1220.0f + (float)(v % 8) * 11.0f, 122.0f + (float)(v / 8) * 14.0f);
        drawLed(g, pt, 3.2f, v < nv ? proc.voiceLevel[v].load() * 3.0f : 0.0f, v < nv ? col::blueLit : col::dim);
    }
    int st = proc.arpStep.load();
    for (int i = 0; i < 16; i++)
        drawLed(g, {R_ARP.getX() + 30.0f + (float)i * 20.5f, 654.0f}, 3.2f, st >= 0 && st % 16 == i ? 1.0f : 0.0f, col::orangeLit);
}

/* =========================================================================== editor === */
/* the zoom's veil: the panel around the shown section darkened; a click there, on the X or ESC shows the whole panel
 * again (as does a second click on the section's name); the section itself plays as ever */
struct HydrateEditor::Shade : juce::Component {
    HydrateEditor &ed;
    juce::Rectangle<float> hole;                         /* (the section, in the editor's coordinates) */
    explicit Shade(HydrateEditor &e) : ed(e) { setInterceptsMouseClicks(true, false); }
    juce::Rectangle<float> closeBox() const
    {
        float d = juce::jlimit(26.0f, 38.0f, hole.getWidth() * 0.05f);
        auto b = juce::Rectangle<float>(hole.getRight() - d * 0.6f, hole.getY() - d * 0.4f, d, d);
        return b.constrainedWithin(getLocalBounds().toFloat().reduced(2.0f));
    }
    bool hitTest(int x, int y) override
    {
        juce::Point<float> p((float)x, (float)y);
        return closeBox().contains(p) || !hole.contains(p);
    }
    void paint(juce::Graphics &g) override
    {
        using namespace juce;
        Path veil;
        veil.addRectangle(getLocalBounds().toFloat());
        veil.addRoundedRectangle(hole.expanded(3.0f), 9.0f);
        veil.setUsingNonZeroWinding(false);
        g.setColour(Colours::black.withAlpha(0.74f));
        g.fillPath(veil);
        auto c = closeBox();                             /* the X: a round button, lit in DURST's turquoise */
        g.setColour(Colours::black.withAlpha(0.55f));
        g.fillEllipse(c.translated(0.0f, 2.0f));
        g.setGradientFill(ColourGradient(Colour(0xff3a3c41), c.getX(), c.getY(), Colour(0xff17181a), c.getRight(), c.getBottom(), false));
        g.fillEllipse(c);
        g.setColour(Colours::white.withAlpha(0.18f));
        g.drawEllipse(c.reduced(0.7f), 1.2f);
        g.setColour(col::title);
        auto x = c.reduced(c.getWidth() * 0.33f);
        g.drawLine({x.getTopLeft(), x.getBottomRight()}, 2.4f);
        g.drawLine({x.getTopRight(), x.getBottomLeft()}, 2.4f);
    }
    void mouseDown(const juce::MouseEvent &) override { ed.zoomTo(-1); }
    void mouseMove(const juce::MouseEvent &e) override
    {
        setMouseCursor(closeBox().contains(e.position) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor);
    }
};

static bool steelAcid() { return hyui::firstLayout(); }
/* the panel's width: ACID's first layout is wider (its MASTER CONTROL display as wide as the other looks'); the height
 * is the same, so the window's scale is its height's */
/* the ? and the Ko-fi button: below one another (beside it the Ko-fi button touched the panel); ORIGINAL: in one line with
 * the maker's tag, ending where the column ends */
static void placeHelp(swtd::HelpButton &h)
{
    if (hyui::skin == hyui::Skin::original)
        h.kofiNear(1.2f, 0.0f).place(202.0f / classic::HydratePanel::W, 113.0f / classic::HydratePanel::H, 0.01156f);
    else
        h.kofiNear(0.0f, 1.25f).place(steelAcid() ? 0.1395f : 0.128f, steelAcid() ? 0.105f : 0.155f, steelAcid() ? 0.01156f : 0.014f);
}
static int panelW() { return steelAcid() ? classic::HydratePanel::W : HydratePanel::W; }
/* the window's limits and shape for the look shown, at scale s (0: keep the height) */
static void fitWindow(juce::AudioProcessorEditor &e, double s)
{
    const double W = panelW(), H = HydratePanel::H;
    auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        area = d->userArea;
    double fit = juce::jlimit(0.4, 1.6, juce::jmin((area.getWidth() - 40) / W, (area.getHeight() - 90) / H));
    if (s <= 0.0)
        s = (double)e.getHeight() / H;
    e.setResizeLimits((int)(W * 0.4), (int)(H * 0.4), (int)(W * juce::jmax(0.5, fit)), (int)(H * juce::jmax(0.5, fit)));
    e.getConstrainer()->setFixedAspectRatio(W / H);
    s = juce::jlimit(0.4, juce::jmax(0.5, fit), s);
    e.setSize((int)std::lround(W * s), (int)std::lround(H * s));
}
/* the look changed: ACID shows HYDRATE's first layout in place of the panel */
void HydrateEditor::showSkin()
{
    if (zoomed >= 0) {
        zoomed = -1;
        panel.setZoom({}, 1.0f);
        cpanel.setZoom({}, 1.0f);
        auto m = panelTransform(-1);
        panel.setTransform(m);
        cpanel.setTransform(m);
        shade->setVisible(false);
        help.setVisible(true);
    }
    cpanel.skinChanged();
    panel.setVisible(!steelAcid());
    cpanel.setVisible(steelAcid());
    if (sized && getWidth() != (int)std::lround(panelW() * (double)getHeight() / HydratePanel::H))
        fitWindow(*this, 0.0);   /* (the look changed between ACID and the others: the window's width follows) */
    placeHelp(help);
    help.toFront(false);
    repaint();
}
juce::Rectangle<float> HydrateEditor::secArea(int i) const
{
    return steelAcid() ? classic::HydratePanel::sectionArea(i) : HydratePanel::sectionArea(i);
}

HydrateEditor::HydrateEditor(HydrateProcessor &p) : AudioProcessorEditor(&p), proc(p), panel((hyui::setSkin((hyui::Skin)winsize::lastSkin("HYDRATE")), p)), cpanel(p)
{
    hyui::printScale = 1.25f;            /* (the desktop panel's small print: larger, readable at the window's usual size) */
    addAndMakeVisible(panel);
    panel.setBounds(0, 0, HydratePanel::W, HydratePanel::H);
    shade = std::make_unique<Shade>(*this);
    addChildComponent(*shade);
    panel.onSection = [this](int i) { zoomTo(i); };
    addChildComponent(cpanel);
    cpanel.setBounds(0, 0, classic::HydratePanel::W, classic::HydratePanel::H);
    cpanel.onSection = [this](int i) { zoomTo(i); };
    cpanel.onRelayout = [this] { if (zoomed >= 0) zoomTo(zoomed); };   /* (a section moved or sized: the whole panel) */
    panel.onSkin = cpanel.onSkin = [this] { showSkin(); };
    showSkin();
    setWantsKeyboardFocus(true);
    const double W = panelW(), H = HydratePanel::H;
    auto area = juce::Rectangle<int>(0, 0, 1920, 1080);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
        area = d->userArea;
    double fit = juce::jmin((area.getWidth() - 40) / W, (area.getHeight() - 90) / H);
    fit = juce::jlimit(0.4, 1.6, fit);
    /* the size it was left at: this project's, else the last one used anywhere (read before the limits below,
     * which resize the empty window and would otherwise overwrite it with the smallest size) */
    double s = proc.uiScaleSet ? (double)proc.uiScale.load() : winsize::last("HYDRATE", juce::jmin(1.0, 0.7 * area.getWidth() / W, 0.7 * area.getHeight() / H));
    setResizable(true, true);
    s = juce::jlimit(0.4, fit, s);
    sized = true;
    fitWindow(*this, s);
    help.withManual(kManual, juce::String::fromUTF8("DURST"));
    addAndMakeVisible(help);
    placeHelp(help);
    swtd::fitToScreen(*this);   /* never larger than the screen it opens on */
    tips.setFinder([this](juce::Component &c, juce::Point<int> pt) -> swtd::Found {
        juce::ignoreUnused(c, pt);
        swtd::Found f;
        if (&c == &panel) f = panel.tipAt(pt.toFloat());
        else if (&c == &cpanel) f = cpanel.tipAt(pt.toFloat());
        return f;
    });
    if (welcome::pending("DURST")) {
        welcome::Card::Info wi;
        wi.plugin = "DURST";
        wi.title = "DURST";
        wi.glow = juce::Colour(0xff2fe3ff);
        for (int i = 1; i < hy::factoryCount() && i <= 3; i++)
            { juce::String n(hy::factory(i).name); wi.signature.add(n.startsWith("SIG ") ? n.substring(4) : n); }
        welcomeCard = std::make_unique<welcome::Card>(wi);
        welcomeCard->onClose = [sp = juce::Component::SafePointer<HydrateEditor>(this)] {
            if (sp != nullptr)
                sp->welcomeCard.reset();
        };
        addAndMakeVisible(*welcomeCard);
        welcomeCard->setBounds(getLocalBounds());
    }
}
HydrateEditor::~HydrateEditor()
{
    anim.stopTimer();
    if (proc.uiScaleSet)
        winsize::remember("HYDRATE", (double)proc.uiScale.load());
}

juce::AffineTransform HydrateEditor::panelTransform(int section) const
{
    const float s = (float)getHeight() / (float)HydratePanel::H;
    if (section < 0)
        return juce::AffineTransform::scale(s);
    /* the section (and a margin) as large as the window allows, in its middle; at most 3.5 times the panel's size */
    auto r = secArea(section).expanded(16.0f);
    float z = juce::jmin((float)getWidth() / r.getWidth(), (float)getHeight() / r.getHeight(), s * 3.5f);
    float tx = ((float)getWidth() - r.getWidth() * z) * 0.5f - r.getX() * z;
    float ty = ((float)getHeight() - r.getHeight() * z) * 0.5f - r.getY() * z;
    /* at the panel's edge: the panel still fills the window (no black beyond it), the section a little off centre */
    tx = juce::jlimit((float)getWidth() - (float)panelW() * z, 0.0f, tx);
    ty = juce::jlimit((float)getHeight() - (float)HydratePanel::H * z, 0.0f, ty);
    return juce::AffineTransform::scale(z).translated(tx, ty);
}

void HydrateEditor::zoomTo(int section)
{
    if (section == zoomed)
        section = -1;                                    /* (its name again: back) */
    zoomed = section;
    help.setVisible(section < 0);                        /* (the ? sits on the whole panel's place: hidden while zoomed) */
    animFrom = panel.getTransform();
    animTo = panelTransform(section);
    animStart = juce::Time::getMillisecondCounterHiRes() - (isShowing() ? 0.0 : 1000.0);   /* (not on screen: at once) */
    panel.moving = cpanel.moving = true;
    if (section >= 0) {
        shade->setVisible(true);
        shade->toFront(false);
        grabKeyboardFocus();
    }
    anim.startTimerHz(60);
    animate();
}

void HydrateEditor::animate()
{
    double t = juce::jlimit(0.0, 1.0, (juce::Time::getMillisecondCounterHiRes() - animStart) / 240.0);
    float e = (float)(1.0 - std::pow(1.0 - t, 3.0));   /* (eases out) */
    auto lerp = [e](float a, float b) { return a + (b - a) * e; };
    juce::AffineTransform m(lerp(animFrom.mat00, animTo.mat00), 0.0f, lerp(animFrom.mat02, animTo.mat02),
                            0.0f, lerp(animFrom.mat11, animTo.mat11), lerp(animFrom.mat12, animTo.mat12));
    panel.setTransform(m);
    cpanel.setTransform(m);
    auto *sh = static_cast<Shade *>(shade.get());
    if (zoomed >= 0) {
        sh->hole = secArea(zoomed).transformedBy(m);
        sh->repaint();
    }
    if (t >= 1.0) {
        anim.stopTimer();
        panel.moving = cpanel.moving = false;
        const float s = (float)getHeight() / (float)HydratePanel::H;
        if (zoomed >= 0)
            (steelAcid() ? (void)cpanel.setZoom(secArea(zoomed), animTo.mat00 / s) : panel.setZoom(secArea(zoomed), animTo.mat00 / s));
        else {
            panel.setZoom({}, 1.0f);
            cpanel.setZoom({}, 1.0f);
            sh->setVisible(false);
        }
        panel.repaint();
        cpanel.repaint();
    }
}

bool HydrateEditor::keyPressed(const juce::KeyPress &k)
{
    if (k == juce::KeyPress::escapeKey && zoomed >= 0) {
        zoomTo(-1);
        return true;
    }
    return false;
}

void HydrateEditor::resized()
{
    if (welcomeCard != nullptr)
        welcomeCard->setBounds(getLocalBounds());
    placeHelp(help);
    float s = (float)getHeight() / (float)HydratePanel::H;
    shade->setBounds(getLocalBounds());
    if (anim.isTimerRunning()) {                         /* (the window changed mid-animation: straight there) */
        anim.stopTimer();
        panel.moving = cpanel.moving = false;
    }
    auto m = panelTransform(zoomed);
    panel.setTransform(m);
    cpanel.setTransform(m);
    if (zoomed >= 0) {
        (steelAcid() ? (void)cpanel.setZoom(secArea(zoomed), m.mat00 / s) : panel.setZoom(secArea(zoomed), m.mat00 / s));
        static_cast<Shade *>(shade.get())->hole = secArea(zoomed).transformedBy(m);
        shade->repaint();
    }
    if (!sized)
        return;
    proc.uiScale = s;
    proc.uiScaleSet = true;
}
