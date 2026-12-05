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

    // A dropdown (used for the waveform), its label, and its parameter link
    struct Selector
    {
        juce::ComboBox box;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;
    };

    void setupKnob (Knob& knob, const juce::String& text, const char* paramID);
    void setupSelector (Selector& selector, const juce::String& text, const char* paramID,
                        const juce::StringArray& items);
    void setupSectionLabel (juce::Label& label, const juce::String& text);

    void layoutOscillatorRow (juce::Rectangle<int> row, juce::Label& title,
                              Selector& wave, Knob& octave, Knob& fine, Knob& level);
    void layoutKnobRow (juce::Rectangle<int> row, juce::Label* title,
                        std::initializer_list<Knob*> knobs);

    NeonSynthAudioProcessor& audioProcessor;

    juce::Label oscATitle, oscBTitle;
    Selector oscAWave, oscBWave;
    Knob oscAOctave, oscAFine, oscALevel;
    Knob oscBOctave, oscBFine, oscBLevel;

    juce::Label unisonTitle, envTitle;
    Knob unisonVoicesKnob, unisonDetuneKnob, unisonSpreadKnob;

    Knob cutoffKnob, resonanceKnob;
    Knob attackKnob, decayKnob, sustainKnob, releaseKnob, gainKnob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonSynthAudioProcessorEditor)
};
