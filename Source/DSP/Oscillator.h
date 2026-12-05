#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

// A simple band-unlimited oscillator. Header-only, so no CMake change needed.
// (Anti-aliasing is added in a later step.)
class Oscillator
{
public:
    enum Waveform { Saw = 0, Square, Triangle, Sine };

    void setSampleRate (double newSampleRate) { sampleRate = newSampleRate; }

    void setFrequency (double hz)
    {
        // Keep it below Nyquist so it can't fold back into a wrong pitch
        hz = juce::jlimit (0.0, 0.49 * sampleRate, hz);
        phaseDelta = sampleRate > 0.0 ? hz / sampleRate : 0.0;
    }

    void setWaveform (int newWaveform) { waveform = juce::jlimit (0, 3, newWaveform); }

    void reset() { phase = 0.0; }

    void setPhase (double newPhase) { phase = newPhase - std::floor (newPhase); }

    float getNextSample()
    {
        float out = 0.0f;

        switch (waveform)
        {
            case Saw:      out = (float) (2.0 * phase - 1.0); break;
            case Square:   out = phase < 0.5 ? 1.0f : -1.0f; break;
            case Triangle: out = (float) (1.0 - 4.0 * std::abs (phase - 0.5)); break;
            case Sine:     out = (float) std::sin (juce::MathConstants<double>::twoPi * phase); break;
            default: break;
        }

        phase += phaseDelta;
        if (phase >= 1.0)
            phase -= 1.0;

        return out;
    }

private:
    double sampleRate = 44100.0;
    double phase = 0.0;        // 0..1 position within one cycle
    double phaseDelta = 0.0;   // phase advance per sample
    int waveform = Saw;
};
