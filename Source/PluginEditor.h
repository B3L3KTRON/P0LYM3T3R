#pragma once
#include "PluginProcessor.h"
#include "ui/Components.h"

// Der Inhalt wird in fester Design-Größe (1280 x 880) gelayoutet und als Ganzes skaliert.
class P0lyEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit P0lyEditor (P0lyProcessor&);
    ~P0lyEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    static constexpr int kW = 1280, kH = 880;

private:
    void timerCallback() override;

    class Content : public juce::Component
    {
    public:
        explicit Content (P0lyProcessor&);
        void paint (juce::Graphics&) override;
        void resized() override;
        void tick();
    private:
        P0lyProcessor& proc;
        p0ly::ui::Logo logo;
        juce::TextButton play, sync, poly, rhythm;
        p0ly::ui::DiceButton dice { true };
        juce::Slider bpm;
        p0ly::ui::RingView ring;
        p0ly::ui::LCombo scale, root, output;
        p0ly::ui::LSlider trans, delay, master;
        juce::OwnedArray<p0ly::ui::VoicePanel> voices;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> playAtt;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> bpmAtt;
        juce::String status;
        juce::Rectangle<int> bpmLabel;
    };

    P0lyProcessor& proc;
    p0ly::ui::Look look;
    Content content;
    juce::TooltipWindow tooltips { this, 600 };
};
