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
    juce::Slider inputSlider, outputSlider;
    juce::Label titleLabel, inputLabel, outputLabel;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<SliderAttachment> inputAttachment, outputAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HuntericeGPEditor)
};
