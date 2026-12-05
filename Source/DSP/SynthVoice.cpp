#include "SynthVoice.h"

bool SynthVoice::canPlaySound (juce::SynthesiserSound* sound)
{
    return dynamic_cast<SynthSound*> (sound) != nullptr;
}

void SynthVoice::prepare (double sampleRate)
{
    adsr.setSampleRate (sampleRate);
    adsr.setParameters ({ 0.005f, 0.2f, 0.7f, 0.3f });
}

void SynthVoice::setEnvelopeParameters (const juce::ADSR::Parameters& params)
{
    adsr.setParameters (params);
}

void SynthVoice::startNote (int midiNoteNumber, float velocity,
                            juce::SynthesiserSound*, int)
{
    const double frequency = juce::MidiMessage::getMidiNoteInHertz (midiNoteNumber);
    phaseDelta = frequency / getSampleRate();
    phase = 0.0;
    level = velocity;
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

    for (int i = 0; i < numSamples; ++i)
    {
        const float env = adsr.getNextSample();

        // Naive saw: ramps -1 to +1 each cycle. (Aliasing fixed in a later step.)
        const float saw = (float) (2.0 * phase - 1.0);
        const float sample = saw * level * env * 0.25f;   // 0.25 leaves headroom for chords

        for (int ch = 0; ch < numChannels; ++ch)
            outputBuffer.addSample (ch, startSample + i, sample);

        phase += phaseDelta;
        if (phase >= 1.0)
            phase -= 1.0;

        if (! adsr.isActive())
        {
            clearCurrentNote();   // envelope finished, free this voice
            break;
        }
    }
}
