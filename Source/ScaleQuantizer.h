#pragma once
#include "DspUtils.h"
#include "PluginParams.h"
#include <vector>

class ScaleQuantizer
{
public:
    ScaleQuantizer();
    ~ScaleQuantizer() = default;

    void setKey(int keyIndex);
    void setScaleType(int scaleTypeIndex);
    void setRetuneSpeed(float ms);

    float quantize(float midiNote, float sampleRate) noexcept;
    float getCurrentTarget() const noexcept { return currentTargetNote; }
    void reset() noexcept;
    void setSampleRate(float sr) noexcept { sampleRate = sr; }

private:
    bool isNoteAllowed(int noteInOctave) const noexcept;
    float findClosestAllowedNote(float midiNote) const noexcept;

    int currentKey = 0;
    int currentScale = ScaleType::Major;
    float currentTargetNote = -1.0f;
    float retuneSpeedMs = 20.0f;
    float sampleRate = 44100.0f;
};
