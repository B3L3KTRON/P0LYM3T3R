#pragma once
// P0LYM3T3R – LookAndFeel: Haarlinien, Monospace, keine Rundungen
#include <juce_gui_basics/juce_gui_basics.h>

namespace p0ly::ui
{
namespace col
{
    const juce::Colour bg    { 0xff0b0b0c };
    const juce::Colour panel { 0xff121214 };
    const juce::Colour ink   { 0xffe9e9e5 };
    const juce::Colour mute  { 0xff8a8a84 };
    const juce::Colour line  { 0xff26262b };
    const juce::Colour dim   { 0xff34343a };
    const juce::Colour voice[4] { juce::Colour (0xffff4b1f), juce::Colour (0xfff0a800), juce::Colour (0xff00b2a0), juce::Colour (0xff7c6cff) };
}

inline juce::Font mono (float size, bool bold = false)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), size, bold ? juce::Font::bold : juce::Font::plain));
}

class Look : public juce::LookAndFeel_V4
{
public:
    Look()
    {
        setColour (juce::ResizableWindow::backgroundColourId, col::bg);
        setColour (juce::Slider::textBoxTextColourId, col::ink);
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::thumbColourId, col::ink);
        setColour (juce::Label::textColourId, col::ink);
        setColour (juce::ComboBox::backgroundColourId, col::panel);
        setColour (juce::ComboBox::outlineColourId, col::line);
        setColour (juce::ComboBox::textColourId, col::ink);
        setColour (juce::ComboBox::arrowColourId, col::mute);
        setColour (juce::PopupMenu::backgroundColourId, col::panel);
        setColour (juce::PopupMenu::textColourId, col::ink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::ink);
        setColour (juce::PopupMenu::highlightedTextColourId, col::bg);
        setColour (juce::TextButton::buttonColourId, col::panel);
        setColour (juce::TextButton::buttonOnColourId, col::ink);
        setColour (juce::TextButton::textColourOffId, col::ink);
        setColour (juce::TextButton::textColourOnId, col::bg);
        setColour (juce::TextEditor::backgroundColourId, col::panel);
        setColour (juce::TextEditor::textColourId, col::ink);
        setColour (juce::TextEditor::highlightColourId, col::dim);
        setColour (juce::CaretComponent::caretColourId, col::ink);
        setColour (juce::Label::outlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::outlineWhenEditingColourId, col::dim);
        setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        setColour (juce::TextEditor::focusedOutlineColourId, col::dim);
    }

    juce::Font getTextButtonFont (juce::TextButton&, int) override { return mono (12.0f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override { return mono (12.0f); }
    juce::Font getPopupMenuFont() override { return mono (13.0f); }
    juce::Font getLabelFont (juce::Label&) override { return mono (12.5f); }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        const auto accent = b.findColour (juce::TextButton::buttonOnColourId);
        g.setColour (on ? accent : col::panel);
        g.fillRect (r);
        g.setColour (over || down ? col::ink : on ? accent : col::line);
        g.drawRect (r, 1.0f);
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setFont (mono (12.0f));
        g.setColour (b.findColour (b.getToggleState() ? juce::TextButton::textColourOnId : juce::TextButton::textColourOffId));
        g.drawFittedText (b.getButtonText().toUpperCase(), b.getLocalBounds().reduced (4, 0), juce::Justification::centred, 1);
    }

    void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const float cy = (float) y + (float) h * 0.5f;
        g.setColour (col::ink.withAlpha (s.isEnabled() ? 1.0f : 0.4f));
        g.fillRect ((float) x, cy - 0.5f, (float) w, 1.0f);
        g.setColour (s.findColour (juce::Slider::thumbColourId));
        g.fillRect (pos - 4.0f, cy - 8.0f, 8.0f, 16.0f);
    }
    int getSliderThumbRadius (juce::Slider&) override { return 4; }

    juce::Label* createSliderTextBox (juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox (s);
        l->setFont (mono (12.5f, true));
        l->setJustificationType (juce::Justification::centredRight);
        return l;
    }

    void drawLabel (juce::Graphics& g, juce::Label& l) override
    {
        if (l.isBeingEdited()) { g.setColour (col::dim); g.drawRect (l.getLocalBounds()); return; }
        g.setColour (l.findColour (juce::Label::textColourId));
        g.setFont (getLabelFont (l));
        if (dynamic_cast<juce::Slider*> (l.getParentComponent()) != nullptr) g.setFont (mono (12.5f, true));
        g.drawFittedText (l.getText(), l.getLocalBounds().reduced (2, 0), l.getJustificationType(), 1, 1.0f);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& c) override
    {
        g.setColour (col::panel); g.fillRect (0, 0, w, h);
        g.setColour (c.isMouseOver (true) ? col::ink : col::line); g.drawRect (0, 0, w, h, 1);
        juce::Path p; const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
        p.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
        g.setColour (col::mute); g.fillPath (p);
    }
    void positionComboBoxText (juce::ComboBox& c, juce::Label& l) override
    {
        l.setBounds (6, 1, c.getWidth() - 24, c.getHeight() - 2);
        l.setFont (mono (12.0f));
    }
    void drawPopupMenuBackground (juce::Graphics& g, int w, int h) override
    {
        g.fillAll (col::panel); g.setColour (col::line); g.drawRect (0, 0, w, h, 1);
    }
};
} // namespace p0ly::ui
