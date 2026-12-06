#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DSP/SynthSound.h"
#include "DSP/SynthVoice.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"

namespace
{
    OscParamPointers getOscPointers (juce::AudioProcessorValueTreeState& apvts,
                                     const char* wave, const char* octave,
                                     const char* fine, const char* level)
    {
        OscParamPointers p;
        p.wave   = apvts.getRawParameterValue (wave);
        p.octave = apvts.getRawParameterValue (octave);
        p.fine   = apvts.getRawParameterValue (fine);
        p.level  = apvts.getRawParameterValue (level);
        return p;
    }

    OscSettings readOsc (const OscParamPointers& p)
    {
        OscSettings s;
        s.waveform  = (int) p.wave->load();     // choice parameters read back as an index
        s.octave    = (int) p.octave->load();
        s.fineCents = p.fine->load();
        s.level     = p.level->load();
        return s;
    }
}

NeonSynthAudioProcessor::NeonSynthAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
    osc1Params = getOscPointers (apvts, ParamIDs::osc1Wave, ParamIDs::osc1Octave,
                                 ParamIDs::osc1Fine, ParamIDs::osc1Level);
    osc2Params = getOscPointers (apvts, ParamIDs::osc2Wave, ParamIDs::osc2Octave,
                                 ParamIDs::osc2Fine, ParamIDs::osc2Level);

    unisonVoicesParam = apvts.getRawParameterValue (ParamIDs::unisonVoices);
    unisonDetuneParam = apvts.getRawParameterValue (ParamIDs::unisonDetune);
    unisonSpreadParam = apvts.getRawParameterValue (ParamIDs::unisonSpread);

    fenvAttackParam  = apvts.getRawParameterValue (ParamIDs::fenvAttack);
    fenvDecayParam   = apvts.getRawParameterValue (ParamIDs::fenvDecay);
    fenvSustainParam = apvts.getRawParameterValue (ParamIDs::fenvSustain);
    fenvReleaseParam = apvts.getRawParameterValue (ParamIDs::fenvRelease);
    fenvAmountParam  = apvts.getRawParameterValue (ParamIDs::fenvAmount);

    lfoWaveParam  = apvts.getRawParameterValue (ParamIDs::lfoWave);
    lfoRateParam  = apvts.getRawParameterValue (ParamIDs::lfoRate);
    lfoDepthParam = apvts.getRawParameterValue (ParamIDs::lfoDepth);

    cutoffParam    = apvts.getRawParameterValue (ParamIDs::filterCutoff);
    resonanceParam = apvts.getRawParameterValue (ParamIDs::filterResonance);
    attackParam  = apvts.getRawParameterValue (ParamIDs::attack);
    decayParam   = apvts.getRawParameterValue (ParamIDs::decay);
    sustainParam = apvts.getRawParameterValue (ParamIDs::sustain);
    releaseParam = apvts.getRawParameterValue (ParamIDs::release);
    gainParam    = apvts.getRawParameterValue (ParamIDs::gain);

    lastGain = gainParam->load();

    synth.addSound (new SynthSound());

    // When all 8 voices are busy, JUCE steals the oldest one for a new note.
    for (int i = 0; i < numVoices; ++i)
        synth.addVoice (new SynthVoice());
}

void NeonSynthAudioProcessor::prepareToPlay (double sampleRate, int)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
            voice->prepare (sampleRate);

    lastGain = gainParam->load();
}

void NeonSynthAudioProcessor::releaseResources() {}

bool NeonSynthAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void NeonSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // Read the current knob values once per block
    const juce::ADSR::Parameters env { attackParam->load(),
                                       decayParam->load(),
                                       sustainParam->load(),
                                       releaseParam->load() };

    const float cutoff    = cutoffParam->load();
    const float resonance = resonanceParam->load();

    const OscSettings oscA = readOsc (osc1Params);
    const OscSettings oscB = readOsc (osc2Params);

    UnisonSettings unison;
    unison.voices      = (int) unisonVoicesParam->load();
    unison.detuneCents = unisonDetuneParam->load();
    unison.spread      = unisonSpreadParam->load();

    const juce::ADSR::Parameters filterEnv { fenvAttackParam->load(),
                                             fenvDecayParam->load(),
                                             fenvSustainParam->load(),
                                             fenvReleaseParam->load() };
    const float filterEnvAmount = fenvAmountParam->load();

    const int   lfoWave  = (int) lfoWaveParam->load();
    const float lfoRate  = lfoRateParam->load();
    const float lfoDepth = lfoDepthParam->load();

    // ...and push them into every voice
    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
        {
            voice->setOscillatorParameters (oscA, oscB);
            voice->setUnisonParameters (unison);
            voice->setEnvelopeParameters (env);
            voice->setFilterParameters (cutoff, resonance);
            voice->setFilterEnvelope (filterEnv, filterEnvAmount);
            voice->setLfo (lfoWave, lfoRate, lfoDepth);
        }
    }

    buffer.clear();
    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

    // Master gain, ramped across the block so turning the knob doesn't crackle
    const float newGain = gainParam->load();
    buffer.applyGainRamp (0, buffer.getNumSamples(), lastGain, newGain);
    lastGain = newGain;

    // Copy the finished audio into a ring buffer so the UI can draw it
    const int numSamples = buffer.getNumSamples();
    const float* l = buffer.getReadPointer (0);
    const float* r = buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : l;

    int pos = scopeWritePos.load (std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        scopeL[(size_t) pos] = l[i];
        scopeR[(size_t) pos] = r[i];
        pos = (pos + 1) & (scopeSize - 1);
    }
    scopeWritePos.store (pos, std::memory_order_release);

    outputLevel.store (juce::jmax (buffer.getMagnitude (0, numSamples), outputLevel.load() * 0.9f));
}

void NeonSynthAudioProcessor::getScopeData (float* left, float* right, int numSamples) const
{
    numSamples = juce::jmin (numSamples, scopeSize);
    const int end = scopeWritePos.load (std::memory_order_acquire);

    for (int i = 0; i < numSamples; ++i)
    {
        const int idx = (end - numSamples + i + scopeSize) & (scopeSize - 1);
        left[i]  = scopeL[(size_t) idx];
        right[i] = scopeR[(size_t) idx];
    }
}

juce::AudioProcessorEditor* NeonSynthAudioProcessor::createEditor()
{
    return new NeonSynthAudioProcessorEditor (*this);
}

// Saves all knob positions into the FL project
void NeonSynthAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void NeonSynthAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

// Required entry point: JUCE calls this to create your plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NeonSynthAudioProcessor();
}
