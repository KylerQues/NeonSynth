#include "PluginEditor.h"
#include "Parameters/ParameterIDs.h"

namespace
{
    const juce::Colour neon (0xff00f0ff);
}

NeonSynthAudioProcessorEditor::NeonSynthAudioProcessorEditor (NeonSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setupKnob (cutoffKnob,    "CUTOFF", ParamIDs::filterCutoff);
    setupKnob (resonanceKnob, "RESO",   ParamIDs::filterResonance);
    setupKnob (attackKnob,  "ATTACK",  ParamIDs::attack);
    setupKnob (decayKnob,   "DECAY",   ParamIDs::decay);
    setupKnob (sustainKnob, "SUSTAIN", ParamIDs::sustain);
    setupKnob (releaseKnob, "RELEASE", ParamIDs::release);
    setupKnob (gainKnob,    "GAIN",    ParamIDs::gain);

    setSize (800, 500);
}

void NeonSynthAudioProcessorEditor::setupKnob (Knob& k, const juce::String& text, const char* paramID)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, neon);
    k.slider.setColour (juce::Slider::thumbColourId, neon);
    k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, neon);

    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, paramID, k.slider);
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
    auto titleArea = getLocalBounds().removeFromTop (120);
    g.setFont (juce::FontOptions (44.0f, juce::Font::bold));
    for (int i = 6; i >= 1; --i)
    {
        g.setColour (neon.withAlpha (0.04f * (7 - i)));
        g.drawText ("NEONSYNTH", titleArea.expanded (i), juce::Justification::centred);
    }
    g.setColour (neon);
    g.drawText ("NEONSYNTH", titleArea, juce::Justification::centred);
}

void NeonSynthAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().withTrimmedTop (140).reduced (30);
    const int colWidth = area.getWidth() / 7;

    Knob* knobs[] = { &cutoffKnob, &resonanceKnob, &attackKnob, &decayKnob, &sustainKnob, &releaseKnob, &gainKnob };

    for (auto* k : knobs)
    {
        auto col = area.removeFromLeft (colWidth);
        k->label.setBounds (col.removeFromTop (24));
        k->slider.setBounds (col);
    }
}
