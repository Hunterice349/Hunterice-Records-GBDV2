#pragma once

#include <JuceHeader.h>
#include <atomic>

class HuntericeGPProcessor final : public juce::AudioProcessor
{
public:
    HuntericeGPProcessor();
    ~HuntericeGPProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    void setLastEditorSize (int width, int height) noexcept;
    juce::Point<int> getLastEditorSize() const noexcept;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    // One shared linear gain ramp keeps both channels sample-aligned and avoids
    // clicks when either gain parameter is automated or changed from the UI.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> gainSmoother;
    std::atomic<int> lastEditorWidth { 760 };
    std::atomic<int> lastEditorHeight { 460 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HuntericeGPProcessor)
};
