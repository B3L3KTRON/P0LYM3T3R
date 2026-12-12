// Headless-Test des echten Prozessors: Pegel, MIDI-Timing, Stabilität, Sample-Wiedergabe
#include "../Source/PluginProcessor.h"
#include <cstdio>

static int failures = 0;
#define CHECK(c) do { if (!(c)) { ++failures; std::printf ("FAIL %s:%d  %s\n", __FILE__, __LINE__, #c); } } while (0)

int main()
{
    juce::ScopedJuceInitialiser_GUI init;
    const double sr = 48000.0; const int block = 256;
    P0lyProcessor p;
    p.setPlayConfigDetails (0, 2, sr, block);
    p.prepareToPlay (sr, block);
    p.setParam ("run", 1.0f); p.setParam ("bpm", 120.0f);

    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    double peak = 0, sumSq = 0; long n = 0; int noteOns[4] {}, noteOffs = 0; bool finite = true;
    std::vector<long> kickOns;
    const int blocks = (int) (sr * 4.0 / block);   // 4 s = 2 Takte bei 120 BPM
    for (int b = 0; b < blocks; ++b)
    {
        buf.clear(); midi.clear();
        p.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < block; ++i) { const float x = buf.getSample (c, i); finite &= std::isfinite (x); peak = std::max (peak, (double) std::abs (x)); sumSq += x * x; ++n; }
        for (const auto m : midi)
        {
            const auto msg = m.getMessage();
            if (msg.isNoteOn()) { noteOns[msg.getChannel() - 1]++; if (msg.getChannel() == 1) kickOns.push_back ((long) b * block + m.samplePosition); }
            if (msg.isNoteOff()) ++noteOffs;
        }
    }
    const double rms = std::sqrt (sumSq / n);
    std::printf ("peak %.3f  rms %.4f  noteOns A%d B%d C%d D%d  offs %d\n", peak, rms, noteOns[0], noteOns[1], noteOns[2], noteOns[3], noteOffs);
    CHECK (finite);
    CHECK (peak > 0.05 && peak <= 1.0);
    CHECK (noteOns[0] == 8);                 // E(4,16) auf jedem Beat, 8 Beats
    CHECK (noteOns[1] == 4);                 // E(2,16)+4: Backbeat
    // Kick sample-genau auf den Beats: 120 BPM -> 24000 Samples pro Beat
    for (size_t k = 0; k < kickOns.size(); ++k) { if (kickOns[k] != (long) k * 24000) std::printf ("kick %zu at %ld\n", k, kickOns[k]); CHECK (kickOns[k] == (long) k * 24000); }

    // Blockgrößen-Unabhängigkeit: gleiche Kick-Positionen bei 64, 333 und 1024 Samples
    for (int bs : { 64, 333, 1024 })
    {
        P0lyProcessor t; t.setPlayConfigDetails (0, 2, sr, bs); t.prepareToPlay (sr, bs);
        t.setParam ("run", 1.0f); t.setParam ("bpm", 120.0f);
        juce::AudioBuffer<float> bb (2, bs); juce::MidiBuffer mm; std::vector<long> ons; long pos = 0;
        while (pos < (long) (sr * 4.0)) { bb.clear(); mm.clear(); t.processBlock (bb, mm); for (const auto e : mm) if (e.getMessage().isNoteOn() && e.getMessage().getChannel() == 1 && pos + e.samplePosition < (long) (sr * 4.0)) ons.push_back (pos + e.samplePosition); pos += bs; }
        CHECK (ons.size() == 8);
        for (size_t k = 0; k < ons.size(); ++k) CHECK (ons[k] == (long) k * 24000);
    }

    // Stop -> keine weiteren Noten, alle aus
    p.setParam ("run", 0.0f);
    buf.clear(); midi.clear(); p.processBlock (buf, midi);
    bool allOff = false; for (const auto m : midi) allOff |= m.getMessage().isAllNotesOff();
    CHECK (allOff);

    // Sample laden (WAV) und als Voice D abspielen
    juce::File wav = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("p0ly_test.wav");
    {
        juce::WavAudioFormat fmt; wav.deleteFile();
        std::unique_ptr<juce::AudioFormatWriter> w (fmt.createWriterFor (new juce::FileOutputStream (wav), 44100, 1, 16, {}, 0));
        juce::AudioBuffer<float> s (1, 22050);
        for (int i = 0; i < 22050; ++i) s.setSample (0, i, 0.5f * std::sin (i * 0.05f));
        w->writeFromAudioSampleBuffer (s, 0, 22050);
    }
    CHECK (p.loadSample (3, wav).isEmpty());
    CHECK ((int) p.param ("v3_snd") == 0);
    for (int i = 0; i < 3; ++i) p.setParam (ids::v (i, "on"), 0.0f);
    p.setParam ("output", 1.0f);   // nur Audio
    p.setParam ("run", 1.0f);
    double smpPeak = 0;
    for (int b = 0; b < (int) (sr * 2 / block); ++b) { buf.clear(); midi.clear(); p.processBlock (buf, midi); smpPeak = std::max (smpPeak, (double) buf.getMagnitude (0, block)); CHECK (midi.isEmpty()); }
    std::printf ("sample peak %.3f\n", smpPeak);
    CHECK (smpPeak > 0.1);
    CHECK (p.loadSample (2, juce::File ("/nonexistent.wav")).isNotEmpty());

    // State-Roundtrip
    juce::MemoryBlock mb; p.getStateInformation (mb);
    P0lyProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
    CHECK ((int) q.param ("output") == 1);
    CHECK (q.getSample (3) != nullptr);

    // CPU: 60 s Audio mit allen Voices rendern
    for (int i = 0; i < 4; ++i) p.setParam (ids::v (i, "on"), 1.0f);
    const auto t0 = juce::Time::getMillisecondCounterHiRes();
    const int cpuBlocks = (int) (sr * 60 / block);
    for (int b = 0; b < cpuBlocks; ++b) { buf.clear(); midi.clear(); p.processBlock (buf, midi); }
    const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
    std::printf ("60 s Audio in %.0f ms  ->  %.2f %% eines Kerns\n", ms, ms / 600.0);

    wav.deleteFile();
    if (failures == 0) std::printf ("render-test bestanden\n");
    return failures == 0 ? 0 : 1;
}
