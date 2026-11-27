#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

// Shared Wild Pony hardware look. Wild Pony - Mod and Wild Pony - Verb both use this file.
namespace wp
{
    const juce::Colour stone   { 0xffbdb0a4 };
    const juce::Colour ink     { 0xff141110 };
    const juce::Colour soft    { 0xff5e544c };
    const juce::Colour rust    { 0xffb4532e };
    const juce::Colour teal    { 0xff2c7c74 };
    const juce::Colour glowRust{ 0xffe0502a };
    const juce::Colour glowTeal{ 0xff2fb5a6 };

    inline juce::Typeface::Ptr bookFace()
    {
        static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::JostBook_ttf, BinaryData::JostBook_ttfSize);
        return t;
    }
    inline juce::Typeface::Ptr mediumFace()
    {
        static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::JostMedium_ttf, BinaryData::JostMedium_ttfSize);
        return t;
    }
    inline juce::Font font (float h, bool medium = false, float kerning = 0.0f)
    {
        return juce::Font (juce::FontOptions (medium ? mediumFace() : bookFace()).withHeight (h)).withExtraKerningFactor (kerning);
    }

    // Engraved line: a dark groove with a light edge under it.
    inline void groove (juce::Graphics& g, float x1, float y1, float x2, float y2)
    {
        g.setColour (juce::Colours::black.withAlpha (0.22f));
        g.drawLine (x1, y1, x2, y2, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.28f));
        if (y1 == y2) g.drawLine (x1, y1 + 1.0f, x2, y2 + 1.0f, 1.0f);
        else          g.drawLine (x1 + 1.0f, y1, x2 + 1.0f, y2, 1.0f);
    }

    inline void screw (juce::Graphics& g, float cx, float cy, float angle)
    {
        const float r = 7.0f;
        juce::ColourGradient cg (juce::Colour (0xffd9d3cb), cx - 2, cy - 3, juce::Colour (0xff8c847b), cx + r, cy + r, true);
        g.setGradientFill (cg);
        g.fillEllipse (cx - r, cy - r, r * 2, r * 2);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawEllipse (cx - r, cy - r, r * 2, r * 2, 1.0f);
        juce::Path slot;
        slot.addRectangle (-r + 2, -1, (r - 2) * 2, 2);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillPath (slot, juce::AffineTransform::rotation (angle).translated (cx, cy));
    }

    // Stone faceplate with grain and corner screws.
    inline void faceplate (juce::Graphics& g, juce::Rectangle<int> b)
    {
        static juce::Image grain = []
        {
            juce::Image img (juce::Image::ARGB, 256, 256, true);
            juce::Random rnd (7);
            for (int y = 0; y < 256; ++y)
                for (int x = 0; x < 256; ++x)
                {
                    const float a = (float) rnd.nextInt (24) / 255.0f;
                    img.setPixelAt (x, y, (rnd.nextBool() ? juce::Colours::black : juce::Colours::white).withAlpha (a));
                }
            return img;
        }();
        g.fillAll (wp::stone);
        g.setTiledImageFill (grain, 0, 0, 0.5f);
        g.fillRect (b);
        g.setOpacity (1.0f);   // don't let the grain's opacity leak into the logo
        const auto f = b.toFloat();
        screw (g, f.getX() + 16, f.getY() + 16, 0.6f);
        screw (g, f.getRight() - 16, f.getY() + 16, 2.1f);
        screw (g, f.getX() + 16, f.getBottom() - 16, 1.2f);
        screw (g, f.getRight() - 16, f.getBottom() - 16, 0.2f);
        g.setColour (juce::Colours::black);   // images drawn next use full opacity
    }

    // Jewel status light.
    class Jewel : public juce::Component
    {
    public:
        explicit Jewel (juce::Colour c) : glow (c) {}
        void setLit (bool l) { if (l != lit) { lit = l; repaint(); } }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat().reduced (4.0f);
            if (lit)
            {
                g.setColour (glow.withAlpha (0.35f));
                g.fillEllipse (r.expanded (3.0f));
                juce::ColourGradient cg (glow.brighter (0.9f), r.getX() + r.getWidth() * 0.35f, r.getY() + r.getHeight() * 0.3f,
                                         glow.darker (0.6f), r.getRight(), r.getBottom(), true);
                g.setGradientFill (cg);
            }
            else g.setColour (glow.darker (2.2f));
            g.fillEllipse (r);
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            g.drawEllipse (r, 1.5f);
        }
    private:
        juce::Colour glow; bool lit = true;
    };

    // Round metal stompswitch.
    class Stomp : public juce::Button
    {
    public:
        Stomp() : juce::Button ("Bypass") { setClickingTogglesState (true); }
        void paintButton (juce::Graphics& g, bool over, bool down) override
        {
            auto r = getLocalBounds().toFloat().reduced (3.0f);
            if (down) r.translate (0, 1);
            g.setColour (juce::Colours::black.withAlpha (0.3f));
            g.fillEllipse (r.translated (0, down ? 1.0f : 3.0f));
            juce::ColourGradient cg (juce::Colour (0xfff2eee8), r.getX() + r.getWidth() * 0.38f, r.getY() + r.getHeight() * 0.32f,
                                     juce::Colour (0xff6f675f), r.getRight(), r.getBottom(), true);
            cg.addColour (0.6, juce::Colour (0xffa39b92));
            g.setGradientFill (cg);
            g.fillEllipse (r);
            g.setColour (juce::Colours::black.withAlpha (over ? 0.55f : 0.4f));
            g.drawEllipse (r, 2.0f);
            g.setColour (juce::Colours::black.withAlpha (0.15f));
            g.drawEllipse (r.reduced (r.getWidth() * 0.22f), 1.0f);
        }
    };

    class Look : public juce::LookAndFeel_V4
    {
    public:
        Look()
        {
            setColour (juce::ComboBox::backgroundColourId, juce::Colours::white.withAlpha (0.22f));
            setColour (juce::ComboBox::textColourId, ink);
            setColour (juce::ComboBox::outlineColourId, juce::Colours::black.withAlpha (0.3f));
            setColour (juce::ComboBox::arrowColourId, ink);
            setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff25221f));
            setColour (juce::PopupMenu::textColourId, juce::Colour (0xffede7df));
            setColour (juce::PopupMenu::highlightedBackgroundColourId, stone);
            setColour (juce::PopupMenu::highlightedTextColourId, ink);
            setColour (juce::PopupMenu::headerTextColourId, juce::Colour (0xff9a9189));
            setColour (juce::TextEditor::backgroundColourId, juce::Colours::white.withAlpha (0.22f));
            setColour (juce::TextEditor::textColourId, ink);
            setColour (juce::TextEditor::outlineColourId, juce::Colours::black.withAlpha (0.3f));
            setColour (juce::TextEditor::focusedOutlineColourId, ink);
            setColour (juce::TextEditor::highlightColourId, ink.withAlpha (0.2f));
            setColour (juce::CaretComponent::caretColourId, ink);
            setColour (juce::TextButton::buttonColourId, juce::Colours::white.withAlpha (0.18f));
            setColour (juce::TextButton::buttonOnColourId, ink);
            setColour (juce::TextButton::textColourOffId, ink);
            setColour (juce::TextButton::textColourOnId, juce::Colour (0xffede7df));
        }

        juce::Font getTextButtonFont (juce::TextButton&, int h) override { return font (juce::jmin (15.0f, h * 0.42f), true, 0.04f); }
        juce::Font getComboBoxFont (juce::ComboBox&) override { return font (15.0f); }
        juce::Font getPopupMenuFont() override { return font (15.0f); }
        juce::Font getLabelFont (juce::Label&) override { return font (15.0f); }

        void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
        {
            auto r = b.getLocalBounds().toFloat().reduced (0.5f);
            const bool on = b.getToggleState() || (b.getProperties()["momentary"] && down);
            auto fill = on ? (b.getProperties().contains ("onColour") ? juce::Colour ((juce::uint32) (juce::int64) b.getProperties()["onColour"]) : ink)
                           : juce::Colours::white.withAlpha (over ? 0.28f : 0.18f);
            g.setColour (fill);
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (juce::Colours::black.withAlpha (0.3f));
            g.drawRoundedRectangle (r, 6.0f, 1.0f);
        }

        void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool down) override
        {
            const bool on = b.getToggleState() || (b.getProperties()["momentary"] && down);
            g.setFont (getTextButtonFont (b, b.getHeight()));
            g.setColour (on ? juce::Colour (0xffede7df) : ink);
            g.drawFittedText (b.getButtonText(), b.getLocalBounds().reduced (6, 0), juce::Justification::centred, 1);
        }

        void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
        {
            auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
            g.setColour (box.findColour (juce::ComboBox::backgroundColourId));
            g.fillRoundedRectangle (r, 6.0f);
            g.setColour (box.findColour (juce::ComboBox::outlineColourId));
            g.drawRoundedRectangle (r, 6.0f, 1.0f);
            juce::Path p;
            const float cx = (float) w - 16.0f, cy = (float) h * 0.5f;
            p.startNewSubPath (cx - 5, cy - 2.5f); p.lineTo (cx, cy + 2.5f); p.lineTo (cx + 5, cy - 2.5f);
            g.setColour (ink);
            g.strokePath (p, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
        {
            label.setBounds (8, 1, box.getWidth() - 30, box.getHeight() - 2);
            label.setFont (getComboBoxFont (box));
        }

        // Black knurled knob with an accent arc. Big knobs (like the Verb's Mix) scale up automatically.
        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float a0, float a1, juce::Slider& s) override
        {
            const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat();
            const float size = juce::jmin (bounds.getWidth(), bounds.getHeight());
            const auto c = bounds.getCentre();
            const float arcR = size * 0.5f - 3.0f, knobR = size * 0.32f, capR = knobR * 0.74f;
            const float ang = a0 + pos * (a1 - a0);
            const float stroke = juce::jmax (3.0f, size * 0.04f);

            juce::Path track; track.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, a1, true);
            g.setColour (juce::Colours::black.withAlpha (0.18f));
            g.strokePath (track, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            if (pos > 0.002f)
            {
                juce::Path val; val.addCentredArc (c.x, c.y, arcR, arcR, 0, a0, ang, true);
                g.setColour (s.findColour (juce::Slider::rotarySliderFillColourId));
                g.strokePath (val, juce::PathStrokeType (stroke, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            // shadow, knurled skirt, cap
            g.setColour (juce::Colours::black.withAlpha (0.28f));
            g.fillEllipse (c.x - knobR, c.y - knobR + size * 0.025f, knobR * 2, knobR * 2);
            g.setColour (juce::Colour (0xff1a1715));
            g.fillEllipse (c.x - knobR, c.y - knobR, knobR * 2, knobR * 2);
            g.setColour (juce::Colours::black);
            const int teeth = juce::jmax (28, (int) (knobR * 2.2f));
            for (int i = 0; i < teeth; ++i)
            {
                const float t = juce::MathConstants<float>::twoPi * (float) i / (float) teeth + ang;
                g.drawLine (c.x + std::sin (t) * capR, c.y - std::cos (t) * capR, c.x + std::sin (t) * knobR, c.y - std::cos (t) * knobR, 1.2f);
            }
            juce::ColourGradient cap (juce::Colour (0xff35302c), c.x - capR * 0.4f, c.y - capR * 0.6f, juce::Colour (0xff1f1b19), c.x + capR, c.y + capR, true);
            g.setGradientFill (cap);
            g.fillEllipse (c.x - capR, c.y - capR, capR * 2, capR * 2);
            g.setColour (juce::Colour (0xffede7df));
            g.drawLine (c.x + std::sin (ang) * capR * 0.25f, c.y - std::cos (ang) * capR * 0.25f,
                        c.x + std::sin (ang) * capR * 0.92f, c.y - std::cos (ang) * capR * 0.92f, juce::jmax (2.5f, size * 0.032f));
        }
    };

    // Knob with its label and value readout underneath.
    class Knob : public juce::Component
    {
    public:
        Knob (juce::AudioProcessorValueTreeState& state, const juce::String& id, const juce::String& labelText, juce::Colour accent)
            : param (state.getParameter (id)), label (labelText)
        {
            slider.setSliderStyle (juce::Slider::RotaryVerticalDrag);
            slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
            slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
            slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
            slider.setMouseDragSensitivity (220);
            slider.setVelocityBasedMode (false);
            slider.setTitle (labelText);
            addAndMakeVisible (slider);
            attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
            slider.onValueChange = [this] { repaint(); };
        }
        juce::Slider slider;
        float labelSize = 13.0f;          // bump up for a hero knob, like the Verb's Mix
        void resized() override
        {
            auto r = getLocalBounds();
            slider.setBounds (r.removeFromTop (r.getWidth()));
        }
        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds();
            r.removeFromTop (r.getWidth() + 2);
            g.setColour (ink);
            g.setFont (font (labelSize, true, 0.18f));
            g.drawText (label.toUpperCase(), r.removeFromTop ((int) (labelSize + 5)), juce::Justification::centred);
            g.setColour (soft);
            g.setFont (font (labelSize));
            g.drawText (param->getCurrentValueAsText(), r.removeFromTop ((int) (labelSize + 5)), juce::Justification::centred);
        }
    private:
        juce::RangedAudioParameter* param;
        juce::String label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
}
