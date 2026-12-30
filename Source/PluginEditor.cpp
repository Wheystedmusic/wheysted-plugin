#include "PluginEditor.h"
#include <cmath>

namespace
{
const juce::Colour kGold  { 0xffeda33d };
const juce::Colour kGold2 { 0xffffb84d };
const juce::Colour kBlack { 0xff070707 };
const juce::Colour kPanel { 0xff111111 };
const juce::Colour kCream { 0xfff5e6c8 };
const juce::Colour kBlue  { 0xff35c4ff };
const juce::Colour kDim   { 0xff6b6b6b };

void styleButton (juce::TextButton& b, bool on)
{
    b.setColour (juce::TextButton::buttonColourId, on ? kGold : kPanel);
    b.setColour (juce::TextButton::buttonOnColourId, kGold);
    b.setColour (juce::TextButton::textColourOffId, on ? kBlack : kCream);
    b.setColour (juce::TextButton::textColourOnId, kBlack);
}
void drawWaveform (juce::Graphics& g, juce::Rectangle<int> area,
                   const juce::AudioBuffer<float>& buf, juce::Colour col,
                   float adsrAttackFrac = 0.0f)
{
    g.setColour (kPanel); g.fillRect (area);
    g.setColour (kGold.withAlpha (0.55f)); g.drawRect (area, 1);
    if (buf.getNumSamples() == 0)
    { g.setColour (kDim); g.setFont (juce::FontOptions (13.0f));
      g.drawText ("DROP BASS HERE", area, juce::Justification::centred); return; }
    g.setColour (col);
    int n = buf.getNumSamples();
    float midY = (float) area.getCentreY();
    float halfH = area.getHeight() * 0.46f;
    for (int x = 0; x < area.getWidth(); ++x)
    { int s0 = (int) ((double) x / area.getWidth() * n);
      int s1 = juce::jmax (s0+1, (int) ((double) (x+1) / area.getWidth() * n));
      float mn = 1.0f, mx = -1.0f;
      for (int i = s0; i < juce::jmin (s1, n); i += juce::jmax (1, (s1-s0)/16))
      { float v = buf.getSample (0, i); mn = juce::jmin (mn, v); mx = juce::jmax (mx, v); }
      // real-time ADSR shape: attack shaves the front of the waveform
      float shape = 1.0f;
      float frac = (float) x / (float) juce::jmax (1, area.getWidth());
      if (adsrAttackFrac > 0.001f && frac < adsrAttackFrac)
          shape = frac / adsrAttackFrac;
      float y0 = midY - mx * halfH * shape;
      float y1 = midY - mn * halfH * shape;
      g.drawVerticalLine (area.getX() + x, juce::jmin (y0, y1), juce::jmax (y0, y1) + 1.0f); }
}
} // namespace

RoidedAudioProcessorEditor::RoidedAudioProcessorEditor (RoidedAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    auto addBtn = [this] (juce::TextButton& b, const juce::String& text,
                          std::function<void()> fn)
    { b.setButtonText (text); b.onClick = std::move (fn);
      styleButton (b, false); addAndMakeVisible (b); };

    addBtn (bpmButton, "BPM 150 - DAW SYNC", [this] {
        bool sync = processor.apvts.getRawParameterValue ("bpmSync")->load() > 0.5f;
        setParam ("bpmSync", sync ? 0.0f : 1.0f); refreshLabels(); });
    bpmButton.onClick = [this] {
        bool sync = processor.apvts.getRawParameterValue ("bpmSync")->load() > 0.5f;
        if (sync && processor.getHostBpm() > 20) { setParam ("bpmSync", 0.0f); }
        else if (! sync) { // cycle manual BPM 140/150/160/174 then back to sync
            float bpm = processor.apvts.getRawParameterValue ("bpm")->load();
            float next = bpm < 145 ? 150.0f : bpm < 155 ? 160.0f : bpm < 167 ? 174.0f : 140.0f;
            if (auto* par = processor.apvts.getParameter ("bpm"))
                par->setValueNotifyingHost ((next - 60.0f) / 160.0f);
        } else setParam ("bpmSync", 0.0f);
        refreshLabels(); };
    addBtn (browseButton, "ORIGINAL - click / drop audio", [this] {
        chooser = std::make_unique<juce::FileChooser> ("Load bass",
            juce::File{}, "*.wav;*.aif;*.aiff;*.mp3;*.flac");
        chooser->launchAsync (juce::FileBrowserComponent::openMode
                              | juce::FileBrowserComponent::canSelectFiles,
            [this] (const juce::FileChooser& fc)
            { auto f = fc.getResult();
              if (f.existsAsFile()) processor.loadOriginalFile (f);
              refreshLabels(); repaint(); }); });
    addBtn (rootButton, "ROOT C3", [this] {
        int root = (int) processor.apvts.getRawParameterValue ("rootNote")->load();
        root = root >= 72 ? 48 : root + 1;
        if (auto* par = processor.apvts.getParameter ("rootNote"))
            par->setValueNotifyingHost ((float) (root - 24) / 60.0f);
        refreshLabels(); });
    addBtn (presetPrev, "<", [this] {
        processor.applyPreset ((processor.getPresetIndex() + 8) % 9); refreshLabels(); repaint(); });
    addBtn (presetNext, ">", [this] {
        processor.applyPreset ((processor.getPresetIndex() + 1) % 9); refreshLabels(); repaint(); });
    addBtn (presetName, "PRESET  GUN CHOP HEAVY", [this] {
        processor.applyPreset ((processor.getPresetIndex() + 1) % 9); refreshLabels(); repaint(); });

    const char* tabs[3] = { "TEAROUT", "DUBSTEP", "RIDDIM" };
    for (int i = 0; i < 3; ++i)
        addBtn (tabButtons[i], tabs[i], [this, i] {
            setParam ("style", (float) i / 2.0f);
            if (processor.hasOriginal()) processor.generate (false);
            refreshLabels(); repaint(); });
    addBtn (modeButtons[0], "1-SHOT", [this] {
        setParam ("mode", 0.0f);
        if (processor.hasOriginal()) processor.generate (false);
        refreshLabels(); repaint(); });
    addBtn (modeButtons[1], "LOOP 2-BAR", [this] {
        setParam ("mode", 1.0f);
        if (processor.hasOriginal()) processor.generate (false);
        refreshLabels(); repaint(); });

    for (int i = 0; i < 5; ++i)
    { addBtn (slotButtons[i], "BASS " + juce::String (i+1), [this, i] {
          processor.selectSlot (i, true); refreshLabels(); repaint(); });
      addBtn (lockButtons[i], "LOCK", [this, i] {
          processor.toggleLock (i); refreshLabels(); repaint(); }); }

    auto setupKnob = [this] (juce::Slider& s, const char* id, double lo, double hi)
    { s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
      s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 84, 18);
      s.setRange (lo, hi);
      s.setValue (processor.apvts.getRawParameterValue (id)->load(),
                  juce::dontSendNotification);
      s.setColour (juce::Slider::rotarySliderFillColourId, kGold);
      s.setColour (juce::Slider::rotarySliderOutlineColourId, kDim);
      s.setColour (juce::Slider::thumbColourId, kGold2);
      s.setColour (juce::Slider::textBoxTextColourId, kCream);
      s.setColour (juce::Slider::textBoxOutlineColourId, kDim);
      s.onValueChange = [this, &s, id] {
          if (auto* par = processor.apvts.getParameter (id))
              par->setValueNotifyingHost (par->convertTo0to1 ((float) s.getValue()));
          processor.refreshProcessed(); repaint(); };
      addAndMakeVisible (s); };
    setupKnob (pitchKnob, "pitchHz", -500, 500);
    setupKnob (cmbKnob, "cmbFreq", 40, 4000);
    setupKnob (stretchKnob, "stretch", 25, 200);
    const char* adsrIds[4] = { "attack", "decay", "sustain", "release" };
    const double adsrHi[4] = { 500, 2000, 100, 2000 };
    for (int i = 0; i < 4; ++i) setupKnob (adsrKnobs[i], adsrIds[i], i==2?0:1, adsrHi[i]);

    auto onBtn = [this, &addBtn] (juce::TextButton& b, const char* label, const char* id)
    { addBtn (b, label, [this, id] {
          bool on = processor.apvts.getRawParameterValue (id)->load() > 0.5f;
          setParam (id, on ? 0.0f : 1.0f);
          processor.refreshProcessed(); refreshLabels(); repaint(); }); };
    onBtn (pitchOn, "PITCH", "pitchOn");
    onBtn (cmbOn, "CMB FILTER", "cmbOn");
    onBtn (subOn, "SUB MONO <150Hz", "subMonoOn");
    onBtn (stretchOn, "STRETCH", "stretchOn");

    addBtn (undoButton, "UNDO", [this] { processor.undo(); refreshLabels(); repaint(); });
    addBtn (redoButton, "REDO", [this] { processor.redo(); refreshLabels(); repaint(); });
    addBtn (generateButton, "GENERATE NEW", [this] {
        processor.generate (true);
        if (processor.hasSlot (0)) processor.selectSlot (0, true); // autoplay Bass 1 (Kurt)
        refreshLabels(); repaint(); });

    statusLabel.setColour (juce::Label::textColourId, kCream);
    statusLabel.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (statusLabel);

    setSize (1280, 800);
    refreshLabels();
    startTimerHz (10);
}

void RoidedAudioProcessorEditor::setParam (const char* id, float normalised)
{ if (auto* par = processor.apvts.getParameter (id))
      par->setValueNotifyingHost (normalised); }

void RoidedAudioProcessorEditor::filesDropped (const juce::StringArray& files, int, int)
{ if (! files.isEmpty()) processor.loadOriginalFile (juce::File (files[0]));
  refreshLabels(); repaint(); }

void RoidedAudioProcessorEditor::timerCallback()
{
    int gen = processor.generationCounter.load();
    if (gen != lastGeneration || processor.statusText != lastStatus)
    { lastGeneration = gen; lastStatus = processor.statusText;
      refreshLabels(); repaint(); }
}

void RoidedAudioProcessorEditor::refreshLabels()
{
    bool sync = processor.apvts.getRawParameterValue ("bpmSync")->load() > 0.5f;
    bpmButton.setButtonText ("BPM " + juce::String ((int) std::round (processor.effectiveBpm()))
                             + (sync ? " - DAW SYNC" : " - MANUAL"));
    styleButton (bpmButton, sync);
    int root = (int) processor.apvts.getRawParameterValue ("rootNote")->load();
    rootButton.setButtonText ("ROOT " + juce::MidiMessage::getMidiNoteName (root, true, true, 3)
                              + "  (MIDI trigger)");
    presetName.setButtonText ("PRESET  " + RoidedAudioProcessor::presetNames()
                                                    [processor.getPresetIndex()]);
    int style = (int) processor.apvts.getRawParameterValue ("style")->load();
    for (int i = 0; i < 3; ++i) styleButton (tabButtons[i], i == style);
    int mode = (int) processor.apvts.getRawParameterValue ("mode")->load();
    for (int i = 0; i < 2; ++i) styleButton (modeButtons[i], i == mode);
    const char* grad[5] = { "SAFE", "", "", "", "FURTHEST" };
    for (int i = 0; i < 5; ++i)
    { slotButtons[i].setButtonText ("BASS " + juce::String (i+1)
          + (grad[i][0] ? " - " + juce::String (grad[i]) : ""));
      styleButton (slotButtons[i], i == processor.getSelected());
      lockButtons[i].setButtonText (processor.isLocked (i) ? "LOCKED" : "LOCK");
      styleButton (lockButtons[i], processor.isLocked (i)); }
    auto fxState = [this] (juce::TextButton& b, const char* id)
    { styleButton (b, processor.apvts.getRawParameterValue (id)->load() > 0.5f); };
    fxState (pitchOn, "pitchOn"); fxState (cmbOn, "cmbOn");
    fxState (subOn, "subMonoOn"); fxState (stretchOn, "stretchOn");
    subOn.setButtonText (processor.apvts.getRawParameterValue ("subMonoOn")->load() > 0.5f
                             ? "SUB MONO <150Hz\nON" : "SUB MONO <150Hz\nOFF");
    styleButton (generateButton, true);
    undoButton.setEnabled (processor.canUndo());
    redoButton.setEnabled (processor.canRedo());
    statusLabel.setText (processor.statusText, juce::dontSendNotification);
}

void RoidedAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (kBlack);
    g.setColour (kGold); g.drawRect (getLocalBounds().reduced (4), 2);
    g.setFont (juce::FontOptions (34.0f, juce::Font::bold));
    g.drawText ("ROIDED", 28, 14, 260, 42, juce::Justification::centredLeft);
    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.setColour (kGold2);
    g.drawText ("WHEYSTED", 30, 56, 260, 20, juce::Justification::centredLeft);
    g.setColour (kDim); g.setFont (juce::FontOptions (12.0f));
    g.drawText ("v0.9", getWidth()-60, getHeight()-24, 48, 16, juce::Justification::centredRight);

    // original waveform (left column)
    drawWaveform (g, { 28, 150, 300, 150 }, processor.getOriginal(), kBlue);
    // big generated waveform (real-time: effects + ADSR attack shape)
    float attackMs = processor.apvts.getRawParameterValue ("attack")->load();
    double durSec = processor.getProcessed().getNumSamples()
                    / juce::jmax (1.0, processor.getSampleRateHz());
    float atkFrac = durSec > 0 ? (float) juce::jlimit (0.0, 0.9,
                        (attackMs/1000.0) / durSec) : 0.0f;
    g.setColour (kCream); g.setFont (juce::FontOptions (14.0f, juce::Font::bold));
    g.drawText ("BASS " + juce::String (processor.getSelected()+1)
                + " - NEW GENERATED WAVEFORM  (drag out to DAW)",
                360, 176, 620, 20, juce::Justification::centredLeft);
    drawWaveform (g, { 360, 200, 892, 210 }, processor.getProcessed(), kBlue, atkFrac);
    // slot waveforms
    for (int i = 0; i < 5; ++i)
    { auto area = juce::Rectangle<int> (360 + i*182, 452, 172, 86);
      drawWaveform (g, area, processor.getSlot (i),
                    i == processor.getSelected() ? kBlue : kBlue.withAlpha (0.4f)); }
    // panel labels
    g.setColour (kGold); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("EFFECTS  (click label = on/off)", 28, 566, 300, 18, juce::Justification::centred);
    g.drawText ("ADSR", 760, 566, 300, 18, juce::Justification::centred);
    g.setColour (kCream); g.setFont (juce::FontOptions (11.0f));
    const char* adsr[4] = { "ATTACK", "DECAY", "SUSTAIN", "RELEASE" };
    for (int i = 0; i < 4; ++i)
        g.drawText (adsr[i], 700 + i*92, 700, 92, 14, juce::Justification::centred);
}

void RoidedAudioProcessorEditor::resized()
{
    bpmButton.setBounds (28, 84, 300, 30);
    browseButton.setBounds (28, 118, 300, 28);
    rootButton.setBounds (28, 306, 300, 30);
    presetPrev.setBounds (360, 28, 44, 34);
    presetName.setBounds (408, 28, 500, 34);
    presetNext.setBounds (912, 28, 44, 34);
    for (int i = 0; i < 3; ++i) tabButtons[i].setBounds (360 + i*190, 84, 182, 40);
    modeButtons[0].setBounds (960, 84, 140, 40);
    modeButtons[1].setBounds (1108, 84, 144, 40);
    for (int i = 0; i < 5; ++i)
    { slotButtons[i].setBounds (360 + i*182, 420, 122, 28);
      lockButtons[i].setBounds (486 + i*182, 420, 46, 28); }
    // effects knobs bottom-left/center
    pitchKnob.setBounds (28, 590, 110, 110);
    cmbKnob.setBounds (150, 590, 110, 110);
    stretchKnob.setBounds (394, 590, 110, 110);
    pitchOn.setBounds (28, 706, 110, 26);
    cmbOn.setBounds (150, 706, 110, 26);
    subOn.setBounds (272, 590, 110, 142); // on/off only, occupies knob slot
    stretchOn.setBounds (394, 706, 110, 26);
    for (int i = 0; i < 4; ++i) adsrKnobs[i].setBounds (700 + i*92, 590, 92, 110);
    undoButton.setBounds (1080, 590, 80, 34);
    redoButton.setBounds (1080, 632, 80, 34);
    generateButton.setBounds (1080, 676, 172, 56);
    statusLabel.setBounds (28, 756, 900, 22);
}

void RoidedAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    // drag big waveform out to DAW as normalized WAV
    if (juce::Rectangle<int> (360, 200, 892, 210).contains (e.getPosition())
        && processor.hasSlot (processor.getSelected()))
    { auto file = processor.renderDragOutFile();
      if (file.existsAsFile())
          juce::DragAndDropContainer::performExternalDragDropOfFiles (
              { file.getFullPathName() }, false, this); }
}
