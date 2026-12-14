#pragma once

#include <array>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"
#include "LookAndFeel.h"
#include "EnvelopeVisualizer.h"
#include "CreditsModal.h"

namespace donkey
{

class HoverableKnob : public juce::Slider
{
public:
    std::function<void()> onHoverEnter;

    void mouseEnter(const juce::MouseEvent& e) override
    {
        if (onHoverEnter)
            onHoverEnter();
        juce::Slider::mouseEnter(e);
    }
};

class DonKeyReverbAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         private juce::Timer
{
public:
    explicit DonKeyReverbAudioProcessorEditor(DonKeyReverbAudioProcessor&);
    ~DonKeyReverbAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void selectPreset(int index);
    void setupKnob(HoverableKnob& knob,
                   juce::Label& titleLabel,
                   const juce::String& title,
                   const juce::String& suffix,
                   const juce::String& hintTitle,
                   const juce::String& hintDesc);

    DonKeyReverbAudioProcessor& audioProcessor;
    DonKeyLookAndFeel lookAndFeel;

    juce::Image logoImage;
    std::array<juce::Image, 10> presetImages;
    std::array<juce::TextButton, 10> presetButtons;

    juce::TextButton creditsButton { "Creditos" };

    EnvelopeVisualizer envelopeVisualizer;
    CreditsModal creditsModal;

    HoverableKnob inputKnob, preDelayKnob, decayKnob, dampingKnob, dryWetKnob, outputKnob;
    juce::Label inputLabel, preDelayLabel, decayLabel, dampingLabel, dryWetLabel, outputLabel;

    using Attachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<Attachment> inputAttach, preDelayAttach, decayAttach, dampingAttach, dryWetAttach, outputAttach;

    juce::Rectangle<int> headerArea;
    juce::Rectangle<int> presetButtonsArea;
    juce::Rectangle<int> photoArea;
    juce::Rectangle<int> techSheetArea;
    juce::Rectangle<int> controlDeckArea;
    juce::Rectangle<int> inMeterArea;
    juce::Rectangle<int> outMeterArea;

    int displayedPresetIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DonKeyReverbAudioProcessorEditor)
};

} // namespace donkey
