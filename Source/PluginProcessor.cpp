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
    layout.add (std::make_unique<juce::AudioParameterBool> ("gateEnabled", "Gate", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("gateThreshold", "Gate Threshold",
        juce::NormalisableRange<float> (-80.0f, 0.0f, 0.1f), -60.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    return layout;
}

void HuntericeGPProcessor::prepareToPlay (double sampleRate, int)
{
    processingSampleRate = juce::jmax (1.0, sampleRate);
    inputGainSmoother.reset (processingSampleRate, 0.02);
    outputGainSmoother.reset (processingSampleRate, 0.02);
    polaritySmoother.reset (processingSampleRate, 0.005);
    balanceLeftSmoother.reset (processingSampleRate, 0.02);
    balanceRightSmoother.reset (processingSampleRate, 0.02);
    inputGainSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("inputGain")->load()));
    outputGainSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("outputGain")->load()));
    polaritySmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("polarityInvert")->load() > 0.5f ? -1.0f : 1.0f);
    const float initialBalance = parameters.getRawParameterValue ("stereoBalance")->load();
    balanceLeftSmoother.setCurrentAndTargetValue (initialBalance > 0.0f ? 1.0f - initialBalance / 100.0f : 1.0f);
    balanceRightSmoother.setCurrentAndTargetValue (initialBalance < 0.0f ? 1.0f + initialBalance / 100.0f : 1.0f);
    gateEnvelope = 0.0f;
    gateGain = 1.0f;
    gateIsOpen = true;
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
    balanceLeftSmoother.setTargetValue (balance > 0.0f ? 1.0f - balance / 100.0f : 1.0f);
    balanceRightSmoother.setTargetValue (balance < 0.0f ? 1.0f + balance / 100.0f : 1.0f);

    const bool gateEnabled = parameters.getRawParameterValue ("gateEnabled")->load() > 0.5f;
    const float thresholdDb = parameters.getRawParameterValue ("gateThreshold")->load();
    const float openThreshold = juce::Decibels::decibelsToGain (thresholdDb);
    const float closeThreshold = openThreshold * 0.70710678f; // 3 dB hysteresis prevents chatter.
    const float attackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.002));
    const float releaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.080));
    const int channels = juce::jmin (2, getTotalNumInputChannels(), getTotalNumOutputChannels(), buffer.getNumChannels());
    const int samples = buffer.getNumSamples();
    float* data[2] = { nullptr, nullptr };
    for (int ch = 0; ch < channels; ++ch) data[ch] = buffer.getWritePointer (ch);

    // Linked peak detector: mono and stereo use the same threshold and gate envelope.
    for (int i = 0; i < samples; ++i)
    {
        float detector = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            detector = juce::jmax (detector, std::abs (data[ch][i]));
        const float coeff = detector > gateEnvelope ? attackCoeff : releaseCoeff;
        gateEnvelope += coeff * (detector - gateEnvelope);

        if (gateEnabled)
        {
            if (gateEnvelope >= openThreshold) gateIsOpen = true;
            else if (gateEnvelope <= closeThreshold) gateIsOpen = false;
        }
        else
            gateIsOpen = true;

        const float gateTarget = gateIsOpen ? 1.0f : 0.0f;
        const float gateTime = gateTarget > gateGain ? 0.005f : 0.100f;
        const float gateCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * gateTime));
        gateGain += gateCoeff * (gateTarget - gateGain);

        const float input = inputGainSmoother.getNextValue();
        const float polarity = polaritySmoother.getNextValue();
        const float leftBalance = channels == 2 ? balanceLeftSmoother.getNextValue() : 1.0f;
        const float rightBalance = channels == 2 ? balanceRightSmoother.getNextValue() : 1.0f;
        if (channels > 0) data[0][i] *= input * polarity * leftBalance * gateGain;
        if (channels > 1) data[1][i] *= input * polarity * rightBalance * gateGain;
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
