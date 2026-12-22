#pragma once
#include <cmath>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class SubvectLookAndFeel : public juce::LookAndFeel_V4
{
public:
    void drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider& slider) override
    {
        const float radius = static_cast<float> (juce::jmin (width, height)) * 0.44f;
        const float cx = static_cast<float> (x) + static_cast<float> (width) * 0.5f;
        const float cy = static_cast<float> (y) + static_cast<float> (height) * 0.5f;
        const float angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);
        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);

        // Background track arc
        juce::Path track;
        track.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour (juce::Colour (0xFF232833));
        g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active value arc
        if (sliderPos > 0.005f)
        {
            juce::Path valueArc;
            valueArc.addCentredArc (cx, cy, radius, radius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour (accent);
            g.strokePath (valueArc, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Machined aluminum cap
        const float capR = radius * 0.72f;
        juce::ColourGradient grad (juce::Colour (0xFF2C3340), cx - capR * 0.3f, cy - capR * 0.3f,
                                   juce::Colour (0xFF101319), cx + capR * 0.6f, cy + capR * 0.6f, true);
        g.setGradientFill (grad);
        g.fillEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);
        g.setColour (juce::Colour (0xFF353D4D));
        g.drawEllipse (cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 1.2f);

        // Indicator notch
        juce::Path pointer;
        pointer.startNewSubPath (cx + std::sin (angle) * capR * 0.32f, cy - std::cos (angle) * capR * 0.32f);
        pointer.lineTo (cx + std::sin (angle) * (capR - 2.5f), cy - std::cos (angle) * (capR - 2.5f));
        g.setColour (accent);
        g.strokePath (pointer, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
};

class SubvectAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit SubvectAudioProcessorEditor (SubvectAudioProcessor&);
    ~SubvectAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttach  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void addKnob (juce::Slider& s, juce::Label& l, const juce::String& name,
                  const juce::String& paramId, juce::Colour accent,
                  std::unique_ptr<SliderAttach>& attach);
    static juce::String freqToNote (float hz);

    SubvectAudioProcessor& processor;
    SubvectLookAndFeel lnf;

    juce::ComboBox presetBox, modeBox, waveBox, subOctBox;
    juce::ToggleButton bypassBtn { "Bypass" };

    // Primary 6 + Blend
    juce::Slider cutoffKnob, resKnob, subKnob, sensKnob, mixKnob, outKnob, blendKnob;
    juce::Label  cutoffLbl,  resLbl,  subLbl,  sensLbl,  mixLbl,  outLbl,  blendLbl;

    // Synth Engine controls
    juce::Slider subCharKnob, envAmtKnob, glideKnob, yinGateKnob;
    juce::Label  subCharLbl,  envAmtLbl,  glideLbl,  yinGateLbl;

    // Modern / Auto-Wah / EQ controls
    juce::Slider autoWahKnob, xoverKnob, driveKnob, compKnob, chorusKnob;
    juce::Label  autoWahLbl,  xoverLbl,  driveLbl,  compLbl,  chorusLbl;
    juce::Slider eqLowKnob, eqMidKnob, eqMidFreqKnob, eqHighKnob;
    juce::Label  eqLowLbl,  eqMidLbl,  eqMidFreqLbl,  eqHighLbl;

    std::unique_ptr<ComboAttach> modeAttach, waveAttach, subOctAttach;
    std::unique_ptr<ButtonAttach> bypassAttach;
    std::unique_ptr<SliderAttach> cutoffA, resA, subA, sensA, mixA, outA, blendA;
    std::unique_ptr<SliderAttach> subCharA, envAmtA, glideA, yinGateA;
    std::unique_ptr<SliderAttach> autoWahA, xoverA, driveA, compA, chorusA;
    std::unique_ptr<SliderAttach> eqLowA, eqMidA, eqMidFreqA, eqHighA;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SubvectAudioProcessorEditor)
};
