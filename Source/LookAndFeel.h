#pragma once

#include <juce_gui_basics/juce_gui_basics.h>

namespace donkey
{

namespace Colors
{
    inline const juce::Colour bgDark       = juce::Colour(0xFF12141A); // Carbón Estudio
    inline const juce::Colour bgPanel      = juce::Colour(0xFF171A22); // Matte panel
    inline const juce::Colour bgCard       = juce::Colour(0xFF1D212B); // Matte card
    inline const juce::Colour border       = juce::Colour(0xFF262B38); // Hairline border
    inline const juce::Colour textPrimary  = juce::Colour(0xFFFFFFFF); // Blanco Puro
    inline const juce::Colour textMuted    = juce::Colour(0xFF9CA3AF); // Muted UI text
    inline const juce::Colour accentOrange = juce::Colour(0xFFF97316); // Naranja Señal
    inline const juce::Colour accentCyan   = juce::Colour(0xFF38BDF8); // Azul Eléctrico
}

class DonKeyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DonKeyLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, Colors::bgDark);
        setColour(juce::Label::textColourId, Colors::textPrimary);
        setColour(juce::TextButton::buttonColourId, Colors::bgCard);
        setColour(juce::TextButton::buttonOnColourId, Colors::accentOrange.withAlpha(0.16f));
        setColour(juce::TextButton::textColourOffId, Colors::textMuted);
        setColour(juce::TextButton::textColourOnId, Colors::textPrimary);
    }

    void drawRotarySlider(juce::Graphics& g,
                          int x, int y, int width, int height,
                          float sliderPosProportional,
                          float rotaryStartAngle,
                          float rotaryEndAngle,
                          juce::Slider& slider) override
    {
        const auto bounds = juce::Rectangle<float>(static_cast<float>(x), static_cast<float>(y),
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(6.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY();
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // Outer track arc
        const float arcRadius = radius - 3.0f;
        juce::Path bgArc;
        bgArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, rotaryEndAngle, true);
        g.setColour(Colors::border);
        g.strokePath(bgArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active value arc: Naranja Señal (#F97316) -> Azul Eléctrico (#38BDF8)
        if (sliderPosProportional > 0.001f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
            juce::ColourGradient grad(Colors::accentOrange, cx - arcRadius, cy,
                                      Colors::accentCyan, cx + arcRadius, cy, false);
            g.setGradientFill(grad);
            g.strokePath(valArc, juce::PathStrokeType(3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Flat matte 2D knob body (no heavy 3D effects)
        const float knobR = radius - 10.0f;
        g.setColour(Colors::bgCard);
        g.fillEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

        g.setColour(slider.isMouseOverOrDragging() ? Colors::accentCyan.withAlpha(0.8f) : Colors::border);
        g.drawEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f);

        // Minimalist pointer tick
        const float pointerLen = knobR * 0.68f;
        const float px = cx + std::sin(angle) * pointerLen;
        const float py = cy - std::cos(angle) * pointerLen;
        g.setColour(Colors::textPrimary);
        g.drawLine(cx, cy, px, py, 2.0f);
    }

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(1.0f);
        const bool isOn = button.getToggleState();

        auto fill = isOn ? Colors::accentCyan.withAlpha(0.16f) : backgroundColour;
        if (shouldDrawButtonAsDown)
            fill = fill.brighter(0.15f);
        else if (shouldDrawButtonAsHighlighted)
            fill = fill.brighter(0.08f);

        g.setColour(fill);
        g.fillRoundedRectangle(bounds, 6.0f);

        if (isOn)
        {
            juce::ColourGradient grad(Colors::accentOrange, bounds.getX(), bounds.getY(),
                                      Colors::accentCyan, bounds.getRight(), bounds.getBottom(), false);
            g.setGradientFill(grad);
            g.drawRoundedRectangle(bounds, 6.0f, 1.6f);
        }
        else
        {
            g.setColour(shouldDrawButtonAsHighlighted ? Colors::accentCyan.withAlpha(0.5f) : Colors::border);
            g.drawRoundedRectangle(bounds, 6.0f, 1.0f);
        }
    }
};

} // namespace donkey
