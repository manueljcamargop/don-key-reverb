#include "ReverbDSP.h"
#include <cmath>
#include <iostream>
#include <random>

using namespace donkey;

#define CHECK(cond)                                                                           \
    do                                                                                        \
    {                                                                                         \
        if (!(cond))                                                                          \
        {                                                                                     \
            std::cerr << "[FAIL] " << #cond << " (line " << __LINE__ << ")\n";                \
            return 1;                                                                         \
        }                                                                                     \
    } while (false)

int main()
{
    constexpr double sampleRate = 48000.0;
    constexpr int blockSize = 512;

    ReverbDSP dsp;
    dsp.prepare(sampleRate, blockSize);

    // 1. Silence test (immediate after prepare, no settling needed)
    {
        juce::AudioBuffer<float> buf(2, blockSize);
        buf.clear();
        float inP = 0.0f, outP = 0.0f, wetP = 0.0f;
        dsp.process(buf, inP, outP, wetP);
        CHECK(inP == 0.0f && outP == 0.0f && wetP == 0.0f);
        std::cout << "[PASS] Silence test\n";
    }

    // 2. Immediate impulse after prepare (verifies SmoothedValue initialization & dry/wet output on sample 0)
    {
        ReverbDSP freshDsp;
        freshDsp.prepare(sampleRate, blockSize);
        juce::AudioBuffer<float> buf(2, blockSize);
        buf.clear();
        buf.setSample(0, 0, 1.0f);
        buf.setSample(1, 0, 1.0f);
        float inP = 0.0f, outP = 0.0f, wetP = 0.0f;
        freshDsp.process(buf, inP, outP, wetP);
        CHECK(std::isfinite(buf.getSample(0, 0)));
        CHECK(buf.getSample(0, 0) > 0.3f);
        CHECK(inP > 0.9f && outP > 0.3f);
        std::cout << "[PASS] Immediate processing after prepare test\n";
    }

    // 3. Pre-delay timing test (100% wet, 100 ms pre-delay)
    {
        dsp.reset();
        ReverbDSP::Parameters p;
        p.preDelayMs = 100.0f;
        p.decaySec = 2.0f;
        p.dampingPct = 20.0f;
        p.dryWetPct = 100.0f;
        dsp.setParameters(p);

        // Process 250 ms to let smoothed values settle
        juce::AudioBuffer<float> settle(2, 12000);
        settle.clear();
        float inP = 0.0f, outP = 0.0f, wetP = 0.0f;
        dsp.process(settle, inP, outP, wetP);

        // Send single impulse at sample 0
        juce::AudioBuffer<float> imp(2, 12000);
        imp.clear();
        imp.setSample(0, 0, 1.0f);
        imp.setSample(1, 0, 1.0f);
        dsp.process(imp, inP, outP, wetP);

        // First ~83 ms (4000 samples) should be near zero because pre-delay = 100 ms (4800 samples)
        float earlyEnergy = 0.0f;
        for (int i = 0; i < 4000; ++i)
            earlyEnergy += std::abs(imp.getSample(0, i));

        float delayedEnergy = 0.0f;
        for (int i = 4800; i < 10000; ++i)
            delayedEnergy += std::abs(imp.getSample(0, i));

        CHECK(earlyEnergy < 1e-4f);
        CHECK(delayedEnergy > 1.0f);
        std::cout << "[PASS] Pre-Delay timing test (early=" << earlyEnergy << ", delayed=" << delayedEnergy << ")\n";
    }

    // 4. Decay RT60 scaling & accuracy test (0.4s vs 6.0s, plus 2.0s RT60 drop check)
    {
        auto measureRmsWindow = [&](float decaySec, float dampingPct, int startSample, int numSamples) {
            dsp.reset();
            ReverbDSP::Parameters p;
            p.preDelayMs = 10.0f;
            p.decaySec = decaySec;
            p.dampingPct = dampingPct;
            p.dryWetPct = 100.0f;
            dsp.setParameters(p);

            juce::AudioBuffer<float> settle(2, 12000);
            settle.clear();
            float a = 0, b = 0, c = 0;
            dsp.process(settle, a, b, c);

            const int totalSamples = startSample + numSamples;
            juce::AudioBuffer<float> buf(2, totalSamples);
            buf.clear();
            buf.setSample(0, 0, 1.0f);
            buf.setSample(1, 0, 1.0f);
            dsp.process(buf, a, b, c);

            double sumSq = 0.0;
            for (int i = startSample; i < totalSamples; ++i)
            {
                const double v = static_cast<double>(buf.getSample(0, i));
                sumSq += v * v;
            }
            return std::sqrt(sumSq / static_cast<double>(numSamples));
        };

        const double shortTail = measureRmsWindow(0.4f, 30.0f, 24000, 24000);
        const double longTail = measureRmsWindow(6.0f, 30.0f, 24000, 24000);
        CHECK(longTail > shortTail * 5.0);

        // Verify 2.0s RT60 accuracy with minimal damping
        const double earlyRms = measureRmsWindow(2.0f, 0.0f, 9600, 9600);      // 0.2s .. 0.4s
        const double lateRms = measureRmsWindow(2.0f, 0.0f, 105600, 9600);    // 2.2s .. 2.4s (2.0s later)
        const double dropDb = 20.0 * std::log10((lateRms + 1e-12) / (earlyRms + 1e-12));
        CHECK(dropDb < -45.0 && dropDb > -72.0);
        std::cout << "[PASS] Decay RT60 scaling & accuracy test (2s drop=" << dropDb << " dB)\n";
    }

    // 5. Mono channel processing test
    {
        dsp.reset();
        ReverbDSP::Parameters p;
        p.preDelayMs = 15.0f;
        p.decaySec = 1.5f;
        p.dampingPct = 35.0f;
        p.dryWetPct = 50.0f;
        dsp.setParameters(p);

        juce::AudioBuffer<float> mono(1, 4096);
        mono.clear();
        mono.setSample(0, 0, 0.8f);
        float inP = 0.0f, outP = 0.0f, wetP = 0.0f;
        dsp.process(mono, inP, outP, wetP);
        for (int i = 0; i < 4096; ++i)
            CHECK(std::isfinite(mono.getSample(0, i)));
        CHECK(wetP > 0.01f);
        std::cout << "[PASS] Mono processing test\n";
    }

    // 6. Stability under white noise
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
                CHECK(std::isfinite(v));
                CHECK(std::abs(v) < 4.0f);
            }
        }
        std::cout << "[PASS] White noise stability test (outPeak=" << b << ")\n";
    }

    std::cout << "All Don - Key Reverb DSP tests passed!\n";
    return 0;
}
