#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <array>
#include <vector>
#include "DSPMath.h"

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
    double getTailLengthSeconds() const override;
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
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> inputGainSmoother, outputGainSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> polaritySmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> balanceLeftSmoother, balanceRightSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> compressorMakeupSmoother, compressorMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> limiterMixSmoother, limiterCeilingSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> overdriveDriveSmoother, overdriveToneSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> overdriveMixSmoother, overdriveLevelSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> distortionDriveSmoother, distortionShapeSmoother, distortionToneSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> distortionMixSmoother, distortionLevelSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> fuzzDriveSmoother, fuzzBiasSmoother, fuzzToneSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> fuzzMixSmoother, fuzzLevelSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> saturationDriveSmoother, saturationWarmthSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> saturationMixSmoother, saturationLevelSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> exciterCutoffSmoother, exciterDriveSmoother, exciterWarmthSmoother, exciterMixSmoother, exciterLevelSmoother;
    std::array<float, 2> exciterLowState { 0.0f, 0.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> chorusRateSmoother, chorusDepthSmoother, chorusDelaySmoother, chorusMixSmoother, chorusWidthSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> flangerRateSmoother, flangerDepthSmoother, flangerManualSmoother, flangerFeedbackSmoother, flangerMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> phaserRateSmoother, phaserDepthSmoother, phaserCentreSmoother, phaserFeedbackSmoother, phaserMixSmoother;
    std::array<std::array<float, 4>, 2> phaserXState {}, phaserYState {};
    std::array<float, 2> phaserFeedbackState { 0.0f, 0.0f };
    double phaserPhase = 0.0;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> tremoloRateSmoother, tremoloDepthSmoother, tremoloShapeSmoother, tremoloStereoSmoother, tremoloMixSmoother;
    double tremoloPhase = 0.0;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> vibratoRateSmoother, vibratoDepthSmoother, vibratoStereoSmoother, vibratoMixSmoother;
    std::array<std::vector<float>, 2> vibratoDelayBuffer;
    int vibratoDelayPosition = 0;
    double vibratoPhase = 0.0;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> delayTimeSmoother, delayFeedbackSmoother, delayToneSmoother, delayMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> reverbDecaySmoother, reverbDampingSmoother, reverbWidthSmoother, reverbMixSmoother;
    juce::Reverb reverb;
    std::array<gbdv::dsp::BiquadCoefficients, 3> eqCoefficients {};
    std::array<std::array<gbdv::dsp::BiquadState, 3>, 2> eqStates {};
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> eqMixSmoother;
    std::array<gbdv::dsp::BiquadCoefficients, 2> shelfCoefficients {};
    std::array<std::array<gbdv::dsp::BiquadState, 2>, 2> shelfStates {};
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> shelfMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> highpassCoefficientSmoother, highpassMixSmoother;
    std::array<float, 2> highpassLowpassState { 0.0f, 0.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> lowpassCoefficientSmoother, lowpassMixSmoother;
    std::array<float, 2> lowpassState { 0.0f, 0.0f };
    gbdv::dsp::BiquadCoefficients steepHighpassCoefficients {}, steepLowpassCoefficients {};
    std::array<gbdv::dsp::BiquadState, 2> steepHighpassStates {}, steepLowpassStates {};
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> steepHighpassMixSmoother, steepLowpassMixSmoother;
    gbdv::dsp::BiquadCoefficients notchCoefficients {};
    std::array<gbdv::dsp::BiquadState, 2> notchStates {};
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> notchMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> tiltAmountSmoother, tiltMixSmoother;
    std::array<float, 2> tiltLowState { 0.0f, 0.0f };
    float tiltPivotCoefficient = 0.0f;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> stereoWidthSmoother, stereoWidenerMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bassMonoCoefficientSmoother, bassMonoAmountSmoother, bassMonoMixSmoother;
    std::array<float, 2> bassMonoLowState { 0.0f, 0.0f };
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> transientAttackSmoother, transientSustainSmoother, transientMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> autoFilterCutoffSmoother, autoFilterRateSmoother, autoFilterDepthSmoother, autoFilterEnvelopeAmountSmoother, autoFilterMixSmoother;
    std::array<float, 2> autoFilterState1 { 0.0f, 0.0f }, autoFilterState2 { 0.0f, 0.0f };
    float autoFilterEnvelope = 0.0f;
    double autoFilterPhase = 0.0;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> bitcrusherBitsSmoother, bitcrusherRateSmoother, bitcrusherMixSmoother;
    std::array<float, 2> bitcrusherHeld { 0.0f, 0.0f };
    int bitcrusherCounter = 0;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> ringModRateSmoother, ringModStereoSmoother, ringModMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> deEsserFrequencySmoother, deEsserThresholdSmoother, deEsserAmountSmoother, deEsserMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> autoWahBaseSmoother, autoWahRangeSmoother, autoWahSensitivitySmoother, autoWahResonanceSmoother, autoWahMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> autoPanRateSmoother, autoPanDepthSmoother, autoPanPhaseSmoother, autoPanMixSmoother;
    double autoPanPhase = 0.0;
    std::array<float, 2> autoWahIntegrator1 { 0.0f, 0.0f }, autoWahIntegrator2 { 0.0f, 0.0f };
    float autoWahEnvelope = 0.0f;
    std::array<float, 2> deEsserLowState { 0.0f, 0.0f };
    float deEsserEnvelope = 0.0f;
    double ringModPhase = 0.0;
    float transientFastEnvelope = 0.0f, transientSlowEnvelope = 0.0f;
    std::array<std::vector<float>, 2> delayBuffer;
    std::array<float, 2> delayToneState { 0.0f, 0.0f };
    int delayWritePosition = 0;
    std::array<float, 2> overdriveToneState { 0.0f, 0.0f };
    std::array<float, 2> distortionToneState { 0.0f, 0.0f };
    std::array<float, 2> fuzzToneState { 0.0f, 0.0f };
    std::array<std::vector<float>, 2> chorusDelayBuffer;
    int chorusDelayPosition = 0;
    double chorusPhase = 0.0;
    std::array<std::vector<float>, 2> flangerDelayBuffer;
    int flangerDelayPosition = 0;
    double flangerPhase = 0.0;
    std::vector<float> limiterDelayLeft, limiterDelayRight;
    int limiterLookaheadSamples = 1, limiterDelayPosition = 0, limiterHoldSamples = 0;
    float limiterEnvelope = 0.0f;
    double processingSampleRate = 44100.0;
    float gateEnvelope = 0.0f, gateGain = 1.0f;
    bool gateIsOpen = true;
    float expanderEnvelope = 0.0f, expanderGain = 1.0f;
    float compressorEnvelope = 0.0f, compressorGain = 1.0f;
    std::atomic<int> lastEditorWidth { 760 }, lastEditorHeight { 560 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HuntericeGPProcessor)
};
