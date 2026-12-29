#include "PluginEditor.h"

namespace
{
    const juce::Colour gold      { 0xfff2c94c };
    const juce::Colour goldDim   { 0xffb8860b };
    const juce::Colour nearBlack { 0xff0a0a0a };
}

WheystedPluginAudioProcessorEditor::WheystedPluginAudioProcessorEditor (
    WheystedPluginAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    gainKnob.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    gainKnob.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 22);
    gainKnob.setColour (juce::Slider::rotarySliderFillColourId, gold);
    gainKnob.setColour (juce::Slider::rotarySliderOutlineColourId, goldDim);
    gainKnob.setColour (juce::Slider::thumbColourId, gold);
    gainKnob.setColour (juce::Slider::textBoxTextColourId, gold);
    gainKnob.setColour (juce::Slider::textBoxOutlineColourId, goldDim);
    gainKnob.setTextValueSuffix (" dB");
    addAndMakeVisible (gainKnob);

    gainLabel.setText ("GAIN", juce::dontSendNotification);
    gainLabel.setJustificationType (juce::Justification::centred);
    gainLabel.setColour (juce::Label::textColourId, gold);
    addAndMakeVisible (gainLabel);

    gainAttachment = std::make_unique<
        juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, "gain", gainKnob);

    setSize (420, 320);
}

void WheystedPluginAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (nearBlack);

    g.setColour (gold);
    g.setFont (juce::FontOptions (26.0f, juce::Font::bold));
    g.drawText ("WHEYSTED", getLocalBounds().removeFromTop (56),
                juce::Justification::centred);

    g.setColour (goldDim);
    g.drawRect (getLocalBounds().reduced (6), 1);
}

void WheystedPluginAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (24);
    area.removeFromTop (40); // title
    gainLabel.setBounds (area.removeFromTop (24));
    gainKnob.setBounds (area.withSizeKeepingCentre (180, 180));
}
