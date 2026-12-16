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
    setResizeLimits(920, 620, 1440, 960);

    logoImage = juce::ImageCache::getFromMemory(BinaryData::donkeyaudiologo_png, BinaryData::donkeyaudiologo_pngSize);

    const auto& presets = getPresets();
    for (int i = 0; i < 10; ++i)
    {
        presetImages[static_cast<size_t>(i)] = juce::ImageCache::getFromMemory(
            presets[static_cast<size_t>(i)].imageData,
            presets[static_cast<size_t>(i)].imageSize);

        auto& btn = presetButtons[static_cast<size_t>(i)];
        btn.setButtonText(juce::String::fromUTF8(presets[static_cast<size_t>(i)].name));
        btn.setClickingTogglesState(false);
        btn.onClick = [this, i]() { selectPreset(i); };
        addAndMakeVisible(btn);
    }

    creditsButton.setButtonText(juce::String::fromUTF8("CRÉDITOS"));
    creditsButton.setColour(juce::TextButton::textColourOffId, Colors::textPrimary);
    creditsButton.onClick = [this]() {
        creditsModal.setVisible(true);
        creditsModal.toFront(true);
    };
    addAndMakeVisible(creditsButton);

    addAndMakeVisible(envelopeVisualizer);

    setupKnob(inputKnob, inputLabel, "INPUT", " dB",
              "Input (Ganancia de Entrada)",
              juce::String::fromUTF8("Controla el nivel de señal que entra al procesador de reverberación. Ajústalo para evitar saturación."));
    setupKnob(preDelayKnob, preDelayLabel, "PRE-DELAY", " ms",
              "Pre-Delay (Retardo Inicial)",
              juce::String::fromUTF8("Tiempo en milisegundos entre el sonido directo y las primeras reflexiones. Da sensación de distancia y claridad."));
    setupKnob(decayKnob, decayLabel, "DECAY", " s",
              "Decay / RT60 (Tiempo de Decaimiento)",
              juce::String::fromUTF8("Tiempo que tarda la cola de reverberación en caer 60 dB. Espacios grandes y reflectantes tienen Decay largo."));
    setupKnob(dampingKnob, dampingLabel, juce::String::fromUTF8("ABSORCIÓN"), " %",
              juce::String::fromUTF8("Absorción de Materiales (Damping)"),
              juce::String::fromUTF8("Simula cuánta energía en frecuencias altas absorben las paredes, alfombras o aire del recinto."));
    setupKnob(dryWetKnob, dryWetLabel, "DRY / WET", " %",
              "Dry / Wet (Mezcla Directo / Reverberado)",
              juce::String::fromUTF8("Equilibrio entre la señal original seca (Dry) y el espacio reverberado (Wet)."));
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
    knob.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 74, 20);
    knob.setTextValueSuffix(suffix);
    knob.setColour(juce::Slider::textBoxBackgroundColourId, Colors::readoutBg);
    knob.setColour(juce::Slider::textBoxTextColourId, Colors::textPrimary);
    knob.setColour(juce::Slider::textBoxOutlineColourId, Colors::borderDivider);
    knob.onHoverEnter = [this, hintTitle, hintDesc]() {
        envelopeVisualizer.setPedagogicalHint(hintTitle, hintDesc);
    };
    knob.onValueChange = [this, hintTitle, hintDesc]() {
        envelopeVisualizer.setPedagogicalHint(hintTitle, hintDesc);
    };
    addAndMakeVisible(knob);

    titleLabel.setText(title, juce::dontSendNotification);
    titleLabel.setJustificationType(juce::Justification::centred);
    titleLabel.setFont(Typography::interSemiBold(10.5f, 0.12f));
    titleLabel.setColour(juce::Label::textColourId, Colors::textPrimary);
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
        "Espacio: " + juce::String::fromUTF8(preset.name) + " (" + juce::String::fromUTF8(preset.subtitle) + ")",
        juce::String::fromUTF8(preset.pedagogicalNote));
    repaint();
}

void DonKeyReverbAudioProcessorEditor::timerCallback()
{
    const int activeIdx = std::clamp(audioProcessor.getActivePresetIndex(), 0, 9);
    if (activeIdx != displayedPresetIndex)
    {
        displayedPresetIndex = activeIdx;
        for (int i = 0; i < 10; ++i)
            presetButtons[static_cast<size_t>(i)].setToggleState(i == activeIdx, juce::dontSendNotification);

        const auto& activePreset = getPresets()[static_cast<size_t>(activeIdx)];
        envelopeVisualizer.setPedagogicalHint(
            "Espacio: " + juce::String::fromUTF8(activePreset.name) + " (" + juce::String::fromUTF8(activePreset.subtitle) + ")",
            juce::String::fromUTF8(activePreset.pedagogicalNote));
        repaint(photoArea);
        repaint(techSheetArea);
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
    const auto fullBounds = getLocalBounds().toFloat();
    g.fillAll(Colors::bgCanvas);

    // 1. Panel frontal del chasis (Azul Pultec Clásico + grano metálico + marco fino + 4 tornillos)
    HardwareUI::drawBrushedChassis(g, fullBounds.reduced(2.0f), 6.0f);

    const float screwInset = 13.0f;
    HardwareUI::drawRackScrew(g, screwInset, screwInset, 5.5f);
    HardwareUI::drawRackScrew(g, fullBounds.getWidth() - screwInset, screwInset, 5.5f);
    HardwareUI::drawRackScrew(g, screwInset, fullBounds.getHeight() - screwInset, 5.5f);
    HardwareUI::drawRackScrew(g, fullBounds.getWidth() - screwInset, fullBounds.getHeight() - screwInset, 5.5f);

    // Separador inferior de cabecera
    g.setColour(Colors::borderDivider);
    g.fillRect(22, headerArea.getBottom() - 1, getWidth() - 44, 1);

    // Logo pequeño Don - Key AUDIO (alas de barras verticales #e07a3f, #f2c572, #e8ecf0)
    HardwareUI::drawDonKeyWingsLogo(g, juce::Rectangle<float>(28.0f, 12.0f, 38.0f, 28.0f));
    g.setColour(Colors::textSecondary);
    g.setFont(Typography::interSemiBold(7.2f, 0.08f));
    g.drawText("DON-KEY AUDIO", 22, 41, 50, 12, juce::Justification::centred);

    // Placa de título empotrada (#16202a -> #11161d, borde --border-divider, filete #e07a3f -> #f2c572)
    {
        const auto plaque = juce::Rectangle<float>(76.0f, 8.0f, 276.0f, 46.0f);
        juce::ColourGradient plaqueGrad(Colors::panelInset, plaque.getX(), plaque.getY(),
                                        Colors::readoutBg, plaque.getX(), plaque.getBottom(), false);
        g.setGradientFill(plaqueGrad);
        g.fillRoundedRectangle(plaque, 5.0f);

        // Filete degradado #e07a3f -> #f2c572 en el borde izquierdo de la placa
        juce::ColourGradient filletGrad(Colors::knobIndicatorAccent, plaque.getX(), plaque.getY() + 4.0f,
                                        Colors::vuBgLight, plaque.getX(), plaque.getBottom() - 4.0f, false);
        g.setGradientFill(filletGrad);
        g.fillRoundedRectangle(plaque.getX() + 1.5f, plaque.getY() + 4.0f, 3.0f, plaque.getHeight() - 8.0f, 1.5f);

        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(plaque.reduced(0.5f), 5.0f, 1.0f);

        auto textBox = plaque.toNearestInt().reduced(12, 5).withTrimmedLeft(4);
        g.setColour(Colors::textPrimary);
        g.setFont(Typography::montserratBold(18.5f));
        g.drawText("Don - Key Reverb", textBox.removeFromTop(21), juce::Justification::centredLeft);

        g.setColour(Colors::textSecondary);
        g.setFont(Typography::interSemiBold(11.0f, 0.03f));
        g.drawText("By Manuel Camargo", textBox, juce::Justification::centredLeft);
    }

    // LED piloto POWER (#ff4d36 activo) + badge Free Open Source
    {
        const auto badgeRect = creditsButton.getBounds().translated(-152, 4).withSize(140, 24);

        const float ledCx = static_cast<float>(badgeRect.getX()) - 62.0f;
        const float ledCy = static_cast<float>(headerArea.getCentreY());
        HardwareUI::drawPilotLed(g, ledCx, ledCy, 4.5f, true);

        g.setColour(Colors::textPrimary);
        g.setFont(Typography::interSemiBold(9.0f, 0.12f));
        g.drawText("POWER", static_cast<int>(ledCx) + 10, headerArea.getY() + 20, 48, 22, juce::Justification::centredLeft);

        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(badgeRect.toFloat(), 4.0f);
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(badgeRect.toFloat().reduced(0.5f), 4.0f, 1.0f);
        g.setColour(Colors::vuBgLight);
        g.setFont(Typography::interSemiBold(9.0f, 0.10f));
        g.drawText("FREE OPEN SOURCE", badgeRect, juce::Justification::centred);
    }

    // 2. Photorealistic space viewport (marco empotrado #16202a)
    const auto& preset = getPresets()[static_cast<size_t>(std::clamp(displayedPresetIndex, 0, 9))];
    {
        const auto pf = photoArea.toFloat();
        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(pf, 6.0f);

        const auto& img = presetImages[static_cast<size_t>(std::clamp(displayedPresetIndex, 0, 9))];
        if (img.isValid())
        {
            juce::Graphics::ScopedSaveState state(g);
            juce::Path clip;
            clip.addRoundedRectangle(pf.reduced(2.0f), 5.0f);
            g.reduceClipRegion(clip);
            g.drawImageWithin(img, photoArea.getX() + 2, photoArea.getY() + 2,
                              photoArea.getWidth() - 4, photoArea.getHeight() - 4,
                              juce::RectanglePlacement::fillDestination);

            // Degradado inferior para lectura limpia sobre la fotografía
            juce::ColourGradient shade(juce::Colours::transparentBlack, pf.getX(), pf.getCentreY(),
                                       Colors::readoutBg.withAlpha(0.95f), pf.getX(), pf.getBottom(), false);
            g.setGradientFill(shade);
            g.fillRect(pf);
        }

        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(pf.reduced(0.5f), 6.0f, 1.0f);

        auto caption = photoArea.reduced(14, 10).removeFromBottom(46);
        g.setColour(Colors::textPrimary);
        g.setFont(Typography::montserratBold(18.5f));
        g.drawText(juce::String::fromUTF8(preset.name), caption.removeFromTop(23), juce::Justification::centredLeft);
        g.setColour(Colors::vuBgLight);
        g.setFont(Typography::interSemiBold(11.5f, 0.03f));
        g.drawText(juce::String::fromUTF8(preset.subtitle), caption, juce::Justification::centredLeft);
    }

    // 3. Technical Acoustic Sheet (módulo empotrado #16202a -> #11161d)
    {
        const auto tf = techSheetArea.toFloat();
        juce::ColourGradient sheetGrad(Colors::panelInset, tf.getX(), tf.getY(),
                                       Colors::readoutBg, tf.getX(), tf.getBottom(), false);
        g.setGradientFill(sheetGrad);
        g.fillRoundedRectangle(tf, 6.0f);

        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(tf.reduced(0.5f), 6.0f, 1.0f);

        auto inner = techSheetArea.reduced(14, 10);
        g.setColour(Colors::vuBgLight);
        g.setFont(Typography::montserratBold(11.5f, 0.06f));
        g.drawText(juce::String::fromUTF8("FICHA TÉCNICA ACÚSTICA DEL LUGAR"), inner.removeFromTop(18), juce::Justification::centredLeft);

        inner.removeFromTop(4);

        auto drawRow = [&](const juce::String& label, const juce::String& value, int height) {
            auto row = inner.removeFromTop(height);
            g.setColour(Colors::textSecondary);
            g.setFont(Typography::interSemiBold(9.5f, 0.08f));
            g.drawText(label, row.removeFromLeft(114), juce::Justification::topLeft);
            g.setColour(Colors::textPrimary);
            g.setFont(Typography::interRegular(11.0f));
            g.drawFittedText(value, row, juce::Justification::topLeft, 2);
        };

        drawRow("DIMENSIONES:", juce::String::fromUTF8(preset.dimensions), 18);
        drawRow("MATERIALES:", juce::String::fromUTF8(preset.materials), 28);
        drawRow(juce::String::fromUTF8("ABSORCIÓN (α):"), juce::String::fromUTF8(preset.absorptionText), 28);

        // Visual Absorption Meter (0.00 -> 1.00)
        auto barRow = inner.removeFromTop(18);
        g.setColour(Colors::textSecondary);
        g.setFont(Typography::interSemiBold(9.5f, 0.08f));
        g.drawText(juce::String::fromUTF8("ÍNDICE ABSORCIÓN:"), barRow.removeFromLeft(114), juce::Justification::centredLeft);

        auto barBg = barRow.reduced(0, 4).withTrimmedRight(44).toFloat();
        g.setColour(Colors::bgCanvas);
        g.fillRoundedRectangle(barBg, 3.0f);
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(barBg, 3.0f, 1.0f);

        auto barFill = barBg.reduced(1.0f).withWidth(juce::jmax(3.0f, (barBg.getWidth() - 2.0f) * juce::jlimit(0.02f, 1.0f, preset.absorptionCoeff)));
        juce::ColourGradient absGrad(Colors::knobIndicatorAccent, barBg.getX(), barBg.getY(),
                                     Colors::vuBgLight, barBg.getRight(), barBg.getY(), false);
        g.setGradientFill(absGrad);
        g.fillRoundedRectangle(barFill, 2.0f);

        g.setColour(Colors::textPrimary);
        g.setFont(Typography::interSemiBold(11.0f, 0.02f));
        g.drawText(juce::String(preset.absorptionCoeff, 2), barRow.removeFromRight(40), juce::Justification::centredRight);

        inner.removeFromTop(4);
        g.setColour(Colors::textSecondary);
        g.setFont(Typography::interRegular(10.8f));
        g.drawFittedText(juce::String::fromUTF8(preset.pedagogicalNote), inner, juce::Justification::topLeft, 3);
    }

    // 4. Control Deck (sección sobre chasis azul Pultec con marco fino y medidores VU cálidos)
    {
        const auto cdf = controlDeckArea.toFloat();
        g.setColour(Colors::panelInset.withAlpha(0.28f));
        g.fillRoundedRectangle(cdf, 6.0f);
        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(cdf.reduced(0.5f), 6.0f, 1.0f);
    }

    auto drawVuMeter = [&](const juce::Rectangle<int>& area, float peak, const juce::String& label) {
        g.setColour(Colors::textPrimary);
        g.setFont(Typography::interSemiBold(9.5f, 0.14f));
        g.drawText(label, area.getX(), area.getBottom() - 16, area.getWidth(), 14, juce::Justification::centred);

        // Marco empotrado #16202a
        const auto bezel = area.withTrimmedBottom(18).reduced(4, 3).toFloat();
        g.setColour(Colors::panelInset);
        g.fillRoundedRectangle(bezel, 4.0f);

        // Fondo cálido VU (#f2c572 -> #c9963e)
        const auto face = bezel.reduced(2.5f);
        juce::ColourGradient vuGrad(Colors::vuBgLight, face.getCentreX(), face.getY() + face.getHeight() * 0.25f,
                                    Colors::vuBgShadow, face.getX(), face.getBottom(), false);
        g.setGradientFill(vuGrad);
        g.fillRoundedRectangle(face, 2.5f);

        // Zona pico (#d93829) en el 18% superior
        const float dangerH = face.getHeight() * 0.18f;
        g.setColour(Colors::vuDanger.withAlpha(0.88f));
        g.fillRect(face.getRight() - 4.5f, face.getY() + 2.0f, 3.0f, dangerH);

        // Marcas de escala en #1c1c1c
        g.setColour(Colors::vuNeedle.withAlpha(0.65f));
        for (int t = 1; t <= 5; ++t)
        {
            const float ty = face.getY() + face.getHeight() * (static_cast<float>(t) / 6.0f);
            g.drawHorizontalLine(static_cast<int>(ty), face.getX() + 2.0f, face.getX() + 6.5f);
        }

        // Aguja / indicador VU (#1c1c1c)
        const float db = juce::Decibels::gainToDecibels(peak, -60.0f);
        const float norm = juce::jlimit(0.0f, 1.0f, (db + 60.0f) / 60.0f);
        const float needleY = face.getBottom() - 3.0f - norm * (face.getHeight() - 6.0f);

        // Sombra suave de aguja + aguja sólida #1c1c1c
        g.setColour(juce::Colours::black.withAlpha(0.25f));
        g.fillRect(face.getX() + 2.0f, needleY + 1.5f, face.getWidth() - 4.0f, 2.2f);
        g.setColour(db > -3.0f ? Colors::vuDanger : Colors::vuNeedle);
        g.fillRect(face.getX() + 2.0f, needleY - 1.0f, face.getWidth() - 4.0f, 2.4f);

        // Brillo sutil de cristal en la mitad superior
        const auto glassTop = face.withHeight(face.getHeight() * 0.50f);
        juce::ColourGradient glassGrad(juce::Colours::white.withAlpha(0.24f), glassTop.getX(), glassTop.getY(),
                                       juce::Colours::white.withAlpha(0.03f), glassTop.getX(), glassTop.getBottom(), false);
        g.setGradientFill(glassGrad);
        g.fillRoundedRectangle(glassTop, 2.5f);

        g.setColour(Colors::borderDivider);
        g.drawRoundedRectangle(bezel.reduced(0.5f), 4.0f, 1.0f);
    };

    drawVuMeter(inMeterArea, audioProcessor.getInputPeak(), "IN");
    drawVuMeter(outMeterArea, audioProcessor.getOutputPeak(), "OUT");
}

void DonKeyReverbAudioProcessorEditor::resized()
{
    auto area = getLocalBounds();

    headerArea = area.removeFromTop(62);
    creditsButton.setBounds(headerArea.getRight() - 118, headerArea.getY() + 15, 92, 32);

    area.reduce(22, 10);

    controlDeckArea = area.removeFromBottom(144);
    area.removeFromBottom(10);

    // Split middle into Left (Presets + Photo) and Right (Tech Sheet + Envelope Visualizer)
    auto leftCol = area.removeFromLeft(static_cast<int>(static_cast<float>(area.getWidth()) * 0.45f));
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

    techSheetArea = rightCol.removeFromTop(186);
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
