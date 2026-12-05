#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "SynthSound.h"

// One playing note: naive saw oscillator -> low-pass filter -> ADSR envelope.
class SynthVoice : public juce::SynthesiserVoice
{
public:
    bool canPlaySound (juce::SynthesiserSound* sound) override;

    void startNote (int midiNoteNumber, float velocity,
                    juce::SynthesiserSound*, int currentPitchWheelPosition) override;
    void stopNote (float velocity, bool allowTailOff) override;

    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}

    void renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                          int startSample, int numSamples) override;

    // Called from prepareToPlay so envelope and filter know the sample rate
    void prepare (double sampleRate);

    // Called every audio block with the current knob values
    void setEnvelopeParameters (const juce::ADSR::Parameters& params);
    void setFilterParameters (float cutoffHz, float resonance01);

private:
    juce::ADSR adsr;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::SmoothedValue<float> cutoffSmoothed { 8000.0f };   // avoids zipper noise on sweeps

    double phase = 0.0;       // 0..1 position within one saw cycle
    double phaseDelta = 0.0;  // how much phase advances per sample
    float level = 0.0f;       // from MIDI velocity
};
