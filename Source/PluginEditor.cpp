#include "PluginEditor.h"

using namespace p0ly;
using namespace p0ly::ui;

P0lyEditor::P0lyEditor (P0lyProcessor& p) : AudioProcessorEditor (p), proc (p), content (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (kW / 2, kH / 2, kW * 2, kH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) kW / kH);
    setSize (kW, kH);
    startTimerHz (30);
}

P0lyEditor::~P0lyEditor() { stopTimer(); setLookAndFeel (nullptr); }

void P0lyEditor::paint (juce::Graphics& g) { g.fillAll (col::bg); }

void P0lyEditor::resized()
{
    content.setBounds (0, 0, kW, kH);
    content.setTransform (juce::AffineTransform::scale ((float) getWidth() / kW));
}

void P0lyEditor::timerCallback() { content.tick(); }

// ---------------------------------------------------------------------------------
P0lyEditor::Content::Content (P0lyProcessor& p) : proc (p), ring (p),
    scale (p.apvts, "scale", "scale"), root (p.apvts, "root", "root"), output (p.apvts, "output", "out"),
    trans (p.apvts, "trans", "trns", col::ink, [] (double v) { return (v > 0 ? "+" : "") + juce::String ((int) v); }),
    delay (p.apvts, "delay", "dly", col::ink, [] (double v) { return two (v * 100) + "%"; }),
    master (p.apvts, "master", "mstr", col::ink, [] (double v) { return two (v * 100) + "%"; })
{
    addAndMakeVisible (logo);
    play.setClickingTogglesState (true);
    play.setColour (juce::TextButton::buttonOnColourId, col::ink);
    playAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, "run", play);
    sync.setButtonText ("sync");
    sync.onClick = [this] { proc.requestResync(); };
    poly.setButtonText ("polymeter"); rhythm.setButtonText ("polyrhythm");
    poly.onClick = [this] { proc.setParam ("mode", 0); };
    rhythm.onClick = [this] { proc.setParam ("mode", 1); };
    dice.onClick = [this] { proc.randomizeAll(); dice.roll(); };
    dice.setTooltip ("alle voices wuerfeln");

    bpm.setSliderStyle (juce::Slider::LinearHorizontal);
    bpm.setTextBoxStyle (juce::Slider::TextBoxRight, false, 56, 20);
    bpmAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, "bpm", bpm);
    bpm.textFromValueFunction = [] (double v) { return juce::String (v, 1); };
    bpm.updateText();

    for (juce::Component* c : std::initializer_list<juce::Component*> { &play, &sync, &poly, &rhythm, &dice, &bpm, &ring, &scale, &root, &output, &trans, &delay, &master })
        addAndMakeVisible (c);
    for (int i = 0; i < kVoices; ++i) addAndMakeVisible (voices.add (new VoicePanel (p, i)));
    tick();
}

void P0lyEditor::Content::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    g.setColour (col::line); g.drawHorizontalLine (108, 32.0f, (float) getWidth() - 32);
    g.setColour (col::mute); g.setFont (mono (12.0f));
    g.drawText ("BPM", bpmLabel, juce::Justification::centredLeft);
    g.drawText ("euclidean polymeter sequencer  -  4 voices  -  build 0.1", 32, 78, 520, 18, juce::Justification::left);
    // Statuszeile unter den globalen Reglern
    g.drawText (status, 32, getHeight() - 34, 580, 18, juce::Justification::left);
}

void P0lyEditor::Content::resized()
{
    logo.setBounds (32, 26, 360, 44);
    auto t = juce::Rectangle<int> (560, 30, 600, 40);
    play.setBounds (t.removeFromLeft (96)); t.removeFromLeft (8);
    sync.setBounds (t.removeFromLeft (64)); t.removeFromLeft (14);
    bpmLabel = t.removeFromLeft (34); t.removeFromLeft (4);
    bpm.setBounds (t.removeFromLeft (150)); t.removeFromLeft (10);
    poly.setBounds (t.removeFromLeft (104)); rhythm.setBounds (t.removeFromLeft (112));
    dice.setBounds (getWidth() - 32 - 84, 16, 84, 84);

    auto left = juce::Rectangle<int> (32, 128, 580, getHeight() - 128 - 40);
    ring.setBounds (left.removeFromTop (580));
    left.removeFromTop (12);
    auto g1 = left.removeFromTop (30), g2 = left.removeFromTop (30);
    const int w = 580 / 3;
    scale.setBounds (g1.removeFromLeft (w).reduced (0, 2).withTrimmedRight (14)); root.setBounds (g1.removeFromLeft (w).reduced (0, 2).withTrimmedRight (14)); output.setBounds (g1.reduced (0, 2));
    trans.setBounds (g2.removeFromLeft (w).withTrimmedRight (14)); delay.setBounds (g2.removeFromLeft (w).withTrimmedRight (14)); master.setBounds (g2);

    auto right = juce::Rectangle<int> (636, 128, getWidth() - 636 - 32, getHeight() - 128 - 24);
    const int gap = 10, h = (right.getHeight() - 3 * gap) / 4;
    for (auto* v : voices) { v->setBounds (right.removeFromTop (h)); right.removeFromTop (gap); }
}

void P0lyEditor::Content::tick()
{
    const bool running = proc.uiRunning.load();
    play.setButtonText (proc.param ("run") > 0.5f ? "stop" : "play");
    const int m = (int) proc.param ("mode");
    poly.setToggleState (m == 0, juce::dontSendNotification);
    rhythm.setToggleState (m == 1, juce::dontSendNotification);
    ring.repaint();
    for (auto* v : voices) v->sync();

    juce::String s = juce::String ("clock ") + (proc.hostSynced.load() ? "host" : running ? "intern" : "stop")
                   + "   sr " + juce::String ((int) proc.getSampleRate());
    const auto port = proc.midiPortName();
    s += "   midi " + (port.isNotEmpty() ? juce::String ("port ") + port : juce::String ("out"));
    if (s != status) { status = s; repaint (0, getHeight() - 36, 620, 22); }
}
