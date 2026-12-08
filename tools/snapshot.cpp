/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (HYDRATE) */
/* A picture of the editor (a PNG), without a window: for checking the panel's drawing.
 *   HydrateShot out.png [scale] [patch] [module] [page]
 *   HydrateShot --patchtest      SAVE a patch, load it again (another instance), and through the host's state
 *   HydrateShot --clicktest      right clicks on controls must change no value; a left click must */
#include "PluginProcessor.h"
#include "PluginEditor.h"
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
    if (out == "--sizetest") {               /* the window opens as it was left */
        HydrateProcessor a;
        a.uiScale = 0.9f;
        a.uiScaleSet = true;
        std::unique_ptr<juce::AudioProcessorEditor> e(a.createEditor());
        double got = (double)e->getWidth() / HydratePanel::W;
        std::printf("left at 0.90 -> opens at %.3f (%d x %d)\n", got, e->getWidth(), e->getHeight());
        e->setSize((int)(HydratePanel::W * 0.7), (int)(HydratePanel::H * 0.7));
        e.reset();
        HydrateProcessor b;                       /* a new instance: the last size used */
        std::unique_ptr<juce::AudioProcessorEditor> e2(b.createEditor());
        double got2 = (double)e2->getWidth() / HydratePanel::W;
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
    ed->setSize(HydratePanel::W, HydratePanel::H);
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
    if (auto *z = std::getenv("HYDRATE_ZOOM"))           /* the section zoom: HYDRATE_ZOOM=<section 0..6> */
        if (auto *he = dynamic_cast<HydrateEditor *>(ed.get())) {
            int sec = std::atoi(z);
            auto tab = HydratePanel::sectionTab(sec).getCentre();
            auto *panel = dynamic_cast<HydratePanel *>(ed->getChildComponent(0));
            if (!panel || panel->tabAt(tab) != sec) { std::printf("the section's name does not find it\n"); return 1; }
            he->zoomTo(sec);
            std::printf("zoomed to section %d\n", he->zoomedSection());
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
