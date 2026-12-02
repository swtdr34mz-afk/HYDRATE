/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (DURST) */
/* the displays in the manner of a 90s media player's skin: black glass, a 5 x 7 pixel font in bright green whose
 * unlit dots show faintly, level bars that run green - yellow - red, a spectrum analyzer with falling peaks */
#pragma once
#include "Look.h"

namespace hyui
{
namespace lcd
{
inline juce::Colour bg{0xff010b13}, lit{0xffb4fcff}, glow{0xff28d8ff}, dimLit{0xff52bcd4};   /* (set by setSkin) */
/* the glass: bezel, black ground, the backlight's faint falloff */
void glass(juce::Graphics &, juce::Rectangle<float> r, float corner = 6.0f);
/* text in dots: dot = the dot pitch (a character is 6 x 8 dots with its gaps). The row of character cells fills the
 * box (unlit cells show); a longer text narrows its dots down to squash, then is cut. lines > 1: word wrap. */
void text(juce::Graphics &, const juce::String &, juce::Rectangle<float> box, float dot,
          juce::Justification j = juce::Justification::centred, juce::Colour c = lit, int lines = 1, float squash = 0.6f);
/* a bar of blocks, 0..1 (bipolar: from the middle); heat: the blocks run green - yellow - red along the bar */
void bar(juce::Graphics &, juce::Rectangle<float> r, float n, bool bipolar, int blocks = 16, juce::Colour c = lit, bool heat = true);
/* the colour of a level 0..1: green, yellow toward the top, red at the top */
juce::Colour heatColour(float level);
/* a spectrum analyzer: one column of blocks per band (levels 0..1), a peak dot over each (peaks 0..1) */
void spectrum(juce::Graphics &, juce::Rectangle<float> r, const float *levels, const float *peaks, int bands);
/* a curve in dots: ys -1..1 over the box, one dot column per pitch */
void curve(juce::Graphics &, juce::Rectangle<float> r, float dot, const std::function<float(float)> &y, juce::Colour c = lit);
} // namespace lcd
} // namespace hyui
