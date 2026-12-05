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

// Unison: how many detuned copies of each oscillator, how far apart, how wide in stereo
struct UnisonSettings
{
    int voices = 1;
    float detuneCents = 0.0f;
    float spread = 0.0f;
};

// One playing note:
//   (2 oscillators x up to 7 unison copies) -> stereo low-pass filter -> amp ADSR
// The filter cutoff is moved by a filter envelope and an LFO.
class SynthVoice : public juce::SynthesiserVoice
{
public:
    static constexpr int maxUnison = 7;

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
    void setUnisonParameters (const UnisonSettings& newUnison);
    void setFilterEnvelope (const juce::ADSR::Parameters& params, float amount);   // amount: -1..+1
    void setLfo (int waveform, float rateHz, float depth01);                        // depth: 0..1

private:
    void updateFrequencies();

    Oscillator oscA[maxUnison], oscB[maxUnison];
    OscSettings settingsA, settingsB;
    UnisonSettings unison;

    float panLeft[maxUnison] {};    // per-copy left/right gains
    float panRight[maxUnison] {};

    double noteHz = 0.0;            // pitch of the MIDI note being played
    juce::Random random;            // random start phases make the unison stack sound thick

    juce::ADSR adsr;                // controls loudness
    juce::ADSR filterAdsr;          // controls filter cutoff
    float filterEnvAmount = 0.0f;

    Oscillator lfo;                 // reuses the oscillator class at a very low frequency
    float lfoDepth = 0.0f;

    juce::dsp::StateVariableTPTFilter<float> filter;   // 2 channels: left and right
    juce::SmoothedValue<float> cutoffSmoothed { 8000.0f };   // avoids zipper noise on knob moves

    float level = 0.0f;             // from MIDI velocity
};
