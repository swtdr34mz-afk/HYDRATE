/* DURST's knob curves, measured: C0PYC4T measured a Hydrasynth (its profile.json) and DURST the same way
 * (tests/measure.cpp), and tests/calibrate.py moved these points until the two matched. 8 points: knob 0, 1/7 .. 1. */
#pragma once
namespace hy {
static const float CAL_ATK[8] = {0.00000f, -6.02254f, -4.19183f, -2.29339f, -0.51922f, 1.24250f, 3.88904f, 6.39080f};
static const float CAL_DEC[8] = {0.00000f, -4.87549f, -3.22522f, -1.48158f, 0.34933f, 2.11273f, 4.28894f, 6.79070f};
static const float CAL_REL[8] = {0.00000f, -5.11321f, -3.33264f, -1.48257f, 0.32777f, 2.08314f, 4.31217f, 6.02127f};
static const float CAL_LFO[8] = {-5.64386f, -3.51234f, -1.38082f, -0.22938f, 1.69287f, 3.51463f, 5.36622f, 7.22882f};
static const float CAL_CUT[8] = {-27.82642f, 20.41751f, 35.05359f, 60.35627f, 84.26386f, 101.06353f, 118.85039f, 135.16252f};
} // namespace hy
