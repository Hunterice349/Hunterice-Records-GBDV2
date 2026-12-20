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
    inputGainSmoother.reset (sampleRate, 0.02);
    outputGainSmoother.reset (sampleRate, 0.02);

    const auto inputDb = parameters.getRawParameterValue ("inputGain")->load();
    const auto outputDb = parameters.getRawParameterValue ("outputGain")->load();
    inputGainSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (inputDb));
    outputGainSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (outputDb));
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
    inputGainSmoother.setTargetValue (juce::Decibels::decibelsToGain (inputDb));
    outputGainSmoother.setTargetValue (juce::Decibels::decibelsToGain (outputDb));

    const auto channelsToProcess = juce::jmin (getTotalNumInputChannels(),
                                                getTotalNumOutputChannels(),
                                                buffer.getNumChannels());
    const auto numSamples = buffer.getNumSamples();

    // Cache channel pointers once per block; avoid repeated pointer lookups in
    // the sample loop. Both gain stages remain sample-aligned across channels.
    float* channelData[2] = { nullptr, nullptr };
    for (int channel = 0; channel < channelsToProcess; ++channel)
        channelData[channel] = buffer.getWritePointer (channel);

    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto inputGain = inputGainSmoother.getNextValue();
        for (int channel = 0; channel < channelsToProcess; ++channel)
            channelData[channel][sample] *= inputGain;
    }

    // Future effect-chain processing belongs between input trim and master.
    for (int sample = 0; sample < numSamples; ++sample)
    {
        const auto outputGain = outputGainSmoother.getNextValue();
        for (int channel = 0; channel < channelsToProcess; ++channel)
            channelData[channel][sample] *= outputGain;
    }

    for (int channel = channelsToProcess; channel < getTotalNumOutputChannels(); ++channel)
        if (channel < buffer.getNumChannels())
            buffer.clear (channel, 0, numSamples);
}

void HuntericeGPProcessor::setLastEditorSize (int width, int height) noexcept
{
    lastEditorWidth.store (juce::jlimit (660, 1520, width), std::memory_order_relaxed);
    lastEditorHeight.store (juce::jlimit (400, 920, height), std::memory_order_relaxed);
}

juce::Point<int> HuntericeGPProcessor::getLastEditorSize() const noexcept
{
    return { lastEditorWidth.load (std::memory_order_relaxed),
             lastEditorHeight.load (std::memory_order_relaxed) };
}

juce::AudioProcessorEditor* HuntericeGPProcessor::createEditor()
{
    return new HuntericeGPEditor (*this);
}

void HuntericeGPProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = parameters.copyState(); auto xml = state.createXml())
    {
        auto* editorSettings = xml->createNewChildElement ("EDITOR_SETTINGS");
        const auto editorSize = getLastEditorSize();
        editorSettings->setAttribute ("width", editorSize.x);
        editorSettings->setAttribute ("height", editorSize.y);
        copyXmlToBinary (*xml, destData);
    }
}

void HuntericeGPProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (! xml->hasTagName (parameters.state.getType()))
            return;

        if (auto* editorSettings = xml->getChildByName ("EDITOR_SETTINGS"))
        {
            const auto width = editorSettings->getIntAttribute ("width", 760);
            const auto height = editorSettings->getIntAttribute ("height", 460);
            setLastEditorSize (width, height);
            xml->removeChildElement (editorSettings, true);
        }

        parameters.replaceState (juce::ValueTree::fromXml (*xml));
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new HuntericeGPProcessor();
}
