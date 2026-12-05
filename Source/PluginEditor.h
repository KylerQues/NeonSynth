#pragma once
#include "PluginProcessor.h"

class NeonSynthAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit NeonSynthAudioProcessorEditor (NeonSynthAudioProcessor&);
    ~NeonSynthAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // A knob, its label, and the link to its parameter.
    // The attachment is declared last so it is destroyed before the slider.
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void setupKnob (Knob& knob, const juce::String& text, const char* paramID);

    NeonSynthAudioProcessor& audioProcessor;

    Knob cutoffKnob, resonanceKnob;
    Knob attackKnob, decayKnob, sustainKnob, releaseKnob, gainKnob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonSynthAudioProcessorEditor)
};
