#pragma once

#include <array>
#include <cmath>
#include <vector>
#include <algorithm>
#include <juce_audio_basics/juce_audio_basics.h>

namespace donkey
{

class ReverbDSP
{
public:
    static constexpr int kNumFdnChannels = 8;
    static constexpr int kNumEarlyTaps = 6;

    void prepare(double sampleRate, int /*maxBlockSize*/)
    {
        fs = std::max(8000.0, sampleRate);

        // Pre-delay buffer: up to 300 ms
        const int maxPreDelaySamples = static_cast<int>(std::ceil(fs * 0.30)) + 8;
        preDelayBufferL.assign(static_cast<size_t>(maxPreDelaySamples), 0.0f);
        preDelayBufferR.assign(static_cast<size_t>(maxPreDelaySamples), 0.0f);
        preDelayWriteIdx = 0;

        // Early reflections buffer: up to 120 ms
        const int maxErSamples = static_cast<int>(std::ceil(fs * 0.12)) + 8;
        erBufferL.assign(static_cast<size_t>(maxErSamples), 0.0f);
        erBufferR.assign(static_cast<size_t>(maxErSamples), 0.0f);
        erWriteIdx = 0;

        // 8 mutually prime-like delay lengths (at 44.1 kHz) for rich, non-metallic FDN
        static constexpr std::array<int, kNumFdnChannels> baseLengths44k = {
            1103, 1327, 1559, 1789, 2017, 2269, 2531, 2819
        };

        const double rateScale = fs / 44100.0;
        for (int i = 0; i < kNumFdnChannels; ++i)
        {
            const int len = std::max(64, static_cast<int>(std::round(baseLengths44k[i] * rateScale)));
            fdnBaseLengths[i] = len;
            // Extra headroom for LFO modulation
            fdnLines[i].assign(static_cast<size_t>(len + 64), 0.0f);
            fdnWriteIdx[i] = 0;
            fdnLpState[i] = 0.0f;
            lfoPhases[i] = static_cast<double>(i) * (3.14159265358979323846 / 4.0);
        }

        // Smoothed parameters
        inputGainSmoothed.reset(fs, 0.02);
        outputGainSmoothed.reset(fs, 0.02);
        preDelaySmoothed.reset(fs, 0.03);
        decaySmoothed.reset(fs, 0.04);
        dampingSmoothed.reset(fs, 0.03);
        dryWetSmoothed.reset(fs, 0.02);
        erDensitySmoothed.reset(fs, 0.03);

        hasPrepared = true;
        reset();
        applyParametersImmediate(currentParams);
    }

    void reset()
    {
        std::fill(preDelayBufferL.begin(), preDelayBufferL.end(), 0.0f);
        std::fill(preDelayBufferR.begin(), preDelayBufferR.end(), 0.0f);
        std::fill(erBufferL.begin(), erBufferL.end(), 0.0f);
        std::fill(erBufferR.begin(), erBufferR.end(), 0.0f);

        for (int i = 0; i < kNumFdnChannels; ++i)
        {
            std::fill(fdnLines[i].begin(), fdnLines[i].end(), 0.0f);
            fdnLpState[i] = 0.0f;
        }

        dcPrevInL = dcPrevOutL = 0.0f;
        dcPrevInR = dcPrevOutR = 0.0f;
        lastDecaySec = -1.0f;
    }

    struct Parameters
    {
        float inputDb = 0.0f;
        float preDelayMs = 48.0f;
        float decaySec = 5.8f;
        float dampingPct = 38.0f;
        float dryWetPct = 42.0f;
        float outputDb = 0.0f;
        float erDensity = 0.95f; // 0..1 space-dependent early reflection spread
    };

    void setParameters(const Parameters& p)
    {
        currentParams = p;
        if (!hasPrepared)
            return;

        inputGainSmoothed.setTargetValue(juce::Decibels::decibelsToGain(p.inputDb));
        outputGainSmoothed.setTargetValue(juce::Decibels::decibelsToGain(p.outputDb));
        preDelaySmoothed.setTargetValue(std::clamp(p.preDelayMs, 0.0f, 250.0f));
        decaySmoothed.setTargetValue(std::clamp(p.decaySec, 0.2f, 12.0f));
        dampingSmoothed.setTargetValue(std::clamp(p.dampingPct, 0.0f, 100.0f) * 0.01f);
        dryWetSmoothed.setTargetValue(std::clamp(p.dryWetPct, 0.0f, 100.0f) * 0.01f);
        erDensitySmoothed.setTargetValue(std::clamp(p.erDensity, 0.1f, 1.0f));
    }

    void process(juce::AudioBuffer<float>& buffer,
                 float& outInputPeak,
                 float& outOutputPeak,
                 float& outWetPeak)
    {
        const int numSamples = buffer.getNumSamples();
        const int numChannels = buffer.getNumChannels();
        if (numChannels == 0 || numSamples == 0)
            return;

        float* chL = buffer.getWritePointer(0);
        float* chR = (numChannels > 1) ? buffer.getWritePointer(1) : nullptr;

        float inPeak = 0.0f;
        float outPeak = 0.0f;
        float wetPeak = 0.0f;

        const int pdSize = static_cast<int>(preDelayBufferL.size());
        const int erSize = static_cast<int>(erBufferL.size());

        // Early reflection base tap times (ms)
        static constexpr std::array<float, kNumEarlyTaps> erTapsMsL = { 4.3f, 11.7f, 19.1f, 28.5f, 39.2f, 52.8f };
        static constexpr std::array<float, kNumEarlyTaps> erTapsMsR = { 6.1f, 14.3f, 22.9f, 31.8f, 43.7f, 58.4f };
        static constexpr std::array<float, kNumEarlyTaps> erGains = { 0.42f, 0.34f, 0.27f, 0.21f, 0.16f, 0.12f };

        // Slow LFO rates (Hz) for natural chorusing/diffusion
        static constexpr std::array<double, kNumFdnChannels> lfoRates = {
            0.17, 0.23, 0.31, 0.19, 0.29, 0.37, 0.13, 0.27
        };

        const float dcR = 0.995f;

        for (int n = 0; n < numSamples; ++n)
        {
            const float inGain = inputGainSmoothed.getNextValue();
            const float outGain = outputGainSmoothed.getNextValue();
            const float pdMs = preDelaySmoothed.getNextValue();
            const float decaySec = std::max(0.2f, decaySmoothed.getNextValue());
            const float damp = dampingSmoothed.getNextValue();
            const float mix = dryWetSmoothed.getNextValue();
            const float curErDensity = erDensitySmoothed.getNextValue();

            if (std::abs(decaySec - lastDecaySec) > 1e-6f)
            {
                lastDecaySec = decaySec;
                const float invFsDecay = -3.0f / (static_cast<float>(fs) * decaySec);
                for (int i = 0; i < kNumFdnChannels; ++i)
                {
                    const float g = std::pow(10.0f, static_cast<float>(fdnBaseLengths[i]) * invFsDecay);
                    fdnGains[i] = std::min(g, 0.996f);
                }
            }

            const float dryL = chL[n] * inGain;
            const float dryR = (chR != nullptr ? chR[n] : chL[n]) * inGain;

            inPeak = std::max(inPeak, chR != nullptr ? std::max(std::abs(dryL), std::abs(dryR)) : std::abs(dryL));

            // 1. Pre-delay write & fractional read
            preDelayBufferL[static_cast<size_t>(preDelayWriteIdx)] = dryL;
            preDelayBufferR[static_cast<size_t>(preDelayWriteIdx)] = dryR;

            const float pdSamples = (pdMs * 0.001f) * static_cast<float>(fs);
            const float pdReadPos = static_cast<float>(preDelayWriteIdx) - pdSamples;
            const float pdL = readCircularLinear(preDelayBufferL, pdSize, pdReadPos);
            const float pdR = readCircularLinear(preDelayBufferR, pdSize, pdReadPos);

            preDelayWriteIdx = (preDelayWriteIdx + 1) % pdSize;

            // 2. Early Reflections (fractional interpolation for click-free preset transitions)
            erBufferL[static_cast<size_t>(erWriteIdx)] = pdL;
            erBufferR[static_cast<size_t>(erWriteIdx)] = pdR;

            float erOutL = 0.0f;
            float erOutR = 0.0f;
            const float erScale = 0.35f + 0.65f * curErDensity;
            const float maxErDelay = static_cast<float>(erSize - 3);
            for (int t = 0; t < kNumEarlyTaps; ++t)
            {
                const float dL = std::clamp(erTapsMsL[t] * erScale * 0.001f * static_cast<float>(fs), 1.0f, maxErDelay);
                const float dR = std::clamp(erTapsMsR[t] * erScale * 0.001f * static_cast<float>(fs), 1.0f, maxErDelay);
                erOutL += readCircularLinear(erBufferL, erSize, static_cast<float>(erWriteIdx) - dL) * erGains[t];
                erOutR += readCircularLinear(erBufferR, erSize, static_cast<float>(erWriteIdx) - dR) * erGains[t];
            }
            erWriteIdx = (erWriteIdx + 1) % erSize;

            // 3. 8-channel FDN late tail
            // Damping coefficient: 0% damp = bright (coeff ~0.05), 100% damp = dark (coeff ~0.82)
            const float lpCoeff = 0.05f + damp * 0.77f;
            const float oneMinusLp = 1.0f - lpCoeff;

            std::array<float, kNumFdnChannels> fdnRead {};
            for (int i = 0; i < kNumFdnChannels; ++i)
            {
                const int lineSize = static_cast<int>(fdnLines[i].size());
                // Subtle LFO modulation (+/- 3.5 samples) to prevent metallic modes
                lfoPhases[i] += (2.0 * 3.14159265358979323846 * lfoRates[i]) / fs;
                if (lfoPhases[i] > 6.28318530717958647692)
                    lfoPhases[i] -= 6.28318530717958647692;

                const float modOffset = static_cast<float>(std::sin(lfoPhases[i])) * 3.5f;
                const float delaySamples = static_cast<float>(fdnBaseLengths[i]) + modOffset;
                const float readPos = static_cast<float>(fdnWriteIdx[i]) - delaySamples;
                const float rawTap = readCircularLinear(fdnLines[i], lineSize, readPos);

                // 1-pole lowpass material absorption
                fdnLpState[i] = oneMinusLp * rawTap + lpCoeff * fdnLpState[i];

                // Cached exact RT60 feedback gain: g = 10^(-3 * delaySamples / (fs * decaySec))
                fdnRead[i] = fdnLpState[i] * fdnGains[i];
            }

            // 8x8 Hadamard orthogonal feedback mixing (scaled by 1/sqrt(8) = 0.35355339)
            hadamard8(fdnRead);

            // Inject stereo input + early reflections into FDN channels
            const float injectL = (pdL * 0.65f + erOutL * 0.35f) * 0.35f;
            const float injectR = (pdR * 0.65f + erOutR * 0.35f) * 0.35f;

            float lateL = 0.0f;
            float lateR = 0.0f;

            constexpr float kSatHeadroom = 3.0f;
            constexpr float kInvSatHeadroom = 1.0f / kSatHeadroom;
            for (int i = 0; i < kNumFdnChannels; ++i)
            {
                const int lineSize = static_cast<int>(fdnLines[i].size());
                const float inVal = (i % 2 == 0) ? injectL : injectR;
                // Unity small-signal soft limiter keeps RT60 accurate while bounding runaway feedback
                const float nextSample = kSatHeadroom * std::tanh((fdnRead[i] + inVal) * kInvSatHeadroom);
                fdnLines[i][static_cast<size_t>(fdnWriteIdx[i])] = nextSample;
                fdnWriteIdx[i] = (fdnWriteIdx[i] + 1) % lineSize;

                if (i % 2 == 0)
                    lateL += fdnRead[i];
                else
                    lateR += fdnRead[i];
            }

            lateL *= 0.45f;
            lateR *= 0.45f;

            // Combine Early Reflections + Late Tail
            float wetL = erOutL * 0.35f + lateL;
            float wetR = erOutR * 0.35f + lateR;

            // DC blocker on wet signal
            const float dcOutL = wetL - dcPrevInL + dcR * dcPrevOutL;
            dcPrevInL = wetL;
            dcPrevOutL = dcOutL;
            wetL = dcOutL;

            const float dcOutR = wetR - dcPrevInR + dcR * dcPrevOutR;
            dcPrevInR = wetR;
            dcPrevOutR = dcOutR;
            wetR = dcOutR;

            wetPeak = std::max(wetPeak, chR != nullptr ? std::max(std::abs(wetL), std::abs(wetR)) : std::abs(wetL));

            // Dry/Wet mix + Output Gain
            const float outL = (dryL * (1.0f - mix) + wetL * mix) * outGain;
            const float outR = (dryR * (1.0f - mix) + wetR * mix) * outGain;

            chL[n] = outL;
            if (chR != nullptr)
            {
                chR[n] = outR;
                outPeak = std::max(outPeak, std::max(std::abs(outL), std::abs(outR)));
            }
            else
            {
                outPeak = std::max(outPeak, std::abs(outL));
            }
        }

        outInputPeak = inPeak;
        outOutputPeak = outPeak;
        outWetPeak = wetPeak;
    }

private:
    void applyParametersImmediate(const Parameters& p)
    {
        inputGainSmoothed.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(p.inputDb));
        outputGainSmoothed.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(p.outputDb));
        preDelaySmoothed.setCurrentAndTargetValue(std::clamp(p.preDelayMs, 0.0f, 250.0f));
        decaySmoothed.setCurrentAndTargetValue(std::clamp(p.decaySec, 0.2f, 12.0f));
        dampingSmoothed.setCurrentAndTargetValue(std::clamp(p.dampingPct, 0.0f, 100.0f) * 0.01f);
        dryWetSmoothed.setCurrentAndTargetValue(std::clamp(p.dryWetPct, 0.0f, 100.0f) * 0.01f);
        erDensitySmoothed.setCurrentAndTargetValue(std::clamp(p.erDensity, 0.1f, 1.0f));
    }

    static inline float readCircularLinear(const std::vector<float>& buf, int size, float readPos)
    {
        if (!std::isfinite(readPos) || size <= 0)
            return 0.0f;

        while (readPos < 0.0f)
            readPos += static_cast<float>(size);
        while (readPos >= static_cast<float>(size))
            readPos -= static_cast<float>(size);

        const int idx0 = std::clamp(static_cast<int>(readPos), 0, size - 1);
        const int idx1 = (idx0 + 1) % size;
        const float frac = readPos - static_cast<float>(idx0);
        return buf[static_cast<size_t>(idx0)] * (1.0f - frac) + buf[static_cast<size_t>(idx1)] * frac;
    }

    static inline void hadamard8(std::array<float, 8>& x)
    {
        // Fast Walsh-Hadamard transform (3 stages) * 1/sqrt(8)
        for (int i = 0; i < 8; i += 2)
        {
            const float a = x[i];
            const float b = x[i + 1];
            x[i] = a + b;
            x[i + 1] = a - b;
        }
        for (int i = 0; i < 8; i += 4)
        {
            for (int j = 0; j < 2; ++j)
            {
                const float a = x[i + j];
                const float b = x[i + j + 2];
                x[i + j] = a + b;
                x[i + j + 2] = a - b;
            }
        }
        for (int j = 0; j < 4; ++j)
        {
            const float a = x[j];
            const float b = x[j + 4];
            x[j] = (a + b) * 0.35355339f;
            x[j + 4] = (a - b) * 0.35355339f;
        }
    }

    double fs = 44100.0;

    std::vector<float> preDelayBufferL;
    std::vector<float> preDelayBufferR;
    int preDelayWriteIdx = 0;

    std::vector<float> erBufferL;
    std::vector<float> erBufferR;
    int erWriteIdx = 0;

    std::array<std::vector<float>, kNumFdnChannels> fdnLines;
    std::array<int, kNumFdnChannels> fdnBaseLengths {};
    std::array<int, kNumFdnChannels> fdnWriteIdx {};
    std::array<float, kNumFdnChannels> fdnLpState {};
    std::array<float, kNumFdnChannels> fdnGains {};
    std::array<double, kNumFdnChannels> lfoPhases {};

    juce::SmoothedValue<float> inputGainSmoothed;
    juce::SmoothedValue<float> outputGainSmoothed;
    juce::SmoothedValue<float> preDelaySmoothed;
    juce::SmoothedValue<float> decaySmoothed;
    juce::SmoothedValue<float> dampingSmoothed;
    juce::SmoothedValue<float> dryWetSmoothed;
    juce::SmoothedValue<float> erDensitySmoothed;

    Parameters currentParams;
    bool hasPrepared = false;
    float lastDecaySec = -1.0f;
    float dcPrevInL = 0.0f, dcPrevOutL = 0.0f;
    float dcPrevInR = 0.0f, dcPrevOutR = 0.0f;
};

} // namespace donkey
