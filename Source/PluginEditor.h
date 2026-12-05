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
    NeonSynthAudioProcessor& processor;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonSynthAudioProcessorEditor)
};
