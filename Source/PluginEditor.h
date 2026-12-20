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
    juce::Slider expanderThresholdSlider, expanderRatioSlider, expanderRangeSlider, expanderAttackSlider, expanderReleaseSlider;
    juce::Slider compThresholdSlider, compRatioSlider, compAttackSlider, compReleaseSlider, compMakeupSlider;
    juce::Slider limiterCeilingSlider, limiterReleaseSlider;
    juce::Slider overdriveDriveSlider, overdriveToneSlider, overdriveMixSlider, overdriveLevelSlider;
    juce::ToggleButton polarityButton { "POLARITY INVERT" }, gateButton { "GATE ENABLE" }, expanderButton { "EXPANDER ENABLE" }, compButton { "COMPRESSOR ENABLE" }, limiterButton { "LIMITER ENABLE" }, overdriveButton { "OVERDRIVE ENABLE" };
    juce::Label titleLabel, inputLabel, outputLabel, balanceLabel, gateLabel;
    juce::Label expanderThresholdLabel, expanderRatioLabel, expanderRangeLabel, expanderAttackLabel, expanderReleaseLabel;
    juce::Label compThresholdLabel, compRatioLabel, compAttackLabel, compReleaseLabel, compMakeupLabel;
    juce::Label limiterCeilingLabel, limiterReleaseLabel;
    juce::Label overdriveDriveLabel, overdriveToneLabel, overdriveMixLabel, overdriveLevelLabel;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> inputAttachment, outputAttachment, balanceAttachment, gateThresholdAttachment;
    std::unique_ptr<SliderAttachment> expanderThresholdAttachment, expanderRatioAttachment, expanderRangeAttachment, expanderAttackAttachment, expanderReleaseAttachment;
    std::unique_ptr<SliderAttachment> compThresholdAttachment, compRatioAttachment, compAttackAttachment, compReleaseAttachment, compMakeupAttachment;
    std::unique_ptr<SliderAttachment> limiterCeilingAttachment, limiterReleaseAttachment;
    std::unique_ptr<SliderAttachment> overdriveDriveAttachment, overdriveToneAttachment, overdriveMixAttachment, overdriveLevelAttachment;
    std::unique_ptr<ButtonAttachment> polarityAttachment, gateAttachment, expanderAttachment, compAttachment, limiterAttachment, overdriveAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HuntericeGPEditor)
};
