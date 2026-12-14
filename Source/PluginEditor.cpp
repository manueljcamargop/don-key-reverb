#include "PluginEditor.h"
#include "BinaryData.h"
#include "Presets.h"

namespace donkey
{

DonKeyReverbAudioProcessorEditor::DonKeyReverbAudioProcessorEditor(DonKeyReverbAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setLookAndFeel(&lookAndFeel);
    setSize(1020, 660);
    setResizable(true, true);
    setResizeLimits(880, 580, 1440, 960);

    logoImage = juce::ImageCache::getFromMemory(BinaryData::logo_donkey_png, BinaryData::logo_donkey_pngSize);

    const auto& presets = getPresets();
    for (int i = 0; i < 10; ++i)
    {
        presetImages[static_cast<size_t>(i)] = juce::ImageCache::getFromMemory(
            presets[static_cast<size_t>(i)].imageData,
            presets[static_cast<size_t>(i)].imageSize);

        auto& btn = presetButtons[static_cast<size_t>(i)];
        btn.setButtonText(presets[static_cast<size_t>(i)].name);
        btn.setClickingTogglesState(false);
        btn.onClick = [this, i]() { selectPreset(i); };
        addAndMakeVisible(btn);
    }

    creditsButton.onClick = [this]() {
        creditsModal.setVisible(true);
        creditsModal.toFront(true);
    };
    addAndMakeVisible(creditsButton);

    addAndMakeVisible(envelopeVisualizer);

    setupKnob(inputKnob, inputLabel, "INPUT", " dB",
              "Input (Ganancia de Entrada)",
              "Controla el nivel de senal que entra al procesador de reverberacion. Ajustalo para evitar saturacion.");
    setupKnob(preDelayKnob, preDelayLabel, "PRE-DELAY", " ms",
              "Pre-Delay (Retardo Inicial)",
              "Tiempo en milisegundos entre el sonido directo y las primeras reflexiones. Da sensacion de distancia y claridad.");
    setupKnob(decayKnob, decayLabel, "DECAY", " s",
              "Decay / RT60 (Tiempo de Decaimiento)",
              "Tiempo que tarda la cola de reverberacion en caer 60 dB. Espacios grandes y reflectantes tienen Decay largo.");
    setupKnob(dampingKnob, dampingLabel, "ABSORCION", " %",
              "Absorcion de Materiales (Damping)",
              "Simula cuanta energia en frecuencias altas absorben las paredes, alfombras o aire del recinto.");
    setupKnob(dryWetKnob, dryWetLabel, "DRY / WET", " %",
              "Dry / Wet (Mezcla Directo / Reverberado)",
              "Equilibrio entre la senal original seca (Dry) y el espacio reverberado (Wet).");
    setupKnob(outputKnob, outputLabel, "OUTPUT", " dB",
              "Output (Nivel de Salida)",
              "Ajuste final de volumen maestro tras la mezcla Dry/Wet.");

    auto& apvts = audioProcessor.getAPVTS();
    inputAttach    = std::make_unique<Attachment>(apvts, "inputGain",  inputKnob);
    preDelayAttach = std::make_unique<Attachment>(apvts, "preDelay",   preDelayKnob);
    decayAttach    = std::make_unique<Attachment>(apvts, "decay",      decayKnob);
    dampingAttach  = std::make_unique<Attachment>(apvts, "damping",    dampingKnob);
    dryWetAttach   = std::make_unique<Attachment>(apvts, "dryWet",     dryWetKnob);
    outputAttach   = std::make_unique<Attachment>(apvts, "outputGain", outputKnob);

    addChildComponent(creditsModal);

    displayedPresetIndex = audioProcessor.getActivePresetIndex();
    for (int i = 0; i < 10; ++i)
        presetButtons[static_cast<size_t>(i)].setToggleState(i == displayedPresetIndex, juce::dontSendNotification);

    startTimerHz(30);
}

DonKeyReverbAudioProcessorEditor::~DonKeyReverbAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel(nullptr);
}

void DonKeyReverbAudioProcessorEditor::setupKnob(HoverableKnob& knob,
                                                 juce::Label& titleLabel,
                                                 const juce::String& title,
                                                 const juce::String& suffix,
                                                 const juce::String& hintTitle,
                                                 const juce::String& hintDesc)
{
    knob.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    knob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 18);
    knob.setTextValueSuffix(suffix);
    knob.setColour(juce::Slider::textBoxTextColourId, Colors::textPrimary);
    knob.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    knob.onHoverEnter = [this, hintTitle, hintDesc]() {
        envelopeVisualizer.setPedagogicalHint(hintTitle, hintDesc);
    };
    knob.onValueChange = [this, hintTitle, hintDesc]() {
        envelopeVisualizer.setPedagogicalHint(hintTitle, hintDesc);
    };
    addAndMakeVisible(knob);

    titleLabel.setText(title, juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setFont(juce::FontOptions(11.5f, juce::Font::bold));
    titleLabel.setColour(juce::Label::textColourId, Colors::textMuted);
    addAndMakeVisible(titleLabel);
}

void DonKeyReverbAudioProcessorEditor::selectPreset(int index)
{
    audioProcessor.applyPreset(index);
    displayedPresetIndex = index;
    for (int i = 0; i < 10; ++i)
        presetButtons[static_cast<size_t>(i)].setToggleState(i == index, juce::dontSendNotification);

    const auto& preset = getPresets()[static_cast<size_t>(std::clamp(index, 0, 9))];
    envelopeVisualizer.setPedagogicalHint(
        juce::String("Espacio: ") + preset.name + " (" + preset.subtitle + ")",
        preset.pedagogicalNote);
    repaint();
}

void DonKeyReverbAudioProcessorEditor::timerCallback()
{
    const int activeIdx = audioProcessor.getActivePresetIndex();
    if (activeIdx != displayedPresetIndex)
    {
        displayedPresetIndex = activeIdx;
        for (int i = 0; i < 10; ++i)
            presetButtons[static_cast<size_t>(i)].setToggleState(i == activeIdx, juce::dontSendNotification);
    }

    auto& apvts = audioProcessor.getAPVTS();
    const float inDb  = apvts.getRawParameterValue("inputGain")->load();
    const float pdMs  = apvts.getRawParameterValue("preDelay")->load();
    const float dec   = apvts.getRawParameterValue("decay")->load();
    const float damp  = apvts.getRawParameterValue("damping")->load();
    const float mix   = apvts.getRawParameterValue("dryWet")->load();
    const float outDb = apvts.getRawParameterValue("outputGain")->load();

    const auto& preset = getPresets()[static_cast<size_t>(std::clamp(displayedPresetIndex, 0, 9))];

    envelopeVisualizer.setParameters(
        inDb, pdMs, dec, damp, mix, outDb,
        preset.erDensity,
        audioProcessor.getWetPeak());

    repaint(inMeterArea);
    repaint(outMeterArea);
}

void DonKeyReverbAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(Colors::bgDark);

    // 1. Header bar
    g.setColour(Colors::bgPanel);
    g.fillRect(headerArea);
    g.setColour(Colors::border);
    g.drawHorizontalLine(headerArea.getBottom(), 0.0f, static_cast<float>(getWidth()));

    if (logoImage.isValid())
    {
        auto logoRect = headerArea.reduced(14, 6).removeFromLeft(52);
        g.drawImageWithin(logoImage, logoRect.getX(), logoRect.getY(), logoRect.getWidth(), logoRect.getHeight(),
                          juce::RectanglePlacement::centred);
    }

    auto titleRect = headerArea.reduced(14, 8).withTrimmedLeft(62);
    g.setColour(Colors::textPrimary);
    g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
    g.drawText("Don - Key Reverb", titleRect.removeFromTop(24), juce::Justification::centredLeft);

    g.setColour(Colors::accentCyan);
    g.setFont(juce::FontOptions(11.5f));
    g.drawText("Reverberacion Pedagogica para Diseno Sonoro  •  By Manuel Camargo",
               titleRect, juce::Justification::centredLeft);

    // Free Open Source badge
    auto badgeRect = creditsButton.getBounds().translated(-148, 4).withSize(136, 24);
    g.setColour(Colors::accentOrange.withAlpha(0.15f));
    g.fillRoundedRectangle(badgeRect.toFloat(), 12.0f);
    g.setColour(Colors::accentOrange);
    g.drawRoundedRectangle(badgeRect.toFloat(), 12.0f, 1.0f);
    g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
    g.drawText("FREE OPEN SOURCE", badgeRect, juce::Justification::centred);

    // 2. Photorealistic space viewport
    const auto& preset = getPresets()[static_cast<size_t>(std::clamp(displayedPresetIndex, 0, 9))];
    {
        const auto pf = photoArea.toFloat();
        g.setColour(Colors::bgPanel);
        g.fillRoundedRectangle(pf, 10.0f);

        const auto& img = presetImages[static_cast<size_t>(std::clamp(displayedPresetIndex, 0, 9))];
        if (img.isValid())
        {
            juce::Graphics::ScopedSaveState state(g);
            juce::Path clip;
            clip.addRoundedRectangle(pf.reduced(1.0f), 9.0f);
            g.reduceClipRegion(clip);
            g.drawImageWithin(img, photoArea.getX(), photoArea.getY(),
                              photoArea.getWidth(), photoArea.getHeight(),
                              juce::RectanglePlacement::fillDestination);

            // Subtle dark bottom gradient for text legibility
            juce::ColourGradient shade(juce::Colours::transparentBlack, pf.getX(), pf.getCentreY(),
                                       Colors::bgDark.withAlpha(0.92f), pf.getX(), pf.getBottom(), false);
            g.setGradientFill(shade);
            g.fillRect(pf);
        }

        g.setColour(Colors::border);
        g.drawRoundedRectangle(pf.reduced(0.5f), 10.0f, 1.2f);

        auto caption = photoArea.reduced(14, 10).removeFromBottom(46);
        g.setColour(Colors::textPrimary);
        g.setFont(juce::FontOptions(20.0f, juce::Font::bold));
        g.drawText(preset.name, caption.removeFromTop(24), juce::Justification::centredLeft);
        g.setColour(Colors::accentCyan);
        g.setFont(juce::FontOptions(12.0f, juce::Font::bold));
        g.drawText(preset.subtitle, caption, juce::Justification::centredLeft);
    }

    // 3. Technical Acoustic Sheet (Ficha Técnica del Lugar, Materiales, Nivel de Absorción)
    {
        const auto tf = techSheetArea.toFloat();
        g.setColour(Colors::bgPanel);
        g.fillRoundedRectangle(tf, 10.0f);
        g.setColour(Colors::border);
        g.drawRoundedRectangle(tf.reduced(0.5f), 10.0f, 1.0f);

        auto inner = techSheetArea.reduced(14, 10);
        g.setColour(Colors::accentOrange);
        g.setFont(juce::FontOptions(12.5f, juce::Font::bold));
        g.drawText("FICHA TECNICA ACUSTICA DEL LUGAR", inner.removeFromTop(20), juce::Justification::centredLeft);

        inner.removeFromTop(4);

        auto drawRow = [&](const juce::String& label, const juce::String& value, int height) {
            auto row = inner.removeFromTop(height);
            g.setColour(Colors::textMuted);
            g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
            g.drawText(label, row.removeFromLeft(118), juce::Justification::topLeft);
            g.setColour(Colors::textPrimary);
            g.setFont(juce::FontOptions(11.5f));
            g.drawFittedText(value, row, juce::Justification::topLeft, 2);
        };

        drawRow("DIMENSIONES:", preset.dimensions, 20);
        drawRow("MATERIALES:", preset.materials, 30);
        drawRow("ABSORCION (alpha):", preset.absorptionText, 30);

        // Visual Absorption Meter (0.00 -> 1.00)
        auto barRow = inner.removeFromTop(18);
        g.setColour(Colors::textMuted);
        g.setFont(juce::FontOptions(10.5f, juce::Font::bold));
        g.drawText("INDICE ABSORCION:", barRow.removeFromLeft(118), juce::Justification::centredLeft);

        auto barBg = barRow.reduced(0, 4).withTrimmedRight(48).toFloat();
        g.setColour(Colors::bgDark);
        g.fillRoundedRectangle(barBg, 4.0f);
        g.setColour(Colors::border);
        g.drawRoundedRectangle(barBg, 4.0f, 1.0f);

        auto barFill = barBg.withWidth(barBg.getWidth() * juce::jlimit(0.02f, 1.0f, preset.absorptionCoeff));
        juce::ColourGradient absGrad(Colors::accentCyan, barBg.getX(), barBg.getY(),
                                     Colors::accentOrange, barBg.getRight(), barBg.getY(), false);
        g.setGradientFill(absGrad);
        g.fillRoundedRectangle(barFill, 4.0f);

        g.setColour(Colors::textPrimary);
        g.setFont(juce::FontOptions(11.0f, juce::Font::bold));
        g.drawText(juce::String(preset.absorptionCoeff, 2), barRow.removeFromRight(42), juce::Justification::centredRight);

        inner.removeFromTop(4);
        g.setColour(Colors::accentCyan.withAlpha(0.9f));
        g.setFont(juce::FontOptions(11.0f));
        g.drawFittedText(preset.pedagogicalNote, inner, juce::Justification::topLeft, 3);
    }

    // 4. Control Deck background & Peak Meters
    g.setColour(Colors::bgPanel);
    g.fillRoundedRectangle(controlDeckArea.toFloat(), 10.0f);
    g.setColour(Colors::border);
    g.drawRoundedRectangle(controlDeckArea.toFloat().reduced(0.5f), 10.0f, 1.0f);

    auto drawMeter = [&](const juce::Rectangle<int>& area, float peak, const juce::String& label) {
        g.setColour(Colors::textMuted);
        g.setFont(juce::FontOptions(10.0f, juce::Font::bold));
        g.drawText(label, area.getX(), area.getBottom() - 16, area.getWidth(), 14, juce::Justification::centred);

        auto bar = area.withTrimmedBottom(20).reduced(10, 4).toFloat();
        g.setColour(Colors::bgDark);
        g.fillRoundedRectangle(bar, 3.0f);

        const float db = juce::Decibels::gainToDecibels(peak, -60.0f);
        const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const float fillH = bar.getHeight() * norm;
        auto fillRect = bar.withTop(bar.getBottom() - fillH);

        juce::ColourGradient mGrad(Colors::accentCyan, bar.getX(), bar.getBottom(),
                                   Colors::accentOrange, bar.getX(), bar.getY(), false);
        g.setGradientFill(mGrad);
        g.fillRoundedRectangle(fillRect, 3.0f);
    };

    drawMeter(inMeterArea, audioProcessor.getInputPeak(), "IN");
    drawMeter(outMeterArea, audioProcessor.getOutputPeak(), "OUT");
}

void DonKeyReverbAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    headerArea = area.removeFromTop(62);
    creditsButton.setBounds(headerArea.getRight() - 104, headerArea.getY() + 15, 90, 32);

    area.reduce(14, 12);

    controlDeckArea = area.removeFromBottom(152);
    area.removeFromBottom(10);

    // Split middle into Left (Presets + Photo) and Right (Tech Sheet + Envelope Visualizer)
    auto leftCol = area.removeFromLeft(static_cast<int>(area.getWidth() * 0.45f));
    area.removeFromLeft(12);
    auto rightCol = area;

    presetButtonsArea = leftCol.removeFromTop(72);
    leftCol.removeFromTop(10);
    photoArea = leftCol;

    // 2x5 preset grid
    const int gap = 5;
    const int btnW = (presetButtonsArea.getWidth() - gap * 4) / 5;
    const int btnH = 32;
    for (int i = 0; i < 10; ++i)
    {
        const int row = i / 5;
        const int col = i % 5;
        presetButtons[static_cast<size_t>(i)].setBounds(
            presetButtonsArea.getX() + col * (btnW + gap),
            presetButtonsArea.getY() + row * (btnH + 8),
            btnW, btnH);
    }

    techSheetArea = rightCol.removeFromTop(178);
    rightCol.removeFromTop(10);
    envelopeVisualizer.setBounds(rightCol);

    // Bottom Control Deck: IN meter | 6 Knobs | OUT meter
    auto deck = controlDeckArea.reduced(10, 8);
    inMeterArea = deck.removeFromLeft(34);
    outMeterArea = deck.removeFromRight(34);

    const int knobW = deck.getWidth() / 6;
    std::array<HoverableKnob*, 6> knobs = {
        &inputKnob, &preDelayKnob, &decayKnob, &dampingKnob, &dryWetKnob, &outputKnob
    };
    std::array<juce::Label*, 6> labels = {
        &inputLabel, &preDelayLabel, &decayLabel, &dampingLabel, &dryWetLabel, &outputLabel
    };

    for (int i = 0; i < 6; ++i)
    {
        auto slot = deck.removeFromLeft(knobW);
        labels[static_cast<size_t>(i)]->setBounds(slot.removeFromTop(18));
        knobs[static_cast<size_t>(i)]->setBounds(slot);
    }

    creditsModal.setBounds(getLocalBounds());
}

} // namespace donkey
