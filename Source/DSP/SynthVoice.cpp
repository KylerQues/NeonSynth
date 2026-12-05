#include "SynthVoice.h"

namespace
{
    // How far (in octaves) the modulation can move the cutoff at full amount/depth
    constexpr float envOctaves = 7.0f;
    constexpr float lfoOctaves = 4.0f;
}

bool SynthVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*> (sound) != nullptr;
}

void SynthVoice::prepare (double sampleRate)
{
    for (int i = 0; i < maxUnison; ++i)
    {
        oscA[i].setSampleRate (sampleRate);
        oscB[i].setSampleRate (sampleRate);
    }

    lfo.setSampleRate (sampleRate);

    adsr.setSampleRate (sampleRate);
    adsr.setParameters ({ 0.005f, 0.2f, 0.7f, 0.3f });

    filterAdsr.setSampleRate (sampleRate);
    filterAdsr.setParameters ({ 0.005f, 0.3f, 0.3f, 0.3f });

    juce::dsp::ProcessSpec spec { sampleRate, 512, 2 };   // 2 channels: left and right
    filter.prepare (spec);
    filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    filter.setCutoffFrequency (8000.0f);

    cutoffSmoothed.reset (sampleRate, 0.02);               // 20 ms glide
    cutoffSmoothed.setCurrentAndTargetValue (8000.0f);

    setUnisonParameters (unison);                          // computes the pan gains
}

void SynthVoice::setEnvelopeParameters (const juce::ADSR::Parameters& params)
{
    adsr.setParameters (params);
}

void SynthVoice::setFilterEnvelope (const juce::ADSR::Parameters& params, float amount)
{
    filterAdsr.setParameters (params);
    filterEnvAmount = amount;
}

void SynthVoice::setLfo (int waveform, float rateHz, float depth01)
{
    lfo.setWaveform (waveform);
    lfo.setFrequency (rateHz);
    lfoDepth = depth01;
}

void SynthVoice::setFilterParameters (float cutoffHz, float resonance01)
{
    cutoffSmoothed.setTargetValue (juce::jlimit (20.0f, 20000.0f, cutoffHz));

    // Map 0..1 to a Q of about 0.7 (no peak) up to 14 (strong, ringing peak)
    filter.setResonance (0.707f * std::pow (20.0f, resonance01));
}

void SynthVoice::setOscillatorParameters (const OscSettings& a, const OscSettings& b)
{
    settingsA = a;
    settingsB = b;

    for (int i = 0; i < maxUnison; ++i)
    {
        oscA[i].setWaveform (a.waveform);
        oscB[i].setWaveform (b.waveform);
    }

    updateFrequencies();   // so octave/fine changes are heard on held notes too
}

void SynthVoice::setUnisonParameters (const UnisonSettings& newUnison)
{
    unison = newUnison;
    unison.voices = juce::jlimit (1, maxUnison, unison.voices);

    const int n = unison.voices;

    for (int i = 0; i < n; ++i)
    {
        // Position of this copy across the stack: -1 (leftmost) ... +1 (rightmost)
        const float position = n > 1 ? (2.0f * (float) i / (float) (n - 1)) - 1.0f : 0.0f;

        // Equal-power pan, scaled so a centered copy has gain 1.0 (same level as before unison existed)
        const float pan = position * unison.spread;                 // -1..+1
        const float angle = (pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f;
        panLeft[i]  = std::sqrt (2.0f) * std::cos (angle);
        panRight[i] = std::sqrt (2.0f) * std::sin (angle);
    }

    updateFrequencies();
}

void SynthVoice::updateFrequencies()
{
    if (noteHz <= 0.0)
        return;

    const int n = unison.voices;

    for (int i = 0; i < n; ++i)
    {
        const float position = n > 1 ? (2.0f * (float) i / (float) (n - 1)) - 1.0f : 0.0f;
        const double unisonCents = (double) position * (double) unison.detuneCents;

        // Octave shifts double/halve the pitch; 1200 cents = one octave
        auto shifted = [&] (const OscSettings& s)
        {
            return noteHz * std::pow (2.0, (double) s.octave + ((double) s.fineCents + unisonCents) / 1200.0);
        };

        oscA[i].setFrequency (shifted (settingsA));
        oscB[i].setFrequency (shifted (settingsB));
    }
}

void SynthVoice::startNote (int midiNoteNumber, float velocity,
                            juce::SynthesiserSound*, int)
{
    noteHz = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);
    level = velocity;

    updateFrequencies();

    // First copy starts at phase 0; the rest start at random phases so they don't sum into one spike
    for (int i = 0; i < maxUnison; ++i)
    {
        oscA[i].setPhase (i == 0 ? 0.0 : random.nextDouble());
        oscB[i].setPhase (i == 0 ? 0.0 : random.nextDouble());
    }

    lfo.reset();   // the LFO restarts on every note, so wobbles line up with your rhythm

    // Start the filter fresh at the current cutoff (no leftover ringing or glide)
    cutoffSmoothed.setCurrentAndTargetValue (cutoffSmoothed.getTargetValue());
    filter.setCutoffFrequency (cutoffSmoothed.getTargetValue());
    filter.reset();

    adsr.noteOn();
    filterAdsr.noteOn();
}

void SynthVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff)
    {
        adsr.noteOff();         // fade out; renderNextBlock frees the voice when it finishes
        filterAdsr.noteOff();
    }
    else
    {
        adsr.reset();
        filterAdsr.reset();
        clearCurrentNote();
    }
}

void SynthVoice::renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                                  int startSample, int numSamples)
{
    if (! isVoiceActive())
        return;

    const int numChannels = outputBuffer.getNumChannels();
    const int n = unison.voices;

    const float levelA = settingsA.level;
    const float levelB = settingsB.level;

    // Keep loudness roughly constant: scale down when both oscillators are up,
    // and when more unison copies are stacked
    const float mixScale = (1.0f / juce::jmax (1.0f, levelA + levelB)) / std::sqrt ((float) n);

    const float maxCutoff = 0.45f * (float) getSampleRate();   // stay safely below Nyquist

    for (int i = 0; i < numSamples; ++i)
    {
        // --- Filter cutoff: knob value, moved by the filter envelope and the LFO ---
        const float baseCutoff = cutoffSmoothed.getNextValue();
        const float filterEnv  = filterAdsr.getNextSample();
        const float lfoValue   = lfo.getNextSample();

        const float octaves = filterEnvAmount * envOctaves * filterEnv
                            + lfoDepth * lfoOctaves * lfoValue;

        filter.setCutoffFrequency (juce::jlimit (20.0f, maxCutoff, baseCutoff * std::exp2 (octaves)));

        // --- Oscillators ---
        const float env = adsr.getNextSample();

        // Sum all unison copies of both oscillators into left and right
        float left = 0.0f, right = 0.0f;

        for (int u = 0; u < n; ++u)
        {
            const float s = oscA[u].getNextSample() * levelA + oscB[u].getNextSample() * levelB;
            left  += s * panLeft[u];
            right += s * panRight[u];
        }

        left  = filter.processSample (0, left  * mixScale);
        right = filter.processSample (1, right * mixScale);

        const float gain = level * env * 0.25f;   // 0.25 leaves headroom for chords

        outputBuffer.addSample (0, startSample + i, left * gain);
        if (numChannels > 1)
            outputBuffer.addSample (1, startSample + i, right * gain);

        if (! adsr.isActive())
        {
            clearCurrentNote();   // envelope finished, free this voice
            break;
        }
    }
}
