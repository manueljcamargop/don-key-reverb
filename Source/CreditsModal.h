#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "LookAndFeel.h"

namespace donkey
{

class CreditsModal : public juce::Component
{
public:
    CreditsModal()
    {
        closeButton.setButtonText("CERRAR");
        closeButton.setColour(juce::TextButton::textColourOffId, Colors::textPrimary);
        closeButton.onClick = [this]() { setVisible(false); };
        addAndMakeVisible(closeButton);
    }

    void paint(juce::Graphics& g) override
    {
        // Dimmed backdrop (--bg-canvas)
        g.fillAll(Colors::bgCanvas.withAlpha(0.84f));

        const auto card = getLocalBounds().withSizeKeepingCentre(456, 396).toFloat();

        // Chasis metálico azul Pultec + 4 tornillos de rack
        HardwareUI::drawBrushedChassis(g, card, 8.0f);
        HardwareUI::drawRackScrew(g, card.getX() + 14.0f, card.getY() + 14.0f, 5.0f);
        HardwareUI::drawRackScrew(g, card.getRight() - 14.0f, card.getY() + 14.0f, 5.0f);
        HardwareUI::drawRackScrew(g, card.getX() + 14.0f, card.getBottom() - 14.0f, 5.0f);
        HardwareUI::drawRackScrew(g, card.getRight() - 14.0f, card.getBottom() - 14.0f, 5.0f);

        // Placa central empotrada (#16202a -> #11161d)
        const auto plaque = card.reduced(24.0f, 22.0f).withTrimmedBottom(42.0f);
        juce::ColourGradient plaqueGrad(Colors::panelInset, plaque.getX(), plaque.getY(),
                                        Colors::readoutBg, plaque.getX(), plaque.getBottom(), false);
        g.setGradientFill(plaqueGrad);
        g.fillRoundedRectangle(plaque, 6.0f);

        // Filete superior degradado #e07a3f -> #f2c572
        juce::ColourGradient fillet(Colors::knobIndicatorAccent, plaque.getX() + 16.0f, plaque.getY(),
                                    Colors::vuBgLight, plaque.getRight() - 16.0f, plaque.getY(), false);
        g.setGradientFill(fillet);
        g.fillRoundedRectangle(plaque.getX() + 16.0f, plaque.getY() + 2.0f, plaque.getWidth() - 32.0f, 2.5f, 1.2f);

        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(plaque.reduced(0.5f), 6.0f, 1.0f);

        auto content = plaque.reduced(22.0f, 16.0f);

        // Logo alas de barras verticales (#e07a3f, #f2c572, #e8ecf0)
        const auto logoBox = content.removeFromTop(64.0f).withSizeKeepingCentre(82.0f, 56.0f);
        HardwareUI::drawDonKeyWingsLogo(g, logoBox);
        g.setColour(Colors::textSecondary);
        g.setFont(Typography::interSemiBold(9.0f, 0.14f));
        g.drawText("DON - KEY AUDIO", content.removeFromTop(16.0f), juce::Justification::centred);

        content.removeFromTop(10.0f);
        g.setColour(Colors::textPrimary);
        g.setFont(Typography::montserratBold(22.0f));
        g.drawText("Don - Key Reverb", content.removeFromTop(26.0f), juce::Justification::centred);

        g.setColour(Colors::textSecondary);
        g.setFont(Typography::interSemiBold(13.0f, 0.03f));
        g.drawText("By Manuel Camargo", content.removeFromTop(20.0f), juce::Justification::centred);

        content.removeFromTop(10.0f);
        g.setColour(Colors::textSecondary.withAlpha(0.92f));
        g.setFont(Typography::interRegular(11.8f));
        g.drawFittedText(
            juce::String::fromUTF8(
                "Reverberación pedagógica para diseño sonoro y producción musical.\n"
                "Diseñada para comprender de forma visual y auditiva el Pre-Delay, "
                "las Reflexiones Tempranas, la Absorción de materiales y el Decay (RT60)."),
            content.removeFromTop(64.0f).toNearestInt(),
            juce::Justification::centred, 4);

        content.removeFromTop(10.0f);
        g.setColour(Colors::vuBgLight);
        g.setFont(Typography::interSemiBold(10.5f, 0.08f));
        g.drawText("FREE & OPEN SOURCE  •  LICENCIA GNU GPLv3  •  v1.0.0",
                   content.removeFromTop(18.0f), juce::Justification::centred);

        g.setColour(Colors::knobIndicatorAccent);
        g.setFont(Typography::interSemiBold(11.5f, 0.02f));
        g.drawText("github.com/manueljcamargop/don-key-reverb",
                   content.removeFromTop(18.0f), juce::Justification::centred);
    }

    void resized() override
    {
        const auto card = getLocalBounds().withSizeKeepingCentre(456, 396);
        closeButton.setBounds(card.getCentreX() - 60, card.getBottom() - 48, 120, 32);
    }

private:
    juce::TextButton closeButton;
};

} // namespace donkey
