#pragma once
// Skalen, Klänge, Arpeggiator – gemeinsame musikalische Definitionen
#include <array>
#include <vector>
#include <cstdint>

namespace p0ly
{
enum class Sound : int { Sample = 0, Kick, Snare, Hat, Clap, Rim, Pluck, Bass, Bell, Count };
inline const char* const kSoundNames[] { "Sample", "Kick", "Snare", "Hi-Hat", "Clap", "Rim", "Pluck", "Bass", "FM Bell" };

inline bool isMelodicSound (Sound s) noexcept { return s == Sound::Pluck || s == Sound::Bass || s == Sound::Bell; }
inline int  baseNote (Sound s) noexcept { return s == Sound::Bass ? 36 : s == Sound::Bell ? 72 : 60; }
inline int  drumNote (Sound s, int voice) noexcept
{
    switch (s) { case Sound::Kick: return 36; case Sound::Snare: return 38; case Sound::Hat: return 42; case Sound::Clap: return 39; case Sound::Rim: return 37; default: break; }
    constexpr int fallback[] { 36, 38, 42, 46 };
    return fallback[voice & 3];
}

struct Scale { const char* name; std::vector<int> steps; };
inline const std::array<Scale, 8>& scales()
{
    static const std::array<Scale, 8> s {{
        { "minor",      { 0, 2, 3, 5, 7, 8, 10 } },
        { "major",      { 0, 2, 4, 5, 7, 9, 11 } },
        { "dorian",     { 0, 2, 3, 5, 7, 9, 10 } },
        { "phrygian",   { 0, 1, 3, 5, 7, 8, 10 } },
        { "pent min",   { 0, 3, 5, 7, 10 } },
        { "pent maj",   { 0, 2, 4, 7, 9 } },
        { "whole tone", { 0, 2, 4, 6, 8, 10 } },
        { "chromatic",  { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } } }};
    return s;
}
inline const char* const kNoteNames[] { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };

enum class Arp : int { Up = 0, Down, UpDown, Random };
inline const char* const kArpNames[] { "up", "down", "up/dn", "rnd" };

// Note für den c-ten Treffer: Scale-Folding über 'octaves' Oktaven
inline int arpNote (Arp mode, int scaleIndex, int root, int transpose, int base, int octaves, int64_t c, uint32_t rnd) noexcept
{
    const auto& sc = scales()[(size_t) (scaleIndex & 7)].steps;
    const int len = (int) sc.size(), n = len * (octaves < 1 ? 1 : octaves);
    int x;
    switch (mode)
    {
        case Arp::Down:   x = n - 1 - (int) (c % n); break;
        case Arp::Random: x = (int) (rnd % (uint32_t) n); break;
        case Arp::UpDown: { const int64_t p = n > 1 ? 2 * n - 2 : 1, q = c % p; x = (int) (q < n ? q : p - q); break; }
        case Arp::Up:
        default:          x = (int) (c % n); break;
    }
    const int note = base + root + 12 * (x / len) + sc[(size_t) (x % len)] + transpose;
    return note < 0 ? 0 : note > 127 ? 127 : note;
}
} // namespace p0ly
