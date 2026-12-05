#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include "SynthSound.h"

// One playing note: a naive saw oscillator shaped by a (fixed, for now) envelope.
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

    // Called from prepareToPlay so the envelope knows the sample rate
    void prepare (double sampleRate);

private:
    juce::ADSR adsr;

    double phase = 0.0;       // 0..1 position within one saw cycle
    double phaseDelta = 0.0;  // how much phase advances per sample
    float level = 0.0f;       // from MIDI velocity
};
