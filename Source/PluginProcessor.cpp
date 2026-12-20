#include "PluginProcessor.h"
#include "PluginEditor.h"

HuntericeGPProcessor::HuntericeGPProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "HUNTERICE_GP_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout HuntericeGPProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> ("inputGain", "Input",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("outputGain", "Output",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("polarityInvert", "Polarity", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("stereoBalance", "Stereo Balance",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    return layout;
}

void HuntericeGPProcessor::prepareToPlay (double sampleRate, int)
{
    inputGainSmoother.reset (sampleRate, 0.02);
    outputGainSmoother.reset (sampleRate, 0.02);
    polaritySmoother.reset (sampleRate, 0.005);
    balanceLeftSmoother.reset (sampleRate, 0.02);
    balanceRightSmoother.reset (sampleRate, 0.02);
    inputGainSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("inputGain")->load()));
    outputGainSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("outputGain")->load()));
    polaritySmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("polarityInvert")->load() > 0.5f ? -1.0f : 1.0f);
    const float initialBalance = parameters.getRawParameterValue ("stereoBalance")->load();
    balanceLeftSmoother.setCurrentAndTargetValue (initialBalance > 0.0f ? 1.0f - initialBalance / 100.0f : 1.0f);
    balanceRightSmoother.setCurrentAndTargetValue (initialBalance < 0.0f ? 1.0f + initialBalance / 100.0f : 1.0f);
}

void HuntericeGPProcessor::releaseResources() {}

bool HuntericeGPProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& input = layouts.getMainInputChannelSet();
    const auto& output = layouts.getMainOutputChannelSet();
    return input == output && (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo());
}

void HuntericeGPProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    inputGainSmoother.setTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("inputGain")->load()));
    outputGainSmoother.setTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("outputGain")->load()));
    polaritySmoother.setTargetValue (parameters.getRawParameterValue ("polarityInvert")->load() > 0.5f ? -1.0f : 1.0f);
    const float balance = parameters.getRawParameterValue ("stereoBalance")->load();
    // Constant-centre balance: attenuate only the opposite side; never boost above unity.
    balanceLeftSmoother.setTargetValue (balance > 0.0f ? 1.0f - balance / 100.0f : 1.0f);
    balanceRightSmoother.setTargetValue (balance < 0.0f ? 1.0f + balance / 100.0f : 1.0f);

    const int channels = juce::jmin (2, getTotalNumInputChannels(), getTotalNumOutputChannels(), buffer.getNumChannels());
    const int samples = buffer.getNumSamples();
    float* data[2] = { nullptr, nullptr };
    for (int ch = 0; ch < channels; ++ch) data[ch] = buffer.getWritePointer (ch);

    // Input trim, polarity correction and stereo balance. Mono is deliberately unchanged by balance.
    for (int i = 0; i < samples; ++i)
    {
        const float input = inputGainSmoother.getNextValue();
        const float polarity = polaritySmoother.getNextValue();
        const float leftBalance = channels == 2 ? balanceLeftSmoother.getNextValue() : 1.0f;
        const float rightBalance = channels == 2 ? balanceRightSmoother.getNextValue() : 1.0f;
        if (channels > 0) data[0][i] *= input * polarity * leftBalance;
        if (channels > 1) data[1][i] *= input * polarity * rightBalance;
    }
    for (int i = 0; i < samples; ++i)
    {
        const float master = outputGainSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
            data[ch][i] *= master;
    }
    for (int ch = channels; ch < getTotalNumOutputChannels(); ++ch)
        if (ch < buffer.getNumChannels()) buffer.clear (ch, 0, samples);
}

void HuntericeGPProcessor::setLastEditorSize (int width, int height) noexcept
{
    lastEditorWidth.store (juce::jlimit (660, 1520, width), std::memory_order_relaxed);
    lastEditorHeight.store (juce::jlimit (400, 920, height), std::memory_order_relaxed);
}
juce::Point<int> HuntericeGPProcessor::getLastEditorSize() const noexcept
{
    return { lastEditorWidth.load (std::memory_order_relaxed), lastEditorHeight.load (std::memory_order_relaxed) };
}
juce::AudioProcessorEditor* HuntericeGPProcessor::createEditor() { return new HuntericeGPEditor (*this); }

void HuntericeGPProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = parameters.copyState(); auto xml = state.createXml())
    {
        auto* settings = xml->createNewChildElement ("EDITOR_SETTINGS");
        const auto size = getLastEditorSize();
        settings->setAttribute ("width", size.x);
        settings->setAttribute ("height", size.y);
        copyXmlToBinary (*xml, destData);
    }
}
void HuntericeGPProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (! xml->hasTagName (parameters.state.getType())) return;
        if (auto* settings = xml->getChildByName ("EDITOR_SETTINGS"))
        {
            setLastEditorSize (settings->getIntAttribute ("width", 760), settings->getIntAttribute ("height", 460));
            xml->removeChildElement (settings, true);
        }
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
    }
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HuntericeGPProcessor(); }
