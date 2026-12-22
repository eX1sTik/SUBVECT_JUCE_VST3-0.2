#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
#include <array>

namespace subvect
{
/**
 * Stabilized Monophonic YIN Pitch Tracker for electric bass (30 - 360 Hz):
 *  - DC Blocker + 2-pole 280 Hz low-pass pre-filter removes slap/fret buzz
 *  - 2nd-harmonic octave-up error rejection
 *  - 3-frame median filter rejects single-frame transient glitches
 *  - User-controllable confidence gate (trackingTightness)
 */
class YinPitchTracker
{
public:
    void prepare (double sampleRate, int bufferSize = 2048)
    {
        fs = sampleRate;
        windowSize = bufferSize;
        ringBuffer.assign (static_cast<size_t> (windowSize), 0.0f);
        linearBuffer.assign (static_cast<size_t> (windowSize), 0.0f);
        minLag = std::max (2, static_cast<int> (fs / 380.0));
        maxLag = std::min (windowSize / 2, static_cast<int> (fs / 30.0));
        diff.assign (static_cast<size_t> (maxLag + 1), 0.0f);
        cmndf.assign (static_cast<size_t> (maxLag + 1), 1.0f);
        lpAlpha = 1.0f - std::exp (-6.2831853f * 280.0f / static_cast<float> (fs));
        preLp1 = preLp2 = dcPrevX = dcPrevY = 0.0f;
        hist = { 82.41f, 82.41f, 82.41f };
        histIdx = 0;
        writePos = 0;
        hopCounter = 0;
        lastFreq = 82.41f;
        lastConfidence = 0.0f;
    }

    void pushSample (float x, float confidenceGate01 = 0.70f) noexcept
    {
        // DC blocker + 2-pole 280 Hz low-pass strictly for clean fundamental extraction
        const float dcY = x - dcPrevX + 0.995f * dcPrevY;
        dcPrevX = x;
        dcPrevY = dcY;
        preLp1 += lpAlpha * (dcY - preLp1);
        preLp2 += lpAlpha * (preLp1 - preLp2);

        ringBuffer[static_cast<size_t> (writePos)] = preLp2;
        writePos = (writePos + 1) % windowSize;

        if (++hopCounter >= 256)
        {
            hopCounter = 0;
            analyze (confidenceGate01);
        }
    }

    float getFrequency() const noexcept { return lastFreq; }
    float getConfidence() const noexcept { return lastConfidence; }

private:
    static float median3 (float a, float b, float c) noexcept
    {
        if ((a <= b && b <= c) || (c <= b && b <= a)) return b;
        if ((b <= a && a <= c) || (c <= a && a <= b)) return a;
        return c;
    }

    void analyze (float gateThreshold) noexcept
    {
        const int tail = windowSize - writePos;
        for (int i = 0; i < tail; ++i)
            linearBuffer[static_cast<size_t> (i)] = ringBuffer[static_cast<size_t> (writePos + i)];
        for (int i = 0; i < writePos; ++i)
            linearBuffer[static_cast<size_t> (tail + i)] = ringBuffer[static_cast<size_t> (i)];

        float energy = 0.0f;
        for (float s : linearBuffer) energy += s * s;
        const float rms = std::sqrt (energy / static_cast<float> (windowSize));
        if (rms < 0.008f)
        {
            lastConfidence *= 0.85f;
            return;
        }

        const int corrLen = windowSize - maxLag;
        for (int tau = 1; tau <= maxLag; ++tau)
        {
            float sum = 0.0f;
            for (int i = 0; i < corrLen; i += 2)
            {
                const float d = linearBuffer[static_cast<size_t> (i)]
                              - linearBuffer[static_cast<size_t> (i + tau)];
                sum += d * d;
            }
            diff[static_cast<size_t> (tau)] = sum;
        }

        cmndf[0] = 1.0f;
        float runningSum = 0.0f;
        int bestTau = -1;
        float minVal = 1.0f;
        int minTau = minLag;
        constexpr float threshold = 0.14f;

        for (int tau = 1; tau <= maxLag; ++tau)
        {
            runningSum += diff[static_cast<size_t> (tau)];
            const float val = runningSum > 0.0f
                ? (diff[static_cast<size_t> (tau)] * static_cast<float> (tau)) / runningSum
                : 1.0f;
            cmndf[static_cast<size_t> (tau)] = val;

            if (tau >= minLag)
            {
                if (val < minVal) { minVal = val; minTau = tau; }
                if (bestTau == -1 && val < threshold)
                {
                    float cur = val;
                    while (tau + 1 <= maxLag && cmndf[static_cast<size_t> (tau + 1)] < cur)
                    {
                        ++tau;
                        runningSum += diff[static_cast<size_t> (tau)];
                        cur = runningSum > 0.0f
                            ? (diff[static_cast<size_t> (tau)] * static_cast<float> (tau)) / runningSum
                            : 1.0f;
                        cmndf[static_cast<size_t> (tau)] = cur;
                    }
                    bestTau = tau;
                    break;
                }
            }
        }

        int tau = (bestTau != -1) ? bestTau : (minVal < 0.28f ? minTau : -1);
        if (tau <= 0) return;

        // Classic 2nd-harmonic octave-up error rejection: prefer 2*tau if nearly as deep
        const int doubleTau = tau * 2;
        if (doubleTau <= maxLag - 3)
        {
            float localMin = cmndf[static_cast<size_t> (doubleTau)];
            int localIdx = doubleTau;
            for (int k = std::max (minLag, doubleTau - 3); k <= std::min (maxLag, doubleTau + 3); ++k)
            {
                if (cmndf[static_cast<size_t> (k)] < localMin)
                {
                    localMin = cmndf[static_cast<size_t> (k)];
                    localIdx = k;
                }
            }
            if (localMin < cmndf[static_cast<size_t> (tau)] + 0.08f && localMin < 0.26f)
                tau = localIdx;
        }

        const float s0 = cmndf[static_cast<size_t> (std::max (0, tau - 1))];
        const float s1 = cmndf[static_cast<size_t> (tau)];
        const float s2 = cmndf[static_cast<size_t> (std::min (maxLag, tau + 1))];
        const float denom = 2.0f * (2.0f * s1 - s2 - s0);
        const float betterTau = std::abs (denom) > 1e-6f ? tau + (s2 - s0) / denom : static_cast<float> (tau);

        if (betterTau <= 0.0f) return;

        const float freq = static_cast<float> (fs) / betterTau;
        const float conf = std::clamp (1.0f - s1, 0.0f, 1.0f);

        if (conf >= gateThreshold && freq > 30.0f && freq < 360.0f)
        {
            hist[static_cast<size_t> (histIdx)] = freq;
            histIdx = (histIdx + 1) % 3;
            lastFreq = median3 (hist[0], hist[1], hist[2]);
            lastConfidence = conf;
        }
        else
        {
            lastConfidence *= 0.92f;
        }
    }

    double fs = 44100.0;
    int windowSize = 2048;
    int minLag = 110;
    int maxLag = 1024;
    int writePos = 0;
    int hopCounter = 0;
    float lpAlpha = 0.04f;
    float preLp1 = 0.0f, preLp2 = 0.0f, dcPrevX = 0.0f, dcPrevY = 0.0f;
    std::array<float, 3> hist { 82.41f, 82.41f, 82.41f };
    int histIdx = 0;
    float lastFreq = 82.41f;
    float lastConfidence = 0.0f;

    std::vector<float> ringBuffer, linearBuffer, diff, cmndf;
};
} // namespace subvect
