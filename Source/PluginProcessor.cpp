#include "PluginProcessor.h"
#include "PluginEditor.h"

HuntericeGPProcessor::HuntericeGPProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "HUNTERICE_GP_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout HuntericeGPProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat>(
        "inputGain", "Input", juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat>(
        "outputGain", "Output", juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    return layout;
}

void HuntericeGPProcessor::prepareToPlay (double sampleRate, int)
{
    // A short ramp is long enough to suppress zipper/click artifacts while
    // remaining responsive to automation. Reset also handles sample-rate changes.
    gainSmoother.reset (sampleRate, 0.02);

    const auto inputDb = parameters.getRawParameterValue ("inputGain")->load();
    const auto outputDb = parameters.getRawParameterValue ("outputGain")->load();
    gainSmoother.setCurrentAndTargetValue (
        juce::Decibels::decibelsToGain (inputDb + outputDb));
}

void HuntericeGPProcessor::releaseResources()
{
}

bool HuntericeGPProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& input = layouts.getMainInputChannelSet();
    const auto& output = layouts.getMainOutputChannelSet();
    if (input != output)
        return false;
    return input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo();
}

void HuntericeGPProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const auto inputDb = parameters.getRawParameterValue ("inputGain")->load();
    const auto outputDb = parameters.getRawParameterValue ("outputGain")->load();
    const auto targetGain = juce::Decibels::decibelsToGain (inputDb + outputDb);
    gainSmoother.setTargetValue (targetGain);

    const auto inputChannels = getTotalNumInputChannels();
    const auto outputChannels = getTotalNumOutputChannels();
    const auto channelsToProcess = juce::jmin (inputChannels, outputChannels);
    const auto numSamples = buffer.getNumSamples();

    // Advance the smoother once per sample, then apply the same gain to every
    // channel so stereo image and channel phase alignment are preserved.
    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto gain = gainSmoother.getNextValue();
        for (int channel = 0; channel < channelsToProcess; ++channel)
            buffer.getWritePointer (channel)[sample] *= gain;
    }

    for (int channel = inputChannels; channel < outputChannels; ++channel)
        buffer.clear (channel, 0, numSamples);
}

juce::AudioProcessorEditor* HuntericeGPProcessor::createEditor()
{
    return new HuntericeGPEditor (*this);
}

void HuntericeGPProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = parameters.copyState(); auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void HuntericeGPProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (parameters.state.getType()))
            parameters.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HuntericeGPProcessor();
}
