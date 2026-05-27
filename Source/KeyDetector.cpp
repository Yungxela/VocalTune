#include "KeyDetector.h"
#include <cmath>
#include <algorithm>

KeyDetector::KeyDetector()
{
    fft = std::make_unique<juce::dsp::FFT>(fftOrder);
    window.resize(fftSize);
    for (int i = 0; i < fftSize; ++i)
        window[i] = 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * i / (fftSize - 1)));

    fftBuffer.resize(fftSize);
    currentChroma.resize(numChromaBins, 0.0f);
    accumulatedChroma.resize(numChromaBins, 0.0f);
    magnitudeBuffer.resize(fftSize);
    binToChroma.resize(fftSize, -1);
}

void KeyDetector::prepare(double sr, int)
{
    sampleRate = sr;
    reset();

    for (int bin = 0; bin < fftSize; ++bin)
    {
        float freq = (float)bin * (float)(sr / fftSize);
        if (freq >= 50.0f && freq <= 5000.0f)
        {
            int midiNote = (int)std::round(12.0f * std::log2(freq / 440.0f) + 69.0f);
            binToChroma[bin] = midiNote % 12;
        }
        else
        {
            binToChroma[bin] = -1;
        }
    }

    prepared = true;
}

void KeyDetector::reset() noexcept
{
    if (!prepared) return;
    std::fill(runningChromaSum, runningChromaSum + numChromaBins, 0.0f);
    std::fill(accumulatedChroma.begin(), accumulatedChroma.end(), 0.0f);
    std::fill(currentChroma.begin(), currentChroma.end(), 0.0f);
    chromaFrameCount = 0;
    samplesSinceLastChroma = 0;
    hasResult = false;
    detectionConfidence = 0.0f;
}

void KeyDetector::resetDetection() noexcept
{
    hasResult = false;
    detectionConfidence = 0.0f;
    chromaFrameCount = 0;
    std::fill(accumulatedChroma.begin(), accumulatedChroma.end(), 0.0f);
}

void KeyDetector::forceAnalyze() noexcept
{
    if (chromaFrameCount > 0)
        updateKeyDetection();
}

void KeyDetector::processBlock(const float* samples, int numSamples) noexcept
{
    if (!prepared) return;

    int processed = 0;
    while (processed < numSamples)
    {
        int frameStart = samplesSinceLastChroma;
        int available = numSamples - processed;

        if (frameStart + available >= chromaHop)
        {
            int needed = chromaHop - frameStart;
            processed += needed;
            samplesSinceLastChroma = 0;

            int frameOffset = processed - needed;
            int copyLen = std::min(needed, fftSize);

            for (int i = 0; i < copyLen; ++i)
                magnitudeBuffer[i] = samples[frameOffset + i];

            computeChromaFrame(magnitudeBuffer.data(), copyLen);
        }
        else
        {
            samplesSinceLastChroma += available;
            processed += available;
        }
    }
}

void KeyDetector::computeChromaFrame(const float* frame, int) noexcept
{
    std::copy(frame, frame + fftSize, magnitudeBuffer.begin());

    for (int i = 0; i < fftSize; ++i)
    {
        fftBuffer[i] = std::complex<float>(magnitudeBuffer[i] * window[i], 0.0f);
    }

    fft->perform(fftBuffer.data(), fftBuffer.data(), false);

    for (int i = 0; i < numChromaBins; ++i)
        currentChroma[i] = 0.0f;

    for (int bin = 0; bin < fftSize / 2; ++bin)
    {
        int chromaBin = binToChroma[bin];
        if (chromaBin >= 0)
        {
            float mag = std::abs(fftBuffer[bin]);
            currentChroma[chromaBin] += mag;
        }
    }

    accumulateChroma(currentChroma.data());
}

void KeyDetector::accumulateChroma(const float* chromaFrame) noexcept
{
    for (int i = 0; i < numChromaBins; ++i)
        accumulatedChroma[i] += chromaFrame[i];

    chromaFrameCount++;

    if (chromaFrameCount >= framesForDetection)
        updateKeyDetection();
}

void KeyDetector::updateKeyDetection() noexcept
{
    float totalEnergy = 0.0f;
    for (int i = 0; i < numChromaBins; ++i)
        totalEnergy += accumulatedChroma[i];

    if (totalEnergy < 0.001f)
    {
        resetDetection();
        return;
    }

    float normChroma[numChromaBins];
    for (int i = 0; i < numChromaBins; ++i)
        normChroma[i] = accumulatedChroma[i] / totalEnergy;

    float bestCorrelation = -1.0f;
    int bestKey = 0;
    int bestMode = 1;
    float secondBestCorrelation = -1.0f;

    for (int key = 0; key < 12; ++key)
    {
        float rotatedChroma[numChromaBins];
        for (int i = 0; i < numChromaBins; ++i)
            rotatedChroma[i] = normChroma[(i + key) % 12];

        float majorCorr = computeCorrelation(rotatedChroma, majorProfile);
        float minorCorr = computeCorrelation(rotatedChroma, minorProfile);

        if (majorCorr > bestCorrelation)
        {
            secondBestCorrelation = bestCorrelation;
            bestCorrelation = majorCorr;
            bestKey = key;
            bestMode = 1;
        }
        else if (majorCorr > secondBestCorrelation)
            secondBestCorrelation = majorCorr;

        if (minorCorr > bestCorrelation)
        {
            secondBestCorrelation = bestCorrelation;
            bestCorrelation = minorCorr;
            bestKey = key;
            bestMode = 0;
        }
        else if (minorCorr > secondBestCorrelation)
            secondBestCorrelation = minorCorr;
    }

    if (bestCorrelation > 0.0f)
    {
        detectedKeyIndex = bestKey;
        detectedScaleType = (bestMode == 0) ? 2 : 1;
        detectionConfidence = bestCorrelation - secondBestCorrelation;
        hasResult = true;
    }

    for (int i = 0; i < numChromaBins; ++i)
        accumulatedChroma[i] *= 0.5f;

    chromaFrameCount = chromaFrameCount / 2;
}

float KeyDetector::computeCorrelation(const float* chroma, const float* profile) const noexcept
{
    float meanChroma = 0.0f, meanProfile = 0.0f;
    for (int i = 0; i < numChromaBins; ++i)
    {
        meanChroma += chroma[i];
        meanProfile += profile[i];
    }
    meanChroma /= numChromaBins;
    meanProfile /= numChromaBins;

    float covar = 0.0f, varChroma = 0.0f, varProfile = 0.0f;
    for (int i = 0; i < numChromaBins; ++i)
    {
        float dc = chroma[i] - meanChroma;
        float dp = profile[i] - meanProfile;
        covar += dc * dp;
        varChroma += dc * dc;
        varProfile += dp * dp;
    }

    float denom = std::sqrt(varChroma * varProfile);
    if (denom < 1e-10f) return 0.0f;
    return covar / denom;
}
