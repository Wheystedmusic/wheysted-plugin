#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <array>
#include <vector>

// ROIDED v0.9 - hybrid bass resampling instrument.
// Port of prototype_v0.9: gradient var1 safest -> var5 furthest,
// one-shot / 2-bar loop, tearout/dubstep/riddim, clean v0.2 chain,
// character pitch/env-pitch/formant/FM/distortion/osc/stretch-warp.
// No comb in generation (CMB = user effect), no slider, no sustains.
class RoidedAudioProcessor final : public juce::AudioProcessor
{
public:
    RoidedAudioProcessor();
    ~RoidedAudioProcessor() override = default;
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    bool loadOriginalFile (const juce::File& file);
    void generate (bool reroll);
    void selectSlot (int idx, bool preview);
    void previewSelected();
    void toggleLock (int idx) { const juce::ScopedLock sl (stateLock); if (juce::isPositiveAndBelow (idx, 5)) locks[(size_t) idx] = ! locks[(size_t) idx]; }
    bool isLocked (int idx) const { return juce::isPositiveAndBelow (idx, 5) && locks[(size_t) idx]; }
    void undo(); void redo();
    bool canUndo() const { return ! undoStack.empty(); }
    bool canRedo() const { return ! redoStack.empty(); }
    juce::File renderDragOutFile();
    void applyPreset (int presetIndex);
    int getPresetIndex() const { return presetIndex; }
    static juce::StringArray presetNames();
    void refreshProcessed();

    const juce::AudioBuffer<float>& getOriginal() const { return original; }
    const juce::AudioBuffer<float>& getSlot (int i) const { return slots[(size_t) juce::jlimit (0, 4, i)]; }
    const juce::AudioBuffer<float>& getProcessed() const { return processedSelected; }
    bool hasOriginal() const { return original.getNumSamples() > 0; }
    bool hasSlot (int i) const { return getSlot (i).getNumSamples() > 0; }
    int getSelected() const { return selected; }
    double getSampleRateHz() const { return currentSampleRate; }
    double getHostBpm() const { return hostBpm.load(); }
    double effectiveBpm() const;
    juce::String statusText;
    juce::AudioProcessorValueTreeState apvts;
    std::atomic<int> generationCounter { 0 };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    struct Snapshot {
        std::array<juce::AudioBuffer<float>, 5> slots;
        std::array<bool, 5> locks {};
        int selected = 0; int seed = 1; int presetIndex = 0;
    };
    Snapshot takeSnapshot() const;
    void restoreSnapshot (const Snapshot& s);
    void pushUndo();
    juce::AudioBuffer<float> segmentHit (double seconds) const;
    double detectF0 (const juce::AudioBuffer<float>& hit) const;
    juce::AudioBuffer<float> variationHit (const juce::AudioBuffer<float>& hitSrc,
                                           int style, int varIdx, int hitVariant,
                                           double f0, juce::Random& rng) const;
    juce::AudioBuffer<float> flowLoop (const std::array<juce::AudioBuffer<float>, 4>& bank,
                                       int style, int varIdx, double f0) const;
    juce::AudioBuffer<float> original;
    std::array<juce::AudioBuffer<float>, 5> slots;
    std::array<bool, 5> locks {};
    juce::AudioBuffer<float> processedSelected;
    int selected = 0; int seed = 1; int presetIndex = 0;
    double currentSampleRate = 44100.0; std::atomic<double> hostBpm { 0.0 };
    juce::SpinLock playLock; // guards processedSelected swap only; audio try-locks it
    std::atomic<bool> previewPending { false };
    float limGain = 1.0f; // audio thread only
    juce::AudioFormatManager formatManager;
    mutable juce::CriticalSection stateLock;
    std::vector<Snapshot> undoStack, redoStack;
    struct Voice {
        bool active = false; bool preview = false;
        int note = 60; double pos = 0.0; double rate = 1.0; float velocity = 1.0f;
        float env = 0.0f; int stage = 0; bool released = false;
    };
    std::array<Voice, 16> voices;
    void startVoice (int note, float velocity, bool preview); // audio thread only
    void handleMidi (const juce::MidiMessage& m); // audio thread only
    void renderVoices (juce::AudioBuffer<float>& buffer, int start, int num);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (RoidedAudioProcessor)
};
