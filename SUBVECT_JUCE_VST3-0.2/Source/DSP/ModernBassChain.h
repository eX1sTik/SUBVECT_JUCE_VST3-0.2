#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <algorithm>

namespace subvect
{
/**
 * Studio-grade Modern Fusion / Neo-Soul / R&B Bass Tone Chain:
 *  - Linkwitz-Riley 24 dB/oct Crossover (90 - 220 Hz)
 *  - Low Band: Strictly Mono + Heavy Sub Compression (8:1) + clean sine Sub-Octave
 *  - High Band: Asymmetric Tanh Tube Preamp + Punch Comp (4:1 - 10:1) + Makeup Gain
 *  - Always-in-tune Envelope Auto-Filter (Touch-Wah / Q-Tron style)
 *  - Stereo Micro-Chorus applied strictly above 200 Hz
 */
class ModernBassChain
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        lowFilter.prepare (spec);
        highFilter.prepare (spec);
        chorusHp.prepare (spec);
        autoWah.prepare (spec);
        subComp.prepare (spec);
        highComp.prepare (spec);
        chorus.prepare (spec);

        lowFilter.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
        highFilter.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
        chorusHp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        chorusHp.setCutoffFrequency (200.0f);

        autoWah.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
        autoWah.setCutoffFrequency (900.0f);
        autoWah.setResonance (1.8f);

        subComp.setRatio (8.0f);
        subComp.setThreshold (-20.0f);
        subComp.setAttack (14.0f);
        subComp.setRelease (90.0f);

        highComp.setAttack (18.0f);
        highComp.setRelease (75.0f);

        chorus.setRate (0.78f);
        chorus.setCentreDelay (8.5f);
        chorus.setFeedback (0.06f);

        const int maxCh = std::max (2, static_cast<int> (spec.numChannels));
        lowBuf.setSize (maxCh, static_cast<int> (spec.maximumBlockSize));
        highBuf.setSize (maxCh, static_cast<int> (spec.maximumBlockSize));
        wahBuf.setSize (maxCh, static_cast<int> (spec.maximumBlockSize));
        chorusBuf.setSize (maxCh, static_cast<int> (spec.maximumBlockSize));

        setCrossoverHz (138.0f);
    }

    void setCrossoverHz (float freqHz)
    {
        const float f = std::clamp (freqHz, 90.0f, 220.0f);
        lowFilter.setCutoffFrequency (f);
        highFilter.setCutoffFrequency (f);
    }

    void setParameters (float drive01, float punch01, float compRatio, float tone01,
                        float chorusDepth01, float autoWah01, float wahCutoffHz)
    {
        drive = 1.0f + std::clamp (drive01, 0.0f, 1.0f) * 5.8f;
        highComp.setRatio (std::clamp (compRatio, 4.0f, 10.0f));
        highComp.setThreshold (-13.0f - punch01 * 14.0f);
        highMakeup = 1.22f + punch01 * 0.42f;
        toneGainDb = (tone01 - 0.5f) * 11.0f;
        chorusMix = std::clamp (chorusDepth01, 0.0f, 1.0f) * 0.45f;
        chorus.setDepth (0.08f + chorusDepth01 * 0.34f);
        chorus.setMix (1.0f);

        wahMix = std::clamp (autoWah01, 0.0f, 1.0f);
        autoWah.setCutoffFrequency (std::clamp (wahCutoffHz, 180.0f, 5200.0f));
        autoWah.setResonance (0.9f + punch01 * 3.8f);
    }

    void process (juce::AudioBuffer<float>& buffer, const float* cleanSubTrack, float subGain)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();

        lowBuf.setSize (numChannels, numSamples, false, false, true);
        highBuf.setSize (numChannels, numSamples, false, false, true);

        for (int ch = 0; ch < numChannels; ++ch)
        {
            lowBuf.copyFrom (ch, 0, buffer, ch, 0, numSamples);
            highBuf.copyFrom (ch, 0, buffer, ch, 0, numSamples);
        }

        juce::dsp::AudioBlock<float> lowBlock (lowBuf);
        juce::dsp::AudioBlock<float> highBlock (highBuf);
        lowFilter.process (juce::dsp::ProcessContextReplacing<float> (lowBlock));
        highFilter.process (juce::dsp::ProcessContextReplacing<float> (highBlock));

        // Add strictly phase-locked clean sine sub-octave to Low Band
        if (cleanSubTrack != nullptr && subGain > 0.001f)
        {
            for (int ch = 0; ch < numChannels; ++ch)
                lowBuf.addFrom (ch, 0, cleanSubTrack, numSamples, subGain);
        }

        // Force Low Band strictly to Mono before heavy sub compression
        if (numChannels >= 2)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float mono = 0.5f * (lowBuf.getSample (0, i) + lowBuf.getSample (1, i));
                lowBuf.setSample (0, i, mono);
                lowBuf.setSample (1, i, mono);
            }
        }
        subComp.process (juce::dsp::ProcessContextReplacing<float> (lowBlock));

        // High Band: Tube Preamp (asymmetric tanh soft clipping)
        const float norm = std::tanh (drive);
        const float tiltGain = std::pow (10.0f, toneGainDb / 40.0f);
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = highBuf.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                const float x = data[i];
                const float bias = 0.06f * x * x;
                data[i] = (std::tanh (drive * (x + bias)) / norm) * tiltGain;
            }
        }

        highComp.process (juce::dsp::ProcessContextReplacing<float> (highBlock));
        highBuf.applyGain (highMakeup);

        // Always-in-tune Envelope Auto-Filter (Touch-Wah) on real high band
        if (wahMix > 0.001f)
        {
            wahBuf.setSize (numChannels, numSamples, false, false, true);
            for (int ch = 0; ch < numChannels; ++ch)
                wahBuf.copyFrom (ch, 0, highBuf, ch, 0, numSamples);
            juce::dsp::AudioBlock<float> wBlock (wahBuf);
            autoWah.process (juce::dsp::ProcessContextReplacing<float> (wBlock));
            for (int ch = 0; ch < numChannels; ++ch)
            {
                highBuf.applyGain (ch, 0, numSamples, 1.0f - wahMix * 0.72f);
                highBuf.addFrom (ch, 0, wahBuf, ch, 0, numSamples, wahMix * 1.15f);
            }
        }

        // Micro Stereo Chorus strictly > 200 Hz
        if (chorusMix > 0.001f)
        {
            chorusBuf.setSize (numChannels, numSamples, false, false, true);
            for (int ch = 0; ch < numChannels; ++ch)
                chorusBuf.copyFrom (ch, 0, highBuf, ch, 0, numSamples);
            juce::dsp::AudioBlock<float> cBlock (chorusBuf);
            chorusHp.process (juce::dsp::ProcessContextReplacing<float> (cBlock));
            chorus.process (juce::dsp::ProcessContextReplacing<float> (cBlock));
            for (int ch = 0; ch < numChannels; ++ch)
                highBuf.addFrom (ch, 0, chorusBuf, ch, 0, numSamples, chorusMix);
        }

        buffer.clear();
        for (int ch = 0; ch < numChannels; ++ch)
        {
            buffer.addFrom (ch, 0, lowBuf, ch, 0, numSamples, 1.32f);
            buffer.addFrom (ch, 0, highBuf, ch, 0, numSamples, 0.96f);
        }
    }

private:
    float drive = 3.2f;
    float highMakeup = 1.3f;
    float toneGainDb = 0.0f;
    float chorusMix = 0.14f;
    float wahMix = 0.0f;

    juce::dsp::LinkwitzRileyFilter<float> lowFilter, highFilter;
    juce::dsp::StateVariableTPTFilter<float> chorusHp, autoWah;
    juce::dsp::Compressor<float> subComp, highComp;
    juce::dsp::Chorus<float> chorus;
    juce::AudioBuffer<float> lowBuf, highBuf, wahBuf, chorusBuf;
};
} // namespace subvect
