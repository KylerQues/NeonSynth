#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "ParameterIDs.h"

// Defines every parameter: ID, display name, range and default.
inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    using juce::AudioParameterChoice;
    using juce::AudioParameterFloat;
    using juce::AudioParameterFloatAttributes;
    using juce::AudioParameterInt;
    using juce::NormalisableRange;
    using juce::ParameterID;

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    const juce::StringArray waveNames { "Saw", "Square", "Triangle", "Sine" };

    // Both oscillators have the same four controls
    auto addOscillator = [&] (const char* waveID, const char* octaveID, const char* fineID,
                              const char* levelID, const juce::String& name, float defaultLevel)
    {
        layout.add (std::make_unique<AudioParameterChoice> (
            ParameterID { waveID, 1 }, name + " Wave", waveNames, 0));

        layout.add (std::make_unique<AudioParameterInt> (
            ParameterID { octaveID, 1 }, name + " Octave", -2, 2, 0));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { fineID, 1 }, name + " Fine",
            NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
            AudioParameterFloatAttributes().withLabel ("ct")));

        layout.add (std::make_unique<AudioParameterFloat> (
            ParameterID { levelID, 1 }, name + " Level",
            NormalisableRange<float> (0.0f, 1.0f, 0.001f), defaultLevel));
    };

    // OSC A defaults to full level; OSC B starts silent so the sound matches Step 4
    addOscillator (ParamIDs::osc1Wave, ParamIDs::osc1Octave, ParamIDs::osc1Fine, ParamIDs::osc1Level, "OSC A", 1.0f);
    addOscillator (ParamIDs::osc2Wave, ParamIDs::osc2Octave, ParamIDs::osc2Fine, ParamIDs::osc2Level, "OSC B", 0.0f);

    // Unison: stack several detuned copies of each oscillator (1 = off)
    layout.add (std::make_unique<AudioParameterInt> (
        ParameterID { ParamIDs::unisonVoices, 1 }, "Unison Voices", 1, 7, 1));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::unisonDetune, 1 }, "Unison Detune",
        NormalisableRange<float> (0.0f, 100.0f, 0.1f, 0.6f), 15.0f,
        AudioParameterFloatAttributes().withLabel ("ct")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::unisonSpread, 1 }, "Unison Spread",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.5f));

    // Filter: cutoff is skewed so the low end (where most musical sweeps happen) gets more room
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterCutoff, 1 }, "Cutoff",
        NormalisableRange<float> (20.0f, 20000.0f, 0.01f, 0.3f), 8000.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::filterResonance, 1 }, "Resonance",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.1f));

    // Filter envelope: opens/closes the filter on every note. Amount is bipolar (negative = closes on attack).
    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fenvAttack, 1 }, "Filter Env Attack",
        NormalisableRange<float> (0.001f, 5.0f, 0.001f, 0.4f), 0.005f,
        AudioParameterFloatAttributes().withLabel ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fenvDecay, 1 }, "Filter Env Decay",
        NormalisableRange<float> (0.001f, 5.0f, 0.001f, 0.4f), 0.3f,
        AudioParameterFloatAttributes().withLabel ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fenvSustain, 1 }, "Filter Env Sustain",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.3f));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fenvRelease, 1 }, "Filter Env Release",
        NormalisableRange<float> (0.001f, 8.0f, 0.001f, 0.4f), 0.3f,
        AudioParameterFloatAttributes().withLabel ("s")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::fenvAmount, 1 }, "Filter Env Amount",
        NormalisableRange<float> (-1.0f, 1.0f, 0.001f), 0.0f));

    // LFO: wobbles the filter cutoff. Depth 0 = off.
    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ParamIDs::lfoWave, 1 }, "LFO Wave", waveNames, 3));   // default Sine

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::lfoRate, 1 }, "LFO Rate",
        NormalisableRange<float> (0.05f, 20.0f, 0.01f, 0.4f), 2.0f,
        AudioParameterFloatAttributes().withLabel ("Hz")));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ParamIDs::lfoDepth, 1 }, "LFO Depth",
        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.0f));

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
