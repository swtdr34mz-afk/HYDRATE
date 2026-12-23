/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HYDRATE) */
/* A picture of the editor (a PNG), without a window: for checking the panel's drawing.
 *   HydrateShot out.png [scale] [patch] [module] [page]
 *   HydrateShot --patchtest      SAVE a patch, load it again (another instance), and through the host's state
 *   HydrateShot --clicktest      right clicks on controls must change no value; a left click must */
#include <functional>
#include <typeinfo>
#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "ClassicPanel.h"
#include "WindowSize.h"
#include "Wheel.h"
#include "Presets.h"
#include "Params.h"
#include "Fx.h"
#include "TipsText.h"

int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    juce::String out = argc > 1 ? argv[1] : "shot.png";
    float scale = argc > 2 ? (float)std::atof(argv[2]) : 1.0f;
    int prog = argc > 3 ? std::atoi(argv[3]) : 0;
    if (out == "--perftest") {               /* GUI cost: a whole frame, and every control on its own */
        HydrateProcessor a;
        std::unique_ptr<juce::AudioProcessorEditor> e(a.createEditor());
        e->setSize((int)std::lround((double)e->getWidth() * HydratePanel::H / juce::jmax(1, e->getHeight())), HydratePanel::H);
        juce::Image img(juce::Image::ARGB, e->getWidth(), e->getHeight(), true);
        auto t = [] { return juce::Time::getMillisecondCounterHiRes(); };
        double t0 = t(); { juce::Graphics g(img); e->paintEntireComponent(g, true); } double cold = t() - t0;
        t0 = t(); for (int i = 0; i < 20; i++) { juce::Graphics g(img); e->paintEntireComponent(g, true); } double warm = (t() - t0) / 20;
        { /* a frame while only the displays and LEDs move: the display's area alone */
            auto *pn = e->getChildComponent(0);
            for (auto *ch : e->getChildren()) if (ch->isVisible() && ch->getWidth() > 1000) pn = ch;
            double s0 = t();
            for (int i = 0; i < 20; i++) { juce::Graphics g(img); g.reduceClipRegion(348, 252, 664, 226); pn->paintEntireComponent(g, true); }
            std::printf("display-only frame %.2f ms\n", (t() - s0) / 20);
        }
        std::vector<std::pair<double, juce::String>> c;
        std::function<void(juce::Component *)> walk = [&](juce::Component *p) {
            for (auto *ch : p->getChildren()) {
                if (!ch->isVisible() || ch->getWidth() < 4) continue;
                if (ch->getNumChildComponents() == 0) {
                    juce::Image im(juce::Image::ARGB, ch->getWidth(), ch->getHeight(), true);
                    double s0 = t(); for (int i = 0; i < 10; i++) { juce::Graphics g(im); ch->paintEntireComponent(g, true); }
                    c.push_back({ (t() - s0) / 10, juce::String(typeid(*ch).name()) + " " + ch->getName() + " " + juce::String(ch->getWidth()) + "x" + juce::String(ch->getHeight()) });
                } else walk(ch);
            }
        };
        walk(e.get());
        std::sort(c.begin(), c.end(), [](auto &x, auto &y) { return x.first > y.first; });
        double sum = 0; for (auto &x : c) sum += x.first;
        std::printf("frame cold %.1f ms, warm %.1f ms; %d controls, all together %.1f ms\n", cold, warm, (int)c.size(), sum);
        for (int i = 0; i < 8 && i < (int)c.size(); i++) std::printf("  %.2f ms  %s\n", c[i].first, c[i].second.toRawUTF8());
        return 0;
    }
    if (out == "--sizetest") {               /* the window opens as it was left */
        HydrateProcessor a;
        a.uiScale = 0.9f;
        a.uiScaleSet = true;
        std::unique_ptr<juce::AudioProcessorEditor> e(a.createEditor());
        double got = (double)e->getHeight() / HydratePanel::H;
        std::printf("left at 0.90 -> opens at %.3f (%d x %d)\n", got, e->getWidth(), e->getHeight());
        e->setSize((int)(HydratePanel::W * 0.7), (int)(HydratePanel::H * 0.7));
        e.reset();
        HydrateProcessor b;                       /* a new instance: the last size used */
        std::unique_ptr<juce::AudioProcessorEditor> e2(b.createEditor());
        double got2 = (double)e2->getHeight() / HydratePanel::H;
        std::printf("new instance after 0.70 -> opens at %.3f\n", got2);
        bool ok = std::fabs(got - 0.9) < 0.01 && std::fabs(got2 - 0.7) < 0.01;
        std::printf(ok ? "size test passed\n" : "size test FAILED\n");
        return ok ? 0 : 1;
    }
    if (out == "--fxtest") {                 /* a new FX type picked: its template, not the old values */
        HydrateProcessor a;
        int bad = 0;
        for (int f = 0; f < 2; f++) {
            a.setValue(hy::pFx(f, hy::FX_TYPE), (float)hy::FX_CHORUS);
            a.setValue(hy::pFx(f, hy::FX_P1 + 5), 0.9f);
            a.setValue(hy::pFx(f, hy::FX_TYPE), (float)hy::FX_COMP);
            char t[48];
            for (int k = 0; k < 6; k++) {
                hy::fxParamText(hy::FX_COMP, k, a.value(hy::pFx(f, hy::FX_P1 + k)), t, sizeof t);
                std::printf("%s %s=%s ", f ? "post" : "pre", hy::fxParamName(hy::FX_COMP, k), t);
            }
            std::printf("wet=%.0f\n", a.value(hy::pFx(f, hy::FX_WET)));
            if (hy::fxValue(hy::FX_COMP, 5, a.value(hy::pFx(f, hy::FX_P1 + 5))) > 0.5f || std::fabs(a.value(hy::pFx(f, hy::FX_WET)) - 100.0f) > 0.5f)
                bad++;
        }
        /* a patch that brings its own compressor keeps its values */
        auto pt = a.currentPatch();
        pt.v[hy::pFx(1, hy::FX_TYPE)] = (float)hy::FX_COMP;
        pt.v[hy::pFx(1, hy::FX_P1 + 1)] = 0.123f;
        a.loadPatch(pt);
        if (std::fabs(a.value(hy::pFx(1, hy::FX_P1 + 1)) - 0.123f) > 1e-3f) { std::printf("patch values lost\n"); bad++; }
        std::printf(bad ? "fx test FAILED\n" : "fx test passed\n");
        return bad ? 1 : 0;
    }
    if (out == "--patchtest") {
        int bad = 0;
        HydrateProcessor a;
        a.loadPatch(hy::randomPatch(777));
        auto want = a.currentPatch();
        int prog = a.writePatch("ZZ Patch Test");
        std::printf("written as program %d (%s)\n", prog, a.getProgramName(prog).toRawUTF8());
        HydrateProcessor b;
        int found = -1;
        for (int i = 0; i < b.getNumPrograms(); i++)
            if (b.getProgramName(i) == "ZZ Patch Test") found = i;
        if (found < 0) { std::printf("saved patch not in the list\n"); bad++; }
        else {
            b.setCurrentProgram(found);
            auto got = b.currentPatch();
            int diff = 0;
            for (int i = 0; i < hy::NPARAM; i++)
                if (std::fabs(got.v[i] - want.v[i]) > 1e-3f) { if (diff < 8) std::printf("  param %d (%s): %g vs %g\n", i, hy::pdef(i).id, got.v[i], want.v[i]); diff++; }
            std::printf("loaded back: %s, %d values differ\n", b.patchName().toRawUTF8(), diff);
            if (diff || b.patchName() != "ZZ Patch Test") bad++;
        }
        /* the host's project: state out of one instance into a new one */
        juce::MemoryBlock st;
        b.getStateInformation(st);
        HydrateProcessor c;
        c.setStateInformation(st.getData(), (int)st.getSize());
        auto got = c.currentPatch();
        int diff = 0;
        for (int i = 0; i < hy::NPARAM; i++)
            if (std::fabs(got.v[i] - want.v[i]) > 1e-3f) diff++;
        std::printf("project reload: %s, %d values differ\n", c.patchName().toRawUTF8(), diff);
        if (diff || c.patchName() != "ZZ Patch Test") bad++;
        HydrateProcessor::patchFolder().getChildFile("ZZ Patch Test.hydrate").deleteFile();
        std::printf(bad ? "patch test FAILED\n" : "patch test passed\n");
        return bad ? 1 : 0;
    }
    /* the pictures for the page, the Discord post and the README (a fresh home, no look chosen yet) show ORIGINAL */
    if (!out.startsWith("--") && !winsize::file("HYDRATE").getSiblingFile("skin.txt").existsAsFile())
        winsize::rememberSkin("HYDRATE", 4);
    HydrateProcessor proc;
    proc.setCurrentProgram(prog);
    proc.uiScale = 1.0f;
    {
        proc.setPlayConfigDetails(0, 2, 48000.0, 512);
        proc.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> buf(2, 512);
        float peak = 0.0f;
        for (int b = 0; b < 120; b++) {
            juce::MidiBuffer m;
            if (b == 2) {
                m.addEvent(juce::MidiMessage::noteOn(1, 48, (juce::uint8)100), 10);
                m.addEvent(juce::MidiMessage::noteOn(1, 55, (juce::uint8)100), 10);
                m.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8)100), 10);
            }
            buf.clear();
            proc.processBlock(buf, m);
            peak = juce::jmax(peak, buf.getMagnitude(0, 512));
        }
        juce::MemoryBlock st;
        proc.getStateInformation(st);
        proc.setStateInformation(st.getData(), (int)st.getSize());
        std::printf("processed: peak %.3f, state %d bytes\n", peak, (int)st.getSize());
    }
    std::unique_ptr<juce::AudioProcessorEditor> ed(proc.createEditor());
    ed->setSize((int)std::lround((double)ed->getWidth() * HydratePanel::H / juce::jmax(1, ed->getHeight())), HydratePanel::H);   /* (ACID is wider)*/
    if (out == "--wheeltest") {                  /* wheel down = the next name in a list, wheel up = more of a value; in the look chosen */
        juce::StringArray lists;
        for (int p = 0; p < hy::NPARAM; p++)
            if (wheel::names(p)) lists.addIfNotAlreadyThere(hy::pdef(p).shortName);
        std::printf("lists: %s\n", lists.joinIntoString(", ").toRawUTF8());
        int bad = 0;
        auto run = [&](auto *cp) {
            using P = std::remove_pointer_t<decltype(cp)>;
            auto src = juce::Desktop::getInstance().getMainMouseSource();
            auto roll = [&](int cell, float d) {
                auto now = juce::Time::getCurrentTime();
                auto at = cp->cellKnob(cell) * ((float)cp->getWidth() / (float)P::W);
                juce::MouseEvent e(src, at, juce::ModifierKeys(), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, cp, cp, now, at, now, 1, false);
                cp->mouseWheelMove(e, juce::MouseWheelDetails{0.0f, d, false, false, false});
            };
            auto check = [&](const char *what, int par, int cell, float from, float d, float want) {
                proc.setValue(par, from);
                roll(cell, d);
                const float v = proc.value(par);
                if ((want > 0.0f) != (v > from) || v == from) std::printf("%s: %g to %g\n", what, from, v), bad++;
            };
            for (int o = 0; o < 3; o++) {
                const int m = o == 0 ? P::M_OSC1 : o == 1 ? P::M_OSC2 : P::M_OSC3;
                cp->open((typename P::Module)m);
                if (o < 2) proc.setValue(hy::pOsc(o, hy::OS_MODE), 0.0f);
                check("wave, down", hy::pOsc(o, hy::OS_WAVE), 1, 10.0f, -0.1f, 1.0f);
                check("wave, up", hy::pOsc(o, hy::OS_WAVE), 1, 10.0f, 0.1f, -1.0f);
                check("semi, up", hy::pOsc(o, hy::OS_SEMI), 2, 0.0f, 0.1f, 1.0f);
                check("semi, down", hy::pOsc(o, hy::OS_SEMI), 2, 0.0f, -0.1f, -1.0f);
            }
            /* every list on every page, from its first name to its last and back, one name a notch */
            int walked = 0;
            std::vector<bool> seen((size_t)hy::NPARAM, false);
            for (int m = 0; m <= P::M_MOD; m++) {
                cp->open((typename P::Module)m);
                const int pages = cp->pages();
                for (int pg = 0; pg < pages; pg++) {
                    cp->open((typename P::Module)m, pg);
                    for (int k = 0; k < 8; k++) {
                        const auto es = cp->entries();
                        const int q = k < (int)es.size() && es[(size_t)k].getN ? es[(size_t)k].param : -1;
                        if (!wheel::names(q) || seen[(size_t)q]) continue;
                        seen[(size_t)q] = true;
                        const auto &d = hy::pdef(q);
                        const float keep = proc.value(q);
                        walked++;
                        for (int dir = 1; dir >= -1; dir -= 2) {
                            proc.setValue(q, dir > 0 ? d.lo : d.hi);
                            int n = 0;
                            for (float v = proc.value(q); n < 400; n++) {
                                cp->open((typename P::Module)m, pg);
                                if ((int)cp->entries().size() <= k || cp->entries()[(size_t)k].param != q) break;   /* (this choice changes the page) */
                                roll(k, dir > 0 ? -0.1f : 0.1f);
                                const float now = proc.value(q);
                                if (now == v) {
                                    if (v != (dir > 0 ? d.hi : d.lo)) std::printf("%s stops at %g of %g..%g\n", d.id, v, d.lo, d.hi), bad++;
                                    break;
                                }
                                if (std::fabs(now - v - (float)dir) > 0.01f) { std::printf("%s: %g to %g\n", d.id, v, now); bad++; break; }
                                v = now;
                            }
                        }
                        proc.setValue(q, keep);
                    }
                }
            }
            std::printf("%d lists walked\n", walked);
        };
        for (auto *ch : ed->getChildren()) {
            if (!ch->isVisible()) continue;
            if (auto *a = dynamic_cast<classic::HydratePanel *>(ch)) run(a);
            else if (auto *b = dynamic_cast<HydratePanel *>(ch)) run(b);
        }
        std::printf(bad ? "wheel test FAILED\n" : "wheel test passed\n");
        return bad ? 1 : 0;
    }
    if (out == "--flowtest") {                   /* ORIGINAL (skin 4): each MODULE SELECT button opens its module, up to its edges */
        classic::HydratePanel *cp = nullptr;
        for (auto *c : ed->getChildren())
            if (auto *q = dynamic_cast<classic::HydratePanel *>(c)) cp = q;
        using P = classic::HydratePanel;
        struct { int m; float x, y; } B[] = {
            {P::M_OSC1, 576.00f, 774},
            {P::M_OSC2, 576.00f, 846},
            {P::M_OSC3, 576.00f, 918},
            {P::M_RING, 576.00f, 990},
            {P::M_MUT1, 708.75f, 774},
            {P::M_MUT2, 841.50f, 774},
            {P::M_MUT3, 708.75f, 846},
            {P::M_MUT4, 841.50f, 846},
            {P::M_MIXER, 974.25f, 846},
            {P::M_F1, 1107.00f, 774},
            {P::M_F2, 1107.00f, 918},
            {P::M_AMP, 1239.75f, 846},
            {P::M_PREFX, 1372.50f, 846},
            {P::M_DELAY, 1505.25f, 774},
            {P::M_REVERB, 1505.25f, 918},
            {P::M_POSTFX, 1638.00f, 846},
            {P::M_ENV1 + 0, 1107.00f, 702},
            {P::M_ENV1 + 1, 1239.75f, 702},
            {P::M_ENV1 + 2, 1372.50f, 702},
            {P::M_ENV1 + 3, 1505.25f, 702},
            {P::M_ENV1 + 4, 1638.00f, 702},
            {P::M_LFO1 + 0, 1107.00f, 990},
            {P::M_LFO1 + 1, 1239.75f, 990},
            {P::M_LFO1 + 2, 1372.50f, 990},
            {P::M_LFO1 + 3, 1505.25f, 990},
            {P::M_LFO1 + 4, 1638.00f, 990},
        };
        auto src = juce::Desktop::getInstance().getMainMouseSource();
        int bad = 0;
        const float sc = cp ? (float)cp->getWidth() / (float)P::W : 1.0f;
        if (cp == nullptr || !cp->isVisible()) bad = 1;
        else for (auto &b : B)
            for (auto o : {juce::Point<float>(0, 0), {-46, 0}, {46, 0}, {0, -15}, {0, 15}}) {
                cp->open(P::M_HOME);
                auto p = (juce::Point<float>(b.x, b.y) + o) * sc;
                auto now = juce::Time::getCurrentTime();
                juce::MouseEvent e(src, p, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, cp, cp, now, p, now, 1, false);
                cp->mouseDown(e);
                cp->mouseUp(e);
                if ((int)cp->module != b.m) std::printf("%.0f,%.0f opened %d, not %d\n", b.x + o.x, b.y + o.y, (int)cp->module, b.m), bad++;
            }
        /* every section zooms and comes back (it crashed once: the section's place was a dangling reference) */
        if (auto *he = dynamic_cast<HydrateEditor *>(ed.get()); he && cp)
            for (int i = 0; i < classic::HydratePanel::sectionCount(); i++) {
                he->zoomTo(i);
                if (he->zoomedSection() != i) std::printf("section %d does not zoom\n", i), bad++;
                he->zoomTo(-1);
            }
        std::printf(bad ? "flow test FAILED\n" : "flow test passed\n");
        return bad ? 1 : 0;
    }
    if (out == "--clicktest") {
        auto *panel = ed->getChildComponent(0);
        auto values = [&] {
            std::vector<float> v;
            for (auto *q : proc.getParameters())
                v.push_back(q->getValue());
            return v;
        };
        auto src = juce::Desktop::getInstance().getMainMouseSource();
        auto ev = [&](juce::Point<float> p, juce::ModifierKeys m, int clicks, bool dragged, juce::Point<float> at) {
            auto now = juce::Time::getCurrentTime();
            return juce::MouseEvent(src, at, m, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, panel, panel, now, p, now, clicks, dragged);
        };
        /* volume, spread, 8/16 voices, ECO, HOST SYNC, arp ON, LOW SPLIT, a master control knob, the arp knobs */
        std::vector<juce::Point<float>> pts = {{1458, 98}, {1370, 98}, {946, 86}, {946, 126}, {1048, 86}, {1150, 86},
                                               {1192, 568}, {1258, 86}, {390, 572}, {1192, 304}, {1278, 434}, {720, 886}};
        auto sc = (float)panel->getWidth() / (float)HydratePanel::W;
        int bad = 0;
        auto right = juce::ModifierKeys(juce::ModifierKeys::rightButtonModifier);
        for (auto p : pts) {
            p *= sc;
            auto before = values();
            panel->mouseDown(ev(p, right, 1, false, p));
            panel->mouseDrag(ev(p, right, 1, true, p.translated(0, -60)));
            panel->mouseUp(ev(p, right, 1, true, p.translated(0, -60)));
            panel->mouseDoubleClick(ev(p, right, 2, false, p));
            if (values() != before) {
                std::printf("right click at %.0f,%.0f changed a value\n", p.x, p.y);
                bad++;
            }
        }
        auto before = values();                  /* and a left click on 16 VOICES does change it */
        juce::Point<float> p(946 * sc, 126 * sc);
        panel->mouseDown(ev(p, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 1, false, p));
        panel->mouseUp(ev(p, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 1, false, p));
        if (values() == before) {
            std::printf("left click on 16 VOICES changed nothing\n");
            bad++;
        }
        for (int k = 0; k < 3; k++) {            /* RANDOM: every press a new, audible sound */
            auto name = proc.patchName();
            auto vals = values();
            juce::Point<float> rp(833 * sc, 158 * sc);
            panel->mouseDown(ev(rp, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 1, false, rp));
            panel->mouseUp(ev(rp, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 1, false, rp));
            juce::AudioBuffer<float> buf(2, 512);
            float pk = 0.0f;
            for (int b = 0; b < 60; b++) {
                juce::MidiBuffer m;
                if (b == 0)
                    m.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8)100), 0);
                buf.clear();
                proc.processBlock(buf, m);
                pk = juce::jmax(pk, buf.getMagnitude(0, 512));
            }
            juce::MidiBuffer off;
            off.addEvent(juce::MidiMessage::noteOff(1, 60), 0);
            proc.processBlock(buf, off);
            std::printf("RANDOM -> %s (peak %.3f)\n", proc.patchName().toRawUTF8(), pk);
            if (values() == vals || proc.patchName() == name || pk < 0.01f) {
                std::printf("RANDOM did not give a new audible sound\n");
                bad++;
            }
        }
        std::printf(bad ? "click test FAILED\n" : "click test passed (%d controls)\n", (int)pts.size());
        ed.reset();
        return bad ? 1 : 0;
    }
    if (std::getenv("TIPALL")) {                         /* every control's tooltip line (the manual's words) */
        auto *panel = dynamic_cast<HydratePanel *>(ed->getChildComponent(0));
        swtd::Tips t(nullptr, "hydrate", kTips);
        juce::StringArray seen; int none = 0;
        for (int y = 0; y < HydratePanel::H; y += 3)
            for (int x = 0; x < HydratePanel::W; x += 3) {
                auto f = panel->tipAt({(float)x, (float)y});
                if (f.label.isEmpty() && f.param == nullptr) continue;
                juce::String key = f.label + "|" + juce::String((juce::pointer_sized_int)f.param);
                if (seen.contains(key)) continue;
                seen.add(key);
                juce::String full = f.param ? f.param->getName(64).trim() : juce::String();      /* (as Tips::getTipFor) */
                juce::String name = (f.label.isNotEmpty() ? f.label : full).replaceCharacters("\n", " ").trim();
                auto line = t.describe(name);
                if (line.isEmpty() && full.isNotEmpty()) line = t.describe(full);
                if (line.isEmpty()) line = swtd::Tips::generic(name);
                if (line.isEmpty() && full.isNotEmpty()) line = swtd::Tips::generic(full);
                if (line.isEmpty()) none++;
                std::printf("%4d,%4d  %-24s %s\n", x, y, name.toRawUTF8(), line.isEmpty() ? "(none)" : line.toRawUTF8());
            }
        std::printf("%d controls, %d without a line\n", seen.size(), none);
        ed.reset();
        return 0;
    }
    if (argc > 4)
        for (int c = 0; c < ed->getNumChildComponents(); c++) {   /* the panel that shows (ACID: the classic one) */
            auto *ch = ed->getChildComponent(c);
            if (!ch->isVisible()) continue;
            if (auto *panel = dynamic_cast<HydratePanel *>(ch))
                panel->open((HydratePanel::Module)std::atoi(argv[4]), argc > 5 ? std::atoi(argv[5]) : 0);
            else if (auto *cp = dynamic_cast<classic::HydratePanel *>(ch))
                cp->open((classic::HydratePanel::Module)std::atoi(argv[4]), argc > 5 ? std::atoi(argv[5]) : 0);
        }
    else if (!out.startsWith("--"))
        for (auto *ch : ed->getChildren())
            if (auto *cp = dynamic_cast<classic::HydratePanel *>(ch); cp && cp->isVisible())
                cp->open(classic::HydratePanel::M_F1);
    if (auto *sp = std::getenv("SPREAD"))                /* SPREAD=0..1: VOICE SPREAD there */
        proc.apvts.getParameter("spread")->setValueNotifyingHost((float)std::atof(sp));
    if (auto *l = std::getenv("LAYOUT"))                 /* LAYOUT=1: the LAYOUT button pressed; 2: MAIN SYSTEMS dropped onto the last column too */
        for (auto *ch : ed->getChildren())
            if (auto *cp = dynamic_cast<classic::HydratePanel *>(ch); cp && cp->isVisible()) {
                const float sc = (float)cp->getWidth() / (float)classic::HydratePanel::W;
                auto src = juce::Desktop::getInstance().getMainMouseSource();
                auto ev = [&](juce::Point<float> p, juce::Point<float> from, bool dragged) {
                    auto now = juce::Time::getCurrentTime();
                    return juce::MouseEvent(src, p * sc, juce::ModifierKeys(juce::ModifierKeys::leftButtonModifier), 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, cp, cp, now, from * sc, now, 1, dragged);
                };
                juce::Point<float> b(76, 249), from(382, 110), to(1500, 110);
                cp->mouseDown(ev(b, b, false));
                cp->mouseUp(ev(b, b, false));
                if (std::atoi(l) > 1) {
                    cp->mouseDown(ev(from, from, false));
                    cp->mouseDrag(ev(to, from, true));
                    cp->mouseUp(ev(to, from, true));
                    cp->mouseDown(ev(b, b, false));
                    cp->mouseUp(ev(b, b, false));
                }
            }
    if (auto *z = std::getenv("HYDRATE_ZOOM"))           /* the section zoom: HYDRATE_ZOOM=<section 0..6> */
        if (auto *he = dynamic_cast<HydrateEditor *>(ed.get())) {
            int sec = std::atoi(z);
            auto tab = HydratePanel::sectionTab(sec).getCentre();
            auto *panel = dynamic_cast<HydratePanel *>(ed->getChildComponent(0));
            if (!panel || panel->tabAt(tab) != sec) { std::printf("the section's name does not find it\n"); return 1; }
            he->zoomTo(sec);
            std::printf("zoomed to section %d\n", he->zoomedSection());
        }
    if (std::getenv("MODDOT")) {                         /* MODDOT=1: a note plays with ENV 1 and LFO 1 on the filter, LFO 2 on others: the red dots */
        using namespace hy;
        proc.setValue(P_F1_CUT, 50.0f);
        proc.setValue(P_F1_ENV, 24.0f);
        proc.setValue(P_F1_LFO, 10.0f);
        const int to[3] = {dstOfParam(P_F1_RES), dstOfParam(P_MC_VAL1), dstOfParam(P_F1_DRIVE)};
        for (int i = 0; i < 3; i++) {
            proc.setValue(pMod(i, MM_SRC), (float)(SRC_LFO1 + (i ? 1 : 0)));
            proc.setValue(pMod(i, MM_DST), (float)to[i]);
            proc.setValue(pMod(i, MM_DEPTH), i == 2 ? 60.0f : 40.0f);
        }
        proc.setPlayConfigDetails(0, 2, 48000.0, 512);
        proc.prepareToPlay(48000.0, 512);
        juce::AudioBuffer<float> buf(2, 512);
        auto pulse = [&] {
            for (auto *ch : ed->getChildren())
                if (auto *panel = dynamic_cast<HydratePanel *>(ch)) panel->pulse();
                else if (auto *cp = dynamic_cast<classic::HydratePanel *>(ch)) cp->pulse();
        };
        const int blocks = juce::jmax(2, std::atoi(std::getenv("MODDOT")));
        for (int b = 0; b < blocks; b++) {
            juce::MidiBuffer m;
            if (b == 0) m.addEvent(juce::MidiMessage::noteOn(1, 60, (juce::uint8)110), 0);
            buf.clear();
            proc.processBlock(buf, m);
        }
        pulse();
        std::printf("mod dots: cutoff %.3f, resonance %.3f, drive %.3f, macro 1 %.3f, volume of osc 1 %.3f\n", proc.modShown(P_F1_CUT), proc.modShown(P_F1_RES), proc.modShown(P_F1_DRIVE), proc.modShown(P_MC_VAL1), proc.modShown(P_MX_VOL1));
    }
    auto img = ed->createComponentSnapshot(ed->getLocalBounds(), true, scale);
    juce::File f = juce::File::getCurrentWorkingDirectory().getChildFile(out);
    f.deleteFile();
    juce::FileOutputStream os(f);
    juce::PNGImageFormat().writeImageToStream(img, os);
    std::printf("wrote %s (%d x %d)\n", f.getFullPathName().toRawUTF8(), img.getWidth(), img.getHeight());
    ed.reset();
    return 0;
}
