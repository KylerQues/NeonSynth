#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ParameterIDs.h"

// Defines every parameter: ID, display name, range and default.
inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using juce::AudioParameterFloat;
    using juce::AudioParameterFloatAttributes;
    using juce::NormalisableRange;
    using juce::ParameterID;

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Time ranges use a skew (last number) so the small values get more knob travel.
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::attack, 1 }, "Attack",
        NormalisableRange<float> (0.001f, 5.0f, 0.001f, 0.4f), 0.005f,
        AudioParameterFloatAttributes().withLabel ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::decay, 1 }, "Decay",
        NormalisableRange<float> (0.001f, 5.0f, 0.001f, 0.4f), 0.2f,
        AudioParameterFloatAttributes().withLabel ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::sustain, 1 }, "Sustain",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::release, 1 }, "Release",
        NormalisableRange<float> (0.001f, 8.0f, 0.001f, 0.4f), 0.3f,
        AudioParameterFloatAttributes().withLabel ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::gain, 1 }, "Gain",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));

    return layout;
}
