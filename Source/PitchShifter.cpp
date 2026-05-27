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

    fftBuffer.resize(fftSize);
    magnitude.resize(numBins);
    phase.resize(numBins);
    lastPhase.resize(numBins);
    envelope.resize(numBins);
    tempBuffer.resize(fftSize);
}

void PitchShifter::prepare(double sr, int maxBlockSize)
{
    sampleRate = sr;

    int bufferSize = fftSize * 2 + maxBlockSize;
    inputBuffer.resize(bufferSize, 0.0f);
    outputBuffer.resize(fftSize, 0.0f);
    accumulatedOutput.resize(bufferSize, 0.0f);
    writePos = 0;
    samplesAvailable = 0;

    std::fill(lastPhase.begin(), lastPhase.end(), 0.0f);

    prepared = true;
}

void PitchShifter::reset() noexcept
{
    if (!prepared) return;
    std::fill(inputBuffer.begin(), inputBuffer.end(), 0.0f);
    std::fill(accumulatedOutput.begin(), accumulatedOutput.end(), 0.0f);
    std::fill(lastPhase.begin(), lastPhase.end(), 0.0f);
    writePos = 0;
    samplesAvailable = 0;
}

void PitchShifter::processBlock(const float* input, float* output, int numSamples,
                                 float pitchShiftRatio, float formantShift,
                                 bool preserveFormants) noexcept
{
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
                     pitchShiftRatio, formantShift,
                     preserveFormants, fftSize, hopSize);

        for (int j = 0; j < fftSize; ++j)
        {
            int idx = (readPtr + j) % (int)accumulatedOutput.size();
            accumulatedOutput[idx] += outputBuffer[j];
        }

        readPtr = (readPtr + hopSize) % bufSize;
        samplesAvailable -= hopSize;
    }

    // 3. Read output with fixed latency
    int latency = fftSize - hopSize;
    int outStart = (writePos - numSamples - latency + bufSize * 2) % bufSize;
    for (int i = 0; i < numSamples; ++i)
    {
        int idx = (outStart + i) % (int)accumulatedOutput.size();
        output[i] = accumulatedOutput[idx];
        accumulatedOutput[idx] = 0.0f;
    }
}

void PitchShifter::processFrame(const float* inputFrame, float* outputFrame,
                                 float pitchShiftRatio, float formantShift,
                                 bool preserveFormants,
                                 int fftSize_, int) noexcept
{
    std::copy(inputFrame, inputFrame + fftSize_, tempBuffer.begin());

    for (int i = 0; i < fftSize_; ++i)
        tempBuffer[i] *= window[i];

    for (int i = 0; i < fftSize_; ++i)
        fftBuffer[i] = std::complex<float>(tempBuffer[i], 0.0f);

    fft->perform(fftBuffer.data(), fftBuffer.data(), false);

    for (int i = 0; i < numBins; ++i)
    {
        float mag = std::abs(fftBuffer[i]);
        float ph = std::arg(fftBuffer[i]);
        magnitude[i] = mag;
        phase[i] = ph;
    }

    if (preserveFormants)
    {
        spectralEnvelope(fftBuffer.data(), envelope.data(), numBins, 30);

        float formantShiftFactor = std::pow(2.0f, formantShift / 12.0f);

        if (std::abs(formantShift) > 0.5f)
        {
            std::vector<float> shiftedEnvelope(numBins, 0.0f);
            for (int i = 0; i < numBins; ++i)
            {
                int srcIdx = (int)(i / formantShiftFactor);
                if (srcIdx < numBins)
                    shiftedEnvelope[i] = envelope[srcIdx];
            }
            for (int i = 0; i < numBins; ++i)
            {
                if (envelope[i] > 0.001f)
                    magnitude[i] = magnitude[i] / envelope[i] * shiftedEnvelope[i];
            }
        }
    }

    std::vector<float> shiftedMag(numBins, 0.0f);
    float freqPerBin = (float)sampleRate / fftSize_;
    float synthHop = hopSize * pitchShiftRatio;

    for (int i = 0; i < numBins - 1; ++i)
    {
        float binFreq = i * freqPerBin;
        float shiftedFreq = binFreq * pitchShiftRatio;
        int shiftedBin = (int)(shiftedFreq / freqPerBin + 0.5f);

        if (shiftedBin >= 0 && shiftedBin < numBins)
        {
            shiftedMag[shiftedBin] += magnitude[i];
        }
    }

    for (int i = 0; i < numBins; ++i)
    {
        float expectedPhase = lastPhase[i] + 2.0f * juce::MathConstants<float>::pi
            * hopSize * i / fftSize_ * pitchShiftRatio;
        phase[i] = expectedPhase;

        float real = shiftedMag[i] * std::cos(phase[i]);
        float imag = shiftedMag[i] * std::sin(phase[i]);
        fftBuffer[i] = std::complex<float>(real, imag);

        lastPhase[i] = phase[i];
    }

    for (int i = numBins; i < fftSize_; ++i)
        fftBuffer[i] = std::conj(fftBuffer[fftSize_ - i]);

    fft->perform(fftBuffer.data(), fftBuffer.data(), true);

    float invScale = 1.0f / fftSize_;
    for (int i = 0; i < fftSize_; ++i)
        outputFrame[i] = fftBuffer[i].real() * invScale * window[i];
}

void PitchShifter::spectralEnvelope(const std::complex<float>* spectrum,
                                     float* envelope_, int numBins_,
                                     int numCepstralCoeffs) noexcept
{
    const int cepstrumSize = fftSize;
    std::vector<float> logMag(cepstrumSize, 0.0f);

    for (int i = 0; i < numBins_; ++i)
    {
        float mag = std::abs(spectrum[i]);
        logMag[i] = std::log(std::max(mag, 1e-10f));
    }
    for (int i = numBins_; i < cepstrumSize; ++i)
        logMag[i] = 0.0f;

    std::vector<std::complex<float>> cepstrum(cepstrumSize);
    for (int i = 0; i < cepstrumSize; ++i)
        cepstrum[i] = std::complex<float>(logMag[i], 0.0f);

    juce::dsp::FFT cepstrumFFT(fftOrder);
    cepstrumFFT.perform(cepstrum.data(), cepstrum.data(), true);

    float invSize = 1.0f / cepstrumSize;
    for (int i = 0; i < cepstrumSize; ++i)
    {
        float coeff = (i < numCepstralCoeffs) ? 1.0f : 0.0f;
        cepstrum[i] *= coeff * invSize;
    }

    cepstrumFFT.perform(cepstrum.data(), cepstrum.data(), false);

    for (int i = 0; i < numBins_; ++i)
    {
        envelope_[i] = std::exp(cepstrum[i].real());
    }
}
