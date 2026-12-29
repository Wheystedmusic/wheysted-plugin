#pragma once

#include "PluginProcessor.h"

// Placeholder gold/black editor: one rotary gain knob.
// Real UI replaces this once Kurt's design references land.
class WheystedPluginAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit WheystedPluginAudioProcessorEditor (WheystedPluginAudioProcessor&);
    ~WheystedPluginAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    WheystedPluginAudioProcessor& processor;

    juce::Slider gainKnob;
    juce::Label gainLabel;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> gainAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WheystedPluginAudioProcessorEditor)
};
