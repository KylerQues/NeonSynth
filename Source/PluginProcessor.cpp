#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DSP/SynthSound.h"
#include "DSP/SynthVoice.h"

NeonSynthAudioProcessor::NeonSynthAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
    synth.addSound (new SynthSound());

    for (int i = 0; i < numVoices; ++i)
        synth.addVoice (new SynthVoice());
}

void NeonSynthAudioProcessor::prepareToPlay (double sampleRate, int)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<SynthVoice*> (synth.getVoice (i)))
            voice->prepare (sampleRate);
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

    buffer.clear();
    synth.renderNextBlock (buffer, midi, 0, buffer.getNumSamples());
}

juce::AudioProcessorEditor* NeonSynthAudioProcessor::createEditor()
{
    return new NeonSynthAudioProcessorEditor (*this);
}

void NeonSynthAudioProcessor::getStateInformation (juce::MemoryBlock&) {}
void NeonSynthAudioProcessor::setStateInformation (const void*, int) {}

// Required entry point: JUCE calls this to create your plugin
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NeonSynthAudioProcessor();
}
