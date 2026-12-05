#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <cmath>

// Oscillator with PolyBLEP anti-aliasing on saw and square.
// Header-only, so no CMake change needed.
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
        double out = 0.0;

        switch (waveform)
        {
            case Saw:
                // The naive saw jumps from +1 back to -1 once per cycle. That sharp edge
                // creates aliasing, so PolyBLEP smooths the jump over two samples.
                out = 2.0 * phase - 1.0;
                out -= polyBlep (phase);
                break;

            case Square:
                // A square has two jumps per cycle (up at 0, down at 0.5), so smooth both.
                out = phase < 0.5 ? 1.0 : -1.0;
                out += polyBlep (phase);
                out -= polyBlep (std::fmod (phase + 0.5, 1.0));
                break;

            case Triangle:
                // Triangle has no sharp edges, only corners, so the naive version is fine.
                out = 1.0 - 4.0 * std::abs (phase - 0.5);
                break;

            case Sine:
                out = std::sin (juce::MathConstants<double>::twoPi * phase);
                break;

            default: break;
        }

        phase += phaseDelta;
        if (phase >= 1.0)
            phase -= 1.0;

        return (float) out;
    }

private:
    // Correction curve applied for one sample either side of a jump.
    // t is the phase (0..1) relative to the jump; phaseDelta is the step per sample.
    double polyBlep (double t) const
    {
        const double dt = phaseDelta;

        if (dt <= 0.0)
            return 0.0;

        if (t < dt)                    // just after the jump
        {
            t /= dt;
            return t + t - t * t - 1.0;
        }

        if (t > 1.0 - dt)              // just before the jump
        {
            t = (t - 1.0) / dt;
            return t * t + t + t + 1.0;
        }

        return 0.0;
    }

    double sampleRate = 44100.0;
    double phase = 0.0;        // 0..1 position within one cycle
    double phaseDelta = 0.0;   // phase advance per sample
    int waveform = Saw;
};
