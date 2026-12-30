#pragma once
#include "PluginProcessor.h"

// ROIDED UI v16 layout: gold/black, Tron-blue waveforms, no slider.
class RoidedAudioProcessorEditor final
    : public juce::AudioProcessorEditor,
      public juce::FileDragAndDropTarget,
      public juce::DragAndDropContainer,
      private juce::Timer
{
public:
    explicit RoidedAudioProcessorEditor (RoidedAudioProcessor&);
    ~RoidedAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;
    bool isInterestedInFileDrag (const juce::StringArray&) override { return true; }
    void mouseDown (const juce::MouseEvent&) override;
    void filesDropped (const juce::StringArray& files, int, int) override;

private:
    void timerCallback() override;
    void refreshLabels();
    void setParam (const char* id, float normalised);
    RoidedAudioProcessor& processor;

    juce::TextButton bpmButton, presetPrev, presetNext, presetName;
    juce::TextButton tabButtons[3], modeButtons[2];
    juce::TextButton slotButtons[5], lockButtons[5];
    juce::TextButton generateButton, undoButton, redoButton, rootButton, browseButton;
    juce::Slider pitchKnob, cmbKnob, stretchKnob; // Sub Mono is on/off only (Kurt) - no knob/level
    juce::Slider adsrKnobs[4];
    juce::TextButton pitchOn, cmbOn, subOn, stretchOn;
    juce::Label statusLabel;
    std::unique_ptr<juce::FileChooser> chooser;
    int lastGeneration = -1;
    juce::String lastStatus;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RoidedAudioProcessorEditor)
};
