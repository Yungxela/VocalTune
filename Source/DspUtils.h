#pragma once
#include <juce_audio_basics/juce_audio_basics.h>
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <vector>

namespace DspUtils {

inline float midiNoteToFrequency(float midiNote) noexcept
{
    return 440.0f * std::pow(2.0f, (midiNote - 69.0f) / 12.0f);
}

inline float frequencyToMidiNote(float freq) noexcept
{
    if (freq <= 0.0f) return 0.0f;
    return 12.0f * std::log2(freq / 440.0f) + 69.0f;
}

inline float centsBetween(float freqA, float freqB) noexcept
{
    if (freqA <= 0.0f || freqB <= 0.0f) return 0.0f;
    return 1200.0f * std::log2(freqB / freqA);
}

inline float parabolicInterpolation(float y1, float y2, float y3) noexcept
{
    float denom = 2.0f * (2.0f * y2 - y1 - y3);
    if (std::abs(denom) < 1e-12f) return 0.0f;
    return (y1 - y3) / denom;
}

template<typename FloatType>
void applyHannWindow(FloatType* data, int size) noexcept
{
    for (int i = 0; i < size; ++i)
        data[i] *= 0.5f * (1.0f - std::cos(2.0f * juce::MathConstants<float>::pi * i / (size - 1)));
}

template<typename FloatType>
struct CircularBuffer
{
    std::vector<FloatType> buffer;
    int writePos = 0;
    int capacity = 0;

    void resize(int newCapacity)
    {
        buffer.resize(newCapacity, FloatType(0));
        capacity = newCapacity;
        writePos = 0;
    }

    void push(FloatType sample) noexcept
    {
        buffer[writePos] = sample;
        writePos = (writePos + 1) % capacity;
    }

    void pushBlock(const FloatType* samples, int numSamples) noexcept
    {
        for (int i = 0; i < numSamples; ++i)
            push(samples[i]);
    }

    void readBlock(FloatType* out, int startOffset, int numSamples) const noexcept
    {
        int readPos = (writePos - numSamples - startOffset + capacity) % capacity;
        for (int i = 0; i < numSamples; ++i)
        {
            out[i] = buffer[(readPos + i) % capacity];
        }
    }

    void readLatestBlock(FloatType* out, int numSamples) const noexcept
    {
        readBlock(out, 0, numSamples);
    }

    int getNumUnprocessed() const noexcept { return capacity; }

    void clear() noexcept
    {
        std::fill(buffer.begin(), buffer.end(), FloatType(0));
        writePos = 0;
    }
};

inline float fastAtan2(float y, float x) noexcept
{
    if (x == 0.0f && y == 0.0f) return 0.0f;
    float a = std::min(std::abs(x), std::abs(y)) / std::max(std::abs(x), std::abs(y));
    float s = a * a;
    float r = ((-0.0464964749f * s + 0.15931422f) * s - 0.327622764f) * s * a + a;
    if (std::abs(y) > std::abs(x)) r = 1.57079637f - r;
    if (x < 0.0f) r = 3.14159274f - r;
    if (y < 0.0f) r = -r;
    return r;
}

} // namespace DspUtils
