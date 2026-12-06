#pragma once
#include "GalaxyTheme.h"

// Knobs, dropdowns and buttons in the galaxy style.
class GalaxyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GalaxyLookAndFeel()
    {
        setColour (juce::ResizableWindow::backgroundColourId, Galaxy::ink());
        setColour (juce::Slider::textBoxTextColourId, juce::Colours::white.withAlpha (0.85f));
        setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId, juce::Colours::white.withAlpha (0.85f));
        setColour (juce::ComboBox::textColourId, juce::Colours::white);

        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xf2100a26));
        setColour (juce::PopupMenu::textColourId, juce::Colours::white);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, Galaxy::violet().withAlpha (0.55f));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
    }

    // ---- Knob: dark glass disc, glowing value arc, small pointer ----
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStart, float rotaryEnd,
                           juce::Slider&) override
    {
        const auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) width, (float) height).reduced (4.0f);
        const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
        if (radius < 14.0f)
            return;

        const auto centre = bounds.getCentre();
        const float arcR = radius - 3.0f;
        const float discR = arcR - 8.0f;
        const float angle = rotaryStart + sliderPos * (rotaryEnd - rotaryStart);
        const auto colour = Galaxy::ramp (0.1f + 0.8f * sliderPos);

        // Disc
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff22164f), centre.x, centre.y - discR,
                                                 juce::Colour (0xff0a0720), centre.x, centre.y + discR, false));
        g.fillEllipse (centre.x - discR, centre.y - discR, discR * 2.0f, discR * 2.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawEllipse (centre.x - discR, centre.y - discR, discR * 2.0f, discR * 2.0f, 1.0f);

        // Track
        juce::Path track;
        track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStart, rotaryEnd, true);
        g.setColour (juce::Colours::white.withAlpha (0.12f));
        g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Value
        if (sliderPos > 0.003f)
        {
            juce::Path value;
            value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f, rotaryStart, angle, true);
            Galaxy::glowStroke (g, value, colour, 3.5f);
        }

        // Pointer line on the disc and a bright dot where the arc ends
        const float s = std::sin (angle), c = std::cos (angle);
        g.setColour (colour.brighter (0.2f));
        g.drawLine (centre.x + discR * 0.25f * s, centre.y - discR * 0.25f * c,
                    centre.x + discR * 0.80f * s, centre.y - discR * 0.80f * c, 2.0f);

        g.setColour (juce::Colours::white);
        g.fillEllipse (centre.x + arcR * s - 2.5f, centre.y - arcR * c - 2.5f, 5.0f, 5.0f);
    }

    // ---- Dropdown ----
    void drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int,
                       juce::ComboBox&) override
    {
        const auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (1.5f);

        g.setColour (juce::Colour (0xff140b33).withAlpha (0.9f));
        g.fillRoundedRectangle (r, 9.0f);
        g.setColour (Galaxy::violet().withAlpha (0.8f));
        g.drawRoundedRectangle (r, 9.0f, 1.2f);

        juce::Path arrow;
        const float cx = r.getRight() - 14.0f, cy = r.getCentreY();
        arrow.addTriangle (cx - 4.5f, cy - 2.5f, cx + 4.5f, cy - 2.5f, cx, cy + 3.5f);
        g.setColour (Galaxy::gold());
        g.fillPath (arrow);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override  { return juce::Font (juce::FontOptions (13.0f)); }
    juce::Font getPopupMenuFont() override                 { return juce::Font (juce::FontOptions (14.0f)); }
    juce::Font getLabelFont (juce::Label&) override        { return juce::Font (juce::FontOptions (12.0f)); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override
    {
        return juce::Font (juce::FontOptions (13.0f, juce::Font::bold));
    }

    // ---- Buttons ----
    void drawButtonBackground (juce::Graphics& g, juce::Button& button, const juce::Colour&,
                               bool highlighted, bool down) override
    {
        const auto r = button.getLocalBounds().toFloat().reduced (2.0f);
        const auto accent = button.findColour (juce::TextButton::buttonColourId);
        const float corner = r.getHeight() * 0.5f;

        g.setColour (accent.withAlpha (0.14f + (highlighted ? 0.12f : 0.0f) + (down ? 0.12f : 0.0f)));
        g.fillRoundedRectangle (r, corner);
        g.setColour (accent.withAlpha (0.9f));
        g.drawRoundedRectangle (r, corner, 1.3f);
    }
};
