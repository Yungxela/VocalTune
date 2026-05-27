#include "PitchDetector.h"
#include <cmath>
#include <algorithm>

PitchDetector::PitchDetector()
{
    yinBuffer.resize(yinBufferSize, 0.0f);
    tempBuffer.resize(yinBufferSize, 0.0f);
}

void PitchDetector::prepare(double sr, int)
{
    sampleRate = sr;
    audioBuffer.resize(yinBufferSize + hopSize);
    reset();
    prepared = true;
}

void PitchDetector::reset() noexcept
{
    audioBuffer.clear();
    currentPitchHz = 0.0f;
    currentMidiNote = 0.0f;
    currentConfidence = 0.0f;
    smoothedPitchHz = 0.0f;
    hasPitch = false;
    samplesSinceLastProcess = 0;
    accumulatedSamples = 0;
    std::fill(yinBuffer.begin(), yinBuffer.end(), 0.0f);
}

void PitchDetector::processBlock(const float* samples, int numSamples) noexcept
{
    if (!prepared) return;

    audioBuffer.pushBlock(samples, numSamples);
    accumulatedSamples += numSamples;

    if (accumulatedSamples >= hopSize)
    {
        audioBuffer.readLatestBlock(tempBuffer.data(), yinBufferSize);

        auto result = yinPitchDetection(tempBuffer.data(), yinBufferSize, (int)sampleRate);

        if (result.confidence > threshold && result.period > 0.0f)
        {
            float freq = (float)sampleRate / result.period;
            if (freq >= minFreq && freq <= maxFreq)
            {
                applyTemporalSmoothing(freq);
                currentConfidence = result.confidence;
                hasPitch = true;
            }
            else
            {
                currentConfidence = 0.0f;
                hasPitch = false;
            }
        }
        else
        {
            currentConfidence = result.confidence * 0.5f;
            if (currentConfidence < 0.05f)
            {
                hasPitch = false;
            }
        }

        accumulatedSamples = 0;
    }
}

PitchDetector::YINResult PitchDetector::yinPitchDetection(
    const float* audioData, int length, int sr) noexcept
{
    YINResult result;

    int halfLength = length / 2;

    // Step 1: Compute difference function
    // d(tau) = sum_{j=1}^{W} (x_j - x_{j+tau})^2
    for (int tau = 1; tau < halfLength; ++tau)
    {
        float diff = 0.0f;
        for (int j = 0; j < halfLength; ++j)
        {
            float d = audioData[j] - audioData[j + tau];
            diff += d * d;
        }
        yinBuffer[tau] = diff;
    }

    // Step 2: Cumulative mean normalized difference function
    yinBuffer[0] = 1.0f;
    float runningSum = 0.0f;
    for (int tau = 1; tau < halfLength; ++tau)
    {
        runningSum += yinBuffer[tau];
        if (runningSum != 0.0f)
            yinBuffer[tau] *= (float)tau / runningSum;
        else
            yinBuffer[tau] = 1.0f;
    }

    // Step 3: Absolute threshold
    int tauEstimate = -1;
    for (int tau = 2; tau < halfLength; ++tau)
    {
        if (yinBuffer[tau] < threshold)
        {
            tauEstimate = tau;
            break;
        }
    }

    if (tauEstimate == -1)
    {
        // No pitch found below threshold, find global minimum
        float minVal = 1.0f;
        tauEstimate = halfLength / 2;
        for (int tau = 2; tau < halfLength; ++tau)
        {
            if (yinBuffer[tau] < minVal)
            {
                minVal = yinBuffer[tau];
                tauEstimate = tau;
            }
        }
        if (minVal > 0.5f)
        {
            result.confidence = 0.0f;
            return result;
        }
        result.confidence = 1.0f - minVal;
    }
    else
    {
        float minVal = yinBuffer[tauEstimate];
        // Search for better minimum nearby
        int bestTau = tauEstimate;
        for (int tau = tauEstimate - 1; tau > 1; --tau)
        {
            if (yinBuffer[tau] < minVal)
            {
                minVal = yinBuffer[tau];
                bestTau = tau;
            }
            else break;
        }
        tauEstimate = bestTau;
        result.confidence = 1.0f - (minVal / threshold);
    }

    // Step 4: Parabolic interpolation
    if (tauEstimate > 0 && tauEstimate < halfLength - 1)
    {
        float betterTau = tauEstimate
            + DspUtils::parabolicInterpolation(
                yinBuffer[tauEstimate - 1],
                yinBuffer[tauEstimate],
                yinBuffer[tauEstimate + 1]);

        // Check for octave errors by looking for subharmonics
        float f0 = (float)sr / betterTau;
        for (int sub = 2; sub <= 4; ++sub)
        {
            int subTau = tauEstimate * sub;
            if (subTau < halfLength)
            {
                float subVal = yinBuffer[subTau];
                if (subVal < threshold * 0.8f)
                {
                    f0 = (float)sr / subTau;
                    betterTau = (float)sr / f0;
                    break;
                }
            }
        }

        result.period = betterTau;
    }
    else
    {
        result.period = (float)tauEstimate;
    }

    return result;
}

void PitchDetector::applyTemporalSmoothing(float newPitchHz) noexcept
{
    if (smoothedPitchHz <= 0.0f)
    {
        smoothedPitchHz = newPitchHz;
    }
    else
    {
        float maxChange = smoothedPitchHz * 0.1f;
        float diff = newPitchHz - smoothedPitchHz;
        if (std::abs(diff) > maxChange)
            smoothedPitchHz += (diff > 0.0f ? maxChange : -maxChange);
        else
            smoothedPitchHz = newPitchHz;
    }

    currentPitchHz = smoothedPitchHz;
    currentMidiNote = DspUtils::frequencyToMidiNote(currentPitchHz);
}
