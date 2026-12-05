#pragma once
#include <juce_audio_basics/juce_audio_basics.h>

// Tells JUCE's Synthesiser that our voices respond to every note on every channel.
struct SynthSound : public juce::SynthesiserSound
{
    bool appliesToNote (int) override    { return true; }
    bool appliesToChannel (int) override { return true; }
};
