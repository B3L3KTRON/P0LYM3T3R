#pragma once
// P0LYM3T3R – Klangerzeugung: 9 Klangtypen pro Voice, Sampler, Delay-Send, Master
// Alles allokationsfrei im Audio-Thread; Samples werden über Referenzzählung getauscht.

#include <juce_audio_basics/juce_audio_basics.h>
#include "../core/Music.h"
#include <cmath>

namespace p0ly
{
struct SampleData : juce::ReferenceCountedObject
{
    using Ptr = juce::ReferenceCountedObjectPtr<SampleData>;
    juce::AudioBuffer<float> fwd, rev;  // Original und rückwärts
    double sampleRate = 44100.0;
    juce::String name, path;
    std::vector<float> peaks;           // für die Wellenform-Anzeige, einmal berechnet
};

struct TriggerInfo
{
    Sound  sound;
    float  velocity;     // 0..1
    int    note;         // MIDI-Note
    double lengthSec;    // Gate
    // Sampler
    SampleData* sample = nullptr;
    float  tune = 0, start = 0;
    bool   reverse = false, melodic = false, hold = false;
};

// ---------- kleine DSP-Bausteine ----------
struct Noise { uint32_t s = 0x9E3779B9u; float next() noexcept { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (int32_t) s * (1.0f / 2147483648.0f); } };

struct Svf  // TPT State Variable Filter (Zavalishin)
{
    float g = 0, k = 1, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
    void set (float fc, float q, float sr) noexcept
    {
        fc = juce::jlimit (20.0f, sr * 0.45f, fc);
        g = std::tan (juce::MathConstants<float>::pi * fc / sr); k = 1.0f / q;
        a1 = 1.0f / (1.0f + g * (g + k)); a2 = g * a1; a3 = g * a2;
    }
    void reset() noexcept { ic1 = ic2 = 0; }
    // liefert lp, bp, hp
    inline void process (float x, float& lp, float& bp, float& hp) noexcept
    {
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};

inline float polyBlep (float t, float dt) noexcept
{
    if (t < dt)       { t /= dt; return t + t - t * t - 1.0f; }
    if (t > 1.0f - dt){ t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
    return 0.0f;
}

// ---------- eine klingende Stimme ----------
class Voice
{
public:
    bool active = false;
    uint64_t age = 0;

    void start (const TriggerInfo& ti, double sampleRate, uint64_t stamp)
    {
        info = ti; sr = (float) sampleRate; active = true; age = stamp;
        n = 0; phase = phase2 = 0; f1.reset(); f2.reset(); hp1 = 0; lastIn = 0;
        freq = 440.0f * std::pow (2.0f, (float) (ti.note - 69) / 12.0f);
        gateSamples = (int) std::max (1.0, ti.lengthSec * sampleRate);
        sampleRef = ti.sample;  // hält das Sample am Leben, solange die Stimme spielt
        if (ti.sound == Sound::Sample && sampleRef != nullptr)
        {
            const auto& b = ti.reverse ? sampleRef->rev : sampleRef->fwd;
            pos = (double) juce::jlimit (0.0f, 0.95f, ti.start) * b.getNumSamples();
            const float semis = ti.tune + (ti.melodic ? (float) (ti.note - 60) : 0.0f);
            inc = std::pow (2.0, semis / 12.0) * sampleRef->sampleRate / sampleRate;
        }
        switch (ti.sound)
        {
            case Sound::Snare: f1.set (1400, 0.7f, sr); break;
            case Sound::Hat:   f1.set (7600, 0.9f, sr); break;
            case Sound::Clap:  f1.set (1600, 1.2f, sr); break;
            case Sound::Rim:   f1.set (500, 0.7f, sr); break;
            default: break;
        }
        maxLen = (int) (sr * [&] {
            switch (ti.sound)
            {
                case Sound::Kick:  return 0.5f;
                case Sound::Snare: return 0.3f;
                case Sound::Hat:   return ti.lengthSec > 0.25 ? 0.45f : 0.15f;
                case Sound::Clap:  return 0.35f;
                case Sound::Rim:   return 0.1f;
                case Sound::Bell:  return 1.6f;
                case Sound::Pluck:
                case Sound::Bass:  return (float) ti.lengthSec + 0.4f;
                case Sound::Sample:return 600.0f;
                default:           return 1.0f;
            }
        }());
    }

    // addiert in out[0..num); setzt active=false, wenn die Stimme ausgeklungen ist
    void render (float* out, int num) noexcept
    {
        const float v = info.velocity, isr = 1.0f / sr;
        for (int i = 0; i < num; ++i, ++n)
        {
            if (n >= maxLen) { stop(); return; }
            const float t = (float) n * isr;
            float y = 0;
            switch (info.sound)
            {
                case Sound::Kick:
                {
                    const float f = 42.0f + 123.0f * std::exp (-t * 28.0f);
                    phase += f * isr; if (phase >= 1) phase -= 1;
                    y = std::sin (juce::MathConstants<float>::twoPi * phase) * v * std::exp (-t * 8.0f) * (1.0f - std::exp (-t * 3000.0f));
                    break;
                }
                case Sound::Snare:
                {
                    float lp, bp, hp; f1.process (noise.next(), lp, bp, hp);
                    phase += 185.0f * isr; if (phase >= 1) phase -= 1;
                    const float tri = 4.0f * std::abs (phase - 0.5f) - 1.0f;
                    y = hp * 0.7f * v * std::exp (-t * 20.0f) + tri * 0.55f * v * std::exp (-t * 34.0f);
                    break;
                }
                case Sound::Hat:
                {
                    float lp, bp, hp; f1.process (noise.next(), lp, bp, hp);
                    y = hp * 0.5f * v * std::exp (-t * (info.lengthSec > 0.25 ? 13.0f : 60.0f));
                    break;
                }
                case Sound::Clap:
                {
                    float lp, bp, hp; f1.process (noise.next(), lp, bp, hp);
                    float e = 0;
                    for (int b = 0; b < 3; ++b) { const float tb = t - b * 0.011f; if (tb >= 0 && tb < 0.011f) e = std::max (e, std::exp (-tb * 330.0f)); }
                    if (t >= 0.033f) e = std::max (e, 0.85f * std::exp (-(t - 0.033f) * 22.0f));
                    y = bp * 2.2f * v * e;
                    break;
                }
                case Sound::Rim:
                {
                    phase += 820.0f * isr; if (phase >= 1) phase -= 1;
                    float lp, bp, hp; f1.process (4.0f * std::abs (phase - 0.5f) - 1.0f, lp, bp, hp);
                    y = hp * 0.8f * v * std::exp (-t * 95.0f);
                    break;
                }
                case Sound::Pluck:
                {
                    if ((n & 15) == 0) f1.set (260.0f + (300.0f + 4200.0f * v - 260.0f) * std::exp (-t * 14.0f), 1.6f, sr);
                    const float dt = freq * isr; phase += dt; if (phase >= 1) phase -= 1;
                    const float saw = 2.0f * phase - 1.0f - polyBlep (phase, dt);
                    float lp, bp, hp; f1.process (saw, lp, bp, hp);
                    const float rel = n < gateSamples ? 1.0f : std::exp (-(float) (n - gateSamples) * isr * 12.0f);
                    y = lp * 0.5f * v * std::min (1.0f, t * 330.0f) * std::exp (-t * 2.5f) * rel;
                    break;
                }
                case Sound::Bass:
                {
                    if ((n & 15) == 0) f1.set (180.0f + (200.0f + 1900.0f * v - 180.0f) * std::exp (-t * 16.0f), 4.5f, sr);
                    const float dt = freq * isr; phase += dt; if (phase >= 1) phase -= 1;
                    float p2 = phase + 0.5f; if (p2 >= 1) p2 -= 1;
                    const float sq = (phase < 0.5f ? 1.0f : -1.0f) + polyBlep (phase, dt) - polyBlep (p2, dt);
                    float lp, bp, hp; f1.process (sq, lp, bp, hp);
                    const float rel = n < gateSamples ? 1.0f : std::exp (-(float) (n - gateSamples) * isr * 33.0f);
                    y = lp * 0.45f * v * std::min (1.0f, t * 500.0f) * rel;
                    break;
                }
                case Sound::Bell:
                {
                    phase2 += freq * 3.5f * isr; if (phase2 >= 1) phase2 -= 1;
                    const float idx = 2.2f * v * std::exp (-t * 5.0f);
                    phase += freq * isr; if (phase >= 1) phase -= 1;
                    y = std::sin (juce::MathConstants<float>::twoPi * phase + idx * std::sin (juce::MathConstants<float>::twoPi * phase2)) * 0.38f * v * std::exp (-t * 3.3f) * std::min (1.0f, t * 500.0f);
                    break;
                }
                case Sound::Sample:
                {
                    if (sampleRef == nullptr) { stop(); return; }
                    const auto& b = info.reverse ? sampleRef->rev : sampleRef->fwd;
                    const int len = b.getNumSamples();
                    const int i0 = (int) pos;
                    if (i0 >= len - 1) { stop(); return; }
                    const float fr = (float) (pos - i0);
                    float s = 0;
                    for (int c = 0; c < b.getNumChannels(); ++c) { const float* d = b.getReadPointer (c); s += d[i0] + fr * (d[i0 + 1] - d[i0]); }
                    s /= (float) b.getNumChannels();
                    pos += inc;
                    float env = std::min (1.0f, t * 2000.0f);     // Declick
                    if (! info.hold && n >= gateSamples)
                    {
                        env *= std::exp (-(float) (n - gateSamples) * isr * 70.0f);
                        if (n - gateSamples > (int) (sr * 0.1f)) { stop(); return; }
                    }
                    y = s * v * env;
                    break;
                }
                default: break;
            }
            out[i] += y;
        }
    }

    Sound sound() const noexcept { return info.sound; }
    void stop() noexcept { active = false; sampleRef = nullptr; }

private:
    TriggerInfo info {};
    SampleData::Ptr sampleRef;
    float sr = 44100, freq = 440, phase = 0, phase2 = 0, hp1 = 0, lastIn = 0;
    int n = 0, maxLen = 0, gateSamples = 0;
    double pos = 0, inc = 1;
    Svf f1, f2;
    Noise noise;
};

// ---------- Delay: punktierte Achtel, Tiefpass im Feedback ----------
class DelaySend
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        buf.setSize (2, (int) (sampleRate * 3.0) + 4); buf.clear(); w = 0;
        time.reset (sampleRate, 0.25); time.setCurrentAndTargetValue (sampleRate * 0.375);
    }
    void setBpm (double bpm) noexcept { time.setTargetValue (juce::jlimit (1.0, buf.getNumSamples() - 4.0, 0.75 * 60.0 / bpm * sr)); }
    // in: Mono-Send, out: Stereo-Ausgang (addiert); Ping-Pong-artige Stereobreite
    void process (const float* in, float* L, float* R, int num, float sendGain) noexcept
    {
        const int size = buf.getNumSamples();
        float* dl = buf.getWritePointer (0); float* dr = buf.getWritePointer (1);
        for (int i = 0; i < num; ++i)
        {
            const double d = time.getNextValue();
            double rp = (double) w - d; if (rp < 0) rp += size;
            const int r0 = (int) rp, r1 = (r0 + 1) % size; const float fr = (float) (rp - r0);
            const float yl = dl[r0] + fr * (dl[r1] - dl[r0]);
            const float yr = dr[r0] + fr * (dr[r1] - dr[r0]);
            lpL += 0.32f * (yl - lpL); lpR += 0.32f * (yr - lpR);
            dl[w] = in[i] * sendGain + lpR * 0.42f;   // Kreuzkopplung -> Stereobreite
            dr[w] = lpL * 0.42f;
            L[i] += yl; R[i] += yr;
            if (++w >= size) w = 0;
        }
    }
private:
    juce::AudioBuffer<float> buf;
    juce::SmoothedValue<double> time;
    double sr = 44100; int w = 0; float lpL = 0, lpR = 0;
};

// ---------- Gesamt-Engine ----------
class SoundEngine
{
public:
    static constexpr int kPolyPerVoice = 8;

    void prepare (double sampleRate, int maxBlock)
    {
        sr = sampleRate;
        dry.assign ((size_t) maxBlock, 0.0f); fx.assign ((size_t) maxBlock, 0.0f);
        delay.prepare (sampleRate);
        master.reset (sampleRate, 0.03); send.reset (sampleRate, 0.03);
        for (auto& t : tracks) for (auto& v : t) v.stop();
    }

    void trigger (int track, const TriggerInfo& ti)
    {
        auto& pool = tracks[(size_t) (track & 3)];
        Voice* target = nullptr;
        for (auto& v : pool) if (! v.active) { target = &v; break; }
        if (target == nullptr) { target = &pool[0]; for (auto& v : pool) if (v.age < target->age) target = &v; }
        target->start (ti, sr, ++stamp);
    }

    void setMaster (float g) noexcept { master.setTargetValue (g); }
    void setSend (float g) noexcept   { send.setTargetValue (g); }
    void setBpm (double bpm) noexcept { delay.setBpm (bpm); }

    // rendert [start, start+num) in die Ausgangskanäle (addiert nicht, schreibt)
    void render (juce::AudioBuffer<float>& out, int start, int num) noexcept
    {
        if (num <= 0) return;
        std::fill (dry.begin(), dry.begin() + num, 0.0f);
        std::fill (fx.begin(),  fx.begin()  + num, 0.0f);
        for (auto& t : tracks)
            for (auto& v : t)
                if (v.active) v.render (v.sound() == Sound::Kick ? dry.data() : fx.data(), num);

        float* L = out.getWritePointer (0, start);
        float* R = out.getNumChannels() > 1 ? out.getWritePointer (1, start) : nullptr;
        for (int i = 0; i < num; ++i) { const float s = dry[(size_t) i] + fx[(size_t) i]; L[i] = s; if (R) R[i] = s; }
        delay.process (fx.data(), L, R ? R : L, num, send.getTargetValue());
        for (int i = 0; i < num; ++i)
        {
            const float g = master.getNextValue();
            L[i] = softClip (L[i] * g); if (R) R[i] = softClip (R[i] * g);
        }
        send.skip (num);
    }

private:
    static inline float softClip (float x) noexcept   // sanfter Limiter, transparent unter ~-6 dBFS
    {
        const float a = std::abs (x);
        if (a < 0.5f) return x;
        const float y = 0.5f + (a - 0.5f) / (1.0f + (a - 0.5f) * 2.0f);
        return x < 0 ? -y : y;
    }

    std::array<std::array<Voice, kPolyPerVoice>, 4> tracks;
    std::vector<float> dry, fx;
    DelaySend delay;
    juce::SmoothedValue<float> master { 0.8f }, send { 0.22f };
    double sr = 44100; uint64_t stamp = 0;
};
} // namespace p0ly
