/* The display's picture of an envelope or an LFO while its page is open: the shape its settings make now
   (129 points, -1..1; an envelope 0..1 drawn from the bottom). Both panels use it. */
#pragma once
#include "Params.h"
#include <cmath>
#include <algorithm>
#include <functional>
#include <vector>

namespace shape {

/* a segment's curve, as the engine bends it: 0 linear, + fast start, - slow start */
inline float curve(float t, float c)
{
    float k = c * (5.0f / 64.0f);
    if (t <= 0.0f) return 0.0f;
    if (t >= 1.0f) return 1.0f;
    if (std::fabs(k) < 0.05f) return t;
    return (1.0f - std::exp(-k * t)) / (1.0f - std::exp(-k));
}

/* the envelope's stages on a time scale: each stage's width is its knob's position, so a longer decay makes
   the picture longer and leaves the attack as it is */
struct EnvLayout {
    float dly, atk, hld, dec, susW, rel, sus;
    float pre, fPre, fRest;                      /* (delay+attack+hold; the picture's width per unit before and after) */
    float xOf(float t) const { return t <= pre ? t * fPre : pre * fPre + (t - pre) * fRest; }
    float tOf(float x) const { return x <= pre * fPre ? x / fPre : pre + (x - pre * fPre) / fRest; }
};
inline EnvLayout envLayout(int e, const std::function<float(int)> &norm)
{
    using namespace hy;
    auto w = [&](int k) { return 0.04f + norm(pEnv(e, k)); };
    EnvLayout L;
    L.dly = norm(pEnv(e, EN_DLY)) * 0.6f; L.atk = w(EN_ATK); L.hld = norm(pEnv(e, EN_HLD)) * 0.6f;
    L.dec = w(EN_DEC); L.susW = 0.5f; L.rel = w(EN_REL);
    L.sus = std::fmin(1.0f, std::fmax(0.0f, norm(pEnv(e, EN_SUS))));
    /* DELAY, ATTACK, HOLD at one fixed scale: turning DECAY, SUSTAIN or RELEASE never moves the ATTACK's slope (a
       zoom that stepped with the whole length did); the rest at the same scale, squeezed only where it would not fit */
    L.pre = L.dly + L.atk + L.hld;
    L.fPre = 1.0f / 3.0f;
    const float rest = L.dec + L.susW + L.rel, room = 1.0f - L.pre * L.fPre;
    L.fRest = std::fmin(L.fPre, room / rest);
    return L;
}

/* value(p): a parameter's value; norm(p): the same 0..1 over its range */
inline std::vector<float> envelope(int e, const std::function<float(int)> &value, const std::function<float(int)> &norm)
{
    using namespace hy;
    const EnvLayout L = envLayout(e, norm);
    const float ca = value(pEnv(e, EN_ACRV)), cd = value(pEnv(e, EN_DCRV)), cr = value(pEnv(e, EN_RCRV));
    std::vector<float> y(129);
    for (int i = 0; i <= 128; i++) {
        float t = L.tOf((float)i / 128.0f), v;
        if (t < L.dly) v = 0.0f;
        else if ((t -= L.dly) < L.atk) v = curve(t / L.atk, ca);
        else if ((t -= L.atk) < L.hld) v = 1.0f;
        else if ((t -= L.hld) < L.dec) v = 1.0f + (L.sus - 1.0f) * curve(t / L.dec, cd);
        else if ((t -= L.dec) < L.susW) v = L.sus;
        else if ((t -= L.susW) < L.rel) v = L.sus * (1.0f - curve(t / L.rel, cr));
        else v = 0.0f;
        y[(size_t)i] = v;
    }
    return y;
}

/* where a voice is (stage 1 delay .. 6 release, plus 0..1 in it; 0 idle) as 0..1 across the picture, -1: nowhere */
inline float envelopeX(int e, float pos, const std::function<float(int)> &norm)
{
    if (pos < 1.0f) return -1.0f;
    const EnvLayout L = envLayout(e, norm);
    const int st = (int)pos;
    const float f = pos - (float)st;
    const float seg[6] = {L.dly, L.atk, L.hld, L.dec, L.susW, L.rel};
    float x = 0.0f;
    for (int k = 1; k < st && k <= 6; k++) x += seg[k - 1];
    x += st == 5 ? L.susW * 0.5f : seg[std::min(st, 6) - 1] * f;   /* sustain: the dot rests in its middle */
    return std::fmin(1.0f, L.xOf(x));
}

/* the LFO's phase (0..1, from the engine) as 0..1 across its picture (two cycles from its PHASE), -1: none */
inline float lfoX(int l, float ph, const std::function<float(int)> &norm)
{
    if (ph < 0.0f) return -1.0f;
    float d = ph - norm(hy::pLfo(l, hy::LF_PHASE));
    d -= std::floor(d);
    return d * 0.5f;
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
