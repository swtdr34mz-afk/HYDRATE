/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DURST) */
/* The moving parts of the panel: the red dot at a knob (where an envelope, an LFO, a macro ... has its parameter now)
   and the point in the ENV / LFO pictures. The engine's values come once a block; Glide goes from one to the next over
   the time between them, so the motion is even at 60 frames a second whatever the host's buffer. */
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "Params.h"
#include <cmath>

namespace moddot {

struct Glide {
    float from = -1.0f, to = -1.0f, shown = -1.0f;   /* (-1: nothing to show) */
    double t0 = 0.0, gap = 16.0;
    /* oneWay: a playhead - going back is a new start, at once */
    void feed(float target, double nowMs, bool oneWay = false)
    {
        if (target != to) {
            const double g = nowMs - t0;
            if (g < 120.0)
                gap = juce::jlimit(8.0, 100.0, gap + (g - gap) * 0.3);
            const bool jump = target < 0.0f || shown < 0.0f || (oneWay && target < to - 0.01f);
            from = jump ? target : shown;
            to = target;
            t0 = nowMs;
        }
        shown = to < 0.0f ? -1.0f : from + (to - from) * (float)juce::jlimit(0.0, 1.0, (nowMs - t0) / gap);
    }
    void clear() { from = to = shown = -1.0f; }
};

/* the INIT patch's value of a parameter, 0..1 (a knob away from it has its line in colour) */
inline float initNorm(int p)
{
    static const hy::Patch init = [] { hy::Patch q; hy::patchInit(q); return q; }();
    return hy::toNorm(p, init.v[p]);
}

inline float angle(float pos) { return (-0.75f + 1.5f * juce::jlimit(0.0f, 1.0f, pos)) * juce::MathConstants<float>::pi; }

/* the dot on its way around the knob, a faint trace back to where the knob stands */
inline void draw(juce::Graphics &g, juce::Point<float> c, float radius, float knobPos, float modPos)
{
    if (modPos < 0.0f)
        return;
    const float a0 = angle(knobPos), a1 = angle(modPos);
    const juce::Colour red(0xffff2a1c);
    if (std::fabs(a1 - a0) > 0.02f) {
        juce::Path p;
        p.addCentredArc(c.x, c.y, radius, radius, 0.0f, a0, a1, true);
        g.setColour(red.withAlpha(0.40f));
        g.strokePath(p, juce::PathStrokeType(1.8f));
    }
    const juce::Point<float> d(c.x + std::sin(a1) * radius, c.y - std::cos(a1) * radius);
    g.setGradientFill(juce::ColourGradient(red.withAlpha(0.65f), d.x, d.y, red.withAlpha(0.0f), d.x + 8.0f, d.y, true));
    g.fillEllipse(d.x - 8.0f, d.y - 8.0f, 16.0f, 16.0f);
    g.setColour(red);
    g.fillEllipse(d.x - 3.4f, d.y - 3.4f, 6.8f, 6.8f);
    g.setColour(juce::Colour(0xffffd9d0));
    g.fillEllipse(d.x - 1.4f, d.y - 1.5f, 2.6f, 2.6f);
}

} // namespace moddot
