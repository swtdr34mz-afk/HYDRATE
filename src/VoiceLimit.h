#pragma once
/* VOICE LIMIT on the display (VOICE, page 3), for both layouts: the instrument's (kept with the project), not a patch's */
#include "SwtdGesture.h"
#include "Engine.h"
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

template <class Entry> Entry voiceLimitEntry(juce::AudioProcessorValueTreeState &s)
{
    auto *q = s.getParameter("voice_limit");
    Entry e;
    e.label = "VoiceLim";
    e.text = [q] { return q->getCurrentValueAsText(); };
    e.getN = [q] { return q->getValue(); };
    e.setN = [q](float n) { q->setValueNotifyingHost(q->convertTo0to1(std::round(q->convertFrom0to1(juce::jlimit(0.0f, 1.0f, n))))); };
    e.begin = [q] { swtd::gestureBegin(q); };
    e.end = [q] { swtd::gestureEnd(q); };
    e.stepN = 1.0f / (float)(hy::MAXV - 1);
    e.defN = 1.0f;
    e.host = q;
    return e;
}

/* a click on its field: the numbers as a list */
inline void voiceLimitMenu(juce::RangedAudioParameter *q, juce::Component &panel, juce::Rectangle<int> at)
{
    juce::PopupMenu m;
    const int cur = (int)std::lround(q->convertFrom0to1(q->getValue()));
    m.addSectionHeader("VOICE LIMIT (less CPU)");
    m.addItem(hy::MAXV, "Off", true, cur >= hy::MAXV);
    for (int k = hy::MAXV - 1; k >= 1; --k)
        m.addItem(k, juce::String(k) + (k == 1 ? " voice" : " voices"), true, cur == k);
    juce::Component::SafePointer<juce::Component> safe(&panel);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetScreenArea(at).withInitiallySelectedItem(cur), [safe, q](int r) {
        if (safe == nullptr || r <= 0)
            return;
        swtd::gestureBegin(q);
        q->setValueNotifyingHost(q->convertTo0to1((float)r));
        swtd::gestureEnd(q);
        safe->repaint();
    });
}
