#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_devices/juce_audio_devices.h>
#include "core/Euclid.h"
#include "core/Music.h"
#include "dsp/SoundEngine.h"

namespace ids
{
    inline juce::String v (int i, const char* name) { return "v" + juce::String (i) + "_" + name; }
}

class P0lyProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    P0lyProcessor();
    ~P0lyProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "P0LYM3T3R"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return true; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // ---- für den Editor (Message-Thread) ----
    juce::AudioProcessorValueTreeState apvts;
    std::array<std::array<std::atomic<uint8_t>, p0ly::kMaxSteps>, p0ly::kVoices> velocity;

    juce::String loadSample (int voice, const juce::File& file, bool selectSampleSound = true);   // leerer String = ok, sonst Fehlertext
    void setParam (const juce::String& id, float value);
    float param (const juce::String& id) const { return apvts.getRawParameterValue (id)->load(); }
    p0ly::SampleData::Ptr getSample (int voice) const { const juce::SpinLock::ScopedLockType l (sampleLock); return samples[(size_t) voice]; }
    p0ly::VoiceParams voiceParams (int v) const;
    p0ly::Mode mode() const;
    void randomizeVoice (int v);
    void randomizeAll();
    void requestResync() noexcept { resyncFlag.store (true); }

    // Anzeige-Zustand, vom Audio-Thread geschrieben
    std::array<std::atomic<int>, p0ly::kVoices> uiStep;
    std::atomic<bool> uiRunning { false };
    std::atomic<bool> hostSynced { false };
    juce::String midiPortName() const { return virtualOut != nullptr ? virtualOut->getName() : juce::String(); }

    static constexpr uint32_t kSeed = 0x5EED1234u;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void timerCallback() override;   // gibt ausgetauschte Samples außerhalb des Audio-Threads frei

    struct VoiceParamPtrs
    {
        std::atomic<float> *on, *snd, *steps, *ev, *rot, *rate, *gate, *swing, *dir, *arp, *oct, *tune, *start, *rev, *mel;
    };
    std::array<VoiceParamPtrs, p0ly::kVoices> vp {};
    std::atomic<float> *pRun, *pBpm, *pMode, *pScale, *pRoot, *pTrans, *pDelay, *pMaster, *pOutput;

    p0ly::SoundEngine engine;
    double sr = 44100.0;

    // Zeitbasis
    double anchorBeat = 0.0, anchorBpm = 120.0, expectedBeat = -1.0;
    int64_t sampleClock = 0, anchorSample = 0;
    bool wasRunning = false;
    std::atomic<bool> resyncFlag { false };
    std::array<int64_t, p0ly::kVoices> hitCounter {};

    // MIDI-Note-Offs
    struct PendingOff { int channel, note; int64_t samplesLeft; };
    std::array<PendingOff, 128> pending {};
    int numPending = 0;
    std::unique_ptr<juce::MidiOutput> virtualOut;   // Standalone: virtueller CoreMIDI-Port
    juce::MidiBuffer virtualBuffer;

    // Samples
    mutable juce::SpinLock sampleLock;
    std::array<p0ly::SampleData::Ptr, p0ly::kVoices> samples;
    juce::ReferenceCountedArray<p0ly::SampleData> releasePool;
    juce::AudioFormatManager formats;

    struct Event { int offset, voice; p0ly::StepEvent ev; };
    std::vector<Event> events;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (P0lyProcessor)
};
