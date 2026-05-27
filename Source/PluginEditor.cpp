#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DspUtils.h"

//==============================================================================
PitchGraph::PitchGraph(VocalTuneAudioProcessor& p)
    : audioProcessor(p)
{
}

float PitchGraph::timeToX(double time) const
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);
    double relTime = time - playheadTime;
    return bounds.getX() + (float)((relTime + visibleDuration) / visibleDuration) * bounds.getWidth();
}

float PitchGraph::midiToY(float midiNote) const
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);
    float norm = 1.0f - (midiNote - minMidi) / (maxMidi - minMidi);
    return bounds.getY() + norm * bounds.getHeight();
}

double PitchGraph::xToTime(float x) const
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);
    double norm = (x - bounds.getX()) / bounds.getWidth();
    return playheadTime - visibleDuration + norm * visibleDuration;
}

float PitchGraph::yToMidi(float y) const
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);
    float norm = (y - bounds.getY()) / bounds.getHeight();
    return maxMidi - norm * (maxMidi - minMidi);
}

void PitchGraph::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);

    g.setColour(juce::Colour(0xff0a0a0a));
    g.fillRoundedRectangle(bounds, 4.0f);

    drawGrid(g, bounds);
    drawPitchLine(g, bounds);
    drawCorrectionPoints(g, bounds);
}

void PitchGraph::drawGrid(juce::Graphics& g, juce::Rectangle<float> area)
{
    // Horizontal lines for each semitone
    g.setColour(juce::Colour(0x22ffffff));
    for (int note = (int)minMidi; note <= (int)maxMidi; ++note)
    {
        float y = midiToY((float)note);
        if (note % 12 == 0)
        {
            g.setColour(juce::Colour(0x44ffffff));
            g.drawHorizontalLine((int)y, area.getX() + 30.0f, area.getRight());
        }

        // Note labels on left
        if (note % 12 == 0)
        {
            g.setColour(juce::Colour(0x66ffffff));
            g.setFont(9.0f);
            int octave = (note / 12) - 1;
            juce::String label = noteNames[0] + juce::String(octave);
            g.drawText(label, area.getX(), y - 6.0f, 28.0f, 12.0f, juce::Justification::centredRight);
        }
    }

    // Vertical time markers
    g.setColour(juce::Colour(0x22ffffff));
    for (int t = 1; t <= 4; ++t)
    {
        float x = timeToX(playheadTime - t + 1);
        g.drawVerticalLine((int)x, area.getY(), area.getBottom());
    }
}

void PitchGraph::drawPitchLine(juce::Graphics& g, juce::Rectangle<float> area)
{
    if (pitchHistory.empty())
        return;

    g.setColour(juce::Colour(0xff6b5b95));
    juce::Path path;
    bool first = true;

    for (auto& [time, midi] : pitchHistory)
    {
        if (time < playheadTime - visibleDuration || time > playheadTime)
            continue;
        if (midi < minMidi || midi > maxMidi)
            continue;

        float x = timeToX(time);
        float y = midiToY(midi);
        if (std::isnan(x) || std::isnan(y))
            continue;

        if (first)
        {
            path.startNewSubPath(x, y);
            first = false;
        }
        else
        {
            path.lineTo(x, y);
        }
    }

    g.strokePath(path, juce::PathStrokeType(1.5f));
}

void PitchGraph::drawCorrectionPoints(juce::Graphics& g, juce::Rectangle<float> area)
{
    auto points = audioProcessor.getCorrectionPoints();
    if (points.empty())
        return;

    // Draw correction line
    juce::Path path;
    bool first = true;
    for (auto& pt : points)
    {
        if (pt.timeSeconds < playheadTime - visibleDuration || pt.timeSeconds > playheadTime)
            continue;
        if (pt.midiNote < minMidi || pt.midiNote > maxMidi)
            continue;

        float x = timeToX(pt.timeSeconds);
        float y = midiToY(pt.midiNote);
        if (std::isnan(x) || std::isnan(y))
            continue;

        if (first)
        {
            path.startNewSubPath(x, y);
            first = false;
        }
        else
        {
            path.lineTo(x, y);
        }
    }
    g.setColour(juce::Colour(0xff33ff88));
    g.strokePath(path, juce::PathStrokeType(2.0f));

    // Draw points
    for (size_t i = 0; i < points.size(); ++i)
    {
        auto& pt = points[i];
        if (pt.timeSeconds < playheadTime - visibleDuration || pt.timeSeconds > playheadTime)
            continue;

        float x = timeToX(pt.timeSeconds);
        float y = midiToY(pt.midiNote);
        if (std::isnan(x) || std::isnan(y))
            continue;

        juce::Colour dotColour = (i == (size_t)dragIndex && dragging)
            ? juce::Colour(0xffff4444)
            : juce::Colour(0xff33ff88);

        g.setColour(dotColour);
        g.fillEllipse(x - 4.0f, y - 4.0f, 8.0f, 8.0f);
    }
}

int PitchGraph::findNearestPoint(const juce::MouseEvent& e, juce::Rectangle<float> area, float maxDistPixels)
{
    auto points = audioProcessor.getCorrectionPoints();
    if (points.empty())
        return -1;

    float mx = e.position.x;
    float my = e.position.y;

    int nearest = -1;
    float nearestDist = maxDistPixels;

    for (size_t i = 0; i < points.size(); ++i)
    {
        float x = timeToX(points[i].timeSeconds);
        float y = midiToY(points[i].midiNote);
        float dist = std::sqrt((mx - x) * (mx - x) + (my - y) * (my - y));
        if (dist < nearestDist)
        {
            nearestDist = dist;
            nearest = (int)i;
        }
    }

    return nearest;
}

void PitchGraph::mouseDown(const juce::MouseEvent& e)
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);
    if (!bounds.contains(e.position))
        return;

    if (e.mods.isRightButtonDown())
    {
        int idx = findNearestPoint(e, bounds);
        if (idx >= 0)
        {
            auto points = audioProcessor.getCorrectionPoints();
            points.erase(points.begin() + idx);
            audioProcessor.setCorrectionPoints(points);
        }
        return;
    }

    dragIndex = findNearestPoint(e, bounds);
    if (dragIndex >= 0)
    {
        dragging = true;
        return;
    }

    // Add new correction point
    if (!audioProcessor.params.graphMode->get())
        return;

    double time = xToTime(e.position.x);
    float midi = yToMidi(e.position.y);
    midi = std::round(midi);

    auto points = audioProcessor.getCorrectionPoints();
    points.push_back({time, midi});
    std::sort(points.begin(), points.end(),
              [](auto& a, auto& b) { return a.timeSeconds < b.timeSeconds; });

    for (size_t i = 0; i < points.size(); ++i)
    {
        if (points[i].timeSeconds == time && points[i].midiNote == midi)
        {
            dragIndex = (int)i;
            dragging = true;
            break;
        }
    }

    audioProcessor.setCorrectionPoints(points);
}

void PitchGraph::mouseDrag(const juce::MouseEvent& e)
{
    if (!dragging || dragIndex < 0)
        return;

    auto points = audioProcessor.getCorrectionPoints();
    if (dragIndex >= (int)points.size())
        return;

    double time = xToTime(e.position.x);
    float midi = yToMidi(e.position.y);
    midi = std::round(midi);

    points[dragIndex].timeSeconds = time;
    points[dragIndex].midiNote = midi;
    std::sort(points.begin(), points.end(),
              [](auto& a, auto& b) { return a.timeSeconds < b.timeSeconds; });

    // Update drag index after sort
    for (size_t i = 0; i < points.size(); ++i)
    {
        if (points[i].timeSeconds == time)
        {
            dragIndex = (int)i;
            break;
        }
    }

    audioProcessor.setCorrectionPoints(points);
    repaint();
}

void PitchGraph::mouseUp(const juce::MouseEvent&)
{
    dragging = false;
    dragIndex = -1;
}

void PitchGraph::mouseDoubleClick(const juce::MouseEvent& e)
{
    auto bounds = getLocalBounds().toFloat().reduced(4.0f);
    if (!bounds.contains(e.position))
        return;

    int idx = findNearestPoint(e, bounds);
    if (idx >= 0)
    {
        auto points = audioProcessor.getCorrectionPoints();
        points.erase(points.begin() + idx);
        audioProcessor.setCorrectionPoints(points);
    }
}

//==============================================================================
VocalTuneAudioProcessorEditor::VocalTuneAudioProcessorEditor(VocalTuneAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p),
      pitchGraph(p),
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
      autoKeyAttachment(p.apvts, "autoKey", autoKeyButton),
      graphModeAttachment(p.apvts, "graphMode", graphModeButton)
{
    setSize(900, 600);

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

    // Key combo box
    for (int i = 0; i < 12; ++i)
        keyCombo.addItem(noteNames[i], i + 1);
    keyCombo.setSelectedId((int)audioProcessor.params.key->get() + 1);
    keyCombo.setColour(juce::ComboBox::backgroundColourId, juce::Colour(0xff2a2a2a));
    keyCombo.setColour(juce::ComboBox::textColourId, juce::Colour(0xffcccccc));
    keyCombo.setColour(juce::ComboBox::outlineColourId, juce::Colour(0xff444444));
    keyCombo.setColour(juce::ComboBox::arrowColourId, juce::Colour(0xff888888));
    keyCombo.onChange = [this]()
    {
        int selected = keyCombo.getSelectedId() - 1;
        audioProcessor.params.key->setValueNotifyingHost(selected / 11.0f);
    };
    addAndMakeVisible(keyCombo);
    keyLabel.setText("Key", juce::dontSendNotification);
    keyLabel.setColour(juce::Label::textColourId, juce::Colour(0xff888888));
    keyLabel.attachToComponent(&keyCombo, true);
    addAndMakeVisible(keyLabel);

    // Scale combo box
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

    autoKeyButton.setButtonText("AUTO KEY");
    autoKeyButton.setTooltip("Auto-detect key from audio");
    autoKeyButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff6b5b95));
    autoKeyButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff6b5b95));
    addAndMakeVisible(autoKeyButton);

    graphModeButton.setButtonText("GRAPH");
    graphModeButton.setTooltip("Manual pitch graph editing mode");
    graphModeButton.setColour(juce::ToggleButton::textColourId, juce::Colour(0xff33ff88));
    graphModeButton.setColour(juce::ToggleButton::tickColourId, juce::Colour(0xff33ff88));
    addAndMakeVisible(graphModeButton);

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
    statusLabel.setText("VocalTune v1.1", juce::dontSendNotification);
    addAndMakeVisible(statusLabel);

    addAndMakeVisible(pitchGraph);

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
    double playhead = audioProcessor.displayPlayhead.load();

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

        pitchHistory.push_back({playhead, pitch});
        while (pitchHistory.size() > 3000)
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
        detectedKeyDisplay.setColour(juce::Label::textColourId, juce::Colour(0xff33ff88));

    // Sync key combo with parameter
    int currentKey = (int)audioProcessor.params.key->get();
    if (keyCombo.getSelectedId() != currentKey + 1)
        keyCombo.setSelectedId(currentKey + 1, juce::dontSendNotification);

    // Update pitch graph
    pitchGraph.setPitchHistory(pitchHistory);
    pitchGraph.setPlayheadTime(playhead);
    pitchGraph.setHasPitch(hasPitch);

    repaint();
}

void VocalTuneAudioProcessorEditor::paint(juce::Graphics& g)
{
    auto bounds = getLocalBounds();

    g.fillAll(juce::Colour(0xff111111));

    // Header
    juce::Rectangle<int> headerArea(bounds.getX(), bounds.getY(), bounds.getWidth(), 40);
    g.setColour(juce::Colour(0xff1a1a2e));
    g.fillRect(headerArea);

    g.setColour(juce::Colour(0xff6b5b95));
    g.setFont(juce::Font(18.0f, juce::Font::bold));
    g.drawText("VOCALTUNE", headerArea.removeFromLeft(200), juce::Justification::centredLeft);

    g.setColour(juce::Colour(0xff33ff88));
    g.setFont(juce::Font(10.0f));
    bool graphMode = audioProcessor.params.graphMode->get();
    g.drawText(graphMode ? "GRAPH EDIT MODE" : "PITCH CORRECTION ENGINE",
               headerArea.removeFromLeft(200), juce::Justification::centredLeft);

    // Bottom bar
    g.setColour(juce::Colour(0xff2a2a2a));
    g.fillRect(bounds.getX(), bounds.getHeight() - 25, bounds.getWidth(), 25);

    int kbdHeight = 80;
    auto kbdArea = bounds.removeFromBottom(kbdHeight + 25);
    auto pitchGraphArea = kbdArea.removeFromTop(kbdHeight).reduced(10, 5);
    drawKeyboard(g, pitchGraphArea);

    auto contentArea = bounds.reduced(10, 5);
    contentArea.removeFromTop(40);

    // Graph editor takes most of the space
    auto graphArea = contentArea.removeFromTop(180).reduced(5, 5);
    pitchGraph.setBounds(graphArea);

    // Controls area below graph
    auto controlsArea = contentArea.removeFromBottom(200);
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

    // Top control row
    auto topControlsArea = contentArea.removeFromTop(50);
    keyLabel.setBounds(topControlsArea.getX(), topControlsArea.getY(), 30, 20);
    keyCombo.setBounds(topControlsArea.removeFromLeft(80).reduced(5, 5));
    autoKeyButton.setBounds(topControlsArea.removeFromLeft(85).reduced(5, 5));
    scaleLabel.setBounds(topControlsArea.getX(), topControlsArea.getY(), 40, 20);
    scaleCombo.setBounds(topControlsArea.removeFromLeft(140).reduced(5, 5));
    graphModeButton.setBounds(topControlsArea.removeFromLeft(70).reduced(5, 5));
    bypassButton.setBounds(topControlsArea.removeFromLeft(75).reduced(5, 5));
    soloButton.setBounds(topControlsArea.removeFromLeft(70).reduced(5, 5));

    // Display area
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
