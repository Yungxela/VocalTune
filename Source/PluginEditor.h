#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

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
    void drawPitchGraph(juce::Graphics& g, juce::Rectangle<int> area);
    void drawVUMeter(juce::Graphics& g, juce::Rectangle<float> area, float level, bool isInput);

    VocalTuneAudioProcessor& audioProcessor;

    juce::Slider keySlider;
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

    juce::AudioProcessorValueTreeState::SliderAttachment keyAttachment;
    juce::AudioProcessorValueTreeState::ComboBoxAttachment scaleAttachment;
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

    std::vector<float> pitchHistory;
    static constexpr int maxPitchHistory = 256;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalTuneAudioProcessorEditor)
};
