#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include "SynthSound.h"
#include "Oscillator.h"

// The settings for one oscillator, read from the knobs
struct OscSettings
{
    int waveform = 0;
    int octave = 0;
    float fineCents = 0.0f;
    float level = 1.0f;
};

// One playing note: two oscillators -> low-pass filter -> ADSR envelope.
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

    // Called from prepareToPlay so everything knows the sample rate
    void prepare (double sampleRate);

    // Called every audio block with the current knob values
    void setEnvelopeParameters (const juce::ADSR::Parameters& params);
    void setFilterParameters (float cutoffHz, float resonance01);
    void setOscillatorParameters (const OscSettings& a, const OscSettings& b);

private:
    void updateFrequencies();

    Oscillator oscA, oscB;
    OscSettings settingsA, settingsB;
    double noteHz = 0.0;      // pitch of the MIDI note being played

    juce::ADSR adsr;
    juce::dsp::StateVariableTPTFilter<float> filter;
    juce::SmoothedValue<float> cutoffSmoothed { 8000.0f };   // avoids zipper noise on sweeps

    float level = 0.0f;       // from MIDI velocity
};
