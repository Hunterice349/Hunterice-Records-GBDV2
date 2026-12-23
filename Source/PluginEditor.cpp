#include "PluginEditor.h"

HuntericeGPEditor::HuntericeGPEditor (HuntericeGPProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    const auto savedSize = processor.getLastEditorSize();
    setResizable (true, true);
    setResizeLimits (660, 900, 1520, 2200);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio (760.0 / 1100.0);
    const int initialWidth = juce::jlimit (660, 1520, savedSize.x);
    setSize (initialWidth, juce::roundToInt (initialWidth * 1100.0 / 760.0));

    titleLabel.setText ("HUNTERICE RECORDS - GBDV 2", juce::dontSendNotification);
    titleLabel.setJustificationType (juce::Justification::centred);
    titleLabel.setColour (juce::Label::textColourId, juce::Colour (0xfff0f0f0));
    addAndMakeVisible (titleLabel);

    auto setup = [this] (juce::Slider& s, juce::Label& l, const juce::String& name)
    {
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.2f, juce::MathConstants<float>::pi * 2.8f, true);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 82, 22);
        s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xffd49b48));
        s.setColour (juce::Slider::thumbColourId, juce::Colour (0xfff3c878));
        s.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff555555));
        l.setText (name, juce::dontSendNotification);
        l.setJustificationType (juce::Justification::centred);
        l.setColour (juce::Label::textColourId, juce::Colour (0xffd9d9d9));
        addAndMakeVisible (s); addAndMakeVisible (l);
    };
    setup (inputSlider, inputLabel, "INPUT TRIM");
    setup (outputSlider, outputLabel, "MASTER");
    setup (balanceSlider, balanceLabel, "STEREO BALANCE");
    balanceSlider.setRange (-100.0, 100.0, 0.1);
    balanceSlider.setTextValueSuffix (" %");
    balanceAttachment = std::make_unique<SliderAttachment> (processor.parameters, "stereoBalance", balanceSlider);
    inputAttachment = std::make_unique<SliderAttachment> (processor.parameters, "inputGain", inputSlider);
    outputAttachment = std::make_unique<SliderAttachment> (processor.parameters, "outputGain", outputSlider);

    auto setupLinear = [this] (juce::Slider& slider, juce::Label& label, const juce::String& name,
                               const juce::String& suffix, double min, double max, double step)
    {
        slider.setSliderStyle (juce::Slider::LinearHorizontal);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 76, 18);
        slider.setRange (min, max, step);
        slider.setTextValueSuffix (suffix);
        slider.setColour (juce::Slider::trackColourId, juce::Colour (0xffd49b48));
        slider.setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
        slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff555555));
        label.setText (name, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setColour (juce::Label::textColourId, juce::Colour (0xffd9d9d9));
        addAndMakeVisible (slider); addAndMakeVisible (label);
    };
    setupLinear (gateThresholdSlider, gateLabel, "GATE THRESHOLD", " dB", -80.0, 0.0, 0.1);
    gateThresholdAttachment = std::make_unique<SliderAttachment> (processor.parameters, "gateThreshold", gateThresholdSlider);
    setupLinear (expanderThresholdSlider, expanderThresholdLabel, "EXP THRESH", " dB", -80.0, 0.0, 0.1);
    setupLinear (expanderRatioSlider, expanderRatioLabel, "EXP RATIO", ":1", 1.0, 10.0, 0.1);
    setupLinear (expanderRangeSlider, expanderRangeLabel, "EXP RANGE", " dB", 0.0, 48.0, 0.1);
    setupLinear (expanderAttackSlider, expanderAttackLabel, "EXP ATTACK", " ms", 0.1, 100.0, 0.1);
    setupLinear (expanderReleaseSlider, expanderReleaseLabel, "EXP RELEASE", " ms", 10.0, 1000.0, 1.0);
    expanderThresholdAttachment = std::make_unique<SliderAttachment> (processor.parameters, "expanderThreshold", expanderThresholdSlider);
    expanderRatioAttachment = std::make_unique<SliderAttachment> (processor.parameters, "expanderRatio", expanderRatioSlider);
    expanderRangeAttachment = std::make_unique<SliderAttachment> (processor.parameters, "expanderRange", expanderRangeSlider);
    expanderAttackAttachment = std::make_unique<SliderAttachment> (processor.parameters, "expanderAttack", expanderAttackSlider);
    expanderReleaseAttachment = std::make_unique<SliderAttachment> (processor.parameters, "expanderRelease", expanderReleaseSlider);
    setupLinear (compThresholdSlider, compThresholdLabel, "COMP THRESH", " dB", -60.0, 0.0, 0.1);
    setupLinear (compRatioSlider, compRatioLabel, "RATIO", ":1", 1.0, 20.0, 0.1);
    setupLinear (compAttackSlider, compAttackLabel, "ATTACK", " ms", 0.1, 100.0, 0.1);
    setupLinear (compReleaseSlider, compReleaseLabel, "RELEASE", " ms", 10.0, 1000.0, 1.0);
    setupLinear (compMakeupSlider, compMakeupLabel, "MAKEUP", " dB", -12.0, 24.0, 0.1);
    compThresholdAttachment = std::make_unique<SliderAttachment> (processor.parameters, "compressorThreshold", compThresholdSlider);
    compRatioAttachment = std::make_unique<SliderAttachment> (processor.parameters, "compressorRatio", compRatioSlider);
    compAttackAttachment = std::make_unique<SliderAttachment> (processor.parameters, "compressorAttack", compAttackSlider);
    compReleaseAttachment = std::make_unique<SliderAttachment> (processor.parameters, "compressorRelease", compReleaseSlider);
    compMakeupAttachment = std::make_unique<SliderAttachment> (processor.parameters, "compressorMakeup", compMakeupSlider);
    setupLinear (limiterCeilingSlider, limiterCeilingLabel, "LIMITER CEILING", " dBFS", -12.0, 0.0, 0.1);
    setupLinear (limiterReleaseSlider, limiterReleaseLabel, "LIMITER RELEASE", " ms", 10.0, 500.0, 1.0);
    limiterCeilingAttachment = std::make_unique<SliderAttachment> (processor.parameters, "limiterCeiling", limiterCeilingSlider);
    limiterReleaseAttachment = std::make_unique<SliderAttachment> (processor.parameters, "limiterRelease", limiterReleaseSlider);
    setupLinear (overdriveDriveSlider, overdriveDriveLabel, "OD DRIVE", " dB", 0.0, 30.0, 0.1);
    setupLinear (overdriveToneSlider, overdriveToneLabel, "OD TONE", " Hz", 500.0, 16000.0, 1.0);
    setupLinear (overdriveMixSlider, overdriveMixLabel, "OD MIX", " %", 0.0, 100.0, 0.1);
    setupLinear (overdriveLevelSlider, overdriveLevelLabel, "OD LEVEL", " dB", -24.0, 12.0, 0.1);
    overdriveDriveAttachment = std::make_unique<SliderAttachment> (processor.parameters, "overdriveDrive", overdriveDriveSlider);
    overdriveToneAttachment = std::make_unique<SliderAttachment> (processor.parameters, "overdriveTone", overdriveToneSlider);
    overdriveMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "overdriveMix", overdriveMixSlider);
    overdriveLevelAttachment = std::make_unique<SliderAttachment> (processor.parameters, "overdriveLevel", overdriveLevelSlider);
    setupLinear (distortionDriveSlider, distortionDriveLabel, "DIST DRIVE", " dB", 0.0, 36.0, 0.1);
    setupLinear (distortionShapeSlider, distortionShapeLabel, "DIST SHAPE", " %", 0.0, 100.0, 0.1);
    setupLinear (distortionToneSlider, distortionToneLabel, "DIST TONE", " Hz", 500.0, 16000.0, 1.0);
    setupLinear (distortionMixSlider, distortionMixLabel, "DIST MIX", " %", 0.0, 100.0, 0.1);
    setupLinear (distortionLevelSlider, distortionLevelLabel, "DIST LEVEL", " dB", -24.0, 12.0, 0.1);
    distortionDriveAttachment = std::make_unique<SliderAttachment> (processor.parameters, "distortionDrive", distortionDriveSlider);
    distortionShapeAttachment = std::make_unique<SliderAttachment> (processor.parameters, "distortionShape", distortionShapeSlider);
    distortionToneAttachment = std::make_unique<SliderAttachment> (processor.parameters, "distortionTone", distortionToneSlider);
    distortionMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "distortionMix", distortionMixSlider);
    distortionLevelAttachment = std::make_unique<SliderAttachment> (processor.parameters, "distortionLevel", distortionLevelSlider);
    setupLinear (fuzzDriveSlider, fuzzDriveLabel, "FUZZ DRIVE", " dB", 0.0, 36.0, 0.1);
    setupLinear (fuzzBiasSlider, fuzzBiasLabel, "FUZZ BIAS", " %", -100.0, 100.0, 0.1);
    setupLinear (fuzzToneSlider, fuzzToneLabel, "FUZZ TONE", " Hz", 500.0, 16000.0, 1.0);
    setupLinear (fuzzMixSlider, fuzzMixLabel, "FUZZ MIX", " %", 0.0, 100.0, 0.1);
    setupLinear (fuzzLevelSlider, fuzzLevelLabel, "FUZZ LEVEL", " dB", -24.0, 12.0, 0.1);
    fuzzDriveAttachment = std::make_unique<SliderAttachment> (processor.parameters, "fuzzDrive", fuzzDriveSlider);
    fuzzBiasAttachment = std::make_unique<SliderAttachment> (processor.parameters, "fuzzBias", fuzzBiasSlider);
    fuzzToneAttachment = std::make_unique<SliderAttachment> (processor.parameters, "fuzzTone", fuzzToneSlider);
    fuzzMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "fuzzMix", fuzzMixSlider);
    fuzzLevelAttachment = std::make_unique<SliderAttachment> (processor.parameters, "fuzzLevel", fuzzLevelSlider);
    setupLinear (saturationDriveSlider, saturationDriveLabel, "SAT DRIVE", " dB", 0.0, 30.0, 0.1);
    setupLinear (saturationWarmthSlider, saturationWarmthLabel, "SAT WARMTH", " %", 0.0, 100.0, 0.1);
    setupLinear (saturationMixSlider, saturationMixLabel, "SAT MIX", " %", 0.0, 100.0, 0.1);
    setupLinear (saturationLevelSlider, saturationLevelLabel, "SAT LEVEL", " dB", -24.0, 12.0, 0.1);
    saturationDriveAttachment = std::make_unique<SliderAttachment> (processor.parameters, "saturationDrive", saturationDriveSlider);
    saturationWarmthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "saturationWarmth", saturationWarmthSlider);
    saturationMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "saturationMix", saturationMixSlider);
    saturationLevelAttachment = std::make_unique<SliderAttachment> (processor.parameters, "saturationLevel", saturationLevelSlider);
    setupLinear (exciterCutoffSlider, exciterCutoffLabel, "EXCITER CROSSOVER", " Hz", 1000.0, 12000.0, 1.0);
    setupLinear (exciterDriveSlider, exciterDriveLabel, "EXCITER DRIVE", " dB", 0.0, 24.0, 0.1);
    setupLinear (exciterWarmthSlider, exciterWarmthLabel, "EXCITER WARMTH", " %", 0.0, 100.0, 0.1);
    setupLinear (exciterMixSlider, exciterMixLabel, "EXCITER MIX", " %", 0.0, 100.0, 0.1);
    setupLinear (exciterLevelSlider, exciterLevelLabel, "EXCITER LEVEL", " dB", -12.0, 12.0, 0.1);
    exciterCutoffAttachment = std::make_unique<SliderAttachment> (processor.parameters, "exciterCutoff", exciterCutoffSlider);
    exciterDriveAttachment = std::make_unique<SliderAttachment> (processor.parameters, "exciterDrive", exciterDriveSlider);
    exciterWarmthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "exciterWarmth", exciterWarmthSlider);
    exciterMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "exciterMix", exciterMixSlider);
    exciterLevelAttachment = std::make_unique<SliderAttachment> (processor.parameters, "exciterLevel", exciterLevelSlider);
    setupLinear (chorusRateSlider, chorusRateLabel, "CHORUS RATE", " Hz", 0.1, 8.0, 0.01);
    setupLinear (chorusDepthSlider, chorusDepthLabel, "CHORUS DEPTH", " %", 0.0, 100.0, 0.1);
    setupLinear (chorusDelaySlider, chorusDelayLabel, "CHORUS DELAY", " ms", 5.0, 25.0, 0.1);
    setupLinear (chorusMixSlider, chorusMixLabel, "CHORUS MIX", " %", 0.0, 100.0, 0.1);
    setupLinear (chorusWidthSlider, chorusWidthLabel, "CHORUS WIDTH", " %", 0.0, 100.0, 0.1);
    chorusRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "chorusRate", chorusRateSlider);
    chorusDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "chorusDepth", chorusDepthSlider);
    chorusDelayAttachment = std::make_unique<SliderAttachment> (processor.parameters, "chorusDelay", chorusDelaySlider);
    chorusMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "chorusMix", chorusMixSlider);
    chorusWidthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "chorusWidth", chorusWidthSlider);
    setupLinear (flangerRateSlider, flangerRateLabel, "FLANGER RATE", " Hz", 0.05, 5.0, 0.01);
    setupLinear (flangerDepthSlider, flangerDepthLabel, "FLANGER DEPTH", " ms", 0.0, 5.0, 0.01);
    setupLinear (flangerManualSlider, flangerManualLabel, "FLANGER MANUAL", " ms", 0.2, 10.0, 0.01);
    setupLinear (flangerFeedbackSlider, flangerFeedbackLabel, "FLANGER FEEDBACK", " %", -95.0, 95.0, 0.1);
    setupLinear (flangerMixSlider, flangerMixLabel, "FLANGER MIX", " %", 0.0, 100.0, 0.1);
    flangerRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "flangerRate", flangerRateSlider);
    flangerDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "flangerDepth", flangerDepthSlider);
    flangerManualAttachment = std::make_unique<SliderAttachment> (processor.parameters, "flangerManual", flangerManualSlider);
    flangerFeedbackAttachment = std::make_unique<SliderAttachment> (processor.parameters, "flangerFeedback", flangerFeedbackSlider);
    flangerMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "flangerMix", flangerMixSlider);
    setupLinear (phaserRateSlider, phaserRateLabel, "PHASER RATE", " Hz", 0.05, 5.0, 0.01);
    setupLinear (phaserDepthSlider, phaserDepthLabel, "PHASER DEPTH", " %", 0.0, 100.0, 0.1);
    setupLinear (phaserCentreSlider, phaserCentreLabel, "PHASER CENTRE", " Hz", 150.0, 2500.0, 1.0);
    setupLinear (phaserFeedbackSlider, phaserFeedbackLabel, "PHASER FEEDBACK", " %", -90.0, 90.0, 0.1);
    setupLinear (phaserMixSlider, phaserMixLabel, "PHASER MIX", " %", 0.0, 100.0, 0.1);
    phaserRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "phaserRate", phaserRateSlider);
    phaserDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "phaserDepth", phaserDepthSlider);
    phaserCentreAttachment = std::make_unique<SliderAttachment> (processor.parameters, "phaserCentre", phaserCentreSlider);
    phaserFeedbackAttachment = std::make_unique<SliderAttachment> (processor.parameters, "phaserFeedback", phaserFeedbackSlider);
    phaserMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "phaserMix", phaserMixSlider);
    setupLinear (tremoloRateSlider, tremoloRateLabel, "TREMOLO RATE", " Hz", 0.1, 15.0, 0.01);
    setupLinear (tremoloDepthSlider, tremoloDepthLabel, "TREMOLO DEPTH", " %", 0.0, 100.0, 0.1);
    setupLinear (tremoloShapeSlider, tremoloShapeLabel, "TREMOLO SHAPE (0 SINE / 1 TRI / 2 SQUARE)", "", 0.0, 2.0, 1.0);
    setupLinear (tremoloStereoSlider, tremoloStereoLabel, "TREMOLO STEREO", " %", 0.0, 100.0, 0.1);
    setupLinear (tremoloMixSlider, tremoloMixLabel, "TREMOLO MIX", " %", 0.0, 100.0, 0.1);
    tremoloRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tremoloRate", tremoloRateSlider);
    tremoloDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tremoloDepth", tremoloDepthSlider);
    tremoloShapeAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tremoloShape", tremoloShapeSlider);
    tremoloStereoAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tremoloStereo", tremoloStereoSlider);
    tremoloMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tremoloMix", tremoloMixSlider);
    setupLinear (vibratoRateSlider, vibratoRateLabel, "VIBRATO RATE", " Hz", 0.1, 12.0, 0.01);
    setupLinear (vibratoDepthSlider, vibratoDepthLabel, "VIBRATO DEPTH", " ms", 0.0, 5.0, 0.01);
    setupLinear (vibratoStereoSlider, vibratoStereoLabel, "VIBRATO STEREO", " %", 0.0, 100.0, 0.1);
    setupLinear (vibratoMixSlider, vibratoMixLabel, "VIBRATO MIX", " %", 0.0, 100.0, 0.1);
    vibratoRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "vibratoRate", vibratoRateSlider);
    vibratoDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "vibratoDepth", vibratoDepthSlider);
    vibratoStereoAttachment = std::make_unique<SliderAttachment> (processor.parameters, "vibratoStereo", vibratoStereoSlider);
    vibratoMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "vibratoMix", vibratoMixSlider);
    setupLinear (tapeWowRateSlider, tapeWowRateLabel, "TAPE WOW RATE", " Hz", 0.1, 2.0, 0.01);
    setupLinear (tapeWowDepthSlider, tapeWowDepthLabel, "TAPE WOW DEPTH", " ms", 0.0, 3.0, 0.01);
    setupLinear (tapeFlutterRateSlider, tapeFlutterRateLabel, "TAPE FLUTTER RATE", " Hz", 3.0, 12.0, 0.01);
    setupLinear (tapeFlutterDepthSlider, tapeFlutterDepthLabel, "TAPE FLUTTER DEPTH", " ms", 0.0, 1.0, 0.01);
    setupLinear (tapeWowStereoSlider, tapeWowStereoLabel, "TAPE STEREO", " %", 0.0, 100.0, 0.1);
    setupLinear (tapeWowMixSlider, tapeWowMixLabel, "TAPE MIX", " %", 0.0, 100.0, 0.1);
    tapeWowAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "tapeWowEnabled", tapeWowButton);
    tapeWowRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tapeWowRate", tapeWowRateSlider);
    tapeWowDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tapeWowDepth", tapeWowDepthSlider);
    tapeFlutterRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tapeFlutterRate", tapeFlutterRateSlider);
    tapeFlutterDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tapeFlutterDepth", tapeFlutterDepthSlider);
    tapeWowStereoAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tapeWowStereo", tapeWowStereoSlider);
    tapeWowMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tapeWowMix", tapeWowMixSlider);
    setupLinear (multibandLowSlider, multibandLowLabel, "LOW CROSSOVER", " Hz", 60.0, 500.0, 0.1);
    setupLinear (multibandHighSlider, multibandHighLabel, "HIGH CROSSOVER", " Hz", 500.0, 12000.0, 1.0);
    setupLinear (multibandThresholdSlider, multibandThresholdLabel, "THRESHOLD", " dB", -60.0, 0.0, 0.1);
    setupLinear (multibandRatioSlider, multibandRatioLabel, "RATIO", ":1", 1.0, 20.0, 0.1);
    setupLinear (multibandAttackSlider, multibandAttackLabel, "ATTACK", " ms", 0.1, 100.0, 0.1);
    setupLinear (multibandReleaseSlider, multibandReleaseLabel, "RELEASE", " ms", 10.0, 1000.0, 1.0);
    setupLinear (multibandMixSlider, multibandMixLabel, "MIX", " %", 0.0, 100.0, 0.1);
    multibandAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "multibandEnabled", multibandButton);
    multibandLowAttachment = std::make_unique<SliderAttachment> (processor.parameters, "multibandLowCrossover", multibandLowSlider);
    multibandHighAttachment = std::make_unique<SliderAttachment> (processor.parameters, "multibandHighCrossover", multibandHighSlider);
    multibandThresholdAttachment = std::make_unique<SliderAttachment> (processor.parameters, "multibandThreshold", multibandThresholdSlider);
    multibandRatioAttachment = std::make_unique<SliderAttachment> (processor.parameters, "multibandRatio", multibandRatioSlider);
    multibandAttackAttachment = std::make_unique<SliderAttachment> (processor.parameters, "multibandAttack", multibandAttackSlider);
    multibandReleaseAttachment = std::make_unique<SliderAttachment> (processor.parameters, "multibandRelease", multibandReleaseSlider);
    multibandMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "multibandMix", multibandMixSlider);
    setupLinear (rotaryLowRateSlider, rotaryLowRateLabel, "LOW ROTOR", " Hz", 0.5, 8.0, 0.01);
    setupLinear (rotaryHighRateSlider, rotaryHighRateLabel, "HIGH HORN", " Hz", 1.0, 12.0, 0.01);
    setupLinear (rotaryDepthSlider, rotaryDepthLabel, "DEPTH", " %", 0.0, 100.0, 0.1);
    setupLinear (rotaryMixSlider, rotaryMixLabel, "MIX", " %", 0.0, 100.0, 0.1);
    rotaryAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "rotaryEnabled", rotaryButton);
    rotaryLowRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "rotaryLowRate", rotaryLowRateSlider);
    rotaryHighRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "rotaryHighRate", rotaryHighRateSlider);
    rotaryDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "rotaryDepth", rotaryDepthSlider);
    rotaryMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "rotaryMix", rotaryMixSlider);
    addAndMakeVisible (rotaryButton);
    addAndMakeVisible (rotaryLowRateSlider); addAndMakeVisible (rotaryLowRateLabel);
    addAndMakeVisible (rotaryHighRateSlider); addAndMakeVisible (rotaryHighRateLabel);
    addAndMakeVisible (rotaryDepthSlider); addAndMakeVisible (rotaryDepthLabel);
    addAndMakeVisible (rotaryMixSlider); addAndMakeVisible (rotaryMixLabel);
    addAndMakeVisible (multibandButton);
    addAndMakeVisible (tapeWowButton);
    addAndMakeVisible (tapeWowRateSlider); addAndMakeVisible (tapeWowRateLabel);
    addAndMakeVisible (tapeWowDepthSlider); addAndMakeVisible (tapeWowDepthLabel);
    addAndMakeVisible (tapeFlutterRateSlider); addAndMakeVisible (tapeFlutterRateLabel);
    addAndMakeVisible (tapeFlutterDepthSlider); addAndMakeVisible (tapeFlutterDepthLabel);
    addAndMakeVisible (tapeWowStereoSlider); addAndMakeVisible (tapeWowStereoLabel);
    addAndMakeVisible (tapeWowMixSlider); addAndMakeVisible (tapeWowMixLabel);
    setupLinear (delayTimeSlider, delayTimeLabel, "DELAY TIME", " ms", 1.0, 2000.0, 0.1);
    setupLinear (delayFeedbackSlider, delayFeedbackLabel, "DELAY FEEDBACK", " %", 0.0, 95.0, 0.1);
    setupLinear (delayToneSlider, delayToneLabel, "DELAY TONE", " Hz", 500.0, 16000.0, 1.0);
    setupLinear (delayMixSlider, delayMixLabel, "DELAY MIX", " %", 0.0, 100.0, 0.1);
    delayTimeAttachment = std::make_unique<SliderAttachment> (processor.parameters, "delayTime", delayTimeSlider);
    delayFeedbackAttachment = std::make_unique<SliderAttachment> (processor.parameters, "delayFeedback", delayFeedbackSlider);
    delayToneAttachment = std::make_unique<SliderAttachment> (processor.parameters, "delayTone", delayToneSlider);
    delayMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "delayMix", delayMixSlider);
    setupLinear (reverbDecaySlider, reverbDecayLabel, "REVERB DECAY", " s", 0.2, 12.0, 0.01);
    setupLinear (reverbDampingSlider, reverbDampingLabel, "REVERB DAMPING", " %", 0.0, 100.0, 0.1);
    setupLinear (reverbWidthSlider, reverbWidthLabel, "REVERB WIDTH", " %", 0.0, 100.0, 0.1);
    setupLinear (reverbMixSlider, reverbMixLabel, "REVERB MIX", " %", 0.0, 100.0, 0.1);
    setupLinear (plateDecaySlider, plateDecayLabel, "PLATE DECAY", " s", 0.3, 8.0, 0.01);
    setupLinear (plateDampingSlider, plateDampingLabel, "PLATE DAMPING", " %", 0.0, 98.0, 0.1);
    setupLinear (plateWidthSlider, plateWidthLabel, "PLATE WIDTH", " %", 0.0, 150.0, 0.1);
    setupLinear (plateMixSlider, plateMixLabel, "PLATE MIX", " %", 0.0, 100.0, 0.1);
    setupLinear (hallDecaySlider, hallDecayLabel, "HALL DECAY", " s", 0.5, 15.0, 0.01);
    setupLinear (hallDampingSlider, hallDampingLabel, "HALL DAMPING", " %", 0.0, 98.0, 0.1);
    setupLinear (hallWidthSlider, hallWidthLabel, "HALL WIDTH", " %", 0.0, 150.0, 0.1);
    setupLinear (hallMixSlider, hallMixLabel, "HALL MIX", " %", 0.0, 100.0, 0.1);
    plateDecayAttachment = std::make_unique<SliderAttachment> (processor.parameters, "plateDecay", plateDecaySlider);
    plateDampingAttachment = std::make_unique<SliderAttachment> (processor.parameters, "plateDamping", plateDampingSlider);
    plateWidthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "plateWidth", plateWidthSlider);
    plateMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "plateMix", plateMixSlider);
    hallDecayAttachment = std::make_unique<SliderAttachment> (processor.parameters, "hallDecay", hallDecaySlider);
    hallDampingAttachment = std::make_unique<SliderAttachment> (processor.parameters, "hallDamping", hallDampingSlider);
    hallWidthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "hallWidth", hallWidthSlider);
    hallMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "hallMix", hallMixSlider);
    reverbDecayAttachment = std::make_unique<SliderAttachment> (processor.parameters, "reverbDecay", reverbDecaySlider);
    reverbDampingAttachment = std::make_unique<SliderAttachment> (processor.parameters, "reverbDamping", reverbDampingSlider);
    reverbWidthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "reverbWidth", reverbWidthSlider);
    reverbMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "reverbMix", reverbMixSlider);
    setupLinear (eqLowSlider, eqLowLabel, "EQ LOW 120 Hz", " dB", -18.0, 18.0, 0.1);
    setupLinear (eqMidSlider, eqMidLabel, "EQ MID 1 kHz", " dB", -18.0, 18.0, 0.1);
    setupLinear (eqHighSlider, eqHighLabel, "EQ HIGH GAIN", " dB", -18.0, 18.0, 0.1);
    eqLowAttachment = std::make_unique<SliderAttachment> (processor.parameters, "eqLowGain", eqLowSlider);
    eqMidAttachment = std::make_unique<SliderAttachment> (processor.parameters, "eqMidGain", eqMidSlider);
    eqHighAttachment = std::make_unique<SliderAttachment> (processor.parameters, "eqHighGain", eqHighSlider);
    setupLinear (eqLowFrequencySlider, eqLowFrequencyLabel, "LOW FREQUENCY", " Hz", 30.0, 500.0, 0.1);
    setupLinear (eqMidFrequencySlider, eqMidFrequencyLabel, "MID FREQUENCY", " Hz", 100.0, 10000.0, 1.0);
    setupLinear (eqHighFrequencySlider, eqHighFrequencyLabel, "HIGH FREQUENCY", " Hz", 1000.0, 18000.0, 1.0);
    setupLinear (eqLowQSlider, eqLowQLabel, "LOW Q / WIDTH", "", 0.2, 4.0, 0.01);
    setupLinear (eqMidQSlider, eqMidQLabel, "MID Q / WIDTH", "", 0.2, 4.0, 0.01);
    setupLinear (eqHighQSlider, eqHighQLabel, "HIGH Q / WIDTH", "", 0.2, 4.0, 0.01);
    eqLowFrequencyAttachment = std::make_unique<SliderAttachment> (processor.parameters, "eqLowFrequency", eqLowFrequencySlider);
    eqMidFrequencyAttachment = std::make_unique<SliderAttachment> (processor.parameters, "eqMidFrequency", eqMidFrequencySlider);
    eqHighFrequencyAttachment = std::make_unique<SliderAttachment> (processor.parameters, "eqHighFrequency", eqHighFrequencySlider);
    eqLowQAttachment = std::make_unique<SliderAttachment> (processor.parameters, "eqLowQ", eqLowQSlider);
    eqMidQAttachment = std::make_unique<SliderAttachment> (processor.parameters, "eqMidQ", eqMidQSlider);
    eqHighQAttachment = std::make_unique<SliderAttachment> (processor.parameters, "eqHighQ", eqHighQSlider);
    setupLinear (highpassCutoffSlider, highpassCutoffLabel, "HIGH-PASS CUTOFF", " Hz", 20.0, 1000.0, 0.1);
    highpassCutoffAttachment = std::make_unique<SliderAttachment> (processor.parameters, "highpassCutoff", highpassCutoffSlider);
    setupLinear (lowpassCutoffSlider, lowpassCutoffLabel, "LOW-PASS CUTOFF", " Hz", 200.0, 20000.0, 1.0);
    setupLinear (steepHighpassCutoffSlider, steepHighpassCutoffLabel, "12 dB/OCT HP CUTOFF", " Hz", 20.0, 1000.0, 0.1);
    setupLinear (steepLowpassCutoffSlider, steepLowpassCutoffLabel, "12 dB/OCT LP CUTOFF", " Hz", 200.0, 20000.0, 1.0);
    steepHighpassCutoffAttachment = std::make_unique<SliderAttachment> (processor.parameters, "steepHighpassCutoff", steepHighpassCutoffSlider);
    steepLowpassCutoffAttachment = std::make_unique<SliderAttachment> (processor.parameters, "steepLowpassCutoff", steepLowpassCutoffSlider);
    lowpassCutoffAttachment = std::make_unique<SliderAttachment> (processor.parameters, "lowpassCutoff", lowpassCutoffSlider);
    setupLinear (notchFrequencySlider, notchFrequencyLabel, "NOTCH FREQUENCY", " Hz", 20.0, 18000.0, 0.1);
    setupLinear (notchQSlider, notchQLabel, "NOTCH WIDTH (Q)", "", 0.5, 20.0, 0.01);
    notchFrequencyAttachment = std::make_unique<SliderAttachment> (processor.parameters, "notchFrequency", notchFrequencySlider);
    notchQAttachment = std::make_unique<SliderAttachment> (processor.parameters, "notchQ", notchQSlider);
    setupLinear (tiltAmountSlider, tiltAmountLabel, "TILT AMOUNT (DARK / BRIGHT)", " dB", -12.0, 12.0, 0.1);
    setupLinear (stereoWidthSlider, stereoWidthLabel, "STEREO WIDTH (0 MONO / 100 NORMAL / 200 WIDE)", " %", 0.0, 200.0, 0.1);
    stereoWidthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "stereoWidth", stereoWidthSlider);
    setupLinear (bassMonoCutoffSlider, bassMonoCutoffLabel, "BASS MONO CROSSOVER", " Hz", 60.0, 300.0, 0.1);
    setupLinear (bassMonoAmountSlider, bassMonoAmountLabel, "BASS MONO AMOUNT", " %", 0.0, 100.0, 0.1);
    bassMonoCutoffAttachment = std::make_unique<SliderAttachment> (processor.parameters, "bassMonoCutoff", bassMonoCutoffSlider);
    bassMonoAmountAttachment = std::make_unique<SliderAttachment> (processor.parameters, "bassMonoAmount", bassMonoAmountSlider);
    setupLinear (transientAttackSlider, transientAttackLabel, "TRANSIENT ATTACK", " %", -100.0, 100.0, 0.1);
    setupLinear (transientSustainSlider, transientSustainLabel, "TRANSIENT SUSTAIN", " %", -100.0, 100.0, 0.1);
    transientAttackAttachment = std::make_unique<SliderAttachment> (processor.parameters, "transientAttack", transientAttackSlider);
    transientSustainAttachment = std::make_unique<SliderAttachment> (processor.parameters, "transientSustain", transientSustainSlider);
    setupLinear (autoFilterCutoffSlider, autoFilterCutoffLabel, "AUTO FILTER CUTOFF", " Hz", 80.0, 12000.0, 1.0);
    setupLinear (autoFilterRateSlider, autoFilterRateLabel, "AUTO FILTER RATE", " Hz", 0.05, 8.0, 0.01);
    setupLinear (autoFilterDepthSlider, autoFilterDepthLabel, "AUTO FILTER LFO DEPTH", " %", 0.0, 100.0, 0.1);
    setupLinear (autoFilterEnvelopeSlider, autoFilterEnvelopeLabel, "AUTO FILTER ENVELOPE", " %", -100.0, 100.0, 0.1);
    setupLinear (autoFilterMixSlider, autoFilterMixLabel, "AUTO FILTER MIX", " %", 0.0, 100.0, 0.1);
    autoFilterCutoffAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoFilterCutoff", autoFilterCutoffSlider);
    autoFilterRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoFilterRate", autoFilterRateSlider);
    autoFilterDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoFilterDepth", autoFilterDepthSlider);
    autoFilterEnvelopeAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoFilterEnvelope", autoFilterEnvelopeSlider);
    autoFilterMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoFilterMix", autoFilterMixSlider);
    setupLinear (bitcrusherBitsSlider, bitcrusherBitsLabel, "BIT DEPTH", " bit", 4.0, 16.0, 1.0);
    setupLinear (bitcrusherRateSlider, bitcrusherRateLabel, "DOWNSAMPLE", " x", 1.0, 32.0, 1.0);
    setupLinear (bitcrusherMixSlider, bitcrusherMixLabel, "BITCRUSHER MIX", " %", 0.0, 100.0, 0.1);
    setupLinear (ringModRateSlider, ringModRateLabel, "RING MOD FREQUENCY", " Hz", 20.0, 2000.0, 0.1);
    setupLinear (ringModStereoSlider, ringModStereoLabel, "RING MOD STEREO PHASE", " %", 0.0, 100.0, 0.1);
    setupLinear (ringModMixSlider, ringModMixLabel, "RING MOD MIX", " %", 0.0, 100.0, 0.1);
    bitcrusherBitsAttachment = std::make_unique<SliderAttachment> (processor.parameters, "bitcrusherBits", bitcrusherBitsSlider);
    bitcrusherRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "bitcrusherRate", bitcrusherRateSlider);
    bitcrusherMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "bitcrusherMix", bitcrusherMixSlider);
    ringModRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "ringModRate", ringModRateSlider);
    ringModStereoAttachment = std::make_unique<SliderAttachment> (processor.parameters, "ringModStereo", ringModStereoSlider);
    ringModMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "ringModMix", ringModMixSlider);
    setupLinear (deEsserFrequencySlider, deEsserFrequencyLabel, "DE-ESSER FREQUENCY", " Hz", 3500.0, 12000.0, 1.0);
    setupLinear (deEsserThresholdSlider, deEsserThresholdLabel, "DE-ESSER THRESHOLD", " dB", -60.0, 0.0, 0.1);
    setupLinear (deEsserAmountSlider, deEsserAmountLabel, "DE-ESSER MAX REDUCTION", " dB", 0.0, 18.0, 0.1);
    deEsserFrequencyAttachment = std::make_unique<SliderAttachment> (processor.parameters, "deEsserFrequency", deEsserFrequencySlider);
    deEsserThresholdAttachment = std::make_unique<SliderAttachment> (processor.parameters, "deEsserThreshold", deEsserThresholdSlider);
    deEsserAmountAttachment = std::make_unique<SliderAttachment> (processor.parameters, "deEsserAmount", deEsserAmountSlider);
    deEsserAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "deEsserEnabled", deEsserButton);
    setupLinear (autoWahBaseSlider, autoWahBaseLabel, "AUTO-WAH BASE", " Hz", 200.0, 2000.0, 1.0);
    setupLinear (autoWahRangeSlider, autoWahRangeLabel, "AUTO-WAH RANGE", " oct", 0.5, 4.0, 0.01);
    setupLinear (autoWahSensitivitySlider, autoWahSensitivityLabel, "AUTO-WAH SENSITIVITY", " %", 0.0, 100.0, 0.1);
    setupLinear (autoWahResonanceSlider, autoWahResonanceLabel, "AUTO-WAH RESONANCE", "", 0.5, 8.0, 0.01);
    setupLinear (autoWahMixSlider, autoWahMixLabel, "AUTO-WAH MIX", " %", 0.0, 100.0, 0.1);
    autoWahBaseAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoWahBase", autoWahBaseSlider);
    autoWahRangeAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoWahRange", autoWahRangeSlider);
    autoWahSensitivityAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoWahSensitivity", autoWahSensitivitySlider);
    autoWahResonanceAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoWahResonance", autoWahResonanceSlider);
    autoWahMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoWahMix", autoWahMixSlider);
    setupLinear (autoPanRateSlider, autoPanRateLabel, "AUTO-PAN RATE", " Hz", 0.05, 10.0, 0.01);
    setupLinear (autoPanDepthSlider, autoPanDepthLabel, "AUTO-PAN DEPTH", " %", 0.0, 100.0, 0.1);
    setupLinear (autoPanPhaseSlider, autoPanPhaseLabel, "AUTO-PAN STEREO PHASE", " deg", 0.0, 180.0, 0.1);
    setupLinear (autoPanMixSlider, autoPanMixLabel, "AUTO-PAN MIX", " %", 0.0, 100.0, 0.1);
    autoPanRateAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoPanRate", autoPanRateSlider);
    autoPanDepthAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoPanDepth", autoPanDepthSlider);
    autoPanPhaseAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoPanPhase", autoPanPhaseSlider);
    autoPanMixAttachment = std::make_unique<SliderAttachment> (processor.parameters, "autoPanMix", autoPanMixSlider);
    autoPanAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "autoPanEnabled", autoPanButton);
    autoWahAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "autoWahEnabled", autoWahButton);
    bitcrusherAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "bitcrusherEnabled", bitcrusherButton);
    ringModAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "ringModEnabled", ringModButton);
    tiltAmountAttachment = std::make_unique<SliderAttachment> (processor.parameters, "tiltAmount", tiltAmountSlider);
    setupLinear (lowShelfFrequencySlider, lowShelfFrequencyLabel, "LOW SHELF FREQUENCY", " Hz", 30.0, 1000.0, 0.1);
    setupLinear (lowShelfGainSlider, lowShelfGainLabel, "LOW SHELF GAIN", " dB", -18.0, 18.0, 0.1);
    setupLinear (lowShelfSlopeSlider, lowShelfSlopeLabel, "LOW SHELF SLOPE", "", 0.1, 1.0, 0.01);
    setupLinear (highShelfFrequencySlider, highShelfFrequencyLabel, "HIGH SHELF FREQUENCY", " Hz", 1000.0, 18000.0, 1.0);
    setupLinear (highShelfGainSlider, highShelfGainLabel, "HIGH SHELF GAIN", " dB", -18.0, 18.0, 0.1);
    setupLinear (highShelfSlopeSlider, highShelfSlopeLabel, "HIGH SHELF SLOPE", "", 0.1, 1.0, 0.01);
    lowShelfFrequencyAttachment = std::make_unique<SliderAttachment> (processor.parameters, "lowShelfFrequency", lowShelfFrequencySlider);
    lowShelfGainAttachment = std::make_unique<SliderAttachment> (processor.parameters, "lowShelfGain", lowShelfGainSlider);
    lowShelfSlopeAttachment = std::make_unique<SliderAttachment> (processor.parameters, "lowShelfSlope", lowShelfSlopeSlider);
    highShelfFrequencyAttachment = std::make_unique<SliderAttachment> (processor.parameters, "highShelfFrequency", highShelfFrequencySlider);
    highShelfGainAttachment = std::make_unique<SliderAttachment> (processor.parameters, "highShelfGain", highShelfGainSlider);
    highShelfSlopeAttachment = std::make_unique<SliderAttachment> (processor.parameters, "highShelfSlope", highShelfSlopeSlider);

    auto setupButton = [this] (juce::ToggleButton& button, const juce::String& text)
    {
        button.setButtonText (text);
        button.setClickingTogglesState (true);
        button.setColour (juce::ToggleButton::textColourId, juce::Colours::white);
        button.setColour (juce::ToggleButton::tickColourId, juce::Colour (0xffd49b48));
        addAndMakeVisible (button);
    };
    setupButton (polarityButton, "POLARITY INVERT");
    setupButton (gateButton, "GATE ENABLE");
    setupButton (expanderButton, "EXPANDER ENABLE");
    setupButton (compButton, "COMPRESSOR ENABLE");
    setupButton (limiterButton, "LIMITER ENABLE");
    setupButton (overdriveButton, "OVERDRIVE ENABLE");
    setupButton (distortionButton, "DISTORTION ENABLE");
    setupButton (fuzzButton, "FUZZ ENABLE");
    setupButton (saturationButton, "SATURATION ENABLE");
    setupButton (exciterButton, "HARMONIC EXCITER ENABLE");
    exciterAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "exciterEnabled", exciterButton);
    setupButton (chorusButton, "CHORUS ENABLE");
    setupButton (flangerButton, "FLANGER ENABLE");
    setupButton (phaserButton, "PHASER ENABLE");
    setupButton (tremoloButton, "TREMOLO ENABLE");
    setupButton (vibratoButton, "VIBRATO ENABLE");
    setupButton (delayButton, "DELAY ENABLE");
    setupButton (pingPongButton, "PING-PONG");
    setupButton (reverbButton, "REVERB ENABLE");
    setupButton (plateButton, "PLATE REVERB ENABLE");
    setupButton (hallButton, "HALL REVERB ENABLE");
    setupButton (eqButton, "PARAMETRIC EQ ENABLE");
    setupButton (shelfEqButton, "LOW/HIGH SHELF EQ ENABLE");
    setupButton (highpassButton, "HIGH-PASS ENABLE");
    setupButton (lowpassButton, "LOW-PASS ENABLE");
    setupButton (steepHighpassButton, "12 dB/OCT HIGH-PASS ENABLE");
    setupButton (steepLowpassButton, "12 dB/OCT LOW-PASS ENABLE");
    setupButton (notchButton, "NOTCH FILTER ENABLE");
    setupButton (tiltButton, "TILT EQ ENABLE");
    setupButton (stereoWidenerButton, "STEREO WIDENER ENABLE");
    setupButton (bassMonoButton, "BASS MONO ENABLE");
    setupButton (transientShaperButton, "TRANSIENT SHAPER ENABLE");
    setupButton (autoFilterButton, "AUTO FILTER ENABLE");
    setupButton (bitcrusherButton, "BITCRUSHER ENABLE");
    setupButton (ringModButton, "RING MODULATOR ENABLE");
    setupButton (deEsserButton, "DE-ESSER ENABLE");
    setupButton (autoWahButton, "AUTO-WAH ENABLE");
    setupButton (autoPanButton, "AUTO-PAN ENABLE");
    polarityAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "polarityInvert", polarityButton);
    gateAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "gateEnabled", gateButton);
    expanderAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "expanderEnabled", expanderButton);
    compAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "compressorEnabled", compButton);
    limiterAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "limiterEnabled", limiterButton);
    overdriveAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "overdriveEnabled", overdriveButton);
    distortionAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "distortionEnabled", distortionButton);
    fuzzAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "fuzzEnabled", fuzzButton);
    saturationAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "saturationEnabled", saturationButton);
    chorusAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "chorusEnabled", chorusButton);
    flangerAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "flangerEnabled", flangerButton);
    phaserAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "phaserEnabled", phaserButton);
    tremoloAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "tremoloEnabled", tremoloButton);
    vibratoAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "vibratoEnabled", vibratoButton);
    delayAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "delayEnabled", delayButton);
    pingPongAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "delayPingPong", pingPongButton);
    reverbAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "reverbEnabled", reverbButton);
    plateAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "plateEnabled", plateButton);
    hallAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "hallEnabled", hallButton);
    eqAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "eqEnabled", eqButton);
    highpassAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "highpassEnabled", highpassButton);
    lowpassAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "lowpassEnabled", lowpassButton);
    steepHighpassAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "steepHighpassEnabled", steepHighpassButton);
    steepLowpassAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "steepLowpassEnabled", steepLowpassButton);
    shelfEqAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "shelfEqEnabled", shelfEqButton);
    notchAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "notchEnabled", notchButton);
    tiltAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "tiltEnabled", tiltButton);
    stereoWidenerAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "stereoWidenerEnabled", stereoWidenerButton);
    bassMonoAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "bassMonoEnabled", bassMonoButton);
    transientShaperAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "transientShaperEnabled", transientShaperButton);
    autoFilterAttachment = std::make_unique<ButtonAttachment> (processor.parameters, "autoFilterEnabled", autoFilterButton);
    compactScreen = std::make_unique<CompactPedalScreen> (processor.parameters);
    addAndMakeVisible (*compactScreen);
    uiModeButton.setClickingTogglesState (false);
    uiModeButton.onClick = [this]
    {
        compactMode = ! compactMode;
        if (auto* constrainer = getConstrainer())
            constrainer->setFixedAspectRatio (compactMode ? 760.0 / 1100.0 : 760.0 / 4900.0);
        setResizeLimits (660, compactMode ? 900 : 4256, 1520, compactMode ? 2200 : 9800);
        for (auto* child : getChildren())
            if (child != &uiModeButton && child != compactScreen.get())
                child->setVisible (! compactMode);
        compactScreen->setVisible (compactMode);
        uiModeButton.setButtonText (compactMode ? "LEGACY UI" : "COMPACT UI");
        setSize (getWidth(), juce::roundToInt (getWidth() * (compactMode ? 1100.0 : 4900.0) / 760.0));
        resized();
        repaint();
    };
    addAndMakeVisible (uiModeButton);
    compactMode = true;
    for (auto* child : getChildren())
        if (child != &uiModeButton && child != compactScreen.get())
            child->setVisible (false);
    compactScreen->setVisible (true);
    uiModeButton.setButtonText ("LEGACY UI");
    // setSize() can trigger resized() before compactScreen is constructed.
    // Run layout again now that every child component exists.
    resized();
}

void HuntericeGPEditor::paint (juce::Graphics& g)
{
    const auto scale = static_cast<float> (getWidth()) / 760.0f;
    g.fillAll (juce::Colour (0xff111315));
    auto panel = getLocalBounds().reduced (juce::roundToInt (18.0f * scale));
    g.setColour (juce::Colour (0xff25292d)); g.fillRoundedRectangle (panel.toFloat(), 14.0f * scale);
    g.setColour (juce::Colour (0xff9a7138)); g.drawRoundedRectangle (panel.toFloat(), 14.0f * scale, 1.5f * scale);
    g.setColour (juce::Colour (0xffd49b48));
    g.fillRoundedRectangle (juce::Rectangle<float> (static_cast<float> (panel.getX()), static_cast<float> (panel.getY()),
        static_cast<float> (panel.getWidth()), 5.0f * scale), 2.0f * scale);
    g.setColour (juce::Colour (0xff8e969d)); g.setFont (12.0f * scale);
    g.drawFittedText ("UNIVERSAL AUDIO MULTI-PROCESSOR  |  DYNAMICS + DRIVE + MODULATION + FILTERS + TIME",
        juce::roundToInt (30.0f * scale), getHeight() - juce::roundToInt (25.0f * scale),
        getWidth() - juce::roundToInt (60.0f * scale), juce::roundToInt (20.0f * scale), juce::Justification::centred, 1);
}
void HuntericeGPEditor::resized()
{
    const auto scale = static_cast<float> (getWidth()) / 760.0f;
    const auto s = [scale] (int v) { return juce::roundToInt (v * scale); };
    titleLabel.setFont (juce::Font (juce::FontOptions (s (25) * 1.0f, juce::Font::bold)));
    titleLabel.setBounds (s (34), s (18), s (692), s (54));
    constexpr int knobWidth = 160, gap = 30;
    const int startX = (760 - (knobWidth * 3 + gap * 2)) / 2;
    inputLabel.setBounds (s (startX), s (78), s (knobWidth), s (22));
    outputLabel.setBounds (s (startX + knobWidth + gap), s (78), s (knobWidth), s (22));
    balanceLabel.setBounds (s (startX + (knobWidth + gap) * 2), s (78), s (knobWidth), s (22));
    inputSlider.setBounds (s (startX), s (104), s (knobWidth), s (165));
    outputSlider.setBounds (s (startX + knobWidth + gap), s (104), s (knobWidth), s (165));
    balanceSlider.setBounds (s (startX + (knobWidth + gap) * 2), s (104), s (knobWidth), s (165));
    polarityButton.setBounds (s (18), s (274), s (140), s (30));
    gateButton.setBounds (s (166), s (274), s (130), s (30));
    expanderButton.setBounds (s (304), s (274), s (140), s (30));
    compButton.setBounds (s (452), s (274), s (140), s (30));
    limiterButton.setBounds (s (600), s (274), s (140), s (30));
    overdriveButton.setBounds (s (18), s (510), s (180), s (30));
    distortionButton.setBounds (s (18), s (648), s (180), s (30));
    fuzzButton.setBounds (s (18), s (744), s (180), s (30));
    saturationButton.setBounds (s (18), s (840), s (200), s (30));
    chorusButton.setBounds (s (18), s (936), s (180), s (30));
    flangerButton.setBounds (s (18), s (1050), s (180), s (30));
    phaserButton.setBounds (s (18), s (1150), s (180), s (30));
    tremoloButton.setBounds (s (18), s (1260), s (180), s (30));
    vibratoButton.setBounds (s (18), s (1360), s (180), s (30));
    delayButton.setBounds (s (18), s (1490), s (180), s (30));
    pingPongButton.setBounds (s (210), s (1490), s (180), s (30));
    reverbButton.setBounds (s (18), s (1590), s (180), s (30));
    eqButton.setBounds (s (18), s (1710), s (180), s (30));
    highpassButton.setBounds (s (18), s (1810), s (200), s (30));
    lowpassButton.setBounds (s (18), s (1900), s (200), s (30));

    gateLabel.setBounds (s (24), s (307), s (135), s (18));
    gateThresholdSlider.setBounds (s (160), s (304), s (575), s (30));
    limiterCeilingLabel.setBounds (s (24), s (337), s (135), s (18));
    limiterCeilingSlider.setBounds (s (160), s (334), s (260), s (30));
    limiterReleaseLabel.setBounds (s (430), s (337), s (135), s (18));
    limiterReleaseSlider.setBounds (s (565), s (334), s (170), s (30));

    juce::Slider* expanderSliders[] = { &expanderThresholdSlider, &expanderRatioSlider, &expanderRangeSlider, &expanderAttackSlider, &expanderReleaseSlider };
    juce::Label* expanderLabels[] = { &expanderThresholdLabel, &expanderRatioLabel, &expanderRangeLabel, &expanderAttackLabel, &expanderReleaseLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * 146;
        expanderLabels[i]->setBounds (s (x), s (374), s (138), s (17));
        expanderSliders[i]->setBounds (s (x), s (392), s (138), s (40));
    }
    juce::Slider* sliders[] = { &compThresholdSlider, &compRatioSlider, &compAttackSlider, &compReleaseSlider, &compMakeupSlider };
    juce::Label* labels[] = { &compThresholdLabel, &compRatioLabel, &compAttackLabel, &compReleaseLabel, &compMakeupLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * 146;
        labels[i]->setBounds (s (x), s (444), s (138), s (17));
        sliders[i]->setBounds (s (x), s (462), s (138), s (40));
    }
    juce::Slider* odSliders[] = { &overdriveDriveSlider, &overdriveToneSlider, &overdriveMixSlider, &overdriveLevelSlider };
    juce::Label* odLabels[] = { &overdriveDriveLabel, &overdriveToneLabel, &overdriveMixLabel, &overdriveLevelLabel };
    for (int i = 0; i < 4; ++i)
    {
        const int x = 210 + i * 136;
        odLabels[i]->setBounds (s (x), s (512), s (128), s (17));
        odSliders[i]->setBounds (s (x), s (530), s (128), s (40));
    }
    juce::Slider* distSliders[] = { &distortionDriveSlider, &distortionShapeSlider, &distortionToneSlider, &distortionMixSlider, &distortionLevelSlider };
    juce::Label* distLabels[] = { &distortionDriveLabel, &distortionShapeLabel, &distortionToneLabel, &distortionMixLabel, &distortionLevelLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * 146;
        distLabels[i]->setBounds (s (x), s (578), s (138), s (17));
        distSliders[i]->setBounds (s (x), s (596), s (138), s (40));
    }
    juce::Slider* fuzzSliders[] = { &fuzzDriveSlider, &fuzzBiasSlider, &fuzzToneSlider, &fuzzMixSlider, &fuzzLevelSlider };
    juce::Label* fuzzLabels[] = { &fuzzDriveLabel, &fuzzBiasLabel, &fuzzToneLabel, &fuzzMixLabel, &fuzzLevelLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * 146;
        fuzzLabels[i]->setBounds (s (x), s (674), s (138), s (17));
        fuzzSliders[i]->setBounds (s (x), s (692), s (138), s (40));
    }
    juce::Slider* satSliders[] = { &saturationDriveSlider, &saturationWarmthSlider, &saturationMixSlider, &saturationLevelSlider };
    juce::Label* satLabels[] = { &saturationDriveLabel, &saturationWarmthLabel, &saturationMixLabel, &saturationLevelLabel };
    for (int i = 0; i < 4; ++i)
    {
        const int x = 18 + i * 184;
        satLabels[i]->setBounds (s (x), s (866), s (174), s (17));
        satSliders[i]->setBounds (s (x), s (884), s (174), s (40));
    }
    juce::Slider* chorusSliders[] = { &chorusRateSlider, &chorusDepthSlider, &chorusDelaySlider, &chorusMixSlider, &chorusWidthSlider };
    juce::Label* chorusLabels[] = { &chorusRateLabel, &chorusDepthLabel, &chorusDelayLabel, &chorusMixLabel, &chorusWidthLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * 146;
        chorusLabels[i]->setBounds (s (x), s (970), s (138), s (17));
        chorusSliders[i]->setBounds (s (x), s (988), s (138), s (40));
    }
    juce::Slider* flangerSliders[] = { &flangerRateSlider, &flangerDepthSlider, &flangerManualSlider, &flangerFeedbackSlider, &flangerMixSlider };
    juce::Label* flangerLabels[] = { &flangerRateLabel, &flangerDepthLabel, &flangerManualLabel, &flangerFeedbackLabel, &flangerMixLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * 146;
        flangerLabels[i]->setBounds (s (x), s (1084), s (138), s (17));
        flangerSliders[i]->setBounds (s (x), s (1102), s (138), s (40));
    }
    juce::Slider* phaserSliders[] = { &phaserRateSlider, &phaserDepthSlider, &phaserCentreSlider, &phaserFeedbackSlider, &phaserMixSlider };
    juce::Label* phaserLabels[] = { &phaserRateLabel, &phaserDepthLabel, &phaserCentreLabel, &phaserFeedbackLabel, &phaserMixLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * 146;
        phaserLabels[i]->setBounds (s (x), s (1184), s (138), s (17));
        phaserSliders[i]->setBounds (s (x), s (1202), s (138), s (40));
    }
    juce::Slider* tremoloSliders[] = { &tremoloRateSlider, &tremoloDepthSlider, &tremoloShapeSlider, &tremoloStereoSlider, &tremoloMixSlider };
    juce::Label* tremoloLabels[] = { &tremoloRateLabel, &tremoloDepthLabel, &tremoloShapeLabel, &tremoloStereoLabel, &tremoloMixLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * 146;
        tremoloLabels[i]->setBounds (s (x), s (1294), s (138), s (17));
        tremoloSliders[i]->setBounds (s (x), s (1312), s (138), s (40));
    }
    juce::Slider* vibratoSliders[] = { &vibratoRateSlider, &vibratoDepthSlider, &vibratoStereoSlider, &vibratoMixSlider };
    juce::Label* vibratoLabels[] = { &vibratoRateLabel, &vibratoDepthLabel, &vibratoStereoLabel, &vibratoMixLabel };
    for (int i = 0; i < 4; ++i)
    {
        const int x = 90 + i * 146;
        vibratoLabels[i]->setBounds (s (x), s (1394), s (138), s (17));
        vibratoSliders[i]->setBounds (s (x), s (1412), s (138), s (40));
    }
    juce::Slider* delaySliders[] = { &delayTimeSlider, &delayFeedbackSlider, &delayToneSlider, &delayMixSlider };
    juce::Label* delayLabels[] = { &delayTimeLabel, &delayFeedbackLabel, &delayToneLabel, &delayMixLabel };
    for (int i = 0; i < 4; ++i)
    {
        const int x = 90 + i * 146;
        delayLabels[i]->setBounds (s (x), s (1530), s (138), s (17));
        delaySliders[i]->setBounds (s (x), s (1548), s (138), s (40));
    }
    juce::Slider* reverbSliders[] = { &reverbDecaySlider, &reverbDampingSlider, &reverbWidthSlider, &reverbMixSlider };
    juce::Label* reverbLabels[] = { &reverbDecayLabel, &reverbDampingLabel, &reverbWidthLabel, &reverbMixLabel };
    for (int i = 0; i < 4; ++i)
    {
        const int x = 90 + i * 146;
        reverbLabels[i]->setBounds (s (x), s (1630), s (138), s (17));
        reverbSliders[i]->setBounds (s (x), s (1648), s (138), s (40));
    }
    juce::Slider* eqSliders[] = { &eqLowSlider, &eqMidSlider, &eqHighSlider };
    juce::Label* eqLabels[] = { &eqLowLabel, &eqMidLabel, &eqHighLabel };
    juce::Slider* eqFrequencySliders[] = { &eqLowFrequencySlider, &eqMidFrequencySlider, &eqHighFrequencySlider };
    juce::Label* eqFrequencyLabels[] = { &eqLowFrequencyLabel, &eqMidFrequencyLabel, &eqHighFrequencyLabel };
    juce::Slider* eqQSliders[] = { &eqLowQSlider, &eqMidQSlider, &eqHighQSlider };
    juce::Label* eqQLabels[] = { &eqLowQLabel, &eqMidQLabel, &eqHighQLabel };
    for (int i = 0; i < 3; ++i)
    {
        const int x = 90 + i * 190;
        eqLabels[i]->setBounds (s (x), s (1750), s (180), s (17));
        eqSliders[i]->setBounds (s (x), s (1768), s (180), s (40));
        eqFrequencyLabels[i]->setBounds (s (x), s (1950), s (180), s (17));
        eqFrequencySliders[i]->setBounds (s (x), s (1968), s (180), s (40));
        eqQLabels[i]->setBounds (s (x), s (2030), s (180), s (17));
        eqQSliders[i]->setBounds (s (x), s (2048), s (180), s (40));
    }
    highpassCutoffLabel.setBounds (s (250), s (2140), s (250), s (17));
    highpassCutoffSlider.setBounds (s (250), s (2158), s (300), s (55));
    lowpassCutoffLabel.setBounds (s (250), s (2220), s (250), s (17));
    lowpassCutoffSlider.setBounds (s (250), s (2238), s (300), s (55));
    shelfEqButton.setBounds (s (250), s (2300), s (300), s (28));
    juce::Slider* shelfSliders[] = { &lowShelfFrequencySlider, &lowShelfGainSlider, &lowShelfSlopeSlider, &highShelfFrequencySlider, &highShelfGainSlider, &highShelfSlopeSlider };
    juce::Label* shelfLabels[] = { &lowShelfFrequencyLabel, &lowShelfGainLabel, &lowShelfSlopeLabel, &highShelfFrequencyLabel, &highShelfGainLabel, &highShelfSlopeLabel };
    for (int i = 0; i < 6; ++i)
    {
        const int x = 25 + i * 120;
        shelfLabels[i]->setBounds (s (x), s (2360), s (112), s (17));
        shelfSliders[i]->setBounds (s (x), s (2378), s (112), s (40));
    }
    notchButton.setBounds (s (250), s (2460), s (300), s (28));
    notchFrequencyLabel.setBounds (s (130), s (2510), s (230), s (17));
    notchFrequencySlider.setBounds (s (80), s (2528), s (280), s (55));
    notchQLabel.setBounds (s (400), s (2510), s (230), s (17));
    notchQSlider.setBounds (s (350), s (2528), s (280), s (55));
    tiltButton.setBounds (s (250), s (2635), s (300), s (28));
    tiltAmountLabel.setBounds (s (180), s (2680), s (400), s (17));
    tiltAmountSlider.setBounds (s (150), s (2698), s (460), s (55));
    stereoWidenerButton.setBounds (s (210), s (2780), s (380), s (28));
    stereoWidthLabel.setBounds (s (150), s (2825), s (460), s (17));
    stereoWidthSlider.setBounds (s (150), s (2843), s (460), s (55));
    transientShaperButton.setBounds (s (210), s (2935), s (380), s (28));
    transientAttackLabel.setBounds (s (70), s (2980), s (280), s (17));
    transientAttackSlider.setBounds (s (45), s (2998), s (300), s (55));
    transientSustainLabel.setBounds (s (410), s (2980), s (280), s (17));
    transientSustainSlider.setBounds (s (385), s (2998), s (300), s (55));
    autoFilterButton.setBounds (s (210), s (3065), s (380), s (28));
    juce::Slider* autoFilterSliders[] = { &autoFilterCutoffSlider, &autoFilterRateSlider, &autoFilterDepthSlider, &autoFilterEnvelopeSlider, &autoFilterMixSlider };
    juce::Label* autoFilterLabels[] = { &autoFilterCutoffLabel, &autoFilterRateLabel, &autoFilterDepthLabel, &autoFilterEnvelopeLabel, &autoFilterMixLabel };
    for (int i = 0; i < 5; ++i) { const int x = 18 + i * 146; autoFilterLabels[i]->setBounds (s (x), s (3110), s (138), s (17)); autoFilterSliders[i]->setBounds (s (x), s (3128), s (138), s (45)); }
    bitcrusherButton.setBounds (s (210), s (3210), s (380), s (28));
    juce::Slider* crushSliders[] = { &bitcrusherBitsSlider, &bitcrusherRateSlider, &bitcrusherMixSlider };
    juce::Label* crushLabels[] = { &bitcrusherBitsLabel, &bitcrusherRateLabel, &bitcrusherMixLabel };
    for (int i = 0; i < 3; ++i) { const int x = 45 + i * 230; crushLabels[i]->setBounds (s (x), s (3250), s (210), s (17)); crushSliders[i]->setBounds (s (x), s (3268), s (210), s (45)); }
    ringModButton.setBounds (s (210), s (3350), s (380), s (28));
    juce::Slider* ringSliders[] = { &ringModRateSlider, &ringModStereoSlider, &ringModMixSlider };
    juce::Label* ringLabels[] = { &ringModRateLabel, &ringModStereoLabel, &ringModMixLabel };
    for (int i = 0; i < 3; ++i) { const int x = 45 + i * 230; ringLabels[i]->setBounds (s (x), s (3390), s (210), s (17)); ringSliders[i]->setBounds (s (x), s (3408), s (210), s (45)); }
    deEsserButton.setBounds (s (210), s (3500), s (380), s (28));
    juce::Slider* deSliders[] = { &deEsserFrequencySlider, &deEsserThresholdSlider, &deEsserAmountSlider };
    juce::Label* deLabels[] = { &deEsserFrequencyLabel, &deEsserThresholdLabel, &deEsserAmountLabel };
    for (int i = 0; i < 3; ++i) { const int x = 45 + i * 230; deLabels[i]->setBounds (s (x), s (3540), s (210), s (17)); deSliders[i]->setBounds (s (x), s (3558), s (210), s (45)); }
    autoWahButton.setBounds (s (210), s (3670), s (380), s (28));
    juce::Slider* wahSliders[] = { &autoWahBaseSlider, &autoWahRangeSlider, &autoWahSensitivitySlider, &autoWahResonanceSlider, &autoWahMixSlider };
    juce::Label* wahLabels[] = { &autoWahBaseLabel, &autoWahRangeLabel, &autoWahSensitivityLabel, &autoWahResonanceLabel, &autoWahMixLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * 146;
        wahLabels[i]->setBounds (s (x), s (3710), s (138), s (17));
        wahSliders[i]->setBounds (s (x), s (3728), s (138), s (45));
    }
    autoPanButton.setBounds (s (210), s (3820), s (380), s (28));
    juce::Slider* panSliders[] = { &autoPanRateSlider, &autoPanDepthSlider, &autoPanPhaseSlider, &autoPanMixSlider };
    juce::Label* panLabels[] = { &autoPanRateLabel, &autoPanDepthLabel, &autoPanPhaseLabel, &autoPanMixLabel };
    for (int i = 0; i < 4; ++i)
    {
        const int x = 45 + i * 172;
        panLabels[i]->setBounds (s (x), s (3860), s (160), s (17));
        panSliders[i]->setBounds (s (x), s (3878), s (160), s (45));
    }
    exciterButton.setBounds (s (210), s (3970), s (380), s (28));
    juce::Slider* exciterSliders[] = { &exciterCutoffSlider, &exciterDriveSlider, &exciterWarmthSlider, &exciterMixSlider, &exciterLevelSlider };
    juce::Label* exciterLabels[] = { &exciterCutoffLabel, &exciterDriveLabel, &exciterWarmthLabel, &exciterMixLabel, &exciterLevelLabel };
    for (int i = 0; i < 5; ++i)
    {
        const int x = 18 + i * 146;
        exciterLabels[i]->setBounds (s (x), s (4010), s (138), s (17));
        exciterSliders[i]->setBounds (s (x), s (4028), s (138), s (45));
    }
    steepHighpassButton.setBounds (s (210), s (4100), s (380), s (28));
    steepHighpassCutoffLabel.setBounds (s (60), s (4140), s (280), s (17));
    steepHighpassCutoffSlider.setBounds (s (45), s (4158), s (300), s (45));
    steepLowpassButton.setBounds (s (390), s (4100), s (350), s (28));
    steepLowpassCutoffLabel.setBounds (s (420), s (4140), s (280), s (17));
    steepLowpassCutoffSlider.setBounds (s (415), s (4158), s (300), s (45));
    bassMonoButton.setBounds (s (210), s (4210), s (380), s (24));
    bassMonoCutoffLabel.setBounds (s (45), s (4238), s (300), s (17));
    bassMonoCutoffSlider.setBounds (s (45), s (4255), s (300), s (38));
    bassMonoAmountLabel.setBounds (s (415), s (4238), s (300), s (17));
    bassMonoAmountSlider.setBounds (s (415), s (4255), s (300), s (38));
    plateButton.setBounds (s (210), s (4310), s (380), s (24));
    juce::Slider* plateSliders[] = { &plateDecaySlider, &plateDampingSlider, &plateWidthSlider, &plateMixSlider };
    juce::Label* plateLabels[] = { &plateDecayLabel, &plateDampingLabel, &plateWidthLabel, &plateMixLabel };
    for (int i = 0; i < 4; ++i)
    {
        const int x = 35 + i * 176;
        plateLabels[i]->setBounds (s (x), s (4340), s (165), s (17));
        plateSliders[i]->setBounds (s (x), s (4358), s (165), s (45));
    }
    tapeWowButton.setBounds (s (210), s (4540), s (380), s (24));
    juce::Slider* tapeSliders[] = { &tapeWowRateSlider, &tapeWowDepthSlider, &tapeFlutterRateSlider, &tapeFlutterDepthSlider, &tapeWowStereoSlider, &tapeWowMixSlider };
    juce::Label* tapeLabels[] = { &tapeWowRateLabel, &tapeWowDepthLabel, &tapeFlutterRateLabel, &tapeFlutterDepthLabel, &tapeWowStereoLabel, &tapeWowMixLabel };
    for (int i = 0; i < 6; ++i)
    {
        const int x = 10 + i * 124;
        tapeLabels[i]->setBounds (s (x), s (4570), s (118), s (17));
        tapeSliders[i]->setBounds (s (x), s (4588), s (118), s (45));
    }
    hallButton.setBounds (s (210), s (4420), s (380), s (24));
    juce::Slider* hallSliders[] = { &hallDecaySlider, &hallDampingSlider, &hallWidthSlider, &hallMixSlider };
    juce::Label* hallLabels[] = { &hallDecayLabel, &hallDampingLabel, &hallWidthLabel, &hallMixLabel };
    for (int i = 0; i < 4; ++i)
    {
        const int x = 35 + i * 176;
        hallLabels[i]->setBounds (s (x), s (4450), s (165), s (17));
        hallSliders[i]->setBounds (s (x), s (4468), s (165), s (45));
    }
    multibandButton.setBounds (s (210), s (4660), s (380), s (24));
    juce::Slider* mbSliders[] = { &multibandLowSlider, &multibandHighSlider, &multibandThresholdSlider, &multibandRatioSlider, &multibandAttackSlider, &multibandReleaseSlider, &multibandMixSlider };
    juce::Label* mbLabels[] = { &multibandLowLabel, &multibandHighLabel, &multibandThresholdLabel, &multibandRatioLabel, &multibandAttackLabel, &multibandReleaseLabel, &multibandMixLabel };
    for (int i = 0; i < 7; ++i) { const int x = 8 + i * 107; mbLabels[i]->setBounds (s (x), s (4690), s (102), s (17)); mbSliders[i]->setBounds (s (x), s (4708), s (102), s (45)); }
    rotaryButton.setBounds (s (210), s (4780), s (380), s (24));
    juce::Slider* rotarySliders[] = { &rotaryLowRateSlider, &rotaryHighRateSlider, &rotaryDepthSlider, &rotaryMixSlider };
    juce::Label* rotaryLabels[] = { &rotaryLowRateLabel, &rotaryHighRateLabel, &rotaryDepthLabel, &rotaryMixLabel };
    for (int i = 0; i < 4; ++i)
    {
        const int x = 35 + i * 176;
        rotaryLabels[i]->setBounds (s (x), s (4810), s (165), s (17));
        rotarySliders[i]->setBounds (s (x), s (4828), s (165), s (45));
    }
    uiModeButton.setBounds (s (570), s (18), s (160), s (32));
    if (compactScreen != nullptr)
        compactScreen->setBounds (s (24), s (68), s (712), s (1008));
    processor.setLastEditorSize (getWidth(), getHeight());
}
