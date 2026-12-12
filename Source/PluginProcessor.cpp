#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace p0ly;

// ============================ Parameter ============================
juce::AudioProcessorValueTreeState::ParameterLayout P0lyProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pid = [] (const String& id) { return ParameterID { id, 1 }; };

    StringArray scaleNames, noteNames, soundNames, arpNames, rateNames;
    for (auto& s : scales()) scaleNames.add (s.name);
    for (auto* n : kNoteNames) noteNames.add (n);
    for (auto* n : kSoundNames) soundNames.add (n);
    for (auto* n : kArpNames) arpNames.add (n);
    for (auto* n : { "1/4x", "1/3x", "1/2x", "2/3x", "3/4x", "1x", "4/3x", "3/2x", "2x", "3x", "4x" }) rateNames.add (n);

    l.add (std::make_unique<AudioParameterBool>   (pid ("run"), "Run", false));
    l.add (std::make_unique<AudioParameterFloat>  (pid ("bpm"), "BPM", NormalisableRange<float> (30.0f, 260.0f, 0.1f), 118.0f));
    l.add (std::make_unique<AudioParameterChoice> (pid ("mode"), "Mode", StringArray { "Polymeter", "Polyrhythm" }, 0));
    l.add (std::make_unique<AudioParameterChoice> (pid ("scale"), "Scale", scaleNames, 0));
    l.add (std::make_unique<AudioParameterChoice> (pid ("root"), "Root", noteNames, 9));
    l.add (std::make_unique<AudioParameterInt>    (pid ("trans"), "Transpose", -24, 24, 0));
    l.add (std::make_unique<AudioParameterFloat>  (pid ("delay"), "Delay Send", NormalisableRange<float> (0.0f, 0.8f), 0.22f));
    l.add (std::make_unique<AudioParameterFloat>  (pid ("master"), "Master", NormalisableRange<float> (0.0f, 1.0f), 0.8f));
    l.add (std::make_unique<AudioParameterChoice> (pid ("output"), "Output", StringArray { "Audio + MIDI", "Audio", "MIDI" }, 0));

    struct Def { int snd, steps, ev, rot, gate100, swing100, arp, oct; };
    const Def defs[] { { 1, 16, 4, 0, 50, 0, 0, 1 }, { 2, 16, 2, 4, 50, 0, 0, 1 }, { 3, 16, 11, 1, 30, 16, 0, 1 }, { 6, 13, 5, 0, 60, 0, 2, 2 } };

    for (int i = 0; i < kVoices; ++i)
    {
        const auto& d = defs[i];
        const String L = String::charToString ((juce_wchar) ('A' + i)) + " ";
        auto g = std::make_unique<AudioProcessorParameterGroup> ("voice" + String (i), "Voice " + L, "|");
        g->addChild (std::make_unique<AudioParameterBool>   (pid (ids::v (i, "on")),    L + "On", true));
        g->addChild (std::make_unique<AudioParameterChoice> (pid (ids::v (i, "snd")),   L + "Sound", soundNames, d.snd));
        g->addChild (std::make_unique<AudioParameterInt>    (pid (ids::v (i, "steps")), L + "Steps", 1, kMaxSteps, d.steps));
        g->addChild (std::make_unique<AudioParameterInt>    (pid (ids::v (i, "ev")),    L + "Events", 0, kMaxSteps, d.ev));
        g->addChild (std::make_unique<AudioParameterInt>    (pid (ids::v (i, "rot")),   L + "Rotation", 0, kMaxSteps - 1, d.rot));
        g->addChild (std::make_unique<AudioParameterChoice> (pid (ids::v (i, "rate")),  L + "Rate", rateNames, kDefaultRateIndex));
        g->addChild (std::make_unique<AudioParameterFloat>  (pid (ids::v (i, "gate")),  L + "Gate", NormalisableRange<float> (0.05f, 4.0f, 0.05f), d.gate100 / 100.0f));
        g->addChild (std::make_unique<AudioParameterFloat>  (pid (ids::v (i, "swing")), L + "Swing", NormalisableRange<float> (0.0f, 0.6f, 0.01f), d.swing100 / 100.0f));
        g->addChild (std::make_unique<AudioParameterChoice> (pid (ids::v (i, "dir")),   L + "Direction", StringArray { "Forward", "Reverse", "Ping-Pong", "Random" }, 0));
        g->addChild (std::make_unique<AudioParameterChoice> (pid (ids::v (i, "arp")),   L + "Arp", arpNames, d.arp));
        g->addChild (std::make_unique<AudioParameterInt>    (pid (ids::v (i, "oct")),   L + "Octaves", 1, 4, d.oct));
        g->addChild (std::make_unique<AudioParameterInt>    (pid (ids::v (i, "tune")),  L + "Tune", -24, 24, 0));
        g->addChild (std::make_unique<AudioParameterFloat>  (pid (ids::v (i, "start")), L + "Start", NormalisableRange<float> (0.0f, 0.95f, 0.01f), 0.0f));
        g->addChild (std::make_unique<AudioParameterBool>   (pid (ids::v (i, "rev")),   L + "Reverse", false));
        g->addChild (std::make_unique<AudioParameterBool>   (pid (ids::v (i, "mel")),   L + "Melodic", false));
        l.add (std::move (g));
    }
    return l;
}

P0lyProcessor::P0lyProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "P0LYM3T3R", createLayout())
{
    auto raw = [this] (const juce::String& id) { return apvts.getRawParameterValue (id); };
    pRun = raw ("run"); pBpm = raw ("bpm"); pMode = raw ("mode"); pScale = raw ("scale"); pRoot = raw ("root");
    pTrans = raw ("trans"); pDelay = raw ("delay"); pMaster = raw ("master"); pOutput = raw ("output");
    for (int i = 0; i < kVoices; ++i)
    {
        auto r = [&] (const char* n) { return raw (ids::v (i, n)); };
        vp[(size_t) i] = { r ("on"), r ("snd"), r ("steps"), r ("ev"), r ("rot"), r ("rate"), r ("gate"), r ("swing"),
                           r ("dir"), r ("arp"), r ("oct"), r ("tune"), r ("start"), r ("rev"), r ("mel") };
        for (auto& v : velocity[(size_t) i]) v.store (100);
        uiStep[(size_t) i].store (-1);
    }
    const uint8_t defVel[] { 115, 100, 80, 95 };
    for (int i = 0; i < kVoices; ++i) for (auto& v : velocity[(size_t) i]) v.store (defVel[i]);

    formats.registerBasicFormats();   // WAV, AIFF, FLAC, Ogg, (macOS: CoreAudio -> MP3, M4A, CAF)
    events.reserve (512);
    startTimer (1000);
}

P0lyProcessor::~P0lyProcessor() { stopTimer(); }

bool P0lyProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void P0lyProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    engine.prepare (sampleRate, juce::jmax (samplesPerBlock, 32));
    virtualBuffer.ensureSize (2048);
   #if JUCE_MAC || JUCE_LINUX
    if (wrapperType == wrapperType_Standalone && virtualOut == nullptr)
    {
        virtualOut = juce::MidiOutput::createNewDevice ("P0LYM3T3R");
        if (virtualOut != nullptr) virtualOut->startBackgroundThread();
    }
   #endif
}

VoiceParams P0lyProcessor::voiceParams (int i) const
{
    const auto& p = vp[(size_t) i];
    VoiceParams v;
    v.on = p.on->load() > 0.5f;
    v.steps = juce::jlimit (1, kMaxSteps, (int) p.steps->load());
    v.events = juce::jlimit (0, v.steps, (int) p.ev->load());
    v.rotation = (int) p.rot->load() % v.steps;
    v.rateIndex = (int) p.rate->load();
    v.gate = p.gate->load();
    v.swing = p.swing->load();
    v.dir = (Dir) (int) p.dir->load();
    return v;
}
Mode P0lyProcessor::mode() const { return (Mode) (int) pMode->load(); }

// ============================ Audio ============================
void P0lyProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int N = buffer.getNumSamples();
    midi.clear();   // eingehendes MIDI wird (noch) nicht ausgewertet

    // --- Zeitbasis: Host-Transport, sonst interne Clock ---
    double bpm = pBpm->load(), b0 = 0.0;
    bool running = false, synced = false;
    if (wrapperType != wrapperType_Standalone)
        if (auto* ph = getPlayHead())
            if (auto pos = ph->getPosition())
                if (pos->getIsPlaying() && pos->getPpqPosition().hasValue())
                {
                    b0 = *pos->getPpqPosition();
                    if (pos->getBpm().hasValue()) bpm = *pos->getBpm();
                    running = synced = true;
                }
    const double bps = bpm / 60.0 / sr;
    if (! synced && pRun->load() > 0.5f)
    {
        // interne Clock in ganzen Samples, Tempowechsel setzen einen neuen Anker -> keine Drift
        if (! wasRunning || resyncFlag.exchange (false)) { anchorBeat = 0.0; anchorSample = sampleClock = 0; anchorBpm = bpm; }
        if (bpm != anchorBpm) { anchorBeat += (double) (sampleClock - anchorSample) * anchorBpm / 60.0 / sr; anchorSample = sampleClock; anchorBpm = bpm; }
        b0 = anchorBeat + (double) (sampleClock - anchorSample) * bps;
        sampleClock += N;
        running = true;
    }
    if (synced) resyncFlag.store (false);   // im Host-Sync bestimmt der Host die Position

    // Kontinuierlicher Transport: Fenster lückenlos an den letzten Block anschließen
    const bool continuous = running && expectedBeat >= 0.0 && std::abs (b0 - expectedBeat) <= bps * 2.0;
    if (continuous) b0 = expectedBeat;
    else hitCounter.fill (0);   // Sprung (Loop, Locate, Neustart) -> Arp-Zähler zurücksetzen
    const double b1 = b0 + N * bps;
    expectedBeat = running ? b1 : -1.0;

    // Fenster um 1/1000 Sample versetzen: ein Event genau auf einer Blockgrenze gehört eindeutig zum späteren Block
    const double eps = 1.0e-3 * bps, w0 = b0 - eps, w1 = b1 - eps;

    // Samples für diesen Block (ohne Blockieren)
    std::array<SampleData*, kVoices> smp {};
    {
        const juce::SpinLock::ScopedTryLockType l (sampleLock);
        if (l.isLocked()) for (int i = 0; i < kVoices; ++i) smp[(size_t) i] = samples[(size_t) i].get();
    }

    const int outMode = (int) pOutput->load();
    const bool audioOn = outMode != 2, midiOn = outMode != 1;
    engine.setMaster (pMaster->load());
    engine.setSend (pDelay->load());
    engine.setBpm (bpm);

    // --- Events sammeln (sample-genau) ---
    events.clear();
    const Mode m = mode();
    if (running)
        for (int i = 0; i < kVoices; ++i)
        {
            const auto v = voiceParams (i);
            const auto pat = makePattern (v.steps, v.events, v.rotation);
            collectHits (v, m, pat, w0, w1, kSeed + (uint32_t) i, [&] (const StepEvent& e) {
                const int off = juce::jlimit (0, N - 1, (int) std::floor ((e.beat - b0) / bps + 1.0e-3));
                events.push_back ({ off, i, e });
            });
            uiStep[(size_t) i].store (stepAtBeat (v, m, b1, kSeed + (uint32_t) i));
        }
    else
        for (auto& s : uiStep) s.store (-1);
    std::stable_sort (events.begin(), events.end(), [] (const Event& a, const Event& b) { return a.offset < b.offset; });

    // --- MIDI: fällige Note-Offs ---
    for (int k = 0; k < numPending;)
    {
        auto& p = pending[(size_t) k];
        if (p.samplesLeft < N)
        {
            midi.addEvent (juce::MidiMessage::noteOff (p.channel, p.note), (int) juce::jmax<int64_t> (0, p.samplesLeft));
            pending[(size_t) k] = pending[(size_t) --numPending];
        }
        else { p.samplesLeft -= N; ++k; }
    }
    if (! running && wasRunning)   // Stop: alles abschalten
    {
        for (int k = 0; k < numPending; ++k) midi.addEvent (juce::MidiMessage::noteOff (pending[(size_t) k].channel, pending[(size_t) k].note), 0);
        numPending = 0;
        for (int ch = 1; ch <= kVoices; ++ch) midi.addEvent (juce::MidiMessage::allNotesOff (ch), 0);
    }
    wasRunning = running;
    hostSynced.store (synced);
    uiRunning.store (running);

    // --- Rendern zwischen den Events ---
    const int scaleIdx = (int) pScale->load(), root = (int) pRoot->load(), trans = (int) pTrans->load();
    int cursor = 0;
    for (const auto& e : events)
    {
        if (audioOn && e.offset > cursor) { engine.render (buffer, cursor, e.offset - cursor); cursor = e.offset; }
        const auto& p = vp[(size_t) e.voice];
        const auto snd = (Sound) (int) p.snd->load();
        const bool melodicSample = snd == Sound::Sample && p.mel->load() > 0.5f;
        const int velo = juce::jlimit (1, 127, (int) velocity[(size_t) e.voice][(size_t) e.ev.step].load());
        int note;
        if (isMelodicSound (snd) || melodicSample)
            note = arpNote ((Arp) (int) p.arp->load(), scaleIdx, root, trans, baseNote (snd), (int) p.oct->load(),
                            hitCounter[(size_t) e.voice]++, hash32 ((uint64_t) e.ev.counter ^ (kSeed << 1)));
        else
            note = drumNote (snd, e.voice);
        const double lenSec = e.ev.lengthBeats * 60.0 / bpm;

        if (audioOn)
        {
            TriggerInfo ti { snd, velo / 127.0f, note, lenSec };
            ti.sample = smp[(size_t) e.voice];
            ti.tune = p.tune->load(); ti.start = p.start->load();
            ti.reverse = p.rev->load() > 0.5f; ti.melodic = melodicSample; ti.hold = p.gate->load() >= 3.99f;
            if (snd != Sound::Sample || ti.sample != nullptr) engine.trigger (e.voice, ti);
        }
        if (midiOn)
        {
            const int ch = e.voice + 1;
            midi.addEvent (juce::MidiMessage::noteOn (ch, note, (juce::uint8) velo), e.offset);
            const int64_t len = juce::jmax<int64_t> (1, (int64_t) (lenSec * sr));
            if (e.offset + len < N) midi.addEvent (juce::MidiMessage::noteOff (ch, note), (int) (e.offset + len));
            else if (numPending < (int) pending.size()) pending[(size_t) numPending++] = { ch, note, e.offset + len - N };
        }
    }
    if (audioOn) engine.render (buffer, cursor, N - cursor);
    else buffer.clear();

    // Standalone: zusätzlich an den virtuellen MIDI-Port
    if (virtualOut != nullptr && ! midi.isEmpty())
        virtualOut->sendBlockOfMessages (midi, juce::Time::getMillisecondCounterHiRes() + 2.0, sr);
}

// ============================ Samples ============================
juce::String P0lyProcessor::loadSample (int voice, const juce::File& file, bool selectSampleSound)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr) return file.getFileName() + ": format nicht lesbar";
    if (reader->lengthInSamples > (juce::int64) (reader->sampleRate * 600)) return file.getFileName() + ": länger als 10 min";

    SampleData::Ptr d = new SampleData();
    const int len = (int) reader->lengthInSamples, ch = (int) juce::jmin (2u, reader->numChannels);
    d->fwd.setSize (ch, len + 1); d->fwd.clear();
    reader->read (&d->fwd, 0, len, 0, true, ch > 1);
    d->rev.makeCopyOf (d->fwd);
    d->rev.reverse (0, len);
    d->sampleRate = reader->sampleRate; d->name = file.getFileName(); d->path = file.getFullPathName();
    d->peaks.resize (600);
    const float* src = d->fwd.getReadPointer (0);
    const int stepN = juce::jmax (1, len / 600);
    for (int x = 0; x < 600; ++x)
    {
        float mx = 0; for (int k = x * stepN, e = juce::jmin (len, k + stepN); k < e; ++k) mx = juce::jmax (mx, std::abs (src[k]));
        d->peaks[(size_t) x] = mx;
    }
    {
        const juce::SpinLock::ScopedLockType l (sampleLock);
        if (samples[(size_t) voice] != nullptr) releasePool.add (samples[(size_t) voice]);
        samples[(size_t) voice] = d;
    }
    releasePool.add (d);
    if (selectSampleSound) setParam (ids::v (voice, "snd"), (float) (int) Sound::Sample);
    return {};
}

void P0lyProcessor::timerCallback()
{
    // Nur Objekte freigeben, die niemand mehr hält (Pool-Referenz + ggf. aktiver Slot)
    for (int i = releasePool.size(); --i >= 0;)
    {
        auto* o = releasePool.getObjectPointerUnchecked (i);
        bool inSlot = false;
        { const juce::SpinLock::ScopedLockType l (sampleLock); for (auto& s : samples) inSlot |= (s.get() == o); }
        if (! inSlot && o->getReferenceCount() == 1) releasePool.remove (i);
    }
}

// ============================ Zufall ============================
void P0lyProcessor::setParam (const juce::String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

void P0lyProcessor::randomizeVoice (int i)
{
    auto& r = juce::Random::getSystemRandom();
    const int steps = 5 + r.nextInt (12);
    setParam (ids::v (i, "steps"), (float) steps);
    setParam (ids::v (i, "ev"), (float) (1 + r.nextInt (steps - 1)));
    setParam (ids::v (i, "rot"), (float) r.nextInt (steps));
    const int rates[] { 5, 5, 5, 2, 8, 3, 7, 4 };
    setParam (ids::v (i, "rate"), (float) rates[r.nextInt (8)]);
    setParam (ids::v (i, "swing"), r.nextFloat() < 0.35f ? r.nextFloat() * 0.3f : 0.0f);
    const float gates[] { 0.25f, 0.5f, 0.5f, 1.0f, 2.0f };
    setParam (ids::v (i, "gate"), gates[r.nextInt (5)]);
    const int dirs[] { 0, 0, 0, 1, 2, 3 };
    setParam (ids::v (i, "dir"), (float) dirs[r.nextInt (6)]);
    setParam (ids::v (i, "arp"), (float) r.nextInt (4));
    for (auto& v : velocity[(size_t) i]) v.store ((uint8_t) (60 + r.nextInt (68)));
}
void P0lyProcessor::randomizeAll() { for (int i = 0; i < kVoices; ++i) randomizeVoice (i); }

// ============================ State ============================
void P0lyProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    juce::ValueTree extra ("EXTRA");
    for (int i = 0; i < kVoices; ++i)
    {
        juce::StringArray vel;
        for (auto& v : velocity[(size_t) i]) vel.add (juce::String ((int) v.load()));
        extra.setProperty ("vel" + juce::String (i), vel.joinIntoString (","), nullptr);
        if (auto s = getSample (i)) extra.setProperty ("smp" + juce::String (i), s->path, nullptr);
    }
    state.removeChild (state.getChildWithName ("EXTRA"), nullptr);
    state.appendChild (extra, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void P0lyProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);
    const auto extra = state.getChildWithName ("EXTRA");
    apvts.replaceState (state);
    if (! extra.isValid()) return;
    for (int i = 0; i < kVoices; ++i)
    {
        juce::StringArray vel; vel.addTokens (extra.getProperty ("vel" + juce::String (i)).toString(), ",", {});
        for (int s = 0; s < vel.size() && s < kMaxSteps; ++s) velocity[(size_t) i][(size_t) s].store ((uint8_t) juce::jlimit (1, 127, vel[s].getIntValue()));
        const juce::File f (extra.getProperty ("smp" + juce::String (i)).toString());
        if (f.existsAsFile()) loadSample (i, f, false);
    }
}

juce::AudioProcessorEditor* P0lyProcessor::createEditor() { return new P0lyEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new P0lyProcessor(); }
