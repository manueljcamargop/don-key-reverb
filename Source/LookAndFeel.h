#pragma once

#include <array>
#include <cmath>
#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

namespace donkey
{

namespace Colors
{
    // Paleta oficial: Don - Key Audio (Classic Rack Hardware)
    // 1. Fondos y Chasis
    inline const juce::Colour bgCanvas            = juce::Colour(0xFF121212); // --bg-canvas
    inline const juce::Colour chassisPrimary      = juce::Colour(0xFF3B5D7A); // --chassis-primary (Azul Pultec Clásico)
    inline const juce::Colour chassisHighlight    = juce::Colour(0xFF4D7496); // --chassis-highlight (bisel superior iluminado)
    inline const juce::Colour chassisDarkEdge     = juce::Colour(0xFF1E3244); // --chassis-dark-edge (sombra inferior y viñeteado)
    inline const juce::Colour panelInset          = juce::Colour(0xFF16202A); // --panel-inset (marcos y huecos empotrados)

    // 2. Controles y Perillas
    inline const juce::Colour knobBody            = juce::Colour(0xFF1A1A1A); // --knob-body
    inline const juce::Colour knobCap             = juce::Colour(0xFF262626); // --knob-cap
    inline const juce::Colour knobIndicatorMain   = juce::Colour(0xFFE8ECF0); // --knob-indicator-main
    inline const juce::Colour knobIndicatorAccent = juce::Colour(0xFFE07A3F); // --knob-indicator-accent
    inline const juce::Colour buttonSurface       = juce::Colour(0xFF23272E); // --button-surface
    inline const juce::Colour readoutBg           = juce::Colour(0xFF11161D); // --readout-bg

    // 3. Medición y Estados
    inline const juce::Colour vuBgLight           = juce::Colour(0xFFF2C572); // --vu-bg-light
    inline const juce::Colour vuBgShadow          = juce::Colour(0xFFC9963E); // --vu-bg-shadow
    inline const juce::Colour vuNeedle            = juce::Colour(0xFF1C1C1C); // --vu-needle
    inline const juce::Colour vuDanger            = juce::Colour(0xFFD93829); // --vu-danger
    inline const juce::Colour ledPowerOn          = juce::Colour(0xFFFF4D36); // --led-power-on

    // 4. Tipografía y Líneas
    inline const juce::Colour textPrimary         = juce::Colour(0xFFE8ECF0); // --text-primary
    inline const juce::Colour textSecondary       = juce::Colour(0xFFB0BECA); // --text-secondary
    inline const juce::Colour borderDivider       = juce::Colour(0xFF5C7D99).withAlpha(0.45f); // rgba(92, 125, 153, 0.45)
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

namespace HardwareUI
{
    inline void drawBrushedChassis(juce::Graphics& g, juce::Rectangle<float> bounds, float cornerRadius = 6.0f)
    {
        // 1. Degradado vertical metálico Azul Pultec Clásico (#4d7496 -> #3b5d7a -> #1e3244)
        juce::ColourGradient metalGrad(Colors::chassisHighlight, bounds.getX(), bounds.getY(),
                                       Colors::chassisDarkEdge, bounds.getX(), bounds.getBottom(), false);
        metalGrad.addColour(0.32, Colors::chassisPrimary);
        metalGrad.addColour(0.75, Colors::chassisPrimary.interpolatedWith(Colors::chassisDarkEdge, 0.45f));
        g.setGradientFill(metalGrad);
        g.fillRoundedRectangle(bounds, cornerRadius);

        // 2. Grano metálico horizontal sutil (blanco al 3%)
        {
            juce::Graphics::ScopedSaveState clipState(g);
            juce::Path clip;
            clip.addRoundedRectangle(bounds, cornerRadius);
            g.reduceClipRegion(clip);

            g.setColour(juce::Colours::white.withAlpha(0.03f));
            for (float y = bounds.getY() + 2.0f; y < bounds.getBottom(); y += 2.0f)
                g.fillRect(bounds.getX(), y, bounds.getWidth(), 1.0f);

            // Sutil viñeteado en los bordes laterales
            juce::ColourGradient vignetteH(Colors::chassisDarkEdge.withAlpha(0.35f), bounds.getX(), bounds.getCentreY(),
                                           Colors::chassisDarkEdge.withAlpha(0.35f), bounds.getRight(), bounds.getCentreY(), false);
            vignetteH.addColour(0.10, juce::Colours::transparentBlack);
            vignetteH.addColour(0.90, juce::Colours::transparentBlack);
            g.setGradientFill(vignetteH);
            g.fillRect(bounds);

            // Luz en el borde superior y sombra en el inferior
            g.setColour(juce::Colours::white.withAlpha(0.22f));
            g.fillRect(bounds.getX() + 1.0f, bounds.getY() + 1.0f, bounds.getWidth() - 2.0f, 1.0f);

            g.setColour(Colors::chassisDarkEdge.withAlpha(0.85f));
            g.fillRect(bounds.getX() + 1.0f, bounds.getBottom() - 2.0f, bounds.getWidth() - 2.0f, 1.5f);
        }

        // 3. Marco perimetral fino
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(bounds.reduced(0.5f), cornerRadius, 1.0f);
    }

    inline void drawRackScrew(juce::Graphics& g, float cx, float cy, float radius = 6.0f)
    {
        // Hueco / sombra alrededor del tornillo
        g.setColour(juce::Colours::black.withAlpha(0.55f));
        g.fillEllipse(cx - radius - 1.2f, cy - radius - 0.6f, (radius + 1.2f) * 2.0f, (radius + 1.2f) * 2.0f);

        // Cabeza metálica biselada
        juce::ColourGradient headGrad(juce::Colour(0xFF9FB0BF), cx - radius * 0.5f, cy - radius * 0.7f,
                                      juce::Colour(0xFF2B3844), cx + radius * 0.7f, cy + radius * 0.7f, false);
        g.setGradientFill(headGrad);
        g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

        g.setColour(juce::Colours::black.withAlpha(0.6f));
        g.drawEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f, 0.8f);

        // Ranura Phillips sutil inclinada
        const float slotLen = radius * 0.62f;
        const float angle = 0.42f;
        const float dx1 = std::cos(angle) * slotLen;
        const float dy1 = std::sin(angle) * slotLen;
        const float dx2 = -std::sin(angle) * slotLen * 0.85f;
        const float dy2 = std::cos(angle) * slotLen * 0.85f;

        g.setColour(juce::Colour(0xFF14181D));
        g.drawLine(cx - dx1, cy - dy1, cx + dx1, cy + dy1, 1.6f);
        g.drawLine(cx - dx2, cy - dy2, cx + dx2, cy + dy2, 1.4f);
    }

    inline void drawDonKeyWingsLogo(juce::Graphics& g, juce::Rectangle<float> bounds)
    {
        // Logo pequeño Don - Key AUDIO: alas de barras verticales en #e07a3f, #f2c572 y #e8ecf0
        static constexpr std::array<float, 15> barTopFrac = {
            0.06f, 0.04f, 0.10f, 0.20f, 0.34f, 0.50f, 0.64f, 0.70f,
            0.64f, 0.50f, 0.34f, 0.20f, 0.10f, 0.04f, 0.06f
        };
        static constexpr std::array<float, 15> barBottomFrac = {
            0.34f, 0.52f, 0.68f, 0.82f, 0.96f, 0.96f, 0.96f, 0.96f,
            0.96f, 0.96f, 0.96f, 0.82f, 0.68f, 0.52f, 0.34f
        };

        const auto area = bounds.reduced(1.0f);
        const float nBars = static_cast<float>(barTopFrac.size());
        const float stepX = area.getWidth() / nBars;
        const float barW = juce::jmax(1.3f, stepX * 0.62f);

        for (size_t i = 0; i < barTopFrac.size(); ++i)
        {
            const float x = area.getX() + static_cast<float>(i) * stepX + (stepX - barW) * 0.5f;
            const float yTop = area.getY() + barTopFrac[i] * area.getHeight();
            const float yBot = area.getY() + barBottomFrac[i] * area.getHeight();
            const float h = juce::jmax(2.0f, yBot - yTop);

            juce::Colour c = Colors::knobIndicatorMain; // #e8ecf0 centro
            if (i <= 4)
                c = Colors::knobIndicatorAccent;        // #e07a3f ala izquierda
            else if (i >= 10)
                c = Colors::vuBgLight;                  // #f2c572 ala derecha
            else if (i == 5 || i == 9)
                c = (i == 5)
                    ? Colors::knobIndicatorAccent.interpolatedWith(Colors::knobIndicatorMain, 0.55f)
                    : Colors::vuBgLight.interpolatedWith(Colors::knobIndicatorMain, 0.55f);

            g.setColour(c);
            g.fillRoundedRectangle(x, yTop, barW, h, barW * 0.45f);
        }
    }

    inline void drawPilotLed(juce::Graphics& g, float cx, float cy, float radius, bool isOn)
    {
        // Bisel empotrado oscuro (#16202a)
        g.setColour(Colors::panelInset);
        g.fillEllipse(cx - radius - 2.0f, cy - radius - 2.0f, (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f);
        g.setColour(Colors::borderDivider);
        g.drawEllipse(cx - radius - 2.0f, cy - radius - 2.0f, (radius + 2.0f) * 2.0f, (radius + 2.0f) * 2.0f, 0.8f);

        if (isOn)
        {
            // Brillo sutil del LED rojo (#ff4d36)
            juce::ColourGradient halo(Colors::ledPowerOn.withAlpha(0.55f), cx, cy,
                                      juce::Colours::transparentBlack, cx + radius * 2.8f, cy, true);
            g.setGradientFill(halo);
            g.fillEllipse(cx - radius * 2.8f, cy - radius * 2.8f, radius * 5.6f, radius * 5.6f);

            juce::ColourGradient bulb(juce::Colour(0xFFFFA89B), cx - radius * 0.3f, cy - radius * 0.3f,
                                      Colors::ledPowerOn.darker(0.35f), cx + radius * 0.6f, cy + radius * 0.6f, true);
            g.setGradientFill(bulb);
            g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);

            g.setColour(juce::Colours::white.withAlpha(0.75f));
            g.fillEllipse(cx - radius * 0.45f, cy - radius * 0.45f, radius * 0.45f, radius * 0.45f);
        }
        else
        {
            g.setColour(Colors::ledPowerOn.darker(0.78f));
            g.fillEllipse(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f);
        }
    }
}

class DonKeyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    DonKeyLookAndFeel()
    {
        setColour(juce::ResizableWindow::backgroundColourId, Colors::bgCanvas);
        setColour(juce::Label::textColourId, Colors::textPrimary);
        setColour(juce::TextButton::buttonColourId, Colors::buttonSurface);
        setColour(juce::TextButton::buttonOnColourId, Colors::buttonSurface);
        setColour(juce::TextButton::textColourOffId, Colors::textSecondary);
        setColour(juce::TextButton::textColourOnId, Colors::textPrimary);
        setColour(juce::ComboBox::backgroundColourId, Colors::buttonSurface);
        setColour(juce::ComboBox::textColourId, Colors::textPrimary);
        setColour(juce::ComboBox::outlineColourId, Colors::borderDivider);
        setColour(juce::Slider::textBoxBackgroundColourId, Colors::readoutBg);
        setColour(juce::Slider::textBoxTextColourId, Colors::textPrimary);
        setColour(juce::Slider::textBoxOutlineColourId, Colors::borderDivider);
    }

    juce::Font getTextButtonFont(juce::TextButton&, int buttonHeight) override
    {
        return Typography::interSemiBold(juce::jlimit(10.0f, 12.0f, static_cast<float>(buttonHeight) * 0.38f), 0.03f);
    }

    juce::Label* createSliderTextBox(juce::Slider& slider) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox(slider);
        l->setFont(Typography::interSemiBold(11.0f, 0.03f));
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
                                                   static_cast<float>(width), static_cast<float>(height)).reduced(4.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const float cx = bounds.getCentreX();
        const float cy = bounds.getCentreY() + 1.0f;
        const float angle = rotaryStartAngle + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);

        // 1. Marcas de escala (extremos #e07a3f, centro a las 12 en #f2c572, resto #e8ecf0)
        constexpr int numTicks = 11;
        const float tickInner = radius - 7.5f;
        const float tickOuter = radius - 2.0f;
        for (int i = 0; i < numTicks; ++i)
        {
            const float frac = static_cast<float>(i) / static_cast<float>(numTicks - 1);
            const float ta = rotaryStartAngle + frac * (rotaryEndAngle - rotaryStartAngle);
            const float sinT = std::sin(ta);
            const float cosT = std::cos(ta);

            const bool isExtreme = (i == 0 || i == numTicks - 1);
            const bool isCenter = (i == (numTicks - 1) / 2);

            juce::Colour tickCol = Colors::knobIndicatorMain.withAlpha(0.75f);
            float tickW = 1.2f;
            float outerR = tickOuter - 0.8f;
            if (isExtreme)
            {
                tickCol = Colors::knobIndicatorAccent;
                tickW = 1.7f;
                outerR = tickOuter;
            }
            else if (isCenter)
            {
                tickCol = Colors::vuBgLight;
                tickW = 1.7f;
                outerR = tickOuter;
            }

            g.setColour(tickCol);
            g.drawLine(cx + sinT * tickInner, cy - cosT * tickInner,
                       cx + sinT * outerR, cy - cosT * outerR, tickW);
        }

        // 2. Sombra suave sobre el chasis
        const float knobR = juce::jmax(12.0f, radius - 10.5f);
        g.setColour(juce::Colours::black.withAlpha(0.45f));
        g.fillEllipse(cx - knobR - 1.5f, cy - knobR + 2.5f, (knobR + 1.5f) * 2.0f, (knobR + 1.5f) * 2.0f);

        // 3. Faldón negro estriado/acanalado (#1a1a1a)
        g.setColour(Colors::knobBody);
        g.fillEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f);

        constexpr int numFlutes = 16;
        for (int i = 0; i < numFlutes; ++i)
        {
            const float fa = angle + (static_cast<float>(i) / static_cast<float>(numFlutes)) * juce::MathConstants<float>::twoPi;
            const float fx = cx + std::sin(fa) * (knobR - 1.8f);
            const float fy = cy - std::cos(fa) * (knobR - 1.8f);
            g.setColour(juce::Colours::black.withAlpha(0.7f));
            g.fillEllipse(fx - 1.5f, fy - 1.5f, 3.0f, 3.0f);
        }

        g.setColour(slider.isMouseOverOrDragging() ? Colors::vuBgLight.withAlpha(0.75f) : Colors::borderDivider);
        g.drawEllipse(cx - knobR, cy - knobR, knobR * 2.0f, knobR * 2.0f, 1.0f);

        // 4. Domo satinado (#262626) + inserto central mecanizado oscuro
        const float capR = knobR * 0.77f;
        juce::ColourGradient capGrad(Colors::knobCap.brighter(0.14f), cx - capR * 0.4f, cy - capR * 0.8f,
                                     Colors::knobBody, cx + capR * 0.5f, cy + capR * 0.8f, false);
        g.setGradientFill(capGrad);
        g.fillEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f);

        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawEllipse(cx - capR, cy - capR, capR * 2.0f, capR * 2.0f, 0.8f);

        if (capR >= 16.0f)
        {
            const float innerR = capR * 0.48f;
            juce::ColourGradient insertGrad(Colors::knobBody, cx, cy - innerR,
                                            Colors::knobCap, cx, cy + innerR, false);
            g.setGradientFill(insertGrad);
            g.fillEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f);
            g.setColour(juce::Colours::white.withAlpha(0.08f));
            g.drawEllipse(cx - innerR, cy - innerR, innerR * 2.0f, innerR * 2.0f, 0.7f);
        }

        // 5. Puntero #e8ecf0 con punta #e07a3f y sombra grabada
        const float sinA = std::sin(angle);
        const float cosA = std::cos(angle);
        const float ptrStart = capR * 0.24f;
        const float ptrMid = knobR * 0.64f;
        const float ptrTip = knobR * 0.90f;

        // Sombra grabada del puntero
        g.setColour(juce::Colours::black.withAlpha(0.75f));
        g.drawLine(cx + sinA * ptrStart + 1.0f, cy - cosA * ptrStart + 1.2f,
                   cx + sinA * ptrTip + 1.0f, cy - cosA * ptrTip + 1.2f, 2.6f);

        // Cuerpo del puntero (#e8ecf0)
        g.setColour(Colors::knobIndicatorMain);
        g.drawLine(cx + sinA * ptrStart, cy - cosA * ptrStart,
                   cx + sinA * ptrMid, cy - cosA * ptrMid, 2.2f);

        // Punta acentuada (#e07a3f)
        g.setColour(Colors::knobIndicatorAccent);
        g.drawLine(cx + sinA * ptrMid, cy - cosA * ptrMid,
                   cx + sinA * ptrTip, cy - cosA * ptrTip, 2.4f);
    }

    void drawButtonBackground(juce::Graphics& g,
                              juce::Button& button,
                              const juce::Colour& /*backgroundColour*/,
                              bool shouldDrawButtonAsHighlighted,
                              bool shouldDrawButtonAsDown) override
    {
        // Carcasa empotrada #16202a con cuerpo #23272e, reflejo superior sutil y borde --border-divider
        auto outer = button.getLocalBounds().toFloat().reduced(0.5f);
        const bool isOn = button.getToggleState();

        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(outer, 5.0f);

        auto inner = outer.reduced(1.5f);
        auto fill = Colors::buttonSurface;
        if (shouldDrawButtonAsDown)
            fill = fill.darker(0.15f);
        else if (shouldDrawButtonAsHighlighted)
            fill = fill.brighter(0.08f);

        g.setColour(fill);
        g.fillRoundedRectangle(inner, 3.8f);

        // Reflejo superior sutil
        g.setColour(juce::Colours::white.withAlpha(shouldDrawButtonAsDown ? 0.04f : 0.11f));
        g.drawHorizontalLine(static_cast<int>(inner.getY()) + 1, inner.getX() + 2.0f, inner.getRight() - 2.0f);

        // Estado activo con barra LED integrada (#e07a3f -> #f2c572) manteniendo botón oscuro
        if (isOn)
        {
            const float ledW = juce::jmin(22.0f, inner.getWidth() * 0.42f);
            const auto ledRect = juce::Rectangle<float>(inner.getCentreX() - ledW * 0.5f, inner.getBottom() - 3.6f, ledW, 2.2f);

            g.setColour(Colors::knobIndicatorAccent.withAlpha(0.30f));
            g.fillRoundedRectangle(ledRect.expanded(2.0f, 1.0f), 2.0f);

            juce::ColourGradient ledGrad(Colors::knobIndicatorAccent, ledRect.getX(), ledRect.getY(),
                                         Colors::vuBgLight, ledRect.getRight(), ledRect.getY(), false);
            g.setGradientFill(ledGrad);
            g.fillRoundedRectangle(ledRect, 1.1f);
        }

        g.setColour(isOn ? Colors::knobIndicatorAccent.withAlpha(0.75f)
                         : (shouldDrawButtonAsHighlighted ? Colors::vuBgLight.withAlpha(0.60f) : Colors::borderDivider));
        g.drawRoundedRectangle(outer, 5.0f, 1.0f);
    }

    void drawComboBox(juce::Graphics& g, int width, int height, bool isButtonDown,
                      int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                      juce::ComboBox& box) override
    {
        auto outer = juce::Rectangle<float>(0.0f, 0.0f, static_cast<float>(width), static_cast<float>(height)).reduced(0.5f);
        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(outer, 5.0f);

        auto inner = outer.reduced(1.5f);
        g.setColour(isButtonDown ? Colors::buttonSurface.darker(0.12f) : Colors::buttonSurface);
        g.fillRoundedRectangle(inner, 3.8f);

        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawHorizontalLine(static_cast<int>(inner.getY()) + 1, inner.getX() + 2.0f, inner.getRight() - 2.0f);

        g.setColour(box.hasKeyboardFocus(false) ? Colors::knobIndicatorAccent : Colors::borderDivider);
        g.drawRoundedRectangle(outer, 5.0f, 1.0f);

        // Flecha del selector
        const float arrowX = static_cast<float>(width) - 16.0f;
        const float arrowY = static_cast<float>(height) * 0.5f;
        juce::Path arrow;
        arrow.addTriangle(arrowX - 4.0f, arrowY - 2.0f, arrowX + 4.0f, arrowY - 2.0f, arrowX, arrowY + 3.0f);
        g.setColour(Colors::textSecondary);
        g.fillPath(arrow);
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& button,
                          bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override
    {
        auto bounds = button.getLocalBounds().toFloat().reduced(0.5f);
        const bool isOn = button.getToggleState();

        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(bounds, 5.0f);

        auto inner = bounds.reduced(1.5f);
        g.setColour(shouldDrawButtonAsDown ? Colors::buttonSurface.darker(0.12f)
                                           : (shouldDrawButtonAsHighlighted ? Colors::buttonSurface.brighter(0.06f) : Colors::buttonSurface));
        g.fillRoundedRectangle(inner, 3.8f);
        g.setColour(juce::Colours::white.withAlpha(0.10f));
        g.drawHorizontalLine(static_cast<int>(inner.getY()) + 1, inner.getX() + 2.0f, inner.getRight() - 2.0f);

        HardwareUI::drawPilotLed(g, inner.getX() + 12.0f, inner.getCentreY(), 3.8f, isOn);

        g.setColour(isOn ? Colors::textPrimary : Colors::textSecondary);
        g.setFont(Typography::interSemiBold(11.0f, 0.04f));
        g.drawText(button.getButtonText(), inner.withTrimmedLeft(22.0f), juce::Justification::centredLeft);

        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(bounds, 5.0f, 1.0f);
    }
};

} // namespace donkey
