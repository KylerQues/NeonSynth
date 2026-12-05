#include "PluginProcessor.h"
#include "PluginEditor.h"

NeonSynthAudioProcessor::NeonSynthAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true))
{
}

void NeonSynthAudioProcessor::prepareToPlay (double, int) {}
void NeonSynthAudioProcessor::releaseResources() {}

bool NeonSynthAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void NeonSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                            juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    // Step 1: no sound yet. Just clear the buffer and ignore MIDI.
    // Step 2 replaces this with a real synth engine.
    juce::ignoreUnused (midi);
    buffer.clear();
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
