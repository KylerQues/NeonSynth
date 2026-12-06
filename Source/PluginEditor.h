#pragma once
#include "PluginProcessor.h"
#include "UI/GalaxyLookAndFeel.h"
#include "UI/BlackHoleView.h"

class NeonSynthAudioProcessorEditor : public juce::AudioProcessorEditor,
                                      private juce::Timer
{
public:
    explicit NeonSynthAudioProcessorEditor (NeonSynthAudioProcessor&);
    ~NeonSynthAudioProcessorEditor() override;

    void paint (juce::Graphics&) override {}   // the black hole view paints everything
    void resized() override;
    void parentHierarchyChanged() override;

private:
    void timerCallback() override;
    void forceSoftwareRenderer();

    // Declared first so it is destroyed last
    GalaxyLookAndFeel lnf;

    BlackHoleView view;
    bool rendererChecked = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonSynthAudioProcessorEditor)
};
