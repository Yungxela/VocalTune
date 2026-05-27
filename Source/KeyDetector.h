#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <memory>
#include <atomic>

class KeyDetector
{
public:
    KeyDetector();
    ~KeyDetector() = default;

    void prepare(double sampleRate, int maxBlockSize);
    void processBlock(const float* samples, int numSamples) noexcept;
    void reset() noexcept;

    int getDetectedKeyIndex() const noexcept { return detectedKeyIndex; }
    int getDetectedScaleType() const noexcept { return detectedScaleType; }
    float getDetectionConfidence() const noexcept { return detectionConfidence; }
    bool hasDetection() const noexcept { return hasResult; }

    void forceAnalyze() noexcept;
    void resetDetection() noexcept;

private:
    void computeChromaFrame(const float* frame, int numSamples) noexcept;
    void updateKeyDetection() noexcept;
    void accumulateChroma(const float* chromaFrame) noexcept;
    float computeCorrelation(const float* chroma, const float* profile) const noexcept;

    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int numChromaBins = 12;
    static constexpr int chromaHop = 2048;
    static constexpr int framesForDetection = 43;

    std::unique_ptr<juce::dsp::FFT> fft;
    double sampleRate = 44100.0;

    std::vector<float> window;
    std::vector<std::complex<float>> fftBuffer;
    std::vector<float> currentChroma;
    std::vector<float> accumulatedChroma;
    std::vector<int> binToChroma;
    std::vector<float> magnitudeBuffer;

    float runningChromaSum[numChromaBins] = {};
    int chromaFrameCount = 0;
    int samplesSinceLastChroma = 0;

    int detectedKeyIndex = 0;
    int detectedScaleType = 1;
    float detectionConfidence = 0.0f;
    bool hasResult = false;
    bool prepared = false;

    static constexpr float majorProfile[12] = {
        6.35f, 2.23f, 3.48f, 2.33f, 4.38f, 4.09f,
        2.52f, 5.19f, 2.39f, 3.66f, 2.29f, 2.88f
    };

    static constexpr float minorProfile[12] = {
        6.33f, 2.68f, 3.52f, 5.38f, 2.60f, 3.53f,
        2.54f, 4.75f, 3.98f, 2.69f, 3.34f, 3.17f
    };
};
