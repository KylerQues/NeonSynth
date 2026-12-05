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

    // A dropdown (used for waveforms), its label, and its parameter link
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

    // Each row: a section title, an optional dropdown, then knobs
    void layoutRow (juce::Rectangle<int> row, juce::Label& title, Selector* selector,
                    std::initializer_list<Knob*> knobs);

    static constexpr int numRows = 6;

    NeonSynthAudioProcessor& audioProcessor;

    juce::Label oscATitle, oscBTitle, unisonTitle, ampTitle, filterEnvTitle, lfoTitle;

    Selector oscAWave, oscBWave, lfoWave;

    Knob oscAOctave, oscAFine, oscALevel;
    Knob oscBOctave, oscBFine, oscBLevel;
    Knob unisonVoicesKnob, unisonDetuneKnob, unisonSpreadKnob;
    Knob cutoffKnob, resonanceKnob;
    Knob attackKnob, decayKnob, sustainKnob, releaseKnob, gainKnob;
    Knob fenvAttackKnob, fenvDecayKnob, fenvSustainKnob, fenvReleaseKnob, fenvAmountKnob;
    Knob lfoRateKnob, lfoDepthKnob;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonSynthAudioProcessorEditor)
};
