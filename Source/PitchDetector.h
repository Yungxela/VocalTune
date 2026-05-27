#pragma once
#include "DspUtils.h"
#include <vector>
#include <atomic>

class PitchDetector
{
public:
    PitchDetector();
    ~PitchDetector() = default;

    void prepare(double sampleRate, int maxBlockSize);
    void processBlock(const float* samples, int numSamples) noexcept;
    float getCurrentPitch() const noexcept { return currentPitchHz; }
    float getCurrentMidiNote() const noexcept { return currentMidiNote; }
    float getConfidence() const noexcept { return currentConfidence; }
    bool isPitched() const noexcept { return hasPitch; }
    void reset() noexcept;

    void setThreshold(float t) noexcept { threshold = juce::jlimit(0.01f, 0.5f, t); }

private:
    struct YINResult {
        float period = 0.0f;
        float confidence = 0.0f;
    };

    YINResult yinPitchDetection(const float* audioData, int length, int sampleRate) noexcept;
    float computeDifferenceFunction(const float* audioData, int length, int tau) noexcept;
    void applyTemporalSmoothing(float newPitchHz) noexcept;

    static constexpr int yinBufferSize = 2048;
    static constexpr int hopSize = 256;
    static constexpr int minPeriod = 20;
    static constexpr int maxPeriod = 800;
    static constexpr float minFreq = 50.0f;
    static constexpr float maxFreq = 1600.0f;

    DspUtils::CircularBuffer<float> audioBuffer;
    double sampleRate = 44100.0;
    float currentPitchHz = 0.0f;
    float currentMidiNote = 0.0f;
    float currentConfidence = 0.0f;
    float smoothedPitchHz = 0.0f;
    float threshold = 0.1f;
    bool hasPitch = false;
    int samplesSinceLastProcess = 0;
    int accumulatedSamples = 0;

    std::vector<float> yinBuffer;
    std::vector<float> tempBuffer;
    bool prepared = false;
};
