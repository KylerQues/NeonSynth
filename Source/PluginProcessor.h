#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>

// Cached pointers to one oscillator's parameter values (safe to read on the audio thread)
struct OscParamPointers
{
    std::atomic<float>* wave   = nullptr;
    std::atomic<float>* octave = nullptr;
    std::atomic<float>* fine   = nullptr;
    std::atomic<float>* level  = nullptr;
};

class NeonSynthAudioProcessor : public juce::AudioProcessor
{
public:
    NeonSynthAudioProcessor();
    ~NeonSynthAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Latest output audio, for the oscilloscope / spectrum / stereo displays (UI thread reads this)
    static constexpr int scopeSize = 2048;   // must be a power of two
    void getScopeData (float* left, float* right, int numSamples) const;
    float getOutputLevel() const { return outputLevel.load(); }

    // All knobs live here. The editor and (later) the AI both talk to this.
    juce::AudioProcessorValueTreeState apvts;

private:
    static constexpr int numVoices = 8;
    juce::Synthesiser synth;

    OscParamPointers osc1Params, osc2Params;

    std::atomic<float>* unisonVoicesParam = nullptr;
    std::atomic<float>* unisonDetuneParam = nullptr;
    std::atomic<float>* unisonSpreadParam = nullptr;

    std::atomic<float>* fenvAttackParam  = nullptr;
    std::atomic<float>* fenvDecayParam   = nullptr;
    std::atomic<float>* fenvSustainParam = nullptr;
    std::atomic<float>* fenvReleaseParam = nullptr;
    std::atomic<float>* fenvAmountParam  = nullptr;

    std::atomic<float>* lfoWaveParam  = nullptr;
    std::atomic<float>* lfoRateParam  = nullptr;
    std::atomic<float>* lfoDepthParam = nullptr;

    std::atomic<float>* cutoffParam    = nullptr;
    std::atomic<float>* resonanceParam = nullptr;
    std::atomic<float>* attackParam  = nullptr;
    std::atomic<float>* decayParam   = nullptr;
    std::atomic<float>* sustainParam = nullptr;
    std::atomic<float>* releaseParam = nullptr;
    std::atomic<float>* gainParam    = nullptr;

    float lastGain = 0.7f;

    std::array<float, scopeSize> scopeL {}, scopeR {};
    std::atomic<int> scopeWritePos { 0 };
    std::atomic<float> outputLevel { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (NeonSynthAudioProcessor)
};
