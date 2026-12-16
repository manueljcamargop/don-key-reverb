#pragma once

#include <juce_gui_basics/juce_gui_basics.h>
#include "LookAndFeel.h"

namespace donkey
{

class EnvelopeVisualizer : public juce::Component
{
public:
    void setParameters(float inputDb,
                       float preDelayMs,
                       float decaySec,
                       float dampingPct,
                       float dryWetPct,
                       float outputDb,
                       float erDensity,
                       float wetActivity)
    {
        inDb = inputDb;
        pdMs = preDelayMs;
        decay = decaySec;
        damp = dampingPct;
        mix = dryWetPct;
        outDb = outputDb;
        erSpread = erDensity;
        activity = juce::jlimit(0.0f, 1.0f, wetActivity);
        repaint();
    }

    void setPedagogicalHint(const juce::String& title, const juce::String& description)
    {
        hintTitle = title;
        hintBody = description;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const auto bounds = getLocalBounds().toFloat();
        juce::ColourGradient outerGrad(Colors::panelInset, bounds.getX(), bounds.getY(),
                                       Colors::readoutBg, bounds.getX(), bounds.getBottom(), false);
        g.setGradientFill(outerGrad);
        g.fillRoundedRectangle(bounds, 6.0f);
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 6.0f, 1.0f);

        auto area = bounds.reduced(12.0f, 10.0f);

        // Header (split left/right so titles never overlap at narrower widths)
        auto headerArea = area.removeFromTop(22.0f);
        auto statsArea = headerArea.removeFromRight(216.0f);
        g.setColour(Colors::textPrimary);
        g.setFont(Typography::montserratBold(11.5f, 0.04f));
        g.drawFittedText(juce::String::fromUTF8("VENTANA TÉCNICA VISUAL  |  RESPUESTA AL IMPULSO (IR)"),
                         headerArea.toNearestInt(), juce::Justification::centredLeft, 1);

        g.setColour(Colors::vuBgLight);
        g.setFont(Typography::interSemiBold(11.0f, 0.02f));
        g.drawText("Pre-Delay: " + juce::String(pdMs, 0) + " ms  |  RT60: " + juce::String(decay, 2) + " s",
                   statsArea, juce::Justification::centredRight);

        // Pedagogical hint bar at bottom (carcasa #16202a / lectura #11161d)
        auto hintArea = area.removeFromBottom(38.0f);
        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(hintArea, 5.0f);
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(hintArea, 5.0f, 1.0f);

        auto hintText = hintArea.reduced(10.0f, 4.0f);
        g.setColour(Colors::knobIndicatorAccent);
        g.setFont(Typography::interSemiBold(11.0f, 0.02f));
        g.drawText(hintTitle, hintText.removeFromTop(15.0f), juce::Justification::centredLeft);
        g.setColour(Colors::textSecondary);
        g.setFont(Typography::interRegular(10.5f));
        g.drawFittedText(hintBody, hintText.toNearestInt(), juce::Justification::centredLeft, 2);

        area.removeFromBottom(6.0f);
        area.removeFromTop(4.0f);

        // Pantalla empotrada de visualización (#11161d) con reflejo sutil superior
        const auto plot = area;
        g.setColour(Colors::readoutBg);
        g.fillRoundedRectangle(plot, 5.0f);
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(plot, 5.0f, 1.0f);

        const float padL = 14.0f;
        const float padR = 14.0f;
        const float padT = 15.0f;
        const float padB = 19.0f;
        const auto graph = plot.reduced(0.0f).withTrimmedLeft(padL).withTrimmedRight(padR)
                               .withTrimmedTop(padT).withTrimmedBottom(padB);

        const float gx = graph.getX();
        const float gy = graph.getY();
        const float gw = graph.getWidth();
        const float gh = graph.getHeight();
        const float baseY = graph.getBottom();

        // Time window adapts dynamically so both Pre-Delay and Decay are clearly visible
        const float totalTimeMs = juce::jmax(1200.0f, pdMs + decay * 1000.0f * 1.15f);
        auto timeToX = [&](float ms) {
            return gx + juce::jlimit(0.0f, 1.0f, ms / totalTimeMs) * gw;
        };

        // Líneas de cuadrícula (#5c7d99 al 22% / 38%)
        g.setColour(Colors::borderDivider.withAlpha(0.35f));
        for (int i = 1; i <= 4; ++i)
        {
            const float yLine = gy + gh * (static_cast<float>(i) / 4.0f);
            g.drawHorizontalLine(static_cast<int>(yLine), gx, graph.getRight());
        }

        // Time axis labels
        g.setFont(Typography::interRegular(9.5f, 0.02f));
        for (int i = 0; i <= 4; ++i)
        {
            const float tMs = totalTimeMs * (static_cast<float>(i) / 4.0f);
            const float xPos = gx + gw * (static_cast<float>(i) / 4.0f);
            g.setColour(Colors::borderDivider.withAlpha(0.55f));
            g.drawVerticalLine(static_cast<int>(xPos), gy, baseY);
            const juce::String label = (tMs >= 1000.0f)
                ? juce::String(tMs / 1000.0f, 1) + "s"
                : juce::String(static_cast<int>(tMs)) + "ms";
            g.setColour(Colors::textSecondary);
            g.drawText(label, static_cast<int>(xPos) - 18, static_cast<int>(baseY) + 3, 36, 14, juce::Justification::centred);
        }

        const float inFactor = juce::jlimit(0.25f, 1.25f, juce::Decibels::decibelsToGain(inDb) * 0.75f);
        const float outFactor = juce::jlimit(0.25f, 1.25f, juce::Decibels::decibelsToGain(outDb));
        const float dryAmp = juce::jlimit(0.08f, 1.0f, (1.0f - mix * 0.01f) * inFactor * outFactor);
        const float wetAmp = juce::jlimit(0.06f, 1.0f, (mix * 0.01f) * inFactor * outFactor * (0.85f + 0.35f * activity));

        // 1. Pre-Delay Gap Shading
        const float xDry = timeToX(0.0f);
        const float xPdEnd = timeToX(pdMs);
        if (pdMs >= 2.0f)
        {
            g.setColour(Colors::knobIndicatorAccent.withAlpha(0.14f));
            g.fillRect(xDry, gy, juce::jmax(2.0f, xPdEnd - xDry), gh);

            g.setColour(Colors::knobIndicatorAccent);
            g.drawLine(xDry, gy + 8.0f, xPdEnd, gy + 8.0f, 1.5f);
            g.setFont(Typography::interSemiBold(9.5f, 0.02f));
            if (xPdEnd - xDry > 42.0f)
                g.drawText(juce::String(pdMs, 0) + " ms", static_cast<int>(xDry), static_cast<int>(gy) - 13,
                           static_cast<int>(xPdEnd - xDry), 14, juce::Justification::centred);
        }

        // 2. Decay Tail Curve (exponential RT60 envelope)
        juce::Path tailPath;
        juce::Path tailFill;
        const float tailStartMs = pdMs + 18.0f;
        const float tailStartX = timeToX(tailStartMs);
        tailFill.startNewSubPath(tailStartX, baseY);

        const int numPts = 120;
        for (int i = 0; i <= numPts; ++i)
        {
            const float frac = static_cast<float>(i) / static_cast<float>(numPts);
            const float tMs = tailStartMs + frac * juce::jmax(50.0f, totalTimeMs - tailStartMs);
            const float elapsedSec = (tMs - tailStartMs) * 0.001f;
            // RT60 exponential decay: -60 dB at t = decaySec -> exp(-6.907755 * t / decay)
            const float env = std::exp(-6.907755f * elapsedSec / juce::jmax(0.2f, decay));
            const float yVal = baseY - (env * wetAmp * gh * 0.85f);
            const float xPos = timeToX(tMs);

            if (i == 0)
                tailPath.startNewSubPath(xPos, yVal);
            else
                tailPath.lineTo(xPos, yVal);

            tailFill.lineTo(xPos, yVal);
        }
        tailFill.lineTo(graph.getRight(), baseY);
        tailFill.closeSubPath();

        // Curva de Decay en cálido #f2c572 -> #e07a3f según absorción
        const auto tailColor = Colors::vuBgLight.interpolatedWith(Colors::knobIndicatorAccent, damp * 0.0085f);
        juce::ColourGradient fillGrad(tailColor.withAlpha(0.32f), tailStartX, gy,
                                      tailColor.withAlpha(0.02f), graph.getRight(), baseY, false);
        g.setGradientFill(fillGrad);
        g.fillPath(tailFill);

        g.setColour(tailColor);
        g.strokePath(tailPath, juce::PathStrokeType(2.0f));

        // 3. Early Reflections discrete impulses (#e07a3f)
        static constexpr float erOffsets[6] = { 4.3f, 11.7f, 19.1f, 28.5f, 39.2f, 52.8f };
        static constexpr float erHeights[6] = { 0.72f, 0.58f, 0.45f, 0.35f, 0.26f, 0.18f };
        const float erScale = 0.35f + 0.65f * erSpread;
        g.setColour(Colors::knobIndicatorAccent.withAlpha(0.92f));
        for (int i = 0; i < 6; ++i)
        {
            const float ex = timeToX(pdMs + erOffsets[i] * erScale);
            const float eh = erHeights[i] * wetAmp * gh * 0.82f;
            g.drawLine(ex, baseY, ex, baseY - eh, 2.0f);
        }

        // 4. Direct Dry Signal Impulse at t = 0 (#e8ecf0)
        const float dryH = dryAmp * gh * 0.92f;
        g.setColour(Colors::textPrimary);
        g.drawLine(xDry, baseY, xDry, baseY - dryH, 3.0f);
        g.fillEllipse(xDry - 3.5f, baseY - dryH - 3.5f, 7.0f, 7.0f);

        // Legend pills inside top-right of graph
        g.setFont(Typography::interSemiBold(9.5f, 0.04f));
        g.setColour(Colors::textPrimary);
        g.drawText("DRY", static_cast<int>(graph.getRight()) - 205, static_cast<int>(gy) + 2, 35, 14, juce::Justification::centredRight);
        g.setColour(Colors::knobIndicatorAccent);
        g.drawText("PRE-DELAY / ER", static_cast<int>(graph.getRight()) - 165, static_cast<int>(gy) + 2, 95, 14, juce::Justification::centredRight);
        g.setColour(tailColor);
        g.drawText("COLA (DECAY)", static_cast<int>(graph.getRight()) - 68, static_cast<int>(gy) + 2, 68, 14, juce::Justification::centredRight);

        // Brillo sutil de cristal en la mitad superior de la pantalla
        const auto glassHalf = plot.reduced(1.0f).withHeight(plot.getHeight() * 0.45f);
        juce::ColourGradient glass(juce::Colours::white.withAlpha(0.05f), glassHalf.getX(), glassHalf.getY(),
                                   juce::Colours::transparentWhite, glassHalf.getX(), glassHalf.getBottom(), false);
        g.setGradientFill(glass);
        g.fillRoundedRectangle(glassHalf, 4.0f);
    }

private:
    float inDb = 0.0f;
    float pdMs = 48.0f;
    float decay = 5.8f;
    float damp = 38.0f;
    float mix = 42.0f;
    float outDb = 0.0f;
    float erSpread = 0.8f;
    float activity = 0.0f;

    juce::String hintTitle = juce::String::fromUTF8("Guía Pedagógica");
    juce::String hintBody = juce::String::fromUTF8("Mueve cualquier perilla o selecciona un espacio para ver cómo cambian el Pre-Delay, las reflexiones y la cola de Decay.");
};

} // namespace donkey
