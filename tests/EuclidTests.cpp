// Unit-Tests für die euklidische Engine (ohne Framework, läuft per ctest)
#include "../Source/core/Euclid.h"
#include <cstdio>
#include <random>
#include <string>
#include <vector>

using namespace p0ly;
static int failures = 0;
#define CHECK(cond) do { if (!(cond)) { ++failures; std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); } } while (0)

static std::string str (const Pattern& p, int n)
{
    std::string s;
    for (int i = 0; i < n; ++i) s += p[(size_t) i] ? 'x' : '.';
    return s;
}

static std::vector<StepEvent> run (const VoiceParams& v, Mode m, double b0, double b1)
{
    std::vector<StepEvent> out;
    const auto pat = makePattern (v.steps, v.events, v.rotation);
    collectHits (v, m, pat, b0, b1, 1234u, [&] (const StepEvent& e) { out.push_back (e); });
    return out;
}

int main()
{
    // --- Muster ---
    CHECK (str (makePattern (8, 3, 0), 8) == "x..x..x.");
    CHECK (str (makePattern (16, 2, 4), 16) == "....x.......x...");
    CHECK (str (makePattern (8, 0, 0), 8) == "........");
    CHECK (str (makePattern (5, 5, 0), 5) == "xxxxx");
    CHECK (str (makePattern (5, 9, 0), 5) == "xxxxx");                 // Events werden geklemmt
    CHECK (str (makePattern (8, 3, 9), 8) == str (makePattern (8, 3, 1), 8));   // Rotation modulo n
    for (int n = 1; n <= kMaxSteps; ++n)
        for (int k = 0; k <= n; ++k)
        {
            const auto p = makePattern (n, k, 0);
            int c = 0; for (int i = 0; i < n; ++i) c += p[(size_t) i];
            CHECK (c == k);
            // maximal gleichmäßig: Abstände unterscheiden sich höchstens um 1
            if (k > 1)
            {
                int first = -1, prev = -1, mn = 99, mx = 0;
                for (int i = 0; i < n; ++i) if (p[(size_t) i]) { if (prev >= 0) { mn = std::min (mn, i - prev); mx = std::max (mx, i - prev); } else first = i; prev = i; }
                const int wrap = first + n - prev; mn = std::min (mn, wrap); mx = std::max (mx, wrap);
                CHECK (mx - mn <= 1);
            }
        }

    // --- Richtungen ---
    {
        std::string f, r, pp;
        for (int c = 0; c < 10; ++c) { f += char ('0' + stepAt (Dir::Forward, 5, c)); r += char ('0' + stepAt (Dir::Reverse, 5, c)); pp += char ('0' + stepAt (Dir::PingPong, 5, c)); }
        CHECK (f == "0123401234");
        CHECK (r == "4321043210");
        CHECK (pp == "0123432101");
        CHECK (stepAt (Dir::PingPong, 1, 7) == 0);
        bool inRange = true, varied = false; int first = stepAt (Dir::Random, 7, 0, 99);
        for (int c = 0; c < 200; ++c) { const int s = stepAt (Dir::Random, 7, c, 99); inRange &= (s >= 0 && s < 7); varied |= (s != first); }
        CHECK (inRange && varied);
        CHECK (stepAt (Dir::Random, 7, 42, 5) == stepAt (Dir::Random, 7, 42, 5));   // deterministisch
    }

    // --- Timing: Polymeter, 16tel, E(4,16) -> genau auf jedem Beat ---
    {
        VoiceParams v; v.steps = 16; v.events = 4;
        const auto e = run (v, Mode::Polymeter, 0.0, 4.0);
        CHECK (e.size() == 4);
        for (size_t i = 0; i < e.size(); ++i) CHECK (std::abs (e[i].beat - (double) i) < 1e-9);
        CHECK (std::abs (e[0].lengthBeats - 0.25) < 1e-9);   // gate .5 * 2 * 1/16
    }
    // --- Polyrhythmus: 5 Steps füllen genau einen Takt ---
    {
        VoiceParams v; v.steps = 5; v.events = 5;
        const auto e = run (v, Mode::Polyrhythm, 0.0, 4.0);
        CHECK (e.size() == 5);
        CHECK (std::abs (e[1].beat - 0.8) < 1e-9);
    }
    // --- Rate 2/3 ---
    {
        VoiceParams v; v.steps = 4; v.events = 4; v.rateIndex = 3;   // 2/3x -> Step = 0.375 Beats
        const auto e = run (v, Mode::Polymeter, 0.0, 3.0);
        CHECK (e.size() == 8);
        CHECK (std::abs (e[1].beat - 0.375) < 1e-9);
    }
    // --- Swing verschiebt nur ungerade Steps ---
    {
        VoiceParams v; v.steps = 4; v.events = 4; v.swing = 0.5;
        const auto e = run (v, Mode::Polymeter, 0.0, 1.0);
        CHECK (e.size() == 4);
        CHECK (std::abs (e[0].beat - 0.0) < 1e-9);
        CHECK (std::abs (e[1].beat - 0.375) < 1e-9);
        CHECK (std::abs (e[2].beat - 0.5) < 1e-9);
    }
    // --- Voice aus -> keine Events ---
    { VoiceParams v; v.on = false; CHECK (run (v, Mode::Polymeter, 0, 8).empty()); }

    // --- Blockgrößen-Invarianz: beliebige Blockaufteilung liefert exakt dieselben Events ---
    {
        std::mt19937 rng (7);
        for (int trial = 0; trial < 300; ++trial)
        {
            VoiceParams v;
            v.steps = 1 + (int) (rng() % 32); v.events = (int) (rng() % (v.steps + 1)); v.rotation = (int) (rng() % 32);
            v.rateIndex = (int) (rng() % kRates.size()); v.swing = (rng() % 60) / 100.0; v.dir = (Dir) (rng() % 4);
            const Mode m = (Mode) (rng() % 2);
            const double end = 16.0;
            const auto whole = run (v, m, 0.0, end);
            std::vector<StepEvent> parts;
            const auto pat = makePattern (v.steps, v.events, v.rotation);
            double b = 0;
            while (b < end)
            {
                const double nb = std::min (end, b + (1 + rng() % 600) / 1000.0);
                collectHits (v, m, pat, b, nb, 1234u, [&] (const StepEvent& e) { parts.push_back (e); });
                b = nb;
            }
            CHECK (whole.size() == parts.size());
            for (size_t i = 0; i < std::min (whole.size(), parts.size()); ++i)
                CHECK (whole[i].counter == parts[i].counter && whole[i].step == parts[i].step && std::abs (whole[i].beat - parts[i].beat) < 1e-12);
        }
    }
    // --- Host-Sprung: Start mitten im Takt liefert dieselben Positionen wie ein Lauf ab 0 ---
    {
        VoiceParams v; v.steps = 13; v.events = 5; v.dir = Dir::PingPong;
        const auto all = run (v, Mode::Polymeter, 0.0, 20.0);
        const auto late = run (v, Mode::Polymeter, 7.3, 20.0);
        size_t j = 0; while (j < all.size() && all[j].beat < 7.3) ++j;
        CHECK (all.size() - j == late.size());
        for (size_t i = 0; i < late.size(); ++i) CHECK (late[i].step == all[j + i].step);
    }

    if (failures == 0) std::printf ("alle Tests bestanden\n");
    return failures == 0 ? 0 : 1;
}
