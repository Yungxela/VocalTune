#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DspUtils.h"

VocalTuneAudioProcessor::VocalTuneAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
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

    scaleQuantizer.setKey((int)params.key->get());
    scaleQuantizer.setScaleType(params.scaleType->getIndex());
    scaleQuantizer.setRetuneSpeed(params.retuneSpeed->get());
    pitchDetector.setThreshold(threshold);

    bool soloMode = params.soloMode->get();

    for (int i = 0; i < numSamples; ++i)
        mainInputOutput[i] *= inputGainLin;

    pitchDetector.processBlock(mainInputOutput, numSamples);
    keyDetector.processBlock(mainInputOutput, numSamples);

    if (params.autoKey->get() && keyDetector.hasDetection())
    {
        int detectedKey = keyDetector.getDetectedKeyIndex();
        if (detectedKey != (int)params.key->get())
            params.key->setValueNotifyingHost(detectedKey / 11.0f);
    }

    float detectedPitch = pitchDetector.getCurrentPitch();
    float detectedMidi = pitchDetector.getCurrentMidiNote();
    float confidence = pitchDetector.getConfidence();
    bool hasPitch = pitchDetector.isPitched();

    if (hasPitch && confidence > threshold && detectedMidi > 20.0f)
    {
        float targetMidi = scaleQuantizer.quantize(detectedMidi, (float)getSampleRate());

        if (targetMidi > 0.0f)
        {
            float targetFreq = DspUtils::midiNoteToFrequency(targetMidi);
            float pitchRatio = targetFreq / detectedPitch;

            if (pitchRatio > 0.5f && pitchRatio < 2.0f)
            {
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

    formantShifter.processBlock(mainInputOutput, mainInputOutput, numSamples,
                                 params.formantShift->get());

    for (int i = 0; i < numSamples; ++i)
    {
        float wetSample = mainInputOutput[i];
        float drySample = buffer.getReadPointer(0)[i] / inputGainLin;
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
        auto* input2 = buffer.getReadPointer(1);
        for (int i = 0; i < numSamples; ++i)
            channel2[i] *= outputGainLin;
    }

    displayPitch.store(detectedMidi);
    displayTargetPitch.store(scaleQuantizer.getCurrentTarget());
    displayConfidence.store(confidence);
    displayHasPitch.store(hasPitch);
    displayDetectedKey.store(keyDetector.getDetectedKeyIndex());
    displayDetectedScale.store(keyDetector.getDetectedScaleType());
    displayDetectConfidence.store(keyDetector.getDetectionConfidence());
    displayHasDetection.store(keyDetector.hasDetection());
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

juce::AudioProcessorEditor* VocalTuneAudioProcessor::createEditor()
{
    return new VocalTuneAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new VocalTuneAudioProcessor();
}
