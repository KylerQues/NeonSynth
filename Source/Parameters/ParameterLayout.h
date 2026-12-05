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

    // Filter: cutoff is skewed so the low end (where most musical sweeps happen) gets more room
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterCutoff, 1 }, "Cutoff",
        NormalisableRange<float> (20.0f, 20000.0f, 0.01f, 0.3f), 8000.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterResonance, 1 }, "Resonance",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.1f));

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
