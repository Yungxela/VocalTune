#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "PitchDetector.h"
#include "PitchShifter.h"
#include "FormantShifter.h"
#include "ScaleQuantizer.h"
#include "KeyDetector.h"
#include "PluginParams.h"

class VocalTuneAudioProcessor : public juce::AudioProcessor
{
public:
    VocalTuneAudioProcessor();
    ~VocalTuneAudioProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "VocalTune"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    PluginParams params;

    PitchDetector pitchDetector;
    ScaleQuantizer scaleQuantizer;
    PitchShifter pitchShifter;
    FormantShifter formantShifter;
    KeyDetector keyDetector;

    std::atomic<float> displayPitch{0.0f};
    std::atomic<float> displayTargetPitch{0.0f};
    std::atomic<float> displayConfidence{0.0f};
    std::atomic<bool> displayHasPitch{false};
    std::atomic<int> displayDetectedKey{0};
    std::atomic<int> displayDetectedScale{1};
    std::atomic<float> displayDetectConfidence{0.0f};
    std::atomic<bool> displayHasDetection{false};

private:
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(VocalTuneAudioProcessor)
};
