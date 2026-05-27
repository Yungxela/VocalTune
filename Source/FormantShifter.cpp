#include "FormantShifter.h"
#include "DspUtils.h"
#include <cmath>
#include <algorithm>

FormantShifter::FormantShifter()
{
    fft = std::make_unique<juce::dsp::FFT>(fftOrder);

    window.resize(fftSize);
    for (int i = 0; i < fftSize; ++i)
        window[i] = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * i / (fftSize - 1)));

    fftBuffer.resize(fftSize);
    envelope.resize(numBins);
    detectedFormants.resize(5, 0.0f);
    binFrequencies.resize(numBins);

    formantFilter = std::make_unique<juce::dsp::IIR::Filter<float>>();
}

void FormantShifter::prepare(double sr, int)
{
    sampleRate = sr;
    reset();

    for (int i = 0; i < numBins; ++i)
        binFrequencies[i] = (float)i * (float)(sr / fftSize);

    prepared = true;
}

void FormantShifter::reset() noexcept
{
    if (!prepared) return;
    formantFilter->reset();
    std::fill(detectedFormants.begin(), detectedFormants.end(), 0.0f);
}

void FormantShifter::processBlock(const float* input, float* output, int numSamples,
                                   float formantShiftSemitones) noexcept
{
    if (!prepared || !isEnabled)
    {
        if (output != input)
            std::copy(input, input + numSamples, output);
        return;
    }

    if (std::abs(formantShiftSemitones) < 0.5f)
    {
        if (output != input)
            std::copy(input, input + numSamples, output);
        return;
    }

    float shiftRatio = std::pow(2.0f, formantShiftSemitones / 12.0f);

    analyzeFormants(input, std::min(numSamples, fftSize));

    if (shiftRatio > 0.5f && shiftRatio < 2.0f)
    {
        float newFreq = detectedFormants[0] * shiftRatio;
        if (newFreq > 50.0f && newFreq < sampleRate * 0.45f)
        {
            juce::dsp::IIR::Coefficients<float>::Ptr coeffs =
                juce::dsp::IIR::Coefficients<float>::makeBandPass(
                    sampleRate, newFreq, formantQ);

            if (coeffs != nullptr)
            {
                formantFilter->coefficients = coeffs;
                for (int i = 0; i < numSamples; ++i)
                    output[i] = formantFilter->processSample(input[i]);
                return;
            }
        }
    }

    if (output != input)
        std::copy(input, input + numSamples, output);
}

void FormantShifter::analyzeFormants(const float* buffer, int numSamples) noexcept
{
    if (numSamples < fftSize) return;

    for (int i = 0; i < fftSize; ++i)
        fftBuffer[i] = std::complex<float>(buffer[i] * window[i], 0.0f);

    fft->perform(fftBuffer.data(), fftBuffer.data(), false);

    for (int i = 0; i < numBins; ++i)
        envelope[i] = std::abs(fftBuffer[i]);

    // Simple formant peak picking
    int formantCount = 0;
    float minFormantFreq = 200.0f;
    float maxFormantFreq = 4000.0f;

    for (int i = 2; i < numBins - 2 && formantCount < 5; ++i)
    {
        float freq = binFrequencies[i];
        if (freq < minFormantFreq || freq > maxFormantFreq) continue;

        if (envelope[i] > envelope[i-1] && envelope[i] > envelope[i-2]
            && envelope[i] > envelope[i+1] && envelope[i] > envelope[i+2])
        {
            // Parabolic interpolation for accurate peak
            float peakOffset = DspUtils::parabolicInterpolation(
                std::log(envelope[i-1] + 1e-10f),
                std::log(envelope[i] + 1e-10f),
                std::log(envelope[i+1] + 1e-10f));

            if (envelope[i] > 0.01f)
            {
                detectedFormants[formantCount] = freq + peakOffset * binFrequencies[1];
                formantCount++;
            }
        }
    }

    while (formantCount < 5)
        detectedFormants[formantCount++] = 0.0f;
}
