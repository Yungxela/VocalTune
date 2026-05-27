#pragma once
#include <juce_dsp/juce_dsp.h>
#include <vector>
#include <memory>

class FormantShifter
{
public:
    FormantShifter();
    ~FormantShifter() = default;

    void prepare(double sampleRate, int maxBlockSize);
    void processBlock(const float* input, float* output, int numSamples,
                      float formantShiftSemitones) noexcept;
    void reset() noexcept;

    void setQ(float q) noexcept { formantQ = juce::jlimit(0.5f, 20.0f, q); }
    void setEnabled(bool enabled) noexcept { isEnabled = enabled; }

private:
    void analyzeFormants(const float* buffer, int numSamples) noexcept;

    static constexpr int fftOrder = 10;
    static constexpr int fftSize = 1 << fftOrder;
    static constexpr int numBins = fftSize / 2;

    std::unique_ptr<juce::dsp::FFT> fft;
    std::unique_ptr<juce::dsp::IIR::Filter<float>> formantFilter;
    double sampleRate = 44100.0;

    std::vector<float> window;
    std::vector<std::complex<float>> fftBuffer;
    std::vector<float> envelope;
    std::vector<float> detectedFormants;
    std::vector<float> binFrequencies;

    float formantQ = 5.0f;
    bool isEnabled = true;
    bool prepared = false;
};
