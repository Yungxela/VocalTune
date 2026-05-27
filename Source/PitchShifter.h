#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <memory>

class PitchShifter
{
public:
    PitchShifter();
    ~PitchShifter() = default;

    void prepare(double sampleRate, int maxBlockSize);
    void processBlock(const float* input, float* output, int numSamples,
                      float pitchShiftRatio, float formantShift,
                      bool preserveFormants) noexcept;
    void reset() noexcept;

    int getLatencySamples() const noexcept { return fftSize - hopSize; }

private:
    void processFrame(const float* inputFrame, float* outputFrame,
                      float pitchShiftRatio, float formantShift,
                      bool preserveFormants,
                      int fftSize, int hopSize) noexcept;

    void spectralEnvelope(const std::complex<float>* spectrum,
                          float* envelope, int numBins,
                          int numCepstralCoeffs) noexcept;

    static constexpr int fftOrder = 11;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int hopSize = fftSize / 4;
    static constexpr int numBins = fftSize / 2;

    std::unique_ptr<juce::dsp::FFT> fft;
    double sampleRate = 44100.0;

    std::vector<float> window;
    std::vector<float> inputBuffer;
    std::vector<float> outputBuffer;
    std::vector<float> accumulatedOutput;
    int writePos = 0;
    int samplesAvailable = 0;

    std::vector<std::complex<float>> fftBuffer;
    std::vector<float> magnitude;
    std::vector<float> phase;
    std::vector<float> lastPhase;
    std::vector<float> envelope;
    std::vector<float> tempBuffer;

    bool prepared = false;

    juce::Random rng;
};
