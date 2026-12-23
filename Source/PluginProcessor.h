#pragma once
#include <JuceHeader.h>
#include <atomic>
#include <algorithm>
#include <cmath>
#include <array>
#include <vector>
#include "DSPMath.h"
#include "EffectChainModel.h"
#include "DriveChainDSP.h"

class PlateReverbEngine
{
public:
    void prepare (double rate)
    {
        sampleRate = juce::jlimit (8000.0, 192000.0, rate);
        const double combMs[4] = { 29.7, 37.1, 41.1, 43.7 };
        const double allpassMs[2] = { 5.1, 7.3 };
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < 4; ++i)
            {
                const double ms = combMs[i] + (ch == 1 ? 1.13 + i * 0.37 : 0.0);
                combBuffers[ch][i].assign (static_cast<size_t> (juce::jmax (8, juce::roundToInt (sampleRate * ms * 0.001))), 0.0f);
            }
            for (int i = 0; i < 2; ++i)
            {
                const double ms = allpassMs[i] + (ch == 1 ? 0.83 + i * 0.29 : 0.0);
                allpassBuffers[ch][i].assign (static_cast<size_t> (juce::jmax (8, juce::roundToInt (sampleRate * ms * 0.001))), 0.0f);
            }
        }
        reset();
    }
    void reset()
    {
        for (auto& channel : combBuffers) for (auto& line : channel) std::fill (line.begin(), line.end(), 0.0f);
        for (auto& channel : allpassBuffers) for (auto& line : channel) std::fill (line.begin(), line.end(), 0.0f);
        combPositions = {}; allpassPositions = {}; dampingStates = {};
    }
    void process (float inL, float inR, float& outL, float& outR, float decaySeconds, float damping, float width, bool stereo)
    {
        outL = processChannel (0, stereo ? 0.92f * inL + 0.08f * inR : inL, decaySeconds, damping);
        outR = stereo ? processChannel (1, 0.92f * inR + 0.08f * inL, decaySeconds, damping) : outL;
        if (stereo)
        {
            const float mid = 0.5f * (outL + outR);
            const float side = 0.5f * (outL - outR) * juce::jlimit (0.0f, 1.5f, width);
            outL = mid + side; outR = mid - side;
        }
    }
private:
    float processChannel (int ch, float input, float decay, float damping)
    {
        const float safeDecay = juce::jlimit (0.3f, 8.0f, std::isfinite (decay) ? decay : 2.5f);
        const float damp = juce::jlimit (0.0f, 0.98f, std::isfinite (damping) ? damping : 0.35f);
        float sum = 0.0f;
        for (int i = 0; i < 4; ++i)
        {
            auto& line = combBuffers[ch][i];
            if (line.empty()) continue;
            auto& pos = combPositions[ch][i];
            const float delayed = line[static_cast<size_t> (pos)];
            dampingStates[ch][i] = delayed * (1.0f - damp) + dampingStates[ch][i] * damp;
            const float delaySeconds = static_cast<float> (line.size() / sampleRate);
            const float feedback = juce::jlimit (0.0f, 0.94f, std::pow (10.0f, -3.0f * delaySeconds / safeDecay));
            line[static_cast<size_t> (pos)] = juce::jlimit (-8.0f, 8.0f, input * 0.25f + dampingStates[ch][i] * feedback);
            if (++pos >= static_cast<int> (line.size())) pos = 0;
            sum += delayed * 0.25f;
        }
        float value = sum;
        for (int i = 0; i < 2; ++i)
        {
            auto& line = allpassBuffers[ch][i];
            if (line.empty()) continue;
            auto& pos = allpassPositions[ch][i];
            const float delayed = line[static_cast<size_t> (pos)];
            const float y = delayed - 0.65f * value;
            line[static_cast<size_t> (pos)] = juce::jlimit (-8.0f, 8.0f, value + 0.65f * y);
            if (++pos >= static_cast<int> (line.size())) pos = 0;
            value = y;
        }
        return std::isfinite (value) ? value : 0.0f;
    }
    double sampleRate = 44100.0;
    std::array<std::array<std::vector<float>, 4>, 2> combBuffers;
    std::array<std::array<std::vector<float>, 2>, 2> allpassBuffers;
    std::array<std::array<int, 4>, 2> combPositions {};
    std::array<std::array<int, 2>, 2> allpassPositions {};
    std::array<std::array<float, 4>, 2> dampingStates {};
};


class HallReverbEngine
{
public:
    void prepare (double rate)
    {
        sampleRate = juce::jlimit (8000.0, 192000.0, rate);
        const double combMs[8] = { 43.1, 47.9, 53.3, 59.1, 61.7, 67.1, 71.9, 79.3 };
        const double allpassMs[4] = { 3.7, 6.1, 8.3, 11.1 };
        for (int ch = 0; ch < 2; ++ch)
        {
            for (int i = 0; i < 8; ++i)
            {
                const double ms = combMs[i] + (ch == 1 ? 1.07 + i * 0.23 : 0.0);
                combBuffers[ch][i].assign (static_cast<size_t> (juce::jmax (8, juce::roundToInt (sampleRate * ms * 0.001))), 0.0f);
            }
            for (int i = 0; i < 4; ++i)
            {
                const double ms = allpassMs[i] + (ch == 1 ? 0.61 + i * 0.19 : 0.0);
                allpassBuffers[ch][i].assign (static_cast<size_t> (juce::jmax (8, juce::roundToInt (sampleRate * ms * 0.001))), 0.0f);
            }
        }
        reset();
    }
    void reset()
    {
        for (auto& channel : combBuffers) for (auto& line : channel) std::fill (line.begin(), line.end(), 0.0f);
        for (auto& channel : allpassBuffers) for (auto& line : channel) std::fill (line.begin(), line.end(), 0.0f);
        combPositions = {}; allpassPositions = {}; dampingStates = {};
    }
    void process (float inL, float inR, float& outL, float& outR, float decaySeconds, float damping, float width, bool stereo)
    {
        outL = processChannel (0, stereo ? 0.88f * inL + 0.12f * inR : inL, decaySeconds, damping);
        outR = stereo ? processChannel (1, 0.88f * inR + 0.12f * inL, decaySeconds, damping) : outL;
        if (stereo)
        {
            const float mid = 0.5f * (outL + outR);
            const float side = 0.5f * (outL - outR) * juce::jlimit (0.0f, 1.5f, width);
            outL = mid + side; outR = mid - side;
        }
    }
private:
    float processChannel (int ch, float input, float decay, float damping)
    {
        const float safeDecay = juce::jlimit (0.5f, 15.0f, std::isfinite (decay) ? decay : 5.0f);
        const float damp = juce::jlimit (0.0f, 0.98f, std::isfinite (damping) ? damping : 0.4f);
        float sum = 0.0f;
        for (int i = 0; i < 8; ++i)
        {
            auto& line = combBuffers[ch][i];
            if (line.empty()) continue;
            auto& pos = combPositions[ch][i];
            const float delayed = line[static_cast<size_t> (pos)];
            dampingStates[ch][i] += (1.0f - damp) * (delayed - dampingStates[ch][i]);
            const float delaySeconds = static_cast<float> (line.size() / sampleRate);
            const float feedback = gbdv::dsp::reverbFeedbackForRt60 (delaySeconds, safeDecay, 0.97f);
            line[static_cast<size_t> (pos)] = juce::jlimit (-8.0f, 8.0f, input * 0.18f + dampingStates[ch][i] * feedback);
            if (++pos >= static_cast<int> (line.size())) pos = 0;
            sum += delayed * 0.125f;
        }
        float value = sum;
        for (int i = 0; i < 4; ++i)
        {
            auto& line = allpassBuffers[ch][i];
            if (line.empty()) continue;
            auto& pos = allpassPositions[ch][i];
            const float delayed = line[static_cast<size_t> (pos)];
            const float y = delayed - 0.72f * value;
            line[static_cast<size_t> (pos)] = juce::jlimit (-8.0f, 8.0f, value + 0.72f * y);
            if (++pos >= static_cast<int> (line.size())) pos = 0;
            value = y;
        }
        return std::isfinite (value) ? value : 0.0f;
    }
    double sampleRate = 44100.0;
    std::array<std::array<std::vector<float>, 8>, 2> combBuffers;
    std::array<std::array<std::vector<float>, 4>, 2> allpassBuffers;
    std::array<std::array<int, 8>, 2> combPositions {};
    std::array<std::array<int, 4>, 2> allpassPositions {};
    std::array<std::array<float, 8>, 2> dampingStates {};
};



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

    // Message/state-thread API only. The audio callback must never acquire this lock.
    std::uint32_t addEffectToChain (gbdv::chain::EffectType type, std::uint8_t parameterCount, bool enabled = true);
    bool removeEffectFromChain (std::uint32_t instanceId);
    bool moveEffectInChain (std::uint32_t instanceId, int direction);
    bool setEffectChainParameter (std::uint32_t instanceId, std::size_t parameterIndex, float normalizedValue);
    bool setEffectChainEnabled (std::uint32_t instanceId, bool enabled);
    gbdv::chain::EffectChainSnapshot getEffectChainSnapshot() const;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> inputGainSmoother, outputGainSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> polaritySmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> balanceLeftSmoother, balanceRightSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> compressorMakeupSmoother, compressorMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> multibandLowCoeffSmoother, multibandHighCoeffSmoother, multibandThresholdSmoother, multibandRatioSmoother, multibandAttackSmoother, multibandReleaseSmoother, multibandMixSmoother;
    std::array<float, 2> multibandLowState { 0.0f, 0.0f }, multibandMidState { 0.0f, 0.0f };
    std::array<float, 3> multibandEnvelope { 0.0f, 0.0f, 0.0f }, multibandGain { 1.0f, 1.0f, 1.0f };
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
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> tapeWowRateSmoother, tapeWowDepthSmoother, tapeFlutterRateSmoother, tapeFlutterDepthSmoother, tapeWowMixSmoother, tapeWowStereoSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> rotaryLowRateSmoother, rotaryHighRateSmoother, rotaryDepthSmoother, rotaryMixSmoother;
    std::array<float, 2> rotaryLowState { 0.0f, 0.0f };
    double rotaryLowPhase = 0.0, rotaryHighPhase = 0.0;
    std::array<std::vector<float>, 2> tapeWowDelayBuffer;
    int tapeWowDelayPosition = 0;
    double tapeWowPhase = 0.0, tapeFlutterPhase = 0.0;
    std::array<std::vector<float>, 2> vibratoDelayBuffer;
    int vibratoDelayPosition = 0;
    double vibratoPhase = 0.0;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> delayTimeSmoother, delayFeedbackSmoother, delayToneSmoother, delayMixSmoother;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> reverbDecaySmoother, reverbDampingSmoother, reverbWidthSmoother, reverbMixSmoother;
    juce::Reverb reverb;
    PlateReverbEngine plateReverb;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> plateDecaySmoother, plateDampingSmoother, plateWidthSmoother, plateMixSmoother;
    HallReverbEngine hallReverb;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> hallDecaySmoother, hallDampingSmoother, hallWidthSmoother, hallMixSmoother;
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
    mutable juce::CriticalSection effectChainLock;
    gbdv::chain::EffectChainModel effectChain;
    gbdv::chain::DriveChainDSP driveChainDSP;
    std::atomic<int> lastEditorWidth { 760 }, lastEditorHeight { 560 };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HuntericeGPProcessor)
};
