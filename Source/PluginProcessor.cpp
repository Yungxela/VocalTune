#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DspUtils.h"

VocalTuneAudioProcessor::VocalTuneAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput("Output", juce::AudioChannelSet::stereo(), true)
                                       .withInput("Sidechain", juce::AudioChannelSet::mono(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout()),
      params(apvts)
{
}

VocalTuneAudioProcessor::~VocalTuneAudioProcessor()
{
}

void VocalTuneAudioProcessor::prepareToPlay(double sr, int samplesPerBlock)
{
    pitchDetector.prepare(sr, samplesPerBlock);
    pitchShifter.prepare(sr, samplesPerBlock);
    formantShifter.prepare(sr, samplesPerBlock);
    keyDetector.prepare(sr, samplesPerBlock);
    scaleQuantizer.setSampleRate((float)sr);
    scaleQuantizer.reset();

    latencySamples = pitchShifter.getLatencySamples();
    int dryBufSize = latencySamples + samplesPerBlock * 2;
    dryDelayBuffer.resize(dryBufSize, 0.0f);
    dryDelayWritePos = 0;
    playheadTime = 0.0;

    setLatencySamples(latencySamples);
}

void VocalTuneAudioProcessor::releaseResources()
{
    pitchDetector.reset();
    pitchShifter.reset();
    formantShifter.reset();
    keyDetector.reset();
    scaleQuantizer.reset();
}

void VocalTuneAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    auto totalNumInputChannels = getTotalNumInputChannels();
    auto totalNumOutputChannels = getTotalNumOutputChannels();
    auto numSamples = buffer.getNumSamples();

    for (auto i = totalNumInputChannels; i < totalNumOutputChannels; ++i)
        buffer.clear(i, 0, numSamples);

    if (params.bypass->get())
        return;

    auto mainInputOutput = buffer.getWritePointer(0);
    float inputGainDb = params.inputGain->get();
    float outputGainDb = params.outputGain->get();
    float inputGainLin = juce::Decibels::decibelsToGain(inputGainDb);
    float outputGainLin = juce::Decibels::decibelsToGain(outputGainDb);
    float mixValue = params.mix->get() / 100.0f;
    float threshold = params.threshold->get() / 100.0f;
    bool graphModeEnabled = params.graphMode->get();

    scaleQuantizer.setKey((int)params.key->get());
    scaleQuantizer.setScaleType(params.scaleType->getIndex());
    scaleQuantizer.setRetuneSpeed(params.retuneSpeed->get());
    pitchDetector.setThreshold(threshold);

    // Save original dry signal before any processing
    std::vector<float> originalDry(numSamples);
    for (int i = 0; i < numSamples; ++i)
        originalDry[i] = mainInputOutput[i];

    // Apply input gain to processing buffer
    for (int i = 0; i < numSamples; ++i)
        mainInputOutput[i] *= inputGainLin;

    // Pitch detection
    pitchDetector.processBlock(mainInputOutput, numSamples);

    // Key detection - use sidechain input if available, else main input
    bool hasSidechain = getBusCount(true) > 1 && getChannelCountOfBus(true, 1) > 0;
    if (hasSidechain)
    {
        int scChannel = getChannelCountOfBus(true, 0);
        if (scChannel < buffer.getNumChannels())
        {
            auto* scData = buffer.getReadPointer(scChannel);
            keyDetector.processBlock(scData, numSamples);
        }
        else
        {
            keyDetector.processBlock(mainInputOutput, numSamples);
        }
    }
    else
    {
        keyDetector.processBlock(mainInputOutput, numSamples);
    }

    // Auto-key detection
    if (params.autoKey->get() && keyDetector.hasDetection())
    {
        int detectedKey = keyDetector.getDetectedKeyIndex();
        int currentKey = (int)params.key->get();
        if (detectedKey != currentKey)
            params.key->setValueNotifyingHost(detectedKey / 11.0f);
    }

    float detectedPitch = pitchDetector.getCurrentPitch();
    float detectedMidi = pitchDetector.getCurrentMidiNote();
    float confidence = pitchDetector.getConfidence();
    bool hasPitch = pitchDetector.isPitched();

    // Graph mode: read user-drawn correction curve
    float graphTargetMidi = -1.0f;
    if (graphModeEnabled)
    {
        std::lock_guard<std::mutex> lock(correctionMutex);
        if (!correctionPoints.empty())
        {
            double currentTime = playheadTime + numSamples / getSampleRate();
            auto it = correctionPoints.rbegin();
            while (it != correctionPoints.rend() && it->timeSeconds > currentTime)
                ++it;
            if (it != correctionPoints.rend())
                graphTargetMidi = it->midiNote;
        }
    }

    float correctionTarget = -1.0f;
    if (hasPitch && confidence > threshold && detectedMidi > 20.0f)
    {
        float targetMidi;

        if (graphModeEnabled && graphTargetMidi > 0.0f)
        {
            targetMidi = graphTargetMidi;
        }
        else
        {
            targetMidi = scaleQuantizer.quantize(detectedMidi, (float)getSampleRate());
        }

        if (targetMidi > 0.0f)
        {
            float targetFreq = DspUtils::midiNoteToFrequency(targetMidi);
            float pitchRatio = targetFreq / detectedPitch;

            if (pitchRatio > 0.5f && pitchRatio < 2.0f)
            {
                correctionTarget = targetMidi;

                if (getTotalNumInputChannels() > 1)
                {
                    auto* channel2 = buffer.getWritePointer(1);
                    pitchShifter.processBlock(mainInputOutput, mainInputOutput, numSamples,
                                               pitchRatio, params.formantShift->get(), true);
                    pitchShifter.processBlock(channel2, channel2, numSamples,
                                               pitchRatio, params.formantShift->get(), true);
                }
                else
                {
                    pitchShifter.processBlock(mainInputOutput, mainInputOutput, numSamples,
                                               pitchRatio, params.formantShift->get(), true);
                }
            }
        }
    }

    // Formant shifting
    formantShifter.processBlock(mainInputOutput, mainInputOutput, numSamples,
                                 params.formantShift->get());

    // Mix dry/wet with latency-matched dry signal
    int dryBufSize = (int)dryDelayBuffer.size();
    for (int i = 0; i < numSamples; ++i)
    {
        dryDelayBuffer[dryDelayWritePos] = originalDry[i];
        dryDelayWritePos = (dryDelayWritePos + 1) % dryBufSize;
    }

    bool soloMode = params.soloMode->get();
    for (int i = 0; i < numSamples; ++i)
    {
        float wetSample = mainInputOutput[i];
        int dryReadPos = (dryDelayWritePos - latencySamples - numSamples + i + dryBufSize * 2) % dryBufSize;
        float drySample = dryDelayBuffer[dryReadPos];

        float outSample;
        if (soloMode)
            outSample = wetSample;
        else
            outSample = drySample * (1.0f - mixValue) + wetSample * mixValue;

        mainInputOutput[i] = outSample * outputGainLin;
    }

    if (totalNumInputChannels > 1)
    {
        auto* channel2 = buffer.getWritePointer(1);
        for (int i = 0; i < numSamples; ++i)
            channel2[i] *= outputGainLin;
    }

    // Update display data
    displayPitch.store(detectedMidi);
    displayTargetPitch.store(correctionTarget > 0.0f ? correctionTarget : detectedMidi);
    displayConfidence.store(confidence);
    displayHasPitch.store(hasPitch);
    displayDetectedKey.store(keyDetector.getDetectedKeyIndex());
    displayDetectedScale.store(keyDetector.getDetectedScaleType());
    displayDetectConfidence.store(keyDetector.getDetectionConfidence());
    displayHasDetection.store(keyDetector.hasDetection());

    playheadTime += (double)numSamples / getSampleRate();
    displayPlayhead.store(playheadTime);
}

void VocalTuneAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void VocalTuneAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr)
        apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

void VocalTuneAudioProcessor::setCorrectionPoints(const std::vector<CorrectionPoint>& points)
{
    std::lock_guard<std::mutex> lock(correctionMutex);
    correctionPoints = points;
}

std::vector<CorrectionPoint> VocalTuneAudioProcessor::getCorrectionPoints() const
{
    std::lock_guard<std::mutex> lock(correctionMutex);
    return correctionPoints;
}

juce::AudioProcessorEditor* VocalTuneAudioProcessor::createEditor()
{
    return new VocalTuneAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalTuneAudioProcessor();
}
