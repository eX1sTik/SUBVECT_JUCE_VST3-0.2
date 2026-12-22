#include "PluginEditor.h"

SubvectAudioProcessorEditor::SubvectAudioProcessorEditor (SubvectAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    setLookAndFeel (&lnf);

    const auto amber = juce::Colour (0xFFF59E0B);
    const auto cyan  = juce::Colour (0xFF22D3EE);

    // Preset selector
    for (int i = 0; i < 6; ++i)
        presetBox.addItem (processor.getProgramName (i), i + 1);
    presetBox.setSelectedId (processor.getCurrentProgram() + 1, juce::dontSendNotification);
    presetBox.onChange = [this] {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0) processor.setCurrentProgram (idx);
    };
    addAndMakeVisible (presetBox);

    modeBox.addItemList ({ "Synth (SYB)", "Blend", "Modern (Fusion)" }, 1);
    addAndMakeVisible (modeBox);
    modeAttach = std::make_unique<ComboAttach> (processor.apvts, "mode", modeBox);

    waveBox.addItemList ({ "Saw+Sine", "Saw", "Square", "Dual" }, 1);
    addAndMakeVisible (waveBox);
    waveAttach = std::make_unique<ComboAttach> (processor.apvts, "waveform", waveBox);

    subOctBox.addItemList ({ "-1 Oct", "-2 Oct" }, 1);
    addAndMakeVisible (subOctBox);
    subOctAttach = std::make_unique<ComboAttach> (processor.apvts, "subOctave", subOctBox);

    addAndMakeVisible (bypassBtn);
    bypassAttach = std::make_unique<ButtonAttach> (processor.apvts, "bypass", bypassBtn);

    // Primary row
    addKnob (cutoffKnob, cutoffLbl, "Cutoff / Tone", "cutoffTone", amber, cutoffA);
    addKnob (resKnob,    resLbl,    "Res / Punch",   "resonancePunch", amber, resA);
    addKnob (subKnob,    subLbl,    "Sub / Octave",  "subLevel", amber, subA);
    addKnob (sensKnob,   sensLbl,   "Sens / Decay",  "sensDecay", amber, sensA);
    addKnob (mixKnob,    mixLbl,    "Dry / Wet",     "mix", amber, mixA);
    addKnob (outKnob,    outLbl,    "Output",        "outputLevel", amber, outA);
    addKnob (blendKnob,  blendLbl,  "Synth<>Mod",    "modeBlend", cyan, blendA);

    // Synth Engine row
    addKnob (subCharKnob, subCharLbl, "Sub Sin->Sq", "subCharacter", amber, subCharA);
    addKnob (envAmtKnob,  envAmtLbl,  "Env Depth",   "envAmount", amber, envAmtA);
    addKnob (glideKnob,   glideLbl,   "Glide",       "glide", amber, glideA);
    addKnob (yinGateKnob, yinGateLbl, "YIN Gate",    "trackingTightness", amber, yinGateA);

    // Modern / EQ / Auto-Wah rows
    addKnob (autoWahKnob, autoWahLbl, "Auto-Wah",     "autoWah", cyan, autoWahA);
    addKnob (xoverKnob,   xoverLbl,   "Crossover Hz", "crossoverFreq", cyan, xoverA);
    addKnob (driveKnob,   driveLbl,   "Tanh Drive",   "drive", cyan, driveA);
    addKnob (compKnob,    compLbl,    "Comp Ratio",   "compRatio", cyan, compA);
    addKnob (chorusKnob,  chorusLbl,  "Chorus >200",  "chorusDepth", cyan, chorusA);

    addKnob (eqLowKnob,     eqLowLbl,     "EQ Low 78",  "eqLowDb", cyan, eqLowA);
    addKnob (eqMidKnob,     eqMidLbl,     "EQ Mid dB",  "eqMidDb", cyan, eqMidA);
    addKnob (eqMidFreqKnob, eqMidFreqLbl, "EQ Mid Hz",  "eqMidFreq", cyan, eqMidFreqA);
    addKnob (eqHighKnob,    eqHighLbl,    "EQ High 2.6k","eqHighDb", cyan, eqHighA);

    setSize (920, 620);
    startTimerHz (20);
}

SubvectAudioProcessorEditor::~SubvectAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SubvectAudioProcessorEditor::addKnob (juce::Slider& s, juce::Label& l, const juce::String& name,
                                           const juce::String& paramId, juce::Colour accent,
                                           std::unique_ptr<SliderAttach>& attach)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 58, 15);
    s.setColour (juce::Slider::rotarySliderFillColourId, accent);
    s.setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xFFD1D7E2));
    s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (s);

    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setFont (juce::FontOptions (11.5f, juce::Font::bold));
    l.setColour (juce::Label::textColourId, juce::Colour (0xFF9AA3B2));
    addAndMakeVisible (l);

    attach = std::make_unique<SliderAttach> (processor.apvts, paramId, s);
}

juce::String SubvectAudioProcessorEditor::freqToNote (float hz)
{
    if (hz < 28.0f || hz > 800.0f) return "--";
    static const char* notes[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
    const int midi = juce::roundToInt (69.0f + 12.0f * std::log2 (hz / 440.0f));
    const int idx = ((midi % 12) + 12) % 12;
    const int oct = (midi / 12) - 1;
    return juce::String (notes[idx]) + juce::String (oct);
}

void SubvectAudioProcessorEditor::timerCallback()
{
    repaint (24, 560, getWidth() - 48, 44);
}

void SubvectAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF0B0D10));

    // Main header bar
    g.setColour (juce::Colour (0xFF12151B));
    g.fillRoundedRectangle (16.0f, 14.0f, static_cast<float> (getWidth() - 32), 54.0f, 8.0f);
    g.setColour (juce::Colour (0xFF232833));
    g.drawRoundedRectangle (16.0f, 14.0f, static_cast<float> (getWidth() - 32), 54.0f, 8.0f, 1.0f);

    g.setColour (juce::Colour (0xFFF2F4F8));
    g.setFont (juce::FontOptions (20.0f, juce::Font::bold));
    g.drawText ("SUBVECT SYB-M2", 32, 22, 210, 24, juce::Justification::left);
    g.setColour (juce::Colour (0xFF7B8494));
    g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Hybrid Bass Synth · Neo-Soul · Fusion · R&B", 32, 44, 260, 16, juce::Justification::left);

    // Section panels
    auto drawPanel = [&g] (juce::Rectangle<float> r, const juce::String& title, juce::Colour titleCol) {
        g.setColour (juce::Colour (0xFF11141A));
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (juce::Colour (0xFF232833));
        g.drawRoundedRectangle (r, 8.0f, 1.0f);
        g.setColour (titleCol);
        g.setFont (juce::FontOptions (12.0f, juce::Font::bold));
        g.drawText (title, r.toNearestInt().reduced (14, 10), juce::Justification::topLeft);
    };

    drawPanel ({ 16.0f, 82.0f, 888.0f, 146.0f },  "MASTER STOMPBOX CONTROLS", juce::Colour (0xFFE5E9F0));
    drawPanel ({ 16.0f, 240.0f, 436.0f, 304.0f }, "SYNTH ENGINE  (YIN + POLYBLEP + 24dB VCF)", juce::Colour (0xFFF59E0B));
    drawPanel ({ 468.0f, 240.0f, 436.0f, 304.0f },"MODERN TONE · AUTO-WAH · 3-BAND BASS EQ", juce::Colour (0xFF22D3EE));

    // Bottom live telemetry strip
    g.setColour (juce::Colour (0xFF101319));
    g.fillRoundedRectangle (16.0f, 558.0f, 888.0f, 46.0f, 8.0f);
    g.setColour (juce::Colour (0xFF232833));
    g.drawRoundedRectangle (16.0f, 558.0f, 888.0f, 46.0f, 8.0f, 1.0f);

    const float f = processor.telemetryFreq.load (std::memory_order_relaxed);
    const float conf = processor.telemetryConfidence.load (std::memory_order_relaxed);
    const float inRms = juce::jlimit (0.0f, 1.0f, processor.telemetryInRms.load (std::memory_order_relaxed) * 2.5f);
    const float outRms = juce::jlimit (0.0f, 1.0f, processor.telemetryOutRms.load (std::memory_order_relaxed) * 2.5f);

    g.setColour (juce::Colour (0xFFF59E0B));
    g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("PITCH: " + freqToNote (f) + "  (" + juce::String (f, 1) + " Hz)",
                32, 571, 210, 20, juce::Justification::left);

    g.setColour (juce::Colour (0xFF9AA3B2));
    g.setFont (juce::FontOptions (11.5f));
    g.drawText ("YIN LOCK: " + juce::String (juce::roundToInt (conf * 100.0f)) + "%",
                250, 572, 130, 18, juce::Justification::left);

    g.drawText ("IN", 420, 572, 24, 18, juce::Justification::left);
    g.setColour (juce::Colour (0xFF1D222D));
    g.fillRoundedRectangle (446.0f, 577.0f, 180.0f, 8.0f, 3.0f);
    g.setColour (juce::Colour (0xFF22D3EE));
    g.fillRoundedRectangle (446.0f, 577.0f, 180.0f * inRms, 8.0f, 3.0f);

    g.setColour (juce::Colour (0xFF9AA3B2));
    g.drawText ("OUT", 648, 572, 32, 18, juce::Justification::left);
    g.setColour (juce::Colour (0xFF1D222D));
    g.fillRoundedRectangle (682.0f, 577.0f, 200.0f, 8.0f, 3.0f);
    g.setColour (juce::Colour (0xFFF59E0B));
    g.fillRoundedRectangle (682.0f, 577.0f, 200.0f * outRms, 8.0f, 3.0f);
}

void SubvectAudioProcessorEditor::resized()
{
    presetBox.setBounds (330, 26, 210, 30);
    modeBox.setBounds   (554, 26, 165, 30);
    bypassBtn.setBounds (736, 26, 95, 30);

    auto placeKnob = [] (juce::Slider& s, juce::Label& l, int x, int y, int w, int h) {
        l.setBounds (x, y, w, 16);
        s.setBounds (x, y + 16, w, h - 16);
    };

    // Master row (7 knobs across)
    juce::Slider* topK[] = { &cutoffKnob, &resKnob, &subKnob, &sensKnob, &mixKnob, &outKnob, &blendKnob };
    juce::Label*  topL[] = { &cutoffLbl,  &resLbl,  &subLbl,  &sensLbl,  &mixLbl,  &outLbl,  &blendLbl };
    for (int i = 0; i < 7; ++i)
        placeKnob (*topK[i], *topL[i], 34 + i * 124, 114, 110, 100);

    // Synth Engine panel (combos + 4 knobs)
    waveBox.setBounds   (36, 278, 184, 30);
    subOctBox.setBounds (236, 278, 184, 30);
    placeKnob (subCharKnob, subCharLbl, 46,  330, 160, 96);
    placeKnob (envAmtKnob,  envAmtLbl,  248, 330, 160, 96);
    placeKnob (glideKnob,   glideLbl,   46,  438, 160, 96);
    placeKnob (yinGateKnob, yinGateLbl, 248, 438, 160, 96);

    // Modern Tone / Auto-Wah / EQ panel (9 knobs in 5 + 4 grid)
    placeKnob (autoWahKnob, autoWahLbl, 482, 278, 76, 100);
    placeKnob (xoverKnob,   xoverLbl,   564, 278, 76, 100);
    placeKnob (driveKnob,   driveLbl,   646, 278, 76, 100);
    placeKnob (compKnob,    compLbl,    728, 278, 76, 100);
    placeKnob (chorusKnob,  chorusLbl,  810, 278, 76, 100);

    placeKnob (eqLowKnob,     eqLowLbl,     496, 408, 92, 106);
    placeKnob (eqMidKnob,     eqMidLbl,     596, 408, 92, 106);
    placeKnob (eqMidFreqKnob, eqMidFreqLbl, 696, 408, 92, 106);
    placeKnob (eqHighKnob,    eqHighLbl,    796, 408, 92, 106);
}
