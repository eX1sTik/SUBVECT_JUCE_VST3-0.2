#pragma once
#include <cmath>
#include <algorithm>
#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/YinPitchTracker.h"
#include "DSP/PolyBlepOscillator.h"
#include "DSP/MoogLadderFilter.h"
#include "DSP/ModernBassChain.h"

class SubvectAudioProcessor : public juce::AudioProcessor
{
public:
    SubvectAudioProcessor();
    ~SubvectAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 6; }
    int getCurrentProgram() override { return currentPresetIndex; }
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void applyFactoryPreset (int index);

    juce::AudioProcessorValueTreeState apvts;

    // Live telemetry for custom GUI meters & tuner
    std::atomic<float> telemetryFreq { 0.0f };
    std::atomic<float> telemetryConfidence { 0.0f };
    std::atomic<float> telemetryInRms { 0.0f };
    std::atomic<float> telemetryOutRms { 0.0f };

private:
    using IIRFilter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;

    subvect::YinPitchTracker pitchTracker;
    subvect::PolyBlepOscillator synthOsc;
    subvect::MoogLadderFilter ladderFilter;
    subvect::ModernBassChain modernChain;

    IIRFilter eqLow, eqMid, eqHigh;
    double currentSampleRate = 44100.0;
    float lastLowDb = -999.0f, lastMidDb = -999.0f, lastMidFreq = -999.0f, lastHighDb = -999.0f;
    int currentPresetIndex = 0;

    juce::AudioBuffer<float> synthBuffer;
    juce::AudioBuffer<float> modernBuffer;
    juce::AudioBuffer<float> dryBuffer;
    std::vector<float> subTrack;

    void updateEq (float lowDb, float midDb, float midFreq, float highDb);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SubvectAudioProcessor)
};
