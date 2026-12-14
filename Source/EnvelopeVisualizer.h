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
        g.setColour(Colors::bgPanel);
        g.fillRoundedRectangle(bounds, 10.0f);
        g.setColour(Colors::border);
        g.drawRoundedRectangle(bounds.reduced(0.5f), 10.0f, 1.0f);

        auto area = bounds.reduced(12.0f, 10.0f);

        // Header
        auto headerArea = area.removeFromTop(22.0f);
        g.setColour(Colors::textPrimary);
        g.setFont(juce::FontOptions(13.0f, juce::Font::bold));
        g.drawText("VENTANA TECNICA VISUAL  |  RESPUESTA AL IMPULSO (IR)", headerArea, juce::Justification::centredLeft);

        g.setColour(Colors::accentCyan);
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText("Pre-Delay: " + juce::String(pdMs, 0) + " ms   |   RT60: " + juce::String(decay, 2) + " s",
                   headerArea, juce::Justification::centredRight);

        // Pedagogical hint bar at bottom
        auto hintArea = area.removeFromBottom(42.0f);
        g.setColour(Colors::bgCard);
        g.fillRoundedRectangle(hintArea, 6.0f);
        g.setColour(Colors::border);
        g.drawRoundedRectangle(hintArea, 6.0f, 1.0f);

        auto hintText = hintArea.reduced(10.0f, 4.0f);
        g.setColour(Colors::accentOrange);
        g.setFont(juce::FontOptions(11.5f, juce::Font::bold));
        g.drawText(hintTitle, hintText.removeFromTop(15.0f), juce::Justification::centredLeft);
        g.setColour(Colors::textMuted);
        g.setFont(juce::FontOptions(11.0f));
        g.drawFittedText(hintBody, hintText.toNearestInt(), juce::Justification::centredLeft, 2);

        area.removeFromBottom(6.0f);
        area.removeFromTop(4.0f);

        // Plot box
        const auto plot = area;
        g.setColour(Colors::bgDark);
        g.fillRoundedRectangle(plot, 6.0f);
        g.setColour(Colors::border.withAlpha(0.7f));
        g.drawRoundedRectangle(plot, 6.0f, 1.0f);

        const float padL = 14.0f;
        const float padR = 14.0f;
        const float padT = 18.0f;
        const float padB = 22.0f;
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

        // Subtle grid lines
        g.setColour(Colors::border.withAlpha(0.35f));
        for (int i = 1; i <= 4; ++i)
        {
            const float yLine = gy + gh * (static_cast<float>(i) / 4.0f);
            g.drawHorizontalLine(static_cast<int>(yLine), gx, graph.getRight());
        }

        // Time axis labels
        g.setColour(Colors::textMuted.withAlpha(0.8f));
        g.setFont(juce::FontOptions(10.0f));
        for (int i = 0; i <= 4; ++i)
        {
            const float tMs = totalTimeMs * (static_cast<float>(i) / 4.0f);
            const float xPos = gx + gw * (static_cast<float>(i) / 4.0f);
            g.drawVerticalLine(static_cast<int>(xPos), gy, baseY);
            const juce::String label = (tMs >= 1000.0f)
                ? juce::String(tMs / 1000.0f, 1) + "s"
                : juce::String(static_cast<int>(tMs)) + "ms";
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
            g.setColour(Colors::accentOrange.withAlpha(0.14f));
            g.fillRect(xDry, gy, juce::jmax(2.0f, xPdEnd - xDry), gh);

            g.setColour(Colors::accentOrange);
            g.drawLine(xDry, gy + 8.0f, xPdEnd, gy + 8.0f, 1.5f);
            g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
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

        // Brightness of tail shifts with Absorcion (damping)
        const auto tailColor = Colors::accentCyan.interpolatedWith(Colors::accentOrange, damp * 0.0055f);
        juce::ColourGradient fillGrad(tailColor.withAlpha(0.38f), tailStartX, gy,
                                      tailColor.withAlpha(0.03f), graph.getRight(), baseY, false);
        g.setGradientFill(fillGrad);
        g.fillPath(tailFill);

        g.setColour(tailColor);
        g.strokePath(tailPath, juce::PathStrokeType(2.2f));

        // 3. Early Reflections discrete impulses
        static constexpr float erOffsets[6] = { 4.3f, 11.7f, 19.1f, 28.5f, 39.2f, 52.8f };
        static constexpr float erHeights[6] = { 0.72f, 0.58f, 0.45f, 0.35f, 0.26f, 0.18f };
        const float erScale = 0.35f + 0.65f * erSpread;
        g.setColour(Colors::accentOrange.withAlpha(0.9f));
        for (int i = 0; i < 6; ++i)
        {
            const float ex = timeToX(pdMs + erOffsets[i] * erScale);
            const float eh = erHeights[i] * wetAmp * gh * 0.82f;
            g.drawLine(ex, baseY, ex, baseY - eh, 2.0f);
        }

        // 4. Direct Dry Signal Impulse at t = 0
        const float dryH = dryAmp * gh * 0.92f;
        g.setColour(Colors::textPrimary);
        g.drawLine(xDry, baseY, xDry, baseY - dryH, 3.2f);
        g.fillEllipse(xDry - 3.5f, baseY - dryH - 3.5f, 7.0f, 7.0f);

        // Legend pills inside top-right of graph
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.setColour(Colors::textPrimary);
        g.drawText("Dry", static_cast<int>(graph.getRight()) - 185, static_cast<int>(gy) + 2, 35, 14, juce::Justification::centredRight);
        g.setColour(Colors::accentOrange);
        g.drawText("Pre-Delay / ER", static_cast<int>(graph.getRight()) - 145, static_cast<int>(gy) + 2, 85, 14, juce::Justification::centredRight);
        g.setColour(tailColor);
        g.drawText("Cola (Decay)", static_cast<int>(graph.getRight()) - 58, static_cast<int>(gy) + 2, 58, 14, juce::Justification::centredRight);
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

    juce::String hintTitle = "Guia Pedagogica";
    juce::String hintBody = "Mueve cualquier perilla o selecciona un espacio para ver como cambian el Pre-Delay, las reflexiones y la cola de Decay.";
};

} // namespace donkey
