#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

class PitchGraph : public juce::Component
{
public:
    PitchGraph(VocalTuneAudioProcessor& p);

    void paint(juce::Graphics& g) override;
    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseUp(const juce::MouseEvent& e) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    void setPitchHistory(const std::vector<std::pair<double, float>>& history) { pitchHistory = history; }
    void setPlayheadTime(double t) { playheadTime = t; }
    void setHasPitch(bool h) { hasCurrentPitch = h; }

    float timeToX(double time) const;
    float midiToY(float midiNote) const;
    double xToTime(float x) const;
    float yToMidi(float y) const;

private:
    VocalTuneAudioProcessor& audioProcessor;
    std::vector<std::pair<double, float>> pitchHistory;
    double playheadTime = 0.0;
    bool hasCurrentPitch = false;

    int dragIndex = -1;
    bool dragging = false;

    static constexpr float minMidi = 36.0f;
    static constexpr float maxMidi = 84.0f;
    static constexpr double visibleDuration = 4.0;

    void drawGrid(juce::Graphics& g, juce::Rectangle<float> area);
    void drawPitchLine(juce::Graphics& g, juce::Rectangle<float> area);
    void drawCorrectionPoints(juce::Graphics& g, juce::Rectangle<float> area);
    int findNearestPoint(const juce::MouseEvent& e, juce::Rectangle<float> area, float maxDistPixels = 10.0f);
};

class VocalTuneAudioProcessorEditor : public juce::AudioProcessorEditor,
                                       public juce::Timer
{
public:
    explicit VocalTuneAudioProcessorEditor(VocalTuneAudioProcessor&);
    ~VocalTuneAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    void drawKeyboard(juce::Graphics& g, juce::Rectangle<int> area);
    void drawVUMeter(juce::Graphics& g, juce::Rectangle<float> area, float level, bool isInput);

    VocalTuneAudioProcessor& audioProcessor;

    PitchGraph pitchGraph;

    juce::ComboBox keyCombo;
    juce::ComboBox scaleCombo;
    juce::Slider retuneSlider;
    juce::Slider formantSlider;
    juce::Slider vibratoRateSlider;
    juce::Slider vibratoDepthSlider;
    juce::Slider humanizeSlider;
    juce::Slider mixSlider;
    juce::Slider inputGainSlider;
    juce::Slider outputGainSlider;
    juce::Slider thresholdSlider;
    juce::ToggleButton bypassButton;
    juce::ToggleButton soloButton;
    juce::ToggleButton autoKeyButton;
    juce::ToggleButton graphModeButton;

    juce::Label keyLabel;
    juce::Label scaleLabel;
    juce::Label retuneLabel;
    juce::Label formantLabel;
    juce::Label vibratoRateLabel;
    juce::Label vibratoDepthLabel;
    juce::Label humanizeLabel;
    juce::Label mixLabel;
    juce::Label inputGainLabel;
    juce::Label outputGainLabel;
    juce::Label thresholdLabel;

    juce::Label pitchDisplay;
    juce::Label noteDisplay;
    juce::Label confidenceDisplay;
    juce::Label detectedKeyDisplay;
    juce::Label statusLabel;

    juce::AudioProcessorValueTreeState::SliderAttachment retuneAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment formantAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment vibratoRateAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment vibratoDepthAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment humanizeAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment mixAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment inputGainAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment outputGainAttachment;
    juce::AudioProcessorValueTreeState::SliderAttachment thresholdAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment bypassAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment soloAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment autoKeyAttachment;
    juce::AudioProcessorValueTreeState::ButtonAttachment graphModeAttachment;

    std::vector<std::pair<double, float>> pitchHistory;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalTuneAudioProcessorEditor)
};
