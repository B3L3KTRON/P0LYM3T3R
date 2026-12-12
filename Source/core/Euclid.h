#pragma once
// P0LYM3T3R – euklidische Sequencer-Engine (ohne JUCE, header-only, testbar)
//
// Die Engine ist zustandslos über der Zeitachse: Welcher Step zu welcher Beat-Position
// gehört, ergibt sich allein aus Position und Parametern. Dadurch ist sie
//  * sample-genau unabhängig von der Blockgröße,
//  * automatisch synchron zum Host-Transport (auch nach Sprüngen und Loops),
//  * deterministisch (Zufallsrichtung über Hash statt Zustand).

#include <array>
#include <cmath>
#include <cstdint>
#include <algorithm>

namespace p0ly
{
constexpr int kVoices   = 4;
constexpr int kMaxSteps = 32;

enum class Dir  : int { Forward = 0, Reverse, PingPong, Random };
enum class Mode : int { Polymeter = 0, Polyrhythm };

// Rate-Multiplikatoren: glatte und krumme Verhältnisse (wie im Web-Prototyp)
constexpr std::array<double, 11> kRates { 0.25, 1.0 / 3.0, 0.5, 2.0 / 3.0, 0.75, 1.0, 4.0 / 3.0, 1.5, 2.0, 3.0, 4.0 };
constexpr int kDefaultRateIndex = 5;

struct VoiceParams
{
    bool   on        = true;
    int    steps     = 16;   // 1..32
    int    events    = 4;    // 0..steps (wird geklemmt)
    int    rotation  = 0;    // wird modulo steps genommen
    int    rateIndex = kDefaultRateIndex;
    double gate      = 0.5;  // Notenlänge = Step * gate * 2
    double swing     = 0.0;  // 0..0.6, verzögert ungerade Steps um swing * Step
    Dir    dir       = Dir::Forward;
};

using Pattern = std::array<uint8_t, kMaxSteps>;

// E(k, n) rotiert: Step s ist Treffer, wenn (s*k) mod n < k  (Bjorklund-äquivalent bis auf Rotation)
inline Pattern makePattern (int steps, int events, int rotation) noexcept
{
    Pattern p {};
    const int n = std::clamp (steps, 1, kMaxSteps);
    const int k = std::clamp (events, 0, n);
    const int r = ((rotation % n) + n) % n;
    if (k == 0) return p;
    for (int s = 0; s < n; ++s)
        if ((s * k) % n < k)
            p[(size_t) ((s + r) % n)] = 1;
    return p;
}

inline uint32_t hash32 (uint64_t x) noexcept   // splitmix64-Finalizer
{
    x += 0x9e3779b97f4a7c15ull;
    x = (x ^ (x >> 30)) * 0xbf58476d1ce4e5b9ull;
    x = (x ^ (x >> 27)) * 0x94d049bb133111ebull;
    return (uint32_t) ((x ^ (x >> 31)) >> 16);
}

// Step-Index aus dem fortlaufenden Zähler c (>= 0) je nach Richtung
inline int stepAt (Dir d, int steps, int64_t c, uint32_t seed = 0) noexcept
{
    const int n = std::max (1, steps);
    switch (d)
    {
        case Dir::Reverse:  return n - 1 - (int) (c % n);
        case Dir::Random:   return (int) (hash32 ((uint64_t) c * 0x2545F4914F6CDD1Dull ^ seed) % (uint32_t) n);
        case Dir::PingPong:
        {
            if (n < 2) return 0;
            const int64_t p = 2 * n - 2, q = c % p;
            return (int) (q < n ? q : p - q);
        }
        case Dir::Forward:
        default:            return (int) (c % n);
    }
}

// Länge eines Steps in Viertelnoten (Beats)
inline double stepBeats (const VoiceParams& v, Mode m) noexcept
{
    const double rate = kRates[(size_t) std::clamp (v.rateIndex, 0, (int) kRates.size() - 1)];
    const int n = std::clamp (v.steps, 1, kMaxSteps);
    return (m == Mode::Polyrhythm ? 4.0 / n : 0.25) / rate;   // Polyrhythmus: ein Zyklus = ein 4/4-Takt
}

struct StepEvent
{
    int     step;         // gespielter Step 0..n-1
    int64_t counter;      // fortlaufender Step-Zähler ab Beat 0
    double  beat;         // exakte Position inkl. Swing
    double  lengthBeats;  // Gate-Länge
};

// Ruft emit(StepEvent) für jeden Treffer im halboffenen Intervall [b0, b1) auf.
// Treffer werden pro Voice in zeitlicher Reihenfolge geliefert.
template <typename Emit>
void collectHits (const VoiceParams& v, Mode m, const Pattern& pat, double b0, double b1, uint32_t seed, Emit&& emit)
{
    if (! v.on || b1 <= b0) return;
    const double len   = stepBeats (v, m);
    const double swing = std::clamp (v.swing, 0.0, 0.95) * len;
    const int    n     = std::clamp (v.steps, 1, kMaxSteps);

    // eine Step-Länge früher anfangen, damit verschobene (geswingte) Steps nicht verloren gehen
    int64_t k    = (int64_t) std::floor ((b0 - swing) / len);
    const int64_t kEnd = (int64_t) std::ceil (b1 / len);
    if (k < 0) k = 0;

    for (; k <= kEnd; ++k)
    {
        const double t = (double) k * len + ((k & 1) ? swing : 0.0);
        if (t < b0 || t >= b1) continue;
        const int s = stepAt (v.dir, n, k, seed);
        if (pat[(size_t) s])
            emit (StepEvent { s, k, t, len * v.gate * 2.0 });
    }
}

// Für die Anzeige: welcher Step läuft an Position b gerade?
inline int stepAtBeat (const VoiceParams& v, Mode m, double b, uint32_t seed = 0) noexcept
{
    if (b < 0) return -1;
    const double len = stepBeats (v, m);
    return stepAt (v.dir, std::clamp (v.steps, 1, kMaxSteps), (int64_t) std::floor (b / len), seed);
}

} // namespace p0ly
