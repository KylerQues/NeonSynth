#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <cmath>

// Colours and small drawing helpers shared by the whole galaxy interface.
namespace Galaxy
{
    inline juce::Colour blue()   { return juce::Colour (0xff4aa8ff); }
    inline juce::Colour violet() { return juce::Colour (0xff9b6bff); }
    inline juce::Colour pink()   { return juce::Colour (0xffff5fb8); }
    inline juce::Colour gold()   { return juce::Colour (0xffffd27a); }
    inline juce::Colour ink()    { return juce::Colour (0xff05030f); }

    // blue -> violet -> pink, t from 0 to 1 (used for knob value arcs)
    inline juce::Colour ramp (float t)
    {
        t = juce::jlimit (0.0f, 1.0f, t);
        return t < 0.5f ? blue().interpolatedWith (violet(), t * 2.0f)
                        : violet().interpolatedWith (pink(), (t - 0.5f) * 2.0f);
    }

    inline double seconds() { return juce::Time::getMillisecondCounterHiRes() * 0.001; }

    // Replace NaN / infinity with silence so a bad audio sample never reaches the drawing code
    inline void scrub (float* data, int n)
    {
        for (int i = 0; i < n; ++i)
            if (! std::isfinite (data[i]))
                data[i] = 0.0f;
    }

    // A soft glow: one wide faint stroke under a crisp core stroke
    inline void glowStroke (juce::Graphics& g, const juce::Path& path, juce::Colour c, float thickness)
    {
        const auto b = path.getBounds();
        if (path.isEmpty() || ! std::isfinite (b.getX()) || ! std::isfinite (b.getY())
                           || ! std::isfinite (b.getWidth()) || ! std::isfinite (b.getHeight()))
            return;

        g.setColour (c.withAlpha (0.18f));
        g.strokePath (path, juce::PathStrokeType (thickness + 5.0f, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
        g.setColour (c.withAlpha (0.95f));
        g.strokePath (path, juce::PathStrokeType (thickness, juce::PathStrokeType::curved,
                                                  juce::PathStrokeType::rounded));
    }

    // A dark "screen" that displays sit in
    inline void drawScreen (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour accent)
    {
        g.setColour (juce::Colour (0xff04030c).withAlpha (0.9f));
        g.fillRoundedRectangle (r, 10.0f);
        g.setColour (accent.withAlpha (0.16f));
        g.drawRoundedRectangle (r.expanded (1.0f), 11.0f, 2.0f);
        g.setColour (accent.withAlpha (0.55f));
        g.drawRoundedRectangle (r, 10.0f, 1.0f);
    }
}
