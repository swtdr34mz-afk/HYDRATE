/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HYDRATE) */
#include "Look.h"
#include "Lcd.h"
#include "BinaryData.h"
#include <map>
#include <vector>

namespace hyui
{
/* the fonts, the tag and the cached pictures: plain pointers, made when first drawn and freed when the last editor
 * closes (never function statics: those are freed while the host unloads the DLL, under Windows' loader lock) */
struct Store {
    juce::Typeface::Ptr t[4];
    juce::Image tag;
    std::map<int, juce::Image> grain, knob;
    std::map<juce::String, std::vector<juce::Image>> parts;   /* (ORIGINAL's rendered parts, each with its half sizes) */
    float density = 1.0f;
};
static Store *store = nullptr;
static Store &get()
{
    if (store == nullptr) {
        store = new Store();
        store->t[0] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansSemiBold_ttf, BinaryData::FiraSansSemiBold_ttfSize);
        store->t[1] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansBold_ttf, BinaryData::FiraSansBold_ttfSize);
        store->t[2] = juce::Typeface::createSystemTypefaceFor(BinaryData::FiraSansExtraBold_ttf, BinaryData::FiraSansExtraBold_ttfSize);
        store->t[3] = juce::Typeface::createSystemTypefaceFor(BinaryData::AnonymousProBold_ttf, BinaryData::AnonymousProBold_ttfSize);
        store->tag = juce::ImageFileFormat::loadFrom(BinaryData::swtdr34mztag_png, BinaryData::swtdr34mztag_pngSize);
    }
    return *store;
}
UiResources::~UiResources()
{
    delete store;
    store = nullptr;
    juce::Typeface::clearTypefaceCache();
    juce::ImageCache::releaseUnusedImages();
}
void setSkin(Skin k)
{
    using juce::Colour;
    skin = k;
    if (store != nullptr) store->knob.clear();
    switch (k) {
    case Skin::liquid:
        col::oledBg = Colour(0xff010c14); col::oled = Colour(0xffaafcff); col::oledDim = Colour(0xff4fb6cc);
        col::panel = Colour(0xff0a5670); col::well = Colour(0xff031a24); col::wellEdge = Colour(0xff2a90b0); col::title = Colour(0xff7ff6ff);
        col::legend = Colour(0xffffffff); col::dim = Colour(0xffc6eef8); col::orangeLit = Colour(0xff6ff4ff); col::orangeDim = Colour(0xff3aa8c0);
        col::whiteLit = Colour(0xffffffff); col::blueLit = Colour(0xff9ff0ff); col::ringOff = Colour(0xff062330); col::ledOff = Colour(0xff052130);
        lcd::bg = Colour(0xff010b13); lcd::lit = Colour(0xffb4fcff); lcd::glow = Colour(0xff28d8ff); lcd::dimLit = Colour(0xff52bcd4);
        break;
    case Skin::metal:
        col::oledBg = Colour(0xff050506); col::oled = Colour(0xffeef4ff); col::oledDim = Colour(0xff6c7480);
        col::panel = Colour(0xff26292d); col::well = Colour(0xff0d0e10); col::wellEdge = Colour(0xff9aa2aa); col::title = Colour(0xffffffff);
        col::legend = Colour(0xffffffff); col::dim = Colour(0xffc9ced3); col::orangeLit = Colour(0xffffffff); col::orangeDim = Colour(0xff8a9096);
        col::whiteLit = Colour(0xffffffff); col::blueLit = Colour(0xffdfe8f2); col::ringOff = Colour(0xff1c1e21); col::ledOff = Colour(0xff17181a);
        lcd::bg = Colour(0xff020304); lcd::lit = Colour(0xfff0f6ff); lcd::glow = Colour(0xff9cc4ff); lcd::dimLit = Colour(0xff8794a2);
        break;
    case Skin::acid:
        col::oledBg = Colour(0xff030402); col::oled = Colour(0xffc8ff4a); col::oledDim = Colour(0xff6c8a30);
        col::panel = Colour(0xff35373b); col::well = Colour(0xff17181a); col::wellEdge = Colour(0xff3c3e42); col::title = Colour(0xffb4ff1e);
        col::legend = Colour(0xffeef0ec); col::dim = Colour(0xffb0b4ae); col::orangeLit = Colour(0xffc4ff3a); col::orangeDim = Colour(0xff6c9a14);
        col::whiteLit = Colour(0xfff4fff0); col::blueLit = Colour(0xffd8ff8a); col::ringOff = Colour(0xff1c1e1a); col::ledOff = Colour(0xff1a1c18);
        lcd::bg = Colour(0xff030402); lcd::lit = Colour(0xffc8ff4a); lcd::glow = Colour(0xff7acc00); lcd::dimLit = Colour(0xff7a9a40);
        break;
    case Skin::original:
        col::oledBg = Colour(0xff050506); col::oled = Colour(0xffeef4ff); col::oledDim = Colour(0xff7d8694);
        col::panel = Colour(0xff17171a); col::well = Colour(0xff111113); col::wellEdge = Colour(0xff2a2a2e); col::title = Colour(0xfff26a20);
        col::legend = Colour(0xffe8e8e6); col::dim = Colour(0xffb0b0b4); col::orangeLit = Colour(0xfff57a2a); col::orangeDim = Colour(0xffd8662a);
        col::whiteLit = Colour(0xfff4f8ff); col::blueLit = Colour(0xff9fd0ff); col::ringOff = Colour(0xff0c0d0f); col::ledOff = Colour(0xff0b0c0e);
        lcd::bg = Colour(0xff030304); lcd::lit = Colour(0xffeef4ff); lcd::glow = Colour(0xff9fd0ff); lcd::dimLit = Colour(0xff8794a2);
        break;
    case Skin::y2k:
        col::oledBg = Colour(0xff0d0216); col::oled = Colour(0xffffa0f2); col::oledDim = Colour(0xffb860c8);
        col::panel = Colour(0xff4a1a8a); col::well = Colour(0xff14042a); col::wellEdge = Colour(0xffe0d8f0); col::title = Colour(0xffff8ef0);
        col::legend = Colour(0xffffffff); col::dim = Colour(0xffead8ff); col::orangeLit = Colour(0xffff7ae6); col::orangeDim = Colour(0xffb04aa8);
        col::whiteLit = Colour(0xffffffff); col::blueLit = Colour(0xffffa8f2); col::ringOff = Colour(0xff26083e); col::ledOff = Colour(0xff220636);
        lcd::bg = Colour(0xff0d0216); lcd::lit = Colour(0xffffa0f2); lcd::glow = Colour(0xffff2fd0); lcd::dimLit = Colour(0xffb860c8);
        break;
    }
}
juce::String skinName(Skin k) { return k == Skin::metal ? "METAL" : k == Skin::y2k ? "Y2K" : k == Skin::acid ? "ACID" : k == Skin::original ? "ORIGINAL" : "LIQUID"; }
juce::Font font(Face f, float height) { return juce::Font(juce::FontOptions(get().t[(int)f]).withHeight(height)); }

Look::Look()
{
    using namespace juce;
    setColour(ResizableWindow::backgroundColourId, col::panel);
    setColour(PopupMenu::backgroundColourId, Colour(0xff15202b));
    setColour(PopupMenu::textColourId, col::legend);
    setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xff1f8a94));
    setColour(PopupMenu::highlightedTextColourId, Colours::white);
    setColour(PopupMenu::headerTextColourId, col::title);
    setColour(AlertWindow::backgroundColourId, Colour(0xff15202b));
    setColour(AlertWindow::textColourId, col::legend);
    setColour(TextEditor::backgroundColourId, Colour(0xff03111b));
    setColour(TextEditor::textColourId, col::oled);
    setColour(TextButton::buttonColourId, Colour(0xff2b3642));
}
juce::Typeface::Ptr Look::getTypefaceForFont(const juce::Font &) { return get().t[0]; }
void Look::drawPopupMenuBackground(juce::Graphics &g, int w, int h)
{
    g.fillAll(findColour(juce::PopupMenu::backgroundColourId));
    g.setColour(col::title.withAlpha(0.5f));
    g.drawRect(0, 0, w, h, 1);
}

/* ------------------------------------------------------------------------------ the panel --- */
/* the textures, made once per pixel density. Real surfaces are relief, not tint: a height field of noise, lit from the
 * top left (each texel brighter where it faces the light, darker where it turns away), reads as material.
 *   grain  the powder coat's orange peel (soft bumps a few pixels wide) over the steel's brushing (long streaks)
 *   mottle large, faint tone differences of the coat (the panel never quite one colour)
 *   rubber the buttons' fine, matte stipple */
namespace
{
void boxBlur(std::vector<float> &h, int n, int rad, bool horizontalOnly = false)
{
    std::vector<float> t((size_t)(n * n));
    for (int pass = 0; pass < 2; pass++) {
        for (int y = 0; y < n; y++) {
            float acc = 0.0f;
            for (int k = -rad; k <= rad; k++)
                acc += h[(size_t)(y * n + ((k + n) % n))];
            for (int x = 0; x < n; x++) {
                t[(size_t)(y * n + x)] = acc / (float)(2 * rad + 1);
                acc += h[(size_t)(y * n + ((x + rad + 1) % n))] - h[(size_t)(y * n + ((x - rad + n) % n))];
            }
        }
        if (horizontalOnly) {
            h = t;
            continue;
        }
        for (int x = 0; x < n; x++) {
            float acc = 0.0f;
            for (int k = -rad; k <= rad; k++)
                acc += t[(size_t)(((k + n) % n) * n + x)];
            for (int y = 0; y < n; y++) {
                h[(size_t)(y * n + x)] = acc / (float)(2 * rad + 1);
                acc += t[(size_t)(((y + rad + 1) % n) * n + x)] - t[(size_t)(((y - rad + n) % n) * n + x)];
            }
        }
    }
}
/* a height field lit from the top left, into white / black texels of the given strength */
juce::Image relief(const std::vector<float> &h, int n, float strength, float flatNoise, juce::Random &rnd)
{
    juce::Image img(juce::Image::ARGB, n, n, true, juce::SoftwareImageType());
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
            float a = h[(size_t)(((y - 1 + n) % n) * n + (x - 1 + n) % n)], b = h[(size_t)(((y + 1) % n) * n + (x + 1) % n)];
            float v = (a - b) * strength + (rnd.nextFloat() - 0.5f) * flatNoise;
            int al = juce::jlimit(0, 255, (int)(std::fabs(v) * 255.0f));
            bd.setPixelColour(x, y, v > 0 ? juce::Colour::fromRGBA(255, 255, 255, (uint8_t)al) : juce::Colour::fromRGBA(0, 0, 0, (uint8_t)al));
        }
    return img;
}
} // namespace
/* brushing: noise drawn out into long horizontal strokes (no relief: brushed metal and plastic are flat; their
 * look is in the stroke and in how it catches the light) */
static juce::Image brushed(int n, int seed, int longRad, int shortRad, float amp, float fine)
{
    juce::Random rnd(seed);
    std::vector<float> a((size_t)(n * n)), b((size_t)(n * n));
    for (auto &v : a) v = rnd.nextFloat();
    for (auto &v : b) v = rnd.nextFloat();
    boxBlur(a, n, longRad, true);
    boxBlur(b, n, shortRad, true);
    /* (a blur flattens the noise: stretch it back to its range) */
    auto spread = [&](std::vector<float> &h) {
        double m = 0, q = 0;
        for (float v : h) { m += v; q += (double)v * v; }
        m /= (double)h.size();
        float sd = (float)std::sqrt(juce::jmax(1e-9, q / (double)h.size() - m * m));
        for (float &v : h) v = (v - (float)m) / sd;
    };
    spread(a);
    spread(b);
    juce::Image img(juce::Image::ARGB, n, n, true, juce::SoftwareImageType());
    juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < n; y++) {
        float row = (rnd.nextFloat() - 0.5f) * 0.6f;               /* each line of the brushing a touch different */
        for (int x = 0; x < n; x++) {
            float v = (a[(size_t)(y * n + x)] * 0.7f + b[(size_t)(y * n + x)] * 0.5f + row) * amp + (rnd.nextFloat() - 0.5f) * fine;
            int al = juce::jlimit(0, 255, (int)(std::fabs(v) * 255.0f));
            bd.setPixelColour(x, y, v > 0 ? juce::Colour::fromRGBA(255, 255, 255, (uint8_t)al) : juce::Colour::fromRGBA(0, 0, 0, (uint8_t)al));
        }
    }
    return img;
}
static const juce::Image &grain(float density)
{
    /* the moulded plastic's fine texture: a spark-eroded stipple, one texel a screen pixel (METAL: brushed) */
    int key = juce::jlimit(1, 8, (int)std::lround(density * 2.0f));
    if (steelSkin()) {
        auto &b = get().grain[100 + key];
        if (b.isNull())
            b = brushed(512, 1234 + key, juce::jmax(20, (int)(60 * density)), juce::jmax(3, (int)(8 * density)), 0.07f, 0.035f);
        return b;
    }
    auto &img = get().grain[key];
    if (img.isNull()) {
        const int n = 256;
        juce::Random rnd(1234 + key);
        std::vector<float> h((size_t)(n * n));
        for (auto &v : h) v = rnd.nextFloat();
        boxBlur(h, n, juce::jmax(1, (int)std::lround(density * 0.8f)));
        img = relief(h, n, 0.9f, 0.05f, rnd);
    }
    return img;
}
static const juce::Image &mottle()
{
    auto &img = get().grain[100];
    if (img.isNull()) {
        const int n = 128;
        juce::Random rnd(99);
        img = juce::Image(juce::Image::ARGB, n, n, true, juce::SoftwareImageType());
        std::vector<float> a((size_t)(n * n)), b((size_t)(n * n));
        for (auto &v : a) v = rnd.nextFloat();
        for (auto &v : b) v = rnd.nextFloat();
        boxBlur(a, n, 9);
        boxBlur(b, n, 3);
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++) {
                float v = (a[(size_t)(y * n + x)] - 0.5f) * 3.2f + (b[(size_t)(y * n + x)] - 0.5f) * 1.2f;
                int al = juce::jlimit(0, 255, (int)(std::fabs(v) * 255.0f * 0.04f));
                bd.setPixelColour(x, y, v > 0 ? juce::Colour::fromRGBA(255, 250, 240, (uint8_t)al) : juce::Colour::fromRGBA(0, 0, 8, (uint8_t)al));
            }
    }
    return img;
}
static const juce::Image &sanded(float density)
{
    int key = 200 + juce::jlimit(1, 8, (int)std::lround(density * 2.0f));
    auto &img = get().grain[key];
    if (img.isNull())
        img = brushed(384, 77 + key, juce::jmax(8, (int)(18 * density)), juce::jmax(2, (int)(3 * density)), 0.03f, 0.025f);
    return img;
}
static const juce::Image &rubber()
{
    auto &img = get().grain[101];
    if (img.isNull()) {
        const int n = 128;
        juce::Random rnd(5);
        std::vector<float> h((size_t)(n * n));
        for (auto &v : h) v = rnd.nextFloat();
        boxBlur(h, n, 1);
        img = relief(h, n, 0.45f, 0.04f, rnd);
    }
    return img;
}
/* ------------------------------------------------------------------- ORIGINAL: the rendered parts --- */
/* a part's picture, from the binary: whole, half, quarter ... (drawn from the size next above, so nothing shimmers) */
static const std::vector<juce::Image> &part(const juce::String &resource)
{
    auto &v = get().parts[resource];
    if (v.empty()) {
        int n = 0;
        const char *d = BinaryData::getNamedResource(resource.toRawUTF8(), n);
        auto i = d != nullptr ? juce::ImageFileFormat::loadFrom(d, (size_t)n) : juce::Image();
        if (i.isNull()) i = juce::Image(juce::Image::ARGB, 1, 1, true, juce::SoftwareImageType());
        i = juce::SoftwareImageType().convert(i);
        v.push_back(i);
        while (v.back().getWidth() > 40 && v.back().getHeight() > 24 && v.size() < 5)
            v.push_back(v.back().rescaled((v.back().getWidth() + 1) / 2, (v.back().getHeight() + 1) / 2, juce::Graphics::highResamplingQuality));
    }
    return v;
}
static void drawPart(juce::Graphics &g, const juce::String &resource, juce::Rectangle<float> r)
{
    const auto &v = part(resource);
    const float want = r.getWidth() * g.getInternalContext().getPhysicalPixelScaleFactor();
    size_t k = 0;
    while (k + 1 < v.size() && (float)v[k + 1].getWidth() >= want * 0.98f) k++;
    g.setOpacity(1.0f);
    g.setImageResamplingQuality(juce::Graphics::highResamplingQuality);
    g.drawImage(v[k], r, juce::RectanglePlacement::stretchToFit);
}
static juce::uint32 placeSeed(juce::Point<float> p) { return ((juce::uint32)(int)p.x * 73856093u) ^ ((juce::uint32)(int)p.y * 19349663u); }
void drawBareSteel(juce::Graphics &g, juce::Rectangle<float> r)
{
    /* the chassis where it has no section (under the name), laid edge to edge */
    const auto &i = part("chassis_jpg")[0];
    const float q = (float)i.getWidth() / 1714.0f;
    const auto src = juce::Rectangle<float>(26, 130, 226, 196) * q;
    int k = 0;
    for (float y = r.getY(); y < r.getBottom(); y += 196.0f, k++)
        for (float x = r.getX() - (float)(k % 3) * 70.0f; x < r.getRight(); x += 226.0f)
            g.drawImage(i, (int)x, (int)y, 227, 197, (int)src.getX(), (int)src.getY(), (int)src.getWidth(), (int)src.getHeight());
}
void drawGlassOver(juce::Graphics &g, juce::Rectangle<float> r)
{
    using namespace juce;
    Graphics::ScopedSaveState s(g);
    Path p;
    p.addRoundedRectangle(r, 6.0f);
    g.reduceClipRegion(p);
    /* the lamp, soft and out of focus in the glass; the bezel's shadow along the top and left */
    ColourGradient l(Colours::transparentWhite, r.getX(), r.getY(), Colours::transparentWhite, r.getX() + r.getHeight() * 1.9f, r.getY() + r.getHeight() * 1.1f, false);
    l.addColour(0.30, Colours::white.withAlpha(0.012f));
    l.addColour(0.48, Colours::white.withAlpha(0.060f));
    l.addColour(0.66, Colours::white.withAlpha(0.012f));
    g.setGradientFill(l);
    g.fillRect(r);
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.030f), 0, r.getY(), Colours::transparentWhite, 0, r.getCentreY(), false));
    g.fillRect(r);
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.65f), 0, r.getY(), Colours::transparentBlack, 0, r.getY() + 7.0f, false));
    g.fillRect(r.withHeight(7.0f));
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(0.5f), r.getX(), 0, Colours::transparentBlack, r.getX() + 6.0f, 0, false));
    g.fillRect(r.withWidth(6.0f));
}
/* dust between the parts, a few scratches and fingerprints: on the steel only (the parts are drawn over it) */
static void wearOriginal(juce::Graphics &g, juce::Rectangle<float> r)
{
    using namespace juce;
    Random rnd(2611);
    const float W = r.getWidth(), H = r.getHeight();
    for (int i = 0; i < 9; i++) {
        const float cx = rnd.nextFloat() * W, cy = rnd.nextFloat() * H, a = rnd.nextFloat() * 3.0f;
        Path f;
        for (int k = 1; k < 9; k++) f.addEllipse(-(float)k * 1.5f, -(float)k * 2.0f, (float)k * 3.0f, (float)k * 4.0f);
        g.setColour(Colours::white.withAlpha(0.022f));
        g.strokePath(f, PathStrokeType(0.6f), AffineTransform::rotation(a).translated(cx, cy));
    }
    for (int i = 0; i < 26; i++) {
        const float x = rnd.nextFloat() * W, y = rnd.nextFloat() * H, len = 5.0f + rnd.nextFloat() * rnd.nextFloat() * 60.0f, an = (rnd.nextFloat() - 0.5f) * 2.4f;
        g.setColour(Colours::white.withAlpha(0.05f + 0.09f * rnd.nextFloat()));
        g.drawLine(x, y, x + std::cos(an) * len, y + std::sin(an) * len, 0.4f);
    }
    for (int i = 0; i < 1100; i++) {
        const float x = rnd.nextFloat() * W, y = std::pow(rnd.nextFloat(), 0.75f) * H, sz = 0.35f + rnd.nextFloat() * rnd.nextFloat() * 1.3f;
        g.setColour(Colour(0xffcfcbc2).withAlpha(0.07f + 0.24f * rnd.nextFloat()));
        g.fillEllipse(x, y, sz, sz * (0.7f + 0.5f * rnd.nextFloat()));
    }
    for (int i = 0; i < 16; i++) {
        const float x = rnd.nextFloat() * W, y = std::pow(rnd.nextFloat(), 0.6f) * H, a = rnd.nextFloat() * 6.28f, b = a + rnd.nextFloat() * 1.6f - 0.8f, len = 3.0f + rnd.nextFloat() * 7.0f;
        Path f;
        f.startNewSubPath(x, y);
        f.quadraticTo(x + std::cos(a) * len, y + std::sin(a) * len, x + (std::cos(a) + std::cos(b)) * len, y + (std::sin(a) + std::sin(b)) * len);
        g.setColour(Colour(0xffd8d6d0).withAlpha(0.12f + 0.12f * rnd.nextFloat()));
        g.strokePath(f, PathStrokeType(0.4f));
    }
}
void drawPanel(juce::Graphics &g, juce::Rectangle<float> r, float)
{
    using namespace juce;
    if (skin == Skin::original) {
        g.setImageResamplingQuality(Graphics::highResamplingQuality);
        g.setOpacity(1.0f);
        g.drawImage(part("chassis_jpg")[0], r, RectanglePlacement::stretchToFit);
        return;
    }
    if (steelSkin()) {                   /* dark graphite steel (ACID: anthracite), lighter where the light falls */
        bool a = skin == Skin::acid;
        g.setGradientFill(ColourGradient(a ? Colour(0xff484a50) : Colour(0xff4a4f55), r.getX(), r.getY(), a ? Colour(0xff1e1f22) : Colour(0xff15171a), r.getRight(), r.getBottom(), false));
        g.fillRect(r);
        return;
    }
    if (skin == Skin::y2k) {             /* violet plastic, hot in the top left */
        ColourGradient v(Colour(0xffb062ff), r.getX() + r.getWidth() * 0.1f, r.getY(), Colour(0xff10021e), r.getRight(), r.getBottom(), false);
        v.addColour(0.35, Colour(0xff6a22c8));
        v.addColour(0.7, Colour(0xff2c0a5c));
        g.setGradientFill(v);
        g.fillRect(r);
        return;
    }
    /* translucent aqua plastic, as a late-90s computer's case: deep sea blue, lighter where the light comes in */
    ColourGradient sea(Colour(0xff2fd0ea), r.getX() + r.getWidth() * 0.1f, r.getY(), Colour(0xff241452), r.getRight(), r.getBottom(), false);
    sea.addColour(0.35, Colour(0xff0f7ea6));
    sea.addColour(0.7, Colour(0xff123c78));
    g.setGradientFill(sea);
    g.fillRect(r);
}
/* light through water: a tileable net of bright caustic lines */
static const juce::Image &caustics()
{
    auto &img = get().grain[300];
    if (img.isNull()) {
        const int n = 320;
        img = juce::Image(juce::Image::ARGB, n, n, true, juce::SoftwareImageType());
        juce::Image::BitmapData bd(img, juce::Image::BitmapData::writeOnly);
        const float tau = juce::MathConstants<float>::twoPi;
        for (int y = 0; y < n; y++)
            for (int x = 0; x < n; x++) {
                float px = (float)x / (float)n * tau, py = (float)y / (float)n * tau;
                float ix = px, iy = py, c = 1.0f;
                for (int k = 1; k <= 5; k++) {
                    float t = 0.4f * (float)k;
                    float nx = px + std::cos(t - ix) + std::sin(t + iy), ny = py + std::sin(t - iy) + std::cos(t + ix);
                    ix = nx; iy = ny;
                    float d = std::sqrt(juce::square(std::sin(ix + t) / 0.012f) + juce::square(std::cos(iy + t) / 0.012f));
                    c += 1.0f / juce::jmax(0.001f, d);
                }
                c /= 5.0f;
                float v = juce::jlimit(0.0f, 1.0f, std::pow(juce::jmax(0.0f, 1.17f - std::pow(c, 1.4f)), 8.0f));
                bd.setPixelColour(x, y, juce::Colour::fromFloatRGBA(0.85f, 1.0f, 1.0f, v * 0.38f));
            }
    }
    return img;
}
void drawMetal(juce::Graphics &g, juce::Rectangle<float> r, float density)
{
    using namespace juce;
    get().density = density;
    if (skin == Skin::original) return;                  /* (its chassis has its own) */
    /* the coat's large tone differences, stretched soft over the whole panel */
    g.setOpacity(1.0f);
    g.setImageResamplingQuality(Graphics::highResamplingQuality);
    g.drawImage(mottle(), r, RectanglePlacement::stretchToFit);
    /* its relief: orange peel over the brushing, one texel a screen pixel */
    const Image &gr = grain(density);
    float tile = (float)gr.getWidth() / juce::jmax(0.5f, density);
    {
        Graphics::ScopedSaveState s(g);
        g.reduceClipRegion(r.toNearestInt());
        g.setOpacity(0.06f);
        for (float y = r.getY(); y < r.getBottom(); y += tile)
            for (float x = r.getX(); x < r.getRight(); x += tile)
                g.drawImage(gr, Rectangle<float>(x, y, tile, tile), RectanglePlacement::stretchToFit);
        g.setOpacity(1.0f);
    }
    if (steelSkin()) {
        /* (the brushing, strong for contrast) */
        const Image &gb = grain(density);
        float tb = (float)gb.getWidth() / juce::jmax(0.5f, density);
        Graphics::ScopedSaveState s2(g);
        g.reduceClipRegion(r.toNearestInt());
        g.setOpacity(0.9f);
        for (float y = r.getY(); y < r.getBottom(); y += tb)
            for (float x = r.getX(); x < r.getRight(); x += tb)
                g.drawImage(gb, Rectangle<float>(x, y, tb, tb), RectanglePlacement::stretchToFit);
        return;
    }
    if (skin == Skin::y2k) {
        /* chrome swooshes across the violet */
        for (int k = 0; k < 3; k++) {
            Path sw;
            float y0 = r.getY() + r.getHeight() * (0.18f + 0.3f * (float)k), dy = 90.0f + 40.0f * (float)k;
            sw.startNewSubPath(r.getX() - 20, y0 + dy);
            sw.cubicTo(r.getX() + r.getWidth() * 0.3f, y0 - dy, r.getX() + r.getWidth() * 0.6f, y0 + dy * 1.4f, r.getRight() + 20, y0 - dy * 0.4f);
            ColourGradient ch(Colours::white.withAlpha(0.35f), 0, y0 - dy, Colour(0xffff6ae0).withAlpha(0.18f), 0, y0 + dy, false);
            g.setGradientFill(ch);
            g.strokePath(sw, PathStrokeType(10.0f - 2.5f * (float)k, PathStrokeType::curved, PathStrokeType::rounded));
            g.setColour(Colours::white.withAlpha(0.5f));
            g.strokePath(sw, PathStrokeType(1.2f), AffineTransform::translation(0, -3.0f + (float)k));
        }
    }
    /* the case's ribs, seen through the plastic */
    for (float x = r.getX() + 3.0f; x < r.getRight(); x += 6.0f) {
        g.setColour(Colours::white.withAlpha(0.025f));
        g.fillRect(x, r.getY(), 2.0f, r.getHeight());
        g.setColour(Colours::black.withAlpha(0.03f));
        g.fillRect(x + 2.0f, r.getY(), 1.0f, r.getHeight());
    }
    /* the light coming through water */
    {
        const Image &ca = caustics();
        float t = 420.0f;
        g.setOpacity(1.0f);
        for (float y = r.getY() - 37.0f; y < r.getBottom(); y += t)
            for (float x = r.getX() - 91.0f; x < r.getRight(); x += t)
                g.drawImage(ca, Rectangle<float>(x, y, t, t), RectanglePlacement::stretchToFit);
    }
    /* bubbles held in the plastic */
    Random rnd(808);
    for (int i = 0; i < 70; i++) {
        float x = r.getX() + rnd.nextFloat() * r.getWidth(), y = r.getY() + rnd.nextFloat() * r.getHeight();
        float rad = 1.2f + std::pow(rnd.nextFloat(), 3.0f) * 9.0f;
        g.setColour(Colour(0xffbff8ff).withAlpha(0.10f));
        g.fillEllipse(x - rad, y - rad, rad * 2, rad * 2);
        g.setColour(Colour(0xffdffcff).withAlpha(0.35f));
        g.drawEllipse(x - rad, y - rad, rad * 2, rad * 2, juce::jmax(0.5f, rad * 0.12f));
        g.setColour(Colours::white.withAlpha(0.7f));
        g.fillEllipse(x - rad * 0.55f, y - rad * 0.6f, rad * 0.45f, rad * 0.35f);
    }
}
void drawSurface(juce::Graphics &g, juce::Rectangle<float> r, float)
{
    using namespace juce;
    if (skin == Skin::original) { wearOriginal(g, r); return; }
    float W = r.getWidth(), H = r.getHeight();
    Random rnd(4711);
    {
        /* brushed metal reflects in soft bands across its stroke */
        ColourGradient bands(Colours::transparentWhite, r.getX(), r.getY(), Colours::transparentWhite, r.getX(), r.getBottom(), false);
        bands.addColour(0.18, Colours::white.withAlpha(0.025f));
        bands.addColour(0.33, Colours::transparentWhite);
        bands.addColour(0.62, Colours::white.withAlpha(0.015f));
        bands.addColour(0.8, Colours::transparentWhite);
        g.setGradientFill(bands);
        g.fillRect(r);
    }
    /* old fingerprints and wiping marks: large, very faint, a little greasy (brighter in the light) */
    for (int i = 0; i < 16; i++) {
        float cx = r.getX() + rnd.nextFloat() * W, cy = r.getY() + rnd.nextFloat() * H, rad = 22.0f + rnd.nextFloat() * 70.0f;
        g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.025f + rnd.nextFloat() * 0.02f), cx, cy, Colours::transparentWhite, cx + rad, cy, true));
        g.fillEllipse(cx - rad, cy - rad * 0.65f, rad * 2, rad * 1.3f);
        /* a print's ridges */
        if (i % 3 == 0)
            for (int k = 1; k < 9; k++) {
                g.setColour(Colours::white.withAlpha(0.018f));
                g.drawEllipse(cx - k * 1.8f, cy - k * 2.2f, k * 3.6f, k * 4.4f, 0.5f);
            }
    }
    /* fine scratches, mostly along the brushing, each with its dark lower edge */
    for (int i = 0; i < 70; i++) {
        float x = r.getX() + rnd.nextFloat() * W, y = r.getY() + rnd.nextFloat() * H;
        float len = 5.0f + rnd.nextFloat() * rnd.nextFloat() * 70.0f, ang = (rnd.nextFloat() - 0.5f) * (rnd.nextFloat() < 0.7f ? 0.2f : 3.0f);
        float x2 = x + std::cos(ang) * len, y2 = y + std::sin(ang) * len, a = 0.03f + rnd.nextFloat() * 0.07f;
        g.setColour(Colours::black.withAlpha(a * 0.8f));
        g.drawLine(x + 0.4f, y + 0.6f, x2 + 0.4f, y2 + 0.6f, 0.45f);
        g.setColour(Colours::white.withAlpha(a));
        g.drawLine(x, y, x2, y2, 0.35f + rnd.nextFloat() * 0.25f);
    }
    /* dust: specks sitting on the surface (a soft shadow to the bottom right, a lit top), more low down and along
     * the edges; a few fibres */
    for (int i = 0; i < 1800; i++) {
        float x = r.getX() + rnd.nextFloat() * W;
        float y = r.getY() + std::pow(rnd.nextFloat(), 0.65f) * H;
        if (rnd.nextFloat() < 0.2f)
            x = rnd.nextBool() ? r.getX() + rnd.nextFloat() * 30.0f : r.getRight() - rnd.nextFloat() * 30.0f;
        float sz = 0.3f + rnd.nextFloat() * rnd.nextFloat() * rnd.nextFloat() * 2.6f;
        float a = 0.10f + rnd.nextFloat() * 0.35f;
        if (sz > 0.9f) {
            g.setColour(Colours::black.withAlpha(a * 0.45f));
            g.fillEllipse(x - sz * 0.5f + sz * 0.35f, y - sz * 0.5f + sz * 0.5f, sz * 1.1f, sz * 1.1f);
        }
        bool light = rnd.nextFloat() < 0.82f;
        g.setColour((light ? Colour(0xffd9d6ce) : Colour(0xff151412)).withAlpha(a));
        g.fillEllipse(x - sz * 0.5f, y - sz * 0.5f, sz, sz * (0.7f + rnd.nextFloat() * 0.6f));
    }
    for (int i = 0; i < 34; i++) {
        float x = r.getX() + rnd.nextFloat() * W, y = r.getY() + std::pow(rnd.nextFloat(), 0.6f) * H;
        Path f;
        f.startNewSubPath(x, y);
        f.cubicTo(x + rnd.nextFloat() * 14 - 7, y + rnd.nextFloat() * 14 - 7, x + rnd.nextFloat() * 24 - 12, y + rnd.nextFloat() * 24 - 12,
                  x + rnd.nextFloat() * 30 - 15, y + rnd.nextFloat() * 30 - 15);
        g.setColour(Colours::black.withAlpha(0.12f));
        g.strokePath(f, PathStrokeType(0.5f), AffineTransform::translation(0.5f, 0.7f));
        g.setColour(Colour(0xffd8d6d0).withAlpha(0.14f + rnd.nextFloat() * 0.14f));
        g.strokePath(f, PathStrokeType(0.45f));
    }
    /* the light: a broad soft pool from the top left, the satin sheen of a softbox across the panel, the far corners
     * falling off */
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.08f), r.getX() + W * 0.2f, r.getY() - H * 0.12f, Colours::transparentWhite,
                                     r.getX() + W * 0.95f, r.getY() + H * 0.95f, true));
    g.fillRect(r);
    {
        ColourGradient sheen(Colours::transparentWhite, r.getX(), r.getY() + H * 0.05f, Colours::transparentWhite, r.getX() + W * 0.55f, r.getY() + H * 0.95f, false);
        sheen.addColour(0.42, Colours::white.withAlpha(0.0f));
        sheen.addColour(0.52, Colours::white.withAlpha(0.03f));
        sheen.addColour(0.60, Colours::white.withAlpha(0.0f));
        g.setGradientFill(sheen);
        g.fillRect(r);
    }
    g.setGradientFill(ColourGradient(Colours::transparentBlack, r.getCentreX(), r.getCentreY(), Colours::black.withAlpha(0.38f),
                                     r.getX() - W * 0.05f, r.getY() - H * 0.05f, true));
    g.fillRect(r);
    /* the panel's bevelled edge */
    g.setColour(Colours::white.withAlpha(0.2f));
    g.drawLine(r.getX(), r.getY() + 0.5f, r.getRight(), r.getY() + 0.5f, 1.0f);
    g.drawLine(r.getX() + 0.5f, r.getY(), r.getX() + 0.5f, r.getBottom(), 1.0f);
    g.setColour(Colours::black.withAlpha(0.55f));
    g.drawLine(r.getX(), r.getBottom() - 0.5f, r.getRight(), r.getBottom() - 0.5f, 1.5f);
    g.drawLine(r.getRight() - 0.5f, r.getY(), r.getRight() - 0.5f, r.getBottom(), 1.5f);
}
static void drawWellMetal(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &title)
{
    using namespace juce;
    /* a black inlay pressed into the steel, a fine light line around it, the title in white */
    g.setColour(Colours::black.withAlpha(0.5f));
    g.fillRoundedRectangle(r.translated(1.5f, 2.5f), 4.0f);
    const bool acid = skin == Skin::acid;
    g.setGradientFill(ColourGradient(acid ? Colour(0xff26282b) : Colour(0xff1a1c1f), r.getX(), r.getY(), acid ? Colour(0xff141517) : Colour(0xff08090a), r.getX(), r.getBottom(), false));
    g.fillRoundedRectangle(r, 4.0f);
    g.setColour(acid ? Colour(0xff55585e) : Colour(0xffb8c0c8));
    g.drawRoundedRectangle(r.reduced(0.5f), 4.0f, 1.2f);
    g.setColour(Colours::black.withAlpha(0.7f));
    g.drawRoundedRectangle(r.reduced(2.0f), 3.0f, 1.0f);
    if (title.isNotEmpty()) {
        auto band = r.withHeight(30.0f).reduced(16.0f, 5.0f);
        g.setFont(font(Face::heavy, 17.0f).withExtraKerningFactor(0.14f));
        g.setColour(acid ? col::title : Colours::white);
        g.drawText(title, band, Justification::centredLeft, false);
        int tw = GlyphArrangement::getStringWidthInt(g.getCurrentFont(), title);
        g.setColour(acid ? col::title.withAlpha(0.5f) : Colour(0xffb8c0c8));
        g.fillRect(Rectangle<float>(band.getX() + (float)tw + 10.0f, band.getCentreY(), r.getRight() - band.getX() - (float)tw - 30.0f, 1.2f));
    }
}
void drawWell(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &title)
{
    using namespace juce;
    if (skin == Skin::original) {                        /* (the well is in the chassis: its title in the pressed strip) */
        g.setFont(font(Face::heavy, 17.0f).withExtraKerningFactor(0.08f));
        g.setColour(col::title);
        g.drawText(title, Rectangle<float>(r.getX() + 9, r.getY() + 6, r.getWidth() - 18, 21), Justification::centred, false);
        return;
    }
    if (steelSkin()) { drawWellMetal(g, r, title); return; }
    const bool y2k = skin == Skin::y2k;
    /* a pool of deeper water poured into the plastic: soft corners, its top edge a slow wave, a glassy rim */
    Path p;
    {
        float rad = y2k ? 36.0f : 24.0f, amp = y2k ? 9.0f : 5.0f;
        float ph = r.getX() * 0.031f + r.getY() * 0.017f;
        p.startNewSubPath(r.getX(), r.getY() + rad);
        p.quadraticTo(r.getX(), r.getY(), r.getX() + rad, r.getY());
        for (float x = r.getX() + rad; x <= r.getRight() - rad; x += 6.0f)
            p.lineTo(x, r.getY() + amp * std::sin((x - r.getX()) * 0.045f + ph) * std::sin((x - r.getX()) / (r.getWidth()) * 3.14159f));
        p.lineTo(r.getRight() - rad, r.getY());
        p.quadraticTo(r.getRight(), r.getY(), r.getRight(), r.getY() + rad);
        p.lineTo(r.getRight(), r.getBottom() - rad);
        p.quadraticTo(r.getRight(), r.getBottom(), r.getRight() - rad, r.getBottom());
        p.lineTo(r.getX() + rad, r.getBottom());
        p.quadraticTo(r.getX(), r.getBottom(), r.getX(), r.getBottom() - rad);
        p.closeSubPath();
    }
    /* its shadow in the plastic */
    g.setColour(Colour(0xff001018).withAlpha(0.55f));
    g.fillPath(p, AffineTransform::translation(2.0f, 4.0f));
    ColourGradient deep(y2k ? Colour(0xe8381070) : Colour(0xb0127aa8), r.getX(), r.getY(), y2k ? Colour(0xf60c0218) : Colour(0xe0140e48), r.getX(), r.getBottom(), false);
    g.setGradientFill(deep);
    g.fillPath(p);
    {
        Graphics::ScopedSaveState s(g);
        g.reduceClipRegion(p);
        /* light falling into it from the top, the caustics on its floor */
        Colour lightIn = y2k ? Colour(0xffff6ae0) : Colour(0xff30d8ff);
        g.setGradientFill(ColourGradient(lightIn.withAlpha(y2k ? 0.2f : 0.33f), r.getX(), r.getY(), lightIn.withAlpha(0.0f), r.getX(), r.getY() + 120.0f, false));
        g.fillRect(r);
        g.setOpacity(y2k ? 0.12f : 0.5f);
        const Image &ca = caustics();
        for (float y = r.getY() - 53.0f; y < r.getBottom(); y += 300.0f)
            for (float x = r.getX() - 17.0f; x < r.getRight(); x += 300.0f)
                g.drawImage(ca, Rectangle<float>(x, y, 300.0f, 300.0f), RectanglePlacement::stretchToFit);
        g.setOpacity(1.0f);
        /* the glass edge glowing from inside */
        g.setColour(y2k ? Colour(0x88ff4fd8) : Colour(0x6650e8ff));
        g.strokePath(p, PathStrokeType(y2k ? 9.0f : 6.0f));
    }
    /* the rim: a bright wet highlight on top, darker below */
    g.setGradientFill(ColourGradient(Colour(0xfff0ffff), r.getX(), r.getY(), Colour(0xff0a5068), r.getX(), r.getBottom(), false));
    g.strokePath(p, PathStrokeType(1.6f));
    if (title.isNotEmpty()) {
        /* the title: fat, leaning, white with an aqua glow */
        auto band = r.withHeight(30.0f).reduced(16.0f, 5.0f);
        Graphics::ScopedSaveState ss(g);
        g.setFont(font(Face::heavy, 18.0f).withExtraKerningFactor(0.10f));
        float sh = -0.22f;
        g.addTransform(AffineTransform::shear(sh, 0.0f).translated(-sh * band.getCentreY(), 0.0f));
        g.setColour((y2k ? Colour(0xffff2fd0) : Colour(0xff28d8ff)).withAlpha(0.5f));
        for (int k = 0; k < 8; k++)
            g.drawText(title, band.translated(std::cos((float)k * 0.785f) * 1.8f, std::sin((float)k * 0.785f) * 1.8f), Justification::centredLeft, false);
        g.setColour(Colours::black.withAlpha(0.5f));
        g.drawText(title, band.translated(1.0f, 1.5f), Justification::centredLeft, false);
        g.setColour(Colours::white);
        g.drawText(title, band, Justification::centredLeft, false);
    }
}

/* ------------------------------------------------------------------------------- the knob --- */
/* a knob lit from the top left: its soft shadow to the bottom right, the black knurled skirt (its ridges catching the
 * light on the lit side), the spun aluminium cap (fine concentric turning, the bow-tie reflection a spun surface
 * shows, a chamfered rim) */
static void paintKnob(juce::Graphics &g, juce::Rectangle<float> r)
{
    using namespace juce;
    auto c = r.getCentre();
    float R = r.getWidth() * 0.5f;
    /* the shadow: tight and dark where it meets the panel, wide and faint further out */
    g.setColour(Colours::black.withAlpha(0.45f));
    g.fillEllipse(r.translated(R * 0.03f, R * 0.06f).expanded(R * 0.01f));
    for (int i = 0; i < 10; i++) {
        float e = R * (0.02f + 0.045f * (float)i);
        g.setColour(Colours::black.withAlpha(0.06f));
        g.fillEllipse(r.translated(R * 0.07f, R * 0.12f).expanded(e));
    }
    /* the skirt */
    Colour sk = steelSkin() ? Colour(0xff3a3c40) : skin == Skin::y2k ? Colour(0xff7a3ab0) : Colour(0xff2b6f86);
    g.setGradientFill(ColourGradient(sk, c.x - R * 0.6f, c.y - R * 0.6f, Colour(0xff040306), c.x + R * 0.7f, c.y + R * 0.8f, false));
    g.fillEllipse(r);
    for (int i = 0; i < 60; i++) {
        float a = (float)i / 60.0f * MathConstants<float>::twoPi;
        float lit = 0.5f + 0.5f * std::cos(a + 2.35f);
        float s = std::sin(a), co = std::cos(a);
        g.setColour(Colours::white.withAlpha(0.05f + 0.22f * lit * lit));
        g.drawLine(c.x + co * R * 0.84f, c.y + s * R * 0.84f, c.x + co * R * 0.985f, c.y + s * R * 0.985f, juce::jmax(0.6f, R * 0.025f));
    }
    g.setColour(Colours::black.withAlpha(0.6f));
    g.drawEllipse(r.reduced(0.5f), 1.0f);
    /* the cap */
    float rc = R * 0.76f;
    auto cap = Rectangle<float>(c.x - rc, c.y - rc, rc * 2, rc * 2);
    g.setColour(Colours::black.withAlpha(0.5f));
    g.fillEllipse(cap.expanded(1.6f).translated(0.6f, 1.0f));
    /* the reflection of a spun surface: bright along one axis, dark across it */
    const int NW = 144;
    for (int i = 0; i < NW; i++) {
        float a0 = (float)i / NW * MathConstants<float>::twoPi, a1 = (float)(i + 1) / NW * MathConstants<float>::twoPi + 0.01f;
        float am = 0.5f * (a0 + a1);
        float refl = 0.5f + 0.5f * std::cos(2.0f * (am - 0.7f));
        refl = refl * refl;
        float side = 0.5f + 0.5f * std::cos(am + 2.3f);          /* (the lit half a little brighter) */
        float v = steelSkin() ? 0.50f + 0.40f * refl + 0.08f * side : 0.55f + 0.35f * refl + 0.08f * side;
        Path w;
        w.addPieSegment(cap, a0, a1, 0.0f);
        g.setColour(Colour::fromFloatRGBA(v * 0.86f, v * 0.97f, v, 1.0f));
        g.fillPath(w);
    }
    /* liquid chrome: the room mirrored in it - bright sky on top, the dark horizon, blue water below (METAL: plain
     * spun aluminium; Y2K: the room is violet) */
    if (!steelSkin()) {
        const bool v = skin == Skin::y2k;
        ColourGradient env(Colour(0xddf4fdff), cap.getX(), cap.getY(), v ? Colour(0xccf0a8f0) : Colour(0xcc9fe4f5), cap.getX(), cap.getBottom(), false);
        env.addColour(0.40, v ? Colour(0xbbc8a8e0) : Colour(0xbb9cc8d8));
        env.addColour(0.50, v ? Colour(0xee240838) : Colour(0xee0b2a38));
        env.addColour(0.58, v ? Colour(0xcc7a2aa8) : Colour(0xcc1d6a86));
        g.setGradientFill(env);
        g.fillEllipse(cap);
        g.setColour(Colours::white.withAlpha(0.85f));
        g.fillEllipse(cap.getX() + rc * 0.45f, cap.getY() + rc * 0.18f, rc * 0.55f, rc * 0.28f);
    }
    /* the turning: fine concentric rings */
    Random rnd(11);
    for (float rr = rc * 0.08f; rr < rc; rr += juce::jmax(0.7f, rc / 46.0f)) {
        bool lightRing = rnd.nextBool();
        g.setColour((lightRing ? Colours::white : Colours::black).withAlpha(0.025f + rnd.nextFloat() * 0.05f));
        g.drawEllipse(c.x - rr, c.y - rr, rr * 2, rr * 2, 0.6f);
    }
    /* a life of use: fine circular scuffs and a few straight scratches on the aluminium */
    for (int i = 0; i < 46; i++) {
        float rr = rc * (0.15f + 0.8f * rnd.nextFloat()), a0 = rnd.nextFloat() * MathConstants<float>::twoPi, span = 0.1f + rnd.nextFloat() * 0.6f;
        Path arc;
        arc.addCentredArc(c.x, c.y, rr, rr, 0.0f, a0, a0 + span, true);
        g.setColour((rnd.nextFloat() < 0.6f ? Colours::white : Colours::black).withAlpha(0.05f + rnd.nextFloat() * 0.08f));
        g.strokePath(arc, PathStrokeType(juce::jmax(0.4f, rc * 0.008f)));
    }
    for (int i = 0; i < 6; i++) {
        float a = rnd.nextFloat() * MathConstants<float>::twoPi, d = rnd.nextFloat() * rc * 0.6f, len = rc * (0.15f + 0.3f * rnd.nextFloat());
        float x = c.x + std::cos(a) * d, y = c.y + std::sin(a) * d, b = rnd.nextFloat() * 3.0f;
        g.setColour(Colours::white.withAlpha(0.12f));
        g.drawLine(x, y, x + std::cos(b) * len, y + std::sin(b) * len, 0.5f);
    }
    /* the metal's own fine grain */
    for (int i = 0; i < (int)(rc * rc * 0.35f); i++) {
        float a = rnd.nextFloat() * MathConstants<float>::twoPi, d = std::sqrt(rnd.nextFloat()) * rc * 0.97f;
        g.setColour((rnd.nextBool() ? Colours::white : Colours::black).withAlpha(0.05f + rnd.nextFloat() * 0.06f));
        g.fillRect(c.x + std::cos(a) * d, c.y + std::sin(a) * d, 0.7f, 0.7f);
    }
    /* a soft overall light from the top left, the rim's chamfer */
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.22f), cap.getX(), cap.getY(), Colours::black.withAlpha(0.18f), cap.getRight(), cap.getBottom(), false));
    g.fillEllipse(cap);
    /* the chrome ring around the cap */
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(0.95f), cap.getX(), cap.getY(), Colour(0xff3c3f43), cap.getRight(), cap.getBottom(), false));
    g.drawEllipse(cap.reduced(0.6f), juce::jmax(1.4f, rc * 0.075f));
    g.setColour(Colours::black.withAlpha(0.18f));
    g.fillEllipse(c.x - rc * 0.05f, c.y - rc * 0.05f, rc * 0.1f, rc * 0.1f);
}
void drawKnobBody(juce::Graphics &g, juce::Rectangle<float> r)
{
    if (skin == Skin::original) {                        /* (four of them, no two neighbours the same) */
        static const char *const K[4] = {"knob0_png", "knob1_png", "knob2_png", "knob3_png"};
        const auto c = r.getCentre();
        drawPart(g, K[((int)(c.x / 97.0f) + 2 * (int)(c.y / 160.0f)) & 3], r.withSizeKeepingCentre(r.getWidth() * 1.55f, r.getHeight() * 1.55f));
        return;
    }
    float sc = g.getInternalContext().getPhysicalPixelScaleFactor();
    int key = (int)std::lround(r.getWidth() * sc);
    auto &cache = get().knob;
    auto it = cache.find(key);
    const int pad = juce::jmax(6, key / 4);
    if (it == cache.end()) {
        int n = key + 2 * pad;
        juce::Image made(juce::Image::ARGB, n, n, true, juce::SoftwareImageType());
        {
            juce::Graphics kg(made);
            paintKnob(kg, juce::Rectangle<float>((float)pad, (float)pad, (float)key, (float)key));
        }
        it = cache.emplace(key, made).first;
    }
    const juce::Image &img = it->second;
    float px = r.getWidth() / (float)key;
    g.setOpacity(1.0f);
    g.drawImage(img, juce::Rectangle<float>(r.getX() - pad * px, r.getY() - pad * px, img.getWidth() * px, img.getHeight() * px),
                juce::RectanglePlacement::stretchToFit);
}
void drawKnobPointer(juce::Graphics &g, juce::Rectangle<float> r, float pos, bool changed)
{
    using namespace juce;
    auto c = r.getCentre();
    float R = r.getWidth() * 0.5f;
    float a = (-0.75f + 1.5f * juce::jlimit(0.0f, 1.0f, pos)) * MathConstants<float>::pi;
    float s = std::sin(a), co = -std::cos(a);
    float w = juce::jmax(1.8f, R * 0.07f);
    if (skin == Skin::original) {
        /* a milled slot in the cap, black at the bottom, its lower edge bright; the white mark on the skirt */
        auto ln = [&](float a0, float a1, float dx, float dy, float t, Colour k) {
            Path p;
            p.startNewSubPath(c.x + s * R * a0 + dx, c.y + co * R * a0 + dy);
            p.lineTo(c.x + s * R * a1 + dx, c.y + co * R * a1 + dy);
            g.setColour(k);
            g.strokePath(p, PathStrokeType(t, PathStrokeType::curved, PathStrokeType::rounded));
        };
        ln(0.34f, 0.66f, 0.5f, 0.7f, w * 1.1f, Colours::white.withAlpha(0.55f));
        ln(0.34f, 0.66f, 0.0f, 0.0f, w * 1.1f, Colour(0xff101113));
        if (changed) {
            ln(0.34f, 0.66f, 0.0f, 0.0f, w * 1.9f, col::title.withAlpha(0.22f));
            ln(0.35f, 0.65f, 0.0f, 0.0f, w * 0.72f, col::title);
        }
        ln(0.865f, 0.965f, 0.0f, 0.0f, juce::jmax(1.6f, R * 0.06f), changed ? col::orangeLit : Colour(0xffe9ebee));
        return;
    }
    /* an engraved line: dark, with its lower edge catching light */
    /* a groove pressed into the chrome */
    g.setColour(Colours::white.withAlpha(0.6f));
    g.drawLine(c.x + s * R * 0.30f + 0.5f, c.y + co * R * 0.30f + 0.8f, c.x + s * R * 0.70f + 0.5f, c.y + co * R * 0.70f + 0.8f, w);
    g.setColour(Colour(0xff06202b));
    g.drawLine(c.x + s * R * 0.30f, c.y + co * R * 0.30f, c.x + s * R * 0.70f, c.y + co * R * 0.70f, w);
    if (changed) {                                       /* paint in the groove, and the light through it */
        g.setColour(col::blueLit.withAlpha(0.30f));
        g.drawLine(c.x + s * R * 0.28f, c.y + co * R * 0.28f, c.x + s * R * 0.73f, c.y + co * R * 0.73f, w * 2.4f);
        g.setColour(Colour(0xff06202b));
        g.drawLine(c.x + s * R * 0.28f, c.y + co * R * 0.28f, c.x + s * R * 0.73f, c.y + co * R * 0.73f, w * 1.7f);
        g.setColour(col::blueLit);
        g.drawLine(c.x + s * R * 0.31f, c.y + co * R * 0.31f, c.x + s * R * 0.70f, c.y + co * R * 0.70f, w * 1.15f);
    }
    g.setColour(changed ? col::blueLit : Colours::white.withAlpha(0.8f));
    g.drawLine(c.x + s * R * 0.84f, c.y + co * R * 0.84f, c.x + s * R * 0.98f, c.y + co * R * 0.98f, juce::jmax(1.4f, R * (changed ? 0.07f : 0.045f)));
}
void drawLedRing(juce::Graphics &g, juce::Point<float> c, float radius, float pos, bool bipolar, bool active)
{
    using namespace juce;
    const int N = 15;
    int lit = (int)std::lround(jlimit(0.0f, 1.0f, pos) * (N - 1));
    for (int i = 0; i < N; i++) {
        float a = (-0.75f + 1.5f * (float)i / (float)(N - 1)) * MathConstants<float>::pi;
        Point<float> p(c.x + std::sin(a) * radius, c.y - std::cos(a) * radius);
        bool on = active && (bipolar ? ((i >= 7 && i <= lit) || (i <= 7 && i >= lit)) : i <= lit);
        Path seg;
        seg.addRoundedRectangle(-2.2f, -4.0f, 4.4f, 8.0f, 1.6f);
        seg.applyTransform(AffineTransform::rotation(a).translated(p));
        if (on) {
            if (skin == Skin::original) {                /* (its light on the steel, running out softly) */
                g.setGradientFill(ColourGradient(col::blueLit.withAlpha(0.50f), p.x, p.y, col::blueLit.withAlpha(0.0f), p.x + 10.0f, p.y, true));
                g.fillEllipse(p.x - 10, p.y - 10, 20, 20);
            } else {
                g.setColour(col::blueLit.withAlpha(0.25f));
                g.fillEllipse(p.x - 6, p.y - 6, 12, 12);
            }
            g.setColour(col::whiteLit);
        } else
            g.setColour(col::ringOff);
        g.fillPath(seg);
        g.setColour(Colours::black.withAlpha(0.6f));
        g.strokePath(seg, PathStrokeType(0.6f));
    }
}

/* ----------------------------------------------------------------------------- the button --- */
void drawButton(juce::Graphics &g, juce::Rectangle<float> r, const juce::String &text, bool on, bool down, Lit kind,
                float textSize, bool dimLegend)
{
    using namespace juce;
    auto b = down ? r.translated(0.4f, 1.0f) : r;
    if (skin == Skin::original) {
        /* a moulded rubber cap, rendered at its size; on: lit from inside, its middle brightest, a little light on the steel */
        static const int SZ[14][2] = {{82, 32}, {60, 24}, {64, 32}, {48, 20}, {94, 32}, {200, 40}, {200, 32}, {60, 26}, {46, 30}, {46, 38}, {46, 34}, {46, 40}, {72, 44}, {88, 48}};
        int k = 0;
        float best = 1e9f;
        for (int i = 0; i < 14; i++) {
            const float d = std::fabs(r.getWidth() - (float)SZ[i][0]) + std::fabs(r.getHeight() - (float)SZ[i][1]);
            if (d < best) best = d, k = i;
        }
        const int v = (int)((placeSeed(r.getPosition()) >> 7) % (k == 13 ? 3u : 2u));
        const float qx = r.getWidth() / (float)SZ[k][0], qy = r.getHeight() / (float)SZ[k][1];
        const Colour lit = Colour(0xffa9d2ff);
        if (on) {                                        /* (runs out before the neighbours) */
            for (int i = 6; i > 0; i--) {
                g.setColour(lit.withAlpha(0.024f));
                g.fillRoundedRectangle(r.expanded((float)i * 1.5f), 5.0f + (float)i * 1.5f);
            }
        }
        drawPart(g, "btn" + String(SZ[k][0]) + "x" + String(SZ[k][1]) + "_" + String(v) + "_png",
                 r.expanded(14.0f * qx, 14.0f * qy).translated(0.0f, down ? 0.6f : 0.0f));
        auto cap = r.reduced(2.2f).translated(0.0f, down ? 0.6f : 0.0f);
        if (down) {
            g.setColour(Colours::black.withAlpha(0.28f));
            g.fillRoundedRectangle(cap, 3.6f);
        }
        if (on) {
            Graphics::ScopedSaveState ss(g);
            Path cp;
            cp.addRoundedRectangle(cap, 3.6f);
            g.reduceClipRegion(cp);
            const float a = text.isEmpty() ? 1.0f : 0.72f;
            ColourGradient in(Colour(0xffd6eaff).withAlpha(0.88f * a), 0, 0, Colour(0xff2f78d8).withAlpha(0.34f * a), 1.0f, 0, true);
            in.addColour(0.45, Colour(0xff7fb8ff).withAlpha(0.66f * a));
            FillType ft(in);
            ft.transform = AffineTransform::scale(cap.getWidth() * 0.62f, cap.getHeight() * 0.72f).translated(cap.getCentreX(), cap.getCentreY());
            g.setFillType(ft);
            g.fillRect(cap);
        }
        if (text.isNotEmpty()) {
            g.setFont(font(Face::heavy, printSize(textSize)));
            auto t = cap.reduced(1.5f, 0.0f).toNearestInt();
            if (on) {
                g.setColour(lit.withAlpha(0.20f));
                for (int i = 0; i < 8; i++)
                    g.drawFittedText(text, t.toFloat().translated(std::cos((float)i * 0.785f) * 1.4f, std::sin((float)i * 0.785f) * 1.4f).toNearestInt(), Justification::centred, 2, 0.75f);
            }
            g.setColour(on ? Colours::white : kind == Lit::orange ? col::orangeDim : Colour(0xffc2c5ca));
            g.drawFittedText(text, t, Justification::centred, 2, 0.75f);
        }
        return;
    }
    /* its shadow on the panel (light from the top left) */
    for (int i = 0; i < 5; i++) {
        g.setColour(Colours::black.withAlpha(down ? 0.05f : 0.08f));
        g.fillRoundedRectangle(r.translated(1.0f + i * 0.5f, 2.0f + i * 0.7f).expanded((float)i * 0.6f), 5.0f);
    }
    /* a drop of gel: smoky translucent when off, bright aqua when on; a glossy highlight on its top half, the
     * light it gathers glowing at its bottom */
    if (steelSkin()) {
        /* black rubber in a steel bezel; on, its legend lights white (ACID: acid green) */
        const Colour on2 = skin == Skin::acid ? col::orangeLit : Colours::white;
        g.setGradientFill(ColourGradient(Colour(0xff6a6e73), b.getX(), b.getY(), Colour(0xff050506), b.getRight(), b.getBottom(), false));
        g.fillRoundedRectangle(b, 4.0f);
        auto fc = b.reduced(1.8f);
        g.setGradientFill(ColourGradient(Colour(0xff2c2d30), fc.getX(), fc.getY(), Colour(0xff121315), fc.getX(), fc.getBottom(), false));
        g.fillRoundedRectangle(fc, 3.0f);
        if (on) {
            g.setColour(on2.withAlpha(text.isEmpty() ? 0.55f : 0.10f));
            g.fillRoundedRectangle(fc.reduced(1.0f), 2.5f);
        }
        if (text.isNotEmpty()) {
            g.setFont(font(Face::heavy, printSize(textSize)));
            if (on) {
                g.setColour(on2.withAlpha(0.3f));
                g.drawFittedText(text, fc.translated(0.8f, 0).toNearestInt(), Justification::centred, 2, 0.8f);
                g.drawFittedText(text, fc.translated(-0.8f, 0).toNearestInt(), Justification::centred, 2, 0.8f);
            }
            g.setColour(on ? on2 : (dimLegend ? Colour(0xffa9afb5) : Colour(0xffd8dde1)));
            g.drawFittedText(text, fc.toNearestInt(), Justification::centred, 2, 0.8f);
        }
        return;
    }
    const bool y2k = skin == Skin::y2k;
    float rad = juce::jmin(b.getHeight() * 0.5f, 11.0f);
    Colour top = on ? (y2k ? Colour(0xffff7ae6) : Colour(0xff4fe4ff)) : (y2k ? Colour(0xfff4f2fa) : Colour(0xff2f5d6e)),
           bot = on ? (y2k ? Colour(0xffa0108a) : Colour(0xff0570a0)) : (y2k ? Colour(0xff8a84a0) : Colour(0xff0a1f29));
    g.setColour(Colour(0xff00141c).withAlpha(0.8f));
    g.fillRoundedRectangle(b.expanded(1.2f), rad + 1.2f);
    g.setGradientFill(ColourGradient(top, b.getX(), b.getY(), bot, b.getX(), b.getBottom(), false));
    g.fillRoundedRectangle(b, rad);
    g.setGradientFill(ColourGradient((on ? (y2k ? Colour(0xffffd0f6) : Colour(0xffb8f6ff)) : (y2k ? Colour(0xffffffff) : Colour(0xff3fb8d8))).withAlpha(on ? 0.9f : 0.45f), b.getCentreX(), b.getBottom(),
                                     Colours::transparentWhite, b.getCentreX(), b.getCentreY(), false));
    g.fillRoundedRectangle(b.reduced(1.5f), rad - 1.0f);
    auto gloss = b.reduced(3.0f, 2.0f).withHeight(b.getHeight() * 0.42f);
    g.setGradientFill(ColourGradient(Colours::white.withAlpha(on ? 0.85f : 0.55f), gloss.getX(), gloss.getY(), Colours::white.withAlpha(0.05f),
                                     gloss.getX(), gloss.getBottom(), false));
    g.fillRoundedRectangle(gloss, juce::jmax(2.0f, rad - 2.5f));
    auto face = b.reduced(2.2f);
    Colour lit = kind == Lit::orange ? col::orangeLit : kind == Lit::blue ? col::blueLit : col::whiteLit;
    if (on && text.isEmpty()) {
        g.setColour((y2k ? Colour(0xffff4fd8) : Colour(0xff4fe4ff)).withAlpha(0.3f));
        g.fillRoundedRectangle(b.expanded(3.0f), rad + 3.0f);
    }
    if (text.isNotEmpty()) {
        g.setFont(font(Face::heavy, printSize(textSize)));
        g.setColour((y2k && !on ? Colours::white : Colour(0xff001822)).withAlpha(on ? 0.55f : 0.8f));
        g.drawFittedText(text, face.translated(0.0f, 1.0f).toNearestInt(), Justification::centred, 2, 0.8f);
        g.setColour(on ? Colours::white : y2k ? Colour(0xff3a0c5a) : (dimLegend ? Colour(0xffcdeff7) : Colours::white));
        g.drawFittedText(text, face.toNearestInt(), Justification::centred, 2, 0.8f);
    }
    juce::ignoreUnused(lit);
}
void drawLed(juce::Graphics &g, juce::Point<float> c, float r, float level, juce::Colour colour)
{
    using namespace juce;
    level = jlimit(0.0f, 1.0f, level);
    g.setColour(col::ledOff);
    g.fillEllipse(c.x - r, c.y - r, 2 * r, 2 * r);
    if (level > 0.01f && skin == Skin::original) {
        g.setGradientFill(ColourGradient(colour.withAlpha(0.55f * level), c.x, c.y, colour.withAlpha(0.0f), c.x + r * 2.8f, c.y, true));
        g.fillEllipse(c.x - r * 2.8f, c.y - r * 2.8f, r * 5.6f, r * 5.6f);
        g.setGradientFill(ColourGradient(colour.interpolatedWith(Colours::white, 0.75f).withAlpha(0.3f + 0.7f * level), c.x, c.y, colour.withAlpha(0.2f + 0.7f * level), c.x + r, c.y, true));
        g.fillEllipse(c.x - r * 0.85f, c.y - r * 0.85f, 1.7f * r, 1.7f * r);
        return;
    }
    if (level > 0.01f) {
        g.setColour(colour.withAlpha(0.3f * level));
        g.fillEllipse(c.x - r * 2.2f, c.y - r * 2.2f, 4.4f * r, 4.4f * r);
        g.setColour(colour.withAlpha(0.35f + 0.65f * level));
        g.fillEllipse(c.x - r * 0.8f, c.y - r * 0.8f, 1.6f * r, 1.6f * r);
    }
}
void drawLegend(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, float size, juce::Justification j, juce::Colour c)
{
    const float h = legendSize(size);
    g.setFont(font(Face::bold, h));
    g.setColour(c);
    /* the box grown with the print (around its middle, so the legend stays where it was) */
    auto box = r.withSizeKeepingCentre(r.getWidth() * (j.testFlags(juce::Justification::horizontallyCentred) ? juce::jmax(1.0f, h / juce::jmax(1.0f, size) * 0.9f) : 1.0f),
                                       juce::jmax(r.getHeight() + 4.0f, h * 1.15f));
    if (j.testFlags(juce::Justification::left)) box.setX(r.getX());
    if (j.testFlags(juce::Justification::right)) box.setX(r.getRight() - box.getWidth());
    g.drawFittedText(t, box.toNearestInt(), j, 2, 0.75f);
}
void drawTag(juce::Graphics &g, juce::Rectangle<float> r)
{
    const juce::Image &tag = get().tag;
    if (tag.isNull())
        return;
    auto fit = juce::RectanglePlacement(juce::RectanglePlacement::centred).appliedTo(tag.getBounds().toFloat(), r);
    g.setColour(col::legend);
    g.drawImage(tag, fit, juce::RectanglePlacement::stretchToFit, true);
}
} // namespace hyui
