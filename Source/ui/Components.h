#pragma once
// P0LYM3T3R – UI-Komponenten
#include "Look.h"
#include "../PluginProcessor.h"

namespace p0ly::ui
{
using APVTS = juce::AudioProcessorValueTreeState;

// ---------------- Logo: Rasterschrift, die "0" als euklidischer Ring ----------------
class Logo : public juce::Component
{
public:
    void paint (juce::Graphics& g) override
    {
        static const std::map<char, std::array<const char*, 7>> G {
            { 'P', { "11110","10001","10001","11110","10000","10000","10000" } },
            { 'L', { "10000","10000","10000","10000","10000","10000","11111" } },
            { 'Y', { "10001","10001","01010","00100","00100","00100","00100" } },
            { 'M', { "10001","11011","10101","10101","10001","10001","10001" } },
            { '3', { "11110","00001","00001","01110","00001","00001","11110" } },
            { 'T', { "11111","00100","00100","00100","00100","00100","00100" } },
            { 'E', { "11111","10000","10000","11110","10000","10000","11111" } },
            { 'R', { "11110","10001","10001","11110","10100","10010","10001" } } };
        const float c = (float) getHeight() / 7.4f, q = c * 0.84f;
        float x = 0;
        for (char ch : juce::String ("P0LYM3T3R"))
        {
            if (ch == '0') { drawRing (g, x + c * 3.6f, c * 3.5f, c * 3.4f); x += c * 7.2f + c; continue; }
            g.setColour (col::ink);
            const auto& rows = G.at (ch);
            for (int ry = 0; ry < 7; ++ry) for (int rx = 0; rx < 5; ++rx) if (rows[(size_t) ry][rx] == '1') g.fillRect (x + rx * c, ry * c, q, q);
            x += 6 * c;
        }
    }
private:
    static void drawRing (juce::Graphics& g, float cx, float cy, float r)
    {
        const int spec[3][3] { { 8, 5, 0 }, { 7, 3, 1 }, { 5, 2, 2 } };
        for (int ring = 0; ring < 3; ++ring)
        {
            const float rr = r * (1.0f - ring * 0.33f);
            const auto pat = makePattern (spec[ring][0], spec[ring][1], 0);
            g.setColour (col::dim); g.drawEllipse (cx - rr, cy - rr, rr * 2, rr * 2, 1.0f);
            juce::Path poly; bool first = true;
            for (int s = 0; s < spec[ring][0]; ++s)
            {
                const float a = juce::degreesToRadians (-90.0f + 360.0f * s / spec[ring][0]);
                const float px = cx + rr * std::cos (a), py = cy + rr * std::sin (a);
                if (pat[(size_t) s]) { if (first) poly.startNewSubPath (px, py); else poly.lineTo (px, py); first = false; }
            }
            poly.closeSubPath();
            g.setColour (col::voice[spec[ring][2]]); g.strokePath (poly, juce::PathStrokeType (1.2f));
            for (int s = 0; s < spec[ring][0]; ++s)
                if (pat[(size_t) s])
                {
                    const float a = juce::degreesToRadians (-90.0f + 360.0f * s / spec[ring][0]), z = ring == 0 ? 4.5f : 3.5f;
                    g.fillRect (cx + rr * std::cos (a) - z / 2, cy + rr * std::sin (a) - z / 2, z, z);
                }
        }
    }
};

// ---------------- Ringe ----------------
class RingView : public juce::Component
{
public:
    explicit RingView (P0lyProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (col::panel); g.fillRect (b); g.setColour (col::line); g.drawRect (b, 1.0f);
        const float S = juce::jmin (b.getWidth(), b.getHeight()), k = S / 400.0f;
        const float cx = b.getCentreX(), cy = b.getCentreY();
        // Fadenkreuz + Gradskala
        g.setColour (col::line);
        const float dash[] { 2.0f * k, 4.0f * k };
        g.drawDashedLine ({ cx, cy - 192 * k, cx, cy + 192 * k }, dash, 2, 0.6f);
        g.drawDashedLine ({ cx - 192 * k, cy, cx + 192 * k, cy }, dash, 2, 0.6f);
        g.setColour (col::mute.withAlpha (0.6f));
        for (int d = 0; d < 360; d += 5)
        {
            const float a = juce::degreesToRadians ((float) d), l = (d % 45 ? 4.0f : 9.0f) * k;
            g.drawLine (cx + 196 * k * std::cos (a), cy + 196 * k * std::sin (a), cx + (196 * k - l) * std::cos (a), cy + (196 * k - l) * std::sin (a), 0.6f);
        }
        const float R[4] { 176, 138, 100, 62 };
        const auto m = proc.mode();
        for (int i = 0; i < kVoices; ++i)
        {
            const auto v = proc.voiceParams (i);
            const auto pat = makePattern (v.steps, v.events, v.rotation);
            const float r = R[i] * k; const auto c = col::voice[i];
            const float alpha = v.on ? 1.0f : 0.25f;
            g.setColour (col::line); g.drawEllipse (cx - r, cy - r, r * 2, r * 2, 0.8f);
            juce::Path poly; int hits = 0;
            for (int s = 0; s < v.steps; ++s)
                if (pat[(size_t) s])
                {
                    const float a = juce::degreesToRadians (-90.0f + 360.0f * s / v.steps);
                    const juce::Point<float> p (cx + r * std::cos (a), cy + r * std::sin (a));
                    if (hits++ == 0) poly.startNewSubPath (p); else poly.lineTo (p);
                }
            if (hits > 2) poly.closeSubPath();
            g.setColour (c.withAlpha (alpha)); if (hits > 1) g.strokePath (poly, juce::PathStrokeType (0.9f * k + 0.3f));
            for (int s = 0; s < v.steps; ++s)
            {
                const float deg = -90.0f + 360.0f * s / v.steps, a = juce::degreesToRadians (deg);
                const float px = cx + r * std::cos (a), py = cy + r * std::sin (a);
                if (pat[(size_t) s])
                {
                    const float z = (3.0f + 5.0f * proc.velocity[(size_t) i][(size_t) s].load() / 127.0f) * k;
                    juce::Path sq; sq.addRectangle (-z / 2, -z / 2, z, z);
                    g.setColour (c.withAlpha (alpha)); g.fillPath (sq, juce::AffineTransform::rotation (a).translated (px, py));
                }
                else
                {
                    g.setColour (col::dim.withAlpha (alpha));
                    g.drawLine (px - 3 * k * std::cos (a), py - 3 * k * std::sin (a), px + 3 * k * std::cos (a), py + 3 * k * std::sin (a), 1.4f);
                }
            }
            const int st = proc.uiStep[(size_t) i].load();
            if (st >= 0 && st < v.steps)
            {
                const float a = juce::degreesToRadians (-90.0f + 360.0f * st / v.steps);
                g.setColour (c); g.drawEllipse (cx + r * std::cos (a) - 7 * k, cy + r * std::sin (a) - 7 * k, 14 * k, 14 * k, 2.0f);
            }
            g.setFont (mono (12.0f)); g.setColour (c);
            g.drawText (juce::String::formatted ("%c E(%02d,%02d)+%02d", 'A' + i, v.events, v.steps, v.rotation),
                        (int) b.getX() + 8, (int) b.getY() + 6 + i * 15, 220, 15, juce::Justification::left);
        }
        juce::ignoreUnused (m);
    }
private:
    P0lyProcessor& proc;
};

// ---------------- Velocity-Leiste ----------------
class VelocityStrip : public juce::Component
{
public:
    VelocityStrip (P0lyProcessor& p, int v) : proc (p), voice (v) {}
    void paint (juce::Graphics& g) override
    {
        const auto v = proc.voiceParams (voice);
        const auto pat = makePattern (v.steps, v.events, v.rotation);
        const float w = (float) getWidth() / v.steps, h = (float) getHeight() - 1;
        const int st = proc.uiStep[(size_t) voice].load();
        for (int s = 0; s < v.steps; ++s)
        {
            const float vh = juce::jmax (0.04f, proc.velocity[(size_t) voice][(size_t) s].load() / 127.0f) * h;
            g.setColour (pat[(size_t) s] ? col::voice[voice] : col::dim);
            g.fillRect (s * w, h - vh, w - 1.0f, vh);
            if (s == st) { g.setColour (col::ink.withAlpha (0.25f)); g.fillRect (s * w, 0.0f, w - 1.0f, h); }
        }
        g.setColour (col::ink); g.fillRect (0.0f, h, (float) getWidth(), 1.0f);
        lastStep = st;
    }
    void mouseDown (const juce::MouseEvent& e) override { set (e); }
    void mouseDrag (const juce::MouseEvent& e) override { set (e); }
    void tick() { if (proc.uiStep[(size_t) voice].load() != lastStep) repaint(); }
private:
    void set (const juce::MouseEvent& e)
    {
        const auto v = proc.voiceParams (voice);
        const int s = juce::jlimit (0, v.steps - 1, (int) (e.position.x / getWidth() * v.steps));
        const auto val = (uint8_t) juce::jlimit (1, 127, (int) std::round ((1.0f - e.position.y / getHeight()) * 127.0f));
        if (e.mods.isShiftDown()) for (auto& x : proc.velocity[(size_t) voice]) x.store (val);
        else proc.velocity[(size_t) voice][(size_t) s].store (val);
        repaint();
        if (onChange) onChange();
    }
    P0lyProcessor& proc; int voice; int lastStep = -2;
public:
    std::function<void()> onChange;
};

// ---------------- Wellenform ----------------
class WaveView : public juce::Component
{
public:
    WaveView (P0lyProcessor& p, int v) : proc (p), voice (v) {}
    juce::String error;
    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        const auto s = proc.getSample (voice);
        const auto c = col::voice[voice];
        const float wh = 18.0f;
        if (s != nullptr && ! s->peaks.empty())
        {
            g.setColour (c);
            for (int x = 0; x < (int) b.getWidth(); ++x)
            {
                const float pk = s->peaks[(size_t) (x * (int) s->peaks.size() / juce::jmax (1, (int) b.getWidth()))];
                const float h = juce::jmax (1.0f, pk * wh);
                g.fillRect ((float) x, 2 + (wh - h) / 2, 1.0f, h);
            }
            g.setColour (col::ink);
            g.fillRect (proc.param (ids::v (voice, "start")) * b.getWidth(), 2.0f, 2.0f, wh);
        }
        else { g.setColour (c); g.fillRect (0.0f, 2 + wh / 2, b.getWidth(), 1.0f); }
        g.setFont (mono (11.5f));
        juce::String t;
        if (error.isNotEmpty()) { g.setColour (col::voice[0]); t = error; }
        else if (s != nullptr) { g.setColour (col::mute); t = s->name + "  " + juce::String (s->fwd.getNumSamples() / s->sampleRate, 2) + "s  " + juce::String (s->fwd.getNumChannels()) + "ch  " + juce::String ((int) s->sampleRate) + "hz"; }
        else { g.setColour (col::mute); t = "kein sample  -  datei hierher ziehen"; }
        g.drawText (t, 0, (int) wh + 3, (int) b.getWidth(), 14, juce::Justification::left, true);
    }
private:
    P0lyProcessor& proc; int voice;
};

// ---------------- Icon-Buttons ----------------
class DirButton : public juce::Button
{
public:
    DirButton (int which, juce::Colour c) : Button ({}), dir (which), accent (c) { setClickingTogglesState (false); }
    void paintButton (juce::Graphics& g, bool over, bool) override
    {
        const auto on = getToggleState();
        auto b = getLocalBounds().toFloat().reduced (1);
        if (on || over) { g.setColour (on ? accent : col::line); g.drawRect (b, 1.0f); }
        juce::Path p; const float s = juce::jmin (b.getWidth(), b.getHeight()) * 0.62f;
        auto r = juce::Rectangle<float> (s, s).withCentre (b.getCentre());
        const float x = r.getX(), y = r.getY(), u = s / 24.0f;
        auto P = [&] (float a, float bb) { return juce::Point<float> (x + a * u, y + bb * u); };
        switch (dir)
        {
            case 0: p.startNewSubPath (P (6, 20)); p.lineTo (P (6, 13)); p.quadraticTo (P (6, 8), P (11, 8)); p.lineTo (P (19, 8));
                    p.startNewSubPath (P (15, 4)); p.lineTo (P (19, 8)); p.lineTo (P (15, 12)); break;
            case 1: p.startNewSubPath (P (18, 20)); p.lineTo (P (18, 13)); p.quadraticTo (P (18, 8), P (13, 8)); p.lineTo (P (5, 8));
                    p.startNewSubPath (P (9, 4)); p.lineTo (P (5, 8)); p.lineTo (P (9, 12)); break;
            case 2: p.startNewSubPath (P (4, 8)); p.lineTo (P (19, 8)); p.startNewSubPath (P (16, 5)); p.lineTo (P (19, 8)); p.lineTo (P (16, 11));
                    p.startNewSubPath (P (20, 16)); p.lineTo (P (5, 16)); p.startNewSubPath (P (8, 13)); p.lineTo (P (5, 16)); p.lineTo (P (8, 19)); break;
            default: p.startNewSubPath (P (3, 6)); p.lineTo (P (7, 6)); p.lineTo (P (17, 18)); p.lineTo (P (20, 18));
                     p.startNewSubPath (P (3, 18)); p.lineTo (P (7, 18)); p.lineTo (P (10, 14.5f));
                     p.startNewSubPath (P (14, 9.5f)); p.lineTo (P (17, 6)); p.lineTo (P (20, 6));
                     p.startNewSubPath (P (17, 3)); p.lineTo (P (20, 6)); p.lineTo (P (17, 9));
                     p.startNewSubPath (P (17, 15)); p.lineTo (P (20, 18)); p.lineTo (P (17, 21)); break;
        }
        g.setColour (on ? accent : col::mute);
        g.strokePath (p, juce::PathStrokeType (2.2f * u + 0.4f, juce::PathStrokeType::mitered, juce::PathStrokeType::square));
    }
    int dir; juce::Colour accent;
};

class DiceButton : public juce::Button
{
public:
    explicit DiceButton (bool bigOne) : Button ("dice"), big (bigOne) { roll(); }
    void roll() { face = 1 + juce::Random::getSystemRandom().nextInt (6); repaint(); }
    void paintButton (juce::Graphics& g, bool over, bool down) override
    {
        auto b = getLocalBounds().toFloat().reduced (1);
        if (big) { g.setColour (over ? col::ink : col::panel); g.fillRect (b); g.setColour (col::ink); g.drawRect (b, 2.0f); }
        const auto fg = big && over ? col::bg : col::ink;
        auto d = (big ? b.withTrimmedBottom (16).reduced (10) : b.reduced (4));
        d = d.withSizeKeepingCentre (juce::jmin (d.getWidth(), d.getHeight()), juce::jmin (d.getWidth(), d.getHeight()));
        if (down) d = d.reduced (1);
        g.setColour (fg); g.drawRect (d, big ? 2.5f : 1.6f);
        static const int pips[7][6][2] { {}, { { 2, 2 } }, { { 1, 1 }, { 3, 3 } }, { { 1, 1 }, { 2, 2 }, { 3, 3 } }, { { 1, 1 }, { 3, 1 }, { 1, 3 }, { 3, 3 } },
                                        { { 1, 1 }, { 3, 1 }, { 2, 2 }, { 1, 3 }, { 3, 3 } }, { { 1, 1 }, { 3, 1 }, { 1, 2 }, { 3, 2 }, { 1, 3 }, { 3, 3 } } };
        const float u = d.getWidth() / 4.0f, z = u * 0.7f;
        for (int k = 0; k < face; ++k) g.fillRect (d.getX() + pips[face][k][0] * u - z / 2, d.getY() + pips[face][k][1] * u - z / 2, z, z);
        if (big) { g.setFont (mono (12.0f)); g.drawText ("RND", b.removeFromBottom (18), juce::Justification::centred); }
    }
private:
    bool big; int face = 5;
};

// ---------------- Slider mit Kürzel und Wert ----------------
class LSlider : public juce::Component
{
public:
    LSlider (APVTS& s, const juce::String& id, const juce::String& label, juce::Colour c, std::function<juce::String (double)> fmt)
        : text (label.toUpperCase())
    {
        slider.setSliderStyle (juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle (juce::Slider::TextBoxRight, true, 52, 18);
        slider.setColour (juce::Slider::thumbColourId, c);
        addAndMakeVisible (slider);
        att = std::make_unique<APVTS::SliderAttachment> (s, id, slider);   // setzt eigene Text-Funktionen ...
        slider.textFromValueFunction = std::move (fmt);                    // ... deshalb danach überschreiben
        slider.updateText();
    }
    void resized() override { slider.setBounds (getLocalBounds().withTrimmedLeft (46)); }
    void paint (juce::Graphics& g) override { g.setColour (col::mute); g.setFont (mono (11.5f)); g.drawText (text, 0, 0, 46, getHeight(), juce::Justification::centredLeft); }
    juce::Slider slider;
private:
    juce::String text;
    std::unique_ptr<APVTS::SliderAttachment> att;
};

class LCombo : public juce::Component
{
public:
    LCombo (APVTS& s, const juce::String& id, const juce::String& label) : text (label.toUpperCase())
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (s.getParameter (id))) box.addItemList (p->choices, 1);
        addAndMakeVisible (box);
        att = std::make_unique<APVTS::ComboBoxAttachment> (s, id, box);
    }
    void resized() override { box.setBounds (getLocalBounds().withTrimmedLeft (46).reduced (0, 2)); }
    void paint (juce::Graphics& g) override { g.setColour (col::mute); g.setFont (mono (11.5f)); g.drawText (text, 0, 0, 46, getHeight(), juce::Justification::centredLeft); }
    juce::ComboBox box;
private:
    juce::String text;
    std::unique_ptr<APVTS::ComboBoxAttachment> att;
};

inline juce::String two (double v) { return juce::String::formatted ("%02d", (int) std::round (v)); }

// ---------------- Voice-Modul ----------------
class VoicePanel : public juce::Component, public juce::FileDragAndDropTarget
{
public:
    VoicePanel (P0lyProcessor& p, int index) : proc (p), i (index), c (col::voice[index]),
        steps (p.apvts, ids::v (index, "steps"), "stp", c, two),
        ev    (p.apvts, ids::v (index, "ev"), "evt", c, two),
        rot   (p.apvts, ids::v (index, "rot"), "rot", c, two),
        gate  (p.apvts, ids::v (index, "gate"), "gate", c, [] (double v) { return v >= 3.99 ? juce::String ("hold") : juce::String (v, 2); }),
        swing (p.apvts, ids::v (index, "swing"), "swg", c, [] (double v) { return two (v * 100) + "%"; }),
        oct   (p.apvts, ids::v (index, "oct"), "oct", c, [] (double v) { return juce::String ((int) v); }),
        tune  (p.apvts, ids::v (index, "tune"), "tune", c, [] (double v) { return (v > 0 ? "+" : "") + juce::String ((int) v) + "st"; }),
        start (p.apvts, ids::v (index, "start"), "start", c, [] (double v) { return two (v * 100) + "%"; }),
        rate  (p.apvts, ids::v (index, "rate"), "rate"),
        arp   (p.apvts, ids::v (index, "arp"), "arp"),
        strip (p, index), wave (p, index), dice (false)
    {
        if (auto* sp = dynamic_cast<juce::AudioParameterChoice*> (p.apvts.getParameter (ids::v (i, "snd")))) sound.addItemList (sp->choices, 1);
        sndAtt = std::make_unique<APVTS::ComboBoxAttachment> (p.apvts, ids::v (i, "snd"), sound);
        for (auto* b : { &onB, &revB, &melB }) { b->setClickingTogglesState (true); b->setColour (juce::TextButton::buttonOnColourId, c); b->setColour (juce::TextButton::textColourOnId, col::bg); }
        onB.setButtonText ("on"); revB.setButtonText ("rev"); melB.setButtonText ("mel");
        onAtt  = std::make_unique<APVTS::ButtonAttachment> (p.apvts, ids::v (i, "on"), onB);
        revAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, ids::v (i, "rev"), revB);
        melAtt = std::make_unique<APVTS::ButtonAttachment> (p.apvts, ids::v (i, "mel"), melB);
        load.setButtonText ("load");
        load.onClick = [this] { chooseFile(); };
        dice.onClick = [this] { proc.randomizeVoice (i); dice.roll(); strip.repaint(); };
        for (int d = 0; d < 4; ++d)
        {
            auto* b = dirs.add (new DirButton (d, c));
            b->setTooltip (juce::StringArray { "vorwaerts", "rueckwaerts", "ping-pong", "zufall" }[d]);
            b->onClick = [this, d] { proc.setParam (ids::v (i, "dir"), (float) d); };
            addAndMakeVisible (b);
        }
        for (juce::Component* comp : std::initializer_list<juce::Component*> { &sound, &onB, &dice, &steps, &ev, &rot, &rate, &gate, &swing, &arp, &oct, &tune, &start, &revB, &melB, &load, &wave, &strip })
            addAndMakeVisible (comp);
        start.slider.onValueChange = [this] { wave.repaint(); };
        sync();
    }

    void paint (juce::Graphics& g) override
    {
        auto b = getLocalBounds().toFloat();
        g.setColour (col::panel); g.fillRect (b);
        g.setColour (dropping ? c : col::line); g.drawRect (b, dropping ? 2.0f : 1.0f);
        g.setColour (c); g.fillRect (0.0f, 0.0f, 34.0f, 30.0f);
        g.setColour (col::bg); g.setFont (mono (17.0f, true));
        g.drawText (juce::String::charToString ((juce::juce_wchar) ('A' + i)), 0, 0, 34, 30, juce::Justification::centred);
        g.setColour (col::line); g.drawHorizontalLine (30, 0.0f, b.getWidth());
        const auto v = proc.voiceParams (i);
        const auto snd = (Sound) (int) proc.param (ids::v (i, "snd"));
        const bool mel = isMelodicSound (snd) || (snd == Sound::Sample && proc.param (ids::v (i, "mel")) > 0.5f);
        static const char* arrows[] { "->", "<-", "<>", "??" };
        g.setColour (col::mute); g.setFont (mono (12.0f));
        g.drawText (juce::String::formatted ("E(%02d,%02d) ch%02d %s %s", v.events, v.steps, i + 1, mel ? "mel" : "drm", arrows[(int) v.dir]), 42, 0, 200, 30, juce::Justification::centredLeft);
        if (! v.on) { g.setColour (col::bg.withAlpha (0.45f)); g.fillRect (b.withTrimmedTop (31).reduced (1)); }
    }

    void resized() override
    {
        auto b = getLocalBounds().reduced (1);
        auto head = b.removeFromTop (30);
        head.removeFromLeft (238);
        dice.setBounds (head.removeFromRight (34));
        onB.setBounds (head.removeFromRight (44).reduced (0, 3));
        head.removeFromRight (4);
        sound.setBounds (head.removeFromRight (100).reduced (0, 3));
        head.removeFromRight (6);
        for (int d = 3; d >= 0; --d) dirs[d]->setBounds (head.removeFromRight (32).reduced (1, 1));
        b.removeFromTop (4);
        const auto sndNow = (Sound) (int) proc.param (ids::v (i, "snd"));
        rows = (sndNow == Sound::Sample || isMelodicSound (sndNow)) ? 3 : 2;
        auto grid = b.removeFromTop (rows * 24).reduced (10, 0);
        const int cw = grid.getWidth() / 3;
        auto row = [&] (int r) { return grid.withY (grid.getY() + r * 24).withHeight (24); };
        auto cell = [&] (int r, int col) { return row (r).withX (grid.getX() + col * cw).withWidth (cw - 14); };
        steps.setBounds (cell (0, 0)); ev.setBounds (cell (0, 1)); rot.setBounds (cell (0, 2));
        rate.setBounds (cell (1, 0)); gate.setBounds (cell (1, 1)); swing.setBounds (cell (1, 2));
        // Zeile 3: Arp/Oktaven (melodisch) oder Tune/Start/Rev/Mel (Sample)
        arp.setBounds (cell (2, 0)); oct.setBounds (cell (2, 1));
        tune.setBounds (cell (2, 0)); start.setBounds (cell (2, 1));
        auto mm = cell (2, 2); revB.setBounds (mm.removeFromLeft (52).reduced (0, 2)); mm.removeFromLeft (4); melB.setBounds (mm.removeFromLeft (52).reduced (0, 2));
        b.removeFromTop (4);
        auto smp = b.removeFromTop (38).reduced (10, 0);
        load.setBounds (smp.removeFromLeft (58).reduced (0, 4)); smp.removeFromLeft (10);
        wave.setBounds (smp);
        strip.setBounds (b.reduced (10, 0).withTrimmedBottom (8));
    }

    // vom Editor-Timer
    void sync()
    {
        const auto snd = (Sound) (int) proc.param (ids::v (i, "snd"));
        const bool isSmp = snd == Sound::Sample;
        const bool mel = isMelodicSound (snd);
        arp.setVisible (mel); oct.setVisible (mel);
        tune.setVisible (isSmp); start.setVisible (isSmp); revB.setVisible (isSmp); melB.setVisible (isSmp);
        if (isSmp && melB.getToggleState()) { arp.setVisible (false); }
        const int d = (int) proc.param (ids::v (i, "dir"));
        for (int k = 0; k < 4; ++k) dirs[k]->setToggleState (k == d, juce::dontSendNotification);
        const auto v = proc.voiceParams (i);
        const auto key = juce::String::formatted ("%d%d%d%d%d%d%d", v.steps, v.events, v.rotation, (int) v.dir, (int) v.on, (int) snd, melB.getToggleState() ? 1 : 0);
        if (key != lastKey) { lastKey = key; if ((isSmp || mel ? 3 : 2) != rows) resized(); repaint(); strip.repaint(); }
        strip.tick();
    }

    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void fileDragEnter (const juce::StringArray&, int, int) override { dropping = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override { dropping = false; repaint(); }
    void filesDropped (const juce::StringArray& files, int, int) override { dropping = false; repaint(); if (! files.isEmpty()) loadFile (juce::File (files[0])); }

private:
    void chooseFile()
    {
        chooser = std::make_unique<juce::FileChooser> ("Sample fuer Voice " + juce::String::charToString ((juce::juce_wchar) ('A' + i)), juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3;*.m4a;*.caf");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
                              [this] (const juce::FileChooser& fc) { const auto f = fc.getResult(); if (f.existsAsFile()) loadFile (f); });
    }
    void loadFile (const juce::File& f) { wave.error = proc.loadSample (i, f); wave.repaint(); sync(); }

    P0lyProcessor& proc; int i; juce::Colour c;
    LSlider steps, ev, rot, gate, swing, oct, tune, start;
    LCombo rate, arp;
    juce::ComboBox sound;
    juce::TextButton onB, revB, melB, load;
    VelocityStrip strip; WaveView wave; DiceButton dice;
    juce::OwnedArray<DirButton> dirs;
    std::unique_ptr<APVTS::ComboBoxAttachment> sndAtt;
    std::unique_ptr<APVTS::ButtonAttachment> onAtt, revAtt, melAtt;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::String lastKey; bool dropping = false; int rows = 3;
};
} // namespace p0ly::ui
