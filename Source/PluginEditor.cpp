#include "PluginEditor.h"

NeonSynthAudioProcessorEditor::NeonSynthAudioProcessorEditor (NeonSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setSize (800, 500);
}

void NeonSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Dark gradient background
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff05070f), 0.0f, 0.0f,
                                             juce::Colour (0xff140a2a), bounds.getWidth(), bounds.getHeight(),
                                             false));
    g.fillAll();

    // Neon title with a fake glow (draw it a few times, fading out)
    const auto neon = juce::Colour (0xff00f0ff);
    g.setFont (juce::FontOptions (48.0f, juce::Font::bold));
    for (int i = 6; i >= 1; --i)
    {
        g.setColour (neon.withAlpha (0.04f * (7 - i)));
        g.drawText ("NEONSYNTH", getLocalBounds().expanded (i), juce::Justification::centred);
    }
    g.setColour (neon);
    g.drawText ("NEONSYNTH", getLocalBounds(), juce::Justification::centred);
}

void NeonSynthAudioProcessorEditor::resized() {}
