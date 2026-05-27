#include "ScaleQuantizer.h"

ScaleQuantizer::ScaleQuantizer() {}

void ScaleQuantizer::setKey(int keyIndex)
{
    currentKey = juce::jlimit(0, 11, keyIndex);
}

void ScaleQuantizer::setScaleType(int scaleTypeIndex)
{
    currentScale = juce::jlimit(0, NumScaleTypes - 1, scaleTypeIndex);
}

void ScaleQuantizer::setRetuneSpeed(float ms)
{
    retuneSpeedMs = juce::jlimit(0.0f, 100.0f, ms);
}

bool ScaleQuantizer::isNoteAllowed(int noteInOctave) const noexcept
{
    return scalePatterns[currentScale][noteInOctave % 12] != 0;
}

float ScaleQuantizer::findClosestAllowedNote(float midiNote) const noexcept
{
    int noteInOctave = ((int)std::round(midiNote)) % 12;
    if (noteInOctave < 0) noteInOctave += 12;

    int octave = ((int)std::round(midiNote)) / 12;
    if (midiNote < 0) octave--;

    float bestNote = midiNote;
    float bestDist = 100.0f;

    for (int offset = -24; offset <= 24; ++offset)
    {
        int candidateNote = (int)std::round(midiNote) + offset;
        int candidateOctave = candidateNote / 12;
        int candidateIndex = candidateNote % 12;
        if (candidateIndex < 0) { candidateIndex += 12; candidateOctave--; }

        int noteRelativeToKey = (candidateIndex - currentKey + 12) % 12;

        if (isNoteAllowed(noteRelativeToKey))
        {
            float dist = std::abs((float)candidateNote - midiNote);
            if (dist < bestDist)
            {
                bestDist = dist;
                bestNote = (float)candidateNote;
            }
        }
    }

    return bestNote;
}

float ScaleQuantizer::quantize(float midiNote, float) noexcept
{
    if (midiNote <= 0.0f) return currentTargetNote;

    if (currentScale == ScaleType::Chromatic)
    {
        float quantized = std::round(midiNote);
        currentTargetNote = quantized;
        return quantized;
    }

    float targetNote = findClosestAllowedNote(midiNote);

    if (currentTargetNote < 0.0f)
        currentTargetNote = targetNote;

    if (retuneSpeedMs <= 0.0f)
    {
        currentTargetNote = targetNote;
    }
    else
    {
        float maxStep = 1.0f / (retuneSpeedMs * 0.1f + 0.001f);
        float diff = targetNote - currentTargetNote;
        if (std::abs(diff) > maxStep)
            currentTargetNote += (diff > 0.0f ? maxStep : -maxStep);
        else
            currentTargetNote = targetNote;
    }

    return currentTargetNote;
}

void ScaleQuantizer::reset() noexcept
{
    currentTargetNote = -1.0f;
}
