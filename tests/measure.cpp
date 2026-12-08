/* DURST measured as a Hydrasynth was: C0PYC4T's own plan, runner and analysis (its core, plain C++) play the engine
 * through the CCs of C0PYC4T's HYDRASYNTH device (each CC a knob position, 0..127 -> fromNorm) and print every step's
 * number (cutoff Hz, attack ms ...) as "name<TAB>value" lines, the same numbers as in the Hydrasynth's profile.json.
 *   c++ -O2 -std=c++17 -Idsp -I<c0pyc4t>/core tests/measure.cpp dsp/*.cpp <c0pyc4t>/core/Copycat.cpp -o measure */
#include "Copycat.h"
#include "Engine.h"
#include "Params.h"
#include <cstdio>
#include <cstring>
#include <map>
#include <vector>

using namespace cc;

struct Model {
    hy::Engine e;
    std::vector<std::pair<int64_t, Msg>> queue;
    int64_t t = 0;
    float buf[16] = {}, bufR[16] = {};
    int pos = 16;
    std::map<int, int> M;
    Model()
    {
        using namespace hy;
        e.prepare(48000.0);
        Patch p;
        patchInit(p);
        e.setPatch(p);
        M = {{74, P_F1_CUT}, {71, P_F1_RES}, {50, P_F1_DRIVE}, {81, pEnv(0, EN_ATK)}, {82, pEnv(0, EN_DEC)},
             {83, pEnv(0, EN_SUS)}, {84, pEnv(0, EN_REL)}, {85, pEnv(1, EN_ATK)}, {86, pEnv(1, EN_DEC)}, {87, pEnv(1, EN_SUS)},
             {88, pEnv(1, EN_REL)}, {72, pLfo(0, LF_RATE)}};
    }
    void apply(const Msg &m)
    {
        const int st = m.d[0] & 0xF0;
        if (st == 0x90 && m.d[2] > 0) e.noteOn(m.d[1], m.d[2] / 127.0f);
        else if (st == 0x80 || (st == 0x90 && m.d[2] == 0)) e.noteOff(m.d[1]);
        else if (st == 0xB0) {
            if (m.d[1] == 123) { e.allOff(); return; }
            auto it = M.find(m.d[1]);
            if (it != M.end()) e.setParam(it->second, hy::fromNorm(it->second, m.d[2] / 127.0f));
        }
    }
    float tick()
    {
        if (pos >= 16) {
            for (size_t i = 0; i < queue.size();)
                if (queue[i].first <= t + 16) { apply(queue[i].second); queue.erase(queue.begin() + (long)i); }
                else ++i;
            e.render(buf, bufR, 16);
            pos = 0;
        }
        ++t;
        return 0.5f * (buf[pos] + bufR[pos++]);
    }
};

struct Sink : MidiSink {
    Model &m;
    int64_t base = 0;
    explicit Sink(Model &mm) : m(mm) {}
    void send(int offset, const Msg &msg) override { m.queue.push_back({base + offset + 144, msg}); }
};

int main(int argc, char **argv)
{
    Device d;
    d.name = "HYDRASYNTH";
    static const std::pair<const char *, int> CCS[] = {{"cutoff", 74}, {"resonance", 71}, {"fenv_attack", 81}, {"fenv_decay", 82}, {"fenv_sustain", 83}, {"fenv_release", 84}, {"amp_attack", 85}, {"amp_decay", 86},
        {"amp_sustain", 87}, {"amp_release", 88}, {"drive", 50}};
    for (int r = 0; r < kRoles; r++)
        for (auto &c : CCS)
            if (!std::strcmp(roleKey(r), c.first)) {
                d.ctl[(size_t)r].kind = K_CC;
                d.ctl[(size_t)r].number = c.second;
                d.ctl[(size_t)r].base = 0.0f;
            }
    for (int r = 0; r < kRoles; r++)
        if (!std::strcmp(roleKey(r), "cutoff") || !std::strcmp(roleKey(r), "amp_sustain")) d.ctl[(size_t)r].base = 1.0f;
    std::array<bool, kGroups> groups{};
    groups[G_FILTER] = groups[G_AMP] = true;
    Timing tm;
    auto plan = makePlan(d, groups, argc > 1 ? std::atoi(argv[1]) : D_FINE, tm);
    Model m;
    Runner r;
    r.prepare(48000.0, 20.0f);
    r.start(d, plan, 1, tm);
    Sink sink(m);
    std::vector<float> buf(256);
    Analysis ref;
    for (int64_t blocks = 0; r.state.load() != Runner::DONE && blocks < (int64_t)48000 * 3600 / 256; ++blocks) {
        for (auto &v : buf) v = m.tick();
        const float *ch[1] = {buf.data()};
        sink.base = blocks * 256;
        r.process(ch, 1, 256, sink);
        if (r.state.load() == Runner::WAIT_GO) r.go();
        int k;
        while ((k = r.fetch()) >= 0) {
            auto &t = r.take(k);
            const Step &s = r.plan()[(size_t)t.step];
            Analysis a = analyse(monoOf(t), 48000.0, t, s, r.floorDb.load());
            if (s.test == T_FREF) ref = a;
            if (s.test == T_FILTER || s.test == T_KEYTRACK) filterResponse(a, ref, false);
            std::printf("%s\t%.3f\t%.1f\t%d\n", s.name.c_str(), curveValue(a, s.test), a.rmsDb, (int)a.silent);
            std::fflush(stdout);
            r.release(k);
        }
    }
    return 0;
}
