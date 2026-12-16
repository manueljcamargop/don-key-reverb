#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace donkey
{

DonKeyReverbAudioProcessor::DonKeyReverbAudioProcessor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    applyPreset(0, false);
}

juce::AudioProcessorValueTreeState::ParameterLayout DonKeyReverbAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("inputGain", 1),
        "Input",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("preDelay", 1),
        "Pre-Delay",
        juce::NormalisableRange<float>(0.0f, 250.0f, 0.5f, 0.65f),
        48.0f,
        juce::AudioParameterFloatAttributes().withLabel("ms")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("decay", 1),
        "Decay",
        juce::NormalisableRange<float>(0.2f, 12.0f, 0.05f, 0.5f),
        5.8f,
        juce::AudioParameterFloatAttributes().withLabel("s")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("damping", 1),
        juce::String::fromUTF8("Absorción"),
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f),
        38.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("dryWet", 1),
        "Dry / Wet",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f),
        42.0f,
        juce::AudioParameterFloatAttributes().withLabel("%")));

    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID("outputGain", 1),
        "Output",
        juce::NormalisableRange<float>(-24.0f, 12.0f, 0.1f),
        0.0f,
        juce::AudioParameterFloatAttributes().withLabel("dB")));

    return { params.begin(), params.end() };
}

void DonKeyReverbAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    dsp.prepare(sampleRate, samplesPerBlock);
}

void DonKeyReverbAudioProcessor::releaseResources()
{
    dsp.reset();
}

bool DonKeyReverbAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::mono()
        && layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    if (layouts.getMainOutputChannelSet() != layouts.getMainInputChannelSet())
        return false;

    return true;
}

void DonKeyReverbAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    juce::ignoreUnused(midiMessages);
    juce::ScopedNoDenormals noDenormals;

    const int totalNumInputChannels = getTotalNumInputChannels();
    const int totalNumOutputChannels = getTotalNumOutputChannels();

    for (int i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, buffer.getNumSamples());

    const auto& presets = getPresets();
    const int idx = std::clamp(currentPresetIndex.load(), 0, static_cast<int>(presets.size()) - 1);

    ReverbDSP::Parameters params;
    params.inputDb = apvts.getRawParameterValue("inputGain")->load();
    params.preDelayMs = apvts.getRawParameterValue("preDelay")->load();
    params.decaySec = apvts.getRawParameterValue("decay")->load();
    params.dampingPct = apvts.getRawParameterValue("damping")->load();
    params.dryWetPct = apvts.getRawParameterValue("dryWet")->load();
    params.outputDb = apvts.getRawParameterValue("outputGain")->load();
    params.erDensity = presets[static_cast<size_t>(idx)].erDensity;

    dsp.setParameters(params);

    float inPeak = 0.0f;
    float outPeak = 0.0f;
    float wetPeak = 0.0f;
    dsp.process(buffer, inPeak, outPeak, wetPeak);

    // Time-based peak decay (~180 ms release) independent of buffer size & sample rate
    const double blockSec = static_cast<double>(buffer.getNumSamples()) / std::max(8000.0, getSampleRate());
    const float releaseCoeff = static_cast<float>(std::exp(-blockSec / 0.18));
    auto updatePeak = [releaseCoeff](std::atomic<float>& atom, float newVal) {
        const float prev = atom.load(std::memory_order_relaxed);
        atom.store(newVal > prev ? newVal : prev * releaseCoeff + newVal * (1.0f - releaseCoeff),
                   std::memory_order_relaxed);
    };
    updatePeak(inputPeakAtomic, inPeak);
    updatePeak(outputPeakAtomic, outPeak);
    updatePeak(wetPeakAtomic, wetPeak);
}

int DonKeyReverbAudioProcessor::getNumPrograms()
{
    return static_cast<int>(getPresets().size());
}

int DonKeyReverbAudioProcessor::getCurrentProgram()
{
    return currentPresetIndex.load();
}

void DonKeyReverbAudioProcessor::setCurrentProgram(int index)
{
    const bool onMsgThread = juce::MessageManager::existsAndIsCurrentThread();
    applyPreset(index, onMsgThread);
}

const juce::String DonKeyReverbAudioProcessor::getProgramName(int index)
{
    const auto& presets = getPresets();
    if (index >= 0 && index < static_cast<int>(presets.size()))
        return juce::String::fromUTF8(presets[static_cast<size_t>(index)].name);
    return {};
}

void DonKeyReverbAudioProcessor::changeProgramName(int /*index*/, const juce::String& /*newName*/)
{
}

void DonKeyReverbAudioProcessor::applyPreset(int index, bool sendChangeGestures)
{
    const auto& presets = getPresets();
    const int clamped = std::clamp(index, 0, static_cast<int>(presets.size()) - 1);
    currentPresetIndex.store(clamped, std::memory_order_relaxed);

    const auto& p = presets[static_cast<size_t>(clamped)];
    auto setParam = [this, sendChangeGestures](const char* id, float val) {
        if (auto* param = apvts.getParameter(id))
        {
            if (sendChangeGestures)
                param->beginChangeGesture();
            param->setValueNotifyingHost(param->convertTo0to1(val));
            if (sendChangeGestures)
                param->endChangeGesture();
        }
    };

    setParam("inputGain", p.inputDb);
    setParam("preDelay", p.preDelayMs);
    setParam("decay", p.decaySec);
    setParam("damping", p.dampingPct);
    setParam("dryWet", p.dryWetPct);
    setParam("outputGain", p.outputDb);
}

void DonKeyReverbAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty("presetIndex", currentPresetIndex.load(std::memory_order_relaxed), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void DonKeyReverbAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xmlState);
        const int maxIdx = static_cast<int>(getPresets().size()) - 1;
        if (tree.hasProperty("presetIndex"))
            currentPresetIndex.store(std::clamp(static_cast<int>(tree.getProperty("presetIndex")), 0, maxIdx),
                                     std::memory_order_relaxed);
        apvts.replaceState(tree);
    }
}

juce::AudioProcessorEditor* DonKeyReverbAudioProcessor::createEditor()
{
    return new DonKeyReverbAudioProcessorEditor(*this);
}

} // namespace donkey

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new donkey::DonKeyReverbAudioProcessor();
}
