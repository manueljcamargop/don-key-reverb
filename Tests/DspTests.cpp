#include "ReverbDSP.h"
#include <cassert>
#include <cmath>
#include <iostream>
#include <random>

using namespace donkey;

int main()
{
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 512;

    ReverbDSP dsp;
    dsp.prepare(sampleRate, blockSize);

    // 1. Silence test
    {
        juce::AudioBuffer<float> buf(2, blockSize);
        buf.clear();
        float inP = 0.0f, outP = 0.0f, wetP = 0.0f;
        dsp.process(buf, inP, outP, wetP);
        assert(inP == 0.0f && outP == 0.0f && wetP == 0.0f);
    }

    // 2. Pre-delay timing test (100% wet, 100 ms pre-delay)
    {
        dsp.reset();
        ReverbDSP::Parameters p;
        p.preDelayMs = 100.0f;
        p.decaySec = 2.0f;
        p.dampingPct = 20.0f;
        p.dryWetPct = 100.0f;
        dsp.setParameters(p);

        // Process 1 second to let smoothed values settle on silence first
        juce::AudioBuffer<float> settle(2, 48000);
        settle.clear();
        float inP = 0.0f, outP = 0.0f, wetP = 0.0f;
        dsp.process(settle, inP, outP, wetP);

        // Send single impulse at sample 0
        juce::AudioBuffer<float> imp(2, 12000);
        imp.clear();
        imp.setSample(0, 0, 1.0f);
        imp.setSample(1, 0, 1.0f);
        dsp.process(imp, inP, outP, wetP);

        // First ~90 ms (4320 samples) should be near zero because pre-delay = 100 ms (4800 samples)
        float earlyEnergy = 0.0f;
        for (int i = 0; i < 4000; ++i)
            earlyEnergy += std::abs(imp.getSample(0, i));

        float delayedEnergy = 0.0f;
        for (int i = 4800; i < 10000; ++i)
            delayedEnergy += std::abs(imp.getSample(0, i));

        assert(earlyEnergy < 1e-4f);
        assert(delayedEnergy > 1.0f);
        std::cout << "[PASS] Pre-Delay timing test (early=" << earlyEnergy << ", delayed=" << delayedEnergy << ")\n";
    }

    // 3. Decay comparison test (0.4s vs 6.0s)
    {
        auto measureTailEnergy = [&](float decaySec) {
            dsp.reset();
            ReverbDSP::Parameters p;
            p.preDelayMs = 10.0f;
            p.decaySec = decaySec;
            p.dampingPct = 30.0f;
            p.dryWetPct = 100.0f;
            dsp.setParameters(p);

            juce::AudioBuffer<float> settle(2, 48000);
            settle.clear();
            float a = 0, b = 0, c = 0;
            dsp.process(settle, a, b, c);

            juce::AudioBuffer<float> buf(2, 48000);
            buf.clear();
            buf.setSample(0, 0, 1.0f);
            buf.setSample(1, 0, 1.0f);
            dsp.process(buf, a, b, c);

            float tail = 0.0f;
            for (int i = 24000; i < 48000; ++i)
                tail += std::abs(buf.getSample(0, i));
            return tail;
        };

        const float shortTail = measureTailEnergy(0.4f);
        const float longTail = measureTailEnergy(6.0f);
        assert(longTail > shortTail * 5.0f);
        std::cout << "[PASS] Decay RT60 scaling test (short=" << shortTail << ", long=" << longTail << ")\n";
    }

    // 4. Stability under white noise
    {
        dsp.reset();
        ReverbDSP::Parameters p;
        p.preDelayMs = 48.0f;
        p.decaySec = 10.0f;
        p.dampingPct = 10.0f;
        p.dryWetPct = 50.0f;
        dsp.setParameters(p);

        std::mt19937 rng(42);
        std::uniform_real_distribution<float> dist(-0.9f, 0.9f);
        juce::AudioBuffer<float> noise(2, 48000);
        for (int ch = 0; ch < 2; ++ch)
            for (int i = 0; i < 48000; ++i)
                noise.setSample(ch, i, dist(rng));

        float a = 0, b = 0, c = 0;
        dsp.process(noise, a, b, c);

        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < 48000; ++i)
            {
                const float v = noise.getSample(ch, i);
                assert(std::isfinite(v));
                assert(std::abs(v) < 4.0f);
            }
        }
        std::cout << "[PASS] White noise stability test (outPeak=" << b << ")\n";
    }

    std::cout << "All Don - Key Reverb DSP tests passed!\n";
    return 0;
}
