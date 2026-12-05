#include "PluginEditor.h"
#include "Parameters/ParameterIDs.h"

namespace
{
    const juce::Colour neon (0xff00f0ff);
}

NeonSynthAudioProcessorEditor::NeonSynthAudioProcessorEditor (NeonSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    const juce::StringArray waves { "Saw", "Square", "Triangle", "Sine" };

    // Row 1: OSC A
    setupSectionLabel (oscATitle, "OSC A");
    setupSelector (oscAWave, "WAVE", ParamIDs::osc1Wave, waves);
    setupKnob (oscAOctave, "OCTAVE", ParamIDs::osc1Octave);
    setupKnob (oscAFine,   "FINE",   ParamIDs::osc1Fine);
    setupKnob (oscALevel,  "LEVEL",  ParamIDs::osc1Level);

    // Row 2: OSC B
    setupSectionLabel (oscBTitle, "OSC B");
    setupSelector (oscBWave, "WAVE", ParamIDs::osc2Wave, waves);
    setupKnob (oscBOctave, "OCTAVE", ParamIDs::osc2Octave);
    setupKnob (oscBFine,   "FINE",   ParamIDs::osc2Fine);
    setupKnob (oscBLevel,  "LEVEL",  ParamIDs::osc2Level);

    // Row 3: unison + filter
    setupSectionLabel (unisonTitle, "UNISON");
    setupKnob (unisonVoicesKnob, "VOICES", ParamIDs::unisonVoices);
    setupKnob (unisonDetuneKnob, "DETUNE", ParamIDs::unisonDetune);
    setupKnob (unisonSpreadKnob, "SPREAD", ParamIDs::unisonSpread);
    setupKnob (cutoffKnob,       "CUTOFF", ParamIDs::filterCutoff);
    setupKnob (resonanceKnob,    "RESO",   ParamIDs::filterResonance);

    // Row 4: amp envelope + gain
    setupSectionLabel (ampTitle, "AMP ENV");
    setupKnob (attackKnob,  "ATTACK",  ParamIDs::attack);
    setupKnob (decayKnob,   "DECAY",   ParamIDs::decay);
    setupKnob (sustainKnob, "SUSTAIN", ParamIDs::sustain);
    setupKnob (releaseKnob, "RELEASE", ParamIDs::release);
    setupKnob (gainKnob,    "GAIN",    ParamIDs::gain);

    // Row 5: filter envelope
    setupSectionLabel (filterEnvTitle, "FLT ENV");
    setupKnob (fenvAttackKnob,  "ATTACK",  ParamIDs::fenvAttack);
    setupKnob (fenvDecayKnob,   "DECAY",   ParamIDs::fenvDecay);
    setupKnob (fenvSustainKnob, "SUSTAIN", ParamIDs::fenvSustain);
    setupKnob (fenvReleaseKnob, "RELEASE", ParamIDs::fenvRelease);
    setupKnob (fenvAmountKnob,  "AMOUNT",  ParamIDs::fenvAmount);

    // Row 6: LFO
    setupSectionLabel (lfoTitle, "LFO");
    setupSelector (lfoWave, "WAVE", ParamIDs::lfoWave, waves);
    setupKnob (lfoRateKnob,  "RATE",  ParamIDs::lfoRate);
    setupKnob (lfoDepthKnob, "DEPTH", ParamIDs::lfoDepth);

    setSize (900, 880);
}

void NeonSynthAudioProcessorEditor::setupKnob (Knob& k, const juce::String& text, const char* paramID)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, neon);
    k.slider.setColour (juce::Slider::thumbColourId, neon);
    k.slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);

    k.label.setText (text, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setColour (juce::Label::textColourId, neon);

    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);

    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        audioProcessor.apvts, paramID, k.slider);
}

void NeonSynthAudioProcessorEditor::setupSelector (Selector& s, const juce::String& text,
                                                   const char* paramID, const juce::StringArray& items)
{
    // Items must be added BEFORE creating the attachment
    s.box.addItemList (items, 1);
    s.box.setColour (juce::ComboBox::backgroundColourId, juce::Colour (0xff0b1020));
    s.box.setColour (juce::ComboBox::textColourId, juce::Colours::white);
    s.box.setColour (juce::ComboBox::outlineColourId, neon);
    s.box.setColour (juce::ComboBox::arrowColourId, neon);

    s.label.setText (text, juce::dontSendNotification);
    s.label.setJustificationType (juce::Justification::centred);
    s.label.setColour (juce::Label::textColourId, neon);

    addAndMakeVisible (s.box);
    addAndMakeVisible (s.label);

    s.attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (
        audioProcessor.apvts, paramID, s.box);
}

void NeonSynthAudioProcessorEditor::setupSectionLabel (juce::Label& label, const juce::String& text)
{
    label.setText (text, juce::dontSendNotification);
    label.setJustificationType (juce::Justification::centred);
    label.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    label.setColour (juce::Label::textColourId, neon);
    addAndMakeVisible (label);
}

void NeonSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat();

    // Dark gradient background
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff05070f), 0.0f, 0.0f,
                                             juce::Colour (0xff140a2a), bounds.getWidth(), bounds.getHeight(),
                                             false));
    g.fillAll();

    // Neon title with a fake glow (draw it a few times, fading out)
    auto titleArea = getLocalBounds().removeFromTop (70);
    g.setFont (juce::FontOptions (40.0f, juce::Font::bold));
    for (int i = 6; i >= 1; --i)
    {
        g.setColour (neon.withAlpha (0.04f * (7 - i)));
        g.drawText ("NEONSYNTH", titleArea.expanded (i), juce::Justification::centred);
    }
    g.setColour (neon);
    g.drawText ("NEONSYNTH", titleArea, juce::Justification::centred);

    // Faint divider lines between the rows
    auto area = getLocalBounds().reduced (30).withTrimmedTop (70);
    const int rowH = area.getHeight() / numRows;
    g.setColour (neon.withAlpha (0.15f));
    for (int r = 1; r < numRows; ++r)
        g.drawHorizontalLine (area.getY() + rowH * r, 30.0f, (float) getWidth() - 30.0f);
}

void NeonSynthAudioProcessorEditor::layoutRow (juce::Rectangle<int> row, juce::Label& title,
                                               Selector* selector, std::initializer_list<Knob*> knobs)
{
    const int colWidth = row.getWidth() / 7;

    title.setBounds (row.removeFromLeft (colWidth));

    if (selector != nullptr)
    {
        auto slot = row.removeFromLeft (colWidth);
        selector->label.setBounds (slot.removeFromTop (24));
        selector->box.setBounds (slot.removeFromTop (60).withTrimmedTop (10).withHeight (28).reduced (8, 0));
    }

    for (auto* k : knobs)
    {
        auto col = row.removeFromLeft (colWidth);
        k->label.setBounds (col.removeFromTop (24));
        k->slider.setBounds (col);
    }
}

void NeonSynthAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (30).withTrimmedTop (70);
    const int rowH = area.getHeight() / numRows;

    layoutRow (area.removeFromTop (rowH), oscATitle, &oscAWave, { &oscAOctave, &oscAFine, &oscALevel });
    layoutRow (area.removeFromTop (rowH), oscBTitle, &oscBWave, { &oscBOctave, &oscBFine, &oscBLevel });

    layoutRow (area.removeFromTop (rowH), unisonTitle, nullptr,
               { &unisonVoicesKnob, &unisonDetuneKnob, &unisonSpreadKnob, &cutoffKnob, &resonanceKnob });

    layoutRow (area.removeFromTop (rowH), ampTitle, nullptr,
               { &attackKnob, &decayKnob, &sustainKnob, &releaseKnob, &gainKnob });

    layoutRow (area.removeFromTop (rowH), filterEnvTitle, nullptr,
               { &fenvAttackKnob, &fenvDecayKnob, &fenvSustainKnob, &fenvReleaseKnob, &fenvAmountKnob });

    layoutRow (area.removeFromTop (rowH), lfoTitle, &lfoWave, { &lfoRateKnob, &lfoDepthKnob });
}
