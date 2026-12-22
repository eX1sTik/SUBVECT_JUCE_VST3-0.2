#pragma once
#include <cmath>
#include <algorithm>

namespace subvect
{
/**
 * Clean, alias-free PolyBLEP oscillator + strictly phase-locked sub-octave generator.
 * No asynchronous Schmitt-trigger jitter or inharmonic beating.
 */
class PolyBlepOscillator
{
public:
    enum class Waveform { SawSine = 0, Saw = 1, Square = 2, Dual = 3 };

    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        phase = 0.0f;
        subPhase = 0.0f;
        currentFreq = 82.41f;
    }

    void setGlideSeconds (float seconds) noexcept
    {
        const float s = std::max (0.002f, seconds);
        glideCoeff = std::exp (-1.0f / (s * static_cast<float> (fs)));
    }

    float getCurrentSubSine() const noexcept
    {
        return std::sin (6.2831853f * subPhase);
    }

    float processSample (float targetFreq,
                         Waveform wave,
                         float subLevel,
                         float subCharacter01,
                         int subOctaves) noexcept
    {
        currentFreq = glideCoeff * currentFreq + (1.0f - glideCoeff) * std::clamp (targetFreq, 28.0f, 400.0f);
        const float dt = std::clamp (currentFreq / static_cast<float> (fs), 0.0001f, 0.25f);

        phase += dt;
        if (phase >= 1.0f) phase -= 1.0f;

        float saw = (2.0f * phase - 1.0f) - polyBlep (phase, dt);

        float sq = phase < 0.5f ? 1.0f : -1.0f;
        sq += polyBlep (phase, dt);
        float p2 = phase + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;
        sq -= polyBlep (p2, dt);

        const float sine = std::sin (6.2831853f * phase);

        float mainOsc = saw;
        if (wave == Waveform::SawSine)     mainOsc = 0.58f * saw + 0.48f * sine;
        else if (wave == Waveform::Square) mainOsc = sq * 0.78f;
        else if (wave == Waveform::Dual)   mainOsc = 0.58f * saw + 0.36f * sq;

        // Strictly phase-locked sub-octave morphing from velvet sine (OC-2) to square (SYB)
        const float subDiv = (subOctaves == -2) ? 4.0f : 2.0f;
        subPhase += dt / subDiv;
        if (subPhase >= 1.0f) subPhase -= 1.0f;

        const float subSine = std::sin (6.2831853f * subPhase);
        const float subSq   = subPhase < 0.5f ? 0.85f : -0.85f;
        const float sub = subSine * (1.0f - subCharacter01) + subSq * subCharacter01;

        return mainOsc * (1.0f - subLevel * 0.28f) + sub * subLevel * 0.78f;
    }

private:
    static float polyBlep (float t, float dt) noexcept
    {
        if (t < dt)
        {
            const float x = t / dt;
            return x + x - x * x - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            const float x = (t - 1.0f) / dt;
            return x * x + x + x + 1.0f;
        }
        return 0.0f;
    }

    double fs = 44100.0;
    float phase = 0.0f;
    float subPhase = 0.0f;
    float currentFreq = 82.41f;
    float glideCoeff = 0.996f;
};
} // namespace subvect
