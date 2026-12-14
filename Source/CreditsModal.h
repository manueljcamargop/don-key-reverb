#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"
#include "LookAndFeel.h"

namespace donkey
{

class CreditsModal : public juce::Component
{
public:
    CreditsModal()
    {
        logoImage = juce::ImageCache::getFromMemory(BinaryData::logo_donkey_png, BinaryData::logo_donkey_pngSize);

        closeButton.setButtonText("Cerrar");
        closeButton.onClick = [this]() { setVisible(false); };
        addAndMakeVisible(closeButton);
    }

    void paint(juce::Graphics& g) override
    {
        // Dimmed backdrop
        g.fillAll(juce::Colours::black.withAlpha(0.75f));

        const auto card = getLocalBounds().withSizeKeepingCentre(440, 390).toFloat();
        g.setColour(Colors::bgPanel);
        g.fillRoundedRectangle(card, 14.0f);

        juce::ColourGradient borderGrad(Colors::accentOrange, card.getX(), card.getY(),
                                        Colors::accentCyan, card.getRight(), card.getBottom(), false);
        g.setGradientFill(borderGrad);
        g.drawRoundedRectangle(card, 14.0f, 1.8f);

        auto content = card.reduced(24.0f);

        // Logo
        if (logoImage.isValid())
        {
            const auto logoArea = content.removeFromTop(120.0f);
            g.drawImageWithin(logoImage,
                              static_cast<int>(logoArea.getX()),
                              static_cast<int>(logoArea.getY()),
                              static_cast<int>(logoArea.getWidth()),
                              static_cast<int>(logoArea.getHeight()),
                              juce::RectanglePlacement::centred);
        }

        content.removeFromTop(10.0f);
        g.setColour(Colors::textPrimary);
        g.setFont(juce::FontOptions(22.0f, juce::Font::bold));
        g.drawText("Don - Key Reverb", content.removeFromTop(28.0f), juce::Justification::centred);

        g.setColour(Colors::accentCyan);
        g.setFont(juce::FontOptions(13.5f, juce::Font::bold));
        g.drawText("By Manuel Camargo", content.removeFromTop(22.0f), juce::Justification::centred);

        content.removeFromTop(10.0f);
        g.setColour(Colors::textMuted);
        g.setFont(juce::FontOptions(12.5f));
        g.drawFittedText(
            "Reverberacion pedagogica para diseno sonoro y produccion musical.\n"
            "Disenada para comprender de forma visual y auditiva el Pre-Delay, "
            "las Reflexiones Tempranas, la Absorcion de materiales y el Decay (RT60).",
            content.removeFromTop(64.0f).toNearestInt(),
            juce::Justification::centred, 4);

        content.removeFromTop(10.0f);
        g.setColour(Colors::accentOrange);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText("FREE & OPEN SOURCE  •  LICENCIA GNU GPLv3  •  v1.0.0",
                   content.removeFromTop(20.0f), juce::Justification::centred);

        g.setColour(Colors::textMuted);
        g.setFont(juce::FontOptions(11.5f));
        g.drawText("github.com/manueljcamargop/don-key-reverb",
                   content.removeFromTop(20.0f), juce::Justification::centred);
    }

    void resized() override
    {
        const auto card = getLocalBounds().withSizeKeepingCentre(440, 390);
        closeButton.setBounds(card.getCentreX() - 60, card.getBottom() - 48, 120, 32);
    }

private:
    juce::Image logoImage;
    juce::TextButton closeButton;
};

} // namespace donkey
