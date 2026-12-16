#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

namespace donkey
{

namespace Colors
{
    // Paleta oficial: Slate Navy Studio (Don - Key Audio)
    inline const juce::Colour bgHeader      = juce::Colour(0xFF0D1017); // Cabecera superior e insets profundos
    inline const juce::Colour bgInset       = juce::Colour(0xFF0D1017); // Ranuras, medidor VU, plot IR
    inline const juce::Colour bgBody        = juce::Colour(0xFF151A24); // Fondo del cuerpo principal y paneles
    inline const juce::Colour bgControl     = juce::Colour(0xFF1D2432); // Botones, selectores, cajas de valor y cuerpo de dials
    inline const juce::Colour border        = juce::Colour(0xFF2B3548); // Bordes y separadores finos (1 px)
    inline const juce::Colour gridMinor     = juce::Colour(0xFF1F2737); // Líneas de cuadrícula secundaria
    inline const juce::Colour gridMajor     = juce::Colour(0xFF374357); // Líneas de referencia secundaria
    inline const juce::Colour textPrimary   = juce::Colour(0xFFF1F5F9); // Texto principal
    inline const juce::Colour textMuted     = juce::Colour(0xFF94A3B8); // Texto secundario / etiquetas atenuadas
    inline const juce::Colour accentOrange  = juce::Colour(0xFFF97316); // Naranja Señal (autor, arcos, aguja, activo primario)
    inline const juce::Colour accentCyan    = juce::Colour(0xFF38BDF8); // Azul Eléctrico / Cian (detalles técnicos, controles, créditos)
    inline const juce::Colour accentAmber   = juce::Colour(0xFFFBBF24); // Ámbar (referencias cálidas / curvas secundarias)
    inline const juce::Colour accentEmerald = juce::Colour(0xFF34D399); // Esmeralda (estado listo / activo)
    inline const juce::Colour accentCoral   = juce::Colour(0xFFFB7185); // Rosa / Coral (zona pico / alertas)
}

namespace Typography
{
    inline juce::Typeface::Ptr getMontserratBold()
    {
        static auto tf = juce::Typeface::createSystemTypefaceFor(
            BinaryData::MontserratBold_ttf, BinaryData::MontserratBold_ttfSize);
        return tf;
    }

    inline juce::Typeface::Ptr getInterRegular()
    {
        static auto tf = juce::Typeface::createSystemTypefaceFor(
            BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);
        return tf;
    }

    inline juce::Typeface::Ptr getInterSemiBold()
    {
        static auto tf = juce::Typeface::createSystemTypefaceFor(
            BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize);
        return tf;
    }

    inline juce::Font montserratBold(float height, float extraKerning = 0.0f)
    {
        return juce::Font(juce::FontOptions(height).withTypeface(getMontserratBold()))
            .withExtraKerningFactor(extraKerning);
    }

    inline juce::Font interRegular(float height, float extraKerning = 0.0f)
    {
        return juce::Font(juce::FontOptions(height).withTypeface(getInterRegular()))
            .withExtraKerningFactor(extraKerning);
    }

    inline juce::Font interSemiBold(float height, float extraKerning = 0.0f)
    {
        return juce::Font(juce::FontOptions(height).withTypeface(getInterSemiBold()))
            .withExtraKerningFactor(extraKerning);
    }
}

class DonKeyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DonKeyLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, Colors::bgBody);
        setColour(juce::Label::textColourId, Colors::textPrimary);
        setColour(juce::TextButton::buttonColourId, Colors::bgControl);
        setColour(juce::TextButton::buttonOnColourId, Colors::accentOrange.withAlpha(0.14f));
        setColour(juce::TextButton::textColourOffId, Colors::textMuted);
        setColour(juce::TextButton::textColourOnId, Colors::textPrimary);
        setColour(juce::Slider::textBoxBackgroundColourId, Colors::bgControl);
        setColour(juce::Slider::textBoxTextColourId, Colors::textPrimary);
        setColour(juce::Slider::textBoxOutlineColourId, Colors::border);
    }

    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override
    {
        return Typography::interSemiBold(juce::jlimit(10.5f, 12.5f, static_cast<float>(buttonHeight) * 0.40f), 0.02f);
    }

    juce::Label* createSliderTextBox(juce::Slider& slider) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox(slider);
        l->setFont(Typography::interSemiBold(11.5f, 0.03f));
        l->setJustificationType(juce::Justification::centred);
        return l;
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
        g.strokePath(bgArc, juce::PathStrokeType(2.8f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // Active value arc: Naranja Señal (#F97316)
        if (sliderPosProportional > 0.001f)
        {
            juce::Path valArc;
            valArc.addCentredArc(cx, cy, arcRadius, arcRadius, 0.0f, rotaryStartAngle, angle, true);
            g.setColour(Colors::accentOrange);
            g.strokePath(valArc, juce::PathStrokeType(3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // Flat matte 2D dial body (#1D2432) with crisp 1 px border (#2B3548)
        const float knobR = radius - 10.0f;
        g.setColour(Colors::bgControl);
        g.fillEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

        g.setColour(slider.isMouseOverOrDragging() ? Colors::accentCyan : Colors::border);
        g.drawEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f);

        // Minimalist pointer needle ("aguja" in Naranja Señal #F97316)
        const float innerR = knobR * 0.22f;
        const float outerR = knobR * 0.78f;
        const float sinA = std::sin(angle);
        const float cosA = std::cos(angle);
        g.setColour(Colors::accentOrange);
        g.drawLine(cx + sinA * innerR, cy - cosA * innerR,
                   cx + sinA * outerR, cy - cosA * outerR, 2.2f);
    }

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& backgroundColour,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        const bool isOn = button.getToggleState();

        auto fill = isOn ? Colors::bgControl.interpolatedWith(Colors::accentOrange, 0.14f) : backgroundColour;
        if (shouldDrawButtonAsDown)
            fill = fill.brighter(0.10f);
        else if (shouldDrawButtonAsHighlighted)
            fill = fill.brighter(0.05f);

        g.setColour(fill);
        g.fillRoundedRectangle(bounds, 5.0f);

        // 1 px flat hairline border (#F97316 when active, #2B3548 default, #38BDF8 hover)
        if (isOn)
            g.setColour(Colors::accentOrange);
        else
            g.setColour(shouldDrawButtonAsHighlighted ? Colors::accentCyan.withAlpha(0.75f) : Colors::border);

        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
    }
};

} // namespace donkey
