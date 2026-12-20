#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class HuntericeGPEditor final : public juce::AudioProcessorEditor
{
public:
    explicit HuntericeGPEditor (HuntericeGPProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
private:
    HuntericeGPProcessor& processor;
    juce::Slider inputSlider, outputSlider, balanceSlider;
    juce::ToggleButton polarityButton { "POLARITY INVERT" };
    juce::Label titleLabel, inputLabel, outputLabel, balanceLabel;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> inputAttachment, outputAttachment, balanceAttachment;
    std::unique_ptr<ButtonAttachment> polarityAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HuntericeGPEditor)
};
