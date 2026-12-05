#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DSP/SynthSound.h"
#include "DSP/SynthVoice.h"
#include "Parameters/ParameterIDs.h"
#include "Parameters/ParameterLayout.h"

NeonSynthAudioProcessor::NeonSynthAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createParameterLayout())
{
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

    // Push the current knob values into every voice's envelope
    const juce::ADSR::Parameters env { attackParam->load(),
                                       decayParam->load(),
                                       sustainParam->load(),
                                       releaseParam->load() };

    const float cutoff    = cutoffParam->load();
    const float resonance = resonanceParam->load();

    for (int i = 0; i < synth.getNumVoices(); ++i)
    {
        if (auto* voice = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
        {
            voice->setEnvelopeParameters (env);
            voice->setFilterParameters (cutoff, resonance);
        }
    }

    buffer.clear();
    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());

    // Master gain, ramped across the block so turning the knob doesn't crackle
    const float newGain = gainParam->load();
    buffer.applyGainRamp (0, buffer.getNumSamples(), lastGain, newGain);
    lastGain = newGain;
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
