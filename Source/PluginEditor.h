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
    juce::Slider inputSlider, outputSlider, balanceSlider, gateThresholdSlider, stereoWidthSlider;
    juce::Slider expanderThresholdSlider, expanderRatioSlider, expanderRangeSlider, expanderAttackSlider, expanderReleaseSlider;
    juce::Slider compThresholdSlider, compRatioSlider, compAttackSlider, compReleaseSlider, compMakeupSlider;
    juce::Slider limiterCeilingSlider, limiterReleaseSlider;
    juce::Slider overdriveDriveSlider, overdriveToneSlider, overdriveMixSlider, overdriveLevelSlider;
    juce::Slider distortionDriveSlider, distortionShapeSlider, distortionToneSlider, distortionMixSlider, distortionLevelSlider;
    juce::Slider fuzzDriveSlider, fuzzBiasSlider, fuzzToneSlider, fuzzMixSlider, fuzzLevelSlider;
    juce::Slider saturationDriveSlider, saturationWarmthSlider, saturationMixSlider, saturationLevelSlider;
    juce::Slider chorusRateSlider, chorusDepthSlider, chorusDelaySlider, chorusMixSlider, chorusWidthSlider;
    juce::Slider flangerRateSlider, flangerDepthSlider, flangerManualSlider, flangerFeedbackSlider, flangerMixSlider;
    juce::Slider phaserRateSlider, phaserDepthSlider, phaserCentreSlider, phaserFeedbackSlider, phaserMixSlider;
    juce::Slider tremoloRateSlider, tremoloDepthSlider, tremoloShapeSlider, tremoloStereoSlider, tremoloMixSlider;
    juce::Slider vibratoRateSlider, vibratoDepthSlider, vibratoStereoSlider, vibratoMixSlider;
    juce::Slider delayTimeSlider, delayFeedbackSlider, delayToneSlider, delayMixSlider;
    juce::Slider reverbDecaySlider, reverbDampingSlider, reverbWidthSlider, reverbMixSlider;
    juce::Slider eqLowSlider, eqMidSlider, eqHighSlider;
    juce::Slider eqLowFrequencySlider, eqMidFrequencySlider, eqHighFrequencySlider, eqLowQSlider, eqMidQSlider, eqHighQSlider;
    juce::Slider lowShelfFrequencySlider, lowShelfGainSlider, lowShelfSlopeSlider, highShelfFrequencySlider, highShelfGainSlider, highShelfSlopeSlider;
    juce::Slider highpassCutoffSlider, lowpassCutoffSlider, notchFrequencySlider, notchQSlider, tiltAmountSlider;
    juce::Slider transientAttackSlider, transientSustainSlider, autoFilterCutoffSlider, autoFilterRateSlider, autoFilterDepthSlider, autoFilterEnvelopeSlider, autoFilterMixSlider;
    juce::Slider bitcrusherBitsSlider, bitcrusherRateSlider, bitcrusherMixSlider;
    juce::Slider ringModRateSlider, ringModStereoSlider, ringModMixSlider;
    juce::Slider deEsserFrequencySlider, deEsserThresholdSlider, deEsserAmountSlider;
    juce::ToggleButton deEsserButton { "DE-ESSER ENABLE" };
    juce::Label deEsserFrequencyLabel, deEsserThresholdLabel, deEsserAmountLabel;
    juce::ToggleButton ringModButton { "RING MODULATOR ENABLE" };
    juce::Label ringModRateLabel, ringModStereoLabel, ringModMixLabel;
    juce::ToggleButton bitcrusherButton { "BITCRUSHER ENABLE" };
    juce::Label bitcrusherBitsLabel, bitcrusherRateLabel, bitcrusherMixLabel;
    juce::ToggleButton autoFilterButton { "AUTO FILTER ENABLE" };
    juce::ToggleButton eqButton { "PARAMETRIC EQ ENABLE" }, shelfEqButton { "SHELF EQ ENABLE" }, highpassButton { "HIGH-PASS ENABLE" }, lowpassButton { "LOW-PASS ENABLE" }, notchButton { "NOTCH FILTER ENABLE" }, tiltButton { "TILT EQ ENABLE" }, stereoWidenerButton { "STEREO WIDENER ENABLE" }, transientShaperButton { "TRANSIENT SHAPER ENABLE" };
    juce::ToggleButton polarityButton { "POLARITY INVERT" }, gateButton { "GATE ENABLE" }, expanderButton { "EXPANDER ENABLE" }, compButton { "COMPRESSOR ENABLE" }, limiterButton { "LIMITER ENABLE" }, overdriveButton { "OVERDRIVE ENABLE" }, distortionButton { "DISTORTION ENABLE" }, fuzzButton { "FUZZ ENABLE" }, saturationButton { "SATURATION ENABLE" }, chorusButton { "CHORUS ENABLE" }, flangerButton { "FLANGER ENABLE" }, phaserButton { "PHASER ENABLE" }, tremoloButton { "TREMOLO ENABLE" }, vibratoButton { "VIBRATO ENABLE" }, delayButton { "DELAY ENABLE" }, pingPongButton { "PING-PONG" }, reverbButton { "REVERB ENABLE" };
    juce::Label titleLabel, inputLabel, outputLabel, balanceLabel, gateLabel, stereoWidthLabel;
    juce::Label expanderThresholdLabel, expanderRatioLabel, expanderRangeLabel, expanderAttackLabel, expanderReleaseLabel;
    juce::Label compThresholdLabel, compRatioLabel, compAttackLabel, compReleaseLabel, compMakeupLabel;
    juce::Label limiterCeilingLabel, limiterReleaseLabel;
    juce::Label overdriveDriveLabel, overdriveToneLabel, overdriveMixLabel, overdriveLevelLabel;
    juce::Label distortionDriveLabel, distortionShapeLabel, distortionToneLabel, distortionMixLabel, distortionLevelLabel;
    juce::Label fuzzDriveLabel, fuzzBiasLabel, fuzzToneLabel, fuzzMixLabel, fuzzLevelLabel;
    juce::Label saturationDriveLabel, saturationWarmthLabel, saturationMixLabel, saturationLevelLabel;
    juce::Label chorusRateLabel, chorusDepthLabel, chorusDelayLabel, chorusMixLabel, chorusWidthLabel;
    juce::Label flangerRateLabel, flangerDepthLabel, flangerManualLabel, flangerFeedbackLabel, flangerMixLabel;
    juce::Label phaserRateLabel, phaserDepthLabel, phaserCentreLabel, phaserFeedbackLabel, phaserMixLabel;
    juce::Label tremoloRateLabel, tremoloDepthLabel, tremoloShapeLabel, tremoloStereoLabel, tremoloMixLabel;
    juce::Label vibratoRateLabel, vibratoDepthLabel, vibratoStereoLabel, vibratoMixLabel;
    juce::Label delayTimeLabel, delayFeedbackLabel, delayToneLabel, delayMixLabel;
    juce::Label reverbDecayLabel, reverbDampingLabel, reverbWidthLabel, reverbMixLabel;
    juce::Label eqLowLabel, eqMidLabel, eqHighLabel;
    juce::Label eqLowFrequencyLabel, eqMidFrequencyLabel, eqHighFrequencyLabel, eqLowQLabel, eqMidQLabel, eqHighQLabel;
    juce::Label lowShelfFrequencyLabel, lowShelfGainLabel, lowShelfSlopeLabel, highShelfFrequencyLabel, highShelfGainLabel, highShelfSlopeLabel;
    juce::Label highpassCutoffLabel, lowpassCutoffLabel, notchFrequencyLabel, notchQLabel, tiltAmountLabel;
    juce::Label transientAttackLabel, transientSustainLabel, autoFilterCutoffLabel, autoFilterRateLabel, autoFilterDepthLabel, autoFilterEnvelopeLabel, autoFilterMixLabel;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    std::unique_ptr<SliderAttachment> inputAttachment, outputAttachment, balanceAttachment, gateThresholdAttachment, stereoWidthAttachment;
    std::unique_ptr<SliderAttachment> expanderThresholdAttachment, expanderRatioAttachment, expanderRangeAttachment, expanderAttackAttachment, expanderReleaseAttachment;
    std::unique_ptr<SliderAttachment> compThresholdAttachment, compRatioAttachment, compAttackAttachment, compReleaseAttachment, compMakeupAttachment;
    std::unique_ptr<SliderAttachment> limiterCeilingAttachment, limiterReleaseAttachment;
    std::unique_ptr<SliderAttachment> overdriveDriveAttachment, overdriveToneAttachment, overdriveMixAttachment, overdriveLevelAttachment;
    std::unique_ptr<SliderAttachment> distortionDriveAttachment, distortionShapeAttachment, distortionToneAttachment, distortionMixAttachment, distortionLevelAttachment;
    std::unique_ptr<SliderAttachment> fuzzDriveAttachment, fuzzBiasAttachment, fuzzToneAttachment, fuzzMixAttachment, fuzzLevelAttachment;
    std::unique_ptr<SliderAttachment> saturationDriveAttachment, saturationWarmthAttachment, saturationMixAttachment, saturationLevelAttachment;
    std::unique_ptr<SliderAttachment> chorusRateAttachment, chorusDepthAttachment, chorusDelayAttachment, chorusMixAttachment, chorusWidthAttachment;
    std::unique_ptr<SliderAttachment> flangerRateAttachment, flangerDepthAttachment, flangerManualAttachment, flangerFeedbackAttachment, flangerMixAttachment;
    std::unique_ptr<SliderAttachment> phaserRateAttachment, phaserDepthAttachment, phaserCentreAttachment, phaserFeedbackAttachment, phaserMixAttachment;
    std::unique_ptr<SliderAttachment> tremoloRateAttachment, tremoloDepthAttachment, tremoloShapeAttachment, tremoloStereoAttachment, tremoloMixAttachment;
    std::unique_ptr<SliderAttachment> vibratoRateAttachment, vibratoDepthAttachment, vibratoStereoAttachment, vibratoMixAttachment;
    std::unique_ptr<SliderAttachment> delayTimeAttachment, delayFeedbackAttachment, delayToneAttachment, delayMixAttachment;
    std::unique_ptr<SliderAttachment> reverbDecayAttachment, reverbDampingAttachment, reverbWidthAttachment, reverbMixAttachment;
    std::unique_ptr<SliderAttachment> eqLowAttachment, eqMidAttachment, eqHighAttachment;
    std::unique_ptr<SliderAttachment> eqLowFrequencyAttachment, eqMidFrequencyAttachment, eqHighFrequencyAttachment, eqLowQAttachment, eqMidQAttachment, eqHighQAttachment;
    std::unique_ptr<SliderAttachment> lowShelfFrequencyAttachment, lowShelfGainAttachment, lowShelfSlopeAttachment, highShelfFrequencyAttachment, highShelfGainAttachment, highShelfSlopeAttachment;
    std::unique_ptr<SliderAttachment> highpassCutoffAttachment, lowpassCutoffAttachment, notchFrequencyAttachment, notchQAttachment, tiltAmountAttachment;
    std::unique_ptr<SliderAttachment> transientAttackAttachment, transientSustainAttachment;
    std::unique_ptr<SliderAttachment> autoFilterCutoffAttachment, autoFilterRateAttachment, autoFilterDepthAttachment, autoFilterEnvelopeAttachment, autoFilterMixAttachment;
    std::unique_ptr<SliderAttachment> bitcrusherBitsAttachment, bitcrusherRateAttachment, bitcrusherMixAttachment;
    std::unique_ptr<SliderAttachment> ringModRateAttachment, ringModStereoAttachment, ringModMixAttachment;
    std::unique_ptr<SliderAttachment> deEsserFrequencyAttachment, deEsserThresholdAttachment, deEsserAmountAttachment;
    std::unique_ptr<ButtonAttachment> deEsserAttachment;
    std::unique_ptr<ButtonAttachment> bitcrusherAttachment, ringModAttachment;
    std::unique_ptr<ButtonAttachment> autoFilterAttachment;
    std::unique_ptr<ButtonAttachment> eqAttachment, shelfEqAttachment, highpassAttachment, lowpassAttachment, notchAttachment, tiltAttachment, stereoWidenerAttachment, transientShaperAttachment;
    std::unique_ptr<ButtonAttachment> polarityAttachment, gateAttachment, expanderAttachment, compAttachment, limiterAttachment, overdriveAttachment, distortionAttachment, fuzzAttachment, saturationAttachment, chorusAttachment, flangerAttachment, phaserAttachment, tremoloAttachment, vibratoAttachment, delayAttachment, pingPongAttachment, reverbAttachment;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (HuntericeGPEditor)
};
