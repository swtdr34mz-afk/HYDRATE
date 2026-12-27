/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HYDRATE) */
/* HYDRATE's engine tests, without JUCE: every filter type, every Mutant mode, every effect, the arp's modes, the
 * voice modes, 8 and 16 voices, random patches (nothing may go NaN, blow up or stay silent where it should sound),
 * the factory patches at three rates, the stereo balance (BALANCE), and the CPU of a heavy patch. */
#include "Engine.h"
#include "Presets.h"
#include <chrono>
#include <cstdio>
#include <cstring>
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

using namespace hy;
static int fails = 0;
#define CHECK(c, ...)                                                                                                   \
    do {                                                                                                                \
        if (!(c)) {                                                                                                     \
            std::printf("FAIL: " __VA_ARGS__);                                                                          \
            std::printf("\n");                                                                                          \
            fails++;                                                                                                    \
        }                                                                                                               \
    } while (0)

struct Res {
    float peak = 0, rms = 0;
    bool finite = true;
};
static Res run(Engine &e, int frames, int block = 256)
{
    std::vector<float> L((size_t)block), R((size_t)block);
    Res r;
    double acc = 0;
    long n = 0;
    for (int done = 0; done < frames; done += block) {
        int b = std::min(block, frames - done);
        e.render(L.data(), R.data(), b);
        for (int i = 0; i < b; i++) {
            if (!std::isfinite(L[(size_t)i]) || !std::isfinite(R[(size_t)i]))
                r.finite = false;
            r.peak = std::max(r.peak, std::max(std::fabs(L[(size_t)i]), std::fabs(R[(size_t)i])));
            acc += (double)L[(size_t)i] * L[(size_t)i];
            n++;
        }
    }
    r.rms = (float)std::sqrt(acc / (double)std::max(1L, n));
    return r;
}
static Res chord(Patch &p, float sr = 48000.0f, int voices = 8, float secs = 0.8f)
{
    Engine e;
    e.prepare(sr);
    e.setVoices(voices);
    e.setPatch(p);
    e.noteOn(48, 0.9f);
    e.noteOn(55, 0.8f);
    e.noteOn(64, 0.7f);
    Res r = run(e, (int)(sr * secs));
    e.noteOff(48);
    e.noteOff(55);
    e.noteOff(64);
    Res t = run(e, (int)(sr * 0.5f));
    r.finite = r.finite && t.finite;
    r.peak = std::max(r.peak, t.peak);
    return r;
}

/* BALANCE: left against right (dB, + = left louder) over a run of single notes and triads, the effects off */
static double balance(Patch p)
{
    p.v[P_DL_WET] = 0; p.v[P_RV_WET] = 0; p.v[P_PREFX + FX_WET] = 0; p.v[P_POSTFX + FX_WET] = 0;
    Engine e;
    e.prepare(48000);
    e.setPatch(p);
    std::vector<float> L(256), R(256);
    double l = 0, r = 0;
    auto run = [&](int f) {
        for (int d = 0; d < f; d += 256) {
            e.render(L.data(), R.data(), 256);
            for (int i = 0; i < 256; i++) { l += (double)L[(size_t)i] * L[(size_t)i]; r += (double)R[(size_t)i] * R[(size_t)i]; }
        }
    };
    const int notes[8] = {60, 62, 64, 65, 67, 69, 71, 72};
    for (int n : notes) { e.noteOn(n, 0.8f); run(12000); e.noteOff(n); run(4800); }
    for (int k = 0; k < 6; k++) {
        int b = 48 + 2 * k;
        e.noteOn(b, 0.8f); e.noteOn(b + 4, 0.8f); e.noteOn(b + 7, 0.8f);
        run(24000);
        e.noteOff(b); e.noteOff(b + 4); e.noteOff(b + 7);
        run(4800);
    }
    return 10.0 * std::log10((l + 1e-12) / (r + 1e-12));
}

int main()
{
    CHECK(hy::factoryCount() == 4 && std::strcmp(hy::factory(0).name, "Init Patch") == 0, "factory: INIT + 3 SIGNATURE");
    Patch p;
    /* LIVE WAVE: a held note shows its oscillator's cycle, nothing after the key is let go */
    {
        patchInit(p);
        Engine e;
        e.prepare(48000.0f);
        e.setVoices(8);
        e.setPatch(p);
        float y[128];
        CHECK(!e.liveWave(0, y), "live wave: nothing before a note");
        e.noteOn(57, 0.9f);
        run(e, 9600);
        bool on = e.liveWave(0, y);
        float pk = 0.0f;
        for (float v : y) pk = std::max(pk, std::fabs(v));
        CHECK(on && pk > 0.05f && std::isfinite(pk), "live wave: a held note shows (peak %.3f)", pk);
        e.noteOff(57);
        run(e, 256);
        CHECK(!e.liveWave(0, y), "live wave: the still picture after the key is let go");
    }
    /* MOD DOTS: the filter's ENV 1 and a matrix route show while a note plays, nothing else; gone with the note */
    {
        patchInit(p);
        p.v[P_F1_CUT] = 40.0f;
        p.v[P_F1_ENV] = 20.0f;
        p.v[pMod(0, MM_SRC)] = (float)SRC_LFO1;
        p.v[pMod(0, MM_DST)] = (float)dstOfParam(P_F1_RES);
        p.v[pMod(0, MM_DEPTH)] = 64.0f;
        p.v[P_F1_RES] = 64.0f;
        Engine e;
        e.prepare(48000.0f);
        e.setVoices(8);
        e.setPatch(p);
        run(e, 512);
        e.publishMod();
        CHECK(e.modShown(P_F1_CUT) < 0.0f && e.modShown(P_F1_RES) < 0.0f, "mod dots: none before a note");
        e.noteOn(60, 0.9f);
        float lo = 2.0f, hi = -1.0f, cut = -1.0f;
        for (int i = 0; i < 400; i++) {
            run(e, 512);
            e.publishMod();
            const float r = e.modShown(P_F1_RES);
            if (r >= 0.0f) lo = std::min(lo, r), hi = std::max(hi, r);
            cut = std::max(cut, e.modShown(P_F1_CUT));
        }
        CHECK(hi - lo > 0.3f && hi <= 1.0f, "mod dots: LFO 1 moves RESONANCE (%.3f .. %.3f)", lo, hi);
        CHECK(cut > toNorm(P_F1_CUT, 40.0f) + 0.05f, "mod dots: ENV 1 raises CUTOFF (%.3f)", cut);
        CHECK(e.modShown(P_F2_CUT) < 0.0f && e.modShown(P_DL_WET) < 0.0f, "mod dots: only what is modulated");
        e.noteOff(60);
        run(e, 48000 * 6);
        e.publishMod();
        CHECK(e.modShown(P_F1_CUT) < 0.0f && e.modShown(P_F1_RES) < 0.0f, "mod dots: gone with the note");
    }
    /* AMP ENV 2 Amount: 100% (default) - ENV 2 with sustain 0 fades the held note out; 0% - a gate, it keeps sounding
       while held and stops after the release */
    for (float amt : {128.0f, 0.0f}) {
        patchInit(p);
        p.v[pEnv(1, EN_SUS)] = 0.0f;
        p.v[P_AMP_ENV2] = amt;
        Engine e;
        e.prepare(48000.0f);
        e.setVoices(8);
        e.setPatch(p);
        e.noteOn(60, 0.9f);
        run(e, 48000 * 4);
        Res held = run(e, 4800);
        e.noteOff(60);
        run(e, 48000 * 3);
        Res after = run(e, 4800);
        if (amt > 0.0f)
            CHECK(held.rms < 1e-3f, "amp env2 100%%: the held note fades (rms %.5f)", held.rms);
        else
            CHECK(held.rms > 1e-2f && after.rms < 1e-4f, "amp env2 0%%: held rms %.5f, after release %.5f", held.rms, after.rms);
        CHECK(held.finite && after.finite, "amp env2 %.0f: finite", amt);
    }
    /* every filter 1 type, low and high resonance */
    for (int t = 0; t < NF1TYPE; t++)
        for (float res : {0.0f, 127.0f}) {
            patchInit(p);
            p.v[P_F1_TYPE] = (float)t;
            p.v[P_F1_CUT] = 70.0f;
            p.v[P_F1_RES] = res;
            p.v[P_F1_DRIVE] = 40.0f;
            Res r = chord(p);
            CHECK(r.finite && r.peak < 8.0f && r.rms > 1e-4f, "filter 1 type %d res %.0f: peak %.3f rms %.5f", t, res, r.peak, r.rms);
        }
    /* filter 2 both types across the morph, parallel routing */
    for (int t = 0; t < 2; t++)
        for (float m : {0.0f, 64.0f, 128.0f}) {
            patchInit(p);
            p.v[P_MX_ROUTE] = 1;
            p.v[P_MX_FR1] = 128;
            p.v[P_F2_TYPE] = (float)t;
            p.v[P_F2_MORPH] = m;
            p.v[P_F2_CUT] = 80;
            p.v[P_F2_RES] = 100;
            Res r = chord(p);
            CHECK(r.finite && r.peak < 8.0f && r.rms > 1e-4f, "filter 2 type %d morph %.0f: peak %.3f rms %.5f", t, m, r.peak, r.rms);
        }
    /* every mutant mode, on both of osc 1's, with feedback */
    for (int md = 0; md < NMUTMODE; md++)
        for (float fb : {0.0f, 150.0f}) {
            patchInit(p);
            for (int k = 0; k < 2; k++) {
                p.v[pMut(k, MT_MODE)] = (float)md;
                p.v[pMut(k, MT_DEPTH)] = 90.0f;
                p.v[pMut(k, MT_RATIO)] = 2.5f;
                p.v[pMut(k, MT_FB)] = fb;
                p.v[pMut(k, MT_WINDOW)] = 50.0f;
                p.v[pMut(k, MT_WARP1 + 2)] = 120.0f;
            }
            p.v[pMut(0, MT_FMSRC)] = FS_OSC3;
            p.v[P_MX_VOL1 + 2] = 0.0f;
            Res r = chord(p);
            CHECK(r.finite && r.peak < 8.0f && r.rms > 1e-4f, "mutant mode %d fb %.0f: peak %.3f rms %.5f", md, fb, r.peak, r.rms);
        }
    /* wavescan through every wave, ring and every noise */
    for (int w = 0; w < NWAVE; w += 7) {
        patchInit(p);
        p.v[pOsc(0, OS_MODE)] = OM_SCAN;
        p.v[pOsc(0, OS_WAV1)] = (float)w;
        p.v[pOsc(0, OS_WAV1 + 1)] = -1.0f;
        p.v[pOsc(0, OS_WAV1 + 2)] = (float)((w + 50) % NWAVE);
        p.v[pOsc(0, OS_SCAN)] = 2.6f;
        p.v[pOsc(0, OS_BITS)] = 8;
        Res r = chord(p, 48000, 8, 0.3f);
        CHECK(r.finite && r.peak < 8.0f && r.rms > 1e-4f, "wavescan from %d: peak %.3f rms %.5f", w, r.peak, r.rms);
    }
    for (int nt = 0; nt < NNOISE; nt++) {
        patchInit(p);
        p.v[P_MX_VOL1] = 0;
        p.v[P_MX_VOL1 + 3] = 100;
        p.v[P_MX_VOL1 + 4] = 100;
        p.v[P_MX_VOL1 + 1] = 0;
        p.v[P_RN_NOISE] = (float)nt;
        Res r = chord(p, 48000, 8, 0.3f);
        CHECK(r.finite && r.peak < 8.0f && r.rms > 1e-4f, "noise %d / ring: peak %.3f rms %.5f", nt, r.peak, r.rms);
    }
    /* every effect */
    for (int f = 1; f < NFXTYPE; f++)
        for (int post = 0; post < 2; post++) {
            patchInit(p);
            float p6[6], wet;
            fxPreset(f, 0, p6, wet);
            p.v[pFx(post, FX_TYPE)] = (float)f;
            for (int k = 0; k < 6; k++)
                p.v[pFx(post, FX_P1 + k)] = p6[k];
            p.v[pFx(post, FX_WET)] = wet < 0 ? 50 : wet;
            Res r = chord(p);
            CHECK(r.finite && r.peak < 8.0f && r.rms > 1e-4f, "fx %d (%s): peak %.3f rms %.5f", f, post ? "post" : "pre", r.peak, r.rms);
        }
    for (int d = 0; d < NDLYTYPE; d++) {
        patchInit(p);
        p.v[P_DL_TYPE] = (float)d;
        p.v[P_DL_WET] = 50;
        p.v[P_DL_FB] = 128;
        Res r = chord(p, 48000, 8, 1.5f);
        CHECK(r.finite && r.peak < 8.0f, "delay %d: peak %.3f", d, r.peak);
    }
    for (int rv = 0; rv < NREVTYPE; rv++)
        for (int fr = 0; fr < 2; fr++) {
            patchInit(p);
            p.v[P_RV_TYPE] = (float)rv;
            p.v[P_RV_WET] = 60;
            p.v[P_RV_TIME] = 90;
            p.v[P_RV_FREEZE] = (float)fr;
            p.v[P_RV_HIDAMP] = 0;
            p.v[P_RV_LODAMP] = 0;
            Res r = chord(p, 48000, 8, 2.0f);
            CHECK(r.finite && r.peak < 8.0f && r.rms > 1e-4f, "reverb %d freeze %d: peak %.3f", rv, fr, r.peak);
        }
    /* the voice modes, 8 and 16 voices */
    for (int pm = 0; pm < NPOLY; pm++)
        for (int nv : {8, 16}) {
            patchInit(p);
            p.v[P_VO_POLY] = (float)pm;
            p.v[P_VO_DENSITY] = 8;
            p.v[P_VO_WIDTH] = 127;
            p.v[P_VO_GLIDE] = GL_GLIDE;
            p.v[P_VO_AFEEL] = 127;
            p.v[P_VO_WARM] = 1;
            Res r = chord(p, 48000, nv);
            CHECK(r.finite && r.peak < 8.0f && r.rms > 1e-4f, "voice mode %d, %d voices: peak %.3f", pm, nv, r.peak);
        }
    /* the arp, every mode and octave mode */
    for (int am = 0; am < NARPMODE; am++)
        for (int om = 0; om < NARPOCT; om++) {
            patchInit(p);
            p.v[P_AR_ON] = 1;
            p.v[P_AR_MODE] = (float)am;
            p.v[P_AR_OCTMODE] = (float)om;
            p.v[P_AR_OCT] = 3;
            p.v[P_AR_RATCHET] = 2;
            p.v[P_AR_CHANCE] = 50;
            p.v[P_AR_PHRASE] = (float)(am * 9 + om + 1);
            Res r = chord(p, 48000, 8, 1.2f);
            CHECK(r.finite && r.peak < 8.0f && r.rms > 1e-4f, "arp mode %d oct %d: rms %.5f", am, om, r.rms);
        }
    /* the arp under a host cycle loop: when the host jumps back to the loop's start the arp goes on stepping */
    {
        Engine e;
        e.prepare(48000);
        e.setVoices(8);
        Patch q;
        patchInit(q);
        q.v[P_AR_ON] = 1;
        e.setPatch(q);
        std::vector<float> L(256), R(256);
        double ppq = 0.0;
        const double step = 256.0 / 48000.0 * 2.0;   /* 120 BPM */
        e.noteOn(60, 0.8f);
        e.noteOn(64, 0.8f);
        int changes = 0, last = -2;
        for (int b = 0; b < 48000 * 6 / 256; b++) {
            if (ppq >= 4.0)
                ppq -= 4.0;                           /* a one-bar cycle */
            e.host(true, ppq, 120.0, true);
            e.render(L.data(), R.data(), 256);
            ppq += step;
            if (b > 48000 * 3 / 256 && e.arpStepShown() != last) {   /* (after the loop has jumped back at least once) */
                changes++;
                last = e.arpStepShown();
            }
        }
        CHECK(changes >= 4, "arp under a cycle loop: only %d steps after the jump back", changes);
    }
    /* LOW SPLIT: a bass voice of its own below the split, the chord above; VOICE SPREAD on top */
    for (int nv : {8, 16})
        for (int poly : {(int)PO_POLY, (int)PO_MONO, (int)PO_UNI}) {
            Engine e;
            e.prepare(48000);
            e.setVoices(nv);
            Patch q;
            patchInit(q);
            q.v[P_VO_POLY] = (float)poly;
            e.setPatch(q);
            e.setSplit(true, 48);
            e.setSpread(1.0f);
            std::vector<float> L(9600), R(9600);
            e.noteOn(36, 0.8f);
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f); e.noteOn(67, 0.8f);
            e.render(L.data(), R.data(), 9600);
            int s1 = e.voicesSounding();
            CHECK(e.voiceLevel(nv - 1) > 0.0f || s1 >= 2, "split %d/%d: bass voice", nv, poly);
            e.noteOn(40, 0.8f);                     /* legato in the bass: still one bass voice */
            e.render(L.data(), R.data(), 9600);
            CHECK(e.voicesSounding() == s1, "split %d/%d: bass stays mono (%d vs %d)", nv, poly, e.voicesSounding(), s1);
            e.noteOff(40); e.noteOff(36);
            e.noteOff(60); e.noteOff(64); e.noteOff(67);
            e.setSplit(false, 48);
            for (int k = 0; k < 30; k++)
                e.render(L.data(), R.data(), 9600);
            CHECK(e.voicesSounding() == 0, "split %d/%d: all quiet after release (%d)", nv, poly, e.voicesSounding());
        }
    /* RANDOM: 200 seeds, each audible, finite and at the factory level */
    {
        int quiet = 0, loud = 0;
        auto t0 = std::chrono::steady_clock::now();
        for (uint32_t sd = 1; sd <= 200; sd++) {
            Patch q = randomPatch(sd);
            Res r = chord(q);
            CHECK(r.finite, "random button seed %u: not finite", sd);
            if (r.rms < 0.03f) quiet++;
            if (r.peak > 2.5f) loud++;
        }
        std::printf("RANDOM: 200 patches, %d quiet, %d loud, %.1f ms each\n", quiet, loud, std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 200.0);
        CHECK(quiet <= 10 && loud <= 4, "random button: %d quiet, %d loud", quiet, loud);
    }
    /* random patches: every parameter anywhere in its range */
    srand(1234);
    for (int k = 0; k < 120; k++) {
        patchInit(p);
        for (int i = 0; i < NPARAM; i++) {
            if (i >= P_AR_ON && i <= P_AR_CLKLOCK)
                continue;
            if (rand() % 3 == 0)
                p.v[i] = fromNorm(i, (float)rand() / (float)RAND_MAX);
        }
        p.v[pEnv(1, EN_ATK)] = 0.01f;
        p.v[pEnv(1, EN_DLY)] = 0.0f;
        p.v[P_RV_TIME] = 2.0f;
        p.v[P_RV_FREEZE] = 0;
        Res r = chord(p, 44100, 16, 0.5f);
        CHECK(r.finite && r.peak < 30.0f, "random patch %d: peak %.3f finite %d", k, r.peak, (int)r.finite);
    }
    /* BALANCE: a pad doesn't lean or wander to one side - every factory patch, and Init Saw at full WIDTH in each
     * STEREO MODE (Surf Static's noise wanders on purpose) */
    for (int i = 0; i < legacyCount(); i++) {
        Patch p = legacy(i);
        if (std::strcmp(p.name, "Surf Static") == 0)
            continue;
        double b = balance(p);
        CHECK(std::fabs(b) < 0.75, "balance: %s leans %+.2f dB (+ left)", p.name, b);
        if (std::strcmp(p.name, "Init Saw") == 0)
            for (int m = 0; m < 3; m++) {
                p.v[P_VO_STMODE] = (float)m;
                p.v[P_VO_WIDTH] = 127;
                double bm = balance(p);
                CHECK(std::fabs(bm) < (m == SM_RANDOM ? 1.5 : 0.5), "balance: Init Saw, stereo mode %d, full width: %+.2f dB", m, bm);
            }
    }
    /* the factory patches at three rates */
    for (int i = 0; i < legacyCount(); i++)
        for (float sr : {44100.0f, 48000.0f, 96000.0f}) {
            p = legacy(i);
            Res r = chord(p, sr, 16, 0.8f);
            CHECK(r.finite && r.peak < 4.0f && r.rms > 1e-4f, "factory %d %s at %.0f: peak %.3f rms %.5f", i, p.name, sr, r.peak, r.rms);
        }
    /* CPU: 16 voices of a heavy patch */
    {
        patchInit(p);
        for (int k = 0; k < 4; k++) {
            p.v[pMut(k, MT_MODE)] = MU_STACK;
            p.v[pMut(k, MT_DEPTH)] = 40;
        }
        p.v[P_MX_VOL1 + 1] = 100;
        p.v[P_MX_VOL1 + 2] = 100;
        p.v[P_MX_VOL1 + 4] = 30;
        p.v[P_F1_TYPE] = F1_8POLE;
        p.v[P_MX_ROUTE] = 0;
        p.v[P_RV_WET] = 30;
        p.v[P_DL_WET] = 20;
        p.v[pFx(0, FX_TYPE)] = FX_CHORUS;
        Engine e;
        e.prepare(48000);
        e.setVoices(16);
        e.setPatch(p);
        for (int n = 0; n < 16; n++)
            e.noteOn(40 + n * 2, 0.8f);
        auto t0 = std::chrono::steady_clock::now();
        Res r = run(e, 48000 * 2);
        double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count();
        std::printf("CPU: 16 voices, WavStack x4, 3 osc, 8 pole, FX: %.1f%% of one core (peak %.2f)\n", ms / 2000.0 * 100.0, r.peak);
        CHECK(r.finite, "heavy patch finite");
    }
    /* the amp envelope's RELEASE all the way up: the note still sounds a second after the key (a release cut short
       was a bug in SUPER GEMEIN - this keeps it from coming back) */
    {
        Engine e;
        e.prepare(44100.0);
        Patch p;
        patchInit(p);
        p.v[pEnv(1, EN_SUS)] = 128.0f;                /* ENV 2 (the amp): full sustain */
        p.v[pEnv(1, EN_REL)] = 60.0f;                 /* its longest release, in seconds */
        e.setPatch(p);
        std::vector<float> bl(256), br(256);
        auto go = [&](int n, double *sum) { for (int d = 0; d < n; d += 256) { int m = std::min(256, n - d); e.render(bl.data(), br.data(), m); if (sum) for (int i = 0; i < m; i++) *sum += (double)bl[i] * bl[i] + (double)br[i] * br[i]; } };
        go(4410, nullptr);
        e.noteOn(60, 0.8f);
        go(22050, nullptr);
        e.noteOff(60);
        go(44100, nullptr);                              /* one second after the key */
        double s2 = 0;
        go(4410, &s2);
        double rms = std::sqrt(s2 / (2 * 4410));
        std::printf("  release max: rms %.4f a second after the key\n", rms);
        CHECK(rms > 0.001, "amp RELEASE at max: silent a second after the key (%.5f)", rms);
    }
    /* a patch change while keys are held: letting go ends every note (a bug SCH1T had - Phillix, Discord). Compared
       with the same keys on the new patch alone, so a patch that rings on by design does not count */
    {
        Engine e;
        e.prepare(48000.0);
        std::vector<float> bl(256), br(256);
        auto go = [&](int n) { for (int d = 0; d < n; d += 256) e.render(bl.data(), br.data(), std::min(256, n - d)); };
        const int N = legacyCount();
        for (int k = 0; k < N; k++) {
            e.panic(); go(256);
            e.setPatch(legacy(k));
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f);
            go(4800);
            e.setPatch(legacy((k + 1) % N));
            go(2400);
            e.noteOff(60); e.noteOff(64);
            go(48000 * 12);
            int a = e.voicesSounding();
            e.panic(); go(256);
            e.setPatch(legacy((k + 1) % N));
            e.noteOn(60, 0.8f); e.noteOn(64, 0.8f);
            go(7200);
            e.noteOff(60); e.noteOff(64);
            go(48000 * 12);
            int b = e.voicesSounding();
            CHECK(a <= b, "patch %d -> %d while keys are held: %d voices still sound (%d without the change)", k, (k + 1) % N, a, b);
        }
    }
#define PSET(p_, k_, v_) (p_).v[k_] = (float)(v_)
#define ESET(e_, k_, v_) (e_).setParam(k_, (float)(v_))
#define NON(n_) e.noteOn(n_, 0.9f)
#define FACTI(i) legacy(i)

    /* crackle and NaN check (as pluginval does): every parameter at random, programs and automation; a NaN fails */
    {
        uint32_t seed = 0x1234567u;
        auto rnd = [&seed](int lo, int hi) { seed = seed * 1664525u + 1013904223u; return lo + (int)((seed >> 8) % (uint32_t)(hi - lo + 1)); };
        int nanAt = -1;
        std::vector<float> L(64), R(64);
        for (int it = 0; it < 120; it++) {
            Engine e;
            e.prepare(48000.0);
            Patch p = FACTI(it % legacyCount());
            if (it >= 30)
                for (int k = 0; k < NPARAM; k++) PSET(p, k, rnd((int)pdef(k).lo, (int)pdef(k).hi));
            e.setPatch(p);
            NON(48); NON(55); NON(60); NON(64);
            for (int b = 0; b < 48000 / 64; b++) {
                if (b > 100 && (b % 4) == 0) { int k = rnd(0, NPARAM - 1); ESET(e, k, rnd((int)pdef(k).lo, (int)pdef(k).hi)); }
                e.render(L.data(), R.data(), 64);
                for (int i = 0; i < 64; i++)
                    if ((!std::isfinite(L[i]) || !std::isfinite(R[i])) && nanAt < 0) nanAt = it;
            }
        }
        CHECK(nanAt < 0, "fuzz: NaN or infinity (run %d)", nanAt);
    }
    /* clicks: a switch while a chord sounds (a wave, the effect on/off, its type, a cutoff jump). Measured as the
       hiss of the change (the 2nd difference's energy in 1.3 ms windows) in its first 15 ms against the sound's
       usual (the brighter of before and after: a glide from one to the other is no click) - a click is a burst */
    {
        struct Ev { const char *what; int p, from, to; };
        const Ev evs[] = {
            {"DRIVE", P_F1_DRIVE, 0, 128},
            {"WAVE", pOsc(0, OS_WAVE), 0, 5}, {"FX ON", pFx(0, FX_TYPE), FX_BYPASS, FX_CHORUS}, {"FX OFF", pFx(0, FX_TYPE), FX_CHORUS, FX_BYPASS},
                          {"FX TYPE", pFx(1, FX_TYPE), FX_CHORUS, FX_FLANGER}, {"CUTOFF jump", P_F1_CUT, 128, 60},
                          {"DELAY ON", P_DL_WET, 0, 80}, {"DELAY OFF", P_DL_WET, 80, 0}, {"REVERB ON", P_RV_WET, 0, 80}, {"REVERB OFF", P_RV_WET, 80, 0}};
        float worst = 0.0f;
        const char *worstWhat = "";
        for (const auto &ev : evs) {
            Engine e;
            e.prepare(48000.0);
            Patch p = FACTI(0);
            if (ev.p == pFx(1, FX_TYPE)) PSET(p, pFx(1, FX_WET), 80);
            if (ev.p == pFx(0, FX_TYPE) || ev.p == pFx(1, FX_TYPE)) { PSET(p, pFx(0, FX_WET), 80); PSET(p, pFx(1, FX_TYPE), FX_CHORUS); }
            if (ev.p == pFx(1, FX_TYPE)) PSET(p, pFx(1, FX_TYPE), ev.from);
            PSET(p, ev.p, ev.from);
            e.setPatch(p);
            NON(48); NON(55); NON(60);
            std::vector<float> L(48000), R(48000);
            const int W = 64;
            auto hf = [&](int w) { double s = 0; for (int i = w * W + 2; i < (w + 1) * W; i++) { float a = L[i] - 2 * L[i - 1] + L[i - 2], b = R[i] - 2 * R[i - 1] + R[i - 2]; s += a * a + b * b; } return s; };
            e.render(L.data(), R.data(), 24000);
            e.render(L.data(), R.data(), 1777);    /* (off the half second: not where an echo of the first notes lands) */
            std::vector<double> before;
            for (int w = 0; w < 1777 / W; w++) before.push_back(hf(w));
            std::nth_element(before.begin(), before.begin() + before.size() / 2, before.end());
            ESET(e, ev.p, ev.to);
            e.render(L.data(), R.data(), 4800);
            double burst = 0;
            for (int w = 0; w < 720 / W + 1; w++) burst = std::max(burst, hf(w));
            std::vector<double> later;
            for (int w = 1440 / W; w < 3840 / W; w++) later.push_back(hf(w));
            std::nth_element(later.begin(), later.begin() + later.size() / 2, later.end());
            double usual = std::max(later[later.size() / 2], before[before.size() / 2]) + 1e-9;
            float ratio = (float)(burst / usual);
            std::printf("  click %-12s %.1f x\n", ev.what, ratio);
            if (ratio > worst) { worst = ratio; worstWhat = ev.what; }
        }
        std::printf("  clicks: worst %s %.1f x the sound's usual hiss\n", worstWhat, worst);
        CHECK(worst < 20.0f, "a click: %s, %.1f x the sound's usual hiss", worstWhat, worst);
    }
#undef PSET
#undef ESET
#undef NON
#undef FACTI
    /* MPE: a note's own bend and slide (on its channel) move that note only; another channel leaves it alone; with
       MPE off a channel's bend is everyone's, as before */
    {
        auto render = [&](bool mpe, int bendCh, int slideCh) {
            Engine e;
            e.prepare(48000.0f);
            e.setVoices(8);
            Patch p = legacy(0);
            e.setPatch(p);
            e.setMpe(mpe);
            e.noteOn(60, 0.8f, 3);
            if (bendCh) e.bend(0.5f, bendCh);
            if (slideCh) e.cc(74, 1.0f, slideCh);
            std::vector<float> L(24000), R(24000);
            for (int i = 0; i < 24000; i += 256) e.render(L.data() + i, R.data() + i, std::min(256, 24000 - i));
            return L;
        };
        auto diff = [](const std::vector<float> &a, const std::vector<float> &b) {
            double d = 0;
            for (size_t i = 0; i < a.size(); i++) d += std::fabs((double)a[i] - b[i]);
            return d;
        };
        auto plain = render(true, 0, 0);
        double other = diff(plain, render(true, 2, 0)) + diff(plain, render(true, 0, 2));
        double own = diff(plain, render(true, 3, 0));
        double off = diff(render(false, 0, 0), render(false, 2, 0));
        std::printf("  MPE: own bend %.2f, other channel %.6f, MPE off (bend on another channel) %.2f\n", own, other, off);
        CHECK(other < 1e-6, "MPE: bend/slide on another channel moved the note (%.6f)", other);
        CHECK(own > 1.0, "MPE: the note's own bend did nothing (%.3f)", own);
        CHECK(off > 1.0, "MPE off: a bend should move every note (%.3f)", off);
    }
    /* VCM: off = sound exactly as before; on = voices differ, and the same voice sounds the same again */
    {
        patchInit(p);
        auto grab = [&](float amt) {
            Engine e;
            e.prepare(48000.0f);
            e.setVoices(8);
            e.setPatch(p);
            e.setVcm(amt);
            e.noteOn(48, 0.9f);
            e.noteOn(55, 0.8f);
            std::vector<float> L(24000), R(24000);
            for (int i = 0; i < 24000; i += 256) e.render(L.data() + i, R.data() + i, std::min(256, 24000 - i));
            return L;
        };
        auto a = grab(0.0f), b = grab(1.0f), c = grab(1.0f);
        double dab = 0, dbc = 0;
        for (size_t i = 0; i < a.size(); i++) { dab += std::fabs(a[i] - b[i]); dbc += std::fabs(b[i] - c[i]); }
        std::printf("  VCM: off vs on %.3f, on vs on again %.6f\n", dab, dbc);
        CHECK(dab > 1.0, "VCM on must change the sound");
        CHECK(dbc == 0.0, "VCM must be repeatable");
    }
    {   /* VOICE LIMIT: turned down while they sound, the voices above it go; then never more than that, and never silence */
        Engine e;
        e.prepare(48000.0f);
        Patch q;
        patchInit(q);
        e.setPatch(q);
        e.setVoices(16);
        std::vector<float> l(512), r(512);
        auto go = [&](float sec) {
            double e2 = 0;
            const int n = (int)(sec * 48000.0f / 512.0f);
            for (int i = 0; i < n; i++) {
                e.render(l.data(), r.data(), 512);
                for (float x : l) e2 += std::isfinite(x) ? (double)x * x : 1e9;
            }
            return (float)std::sqrt(e2 / std::max(1, n * 512));
        };
        for (int k = 0; k < MAXV; k++) e.noteOn(36 + k * 2, 0.8f);
        go(0.3f);
        const int all = e.voicesSounding();
        (e.setVoiceLimit(3), e.setVoices(16));
        go(4.0f);
        const int few = e.voicesSounding();
        std::printf("  voice limit: %d voices, 3 with the limit at 3: %d\n", all, few);
        CHECK(all > 3 && few >= 1 && few <= 3, "voice limit 3 while MAXV keys sound");
        for (int k = 0; k < MAXV; k++) e.noteOff(36 + k * 2);
        for (int cap = 1; cap <= 5; cap++) {
            (e.setVoiceLimit(cap), e.setVoices(16));
            for (int k = 0; k < 9; k++) {
                e.noteOn(40 + k * 3, 0.8f);
                go(0.05f);
                if (k & 1) e.noteOff(40 + k * 3);
            }
            go(1.0f);
            const int most = e.voicesSounding();
            const float lvl = go(0.2f);
            CHECK(most <= std::max(cap, 1), "voice limit: more voices than it allows");
            CHECK(lvl > 0.0005f && lvl < 2.0f, "voice limit: no sound");
            for (int k = 0; k < 9; k++) e.noteOff(40 + k * 3);
        }
        go(3.0f);
        (e.setVoiceLimit(MAXV), e.setVoices(16));
        for (int k = 0; k < MAXV; k++) e.noteOn(36 + k * 2, 0.8f);
        go(0.3f);
        CHECK(e.voicesSounding() == all, "voice limit off again: all the voices are back");
        /* LOW SPLIT with a limit of one: the bass and one more, and nothing breaks when it is switched while they play */
        e.setVoiceLimit(1), e.setVoices(16);
        for (int k = 0; k < 6; k++) {
            e.setSplit((k & 1) == 0, 60);
            e.noteOn(40 + k, 0.8f), e.noteOn(64 + k, 0.8f);
            go(0.2f);
            CHECK(e.voicesSounding() >= 1 && e.voicesSounding() <= 3, "low split, limit 1: %d voices", e.voicesSounding());
            e.noteOff(40 + k), e.noteOff(64 + k);
        }
        CHECK(go(0.1f) < 2.0f, "low split, limit 1: broken sound");
    }
    std::printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails ? 1 : 0;
}
