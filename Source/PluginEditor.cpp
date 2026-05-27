#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DspUtils.h"

VocalTuneAudioProcessorEditor::VocalTuneAudioProcessorEditor(VocalTuneAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p),
      keyAttachment(p.apvts, "key", keySlider),
      scaleAttachment(p.apvts, "scaleType", scaleCombo),
      retuneAttachment(p.apvts, "retuneSpeed", retuneSlider),
      formantAttachment(p.apvts, "formantShift", formantSlider),
      vibratoRateAttachment(p.apvts, "vibratoRate", vibratoRateSlider),
      vibratoDepthAttachment(p.apvts, "vibratoDepth", vibratoDepthSlider),
      humanizeAttachment(p.apvts, "humanize", humanizeSlider),
      mixAttachment(p.apvts, "mix", mixSlider),
      inputGainAttachment(p.apvts, "inputGain", inputGainSlider),
      outputGainAttachment(p.apvts, "outputGain", outputGainSlider),
      thresholdAttachment(p.apvts, "threshold", thresholdSlider),
      bypassAttachment(p.apvts, "bypass", bypassButton),
      soloAttachment(p.apvts, "soloMode", soloButton),
      autoKeyAttachment(p.apvts, "autoKey", autoKeyButton)
{
    setSize(800, 500);

    auto setupSlider = [&](juce::Slider& slider, juce::Label& label, const juce::String& name)
    {
        slider.setSliderStyle(juce::Slider::RotaryVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
        slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff6b5b95));
        slider.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff333333));
        slider.setColour(juce::Slider::thumbColourId, juce::Colour(0xffffffff));
        slider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff333333));
        addAndMakeVisible(slider);
        label.setText(name, juce::dontSendNotification);
        label.setColour(juce::Label::textColourId, juce::Colour(0xff888888));
        label.setJustificationType(juce::Justification::centred);
        label.attachToComponent(&slider, false);
        addAndMakeVisible(label);
    };

    keySlider.setRange(0, 11, 1);
    keySlider.setSliderStyle(juce::Slider::LinearHorizontal);
    keySlider.setTextBoxStyle(juce::Slider::TextBoxRight, false, 40, 20);
    keySlider.setColour(juce::Slider::trackColourId, juce::Colour(0xff6b5b95));
    keySlider.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffcccccc));
    keySlider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff1a1a1a));
    addAndMakeVisible(keySlider);
    keyLabel.setText("Key", juce::dontSendNotification);
    keyLabel.setColour(juce::Label::textColourId, juce::Colour(0xff888888));
    keyLabel.attachToComponent(&keySlider, true);
    addAndMakeVisible(keyLabel);

    scaleCombo.addItemList(juce::StringArray(scaleNames, NumScaleTypes), 1);
    scaleCombo.setSelectedId(2);
    scaleCombo.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff2a2a2a));
    scaleCombo.setColour(juce::ComboBox::textColourId, juce::Colour(0xffcccccc));
    scaleCombo.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff444444));
    scaleCombo.setColour(juce::ComboBox::arrowColourId, juce::Colour(0xff888888));
    addAndMakeVisible(scaleCombo);
    scaleLabel.setText("Scale", juce::dontSendNotification);
    scaleLabel.setColour(juce::Label::textColourId, juce::Colour(0xff888888));
    scaleLabel.attachToComponent(&scaleCombo, true);
    addAndMakeVisible(scaleLabel);

    setupSlider(retuneSlider, retuneLabel, "Speed");
    setupSlider(formantSlider, formantLabel, "Formant");
    setupSlider(vibratoRateSlider, vibratoRateLabel, "Vib Rate");
    setupSlider(vibratoDepthSlider, vibratoDepthLabel, "Vib Depth");
    setupSlider(humanizeSlider, humanizeLabel, "Humanize");
    setupSlider(mixSlider, mixLabel, "Mix");
    setupSlider(inputGainSlider, inputGainLabel, "In Gain");
    setupSlider(outputGainSlider, outputGainLabel, "Out Gain");
    setupSlider(thresholdSlider, thresholdLabel, "Thresh");

    bypassButton.setButtonText("BYPASS");
    bypassButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xffff4444));
    bypassButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xffff4444));
    addAndMakeVisible(bypassButton);

    soloButton.setButtonText("SOLO");
    soloButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff44ff44));
    soloButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff44ff44));
    addAndMakeVisible(soloButton);

    autoKeyButton.setButtonText("KEY");
    autoKeyButton.setTooltip("Auto-detect key from audio");
    autoKeyButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff6b5b95));
    autoKeyButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff6b5b95));
    addAndMakeVisible(autoKeyButton);

    pitchDisplay.setColour(juce::Label::textColourId, juce::Colour(0xff00ff88));
    pitchDisplay.setFont(juce::Font(24.0f, juce::Font::bold));
    pitchDisplay.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(pitchDisplay);

    noteDisplay.setColour(juce::Label::textColourId, juce::Colour(0xffcccccc));
    noteDisplay.setFont(juce::Font(16.0f));
    noteDisplay.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(noteDisplay);

    confidenceDisplay.setColour(juce::Label::textColourId, juce::Colour(0xff888888));
    confidenceDisplay.setFont(juce::Font(12.0f));
    confidenceDisplay.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(confidenceDisplay);

    detectedKeyDisplay.setFont(juce::Font(14.0f, juce::Font::bold));
    detectedKeyDisplay.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(detectedKeyDisplay);

    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xff555555));
    statusLabel.setFont(juce::Font(10.0f));
    statusLabel.setJustificationType(juce::Justification::centredRight);
    statusLabel.setText("VocalTune v1.0", juce::dontSendNotification);
    addAndMakeVisible(statusLabel);

    pitchHistory.resize(maxPitchHistory, 0.0f);

    startTimerHz(30);
}

VocalTuneAudioProcessorEditor::~VocalTuneAudioProcessorEditor()
{
    stopTimer();
}

void VocalTuneAudioProcessorEditor::timerCallback()
{
    float pitch = audioProcessor.displayPitch.load();
    float target = audioProcessor.displayTargetPitch.load();
    float conf = audioProcessor.displayConfidence.load();
    bool hasPitch = audioProcessor.displayHasPitch.load();

    if (hasPitch && pitch > 0.0f)
    {
        int midiNote = (int)std::round(pitch);
        int noteInOctave = midiNote % 12;
        if (noteInOctave < 0) noteInOctave += 12;
        int octave = (midiNote / 12) - 1;

        pitchDisplay.setText(juce::String(noteNames[noteInOctave]) + juce::String(octave),
                             juce::dontSendNotification);

        float cents = DspUtils::centsBetween(
            DspUtils::midiNoteToFrequency(std::round(pitch)),
            DspUtils::midiNoteToFrequency(pitch));
        noteDisplay.setText(juce::String(pitch, 1) + " Hz (" + (cents >= 0 ? "+" : "") +
                            juce::String(cents, 1) + " cents)",
                            juce::dontSendNotification);

        confidenceDisplay.setText("Confidence: " + juce::String(conf * 100.0f, 1) + "%",
                                  juce::dontSendNotification);

        pitchHistory.push_back(pitch);
        if (pitchHistory.size() > maxPitchHistory)
            pitchHistory.erase(pitchHistory.begin());
    }
    else
    {
        pitchDisplay.setText("--", juce::dontSendNotification);
        noteDisplay.setText("No pitch detected", juce::dontSendNotification);
        confidenceDisplay.setText("Confidence: 0%", juce::dontSendNotification);
    }

    int detKey = audioProcessor.displayDetectedKey.load();
    int detScale = audioProcessor.displayDetectedScale.load();
    float detConf = audioProcessor.displayDetectConfidence.load();
    bool hasDet = audioProcessor.displayHasDetection.load();

    if (hasDet && detConf > 0.01f)
    {
        juce::String keyStr = noteNames[detKey];
        juce::String modeStr = (detScale == 1 ? " Major" : (detScale == 2 ? " Minor" : ""));
        detectedKeyDisplay.setColour(juce::Label::textColourId, juce::Colour(0xff6b5b95));
        detectedKeyDisplay.setText("Detected: " + keyStr + modeStr
            + " (" + juce::String(detConf * 100.0f, 1) + "%)",
            juce::dontSendNotification);
    }
    else
    {
        detectedKeyDisplay.setColour(juce::Label::textColourId, juce::Colour(0xff444444));
        detectedKeyDisplay.setText("Detecting key...", juce::dontSendNotification);
    }

    bool autoMode = audioProcessor.params.autoKey->get();
    if (autoMode)
    {
        detectedKeyDisplay.setColour(juce::Label::textColourId, juce::Colour(0xff33ff88));
    }

    repaint();
}

void VocalTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();

    g.fillAll(juce::Colour(0xff111111));

    juce::Rectangle<int> headerArea(bounds.getX(), bounds.getY(), bounds.getWidth(), 40);
    g.setColour(juce::Colour(0xff1a1a2e));
    g.fillRect(headerArea);

    g.setColour(juce::Colour(0xff6b5b95));
    g.setFont(juce::Font(18.0f, juce::Font::bold));
    g.drawText("VOCALTUNE", headerArea.removeFromLeft(200), juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff33ff88));
    g.setFont(juce::Font(10.0f));
    g.drawText("PITCH CORRECTION ENGINE", headerArea.removeFromLeft(180), juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff2a2a2a));
    g.fillRect(bounds.getX(), bounds.getHeight() - 25, bounds.getWidth(), 25);

    int kbdHeight = 80;
    auto kbdArea = bounds.removeFromBottom(kbdHeight + 25);
    auto pitchGraphArea = kbdArea.removeFromTop(kbdHeight).reduced(10, 5);
    drawKeyboard(g, pitchGraphArea);
    drawPitchGraph(g, pitchGraphArea);

    auto contentArea = bounds.reduced(10, 5);
    contentArea.removeFromTop(40);

    auto controlsArea = contentArea.removeFromBottom(160);
    auto sliderArea = controlsArea.reduced(5, 5);

    int sliderWidth = sliderArea.getWidth() / 9;
    int sliderY = sliderArea.getY();

    auto drawSlider = [&](int idx, juce::Slider& slider)
    {
        slider.setBounds(sliderArea.getX() + idx * sliderWidth, sliderY + 15,
                         sliderWidth - 4, sliderArea.getHeight() - 15);
    };

    drawSlider(0, retuneSlider);
    drawSlider(1, formantSlider);
    drawSlider(2, vibratoRateSlider);
    drawSlider(3, vibratoDepthSlider);
    drawSlider(4, humanizeSlider);
    drawSlider(5, mixSlider);
    drawSlider(6, inputGainSlider);
    drawSlider(7, outputGainSlider);
    drawSlider(8, thresholdSlider);

    auto topControlsArea = contentArea.removeFromTop(50);
    keySlider.setBounds(topControlsArea.removeFromLeft(180).reduced(5, 5));
    autoKeyButton.setBounds(topControlsArea.removeFromLeft(60).reduced(5, 5));
    scaleCombo.setBounds(topControlsArea.removeFromLeft(150).reduced(5, 5));
    bypassButton.setBounds(topControlsArea.removeFromLeft(70).reduced(5, 5));
    soloButton.setBounds(topControlsArea.removeFromLeft(70).reduced(5, 5));

    auto displayArea = contentArea.reduced(10, 5);
    pitchDisplay.setBounds(displayArea.removeFromTop(40));
    noteDisplay.setBounds(displayArea.removeFromTop(25));
    confidenceDisplay.setBounds(displayArea.removeFromTop(20));
    detectedKeyDisplay.setBounds(displayArea.removeFromTop(20));

    statusLabel.setBounds(bounds.getX(), bounds.getHeight() - 25, bounds.getWidth() - 10, 25);

    auto vuArea = bounds.removeFromRight(30).reduced(5, 50).toFloat();
    float inLevel = 0.5f;
    float outLevel = 0.3f;
    drawVUMeter(g, vuArea.removeFromTop(vuArea.getHeight() / 2.0f - 5.0f), inLevel, true);
    drawVUMeter(g, vuArea.removeFromBottom(vuArea.getHeight()), outLevel, false);
}

void VocalTuneAudioProcessorEditor::resized()
{
}

void VocalTuneAudioProcessorEditor::drawKeyboard(juce::Graphics& g, juce::Rectangle<int> area)
{
    int numKeys = 24;
    float keyWidth = (float)area.getWidth() / numKeys;
    float keyHeight = (float)area.getHeight();

    int key = (int)audioProcessor.displayPitch.load();
    int targetKey = (int)audioProcessor.displayTargetPitch.load();

    g.setColour(juce::Colour(0xff1a1a1a));
    g.fillRect(area.toFloat());

    for (int i = 0; i < numKeys; ++i)
    {
        int noteInOctave = (i + 3) % 12;
        bool isBlack = (noteInOctave == 1 || noteInOctave == 3 || noteInOctave == 6
                        || noteInOctave == 8 || noteInOctave == 10);

        float x = (float)area.getX() + (float)i * keyWidth;
        float y = (float)area.getY();

        if (isBlack)
        {
            g.setColour(juce::Colour(0xff222222));
            g.fillRect(juce::Rectangle<float>(x, y, keyWidth + 1.0f, keyHeight * 0.6f));
            g.setColour(juce::Colour(0xff444444));
            g.drawRect(juce::Rectangle<float>(x, y, keyWidth + 1.0f, keyHeight * 0.6f), 0.5f);
        }
        else
        {
            g.setColour(juce::Colour(0xff333333));
            g.fillRect(juce::Rectangle<float>(x, y, keyWidth, keyHeight));
            g.setColour(juce::Colour(0xff555555));
            g.drawRect(juce::Rectangle<float>(x, y, keyWidth, keyHeight), 0.5f);
        }

        int midiNote = i + 36;
        if (midiNote == key && audioProcessor.displayHasPitch.load())
        {
            auto glowColour = juce::Colour(0x886b5b95);
            g.setColour(glowColour);
            g.fillRect(juce::Rectangle<float>(x + 1.0f, y + 1.0f, keyWidth - 1.0f, (isBlack ? keyHeight * 0.6f : keyHeight) - 1.0f));
        }
        if (midiNote == targetKey && audioProcessor.displayHasPitch.load())
        {
            g.setColour(juce::Colour(0xff33ff88));
            g.drawRect(juce::Rectangle<float>(x + 1.0f, y + 1.0f, keyWidth - 2.0f, (isBlack ? keyHeight * 0.6f : keyHeight) - 2.0f), 1.5f);
        }
    }
}

void VocalTuneAudioProcessorEditor::drawPitchGraph(juce::Graphics& g, juce::Rectangle<int> area)
{
    int graphHeight = 30;
    auto graphArea = juce::Rectangle<int>(area.getX(), area.getBottom() + 2, area.getWidth(), graphHeight);

    g.setColour(juce::Colour(0xff0a0a0a));
    g.fillRect(graphArea.toFloat());

    if (pitchHistory.size() < 2) return;

    g.setColour(juce::Colour(0xff6b5b95));
    float minPitch = 40.0f, maxPitch = 80.0f;

    float step = (float)graphArea.getWidth() / maxPitchHistory;
    int startIdx = std::max(0, (int)pitchHistory.size() - maxPitchHistory);

    for (size_t i = startIdx + 1; i < pitchHistory.size(); ++i)
    {
        float p1 = pitchHistory[i - 1];
        float p2 = pitchHistory[i];
        if (p1 <= 0 || p2 <= 0) continue;

        float y1 = graphArea.getBottom() - (p1 - minPitch) / (maxPitch - minPitch) * graphHeight;
        float y2 = graphArea.getBottom() - (p2 - minPitch) / (maxPitch - minPitch) * graphHeight;
        float x1 = graphArea.getX() + (i - 1 - startIdx) * step;
        float x2 = graphArea.getX() + (i - startIdx) * step;

        g.drawLine(x1, y1, x2, y2, 1.5f);
    }
}

void VocalTuneAudioProcessorEditor::drawVUMeter(juce::Graphics& g, juce::Rectangle<float> area,
                                                  float level, bool isInput)
{
    g.setColour(juce::Colour(0xff222222));
    g.fillRoundedRectangle(area, 3.0f);

    float fillHeight = area.getHeight() * level;

    juce::Colour vuColour;
    if (level < 0.5f)
        vuColour = juce::Colour(0xff33ff88);
    else if (level < 0.8f)
        vuColour = juce::Colour(0xffffcc00);
    else
        vuColour = juce::Colour(0xffff4444);

    g.setColour(vuColour);
    g.fillRoundedRectangle(
        area.getX() + 2,
        area.getBottom() - fillHeight,
        area.getWidth() - 4,
        fillHeight, 2.0f);

    g.setColour(juce::Colour(0xff555555));
    g.setFont(9.0f);
    g.drawText(isInput ? "IN" : "OUT", area, juce::Justification::centredBottom);
}
