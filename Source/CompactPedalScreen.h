#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <memory>
#include <vector>

// Screen-led parameter editor. Every control attaches directly to an existing APVTS ID.
class CompactPedalScreen final : public juce::Component
{
public:
    explicit CompactPedalScreen (juce::AudioProcessorValueTreeState& state);
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Module
    {
        juce::String name;
        juce::String enableId;
        std::vector<juce::String> parameterIds;
    };

    static const std::vector<Module>& getModules();
    void selectModule();
    void clearAttachments();

    juce::AudioProcessorValueTreeState& parameters;
    juce::ComboBox moduleSelector;
    juce::ToggleButton enableButton { "MODULE ON" };
    juce::Label heading, hint;
    std::array<juce::Slider, 12> controls;
    std::array<juce::Label, 12> labels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> sliderAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> enableAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (CompactPedalScreen)
};
