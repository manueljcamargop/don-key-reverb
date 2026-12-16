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
        logoImage = juce::ImageCache::getFromMemory(BinaryData::donkeyaudiologo_png, BinaryData::donkeyaudiologo_pngSize);

        closeButton.setButtonText("CERRAR");
        closeButton.setColour(juce::TextButton::textColourOffId, Colors::accentCyan);
        closeButton.onClick = [this]() { setVisible(false); };
        addAndMakeVisible(closeButton);
    }

    void paint(juce::Graphics& g) override
    {
        // Dimmed backdrop
        g.fillAll(Colors::bgHeader.withAlpha(0.84f));

        const auto card = getLocalBounds().withSizeKeepingCentre(448, 396).toFloat();
        g.setColour(Colors::bgBody);
        g.fillRoundedRectangle(card, 10.0f);

        // Clean 1 px hairline border (#2B3548)
        g.setColour(Colors::border);
        g.drawRoundedRectangle(card.reduced(0.5f), 10.0f, 1.0f);

        auto content = card.reduced(28.0f);

        // Flat 2D logo with ample negative space and no box/border
        if (logoImage.isValid())
        {
            const auto logoArea = content.removeFromTop(116.0f);
            g.drawImageWithin(logoImage,
                              static_cast<int>(logoArea.getX()),
                              static_cast<int>(logoArea.getY()),
                              static_cast<int>(logoArea.getWidth()),
                              static_cast<int>(logoArea.getHeight()),
                              juce::RectanglePlacement::centred);
        }

        content.removeFromTop(12.0f);
        g.setColour(Colors::textPrimary);
        g.setFont(Typography::montserratBold(22.0f));
        g.drawText("Don - Key Reverb", content.removeFromTop(28.0f), juce::Justification::centred);

        g.setColour(Colors::accentOrange);
        g.setFont(Typography::interSemiBold(13.5f, 0.02f));
        g.drawText("By Manuel Camargo", content.removeFromTop(22.0f), juce::Justification::centred);

        content.removeFromTop(10.0f);
        g.setColour(Colors::textMuted);
        g.setFont(Typography::interRegular(12.0f));
        g.drawFittedText(
            juce::String::fromUTF8(
                "Reverberación pedagógica para diseño sonoro y producción musical.\n"
                "Diseñada para comprender de forma visual y auditiva el Pre-Delay, "
                "las Reflexiones Tempranas, la Absorción de materiales y el Decay (RT60)."),
            content.removeFromTop(64.0f).toNearestInt(),
            juce::Justification::centred, 4);

        content.removeFromTop(10.0f);
        g.setColour(Colors::accentEmerald);
        g.setFont(Typography::interSemiBold(11.0f, 0.06f));
        g.drawText("FREE & OPEN SOURCE  •  LICENCIA GNU GPLv3  •  v1.0.0",
                   content.removeFromTop(20.0f), juce::Justification::centred);

        g.setColour(Colors::accentCyan);
        g.setFont(Typography::interSemiBold(11.5f, 0.02f));
        g.drawText("github.com/manueljcamargop/don-key-reverb",
                   content.removeFromTop(20.0f), juce::Justification::centred);
    }

    void resized() override
    {
        const auto card = getLocalBounds().withSizeKeepingCentre(448, 396);
        closeButton.setBounds(card.getCentreX() - 60, card.getBottom() - 48, 120, 32);
    }

private:
    juce::Image logoImage;
    juce::TextButton closeButton;
};

} // namespace donkey
