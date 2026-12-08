/* The display's picture of an envelope or an LFO while its page is open: the shape its settings make now
   (129 points, -1..1; an envelope 0..1 drawn from the bottom). Both panels use it. */
#pragma once
#include "Params.h"
#include <cmath>
#include <functional>
#include <vector>

namespace shape {

/* value(p): a parameter's value; norm(p): the same 0..1 over its range */
inline std::vector<float> envelope(int e, const std::function<float(int)> &value, const std::function<float(int)> &norm)
{
    using namespace hy;
    /* the times as widths: the knob's position, so a short and a long stage both stay visible */
    auto w = [&](int k) { return 0.04f + norm(pEnv(e, k)); };
    const float dly = norm(pEnv(e, EN_DLY)) * 0.6f, atk = w(EN_ATK), hld = norm(pEnv(e, EN_HLD)) * 0.6f,
                dec = w(EN_DEC), rel = w(EN_REL), sus = std::fmin(1.0f, std::fmax(0.0f, norm(pEnv(e, EN_SUS))));
    const float susW = 0.5f, total = dly + atk + hld + dec + susW + rel;
    std::vector<float> y(129);
    for (int i = 0; i <= 128; i++) {
        float t = (float)i / 128.0f * total, v;
        if (t < dly) v = 0.0f;
        else if ((t -= dly) < atk) v = t / atk;
        else if ((t -= atk) < hld) v = 1.0f;
        else if ((t -= hld) < dec) v = 1.0f - (1.0f - sus) * (1.0f - std::pow(1.0f - t / dec, 2.0f));
        else if ((t -= dec) < susW) v = sus;
        else v = sus * std::pow(1.0f - std::fmin(1.0f, (t - susW) / rel), 2.0f);
        y[(size_t)i] = v;
    }
    (void)value;
    return y;
}

inline std::vector<float> lfo(int l, const std::function<float(int)> &value, const std::function<float(int)> &norm)
{
    using namespace hy;
    const int wave = (int)std::lround(value(pLfo(l, LF_WAVE)));
    const float ph0 = norm(pLfo(l, LF_PHASE)), smooth = norm(pLfo(l, LF_SMOOTH));
    const float lvl = std::fmax(0.05f, std::fabs(norm(pLfo(l, LF_LEVEL))));
    /* a fixed random walk for the random shapes, so the picture stands still */
    auto rnd = [](int k) { uint32_t s = (uint32_t)k * 2654435761u + 12345u; s ^= s >> 13; s *= 0x5bd1e995u; s ^= s >> 15; return (float)(s & 0xffff) / 32767.5f - 1.0f; };
    const int cycles = 2;
    std::vector<float> y(129);
    for (int i = 0; i <= 128; i++) {
        float x = (float)i / 128.0f * (float)cycles + ph0, p = x - std::floor(x), v;
        int k = (int)std::floor(x * 4.0f);
        switch (wave) {
        case LW_SINE: v = std::sin(p * 6.2831853f); break;
        case LW_TRI: v = p < 0.25f ? 4.0f * p : p < 0.75f ? 2.0f - 4.0f * p : 4.0f * p - 4.0f; break;
        case LW_SAWUP: v = 2.0f * p - 1.0f; break;
        case LW_SAWDN: v = 1.0f - 2.0f * p; break;
        case LW_SQUARE: v = p < 0.5f ? 1.0f : -1.0f; break;
        case LW_PULSE27: v = p < 0.27f ? 1.0f : -1.0f; break;
        case LW_PULSE13: v = p < 0.13f ? 1.0f : -1.0f; break;
        case LW_SH: case LW_STEP: v = rnd(k); break;
        case LW_NOISE: v = rnd(i * 7 + 3); break;
        case LW_RANDOM: { float f = x * 4.0f - (float)k; v = rnd(k) + (rnd(k + 1) - rnd(k)) * (f * f * (3.0f - 2.0f * f)); break; }
        default: v = std::sin(p * 6.2831853f); break;
        }
        y[(size_t)i] = v;
    }
    /* SMOOTH: rounds the corners, as it does to the sound */
    if (smooth > 0.001f) {
        float a = std::pow(0.02f, smooth), s = y[0];
        for (int pass = 0; pass < 2; pass++)
            for (auto &v : y) { s += (v - s) * a; v = s; }
    }
    for (auto &v : y) v *= lvl;
    return y;
}

} // namespace shape
