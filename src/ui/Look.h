/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HYDRATE) */
/* DURST's look: a 90s car radio's front crossed with a classic media player's skin - dark grey moulded plastic,
 * ridged title bars, green pixel LCDs with a spectrum analyzer. (Earlier: water and lab glass: a titanium-grey anodised aluminium panel, deep blue anodised trays with
 * turquoise titles, brushed aluminium knob caps on blue-black knurled skirts, endless encoders with turquoise LED
 * rings, slate rubber-topped buttons whose legends light (white, turquoise or ice blue), cyan-on-deep-blue glass
 * displays. The fonts
 * are embedded (Fira Sans, Anonymous Pro: SIL OFL, fonts/). */
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

namespace hyui
{
namespace col
{
/* (set by setSkin) */
inline juce::Colour panel{0xff0a5670}, well{0xff031a24}, wellEdge{0xff2a90b0}, title{0xff7ff6ff}, legend{0xffffffff},
    dim{0xffc6eef8}, orangeLit{0xff6ff4ff}, orangeDim{0xff3aa8c0}, whiteLit{0xffffffff}, blueLit{0xff9ff0ff},
    oledBg{0xff010c14}, oled{0xffaafcff}, oledDim{0xff4fb6cc}, line{0xffe0faff}, ringOff{0xff062330}, ledOff{0xff052130};
}
/* three looks: LIQUID (translucent aqua case, water inside), METAL (dark brushed steel, white print, white OLED),
 * Y2K (purple and chrome, neon pink). setSkin sets the colours and forgets the pictures made in the old look. */
enum class Skin { liquid, metal, y2k, acid, original };
inline constexpr int NSKIN = 5;
inline Skin skin = Skin::liquid;
/* the steel looks (brushed panel, black inlays, no water): METAL and ACID (anthracite, acid-green light) */
inline bool steelSkin() { return skin == Skin::metal || skin == Skin::acid || skin == Skin::original; }
/* the looks with the first layout (ClassicPanel): ACID, and ORIGINAL - HYDRATE's first panel as it was, orange print
 * and the signal flow in MODULE SELECT, its chassis, knobs and buttons rendered from 3D models
 * (tools/parts/render_original.py) */
inline bool firstLayout() { return skin == Skin::acid || skin == Skin::original; }
void setSkin(Skin);
juce::String skinName(Skin);

enum class Face { label, bold, heavy, mono };

struct UiResources {
    UiResources() = default;
    ~UiResources();
};
juce::Font font(Face f, float height);

class Look : public juce::LookAndFeel_V4
{
public:
    Look();
    juce::Typeface::Ptr getTypefaceForFont(const juce::Font &) override;
    juce::Font getPopupMenuFont() override { return font(Face::label, 15.0f); }
    void drawPopupMenuBackground(juce::Graphics &, int w, int h) override;
};

/* the panel's steel and its wells (sections) */
void drawPanel(juce::Graphics &, juce::Rectangle<float> r, float density);
void drawWell(juce::Graphics &, juce::Rectangle<float> r, const juce::String &title);
/* the steel's own surface (its tone, coat and brushing), before the inlays */
void drawMetal(juce::Graphics &, juce::Rectangle<float> r, float density);
/* the panel's surface over everything printed: grain, brushing, scratches, dust, the light's fall */
void drawSurface(juce::Graphics &, juce::Rectangle<float> r, float density);
/* an aluminium knob (the cap kept as a picture per size): pos 0..1; pointer drawn on it */
void drawKnobBody(juce::Graphics &, juce::Rectangle<float> r);
void drawKnobPointer(juce::Graphics &, juce::Rectangle<float> r, float pos, bool changed = false);   /* (changed: away from the INIT patch, the line in colour) */
/* an encoder's LED ring: 15 dots, lit to pos (bipolar: from the top) */
void drawLedRing(juce::Graphics &, juce::Point<float> c, float radius, float pos, bool bipolar, bool active);
/* a button: black, its legend lit (white, orange or blue) when on */
enum class Lit { white, orange, blue };
/* the print's size: the desktop panel prints its small legends and its keys' names larger than set, readable at the
 * window's usual size; the MPC skin's pictures keep 1 */
inline float printScale = 1.0f;
inline float printSize(float s) { return s < 14.0f ? juce::jmin(14.0f, s * printScale) : s; }   /* (the buttons' caps) */
/* the printed legends: readable on a 1080p screen (the window at about 80 %) - small print at least ~15, the rest a
   fifth larger */
inline float legendSize(float s) { return printScale > 1.0f ? juce::jmax(s * 1.2f, juce::jmin(15.0f, s * 1.55f)) : s; }
void drawButton(juce::Graphics &, juce::Rectangle<float> r, const juce::String &text, bool on, bool down, Lit kind,
                float textSize = 10.0f, bool dimLegend = true);
void drawLed(juce::Graphics &, juce::Point<float> c, float r, float level, juce::Colour colour);
void drawLegend(juce::Graphics &, const juce::String &, juce::Rectangle<float>, float size = 12.0f,
                juce::Justification j = juce::Justification::centred, juce::Colour c = col::legend);
/* ORIGINAL: bare steel (between moved sections), a display's glass over what it shows */
void drawBareSteel(juce::Graphics &, juce::Rectangle<float> r);
void drawGlassOver(juce::Graphics &, juce::Rectangle<float> r);
void drawTag(juce::Graphics &, juce::Rectangle<float> r);
} // namespace hyui
