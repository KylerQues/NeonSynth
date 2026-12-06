#include "PluginEditor.h"

NeonSynthAudioProcessorEditor::NeonSynthAudioProcessorEditor (NeonSynthAudioProcessor& p)
    : AudioProcessorEditor (&p),
      view (p)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (view);

    setSize (1100, 760);
    startTimer (100);   // waits for the window to exist, then switches renderer once
}

NeonSynthAudioProcessorEditor::~NeonSynthAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void NeonSynthAudioProcessorEditor::resized()
{
    view.setBounds (getLocalBounds());
}

// JUCE 8 can draw plugin windows with Direct2D, which has known problems inside some hosts.
// Engine 0 is always JUCE's own software renderer, which is the safe choice.
void NeonSynthAudioProcessorEditor::forceSoftwareRenderer()
{
    if (auto* peer = getPeer())
    {
        if (peer->getCurrentRenderingEngine() != 0)
            peer->setCurrentRenderingEngine (0);

        rendererChecked = true;
    }
}

void NeonSynthAudioProcessorEditor::parentHierarchyChanged()
{
    forceSoftwareRenderer();
}

void NeonSynthAudioProcessorEditor::timerCallback()
{
    forceSoftwareRenderer();

    if (rendererChecked)
        stopTimer();
}
