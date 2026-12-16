#pragma once

#include <atomic>
#include <juce_audio_processors/juce_audio_processors.h>
#include "ReverbDSP.h"
#include "Presets.h"

namespace donkey
{

class DonKeyReverbAudioProcessor : public juce::AudioProcessor
{
public:
    DonKeyReverbAudioProcessor();
    ~DonKeyReverbAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;

    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;

    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }

    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 12.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram(int index) override;
    const juce::String getProgramName(int index) override;
    void changeProgramName(int index, const juce::String& newName) override;

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    void applyPreset(int index, bool sendChangeGestures = true);
    int getActivePresetIndex() const { return currentPresetIndex.load(std::memory_order_relaxed); }

    juce::AudioProcessorValueTreeState& getAPVTS() { return apvts; }

    float getInputPeak() const { return inputPeakAtomic.load(std::memory_order_relaxed); }
    float getOutputPeak() const { return outputPeakAtomic.load(std::memory_order_relaxed); }
    float getWetPeak() const { return wetPeakAtomic.load(std::memory_order_relaxed); }

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    juce::AudioProcessorValueTreeState apvts;
    ReverbDSP dsp;

    std::atomic<int> currentPresetIndex { 0 };
    std::atomic<float> inputPeakAtomic { 0.0f };
    std::atomic<float> outputPeakAtomic { 0.0f };
    std::atomic<float> wetPeakAtomic { 0.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DonKeyReverbAudioProcessor)
};

} // namespace donkey
