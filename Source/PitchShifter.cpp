#include "PitchShifter.h"
#include "DspUtils.h"
#include <cmath>
#include <algorithm>

PitchShifter::PitchShifter()
{
    fft = std::make_unique<juce::dsp::FFT>(fftOrder);

    window.resize(fftSize);
    for (int i = 0; i < fftSize; ++i)
        window[i] = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * i / (fftSize - 1)));

    float winSum = 0.0f;
    for (int i = 0; i < fftSize; ++i)
        winSum += window[i] * window[i];
    float norm = (float)hopSize / winSum;
    for (int i = 0; i < fftSize; ++i)
        window[i] *= std::sqrt(norm);

    magnitude.resize(numBins);
    analysisPhase.resize(numBins);
    lastAnalysisPhase.resize(numBins);
    synthesisPhase.resize(numBins);
    shiftedMag.resize(numBins);
    tempBuffer.resize(fftSize);
    fftBuffer.resize(fftSize);
    outputBuffer.resize(fftSize);
}

void PitchShifter::prepare(double sr, int maxBlockSize)
{
    sampleRate = sr;
    reset();
    prepared = true;
}

void PitchShifter::reset() noexcept
{
    if (!prepared) return;
    int bufferSize = fftSize * 2 + hopSize;
    inputBuffer.assign(bufferSize, 0.0f);
    accumulatedOutput.assign(bufferSize, 0.0f);
    writePos = 0;
    samplesAvailable = 0;
    std::fill(lastAnalysisPhase.begin(), lastAnalysisPhase.end(), 0.0f);
    std::fill(synthesisPhase.begin(), synthesisPhase.end(), 0.0f);
}

void PitchShifter::processBlock(const float* input, float* output, int numSamples,
                                 float pitchShiftRatio, float formantShift,
                                 bool preserveFormants) noexcept
{
    (void)formantShift;
    (void)preserveFormants;

    if (!prepared || pitchShiftRatio <= 0.0f)
    {
        if (output != input)
            std::copy(input, input + numSamples, output);
        return;
    }

    int bufSize = (int)inputBuffer.size();

    // 1. Write input samples to ring buffer
    for (int i = 0; i < numSamples; ++i)
    {
        inputBuffer[writePos] = input[i];
        writePos = (writePos + 1) % bufSize;
    }
    samplesAvailable += numSamples;

    // 2. Process as many FFT frames as possible
    int readPtr = (writePos - samplesAvailable + bufSize * 2) % bufSize;
    while (samplesAvailable >= fftSize)
    {
        for (int j = 0; j < fftSize; ++j)
            tempBuffer[j] = inputBuffer[(readPtr + j) % bufSize];

        processFrame(tempBuffer.data(), outputBuffer.data(),
                     pitchShiftRatio, fftSize, hopSize);

        for (int j = 0; j < fftSize; ++j)
        {
            int idx = (readPtr + j) % (int)accumulatedOutput.size();
            accumulatedOutput[idx] += outputBuffer[j];
        }

        readPtr = (readPtr + hopSize) % bufSize;
        samplesAvailable -= hopSize;
    }

    // 3. Read output with fixed latency (one full frame)
    int latency = fftSize;
    int outStart = (writePos - numSamples - latency + bufSize * 2) % bufSize;
    for (int i = 0; i < numSamples; ++i)
    {
        int idx = (outStart + i) % (int)accumulatedOutput.size();
        output[i] = accumulatedOutput[idx];
        accumulatedOutput[idx] = 0.0f;
    }
}

void PitchShifter::processFrame(const float* inputFrame, float* outputFrame,
                                 float pitchShiftRatio,
                                 int fftSize_, int hopSize_) noexcept
{
    // Window input
    for (int i = 0; i < fftSize_; ++i)
        tempBuffer[i] = inputFrame[i] * window[i];

    // FFT
    for (int i = 0; i < fftSize_; ++i)
        fftBuffer[i] = std::complex<float>(tempBuffer[i], 0.0f);
    fft->perform(fftBuffer.data(), fftBuffer.data(), false);

    // Extract magnitude and phase, compute instantaneous frequency
    // Clear shifted magnitude for this frame
    std::fill(shiftedMag.begin(), shiftedMag.end(), 0.0f);

    float binToHz = (float)sampleRate / fftSize_;
    float hopToRad = 2.0f * juce::MathConstants<float>::pi * hopSize_ / fftSize_;
    float radToHz = (float)sampleRate / (2.0f * juce::MathConstants<float>::pi * hopSize_);

    for (int i = 0; i < numBins; ++i)
    {
        float mag = std::abs(fftBuffer[i]);
        float ph = std::arg(fftBuffer[i]);
        magnitude[i] = mag;
        analysisPhase[i] = ph;

        if (mag < 1e-6f)
            continue;

        // Instantaneous frequency estimation from phase difference
        float delta = ph - lastAnalysisPhase[i] - (float)i * hopToRad;
        // Principal argument (wrap to [-pi, pi])
        delta = std::fmod(delta + juce::MathConstants<float>::pi,
                          2.0f * juce::MathConstants<float>::pi);
        if (delta < 0) delta += 2.0f * juce::MathConstants<float>::pi;
        delta -= juce::MathConstants<float>::pi;

        float instFreq = (float)i * binToHz + delta * radToHz;

        // Pitch shift
        float synthFreq = instFreq * pitchShiftRatio;

        // Map to synthesis bin
        float synthBinFloat = synthFreq / binToHz;
        int synthBin = (int)(synthBinFloat + 0.5f);

        if (synthBin >= 0 && synthBin < numBins)
        {
            shiftedMag[synthBin] += mag;

            // Accumulate synthesis phase
            synthesisPhase[synthBin] += 2.0f * juce::MathConstants<float>::pi
                * synthFreq * hopSize_ / (float)sampleRate;
        }

        lastAnalysisPhase[i] = ph;
    }

    // Reconstruct spectrum
    for (int i = 0; i < numBins; ++i)
    {
        float real = shiftedMag[i] * std::cos(synthesisPhase[i]);
        float imag = shiftedMag[i] * std::sin(synthesisPhase[i]);
        fftBuffer[i] = std::complex<float>(real, imag);
    }

    // Hermitian symmetry for upper bins
    for (int i = numBins; i < fftSize_; ++i)
        fftBuffer[i] = std::conj(fftBuffer[fftSize_ - i]);

    // IFFT
    fft->perform(fftBuffer.data(), fftBuffer.data(), true);

    // Window and output
    for (int i = 0; i < fftSize_; ++i)
        outputFrame[i] = fftBuffer[i].real() / (float)fftSize_ * window[i];
}
