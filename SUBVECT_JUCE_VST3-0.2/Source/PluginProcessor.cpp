#include "PluginProcessor.h"
#include "PluginEditor.h"

SubvectAudioProcessor::SubvectAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout SubvectAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Defaults embedded from your active SUBVECT web pedal session
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("mode", "Mode", juce::StringArray { "Synth", "Blend", "Modern" }, 2));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("modeBlend", "Mode Blend", 0.0f, 1.0f, 0.72f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("cutoffTone", "Cutoff / Tone", 0.0f, 1.0f, 0.48f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("resonancePunch", "Resonance / Punch", 0.0f, 1.0f, 0.56f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("subLevel", "Sub / Octave", 0.0f, 1.0f, 0.34f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("sensDecay", "Sens / Decay", 0.0f, 1.0f, 0.50f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("mix", "Direct / Effect", 0.0f, 1.0f, 0.82f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("outputLevel", "Output Level", 0.0f, 1.4f, 0.92f));

    // Full Synth controls
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("waveform", "Osc Waveform", juce::StringArray { "Saw+Sine", "Saw", "Square", "Dual" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("subOctave", "Sub Octave", juce::StringArray { "-1 Oct", "-2 Oct" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("subCharacter", "Sub Sine->Sq", 0.0f, 1.0f, 0.12f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("envAmount", "Env Depth", 0.0f, 1.0f, 0.62f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("glide", "Glide (s)", 0.002f, 0.12f, 0.012f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("trackingTightness", "YIN Tightness", 0.45f, 0.86f, 0.70f));

    // Modern Fusion / Neo-Soul / Auto-Wah & 3-Band Bass EQ
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("autoWah", "Auto-Wah (Q-Tron)", 0.0f, 1.0f, 0.00f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("crossoverFreq", "Crossover (Hz)", 90.0f, 220.0f, 138.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("drive", "Tanh Drive", 0.0f, 1.0f, 0.36f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("compRatio", "Comp Ratio", 4.0f, 10.0f, 7.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("chorusDepth", "Chorus >200Hz", 0.0f, 1.0f, 0.32f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("eqLowDb", "EQ Low 78Hz", -8.0f, 10.0f, 4.5f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("eqMidDb", "EQ Mid Gain", -8.0f, 8.0f, 2.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("eqMidFreq", "EQ Mid Freq", 300.0f, 1400.0f, 520.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("eqHighDb", "EQ High 2.6k", -8.0f, 8.0f, 1.5f));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("bypass", "Bypass", false));

    return { p.begin(), p.end() };
}

juce::String const SubvectAudioProcessor::getProgramName (int index)
{
    static const char* names[] = {
        "Neo-Soul Velvet",
        "Modern Fusion Punch",
        "R&B Sub Pocket",
        "Funk Envelope Wah",
        "SYB-3 Tight Saw",
        "Blend Fat Hybrid"
    };
    return names[std::clamp (index, 0, 5)];
}

void SubvectAudioProcessor::setCurrentProgram (int index)
{
    currentPresetIndex = std::clamp (index, 0, 5);
    applyFactoryPreset (currentPresetIndex);
}

void SubvectAudioProcessor::applyFactoryPreset (int index)
{
    auto setVal = [this] (const char* id, float plain) {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (plain));
    };

    switch (std::clamp (index, 0, 5))
    {
        case 0: // Neo-Soul Velvet
            setVal ("mode", 2); setVal ("cutoffTone", 0.44f); setVal ("resonancePunch", 0.54f);
            setVal ("subLevel", 0.38f); setVal ("sensDecay", 0.46f); setVal ("mix", 0.84f);
            setVal ("subCharacter", 0.0f); setVal ("autoWah", 0.0f); setVal ("crossoverFreq", 140.0f);
            setVal ("drive", 0.36f); setVal ("compRatio", 6.5f); setVal ("chorusDepth", 0.42f);
            setVal ("eqLowDb", 5.5f); setVal ("eqMidDb", 2.5f); setVal ("eqMidFreq", 420.0f); setVal ("eqHighDb", -1.0f);
            break;
        case 1: // Modern Fusion Punch
            setVal ("mode", 2); setVal ("cutoffTone", 0.66f); setVal ("resonancePunch", 0.70f);
            setVal ("subLevel", 0.22f); setVal ("sensDecay", 0.42f); setVal ("mix", 0.80f);
            setVal ("subCharacter", 0.15f); setVal ("autoWah", 0.0f); setVal ("crossoverFreq", 150.0f);
            setVal ("drive", 0.52f); setVal ("compRatio", 8.0f); setVal ("chorusDepth", 0.20f);
            setVal ("eqLowDb", 3.5f); setVal ("eqMidDb", 4.5f); setVal ("eqMidFreq", 860.0f); setVal ("eqHighDb", 3.0f);
            break;
        case 2: // R&B Sub Pocket
            setVal ("mode", 2); setVal ("cutoffTone", 0.30f); setVal ("resonancePunch", 0.46f);
            setVal ("subLevel", 0.58f); setVal ("sensDecay", 0.55f); setVal ("mix", 0.86f);
            setVal ("subCharacter", 0.0f); setVal ("autoWah", 0.0f); setVal ("crossoverFreq", 125.0f);
            setVal ("drive", 0.28f); setVal ("compRatio", 7.5f); setVal ("chorusDepth", 0.28f);
            setVal ("eqLowDb", 7.0f); setVal ("eqMidDb", -1.5f); setVal ("eqMidFreq", 520.0f); setVal ("eqHighDb", -2.5f);
            break;
        case 3: // Funk Envelope Wah (always in tune!)
            setVal ("mode", 2); setVal ("cutoffTone", 0.34f); setVal ("resonancePunch", 0.74f);
            setVal ("subLevel", 0.34f); setVal ("sensDecay", 0.62f); setVal ("mix", 0.86f);
            setVal ("subCharacter", 0.08f); setVal ("autoWah", 0.82f); setVal ("envAmount", 0.78f);
            setVal ("crossoverFreq", 145.0f); setVal ("drive", 0.42f); setVal ("compRatio", 7.0f);
            setVal ("chorusDepth", 0.24f); setVal ("eqLowDb", 4.5f); setVal ("eqMidDb", 3.0f);
            setVal ("eqMidFreq", 720.0f); setVal ("eqHighDb", 2.0f);
            break;
        case 4: // SYB-3 Tight Saw
            setVal ("mode", 0); setVal ("waveform", 0); setVal ("cutoffTone", 0.26f);
            setVal ("resonancePunch", 0.64f); setVal ("subLevel", 0.46f); setVal ("sensDecay", 0.58f);
            setVal ("mix", 0.78f); setVal ("subCharacter", 0.25f); setVal ("envAmount", 0.82f);
            setVal ("glide", 0.010f); setVal ("trackingTightness", 0.74f); setVal ("autoWah", 0.0f);
            setVal ("eqLowDb", 5.5f); setVal ("eqMidDb", 1.5f); setVal ("eqMidFreq", 520.0f); setVal ("eqHighDb", 0.5f);
            break;
        case 5: // Blend Fat Hybrid
            setVal ("mode", 1); setVal ("modeBlend", 0.68f); setVal ("waveform", 0);
            setVal ("cutoffTone", 0.36f); setVal ("resonancePunch", 0.60f); setVal ("subLevel", 0.42f);
            setVal ("sensDecay", 0.56f); setVal ("mix", 0.82f); setVal ("subCharacter", 0.15f);
            setVal ("envAmount", 0.72f); setVal ("glide", 0.008f); setVal ("trackingTightness", 0.75f);
            setVal ("autoWah", 0.22f); setVal ("crossoverFreq", 140.0f); setVal ("drive", 0.42f);
            setVal ("compRatio", 7.5f); setVal ("chorusDepth", 0.26f);
            setVal ("eqLowDb", 5.0f); setVal ("eqMidDb", 2.5f); setVal ("eqMidFreq", 640.0f); setVal ("eqHighDb", 1.0f);
            break;
    }
}

void SubvectAudioProcessor::updateEq (float lowDb, float midDb, float midFreq, float highDb)
{
    if (std::abs (lowDb - lastLowDb) > 0.05f)
    {
        lastLowDb = lowDb;
        *eqLow.state = *juce::dsp::IIR::Coefficients<float>::makeLowShelf (
            currentSampleRate, 78.0f, 0.707f, juce::Decibels::decibelsToGain (lowDb));
    }
    if (std::abs (midDb - lastMidDb) > 0.05f || std::abs (midFreq - lastMidFreq) > 1.0f)
    {
        lastMidDb = midDb;
        lastMidFreq = midFreq;
        *eqMid.state = *juce::dsp::IIR::Coefficients<float>::makePeakFilter (
            currentSampleRate, std::clamp (midFreq, 300.0f, 1400.0f), 1.1f,
            juce::Decibels::decibelsToGain (midDb));
    }
    if (std::abs (highDb - lastHighDb) > 0.05f)
    {
        lastHighDb = highDb;
        *eqHigh.state = *juce::dsp::IIR::Coefficients<float>::makeHighShelf (
            currentSampleRate, 2600.0f, 0.707f, juce::Decibels::decibelsToGain (highDb));
    }
}

void SubvectAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;
    const int maxCh = std::max (2, getTotalNumOutputChannels());
    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (samplesPerBlock),
                                  static_cast<juce::uint32> (maxCh) };

    pitchTracker.prepare (sampleRate, 2048);
    synthOsc.prepare (sampleRate);
    ladderFilter.prepare (sampleRate);
    modernChain.prepare (spec);

    eqLow.prepare (spec);
    eqMid.prepare (spec);
    eqHigh.prepare (spec);
    lastLowDb = lastMidDb = lastMidFreq = lastHighDb = -999.0f;

    dryBuffer.setSize (maxCh, samplesPerBlock, false, true);
    synthBuffer.setSize (maxCh, samplesPerBlock, false, true);
    modernBuffer.setSize (maxCh, samplesPerBlock, false, true);
    dryBuffer.clear();
    synthBuffer.clear();
    modernBuffer.clear();
    subTrack.assign (static_cast<size_t> (samplesPerBlock), 0.0f);

    updateEq (
        apvts.getRawParameterValue ("eqLowDb")->load(),
        apvts.getRawParameterValue ("eqMidDb")->load(),
        apvts.getRawParameterValue ("eqMidFreq")->load(),
        apvts.getRawParameterValue ("eqHighDb")->load());
}

void SubvectAudioProcessor::releaseResources() {}

bool SubvectAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void SubvectAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (apvts.getRawParameterValue ("bypass")->load() > 0.5f)
        return;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    if (static_cast<int> (subTrack.size()) < numSamples)
        subTrack.resize (static_cast<size_t> (numSamples), 0.0f);

    const int mode = static_cast<int> (apvts.getRawParameterValue ("mode")->load());
    const float modeBlend = apvts.getRawParameterValue ("modeBlend")->load();
    const float cutoffTone = apvts.getRawParameterValue ("cutoffTone")->load();
    const float resPunch = apvts.getRawParameterValue ("resonancePunch")->load();
    const float subLevel = apvts.getRawParameterValue ("subLevel")->load();
    const float sensDecay = apvts.getRawParameterValue ("sensDecay")->load();
    const float mix = apvts.getRawParameterValue ("mix")->load();
    const float outGain = apvts.getRawParameterValue ("outputLevel")->load();

    const auto wave = static_cast<subvect::PolyBlepOscillator::Waveform> (
        static_cast<int> (apvts.getRawParameterValue ("waveform")->load()));
    const int subOct = (apvts.getRawParameterValue ("subOctave")->load() > 0.5f) ? -2 : -1;
    const float subChar = apvts.getRawParameterValue ("subCharacter")->load();
    const float envAmt = apvts.getRawParameterValue ("envAmount")->load();
    const float yinGate = apvts.getRawParameterValue ("trackingTightness")->load();
    const float autoWah = apvts.getRawParameterValue ("autoWah")->load();

    synthOsc.setGlideSeconds (apvts.getRawParameterValue ("glide")->load());

    dryBuffer.setSize (numChannels, numSamples, false, false, true);
    synthBuffer.setSize (numChannels, numSamples, false, false, true);
    modernBuffer.setSize (numChannels, numSamples, false, false, true);
    for (int ch = 0; ch < numChannels; ++ch)
    {
        dryBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);
        modernBuffer.copyFrom (ch, 0, buffer, ch, 0, numSamples);
    }

    const float baseCutoff = 70.0f * std::pow (34.0f, cutoffTone);
    float inRmsAcc = 0.0f;
    float lastEnv = 0.0f;

    // Run stabilized YIN tracker, Envelope Follower & phase-locked osc for every block
    for (int i = 0; i < numSamples; ++i)
    {
        const float inMono = (numChannels >= 2)
            ? 0.5f * (dryBuffer.getSample (0, i) + dryBuffer.getSample (1, i))
            : dryBuffer.getSample (0, i);
        inRmsAcc += inMono * inMono;

        pitchTracker.pushSample (inMono, yinGate);
        const float env = ladderFilter.updateEnvelope (inMono, sensDecay);
        lastEnv = env;

        const float rawOsc = synthOsc.processSample (
            pitchTracker.getFrequency(), wave, subLevel, subChar, subOct);

        // Save clean phase-locked sine sub track for Modern mode reinforcement
        subTrack[static_cast<size_t> (i)] = synthOsc.getCurrentSubSine() * std::min (1.0f, env * 1.3f);

        if (mode != 2)
        {
            const float modCutoff = baseCutoff + std::pow (env, 1.1f) * envAmt * (1100.0f + sensDecay * 3600.0f);
            const float trackGate = pitchTracker.getConfidence() > 0.35f ? 1.0f : 0.2f;
            const float bodySub = synthOsc.getCurrentSubSine() * (0.18f + subLevel * 0.36f);
            const float synthOut = (ladderFilter.processSample (rawOsc, modCutoff, resPunch) + bodySub * 0.45f)
                                 * std::min (1.0f, env * 1.45f) * trackGate * 0.62f;

            for (int ch = 0; ch < numChannels; ++ch)
                synthBuffer.setSample (ch, i, synthOut);
        }
    }

    telemetryFreq.store (pitchTracker.getFrequency(), std::memory_order_relaxed);
    telemetryConfidence.store (pitchTracker.getConfidence(), std::memory_order_relaxed);
    telemetryInRms.store (std::sqrt (inRmsAcc / static_cast<float> (std::max (1, numSamples))), std::memory_order_relaxed);

    // Branch 2: Modern Fusion / Neo-Soul / R&B + Auto-Wah
    if (mode != 0)
    {
        const float wahCut = 220.0f + cutoffTone * 480.0f + std::pow (lastEnv, 1.1f) * envAmt * (1000.0f + sensDecay * 3200.0f);
        modernChain.setCrossoverHz (apvts.getRawParameterValue ("crossoverFreq")->load());
        modernChain.setParameters (
            apvts.getRawParameterValue ("drive")->load() * 0.72f + resPunch * 0.36f,
            resPunch,
            apvts.getRawParameterValue ("compRatio")->load(),
            cutoffTone,
            apvts.getRawParameterValue ("chorusDepth")->load(),
            autoWah,
            wahCut);
        modernChain.process (modernBuffer, subTrack.data(), subLevel * 0.44f);
    }

    // Equal-power mode & Direct/Effect mixing
    const float synthW = (mode == 0) ? 1.0f : (mode == 2 ? 0.0f : std::cos (modeBlend * 1.5707963f) * 0.95f);
    const float modW   = (mode == 2) ? 1.0f : (mode == 0 ? 0.0f : std::sin (modeBlend * 1.5707963f) * 1.15f);
    const float dryW = std::cos (mix * 1.5707963f);
    const float wetW = std::sin (mix * 1.5707963f);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* out = buffer.getWritePointer (ch);
        const auto* syn = synthBuffer.getReadPointer (ch);
        const auto* mod = modernBuffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const float sSample = (mode != 2) ? syn[i] * synthW : 0.0f;
            const float mSample = (mode != 0) ? mod[i] * modW : 0.0f;
            out[i] = sSample + mSample;
        }
    }

    // 3-Band Studio Bass Tone Stack EQ on Wet Bus
    updateEq (
        apvts.getRawParameterValue ("eqLowDb")->load(),
        apvts.getRawParameterValue ("eqMidDb")->load(),
        apvts.getRawParameterValue ("eqMidFreq")->load(),
        apvts.getRawParameterValue ("eqHighDb")->load());
    juce::dsp::AudioBlock<float> wetBlock (buffer);
    eqLow.process (juce::dsp::ProcessContextReplacing<float> (wetBlock));
    eqMid.process (juce::dsp::ProcessContextReplacing<float> (wetBlock));
    eqHigh.process (juce::dsp::ProcessContextReplacing<float> (wetBlock));

    // Blend Direct DI + Soft Master Limiter
    float outRmsAcc = 0.0f;
    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* out = buffer.getWritePointer (ch);
        const auto* dry = dryBuffer.getReadPointer (ch);
        for (int i = 0; i < numSamples; ++i)
        {
            const float mixed = (dry[i] * dryW + out[i] * wetW) * outGain;
            const float limited = std::tanh (mixed * 1.08f) * 0.94f;
            out[i] = limited;
            outRmsAcc += limited * limited;
        }
    }
    telemetryOutRms.store (std::sqrt (outRmsAcc / static_cast<float> (std::max (1, numSamples * numChannels))), std::memory_order_relaxed);
}

void SubvectAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SubvectAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SubvectAudioProcessor::createEditor()
{
    return new SubvectAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SubvectAudioProcessor();
}
