#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

enum ScaleType
{
    Chromatic = 0,
    Major,
    Minor,
    HarmonicMinor,
    MelodicMinor,
    PentatonicMajor,
    PentatonicMinor,
    Blues,
    Diminished,
    WholeTone,
    NumScaleTypes
};

static const char* scaleNames[] = {
    "Chromatic", "Major", "Minor", "Harmonic Minor",
    "Melodic Minor", "Pentatonic Major", "Pentatonic Minor",
    "Blues", "Diminished", "Whole Tone"
};

enum NoteName
{
    C = 0, Cs, D, Ds, E, F, Fs, G, Gs, A, As, B, NumNotes
};

static const char* noteNames[] = {
    "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"
};

static const int scalePatterns[NumScaleTypes][12] = {
    {1,1,1,1,1,1,1,1,1,1,1,1},  // Chromatic
    {1,0,1,0,1,1,0,1,0,1,0,1},  // Major
    {1,0,1,1,0,1,0,1,1,0,1,0},  // Minor
    {1,0,1,1,0,0,1,0,1,1,0,0},  // Harmonic Minor
    {1,0,1,1,0,1,0,1,1,0,0,1},  // Melodic Minor
    {1,0,1,0,1,0,0,1,0,1,0,0},  // Pentatonic Major
    {1,0,0,1,0,1,0,1,0,0,1,0},  // Pentatonic Minor
    {1,0,0,1,0,1,1,0,0,1,0,1},  // Blues
    {1,0,1,0,0,1,0,1,0,0,1,0},  // Diminished
    {1,0,0,0,1,0,0,1,0,0,0,1},  // Whole Tone
};

struct PluginParams
{
    juce::AudioParameterFloat* key;
    juce::AudioParameterChoice* scaleType;
    juce::AudioParameterBool* autoKey;
    juce::AudioParameterFloat* retuneSpeed;
    juce::AudioParameterFloat* formantShift;
    juce::AudioParameterFloat* vibratoRate;
    juce::AudioParameterFloat* vibratoDepth;
    juce::AudioParameterFloat* humanize;
    juce::AudioParameterFloat* mix;
    juce::AudioParameterFloat* inputGain;
    juce::AudioParameterFloat* outputGain;
    juce::AudioParameterFloat* threshold;
    juce::AudioParameterBool* bypass;
    juce::AudioParameterBool* soloMode;
    juce::AudioParameterBool* graphMode;

    juce::AudioProcessorValueTreeState& apvts;

    PluginParams(juce::AudioProcessorValueTreeState& s) : apvts(s)
    {
        key = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("key"));
        scaleType = dynamic_cast<juce::AudioParameterChoice*>(apvts.getParameter("scaleType"));
        autoKey = dynamic_cast<juce::AudioParameterBool*>(apvts.getParameter("autoKey"));
        retuneSpeed = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("retuneSpeed"));
        formantShift = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("formantShift"));
        vibratoRate = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("vibratoRate"));
        vibratoDepth = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("vibratoDepth"));
        humanize = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("humanize"));
        mix = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("mix"));
        inputGain = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("inputGain"));
        outputGain = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("outputGain"));
        threshold = dynamic_cast<juce::AudioParameterFloat*>(apvts.getParameter("threshold"));
        bypass = dynamic_cast<juce::AudioParameterBool*>(apvts.getParameter("bypass"));
        soloMode = dynamic_cast<juce::AudioParameterBool*>(apvts.getParameter("soloMode"));
        graphMode = dynamic_cast<juce::AudioParameterBool*>(apvts.getParameter("graphMode"));
    }
};

inline juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    layout.add(std::make_unique<juce::AudioParameterFloat>("key", "Key",
        juce::NormalisableRange<float>(0.0f, 11.0f, 1.0f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterChoice>("scaleType", "Scale Type",
        juce::StringArray(scaleNames, NumScaleTypes), 1));

    layout.add(std::make_unique<juce::AudioParameterFloat>("retuneSpeed", "Retune Speed",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.1f), 20.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("formantShift", "Formant Shift",
        juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("vibratoRate", "Vibrato Rate",
        juce::NormalisableRange<float>(0.0f, 10.0f, 0.01f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("vibratoDepth", "Vibrato Depth",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("humanize", "Humanize",
        juce::NormalisableRange<float>(0.0f, 100.0f, 1.0f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("mix", "Mix",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 100.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("inputGain", "Input Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("outputGain", "Output Gain",
        juce::NormalisableRange<float>(-24.0f, 24.0f, 0.1f), 0.0f));

    layout.add(std::make_unique<juce::AudioParameterFloat>("threshold", "Threshold",
        juce::NormalisableRange<float>(0.0f, 100.0f, 0.5f), 10.0f));

    layout.add(std::make_unique<juce::AudioParameterBool>("bypass", "Bypass", false));

    layout.add(std::make_unique<juce::AudioParameterBool>("soloMode", "Solo Mode", false));

    layout.add(std::make_unique<juce::AudioParameterBool>("autoKey", "Auto Key Detect", true));

    layout.add(std::make_unique<juce::AudioParameterBool>("graphMode", "Graph Mode", false));

    return layout;
}
