/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DURST) */
#pragma once
/* HW LINK's table for an ASM Hydrasynth: which CC turns each of DURST's parameters. From the Hydrasynth's MIDI CC
 * chart (v1.5 addendum, the same on every Hydrasynth since); it takes 7-bit CCs (System Setup, MIDI page 6: Param RX
 * set to CC). A knob goes as its travel (the host's 0..1, the way the Hydrasynth's own knob sends it); a whole
 * number or a choice as its step, spread evenly over 0..127. What the chart has no CC for (the oscillator waves, the
 * filter types, the mod matrix, ...) is not sent. */
#include "HwLinkCore.h"
#include "Params.h"

namespace hw
{
inline const char *const DEVICE = "Hydrasynth";

/* the value the plugin gives HW LINK for parameter p: a whole number or a choice its step from the bottom, a knob its
 * travel 0..1 (the host's normalised value) */
inline bool stepped(int p) { return hy::pdef(p).step >= 1.0f; }
inline int steps(int p) { return (int)std::lround(hy::pdef(p).hi - hy::pdef(p).lo) + 1; }

inline std::vector<Entry> table()
{
    using namespace hy;
    std::vector<Entry> t;
    auto cc = [&](int c, int p) {
        std::vector<int> l;
        if (stepped(p))
            for (int i = 0, n = steps(p); i < n; i++)
                l.push_back(n == 1 ? 0 : (int)std::lround(i * 127.0 / (n - 1)));
        t.push_back({CC7, c, 0, p, std::move(l)});
    };

    /* OSCILLATORS: WaveScan, cents */
    cc(24, pOsc(0, OS_SCAN));
    cc(26, pOsc(1, OS_SCAN));
    cc(111, pOsc(0, OS_CENT));
    cc(112, pOsc(1, OS_CENT));
    cc(113, pOsc(2, OS_CENT));
    /* MUTANTS: ratio, depth, dry/wet */
    const int mut[4] = {29, 33, 36, 40};
    for (int m = 0; m < 4; m++) {
        cc(mut[m], pMut(m, MT_RATIO));
        cc(mut[m] + 1, pMut(m, MT_DEPTH));
        cc(m == 2 ? 39 : mut[m] + 2, pMut(m, MT_WET));
    }
    /* MIXER: Osc 1, 2, 3, Ring, Noise */
    const int vol[5] = {44, 46, 48, 9, 3}, pan[5] = {45, 47, 49, 10, 8}, fr[5] = {118, 119, 114, 116, 115};
    for (int i = 0; i < 5; i++) {
        cc(vol[i], P_MX_VOL1 + i);
        cc(pan[i], P_MX_PAN1 + i);
        cc(fr[i], P_MX_FR1 + i);
    }
    cc(43, P_RN_DEPTH);
    /* FILTERS */
    cc(74, P_F1_CUT);
    cc(71, P_F1_RES);
    cc(50, P_F1_DRIVE);
    cc(51, P_F1_KT);
    cc(52, P_F1_LFO);
    cc(53, P_F1_VEL);
    cc(54, P_F1_ENV);
    cc(55, P_F2_CUT);
    cc(56, P_F2_RES);
    cc(57, P_F2_MORPH);
    cc(58, P_F2_KT);
    cc(59, P_F2_LFO);
    cc(60, P_F2_VEL);
    cc(61, P_F2_ENV);
    cc(62, P_AMP_LFO2);
    /* ENV 1-5: attack, decay, sustain, release */
    /* (ENV 4's sustain and release, and the arp's octave and length, sit on CC 124/125, 120 and 122 in the chart:
     * MIDI's channel-mode messages, which other gear on the same cable takes as All Sound Off, Local, Omni. Not sent.) */
    const int env[5][4] = {{81, 82, 83, 84}, {85, 86, 87, 88}, {89, 90, 96, 97}, {25, 27, -1, -1}, {102, 103, 104, 105}};
    const int ek[4] = {EN_ATK, EN_DEC, EN_SUS, EN_REL};
    for (int e = 0; e < 5; e++)
        for (int k = 0; k < 4; k++)
            if (env[e][k] >= 0)
                cc(env[e][k], pEnv(e, ek[k]));
    /* LFO 1-5: gain, rate */
    const int lfo[5][2] = {{70, 72}, {28, 73}, {75, 76}, {77, 78}, {79, 80}};
    for (int l = 0; l < 5; l++) {
        cc(lfo[l][0], pLfo(l, LF_LEVEL));
        cc(lfo[l][1], pLfo(l, LF_RATE));
    }
    /* MACROS */
    for (int m = 0; m < NMACRO; m++)
        cc(16 + m, P_MC_VAL1 + m);
    /* FX */
    cc(12, pFx(0, FX_P1));
    cc(13, pFx(0, FX_P1 + 1));
    cc(93, pFx(0, FX_WET));
    cc(68, pFx(1, FX_P1));
    cc(69, pFx(1, FX_P1 + 1));
    cc(94, pFx(1, FX_WET));
    cc(15, P_DL_TIME);
    cc(14, P_DL_FB);
    cc(63, P_DL_WTONE);
    cc(92, P_DL_WET);
    cc(65, P_RV_TIME);
    cc(67, P_RV_TONE);
    cc(91, P_RV_WET);
    /* VOICE */
    cc(5, P_VO_GTIME);
    cc(66, P_VO_GLIDE);
    cc(95, P_VO_DETUNE);
    cc(117, P_VO_WIDTH);
    /* ARPEGGIATOR */
    cc(106, P_AR_DIV);
    cc(107, P_AR_GATE);
    cc(108, P_AR_MODE);
    cc(109, P_AR_RATCHET);
    cc(110, P_AR_CHANCE);
    return t;
}
} // namespace hw
