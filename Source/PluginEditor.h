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
    juce::Slider inputSlider, outputSlider, balanceSlider, gateThresholdSlider;
    juce::Slider compThresholdSlider, compRatioSlider, compAttackSlider, compReleaseSlider, compMakeupSlider;
    juce::ToggleButton polarityButton { "POLARITY INVERT" }, gateButton { "GATE ENABLE" }, compButton { "COMPRESSOR ENABLE" };
    juce::Label titleLabel, inputLabel, outputLabel, balanceLabel, gateLabel;
    juce::Label compThresholdLabel, compRatioLabel, compAttackLabel, compReleaseLabel, compMakeupLabel;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> inputAttachment, outputAttachment, balanceAttachment, gateThresholdAttachment;
    std::unique_ptr<SliderAttachment> compThresholdAttachment, compRatioAttachment, compAttackAttachment, compReleaseAttachment, compMakeupAttachment;
    std::unique_ptr<ButtonAttachment> polarityAttachment, gateAttachment, compAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HuntericeGPEditor)
};
