#include "SynthVoice.h"

bool SynthVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*> (sound) != nullptr;
}

void SynthVoice::prepare (double sampleRate)
{
    oscA.setSampleRate (sampleRate);
    oscB.setSampleRate (sampleRate);

    adsr.setSampleRate (sampleRate);
    adsr.setParameters ({ 0.005f, 0.2f, 0.7f, 0.3f });

    juce::dsp::ProcessSpec spec { sampleRate, 512, 1 };   // 1 channel: each voice is mono
    filter.prepare (spec);
    filter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    filter.setCutoffFrequency (8000.0f);

    cutoffSmoothed.reset (sampleRate, 0.02);               // 20 ms glide
    cutoffSmoothed.setCurrentAndTargetValue (8000.0f);
}

void SynthVoice::setEnvelopeParameters (const juce::ADSR::Parameters& params)
{
    adsr.setParameters (params);
}

void SynthVoice::setFilterParameters (float cutoffHz, float resonance01)
{
    const float maxCutoff = 0.45f * (float) getSampleRate();   // stay safely below Nyquist
    cutoffSmoothed.setTargetValue (juce::jlimit (20.0f, maxCutoff, cutoffHz));

    // Map 0..1 to a Q of about 0.7 (no peak) up to 14 (strong, ringing peak)
    filter.setResonance (0.707f * std::pow (20.0f, resonance01));
}

void SynthVoice::setOscillatorParameters (const OscSettings& a, const OscSettings& b)
{
    settingsA = a;
    settingsB = b;

    oscA.setWaveform (a.waveform);
    oscB.setWaveform (b.waveform);

    updateFrequencies();   // so octave/fine changes are heard on held notes too
}

void SynthVoice::updateFrequencies()
{
    if (noteHz <= 0.0)
        return;

    // Octave shifts double/halve the pitch; 100 cents = one semitone, 1200 cents = one octave
    auto shifted = [this] (const OscSettings& s)
    {
        return noteHz * std::pow (2.0, (double) s.octave + (double) s.fineCents / 1200.0);
    };

    oscA.setFrequency (shifted (settingsA));
    oscB.setFrequency (shifted (settingsB));
}

void SynthVoice::startNote (int midiNoteNumber, float velocity,
                            juce::SynthesiserSound*, int)
{
    noteHz = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);
    level = velocity;

    updateFrequencies();
    oscA.reset();
    oscB.reset();

    // Start the filter fresh at the current cutoff (no leftover ringing or glide)
    cutoffSmoothed.setCurrentAndTargetValue (cutoffSmoothed.getTargetValue());
    filter.setCutoffFrequency (cutoffSmoothed.getTargetValue());
    filter.reset();

    adsr.noteOn();
}

void SynthVoice::stopNote (float, bool allowTailOff)
{
    if (allowTailOff)
    {
        adsr.noteOff();   // fade out; renderNextBlock frees the voice when it finishes
    }
    else
    {
        adsr.reset();
        clearCurrentNote();
    }
}

void SynthVoice::renderNextBlock (juce::AudioBuffer<float>& outputBuffer,
                                  int startSample, int numSamples)
{
    if (! isVoiceActive())
        return;

    const int numChannels = outputBuffer.getNumChannels();

    // If both oscillators are at full level, scale down so the mix doesn't get louder
    const float levelA = settingsA.level;
    const float levelB = settingsB.level;
    const float mixScale = 1.0f / juce::jmax (1.0f, levelA + levelB);

    for (int i = 0; i < numSamples; ++i)
    {
        if (cutoffSmoothed.isSmoothing())
            filter.setCutoffFrequency (cutoffSmoothed.getNextValue());

        const float env = adsr.getNextSample();

        const float mixed = (oscA.getNextSample() * levelA + oscB.getNextSample() * levelB) * mixScale;
        const float filtered = filter.processSample (0, mixed);
        const float sample = filtered * level * env * 0.25f;   // 0.25 leaves headroom for chords

        for (int ch = 0; ch < numChannels; ++ch)
            outputBuffer.addSample (ch, startSample + i, sample);

        if (! adsr.isActive())
        {
            clearCurrentNote();   // envelope finished, free this voice
            break;
        }
    }
}
