#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "DSPMath.h"

#include <cmath>

HuntericeGPProcessor::HuntericeGPProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "HUNTERICE_GP_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout HuntericeGPProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add (std::make_unique<juce::AudioParameterFloat> ("inputGain", "Input",
        juce::NormalisableRange<float> (-24.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("outputGain", "Output",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("polarityInvert", "Polarity", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("stereoBalance", "Stereo Balance",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("stereoWidenerEnabled", "Stereo Widener", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("stereoWidth", "Stereo Width", juce::NormalisableRange<float> (0.0f, 200.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("bassMonoEnabled", "Bass Mono", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("bassMonoCutoff", "Bass Mono Crossover", juce::NormalisableRange<float> (60.0f, 300.0f, 0.1f, 0.5f), 120.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("bassMonoAmount", "Bass Mono Amount", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("transientShaperEnabled", "Transient Shaper", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("transientAttack", "Transient Attack", juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("transientSustain", "Transient Sustain", juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("autoFilterEnabled", "Auto Filter", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoFilterCutoff", "Auto Filter Cutoff", juce::NormalisableRange<float> (80.0f, 12000.0f, 1.0f, 0.35f), 1000.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoFilterRate", "Auto Filter Rate", juce::NormalisableRange<float> (0.05f, 8.0f, 0.01f), 0.5f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoFilterDepth", "Auto Filter LFO Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoFilterEnvelope", "Auto Filter Envelope", juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoFilterMix", "Auto Filter Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("bitcrusherEnabled", "Bitcrusher", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("bitcrusherBits", "Bitcrusher Bit Depth", juce::NormalisableRange<float> (4.0f, 16.0f, 1.0f), 12.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("bitcrusherRate", "Bitcrusher Downsample", juce::NormalisableRange<float> (1.0f, 32.0f, 1.0f), 1.0f, juce::AudioParameterFloatAttributes().withLabel ("x")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("bitcrusherMix", "Bitcrusher Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("ringModEnabled", "Ring Modulator", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("ringModRate", "Ring Modulator Frequency", juce::NormalisableRange<float> (20.0f, 2000.0f, 0.1f), 440.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("ringModStereo", "Ring Modulator Stereo Phase", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("ringModMix", "Ring Modulator Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("deEsserEnabled", "De-Esser", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("deEsserFrequency", "De-Esser Frequency", juce::NormalisableRange<float> (3500.0f, 12000.0f, 1.0f, 0.35f), 6500.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("deEsserThreshold", "De-Esser Threshold", juce::NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -24.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("deEsserAmount", "De-Esser Maximum Reduction", juce::NormalisableRange<float> (0.0f, 18.0f, 0.1f), 8.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("autoWahEnabled", "Auto-Wah", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoWahBase", "Auto-Wah Base Frequency", juce::NormalisableRange<float> (200.0f, 2000.0f, 1.0f, 0.35f), 500.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoWahRange", "Auto-Wah Sweep Range", juce::NormalisableRange<float> (0.5f, 4.0f, 0.01f), 2.5f, juce::AudioParameterFloatAttributes().withLabel ("oct")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoWahSensitivity", "Auto-Wah Sensitivity", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 55.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoWahResonance", "Auto-Wah Resonance", juce::NormalisableRange<float> (0.5f, 8.0f, 0.01f), 3.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoWahMix", "Auto-Wah Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("autoPanEnabled", "Auto-Pan", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoPanRate", "Auto-Pan Rate", juce::NormalisableRange<float> (0.05f, 10.0f, 0.01f, 0.5f), 0.5f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoPanDepth", "Auto-Pan Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoPanPhase", "Auto-Pan Stereo Phase", juce::NormalisableRange<float> (0.0f, 180.0f, 0.1f), 180.0f, juce::AudioParameterFloatAttributes().withLabel ("deg")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("autoPanMix", "Auto-Pan Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("gateEnabled", "Gate", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("gateThreshold", "Gate Threshold",
        juce::NormalisableRange<float> (-80.0f, 0.0f, 0.1f), -60.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("expanderEnabled", "Expander", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("expanderThreshold", "Expander Threshold",
        juce::NormalisableRange<float> (-80.0f, 0.0f, 0.1f), -45.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("expanderRatio", "Expander Ratio",
        juce::NormalisableRange<float> (1.0f, 10.0f, 0.1f), 2.0f,
        juce::AudioParameterFloatAttributes().withLabel (":1")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("expanderRange", "Expander Range",
        juce::NormalisableRange<float> (0.0f, 48.0f, 0.1f), 24.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("expanderAttack", "Expander Attack",
        juce::NormalisableRange<float> (0.1f, 100.0f, 0.1f), 5.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("expanderRelease", "Expander Release",
        juce::NormalisableRange<float> (10.0f, 1000.0f, 1.0f), 120.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("multibandEnabled", "Three-Band Compressor", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("multibandLowCrossover", "Multiband Low Crossover", juce::NormalisableRange<float> (60.0f, 500.0f, 0.1f, 0.5f), 180.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("multibandHighCrossover", "Multiband High Crossover", juce::NormalisableRange<float> (500.0f, 12000.0f, 0.1f, 0.5f), 2500.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("multibandThreshold", "Multiband Threshold", juce::NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -18.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("multibandRatio", "Multiband Ratio", juce::NormalisableRange<float> (1.0f, 20.0f, 0.1f), 3.0f, juce::AudioParameterFloatAttributes().withLabel (":1")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("multibandAttack", "Multiband Attack", juce::NormalisableRange<float> (0.1f, 100.0f, 0.1f), 15.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("multibandRelease", "Multiband Release", juce::NormalisableRange<float> (10.0f, 1000.0f, 1.0f), 150.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("multibandMix", "Multiband Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("rotaryEnabled", "Rotary Speaker", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("rotaryLowRate", "Rotary Low Rotor Rate", juce::NormalisableRange<float> (0.5f, 8.0f, 0.01f), 0.8f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("rotaryHighRate", "Rotary High Horn Rate", juce::NormalisableRange<float> (1.0f, 12.0f, 0.01f), 6.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("rotaryDepth", "Rotary Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 65.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("rotaryMix", "Rotary Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("compressorEnabled", "Compressor", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("compressorThreshold", "Compressor Threshold",
        juce::NormalisableRange<float> (-60.0f, 0.0f, 0.1f), -18.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("compressorRatio", "Compressor Ratio",
        juce::NormalisableRange<float> (1.0f, 20.0f, 0.1f), 3.0f,
        juce::AudioParameterFloatAttributes().withLabel (":1")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("compressorAttack", "Compressor Attack",
        juce::NormalisableRange<float> (0.1f, 100.0f, 0.1f), 10.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("compressorRelease", "Compressor Release",
        juce::NormalisableRange<float> (10.0f, 1000.0f, 1.0f), 120.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("compressorMakeup", "Compressor Makeup",
        juce::NormalisableRange<float> (-12.0f, 24.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("limiterEnabled", "Limiter", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("limiterCeiling", "Limiter Ceiling",
        juce::NormalisableRange<float> (-12.0f, 0.0f, 0.1f), -1.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dBFS")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("limiterRelease", "Limiter Release",
        juce::NormalisableRange<float> (10.0f, 500.0f, 1.0f), 80.0f,
        juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("overdriveEnabled", "Overdrive", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("overdriveDrive", "Overdrive Drive",
        juce::NormalisableRange<float> (0.0f, 30.0f, 0.1f), 8.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("overdriveTone", "Overdrive Tone",
        juce::NormalisableRange<float> (500.0f, 16000.0f, 1.0f, 0.35f), 8000.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("overdriveMix", "Overdrive Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("overdriveLevel", "Overdrive Level",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("distortionEnabled", "Distortion", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("distortionDrive", "Distortion Drive",
        juce::NormalisableRange<float> (0.0f, 36.0f, 0.1f), 12.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("distortionShape", "Distortion Shape",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("distortionTone", "Distortion Tone",
        juce::NormalisableRange<float> (500.0f, 16000.0f, 1.0f, 0.35f), 7000.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("distortionMix", "Distortion Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("distortionLevel", "Distortion Level",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("fuzzEnabled", "Fuzz", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("fuzzDrive", "Fuzz Drive",
        juce::NormalisableRange<float> (0.0f, 36.0f, 0.1f), 18.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("fuzzBias", "Fuzz Bias",
        juce::NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("fuzzTone", "Fuzz Tone",
        juce::NormalisableRange<float> (500.0f, 16000.0f, 1.0f, 0.35f), 4500.0f,
        juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("fuzzMix", "Fuzz Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("fuzzLevel", "Fuzz Level",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("saturationEnabled", "Saturation", false));
    layout.add (std::make_unique<juce::AudioParameterBool> ("exciterEnabled", "Harmonic Exciter", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("exciterCutoff", "Exciter Crossover", juce::NormalisableRange<float> (1000.0f, 12000.0f, 1.0f, 0.35f), 4500.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("exciterDrive", "Exciter Drive", juce::NormalisableRange<float> (0.0f, 24.0f, 0.1f), 8.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("exciterWarmth", "Exciter Warmth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 65.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("exciterMix", "Exciter Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("exciterLevel", "Exciter Level", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("saturationDrive", "Saturation Drive",
        juce::NormalisableRange<float> (0.0f, 30.0f, 0.1f), 12.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("saturationWarmth", "Saturation Warmth",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 55.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("saturationMix", "Saturation Mix",
        juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f,
        juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("saturationLevel", "Saturation Level",
        juce::NormalisableRange<float> (-24.0f, 12.0f, 0.1f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("chorusEnabled", "Chorus", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("chorusRate", "Chorus Rate", juce::NormalisableRange<float> (0.1f, 8.0f, 0.01f), 0.8f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("chorusDepth", "Chorus Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 55.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("chorusDelay", "Chorus Delay", juce::NormalisableRange<float> (5.0f, 25.0f, 0.1f), 15.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("chorusMix", "Chorus Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 35.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("chorusWidth", "Chorus Width", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 75.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("flangerEnabled", "Flanger", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("flangerRate", "Flanger Rate", juce::NormalisableRange<float> (0.05f, 5.0f, 0.01f), 0.35f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("flangerDepth", "Flanger Depth", juce::NormalisableRange<float> (0.0f, 5.0f, 0.01f), 2.5f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("flangerManual", "Flanger Manual", juce::NormalisableRange<float> (0.2f, 10.0f, 0.01f), 2.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("flangerFeedback", "Flanger Feedback", juce::NormalisableRange<float> (-95.0f, 95.0f, 0.1f), 35.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("flangerMix", "Flanger Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("phaserEnabled", "Phaser", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("phaserRate", "Phaser Rate", juce::NormalisableRange<float> (0.05f, 5.0f, 0.01f), 0.4f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("phaserDepth", "Phaser Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 65.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("phaserCentre", "Phaser Centre", juce::NormalisableRange<float> (150.0f, 2500.0f, 1.0f, 0.35f), 700.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("phaserFeedback", "Phaser Feedback", juce::NormalisableRange<float> (-90.0f, 90.0f, 0.1f), 35.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("phaserMix", "Phaser Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 50.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("tremoloEnabled", "Tremolo", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tremoloRate", "Tremolo Rate", juce::NormalisableRange<float> (0.1f, 15.0f, 0.01f), 4.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tremoloDepth", "Tremolo Depth", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 60.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tremoloShape", "Tremolo Shape", juce::NormalisableRange<float> (0.0f, 2.0f, 1.0f), 0.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tremoloStereo", "Tremolo Stereo", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tremoloMix", "Tremolo Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("vibratoEnabled", "Vibrato", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("vibratoRate", "Vibrato Rate", juce::NormalisableRange<float> (0.1f, 12.0f, 0.01f), 5.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("vibratoDepth", "Vibrato Depth", juce::NormalisableRange<float> (0.0f, 5.0f, 0.01f), 2.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("vibratoStereo", "Vibrato Stereo", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("vibratoMix", "Vibrato Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("tapeWowEnabled", "Tape Wow & Flutter", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tapeWowRate", "Tape Wow Rate", juce::NormalisableRange<float> (0.1f, 2.0f, 0.01f), 0.4f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tapeWowDepth", "Tape Wow Depth", juce::NormalisableRange<float> (0.0f, 3.0f, 0.01f), 0.8f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tapeFlutterRate", "Tape Flutter Rate", juce::NormalisableRange<float> (3.0f, 12.0f, 0.01f), 6.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tapeFlutterDepth", "Tape Flutter Depth", juce::NormalisableRange<float> (0.0f, 1.0f, 0.01f), 0.18f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tapeWowStereo", "Tape Wow Stereo", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tapeWowMix", "Tape Wow Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("delayEnabled", "Delay", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("delayTime", "Delay Time", juce::NormalisableRange<float> (1.0f, 2000.0f, 0.1f, 0.35f), 375.0f, juce::AudioParameterFloatAttributes().withLabel ("ms")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("delayFeedback", "Delay Feedback", juce::NormalisableRange<float> (0.0f, 95.0f, 0.1f), 35.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("delayTone", "Delay Tone", juce::NormalisableRange<float> (500.0f, 16000.0f, 1.0f, 0.35f), 8000.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("delayMix", "Delay Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 25.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("delayPingPong", "Delay Ping Pong", false));
    layout.add (std::make_unique<juce::AudioParameterBool> ("reverbEnabled", "Reverb", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("reverbDecay", "Reverb Decay", juce::NormalisableRange<float> (0.2f, 12.0f, 0.01f), 2.8f, juce::AudioParameterFloatAttributes().withLabel ("s")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("reverbDamping", "Reverb Damping", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 45.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("reverbWidth", "Reverb Width", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("reverbMix", "Reverb Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("plateEnabled", "Plate Reverb", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("plateDecay", "Plate Decay", juce::NormalisableRange<float> (0.3f, 8.0f, 0.01f), 2.5f, juce::AudioParameterFloatAttributes().withLabel ("s")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("plateDamping", "Plate Damping", juce::NormalisableRange<float> (0.0f, 98.0f, 0.1f), 35.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("plateWidth", "Plate Width", juce::NormalisableRange<float> (0.0f, 150.0f, 0.1f), 100.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("plateMix", "Plate Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 20.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("hallEnabled", "Hall Reverb", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("hallDecay", "Hall Decay", juce::NormalisableRange<float> (0.5f, 15.0f, 0.01f), 5.0f, juce::AudioParameterFloatAttributes().withLabel ("s")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("hallDamping", "Hall Damping", juce::NormalisableRange<float> (0.0f, 98.0f, 0.1f), 40.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("hallWidth", "Hall Width", juce::NormalisableRange<float> (0.0f, 150.0f, 0.1f), 115.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("hallMix", "Hall Mix", juce::NormalisableRange<float> (0.0f, 100.0f, 0.1f), 18.0f, juce::AudioParameterFloatAttributes().withLabel ("%")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("eqEnabled", "Three Band EQ", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("eqLowGain", "EQ Low", juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("eqMidGain", "EQ Mid", juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("eqHighGain", "EQ High", juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("eqLowFrequency", "EQ Low Frequency", juce::NormalisableRange<float> (30.0f, 500.0f, 0.1f, 0.35f), 120.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("eqMidFrequency", "EQ Mid Frequency", juce::NormalisableRange<float> (100.0f, 10000.0f, 1.0f, 0.35f), 1000.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("eqHighFrequency", "EQ High Frequency", juce::NormalisableRange<float> (1000.0f, 18000.0f, 1.0f, 0.35f), 8000.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("eqLowQ", "EQ Low Q", juce::NormalisableRange<float> (0.2f, 4.0f, 0.01f), 0.707f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("eqMidQ", "EQ Mid Q", juce::NormalisableRange<float> (0.2f, 4.0f, 0.01f), 0.707f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("eqHighQ", "EQ High Q", juce::NormalisableRange<float> (0.2f, 4.0f, 0.01f), 0.707f));
    layout.add (std::make_unique<juce::AudioParameterBool> ("shelfEqEnabled", "Low/High Shelf EQ", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("lowShelfFrequency", "Low Shelf Frequency", juce::NormalisableRange<float> (30.0f, 1000.0f, 0.1f, 0.35f), 120.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("lowShelfGain", "Low Shelf Gain", juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("lowShelfSlope", "Low Shelf Slope", juce::NormalisableRange<float> (0.1f, 1.0f, 0.01f), 1.0f));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("highShelfFrequency", "High Shelf Frequency", juce::NormalisableRange<float> (1000.0f, 18000.0f, 1.0f, 0.35f), 8000.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("highShelfGain", "High Shelf Gain", juce::NormalisableRange<float> (-18.0f, 18.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("highShelfSlope", "High Shelf Slope", juce::NormalisableRange<float> (0.1f, 1.0f, 0.01f), 1.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> ("highpassEnabled", "High Pass Filter", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("highpassCutoff", "High Pass Cutoff", juce::NormalisableRange<float> (20.0f, 1000.0f, 0.1f, 0.35f), 80.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("lowpassEnabled", "Low Pass Filter", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("lowpassCutoff", "Low Pass Cutoff", juce::NormalisableRange<float> (200.0f, 20000.0f, 1.0f, 0.35f), 12000.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("steepHighpassEnabled", "Steep High Pass", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("steepHighpassCutoff", "Steep High Pass Cutoff", juce::NormalisableRange<float> (20.0f, 1000.0f, 0.1f, 0.35f), 80.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("steepLowpassEnabled", "Steep Low Pass", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("steepLowpassCutoff", "Steep Low Pass Cutoff", juce::NormalisableRange<float> (200.0f, 20000.0f, 1.0f, 0.35f), 12000.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterBool> ("notchEnabled", "Notch Filter", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("notchFrequency", "Notch Frequency", juce::NormalisableRange<float> (20.0f, 18000.0f, 0.1f, 0.35f), 1000.0f, juce::AudioParameterFloatAttributes().withLabel ("Hz")));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("notchQ", "Notch Q", juce::NormalisableRange<float> (0.5f, 20.0f, 0.01f, 0.5f), 8.0f));
    layout.add (std::make_unique<juce::AudioParameterBool> ("tiltEnabled", "Tilt EQ", false));
    layout.add (std::make_unique<juce::AudioParameterFloat> ("tiltAmount", "Tilt Amount", juce::NormalisableRange<float> (-12.0f, 12.0f, 0.1f), 0.0f, juce::AudioParameterFloatAttributes().withLabel ("dB")));
    return layout;
}

void HuntericeGPProcessor::prepareToPlay (double sampleRate, int)
{
    driveChainDSP.prepare (sampleRate);
    // Preserve valid host rates so envelope timing and the 5 ms lookahead stay time-correct.
    // Fall back only for invalid or implausible values; the maximum bounds delay-buffer allocation.
    processingSampleRate = (std::isfinite (sampleRate) && sampleRate >= 1000.0 && sampleRate <= 768000.0)
        ? sampleRate : 44100.0;
    inputGainSmoother.reset (processingSampleRate, 0.02);
    outputGainSmoother.reset (processingSampleRate, 0.02);
    polaritySmoother.reset (processingSampleRate, 0.005);
    balanceLeftSmoother.reset (processingSampleRate, 0.02);
    balanceRightSmoother.reset (processingSampleRate, 0.02);
    compressorMakeupSmoother.reset (processingSampleRate, 0.02);
    multibandLowCoeffSmoother.reset (processingSampleRate, 0.05);
    multibandHighCoeffSmoother.reset (processingSampleRate, 0.05);
    multibandThresholdSmoother.reset (processingSampleRate, 0.02);
    multibandRatioSmoother.reset (processingSampleRate, 0.02);
    multibandAttackSmoother.reset (processingSampleRate, 0.02);
    multibandReleaseSmoother.reset (processingSampleRate, 0.02);
    multibandMixSmoother.reset (processingSampleRate, 0.01);
    multibandLowState = {}; multibandMidState = {};
    multibandEnvelope = { 0.0f, 0.0f, 0.0f }; multibandGain = { 1.0f, 1.0f, 1.0f };
    multibandLowCoeffSmoother.setCurrentAndTargetValue (gbdv::dsp::onePoleLowpassCoefficient (180.0f, static_cast<float> (processingSampleRate)));
    multibandHighCoeffSmoother.setCurrentAndTargetValue (gbdv::dsp::onePoleLowpassCoefficient (2500.0f, static_cast<float> (processingSampleRate)));
    multibandThresholdSmoother.setCurrentAndTargetValue (-18.0f);
    multibandRatioSmoother.setCurrentAndTargetValue (3.0f);
    multibandAttackSmoother.setCurrentAndTargetValue (15.0f);
    multibandReleaseSmoother.setCurrentAndTargetValue (150.0f);
    multibandMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("multibandEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("multibandMix")->load() * 0.01f : 0.0f);
    rotaryLowRateSmoother.reset (processingSampleRate, 0.35);
    rotaryHighRateSmoother.reset (processingSampleRate, 0.35);
    rotaryDepthSmoother.reset (processingSampleRate, 0.05);
    rotaryMixSmoother.reset (processingSampleRate, 0.01);
    rotaryLowRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("rotaryLowRate")->load());
    rotaryHighRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("rotaryHighRate")->load());
    rotaryDepthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("rotaryDepth")->load() * 0.01f);
    rotaryMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("rotaryEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("rotaryMix")->load() * 0.01f : 0.0f);
    rotaryLowState = { 0.0f, 0.0f }; rotaryLowPhase = rotaryHighPhase = 0.0;
    compressorMixSmoother.reset (processingSampleRate, 0.005);
    limiterMixSmoother.reset (processingSampleRate, 0.005);
    limiterCeilingSmoother.reset (processingSampleRate, 0.02);
    overdriveDriveSmoother.reset (processingSampleRate, 0.02);
    overdriveToneSmoother.reset (processingSampleRate, 0.02);
    overdriveMixSmoother.reset (processingSampleRate, 0.005);
    overdriveLevelSmoother.reset (processingSampleRate, 0.02);
    distortionDriveSmoother.reset (processingSampleRate, 0.02);
    distortionShapeSmoother.reset (processingSampleRate, 0.02);
    distortionToneSmoother.reset (processingSampleRate, 0.02);
    distortionMixSmoother.reset (processingSampleRate, 0.005);
    distortionLevelSmoother.reset (processingSampleRate, 0.02);
    fuzzDriveSmoother.reset (processingSampleRate, 0.02);
    fuzzBiasSmoother.reset (processingSampleRate, 0.02);
    fuzzToneSmoother.reset (processingSampleRate, 0.02);
    fuzzMixSmoother.reset (processingSampleRate, 0.005);
    fuzzLevelSmoother.reset (processingSampleRate, 0.02);
    saturationDriveSmoother.reset (processingSampleRate, 0.02);
    saturationWarmthSmoother.reset (processingSampleRate, 0.02);
    saturationMixSmoother.reset (processingSampleRate, 0.005);
    saturationLevelSmoother.reset (processingSampleRate, 0.02);
    exciterCutoffSmoother.reset (processingSampleRate, 0.02);
    exciterDriveSmoother.reset (processingSampleRate, 0.02);
    exciterWarmthSmoother.reset (processingSampleRate, 0.02);
    exciterMixSmoother.reset (processingSampleRate, 0.005);
    exciterLevelSmoother.reset (processingSampleRate, 0.02);
    exciterLowState = { 0.0f, 0.0f };
    chorusRateSmoother.reset (processingSampleRate, 0.02);
    chorusDepthSmoother.reset (processingSampleRate, 0.02);
    chorusDelaySmoother.reset (processingSampleRate, 0.02);
    chorusMixSmoother.reset (processingSampleRate, 0.005);
    chorusWidthSmoother.reset (processingSampleRate, 0.02);
    flangerRateSmoother.reset (processingSampleRate, 0.02);
    flangerDepthSmoother.reset (processingSampleRate, 0.02);
    flangerManualSmoother.reset (processingSampleRate, 0.02);
    flangerFeedbackSmoother.reset (processingSampleRate, 0.02);
    flangerMixSmoother.reset (processingSampleRate, 0.005);
    phaserRateSmoother.reset (processingSampleRate, 0.02);
    phaserDepthSmoother.reset (processingSampleRate, 0.02);
    phaserCentreSmoother.reset (processingSampleRate, 0.02);
    phaserFeedbackSmoother.reset (processingSampleRate, 0.02);
    phaserMixSmoother.reset (processingSampleRate, 0.005);
    phaserXState = {};
    phaserYState = {};
    phaserFeedbackState = { 0.0f, 0.0f };
    phaserPhase = 0.0;
    tremoloRateSmoother.reset (processingSampleRate, 0.02);
    tremoloDepthSmoother.reset (processingSampleRate, 0.02);
    tremoloShapeSmoother.reset (processingSampleRate, 0.02);
    tremoloStereoSmoother.reset (processingSampleRate, 0.02);
    tremoloMixSmoother.reset (processingSampleRate, 0.005);
    tremoloPhase = 0.0;
    vibratoRateSmoother.reset (processingSampleRate, 0.02);
    vibratoDepthSmoother.reset (processingSampleRate, 0.02);
    vibratoStereoSmoother.reset (processingSampleRate, 0.02);
    vibratoMixSmoother.reset (processingSampleRate, 0.005);
    vibratoPhase = 0.0;
    tapeWowRateSmoother.reset (processingSampleRate, 0.05);
    tapeWowDepthSmoother.reset (processingSampleRate, 0.05);
    tapeFlutterRateSmoother.reset (processingSampleRate, 0.05);
    tapeFlutterDepthSmoother.reset (processingSampleRate, 0.05);
    tapeWowStereoSmoother.reset (processingSampleRate, 0.05);
    tapeWowMixSmoother.reset (processingSampleRate, 0.01);
    tapeWowRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("tapeWowRate")->load());
    tapeWowDepthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("tapeWowDepth")->load());
    tapeFlutterRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("tapeFlutterRate")->load());
    tapeFlutterDepthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("tapeFlutterDepth")->load());
    tapeWowStereoSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("tapeWowStereo")->load() * 0.01f);
    tapeWowMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("tapeWowEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("tapeWowMix")->load() * 0.01f : 0.0f);
    const auto tapeBufferSize = static_cast<size_t> (juce::jmax (16, juce::roundToInt (processingSampleRate * 0.008) + 8));
    for (auto& channel : tapeWowDelayBuffer) channel.assign (tapeBufferSize, 0.0f);
    tapeWowDelayPosition = 0; tapeWowPhase = 0.0; tapeFlutterPhase = 0.0;
    vibratoRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("vibratoRate")->load());
    vibratoDepthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("vibratoDepth")->load());
    vibratoStereoSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("vibratoStereo")->load() * 0.01f);
    vibratoMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("vibratoEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("vibratoMix")->load() * 0.01f : 0.0f);
    const auto vibratoBufferSize = static_cast<size_t> (juce::jmax (8, juce::roundToInt (processingSampleRate * 0.012) + 4));
    for (auto& channel : vibratoDelayBuffer) channel.assign (vibratoBufferSize, 0.0f);
    vibratoDelayPosition = 0;
    delayTimeSmoother.reset (processingSampleRate, 0.02);
    delayFeedbackSmoother.reset (processingSampleRate, 0.02);
    delayToneSmoother.reset (processingSampleRate, 0.02);
    delayMixSmoother.reset (processingSampleRate, 0.005);
    const auto delayBufferSize = static_cast<size_t> (juce::jmax (8, juce::roundToInt (processingSampleRate * 2.005) + 4));
    for (auto& channel : delayBuffer) channel.assign (delayBufferSize, 0.0f);
    delayToneState = { 0.0f, 0.0f };
    delayWritePosition = 0;
    reverbDecaySmoother.reset (processingSampleRate, 0.05);
    reverbDampingSmoother.reset (processingSampleRate, 0.05);
    reverbWidthSmoother.reset (processingSampleRate, 0.05);
    reverbMixSmoother.reset (processingSampleRate, 0.01);
    reverbDecaySmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("reverbDecay")->load());
    reverbDampingSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("reverbDamping")->load() * 0.01f);
    reverbWidthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("reverbWidth")->load() * 0.01f);
    reverbMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("reverbEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("reverbMix")->load() * 0.01f : 0.0f);
    reverb.setSampleRate (processingSampleRate);
    reverb.reset();
    plateDecaySmoother.reset (processingSampleRate, 0.05);
    plateDampingSmoother.reset (processingSampleRate, 0.05);
    plateWidthSmoother.reset (processingSampleRate, 0.05);
    plateMixSmoother.reset (processingSampleRate, 0.01);
    plateDecaySmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("plateDecay")->load());
    plateDampingSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("plateDamping")->load() * 0.01f);
    plateWidthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("plateWidth")->load() * 0.01f);
    plateMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("plateEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("plateMix")->load() * 0.01f : 0.0f);
    plateReverb.prepare (processingSampleRate);
    hallDecaySmoother.reset (processingSampleRate, 0.05);
    hallDampingSmoother.reset (processingSampleRate, 0.05);
    hallWidthSmoother.reset (processingSampleRate, 0.05);
    hallMixSmoother.reset (processingSampleRate, 0.01);
    hallDecaySmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("hallDecay")->load());
    hallDampingSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("hallDamping")->load() * 0.01f);
    hallWidthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("hallWidth")->load() * 0.01f);
    hallMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("hallEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("hallMix")->load() * 0.01f : 0.0f);
    hallReverb.prepare (processingSampleRate);
    eqMixSmoother.reset (processingSampleRate, 0.01);
    eqMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("eqEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    eqStates = {};
    shelfMixSmoother.reset (processingSampleRate, 0.01);
    shelfMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("shelfEqEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    shelfStates = {};
    highpassCoefficientSmoother.reset (processingSampleRate, 0.02);
    highpassCoefficientSmoother.setCurrentAndTargetValue (gbdv::dsp::onePoleLowpassCoefficient (parameters.getRawParameterValue ("highpassCutoff")->load(), static_cast<float>(processingSampleRate)));
    highpassMixSmoother.reset (processingSampleRate, 0.01);
    highpassMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("highpassEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    highpassLowpassState = {};
    lowpassCoefficientSmoother.reset (processingSampleRate, 0.02);
    lowpassCoefficientSmoother.setCurrentAndTargetValue (gbdv::dsp::onePoleLowpassCoefficient (parameters.getRawParameterValue ("lowpassCutoff")->load(), static_cast<float>(processingSampleRate)));
    lowpassMixSmoother.reset (processingSampleRate, 0.01);
    lowpassMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("lowpassEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    lowpassState = {};
    steepHighpassCoefficients = gbdv::dsp::makeButterworthHighPass (static_cast<float> (processingSampleRate), parameters.getRawParameterValue ("steepHighpassCutoff")->load());
    steepLowpassCoefficients = gbdv::dsp::makeButterworthLowPass (static_cast<float> (processingSampleRate), parameters.getRawParameterValue ("steepLowpassCutoff")->load());
    steepHighpassStates = {}; steepLowpassStates = {};
    steepHighpassMixSmoother.reset (processingSampleRate, 0.01);
    steepHighpassMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("steepHighpassEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    steepLowpassMixSmoother.reset (processingSampleRate, 0.01);
    steepLowpassMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("steepLowpassEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    notchMixSmoother.reset (processingSampleRate, 0.01);
    notchMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("notchEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    notchCoefficients = gbdv::dsp::makeNotchEq (static_cast<float> (processingSampleRate),
        parameters.getRawParameterValue ("notchFrequency")->load(), parameters.getRawParameterValue ("notchQ")->load());
    notchStates = {};
    tiltAmountSmoother.reset (processingSampleRate, 0.02);
    tiltAmountSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("tiltAmount")->load());
    tiltMixSmoother.reset (processingSampleRate, 0.01);
    tiltMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("tiltEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    tiltPivotCoefficient = gbdv::dsp::onePoleLowpassCoefficient (1000.0f, static_cast<float> (processingSampleRate));
    tiltLowState = {};
    stereoWidthSmoother.reset (processingSampleRate, 0.02);
    stereoWidthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("stereoWidth")->load());
    stereoWidenerMixSmoother.reset (processingSampleRate, 0.01);
    stereoWidenerMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("stereoWidenerEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    bassMonoCoefficientSmoother.reset (processingSampleRate, 0.02);
    bassMonoCoefficientSmoother.setCurrentAndTargetValue (gbdv::dsp::onePoleLowpassCoefficient (parameters.getRawParameterValue ("bassMonoCutoff")->load(), static_cast<float> (processingSampleRate)));
    bassMonoAmountSmoother.reset (processingSampleRate, 0.02);
    bassMonoAmountSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("bassMonoAmount")->load());
    bassMonoMixSmoother.reset (processingSampleRate, 0.01);
    bassMonoMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("bassMonoEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    bassMonoLowState = {};
    transientAttackSmoother.reset (processingSampleRate, 0.02);
    transientSustainSmoother.reset (processingSampleRate, 0.02);
    transientMixSmoother.reset (processingSampleRate, 0.01);
    transientAttackSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("transientAttack")->load());
    transientSustainSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("transientSustain")->load());
    transientMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("transientShaperEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    transientFastEnvelope = transientSlowEnvelope = 0.0f;
    autoFilterCutoffSmoother.reset (processingSampleRate, 0.02); autoFilterRateSmoother.reset (processingSampleRate, 0.02);
    autoFilterDepthSmoother.reset (processingSampleRate, 0.02); autoFilterEnvelopeAmountSmoother.reset (processingSampleRate, 0.02);
    autoFilterMixSmoother.reset (processingSampleRate, 0.01);
    autoFilterCutoffSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoFilterCutoff")->load());
    autoFilterRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoFilterRate")->load());
    autoFilterDepthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoFilterDepth")->load());
    autoFilterEnvelopeAmountSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoFilterEnvelope")->load());
    autoFilterMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoFilterEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("autoFilterMix")->load() * 0.01f : 0.0f);
    autoFilterState1 = { 0.0f, 0.0f }; autoFilterState2 = { 0.0f, 0.0f }; autoFilterEnvelope = 0.0f; autoFilterPhase = 0.0;
    bitcrusherBitsSmoother.reset (processingSampleRate, 0.02); bitcrusherRateSmoother.reset (processingSampleRate, 0.02); bitcrusherMixSmoother.reset (processingSampleRate, 0.01);
    bitcrusherBitsSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("bitcrusherBits")->load()); bitcrusherRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("bitcrusherRate")->load());
    bitcrusherMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("bitcrusherEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("bitcrusherMix")->load() * 0.01f : 0.0f);
    bitcrusherHeld = { 0.0f, 0.0f }; bitcrusherCounter = 0;
    ringModRateSmoother.reset (processingSampleRate, 0.02);
    ringModStereoSmoother.reset (processingSampleRate, 0.02);
    ringModMixSmoother.reset (processingSampleRate, 0.005);
    ringModRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("ringModRate")->load());
    ringModStereoSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("ringModStereo")->load() * 0.01f);
    ringModMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("ringModEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("ringModMix")->load() * 0.01f : 0.0f);
    ringModPhase = 0.0;
    deEsserFrequencySmoother.reset (processingSampleRate, 0.02);
    deEsserThresholdSmoother.reset (processingSampleRate, 0.02);
    deEsserAmountSmoother.reset (processingSampleRate, 0.02);
    deEsserMixSmoother.reset (processingSampleRate, 0.01);
    deEsserFrequencySmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("deEsserFrequency")->load());
    deEsserThresholdSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("deEsserThreshold")->load());
    deEsserAmountSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("deEsserAmount")->load());
    deEsserMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("deEsserEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    deEsserLowState = { 0.0f, 0.0f };
    deEsserEnvelope = 0.0f;
    autoWahBaseSmoother.reset (processingSampleRate, 0.02);
    autoWahRangeSmoother.reset (processingSampleRate, 0.02);
    autoWahSensitivitySmoother.reset (processingSampleRate, 0.02);
    autoWahResonanceSmoother.reset (processingSampleRate, 0.02);
    autoWahMixSmoother.reset (processingSampleRate, 0.01);
    autoWahBaseSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoWahBase")->load());
    autoWahRangeSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoWahRange")->load());
    autoWahSensitivitySmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoWahSensitivity")->load());
    autoWahResonanceSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoWahResonance")->load());
    autoWahMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoWahEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("autoWahMix")->load() * 0.01f : 0.0f);
    autoWahIntegrator1 = { 0.0f, 0.0f }; autoWahIntegrator2 = { 0.0f, 0.0f }; autoWahEnvelope = 0.0f;
    autoPanRateSmoother.reset (processingSampleRate, 0.02);
    autoPanDepthSmoother.reset (processingSampleRate, 0.02);
    autoPanPhaseSmoother.reset (processingSampleRate, 0.02);
    autoPanMixSmoother.reset (processingSampleRate, 0.01);
    autoPanRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoPanRate")->load());
    autoPanDepthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoPanDepth")->load());
    autoPanPhaseSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoPanPhase")->load());
    autoPanMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("autoPanEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("autoPanMix")->load() * 0.01f : 0.0f);
    autoPanPhase = 0.0;
    const auto flangerBufferSize = static_cast<size_t> (juce::jmax (8, juce::roundToInt (processingSampleRate * 0.020) + 4));
    for (auto& channel : flangerDelayBuffer) channel.assign (flangerBufferSize, 0.0f);
    flangerDelayPosition = 0;
    flangerPhase = 0.0;
    const auto chorusBufferSize = static_cast<size_t> (juce::jmax (8, juce::roundToInt (processingSampleRate * 0.040) + 4));
    for (auto& channel : chorusDelayBuffer) channel.assign (chorusBufferSize, 0.0f);
    chorusDelayPosition = 0;
    chorusPhase = 0.0;
    limiterLookaheadSamples = juce::jmax (1, juce::roundToInt (processingSampleRate * 0.005));
    limiterDelayLeft.assign (static_cast<size_t> (limiterLookaheadSamples), 0.0f);
    limiterDelayRight.assign (static_cast<size_t> (limiterLookaheadSamples), 0.0f);
    limiterDelayPosition = 0;
    limiterHoldSamples = 0;
    limiterEnvelope = 0.0f;
    limiterMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("limiterEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    limiterCeilingSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("limiterCeiling")->load()));
    overdriveDriveSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("overdriveDrive")->load()));
    overdriveToneSmoother.setCurrentAndTargetValue (std::exp (-juce::MathConstants<float>::twoPi
        * parameters.getRawParameterValue ("overdriveTone")->load() / static_cast<float> (processingSampleRate)));
    overdriveMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("overdriveEnabled")->load() > 0.5f
        ? parameters.getRawParameterValue ("overdriveMix")->load() * 0.01f : 0.0f);
    overdriveLevelSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("overdriveLevel")->load()));
    overdriveToneState = { 0.0f, 0.0f };
    distortionDriveSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("distortionDrive")->load()));
    distortionShapeSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("distortionShape")->load() * 0.01f);
    distortionToneSmoother.setCurrentAndTargetValue (std::exp (-juce::MathConstants<float>::twoPi
        * parameters.getRawParameterValue ("distortionTone")->load() / static_cast<float> (processingSampleRate)));
    distortionMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("distortionEnabled")->load() > 0.5f
        ? parameters.getRawParameterValue ("distortionMix")->load() * 0.01f : 0.0f);
    distortionLevelSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("distortionLevel")->load()));
    distortionToneState = { 0.0f, 0.0f };
    fuzzDriveSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("fuzzDrive")->load()));
    fuzzBiasSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("fuzzBias")->load() * 0.01f);
    fuzzToneSmoother.setCurrentAndTargetValue (std::exp (-juce::MathConstants<float>::twoPi
        * parameters.getRawParameterValue ("fuzzTone")->load() / static_cast<float> (processingSampleRate)));
    fuzzMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("fuzzEnabled")->load() > 0.5f
        ? parameters.getRawParameterValue ("fuzzMix")->load() * 0.01f : 0.0f);
    fuzzLevelSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("fuzzLevel")->load()));
    fuzzToneState = { 0.0f, 0.0f };
    saturationDriveSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("saturationDrive")->load()));
    saturationWarmthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("saturationWarmth")->load() * 0.01f);
    saturationMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("saturationEnabled")->load() > 0.5f
        ? parameters.getRawParameterValue ("saturationMix")->load() * 0.01f : 0.0f);
    saturationLevelSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("saturationLevel")->load()));
    chorusRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("chorusRate")->load());
    chorusDepthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("chorusDepth")->load() * 0.01f);
    chorusDelaySmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("chorusDelay")->load());
    chorusMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("chorusEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("chorusMix")->load() * 0.01f : 0.0f);
    chorusWidthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("chorusWidth")->load() * 0.01f);
    flangerRateSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("flangerRate")->load());
    flangerDepthSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("flangerDepth")->load());
    flangerManualSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("flangerManual")->load());
    flangerFeedbackSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("flangerEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("flangerFeedback")->load() * 0.01f : 0.0f);
    flangerMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("flangerEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("flangerMix")->load() * 0.01f : 0.0f);
    delayTimeSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("delayTime")->load());
    delayFeedbackSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("delayEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("delayFeedback")->load() * 0.01f : 0.0f);
    delayToneSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("delayTone")->load());
    delayMixSmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("delayEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("delayMix")->load() * 0.01f : 0.0f);
    setLatencySamples (limiterLookaheadSamples);
    inputGainSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("inputGain")->load()));
    outputGainSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("outputGain")->load()));
    polaritySmoother.setCurrentAndTargetValue (parameters.getRawParameterValue ("polarityInvert")->load() > 0.5f ? -1.0f : 1.0f);
    const float initialBalance = parameters.getRawParameterValue ("stereoBalance")->load();
    balanceLeftSmoother.setCurrentAndTargetValue (initialBalance > 0.0f ? 1.0f - initialBalance / 100.0f : 1.0f);
    balanceRightSmoother.setCurrentAndTargetValue (initialBalance < 0.0f ? 1.0f + initialBalance / 100.0f : 1.0f);
    compressorMakeupSmoother.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (
        parameters.getRawParameterValue ("compressorEnabled")->load() > 0.5f
            ? parameters.getRawParameterValue ("compressorMakeup")->load() : 0.0f));
    compressorMixSmoother.setCurrentAndTargetValue (
        parameters.getRawParameterValue ("compressorEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    gateEnvelope = 0.0f; gateGain = 1.0f; gateIsOpen = true;
    expanderEnvelope = 0.0f; expanderGain = 1.0f;
    compressorEnvelope = 0.0f; compressorGain = 1.0f;
}

double HuntericeGPProcessor::getTailLengthSeconds() const
{
    double tail = 0.0;
    if (parameters.getRawParameterValue ("delayEnabled")->load() > 0.5f)
    {
        const double delaySeconds = juce::jlimit (1.0f, 2000.0f, parameters.getRawParameterValue ("delayTime")->load()) * 0.001;
        const double feedback = juce::jlimit (0.0f, 0.95f, parameters.getRawParameterValue ("delayFeedback")->load() * 0.01f);
        tail += feedback <= 0.0001 ? delaySeconds : delaySeconds * (1.0 + std::ceil (std::log (0.001) / std::log (feedback)));
    }
    if (parameters.getRawParameterValue ("reverbEnabled")->load() > 0.5f)
        tail += juce::jlimit (0.2f, 12.0f, parameters.getRawParameterValue ("reverbDecay")->load());
    if (parameters.getRawParameterValue ("plateEnabled")->load() > 0.5f)
        tail += juce::jlimit (0.3f, 8.0f, parameters.getRawParameterValue ("plateDecay")->load());
    if (parameters.getRawParameterValue ("hallEnabled")->load() > 0.5f)
        tail += juce::jlimit (0.5f, 15.0f, parameters.getRawParameterValue ("hallDecay")->load());
    return juce::jlimit (0.0, 300.0, tail);
}
void HuntericeGPProcessor::releaseResources() {}

bool HuntericeGPProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& input = layouts.getMainInputChannelSet();
    const auto& output = layouts.getMainOutputChannelSet();
    return input == output && (input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo());
}

void HuntericeGPProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    inputGainSmoother.setTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("inputGain")->load()));
    outputGainSmoother.setTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("outputGain")->load()));
    polaritySmoother.setTargetValue (parameters.getRawParameterValue ("polarityInvert")->load() > 0.5f ? -1.0f : 1.0f);
    const float balance = parameters.getRawParameterValue ("stereoBalance")->load();
    balanceLeftSmoother.setTargetValue (balance > 0.0f ? 1.0f - balance / 100.0f : 1.0f);
    balanceRightSmoother.setTargetValue (balance < 0.0f ? 1.0f + balance / 100.0f : 1.0f);
    stereoWidthSmoother.setTargetValue (parameters.getRawParameterValue ("stereoWidth")->load());
    stereoWidenerMixSmoother.setTargetValue (parameters.getRawParameterValue ("stereoWidenerEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    bassMonoCoefficientSmoother.setTargetValue (gbdv::dsp::onePoleLowpassCoefficient (parameters.getRawParameterValue ("bassMonoCutoff")->load(), static_cast<float> (processingSampleRate)));
    bassMonoAmountSmoother.setTargetValue (parameters.getRawParameterValue ("bassMonoAmount")->load());
    bassMonoMixSmoother.setTargetValue (parameters.getRawParameterValue ("bassMonoEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    transientAttackSmoother.setTargetValue (parameters.getRawParameterValue ("transientAttack")->load());
    transientSustainSmoother.setTargetValue (parameters.getRawParameterValue ("transientSustain")->load());
    transientMixSmoother.setTargetValue (parameters.getRawParameterValue ("transientShaperEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    autoFilterCutoffSmoother.setTargetValue (parameters.getRawParameterValue ("autoFilterCutoff")->load());
    autoFilterRateSmoother.setTargetValue (parameters.getRawParameterValue ("autoFilterRate")->load());
    autoFilterDepthSmoother.setTargetValue (parameters.getRawParameterValue ("autoFilterDepth")->load());
    autoFilterEnvelopeAmountSmoother.setTargetValue (parameters.getRawParameterValue ("autoFilterEnvelope")->load());
    autoFilterMixSmoother.setTargetValue (parameters.getRawParameterValue ("autoFilterEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("autoFilterMix")->load() * 0.01f : 0.0f);
    bitcrusherBitsSmoother.setTargetValue (parameters.getRawParameterValue ("bitcrusherBits")->load()); bitcrusherRateSmoother.setTargetValue (parameters.getRawParameterValue ("bitcrusherRate")->load());
    bitcrusherMixSmoother.setTargetValue (parameters.getRawParameterValue ("bitcrusherEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("bitcrusherMix")->load() * 0.01f : 0.0f);
    const float autoFilterEnvelopeAttack = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.005));
    const float autoFilterEnvelopeRelease = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.150));
    const float transientFastAttackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.001));
    const float transientFastReleaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.080));
    const float transientSlowAttackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.050));
    const float transientSlowReleaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.250));

    const bool gateEnabled = parameters.getRawParameterValue ("gateEnabled")->load() > 0.5f;
    const float gateOpen = juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("gateThreshold")->load());
    const float gateClose = gateOpen * 0.70710678f;
    const float gateAttackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.002));
    const float gateReleaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.080));
    const float gateGainAttackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.005));
    const float gateGainReleaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.100));

    const bool expanderEnabled = parameters.getRawParameterValue ("expanderEnabled")->load() > 0.5f;
    const float expanderThreshold = parameters.getRawParameterValue ("expanderThreshold")->load();
    const float expanderRatio = juce::jmax (1.0f, parameters.getRawParameterValue ("expanderRatio")->load());
    const float expanderRange = parameters.getRawParameterValue ("expanderRange")->load();
    const float expanderAttackMs = parameters.getRawParameterValue ("expanderAttack")->load();
    const float expanderReleaseMs = parameters.getRawParameterValue ("expanderRelease")->load();
    // Use a fast peak detector; the user-facing Attack/Release controls shape
    // the actual gain envelope, which is the expected behavior of an expander.
    const float expanderDetectorAttackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.001));
    const float expanderDetectorReleaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.010));
    const float expanderGainAttackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * expanderAttackMs * 0.001));
    const float expanderGainReleaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * expanderReleaseMs * 0.001));
    const bool multibandEnabled = parameters.getRawParameterValue ("multibandEnabled")->load() > 0.5f;
    multibandLowCoeffSmoother.setTargetValue (gbdv::dsp::onePoleLowpassCoefficient (parameters.getRawParameterValue ("multibandLowCrossover")->load(), static_cast<float> (processingSampleRate)));
    multibandHighCoeffSmoother.setTargetValue (gbdv::dsp::onePoleLowpassCoefficient (parameters.getRawParameterValue ("multibandHighCrossover")->load(), static_cast<float> (processingSampleRate)));
    multibandThresholdSmoother.setTargetValue (parameters.getRawParameterValue ("multibandThreshold")->load());
    multibandRatioSmoother.setTargetValue (parameters.getRawParameterValue ("multibandRatio")->load());
    multibandAttackSmoother.setTargetValue (parameters.getRawParameterValue ("multibandAttack")->load());
    multibandReleaseSmoother.setTargetValue (parameters.getRawParameterValue ("multibandRelease")->load());
    multibandMixSmoother.setTargetValue (multibandEnabled ? parameters.getRawParameterValue ("multibandMix")->load() * 0.01f : 0.0f);
    const bool rotaryEnabled = parameters.getRawParameterValue ("rotaryEnabled")->load() > 0.5f;
    rotaryLowRateSmoother.setTargetValue (parameters.getRawParameterValue ("rotaryLowRate")->load());
    rotaryHighRateSmoother.setTargetValue (parameters.getRawParameterValue ("rotaryHighRate")->load());
    rotaryDepthSmoother.setTargetValue (parameters.getRawParameterValue ("rotaryDepth")->load() * 0.01f);
    rotaryMixSmoother.setTargetValue (rotaryEnabled ? parameters.getRawParameterValue ("rotaryMix")->load() * 0.01f : 0.0f);
    const bool compEnabled = parameters.getRawParameterValue ("compressorEnabled")->load() > 0.5f;
    const float compThreshold = parameters.getRawParameterValue ("compressorThreshold")->load();
    const float compRatio = juce::jmax (1.0f, parameters.getRawParameterValue ("compressorRatio")->load());
    const float compAttackMs = parameters.getRawParameterValue ("compressorAttack")->load();
    const float compReleaseMs = parameters.getRawParameterValue ("compressorRelease")->load();
    const float makeupDb = parameters.getRawParameterValue ("compressorMakeup")->load();
    const bool limiterEnabled = parameters.getRawParameterValue ("limiterEnabled")->load() > 0.5f;
    const float limiterReleaseMs = parameters.getRawParameterValue ("limiterRelease")->load();
    const float limiterReleaseCoeff = std::exp (-1.0f / static_cast<float> (processingSampleRate * limiterReleaseMs * 0.001));
    limiterMixSmoother.setTargetValue (limiterEnabled ? 1.0f : 0.0f);
    limiterCeilingSmoother.setTargetValue (juce::Decibels::decibelsToGain (parameters.getRawParameterValue ("limiterCeiling")->load()));
    compressorMakeupSmoother.setTargetValue (juce::Decibels::decibelsToGain (compEnabled ? makeupDb : 0.0f));
    compressorMixSmoother.setTargetValue (compEnabled ? 1.0f : 0.0f);
    const bool overdriveEnabled = parameters.getRawParameterValue ("overdriveEnabled")->load() > 0.5f;
    const float overdriveDriveDb = parameters.getRawParameterValue ("overdriveDrive")->load();
    const float overdriveToneHz = parameters.getRawParameterValue ("overdriveTone")->load();
    const float overdriveMix = overdriveEnabled ? parameters.getRawParameterValue ("overdriveMix")->load() * 0.01f : 0.0f;
    const float overdriveLevelDb = parameters.getRawParameterValue ("overdriveLevel")->load();
    overdriveDriveSmoother.setTargetValue (juce::Decibels::decibelsToGain (overdriveDriveDb));
    overdriveToneSmoother.setTargetValue (std::exp (-juce::MathConstants<float>::twoPi
        * overdriveToneHz / static_cast<float> (processingSampleRate)));
    overdriveMixSmoother.setTargetValue (overdriveMix);
    overdriveLevelSmoother.setTargetValue (juce::Decibels::decibelsToGain (overdriveLevelDb));
    const bool distortionEnabled = parameters.getRawParameterValue ("distortionEnabled")->load() > 0.5f;
    const float distortionDriveDb = parameters.getRawParameterValue ("distortionDrive")->load();
    const float distortionShape = parameters.getRawParameterValue ("distortionShape")->load() * 0.01f;
    const float distortionToneHz = parameters.getRawParameterValue ("distortionTone")->load();
    const float distortionMix = distortionEnabled ? parameters.getRawParameterValue ("distortionMix")->load() * 0.01f : 0.0f;
    const float distortionLevelDb = parameters.getRawParameterValue ("distortionLevel")->load();
    distortionDriveSmoother.setTargetValue (juce::Decibels::decibelsToGain (distortionDriveDb));
    distortionShapeSmoother.setTargetValue (distortionShape);
    distortionToneSmoother.setTargetValue (std::exp (-juce::MathConstants<float>::twoPi
        * distortionToneHz / static_cast<float> (processingSampleRate)));
    distortionMixSmoother.setTargetValue (distortionMix);
    distortionLevelSmoother.setTargetValue (juce::Decibels::decibelsToGain (distortionLevelDb));
    const bool fuzzEnabled = parameters.getRawParameterValue ("fuzzEnabled")->load() > 0.5f;
    const float fuzzDriveDb = parameters.getRawParameterValue ("fuzzDrive")->load();
    const float fuzzBias = parameters.getRawParameterValue ("fuzzBias")->load() * 0.01f;
    const float fuzzToneHz = parameters.getRawParameterValue ("fuzzTone")->load();
    const float fuzzMix = fuzzEnabled ? parameters.getRawParameterValue ("fuzzMix")->load() * 0.01f : 0.0f;
    const float fuzzLevelDb = parameters.getRawParameterValue ("fuzzLevel")->load();
    fuzzDriveSmoother.setTargetValue (juce::Decibels::decibelsToGain (fuzzDriveDb));
    fuzzBiasSmoother.setTargetValue (fuzzBias);
    fuzzToneSmoother.setTargetValue (std::exp (-juce::MathConstants<float>::twoPi
        * fuzzToneHz / static_cast<float> (processingSampleRate)));
    fuzzMixSmoother.setTargetValue (fuzzMix);
    fuzzLevelSmoother.setTargetValue (juce::Decibels::decibelsToGain (fuzzLevelDb));
    const bool saturationEnabled = parameters.getRawParameterValue ("saturationEnabled")->load() > 0.5f;
    const float saturationDriveDb = parameters.getRawParameterValue ("saturationDrive")->load();
    const float saturationWarmth = parameters.getRawParameterValue ("saturationWarmth")->load() * 0.01f;
    const float saturationMix = saturationEnabled ? parameters.getRawParameterValue ("saturationMix")->load() * 0.01f : 0.0f;
    const float saturationLevelDb = parameters.getRawParameterValue ("saturationLevel")->load();
    const bool exciterEnabled = parameters.getRawParameterValue ("exciterEnabled")->load() > 0.5f;
    const float exciterCutoff = parameters.getRawParameterValue ("exciterCutoff")->load();
    const float exciterDriveDb = parameters.getRawParameterValue ("exciterDrive")->load();
    const float exciterWarmth = parameters.getRawParameterValue ("exciterWarmth")->load() * 0.01f;
    const float exciterMix = exciterEnabled ? parameters.getRawParameterValue ("exciterMix")->load() * 0.01f : 0.0f;
    const float exciterLevelDb = parameters.getRawParameterValue ("exciterLevel")->load();
    exciterCutoffSmoother.setTargetValue (std::exp (-juce::MathConstants<float>::twoPi
        * exciterCutoff / static_cast<float> (processingSampleRate)));
    exciterDriveSmoother.setTargetValue (juce::Decibels::decibelsToGain (exciterDriveDb));
    exciterWarmthSmoother.setTargetValue (exciterWarmth);
    exciterMixSmoother.setTargetValue (exciterMix);
    exciterLevelSmoother.setTargetValue (juce::Decibels::decibelsToGain (exciterLevelDb));
    const bool chorusEnabled = parameters.getRawParameterValue ("chorusEnabled")->load() > 0.5f;
    const float chorusRate = parameters.getRawParameterValue ("chorusRate")->load();
    const float chorusDepth = parameters.getRawParameterValue ("chorusDepth")->load() * 0.01f;
    const float chorusDelay = parameters.getRawParameterValue ("chorusDelay")->load();
    const float chorusMix = chorusEnabled ? parameters.getRawParameterValue ("chorusMix")->load() * 0.01f : 0.0f;
    const float chorusWidth = parameters.getRawParameterValue ("chorusWidth")->load() * 0.01f;
    const bool flangerEnabled = parameters.getRawParameterValue ("flangerEnabled")->load() > 0.5f;
    const float flangerRate = parameters.getRawParameterValue ("flangerRate")->load();
    const float flangerDepth = parameters.getRawParameterValue ("flangerDepth")->load();
    const float flangerManual = parameters.getRawParameterValue ("flangerManual")->load();
    const float flangerFeedback = flangerEnabled ? parameters.getRawParameterValue ("flangerFeedback")->load() * 0.01f : 0.0f;
    const float flangerMix = flangerEnabled ? parameters.getRawParameterValue ("flangerMix")->load() * 0.01f : 0.0f;
    flangerRateSmoother.setTargetValue (flangerRate);
    flangerDepthSmoother.setTargetValue (flangerDepth);
    flangerManualSmoother.setTargetValue (flangerManual);
    flangerFeedbackSmoother.setTargetValue (flangerFeedback);
    flangerMixSmoother.setTargetValue (flangerMix);
    const bool phaserEnabled = parameters.getRawParameterValue ("phaserEnabled")->load() > 0.5f;
    const float phaserRate = parameters.getRawParameterValue ("phaserRate")->load();
    const float phaserDepth = parameters.getRawParameterValue ("phaserDepth")->load() * 0.01f;
    const float phaserCentre = parameters.getRawParameterValue ("phaserCentre")->load();
    const float phaserFeedback = phaserEnabled ? parameters.getRawParameterValue ("phaserFeedback")->load() * 0.01f : 0.0f;
    const float phaserMix = phaserEnabled ? parameters.getRawParameterValue ("phaserMix")->load() * 0.01f : 0.0f;
    phaserRateSmoother.setTargetValue (phaserRate);
    phaserDepthSmoother.setTargetValue (phaserDepth);
    phaserCentreSmoother.setTargetValue (phaserCentre);
    phaserFeedbackSmoother.setTargetValue (phaserFeedback);
    phaserMixSmoother.setTargetValue (phaserMix);
    const bool tremoloEnabled = parameters.getRawParameterValue ("tremoloEnabled")->load() > 0.5f;
    const float tremoloRate = parameters.getRawParameterValue ("tremoloRate")->load();
    const float tremoloDepth = tremoloEnabled ? parameters.getRawParameterValue ("tremoloDepth")->load() * 0.01f : 0.0f;
    const float tremoloShape = parameters.getRawParameterValue ("tremoloShape")->load();
    const float tremoloStereo = parameters.getRawParameterValue ("tremoloStereo")->load() * 0.01f;
    const float tremoloMix = tremoloEnabled ? parameters.getRawParameterValue ("tremoloMix")->load() * 0.01f : 0.0f;
    tremoloRateSmoother.setTargetValue (tremoloRate);
    tremoloDepthSmoother.setTargetValue (tremoloDepth);
    tremoloShapeSmoother.setTargetValue (tremoloShape);
    tremoloStereoSmoother.setTargetValue (tremoloStereo);
    tremoloMixSmoother.setTargetValue (tremoloMix);
    const bool vibratoEnabled = parameters.getRawParameterValue ("vibratoEnabled")->load() > 0.5f;
    const float vibratoRate = parameters.getRawParameterValue ("vibratoRate")->load();
    const float vibratoDepth = vibratoEnabled ? parameters.getRawParameterValue ("vibratoDepth")->load() : 0.0f;
    const float vibratoStereo = parameters.getRawParameterValue ("vibratoStereo")->load() * 0.01f;
    const float vibratoMix = vibratoEnabled ? parameters.getRawParameterValue ("vibratoMix")->load() * 0.01f : 0.0f;
    vibratoRateSmoother.setTargetValue (vibratoRate);
    vibratoDepthSmoother.setTargetValue (vibratoDepth);
    vibratoStereoSmoother.setTargetValue (vibratoStereo);
    vibratoMixSmoother.setTargetValue (vibratoMix);
    const bool tapeWowEnabled = parameters.getRawParameterValue ("tapeWowEnabled")->load() > 0.5f;
    tapeWowRateSmoother.setTargetValue (parameters.getRawParameterValue ("tapeWowRate")->load());
    tapeWowDepthSmoother.setTargetValue (tapeWowEnabled ? parameters.getRawParameterValue ("tapeWowDepth")->load() : 0.0f);
    tapeFlutterRateSmoother.setTargetValue (parameters.getRawParameterValue ("tapeFlutterRate")->load());
    tapeFlutterDepthSmoother.setTargetValue (tapeWowEnabled ? parameters.getRawParameterValue ("tapeFlutterDepth")->load() : 0.0f);
    tapeWowStereoSmoother.setTargetValue (parameters.getRawParameterValue ("tapeWowStereo")->load() * 0.01f);
    tapeWowMixSmoother.setTargetValue (tapeWowEnabled ? parameters.getRawParameterValue ("tapeWowMix")->load() * 0.01f : 0.0f);
    const bool ringModEnabled = parameters.getRawParameterValue ("ringModEnabled")->load() > 0.5f;
    const float ringModRate = parameters.getRawParameterValue ("ringModRate")->load();
    const float ringModStereo = parameters.getRawParameterValue ("ringModStereo")->load() * 0.01f;
    const float ringModMix = ringModEnabled ? parameters.getRawParameterValue ("ringModMix")->load() * 0.01f : 0.0f;
    ringModRateSmoother.setTargetValue (ringModRate);
    ringModStereoSmoother.setTargetValue (ringModStereo);
    ringModMixSmoother.setTargetValue (ringModMix);
    deEsserFrequencySmoother.setTargetValue (parameters.getRawParameterValue ("deEsserFrequency")->load());
    deEsserThresholdSmoother.setTargetValue (parameters.getRawParameterValue ("deEsserThreshold")->load());
    deEsserAmountSmoother.setTargetValue (parameters.getRawParameterValue ("deEsserAmount")->load());
    deEsserMixSmoother.setTargetValue (parameters.getRawParameterValue ("deEsserEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    autoWahBaseSmoother.setTargetValue (parameters.getRawParameterValue ("autoWahBase")->load());
    autoWahRangeSmoother.setTargetValue (parameters.getRawParameterValue ("autoWahRange")->load());
    autoWahSensitivitySmoother.setTargetValue (parameters.getRawParameterValue ("autoWahSensitivity")->load());
    autoWahResonanceSmoother.setTargetValue (parameters.getRawParameterValue ("autoWahResonance")->load());
    autoWahMixSmoother.setTargetValue (parameters.getRawParameterValue ("autoWahEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("autoWahMix")->load() * 0.01f : 0.0f);
    autoPanRateSmoother.setTargetValue (parameters.getRawParameterValue ("autoPanRate")->load());
    autoPanDepthSmoother.setTargetValue (parameters.getRawParameterValue ("autoPanDepth")->load());
    autoPanPhaseSmoother.setTargetValue (parameters.getRawParameterValue ("autoPanPhase")->load());
    autoPanMixSmoother.setTargetValue (parameters.getRawParameterValue ("autoPanEnabled")->load() > 0.5f ? parameters.getRawParameterValue ("autoPanMix")->load() * 0.01f : 0.0f);
    const bool delayEnabled = parameters.getRawParameterValue ("delayEnabled")->load() > 0.5f;
    const float delayTime = parameters.getRawParameterValue ("delayTime")->load();
    const float delayFeedback = delayEnabled ? parameters.getRawParameterValue ("delayFeedback")->load() * 0.01f : 0.0f;
    const float delayTone = parameters.getRawParameterValue ("delayTone")->load();
    const float delayMix = delayEnabled ? parameters.getRawParameterValue ("delayMix")->load() * 0.01f : 0.0f;
    const bool delayPingPong = parameters.getRawParameterValue ("delayPingPong")->load() > 0.5f;
    const bool reverbEnabled = parameters.getRawParameterValue ("reverbEnabled")->load() > 0.5f;
    const float reverbDecay = parameters.getRawParameterValue ("reverbDecay")->load();
    const float reverbDamping = parameters.getRawParameterValue ("reverbDamping")->load() * 0.01f;
    const float reverbWidth = parameters.getRawParameterValue ("reverbWidth")->load() * 0.01f;
    const float reverbMix = reverbEnabled ? parameters.getRawParameterValue ("reverbMix")->load() * 0.01f : 0.0f;
    const bool plateEnabled = parameters.getRawParameterValue ("plateEnabled")->load() > 0.5f;
    const float plateDecay = parameters.getRawParameterValue ("plateDecay")->load();
    const float plateDamping = parameters.getRawParameterValue ("plateDamping")->load() * 0.01f;
    const float plateWidth = parameters.getRawParameterValue ("plateWidth")->load() * 0.01f;
    const float plateMix = plateEnabled ? parameters.getRawParameterValue ("plateMix")->load() * 0.01f : 0.0f;
    const bool hallEnabled = parameters.getRawParameterValue ("hallEnabled")->load() > 0.5f;
    const float hallDecay = parameters.getRawParameterValue ("hallDecay")->load();
    const float hallDamping = parameters.getRawParameterValue ("hallDamping")->load() * 0.01f;
    const float hallWidth = parameters.getRawParameterValue ("hallWidth")->load() * 0.01f;
    const float hallMix = hallEnabled ? parameters.getRawParameterValue ("hallMix")->load() * 0.01f : 0.0f;
    const bool eqEnabled = parameters.getRawParameterValue ("eqEnabled")->load() > 0.5f;
    const float eqLowGain = parameters.getRawParameterValue ("eqLowGain")->load();
    const float eqMidGain = parameters.getRawParameterValue ("eqMidGain")->load();
    const float eqHighGain = parameters.getRawParameterValue ("eqHighGain")->load();
    const float eqLowFrequency = parameters.getRawParameterValue ("eqLowFrequency")->load();
    const float eqMidFrequency = parameters.getRawParameterValue ("eqMidFrequency")->load();
    const float eqHighFrequency = parameters.getRawParameterValue ("eqHighFrequency")->load();
    const float eqLowQ = parameters.getRawParameterValue ("eqLowQ")->load();
    const float eqMidQ = parameters.getRawParameterValue ("eqMidQ")->load();
    const float eqHighQ = parameters.getRawParameterValue ("eqHighQ")->load();
    eqMixSmoother.setTargetValue (eqEnabled ? 1.0f : 0.0f);
    eqCoefficients[0] = gbdv::dsp::makePeakingEq (static_cast<float>(processingSampleRate), eqLowFrequency, eqLowQ, eqLowGain);
    eqCoefficients[1] = gbdv::dsp::makePeakingEq (static_cast<float>(processingSampleRate), eqMidFrequency, eqMidQ, eqMidGain);
    eqCoefficients[2] = gbdv::dsp::makePeakingEq (static_cast<float>(processingSampleRate), eqHighFrequency, eqHighQ, eqHighGain);
    const bool shelfEnabled = parameters.getRawParameterValue ("shelfEqEnabled")->load() > 0.5f;
    const float lowShelfFrequency = parameters.getRawParameterValue ("lowShelfFrequency")->load();
    const float lowShelfGain = parameters.getRawParameterValue ("lowShelfGain")->load();
    const float lowShelfSlope = parameters.getRawParameterValue ("lowShelfSlope")->load();
    const float highShelfFrequency = parameters.getRawParameterValue ("highShelfFrequency")->load();
    const float highShelfGain = parameters.getRawParameterValue ("highShelfGain")->load();
    const float highShelfSlope = parameters.getRawParameterValue ("highShelfSlope")->load();
    shelfMixSmoother.setTargetValue (shelfEnabled ? 1.0f : 0.0f);
    shelfCoefficients[0] = gbdv::dsp::makeLowShelf (static_cast<float>(processingSampleRate), lowShelfFrequency, lowShelfSlope, lowShelfGain);
    shelfCoefficients[1] = gbdv::dsp::makeHighShelf (static_cast<float>(processingSampleRate), highShelfFrequency, highShelfSlope, highShelfGain);
    const bool highpassEnabled = parameters.getRawParameterValue ("highpassEnabled")->load() > 0.5f;
    const float highpassCutoff = parameters.getRawParameterValue ("highpassCutoff")->load();
    highpassCoefficientSmoother.setTargetValue (gbdv::dsp::onePoleLowpassCoefficient (highpassCutoff, static_cast<float>(processingSampleRate)));
    highpassMixSmoother.setTargetValue (highpassEnabled ? 1.0f : 0.0f);
    const bool lowpassEnabled = parameters.getRawParameterValue ("lowpassEnabled")->load() > 0.5f;
    const float lowpassCutoff = parameters.getRawParameterValue ("lowpassCutoff")->load();
    lowpassCoefficientSmoother.setTargetValue (gbdv::dsp::onePoleLowpassCoefficient (lowpassCutoff, static_cast<float>(processingSampleRate)));
    lowpassMixSmoother.setTargetValue (lowpassEnabled ? 1.0f : 0.0f);
    steepHighpassCoefficients = gbdv::dsp::makeButterworthHighPass (static_cast<float> (processingSampleRate), parameters.getRawParameterValue ("steepHighpassCutoff")->load());
    steepLowpassCoefficients = gbdv::dsp::makeButterworthLowPass (static_cast<float> (processingSampleRate), parameters.getRawParameterValue ("steepLowpassCutoff")->load());
    steepHighpassMixSmoother.setTargetValue (parameters.getRawParameterValue ("steepHighpassEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    steepLowpassMixSmoother.setTargetValue (parameters.getRawParameterValue ("steepLowpassEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    const bool notchEnabled = parameters.getRawParameterValue ("notchEnabled")->load() > 0.5f;
    const float notchFrequency = parameters.getRawParameterValue ("notchFrequency")->load();
    const float notchQ = parameters.getRawParameterValue ("notchQ")->load();
    notchMixSmoother.setTargetValue (notchEnabled ? 1.0f : 0.0f);
    notchCoefficients = gbdv::dsp::makeNotchEq (static_cast<float> (processingSampleRate), notchFrequency, notchQ);
    tiltAmountSmoother.setTargetValue (parameters.getRawParameterValue ("tiltAmount")->load());
    tiltMixSmoother.setTargetValue (parameters.getRawParameterValue ("tiltEnabled")->load() > 0.5f ? 1.0f : 0.0f);
    reverbDecaySmoother.setTargetValue (reverbDecay);
    reverbDampingSmoother.setTargetValue (reverbDamping);
    reverbWidthSmoother.setTargetValue (reverbWidth);
    reverbMixSmoother.setTargetValue (reverbMix);
    plateDecaySmoother.setTargetValue (plateDecay);
    plateDampingSmoother.setTargetValue (plateDamping);
    plateWidthSmoother.setTargetValue (plateWidth);
    plateMixSmoother.setTargetValue (plateMix);
    hallDecaySmoother.setTargetValue (hallDecay);
    hallDampingSmoother.setTargetValue (hallDamping);
    hallWidthSmoother.setTargetValue (hallWidth);
    hallMixSmoother.setTargetValue (hallMix);
    delayTimeSmoother.setTargetValue (delayTime);
    delayFeedbackSmoother.setTargetValue (delayFeedback);
    delayToneSmoother.setTargetValue (delayTone);
    delayMixSmoother.setTargetValue (delayMix);
    chorusRateSmoother.setTargetValue (chorusRate);
    chorusDepthSmoother.setTargetValue (chorusDepth);
    chorusDelaySmoother.setTargetValue (chorusDelay);
    chorusMixSmoother.setTargetValue (chorusMix);
    chorusWidthSmoother.setTargetValue (chorusWidth);
    saturationDriveSmoother.setTargetValue (juce::Decibels::decibelsToGain (saturationDriveDb));
    saturationWarmthSmoother.setTargetValue (saturationWarmth);
    saturationMixSmoother.setTargetValue (saturationMix);
    saturationLevelSmoother.setTargetValue (juce::Decibels::decibelsToGain (saturationLevelDb));
    const float compAttackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * compAttackMs * 0.001));
    const float compReleaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * compReleaseMs * 0.001));
    const float deEsserAttackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.001));
    const float deEsserReleaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.080));
    const float autoWahAttackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.005));
    const float autoWahReleaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * 0.120));

    const int channels = juce::jmin (2, getTotalNumInputChannels(), getTotalNumOutputChannels(), buffer.getNumChannels());
    const int samples = buffer.getNumSamples();
    float* data[2] = { nullptr, nullptr };
    for (int ch = 0; ch < channels; ++ch) data[ch] = buffer.getWritePointer (ch);

    // Advance block-rate reverb controls by the complete block length.
    // Calling getNextValue() only once per block would make the 50 ms ramps
    // depend on host block size and run far too slowly at normal buffer sizes.
    reverbDecaySmoother.skip (samples);
    reverbDampingSmoother.skip (samples);
    reverbWidthSmoother.skip (samples);
    juce::Reverb::Parameters reverbParameters;
    const float blockDecaySeconds = reverbDecaySmoother.getCurrentValue();
    reverbParameters.roomSize = juce::jlimit (0.15f, 0.95f, 0.18f + 0.76f * (blockDecaySeconds / 12.0f));
    reverbParameters.damping = juce::jlimit (0.0f, 1.0f, reverbDampingSmoother.getCurrentValue());
    reverbParameters.wetLevel = 1.0f;
    reverbParameters.dryLevel = 0.0f;
    reverbParameters.width = juce::jlimit (0.0f, 1.0f, reverbWidthSmoother.getCurrentValue());
    reverbParameters.freezeMode = 0.0f;
    reverb.setParameters (reverbParameters);
    plateDecaySmoother.skip (samples);
    plateDampingSmoother.skip (samples);
    plateWidthSmoother.skip (samples);
    hallDecaySmoother.skip (samples);
    hallDampingSmoother.skip (samples);
    hallWidthSmoother.skip (samples);
    // Attack/release time constants are evaluated once per block, not exp()'d per sample.
    multibandAttackSmoother.skip (samples);
    multibandReleaseSmoother.skip (samples);
    const float multibandAttackCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * multibandAttackSmoother.getCurrentValue() * 0.001f));
    const float multibandReleaseCoeff = 1.0f - std::exp (-1.0f / static_cast<float> (processingSampleRate * multibandReleaseSmoother.getCurrentValue() * 0.001f));
    const float rotarySplitCoeff = gbdv::dsp::onePoleLowpassCoefficient (700.0f, static_cast<float> (processingSampleRate));

    // Legacy APVTS effects remain authoritative while enabled. Mask their matching
    // chain nodes so a transitional project cannot process the same effect twice.
    std::uint32_t legacyEnabledMask = 0u;
    const auto maskLegacy = [&legacyEnabledMask] (gbdv::chain::EffectType type, bool enabled)
    {
        if (enabled)
        {
            const auto bit = static_cast<unsigned> (type);
            if (bit < 32u) legacyEnabledMask |= (std::uint32_t { 1 } << bit);
        }
    };
    using ChainEffect = gbdv::chain::EffectType;
    maskLegacy (ChainEffect::Overdrive, overdriveEnabled);
    maskLegacy (ChainEffect::Distortion, distortionEnabled);
    maskLegacy (ChainEffect::Fuzz, fuzzEnabled);
    maskLegacy (ChainEffect::Saturation, saturationEnabled);
    maskLegacy (ChainEffect::Chorus, chorusEnabled);
    maskLegacy (ChainEffect::Flanger, flangerEnabled);
    maskLegacy (ChainEffect::Phaser, phaserEnabled);
    maskLegacy (ChainEffect::Tremolo, tremoloEnabled);
    maskLegacy (ChainEffect::Vibrato, vibratoEnabled);
    maskLegacy (ChainEffect::Compressor, compEnabled);
    maskLegacy (ChainEffect::Limiter, limiterEnabled);
    maskLegacy (ChainEffect::Expander, expanderEnabled);
    maskLegacy (ChainEffect::ParametricEQ, eqEnabled);
    maskLegacy (ChainEffect::RingModulator, ringModEnabled);
    maskLegacy (ChainEffect::Bitcrusher, parameters.getRawParameterValue ("bitcrusherEnabled")->load() > 0.5f);
    maskLegacy (ChainEffect::StereoWidener, parameters.getRawParameterValue ("stereoWidenerEnabled")->load() > 0.5f);
    maskLegacy (ChainEffect::BassMono, parameters.getRawParameterValue ("bassMonoEnabled")->load() > 0.5f);

    driveChainDSP.beginBlock();
    // Input trim -> polarity -> 3-band EQ -> gate -> expander -> compressor -> drive -> modulation -> delay -> reverb -> master -> limiter -> balance.
    for (int i = 0; i < samples; ++i)
    {
        const float input = inputGainSmoother.getNextValue();
        const float polarity = polaritySmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            // Prevent invalid host/input samples from poisoning detectors and smoother state.
            const float gainedSample = data[ch][i] * input * polarity;
            // Keep extreme but finite host samples from overflowing linked detectors.
            data[ch][i] = std::isfinite (gainedSample)
                ? juce::jlimit (-64.0f, 64.0f, gainedSample) : 0.0f;
        }

        const float eqMix = eqMixSmoother.getNextValue();
        if (eqMix > 0.00001f)
        {
            for (int ch = 0; ch < channels; ++ch)
            {
                float eqSample = data[ch][i];
                for (int band = 0; band < 3; ++band)
                    eqSample = gbdv::dsp::processBiquad (eqSample, eqCoefficients[static_cast<size_t>(band)], eqStates[static_cast<size_t>(ch)][static_cast<size_t>(band)]);
                data[ch][i] += eqMix * (eqSample - data[ch][i]);
            }
        }
        const float shelfMix = shelfMixSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto channel = static_cast<size_t> (ch);
            const float dry = data[ch][i];
            float wet = gbdv::dsp::processBiquad (dry, shelfCoefficients[0], shelfStates[channel][0]);
            wet = gbdv::dsp::processBiquad (wet, shelfCoefficients[1], shelfStates[channel][1]);
            data[ch][i] = dry + shelfMix * (wet - dry);
        }
        const float highpassMix = highpassMixSmoother.getNextValue();
        const float highpassCoefficient = highpassCoefficientSmoother.getNextValue();
        // Keep filter state warm while bypassed so enabling it does not expose a stale transient.
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const float low = gbdv::dsp::onePoleLowpassSample (dry, highpassCoefficient, highpassLowpassState[static_cast<size_t>(ch)]);
            const float high = dry - low;
            data[ch][i] = std::isfinite(high) ? dry + highpassMix * (high - dry) : 0.0f;
        }
        const float lowpassMix = lowpassMixSmoother.getNextValue();
        const float lowpassCoefficient = lowpassCoefficientSmoother.getNextValue();
        // Track the filter continuously, including bypass, for click-reduced re-engagement.
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const float low = gbdv::dsp::onePoleLowpassSample (dry, lowpassCoefficient, lowpassState[static_cast<size_t>(ch)]);
            data[ch][i] = std::isfinite (low) ? dry + lowpassMix * (low - dry) : 0.0f;
        }
        const float steepHighpassMix = steepHighpassMixSmoother.getNextValue();
        const float steepLowpassMix = steepLowpassMixSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto c = static_cast<size_t> (ch);
            const float dry = data[ch][i];
            const float hp = gbdv::dsp::processBiquad (dry, steepHighpassCoefficients, steepHighpassStates[c]);
            const float hpBlend = dry + steepHighpassMix * (hp - dry);
            const float lp = gbdv::dsp::processBiquad (hpBlend, steepLowpassCoefficients, steepLowpassStates[c]);
            data[ch][i] = std::isfinite (lp) ? hpBlend + steepLowpassMix * (lp - hpBlend) : 0.0f;
        }
        const float notchMix = notchMixSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const float wet = gbdv::dsp::processBiquad (dry, notchCoefficients, notchStates[static_cast<size_t> (ch)]);
            data[ch][i] = std::isfinite (wet) ? dry + notchMix * (wet - dry) : 0.0f;
        }
        const float tilt = tiltAmountSmoother.getNextValue(), tiltMix = tiltMixSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto c = static_cast<size_t> (ch);
            const float dry = data[ch][i];
            const float low = gbdv::dsp::onePoleLowpassSample (dry, tiltPivotCoefficient, tiltLowState[c]);
            const float wet = gbdv::dsp::tiltEqSample (dry, low, tilt);
            data[ch][i] = dry + tiltMix * (wet - dry);
        }
        float detector = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            detector = juce::jmax (detector, std::abs (data[ch][i]));
        const float gateCoeff = detector > gateEnvelope ? gateAttackCoeff : gateReleaseCoeff;
        gateEnvelope += gateCoeff * (detector - gateEnvelope);
        if (gateEnabled)
        {
            if (gateEnvelope >= gateOpen) gateIsOpen = true;
            else if (gateEnvelope <= gateClose) gateIsOpen = false;
        }
        else gateIsOpen = true;
        const float gateTarget = gateIsOpen ? 1.0f : 0.0f;
        const float gateGainCoeff = gateTarget > gateGain ? gateGainAttackCoeff : gateGainReleaseCoeff;
        gateGain += gateGainCoeff * (gateTarget - gateGain);
        for (int ch = 0; ch < channels; ++ch)
            data[ch][i] *= gateGain;

        float expanderDetector = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            expanderDetector = juce::jmax (expanderDetector, std::abs (data[ch][i]));
        const float expanderDetectorCoeff = expanderDetector > expanderEnvelope
            ? expanderDetectorAttackCoeff : expanderDetectorReleaseCoeff;
        expanderEnvelope += expanderDetectorCoeff * (expanderDetector - expanderEnvelope);
        float targetExpanderGain = 1.0f;
        if (expanderEnabled && expanderEnvelope > 1.0e-9f)
        {
            const float levelDb = juce::Decibels::gainToDecibels (expanderEnvelope, -180.0f);
            if (levelDb < expanderThreshold)
                targetExpanderGain = juce::Decibels::decibelsToGain (
                    gbdv::dsp::expanderGainDb (levelDb, expanderThreshold, expanderRatio, expanderRange));
        }
        else if (expanderEnabled)
            targetExpanderGain = juce::Decibels::decibelsToGain (-expanderRange);
        const float expanderGainCoeff = targetExpanderGain < expanderGain
            ? expanderGainAttackCoeff : expanderGainReleaseCoeff;
        expanderGain += expanderGainCoeff * (targetExpanderGain - expanderGain);
        for (int ch = 0; ch < channels; ++ch)
            data[ch][i] *= expanderGain;

        // Linked fast/slow envelopes identify attacks and decays; one gain is shared
        // by both channels to preserve the stereo image. No callback allocation.
        float transientDetector = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            transientDetector = juce::jmax (transientDetector, std::abs (data[ch][i]));
        const float fastCoeff = transientDetector > transientFastEnvelope ? transientFastAttackCoeff : transientFastReleaseCoeff;
        const float slowCoeff = transientDetector > transientSlowEnvelope ? transientSlowAttackCoeff : transientSlowReleaseCoeff;
        transientFastEnvelope += fastCoeff * (transientDetector - transientFastEnvelope);
        transientSlowEnvelope += slowCoeff * (transientDetector - transientSlowEnvelope);
        const float attackValue = transientAttackSmoother.getNextValue();
        const float sustainValue = transientSustainSmoother.getNextValue();
        const float transientMix = transientMixSmoother.getNextValue();
        const float transientGain = juce::Decibels::decibelsToGain (
            gbdv::dsp::transientShaperGainDb (transientFastEnvelope, transientSlowEnvelope, attackValue, sustainValue));
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const float shaped = dry * transientGain;
            const float output = dry + transientMix * (shaped - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }

        const float crushBits = bitcrusherBitsSmoother.getNextValue();
        const int crushRate = juce::jlimit (1, 32, juce::roundToInt (bitcrusherRateSmoother.getNextValue()));
        const float crushMix = bitcrusherMixSmoother.getNextValue();
        if (bitcrusherCounter <= 0)
        {
            for (int ch = 0; ch < channels; ++ch) bitcrusherHeld[static_cast<size_t> (ch)] = gbdv::dsp::bitcrusherQuantize (data[ch][i], crushBits);
            bitcrusherCounter = crushRate;
        }
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const float output = dry + crushMix * (bitcrusherHeld[static_cast<size_t> (ch)] - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }
        --bitcrusherCounter;

        float autoFilterDetector = 0.0f;
        for (int ch = 0; ch < channels; ++ch) autoFilterDetector = juce::jmax (autoFilterDetector, std::abs (data[ch][i]));
        const float autoEnvCoeff = autoFilterDetector > autoFilterEnvelope ? autoFilterEnvelopeAttack : autoFilterEnvelopeRelease;
        autoFilterEnvelope += autoEnvCoeff * (autoFilterDetector - autoFilterEnvelope);
        const float baseCutoff = autoFilterCutoffSmoother.getNextValue(), rate = autoFilterRateSmoother.getNextValue();
        const float depth = autoFilterDepthSmoother.getNextValue(), envAmount = autoFilterEnvelopeAmountSmoother.getNextValue();
        const float autoFilterMixValue = autoFilterMixSmoother.getNextValue();
        const float autoFilterLfoValue = std::sin (static_cast<float> (autoFilterPhase));
        const float env = std::clamp (autoFilterEnvelope * 2.0f, 0.0f, 1.0f);
        const float cutoff = gbdv::dsp::autoFilterCutoffHz (baseCutoff, autoFilterLfoValue, env, depth, envAmount, static_cast<float> (processingSampleRate));
        const float autoFilterCoefficient = gbdv::dsp::onePoleLowpassCoefficient (cutoff, static_cast<float> (processingSampleRate));
        autoFilterPhase += juce::MathConstants<double>::twoPi * static_cast<double> (rate) / processingSampleRate;
        if (autoFilterPhase >= juce::MathConstants<double>::twoPi) autoFilterPhase -= juce::MathConstants<double>::twoPi;
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto channel = static_cast<size_t> (ch);
            const float dry = data[ch][i];
            const float first = gbdv::dsp::onePoleLowpassSample (dry, autoFilterCoefficient, autoFilterState1[channel]);
            const float second = gbdv::dsp::onePoleLowpassSample (first, autoFilterCoefficient, autoFilterState2[channel]);
            const float output = dry + autoFilterMixValue * (second - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }

        // Envelope-controlled TPT state-variable Auto-Wah, with linked mono/stereo detection.
        const float wahBase = autoWahBaseSmoother.getNextValue(), wahRange = autoWahRangeSmoother.getNextValue();
        const float wahSensitivity = autoWahSensitivitySmoother.getNextValue() * 0.01f;
        const float wahQ = autoWahResonanceSmoother.getNextValue(), wahMix = autoWahMixSmoother.getNextValue();
        float wahDetector = 0.0f;
        for (int ch = 0; ch < channels; ++ch) wahDetector = juce::jmax (wahDetector, std::abs (data[ch][i]));
        autoWahEnvelope += (wahDetector > autoWahEnvelope ? autoWahAttackCoeff : autoWahReleaseCoeff) * (wahDetector - autoWahEnvelope);
        const float wahControl = std::clamp (autoWahEnvelope * (1.0f + wahSensitivity * 7.0f), 0.0f, 1.0f);
        const float wahCutoff = wahBase * std::pow (2.0f, wahControl * wahRange);
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto channel = static_cast<size_t> (ch);
            const float dry = data[ch][i];
            const float wet = gbdv::dsp::autoWahBandpassSample (dry, wahCutoff, wahQ, static_cast<float> (processingSampleRate), autoWahIntegrator1[channel], autoWahIntegrator2[channel]);
            const float output = dry + wahMix * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }

        // Split-band de-esser: linked high-frequency detection, attenuation only on the high band.
        const float deFrequency = deEsserFrequencySmoother.getNextValue();
        const float deThreshold = deEsserThresholdSmoother.getNextValue();
        const float deAmount = deEsserAmountSmoother.getNextValue();
        const float deMix = deEsserMixSmoother.getNextValue();
        const float deCoefficient = gbdv::dsp::onePoleLowpassCoefficient (deFrequency, static_cast<float> (processingSampleRate));
        float deDetector = 0.0f;
        std::array<float, 2> deHighBand { 0.0f, 0.0f };
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto channel = static_cast<size_t> (ch);
            const float cleanInput = std::isfinite (data[ch][i]) ? data[ch][i] : 0.0f;
            deEsserLowState[channel] += deCoefficient * (cleanInput - deEsserLowState[channel]);
            deHighBand[channel] = cleanInput - deEsserLowState[channel];
            deDetector = juce::jmax (deDetector, std::abs (deHighBand[channel]));
        }
        deEsserEnvelope += (deDetector > deEsserEnvelope ? deEsserAttackCoeff : deEsserReleaseCoeff) * (deDetector - deEsserEnvelope);
        const float deGain = gbdv::dsp::deEsserGain (deEsserEnvelope, deThreshold, deAmount);
        for (int ch = 0; ch < channels; ++ch)
        {
            const float cleanInput = std::isfinite (data[ch][i]) ? data[ch][i] : 0.0f;
            const float output = cleanInput - deMix * deHighBand[static_cast<size_t> (ch)] * (1.0f - deGain);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }

        float compDetector = 0.0f;
        for (int ch = 0; ch < channels; ++ch)
            compDetector = juce::jmax (compDetector, std::abs (data[ch][i]));
        const float compCoeff = compDetector > compressorEnvelope ? compAttackCoeff : compReleaseCoeff;
        compressorEnvelope += compCoeff * (compDetector - compressorEnvelope);

        float targetCompGain = 1.0f;
        if (compEnabled && compressorEnvelope > 1.0e-9f)
        {
            const float levelDb = juce::Decibels::gainToDecibels (compressorEnvelope, -180.0f);
            const float overDb = levelDb - compThreshold;
            // Shared, unit-tested 6 dB soft-knee transfer curve.
            const float gainReductionDb = gbdv::dsp::compressorGainReductionDb (overDb, compRatio, 6.0f);
            targetCompGain = juce::Decibels::decibelsToGain (-gainReductionDb);
        }
        // The envelope follower already applies the user-selected attack/release.
        // Smoothing this gain with the same coefficients a second time doubled the
        // effective response times and made compressor timing inaccurate.
        compressorGain = targetCompGain;
        const float compressorMix = compressorMixSmoother.getNextValue();
        const float makeup = compressorMakeupSmoother.getNextValue();
        // Blend the complete compressed path (gain reduction + makeup) against dry.
        // This keeps bypass exactly unity and prevents two independent ramps from
        // producing a temporary level bump when the compressor is toggled.
        const float wetCompressorGain = compressorGain * makeup;
        const float effectiveCompressorGain = 1.0f + compressorMix * (wetCompressorGain - 1.0f);
        for (int ch = 0; ch < channels; ++ch) data[ch][i] *= effectiveCompressorGain;

        // Three-band linked compressor. Complementary one-pole splits sum back to input;
        // each band has an independent linked stereo envelope and gain reduction.
        const float mbLowCoeff = multibandLowCoeffSmoother.getNextValue();
        const float mbHighCoeff = multibandHighCoeffSmoother.getNextValue();
        const float mbThreshold = multibandThresholdSmoother.getNextValue();
        const float mbRatio = multibandRatioSmoother.getNextValue();
        const float mbMix = multibandMixSmoother.getNextValue();
        std::array<std::array<float, 3>, 2> mbBands {};
        std::array<float, 3> mbDetector { 0.0f, 0.0f, 0.0f };
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto c = static_cast<size_t> (ch);
            const float x = std::isfinite (data[ch][i]) ? data[ch][i] : 0.0f;
            const float low = gbdv::dsp::onePoleLowpassSample (x, mbLowCoeff, multibandLowState[c]);
            const float remainder = x - low;
            const float mid = gbdv::dsp::onePoleLowpassSample (remainder, mbHighCoeff, multibandMidState[c]);
            const float high = remainder - mid;
            mbBands[c] = { low, mid, high };
            for (int band = 0; band < 3; ++band)
                mbDetector[static_cast<size_t> (band)] = juce::jmax (mbDetector[static_cast<size_t> (band)], std::abs (mbBands[c][static_cast<size_t> (band)]));
        }
        for (int band = 0; band < 3; ++band)
        {
            const auto b = static_cast<size_t> (band);
            const float coeff = mbDetector[b] > multibandEnvelope[b] ? multibandAttackCoeff : multibandReleaseCoeff;
            multibandEnvelope[b] += coeff * (mbDetector[b] - multibandEnvelope[b]);
            multibandGain[b] = gbdv::dsp::multibandCompressorGain (multibandEnvelope[b], mbThreshold, mbRatio);
        }
        for (int ch = 0; ch < channels; ++ch)
        {
            float wet = 0.0f;
            for (int band = 0; band < 3; ++band)
            {
                const auto b = static_cast<size_t> (band);
                wet += mbBands[static_cast<size_t> (ch)][b] * multibandGain[b];
            }
            const float dry = data[ch][i];
            const float output = dry + mbMix * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }

        // Musical soft-clipping overdrive. The wet path is level-normalised at full scale,
        // then shaped by a one-pole tone low-pass; all audible controls are smoothed.
        const float drive = overdriveDriveSmoother.getNextValue();
        const float toneCoeff = overdriveToneSmoother.getNextValue();
        const float odMix = overdriveMixSmoother.getNextValue();
        const float odLevel = overdriveLevelSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const float saturated = gbdv::dsp::overdriveSample (dry, drive);
            overdriveToneState[static_cast<size_t> (ch)] += toneCoeff
                * (saturated - overdriveToneState[static_cast<size_t> (ch)]);
            const float wet = overdriveToneState[static_cast<size_t> (ch)] * odLevel;
            const float output = dry + odMix * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }

        // Distortion uses a distinct soft-to-hard transfer blend from Overdrive.
        const float distortionDrive = distortionDriveSmoother.getNextValue();
        const float distortionShapeValue = distortionShapeSmoother.getNextValue();
        const float distortionToneCoeff = distortionToneSmoother.getNextValue();
        const float distortionMixValue = distortionMixSmoother.getNextValue();
        const float distortionLevel = distortionLevelSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const float shaped = gbdv::dsp::distortionSample (dry, distortionDrive, distortionShapeValue);
            distortionToneState[static_cast<size_t> (ch)] += distortionToneCoeff
                * (shaped - distortionToneState[static_cast<size_t> (ch)]);
            const float wet = distortionToneState[static_cast<size_t> (ch)] * distortionLevel;
            const float output = dry + distortionMixValue * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }

        // Fuzz adds controllable even-harmonic character through asymmetric half-cycle saturation.
        // Bias, drive, tone, mix and output level are smoothed; bypass blends to exact dry unity.
        const float fuzzDrive = fuzzDriveSmoother.getNextValue();
        const float fuzzBiasValue = fuzzBiasSmoother.getNextValue();
        const float fuzzToneCoeff = fuzzToneSmoother.getNextValue();
        const float fuzzMixValue = fuzzMixSmoother.getNextValue();
        const float fuzzLevel = fuzzLevelSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const float shaped = gbdv::dsp::fuzzSample (dry, fuzzDrive, fuzzBiasValue);
            fuzzToneState[static_cast<size_t> (ch)] += fuzzToneCoeff
                * (shaped - fuzzToneState[static_cast<size_t> (ch)]);
            const float wet = fuzzToneState[static_cast<size_t> (ch)] * fuzzLevel;
            const float output = dry + fuzzMixValue * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }

        // Saturation uses a smooth rational knee, independent of the tanh and hard-clip stages.
        const float saturationDrive = saturationDriveSmoother.getNextValue();
        const float saturationWarmthValue = saturationWarmthSmoother.getNextValue();
        const float saturationMixValue = saturationMixSmoother.getNextValue();
        const float saturationLevel = saturationLevelSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const float wet = gbdv::dsp::saturationSample (dry, saturationDrive, saturationWarmthValue) * saturationLevel;
            const float output = dry + saturationMixValue * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }

        if (channels > 1)
            driveChainDSP.processSample (data[0][i], data[1][i], channels, legacyEnabledMask);
        else
        {
            float monoRight = 0.0f;
            driveChainDSP.processSample (data[0][i], monoRight, channels, legacyEnabledMask);
        }

        // Parallel high-frequency harmonic exciter. One-pole crossover state is per channel;
        // all controls are smoothed and the dry signal is retained at every mix setting.
        const float exciterLowCoefficient = exciterCutoffSmoother.getNextValue();
        const float exciterDrive = exciterDriveSmoother.getNextValue();
        const float exciterWarmthValue = exciterWarmthSmoother.getNextValue();
        const float exciterMixValue = exciterMixSmoother.getNextValue();
        const float exciterLevel = exciterLevelSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto channel = static_cast<size_t> (ch);
            const float dry = data[ch][i];
            exciterLowState[channel] += (1.0f - exciterLowCoefficient) * (dry - exciterLowState[channel]);
            const float high = dry - exciterLowState[channel];
            const float delta = gbdv::dsp::harmonicExciterDelta (high, exciterDrive, exciterWarmthValue);
            const float output = dry + exciterMixValue * delta * exciterLevel;
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }

        // Modulated fractional delay; delay storage is preallocated outside the audio callback.
        const float chorusRateValue = chorusRateSmoother.getNextValue();
        const float chorusDepthValue = chorusDepthSmoother.getNextValue();
        const float chorusBaseDelay = chorusDelaySmoother.getNextValue();
        const float chorusMixValue = chorusMixSmoother.getNextValue();
        const float chorusWidthValue = chorusWidthSmoother.getNextValue();
        const double phaseIncrement = juce::MathConstants<double>::twoPi * static_cast<double> (chorusRateValue) / processingSampleRate;
        for (int ch = 0; ch < channels; ++ch)
        {
            auto& delay = chorusDelayBuffer[static_cast<size_t> (ch)];
            const int delaySize = static_cast<int> (delay.size());
            const float dry = data[ch][i];
            delay[static_cast<size_t> (chorusDelayPosition)] = dry;
            const double channelPhase = chorusPhase + (ch == 1 ? static_cast<double> (chorusWidthValue) * juce::MathConstants<double>::pi : 0.0);
            const float delayMs = gbdv::dsp::chorusModulationDelayMs (chorusBaseDelay, chorusDepthValue * 10.0f, static_cast<float> (channelPhase));
            const float delaySamples = juce::jlimit (1.0f, static_cast<float> (delaySize - 2), delayMs * 0.001f * static_cast<float> (processingSampleRate));
            const int wholeDelay = static_cast<int> (delaySamples);
            const float fraction = delaySamples - static_cast<float> (wholeDelay);
            int readA = chorusDelayPosition - wholeDelay;
            while (readA < 0) readA += delaySize;
            const int readB = (readA - 1 + delaySize) % delaySize;
            const float delayed = gbdv::dsp::linearInterpolate (delay[static_cast<size_t> (readA)], delay[static_cast<size_t> (readB)], fraction);
            const float output = dry + chorusMixValue * (delayed - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }
        chorusPhase += phaseIncrement;
        if (chorusPhase >= juce::MathConstants<double>::twoPi) chorusPhase -= juce::MathConstants<double>::twoPi;
        if (++chorusDelayPosition >= static_cast<int> (chorusDelayBuffer[0].size())) chorusDelayPosition = 0;

        // Flanger: short modulated delay with bounded regenerative/negative feedback.
        const float flangerRateValue = flangerRateSmoother.getNextValue();
        const float flangerDepthValue = flangerDepthSmoother.getNextValue();
        const float flangerManualValue = flangerManualSmoother.getNextValue();
        const float flangerFeedbackValue = flangerFeedbackSmoother.getNextValue();
        const float flangerMixValue = flangerMixSmoother.getNextValue();
        const double flangerPhaseIncrement = juce::MathConstants<double>::twoPi * static_cast<double> (flangerRateValue) / processingSampleRate;
        for (int ch = 0; ch < channels; ++ch)
        {
            auto& delay = flangerDelayBuffer[static_cast<size_t> (ch)];
            const int delaySize = static_cast<int> (delay.size());
            const float dry = data[ch][i];
            const float delayMs = gbdv::dsp::flangerModulationDelayMs (
                flangerManualValue, flangerDepthValue, static_cast<float> (flangerPhase + (ch == 1 ? juce::MathConstants<double>::pi : 0.0)));
            const float delaySamples = juce::jlimit (1.0f, static_cast<float> (delaySize - 2), delayMs * 0.001f * static_cast<float> (processingSampleRate));
            const int wholeDelay = static_cast<int> (delaySamples);
            const float fraction = delaySamples - static_cast<float> (wholeDelay);
            int readA = flangerDelayPosition - wholeDelay;
            while (readA < 0) readA += delaySize;
            const int readB = (readA - 1 + delaySize) % delaySize;
            const float delayed = gbdv::dsp::linearInterpolate (delay[static_cast<size_t> (readA)], delay[static_cast<size_t> (readB)], fraction);
            delay[static_cast<size_t> (flangerDelayPosition)] = gbdv::dsp::flangerFeedbackSample (dry, delayed, flangerFeedbackValue);
            const float wet = 0.5f * (dry + delayed);
            const float output = dry + flangerMixValue * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }
        flangerPhase += flangerPhaseIncrement;
        if (flangerPhase >= juce::MathConstants<double>::twoPi) flangerPhase -= juce::MathConstants<double>::twoPi;
        if (++flangerDelayPosition >= static_cast<int> (flangerDelayBuffer[0].size())) flangerDelayPosition = 0;

        // Phaser: four cascaded first-order all-pass stages with bounded feedback.
        const float phaserRateValue = phaserRateSmoother.getNextValue();
        const float phaserDepthValue = phaserDepthSmoother.getNextValue();
        const float phaserCentreValue = phaserCentreSmoother.getNextValue();
        const float phaserFeedbackValue = phaserFeedbackSmoother.getNextValue();
        const float phaserMixValue = phaserMixSmoother.getNextValue();
        const double phaserIncrement = juce::MathConstants<double>::twoPi * static_cast<double> (phaserRateValue) / processingSampleRate;
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const double channelPhase = phaserPhase + (ch == 1 ? juce::MathConstants<double>::halfPi : 0.0);
            const float sweepOctaves = phaserDepthValue * 2.0f * static_cast<float> (std::sin (channelPhase));
            const float frequency = juce::jlimit (80.0f, static_cast<float> (processingSampleRate * 0.20), phaserCentreValue * std::pow (2.0f, sweepOctaves));
            const float tangent = std::tan (juce::MathConstants<float>::pi * frequency / static_cast<float> (processingSampleRate));
            const float phaserAllpassCoefficient = juce::jlimit (-0.98f, 0.98f, (tangent - 1.0f) / (tangent + 1.0f));
            float stageSample = dry + phaserFeedbackValue * phaserFeedbackState[static_cast<size_t> (ch)];
            for (size_t stage = 0; stage < 4; ++stage)
                stageSample = gbdv::dsp::phaserAllpassSample (stageSample, phaserAllpassCoefficient, phaserXState[static_cast<size_t> (ch)][stage], phaserYState[static_cast<size_t> (ch)][stage]);
            phaserFeedbackState[static_cast<size_t> (ch)] = juce::jlimit (-8.0f, 8.0f, stageSample);
            const float output = dry + phaserMixValue * (stageSample - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }
        phaserPhase += phaserIncrement;
        if (phaserPhase >= juce::MathConstants<double>::twoPi) phaserPhase -= juce::MathConstants<double>::twoPi;

        // Tremolo: smooth amplitude modulation with selectable LFO shape and stereo phase spread.
        const float tremoloRateValue = tremoloRateSmoother.getNextValue();
        const float tremoloDepthValue = tremoloDepthSmoother.getNextValue();
        const float tremoloShapeValue = tremoloShapeSmoother.getNextValue();
        const float tremoloStereoValue = tremoloStereoSmoother.getNextValue();
        const float tremoloMixValue = tremoloMixSmoother.getNextValue();
        const double tremoloIncrement = juce::MathConstants<double>::twoPi * static_cast<double> (tremoloRateValue) / processingSampleRate;
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const double channelPhase = tremoloPhase + (ch == 1 ? tremoloStereoValue * juce::MathConstants<double>::pi : 0.0);
            const float tremoloLfoValue = gbdv::dsp::tremoloLfo (static_cast<float> (channelPhase / juce::MathConstants<double>::twoPi), tremoloShapeValue);
            const float amplitude = 1.0f - tremoloDepthValue * (1.0f - tremoloLfoValue);
            const float wet = dry * amplitude;
            const float output = dry + tremoloMixValue * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }
        tremoloPhase += tremoloIncrement;
        if (tremoloPhase >= juce::MathConstants<double>::twoPi) tremoloPhase -= juce::MathConstants<double>::twoPi;

        // Auto-Pan: independent LFO gain curves create a moving stereo image. Mono stays untouched.
        const float autoPanRate = autoPanRateSmoother.getNextValue();
        const float autoPanDepth = autoPanDepthSmoother.getNextValue();
        const float autoPanSpread = autoPanPhaseSmoother.getNextValue();
        const float autoPanMix = autoPanMixSmoother.getNextValue();
        if (channels == 2 && autoPanMix > 0.0f)
        {
            const auto gains = gbdv::dsp::autoPanGains (static_cast<float> (autoPanPhase), autoPanDepth, autoPanSpread);
            const float left = data[0][i], right = data[1][i];
            const float wetLeft = left * gains.left, wetRight = right * gains.right;
            const float outLeft = left + autoPanMix * (wetLeft - left);
            const float outRight = right + autoPanMix * (wetRight - right);
            data[0][i] = std::isfinite (outLeft) ? juce::jlimit (-64.0f, 64.0f, outLeft) : 0.0f;
            data[1][i] = std::isfinite (outRight) ? juce::jlimit (-64.0f, 64.0f, outRight) : 0.0f;
        }
        autoPanPhase += juce::MathConstants<double>::twoPi * static_cast<double> (autoPanRate) / processingSampleRate;
        if (autoPanPhase >= juce::MathConstants<double>::twoPi) autoPanPhase -= juce::MathConstants<double>::twoPi;

        // Vibrato: modulated fractional delay; dry/wet blend preserves stable level at partial mix.
        const float vibratoRateValue = vibratoRateSmoother.getNextValue();
        const float vibratoDepthValue = vibratoDepthSmoother.getNextValue();
        const float vibratoStereoValue = vibratoStereoSmoother.getNextValue();
        const float vibratoMixValue = vibratoMixSmoother.getNextValue();
        const double vibratoIncrement = juce::MathConstants<double>::twoPi * static_cast<double> (vibratoRateValue) / processingSampleRate;
        for (int ch = 0; ch < channels; ++ch)
        {
            auto& delay = vibratoDelayBuffer[static_cast<size_t> (ch)];
            const int delaySize = static_cast<int> (delay.size());
            const float dry = data[ch][i];
            const double channelPhase = vibratoPhase + (ch == 1 ? vibratoStereoValue * juce::MathConstants<double>::pi : 0.0);
            const float delayMs = gbdv::dsp::vibratoDelayMs (vibratoDepthValue, static_cast<float> (channelPhase));
            const float delaySamples = juce::jlimit (1.0f, static_cast<float> (delaySize - 2), delayMs * 0.001f * static_cast<float> (processingSampleRate));
            const int wholeDelay = static_cast<int> (delaySamples);
            const float fraction = delaySamples - static_cast<float> (wholeDelay);
            int readA = vibratoDelayPosition - wholeDelay;
            while (readA < 0) readA += delaySize;
            const int readB = (readA - 1 + delaySize) % delaySize;
            delay[static_cast<size_t> (vibratoDelayPosition)] = std::isfinite (dry) ? juce::jlimit (-64.0f, 64.0f, dry) : 0.0f;
            const float wet = gbdv::dsp::linearInterpolate (delay[static_cast<size_t> (readA)], delay[static_cast<size_t> (readB)], fraction);
            const float output = dry + vibratoMixValue * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }
        vibratoPhase += vibratoIncrement;
        if (vibratoPhase >= juce::MathConstants<double>::twoPi) vibratoPhase -= juce::MathConstants<double>::twoPi;
        if (++vibratoDelayPosition >= static_cast<int> (vibratoDelayBuffer[0].size())) vibratoDelayPosition = 0;

        // Tape Wow & Flutter: independent slow/fast fractional-delay modulation.
        const float tapeWowRate = tapeWowRateSmoother.getNextValue();
        const float tapeWowDepth = tapeWowDepthSmoother.getNextValue();
        const float tapeFlutterRate = tapeFlutterRateSmoother.getNextValue();
        const float tapeFlutterDepth = tapeFlutterDepthSmoother.getNextValue();
        const float tapeStereo = tapeWowStereoSmoother.getNextValue();
        const float tapeMix = tapeWowMixSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            auto& line = tapeWowDelayBuffer[static_cast<size_t> (ch)];
            const int size = static_cast<int> (line.size());
            const float dry = data[ch][i];
            const float phaseOffset = ch == 1 ? tapeStereo * juce::MathConstants<float>::pi : 0.0f;
            const float wow = std::sin (static_cast<float> (tapeWowPhase) + phaseOffset);
            const float flutter = std::sin (static_cast<float> (tapeFlutterPhase) + phaseOffset * 1.37f);
            const float delayMs = gbdv::dsp::tapeWowFlutterDelayMs (tapeWowDepth, tapeFlutterDepth, wow, flutter);
            const float delaySamples = juce::jlimit (1.0f, static_cast<float> (size - 3), delayMs * 0.001f * static_cast<float> (processingSampleRate));
            const int whole = static_cast<int> (delaySamples);
            const float fraction = delaySamples - static_cast<float> (whole);
            int readA = tapeWowDelayPosition - whole;
            while (readA < 0) readA += size;
            const int readB = (readA - 1 + size) % size;
            line[static_cast<size_t> (tapeWowDelayPosition)] = std::isfinite (dry) ? juce::jlimit (-64.0f, 64.0f, dry) : 0.0f;
            const float wet = gbdv::dsp::linearInterpolate (line[static_cast<size_t> (readA)], line[static_cast<size_t> (readB)], fraction);
            const float output = dry + tapeMix * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }
        tapeWowPhase += juce::MathConstants<double>::twoPi * static_cast<double> (tapeWowRate) / processingSampleRate;
        tapeFlutterPhase += juce::MathConstants<double>::twoPi * static_cast<double> (tapeFlutterRate) / processingSampleRate;
        if (tapeWowPhase >= juce::MathConstants<double>::twoPi) tapeWowPhase -= juce::MathConstants<double>::twoPi;
        if (tapeFlutterPhase >= juce::MathConstants<double>::twoPi) tapeFlutterPhase -= juce::MathConstants<double>::twoPi;
        if (! tapeWowDelayBuffer[0].empty() && ++tapeWowDelayPosition >= static_cast<int> (tapeWowDelayBuffer[0].size())) tapeWowDelayPosition = 0;

        // Rotary Speaker: independent low-frequency drum and high-frequency horn rotors.
        // Complementary one-pole split keeps the crossover sum flat; rotor phases advance
        // continuously and rate changes are smoothed to emulate mechanical spin-up/down.
        const float rotaryLowRate = rotaryLowRateSmoother.getNextValue();
        const float rotaryHighRate = rotaryHighRateSmoother.getNextValue();
        const float rotaryDepth = rotaryDepthSmoother.getNextValue();
        const float rotaryMix = rotaryMixSmoother.getNextValue();
        for (int ch = 0; ch < channels; ++ch)
        {
            const auto channel = static_cast<size_t> (ch);
            const float dry = data[ch][i];
            const float low = gbdv::dsp::onePoleLowpassSample (dry, rotarySplitCoeff, rotaryLowState[channel]);
            const float high = dry - low;
            const bool right = ch == 1;
            const float lowGain = gbdv::dsp::rotarySpeakerGain (static_cast<float> (rotaryLowPhase), rotaryDepth, right);
            const float highGain = gbdv::dsp::rotarySpeakerGain (static_cast<float> (rotaryHighPhase), rotaryDepth, right);
            const float wet = low * lowGain + high * highGain;
            const float output = dry + rotaryMix * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }
        rotaryLowPhase += juce::MathConstants<double>::twoPi * static_cast<double> (rotaryLowRate) / processingSampleRate;
        rotaryHighPhase += juce::MathConstants<double>::twoPi * static_cast<double> (rotaryHighRate) / processingSampleRate;
        if (rotaryLowPhase >= juce::MathConstants<double>::twoPi) rotaryLowPhase -= juce::MathConstants<double>::twoPi;
        if (rotaryHighPhase >= juce::MathConstants<double>::twoPi) rotaryHighPhase -= juce::MathConstants<double>::twoPi;

        // Ring Modulator: continuous sine carrier, with an optional right-channel phase spread.
        const float ringRateValue = ringModRateSmoother.getNextValue();
        const float ringStereoValue = ringModStereoSmoother.getNextValue();
        const float ringMixValue = ringModMixSmoother.getNextValue();
        const double ringIncrement = juce::MathConstants<double>::twoPi * static_cast<double> (ringRateValue) / processingSampleRate;
        for (int ch = 0; ch < channels; ++ch)
        {
            const float dry = data[ch][i];
            const double channelPhase = ringModPhase + (ch == 1 ? ringStereoValue * juce::MathConstants<double>::pi : 0.0);
            const float carrier = static_cast<float> (std::sin (channelPhase));
            const float wet = gbdv::dsp::ringModulatorSample (dry, carrier);
            const float output = dry + ringMixValue * (wet - dry);
            data[ch][i] = std::isfinite (output) ? juce::jlimit (-64.0f, 64.0f, output) : 0.0f;
        }
        ringModPhase += ringIncrement;
        if (ringModPhase >= juce::MathConstants<double>::twoPi) ringModPhase -= juce::MathConstants<double>::twoPi;

        // Stereo delay: preallocated circular buffers, fractional reads and filtered feedback.
        const float delayTimeValue = delayTimeSmoother.getNextValue();
        const float delayFeedbackValue = delayFeedbackSmoother.getNextValue();
        const float delayToneValue = delayToneSmoother.getNextValue();
        const float delayMixValue = delayMixSmoother.getNextValue();
        const float delayToneCoefficient = 1.0f - std::exp (-juce::MathConstants<float>::twoPi
            * juce::jlimit (500.0f, 16000.0f, delayToneValue) / static_cast<float> (processingSampleRate));
        const auto readDelay = [this, delayTimeValue] (int ch) noexcept
        {
            const auto& line = delayBuffer[static_cast<size_t> (ch)];
            const int size = static_cast<int> (line.size());
            const float samplesBack = juce::jlimit (1.0f, static_cast<float> (size - 3),
                delayTimeValue * 0.001f * static_cast<float> (processingSampleRate));
            const int whole = static_cast<int> (samplesBack);
            const float fraction = samplesBack - static_cast<float> (whole);
            int a = delayWritePosition - whole;
            while (a < 0) a += size;
            const int b = (a - 1 + size) % size;
            return gbdv::dsp::linearInterpolate (line[static_cast<size_t> (a)], line[static_cast<size_t> (b)], fraction);
        };
        const float delayEchoLeft = channels > 0 ? readDelay (0) : 0.0f;
        const float delayEchoRight = channels > 1 ? readDelay (1) : 0.0f;
        const float filteredLeft = delayToneState[0] += delayToneCoefficient * (delayEchoLeft - delayToneState[0]);
        const float filteredRight = delayToneState[1] += delayToneCoefficient * (delayEchoRight - delayToneState[1]);
        const float dryLeft = channels > 0 ? data[0][i] : 0.0f;
        const float dryRight = channels > 1 ? data[1][i] : 0.0f;
        if (channels > 0)
        {
            const float feedbackInput = delayPingPong && channels > 1 ? filteredRight : filteredLeft;
            delayBuffer[0][static_cast<size_t> (delayWritePosition)] =
                gbdv::dsp::delayFeedbackSample (dryLeft, feedbackInput, delayFeedbackValue);
            data[0][i] = gbdv::dsp::delayMixSample (dryLeft, delayEchoLeft, delayMixValue);
        }
        if (channels > 1)
        {
            const float feedbackInput = delayPingPong ? filteredLeft : filteredRight;
            delayBuffer[1][static_cast<size_t> (delayWritePosition)] =
                gbdv::dsp::delayFeedbackSample (dryRight, feedbackInput, delayFeedbackValue);
            data[1][i] = gbdv::dsp::delayMixSample (dryRight, delayEchoRight, delayMixValue);
        }
        if (++delayWritePosition >= static_cast<int> (delayBuffer[0].size())) delayWritePosition = 0;

        // Algorithmic room reverb. Keep the network running while bypassed so
        // stored energy decays silently instead of freezing and reappearing on re-enable.
        const float wetMix = reverbMixSmoother.getNextValue();
        if (channels > 0)
        {
            const float dryReverbLeft = data[0][i];
            const float dryReverbRight = channels > 1 ? data[1][i] : dryReverbLeft;
            if (channels > 1) reverb.processStereo (data[0] + i, data[1] + i, 1);
            else reverb.processMono (data[0] + i, 1);
            data[0][i] = gbdv::dsp::delayMixSample (dryReverbLeft, data[0][i], wetMix);
            if (channels > 1) data[1][i] = gbdv::dsp::delayMixSample (dryReverbRight, data[1][i], wetMix);
        }

        // Dense, short-delay plate network is independent of the Room Reverb.
        const float plateWet = plateMixSmoother.getNextValue();
        if (channels > 0)
        {
            const float dryL = data[0][i];
            const float dryR = channels > 1 ? data[1][i] : dryL;
            float wetL = 0.0f, wetR = 0.0f;
            // Keep the delay network running while bypassed so its tail decays naturally
            // and re-enabling the effect cannot reveal a frozen, stale reverb state.
            plateReverb.process (dryL, dryR, wetL, wetR,
                plateDecaySmoother.getCurrentValue(), plateDampingSmoother.getCurrentValue(),
                plateWidthSmoother.getCurrentValue(), channels > 1);
            data[0][i] = gbdv::dsp::delayMixSample (dryL, wetL, plateWet);
            if (channels > 1) data[1][i] = gbdv::dsp::delayMixSample (dryR, wetR, plateWet);
        }

        // Long, dense hall network is independent from Room and Plate reverbs.
        const float hallWet = hallMixSmoother.getNextValue();
        if (channels > 0)
        {
            const float dryL = data[0][i];
            const float dryR = channels > 1 ? data[1][i] : dryL;
            float wetL = 0.0f, wetR = 0.0f;
            // Keep the network advancing while bypassed to let its tail decay silently.
            hallReverb.process (dryL, dryR, wetL, wetR,
                hallDecaySmoother.getCurrentValue(), hallDampingSmoother.getCurrentValue(),
                hallWidthSmoother.getCurrentValue(), channels > 1);
            data[0][i] = gbdv::dsp::delayMixSample (dryL, wetL, hallWet);
            if (channels > 1) data[1][i] = gbdv::dsp::delayMixSample (dryR, wetR, hallWet);
        }

        const float leftBalance = channels == 2 ? balanceLeftSmoother.getNextValue() : 1.0f;
        const float rightBalance = channels == 2 ? balanceRightSmoother.getNextValue() : 1.0f;
        const float master = outputGainSmoother.getNextValue();
        float preLimiterLeft = channels > 0 ? data[0][i] * effectiveCompressorGain * master : 0.0f;
        float preLimiterRight = channels > 1 ? data[1][i] * effectiveCompressorGain * master : 0.0f;
        if (channels == 2)
        {
            const float width = stereoWidthSmoother.getNextValue();
            const float stereoWidenerMixValue = stereoWidenerMixSmoother.getNextValue();
            const auto widened = gbdv::dsp::stereoWidenerSample (preLimiterLeft, preLimiterRight, width);
            preLimiterLeft += stereoWidenerMixValue * (widened.left - preLimiterLeft);
            preLimiterRight += stereoWidenerMixValue * (widened.right - preLimiterRight);
        }
        // Centre low frequencies after widening and before limiter peak detection.
        if (channels == 2)
        {
            const float bassMonoCoefficientValue = bassMonoCoefficientSmoother.getNextValue();
            const float amount = bassMonoAmountSmoother.getNextValue();
            const float bassMonoMixValue = bassMonoMixSmoother.getNextValue();
            const float lowLeft = gbdv::dsp::onePoleLowpassSample (preLimiterLeft, bassMonoCoefficientValue, bassMonoLowState[0]);
            const float lowRight = gbdv::dsp::onePoleLowpassSample (preLimiterRight, bassMonoCoefficientValue, bassMonoLowState[1]);
            const auto centred = gbdv::dsp::bassMonoSample (preLimiterLeft, preLimiterRight, lowLeft, lowRight, amount);
            preLimiterLeft += bassMonoMixValue * (centred.left - preLimiterLeft);
            preLimiterRight += bassMonoMixValue * (centred.right - preLimiterRight);
        }
        const float limiterDetector = juce::jmax (std::abs (preLimiterLeft), std::abs (preLimiterRight));

        // Hold detected peaks for the complete lookahead interval, then release smoothly.
        if (limiterDetector >= limiterEnvelope)
        {
            limiterEnvelope = limiterDetector;
            limiterHoldSamples = limiterLookaheadSamples;
        }
        else if (limiterHoldSamples > 0)
            --limiterHoldSamples;
        else
            limiterEnvelope = juce::jmax (limiterDetector, limiterEnvelope * limiterReleaseCoeff);

        const float limiterCeiling = limiterCeilingSmoother.getNextValue();
        const float limiterGain = gbdv::dsp::limiterGainForPeak (limiterEnvelope, limiterCeiling);
        const float limiterMix = limiterMixSmoother.getNextValue();
        const float effectiveLimiterGain = 1.0f + limiterMix * (limiterGain - 1.0f);

        const float delayedLeft = limiterDelayLeft[static_cast<size_t> (limiterDelayPosition)];
        const float delayedRight = limiterDelayRight[static_cast<size_t> (limiterDelayPosition)];
        if (channels > 0) limiterDelayLeft[static_cast<size_t> (limiterDelayPosition)] = preLimiterLeft;
        if (channels > 1) limiterDelayRight[static_cast<size_t> (limiterDelayPosition)] = preLimiterRight;
        if (channels > 0)
        {
            const float outputLeft = delayedLeft * effectiveLimiterGain * leftBalance;
            data[0][i] = std::isfinite (outputLeft) ? outputLeft : 0.0f;
        }
        if (channels > 1)
        {
            const float outputRight = delayedRight * effectiveLimiterGain * rightBalance;
            data[1][i] = std::isfinite (outputRight) ? outputRight : 0.0f;
        }

        if (++limiterDelayPosition >= limiterLookaheadSamples)
            limiterDelayPosition = 0;
    }

    for (int ch = channels; ch < getTotalNumOutputChannels(); ++ch)
        if (ch < buffer.getNumChannels()) buffer.clear (ch, 0, samples);
}

void HuntericeGPProcessor::setLastEditorSize (int width, int height) noexcept
{
    juce::ignoreUnused (height);
    const int safeWidth = juce::jlimit (660, 1520, width);
    const int aspectHeight = juce::roundToInt (safeWidth * 4900.0 / 760.0);
    lastEditorWidth.store (safeWidth, std::memory_order_relaxed);
    lastEditorHeight.store (aspectHeight, std::memory_order_relaxed);
}
juce::Point<int> HuntericeGPProcessor::getLastEditorSize() const noexcept
{
    return { lastEditorWidth.load (std::memory_order_relaxed), lastEditorHeight.load (std::memory_order_relaxed) };
}
juce::AudioProcessorEditor* HuntericeGPProcessor::createEditor() { return new HuntericeGPEditor (*this); }

void HuntericeGPProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto state = parameters.copyState(); auto xml = state.createXml())
    {
        auto* settings = xml->createNewChildElement ("EDITOR_SETTINGS");
        const auto size = getLastEditorSize();
        settings->setAttribute ("width", size.x);
        settings->setAttribute ("height", size.y);

        const auto chainSnapshot = getEffectChainSnapshot();
        auto* chainXml = xml->createNewChildElement ("EFFECT_CHAIN_V1");
        chainXml->setAttribute ("version", static_cast<int> (chainSnapshot.version));
        chainXml->setAttribute ("nextId", static_cast<int> (chainSnapshot.nextInstanceId));
        chainXml->setAttribute ("count", static_cast<int> (chainSnapshot.count));
        for (std::size_t i = 0; i < chainSnapshot.count; ++i)
        {
            const auto& node = chainSnapshot.nodes[i];
            auto* nodeXml = chainXml->createNewChildElement ("NODE");
            nodeXml->setAttribute ("id", static_cast<int> (node.instanceId));
            nodeXml->setAttribute ("type", static_cast<int> (node.type));
            nodeXml->setAttribute ("enabled", node.enabled ? 1 : 0);
            nodeXml->setAttribute ("parameterCount", static_cast<int> (node.parameterCount));
            for (std::size_t p = 0; p < node.parameterCount; ++p)
            {
                auto* parameterXml = nodeXml->createNewChildElement ("PARAM");
                parameterXml->setAttribute ("index", static_cast<int> (p));
                parameterXml->setAttribute ("value", static_cast<double> (node.normalizedParameters[p]));
            }
        }
        copyXmlToBinary (*xml, destData);
    }
}
void HuntericeGPProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (! xml->hasTagName (parameters.state.getType())) return;

        if (auto* settings = xml->getChildByName ("EDITOR_SETTINGS"))
        {
            setLastEditorSize (settings->getIntAttribute ("width", 760), settings->getIntAttribute ("height", 620));
            xml->removeChildElement (settings, true);
        }

        gbdv::chain::EffectChainSnapshot chainSnapshot;
        bool validChainSnapshot = false;
        if (auto* chainXml = xml->getChildByName ("EFFECT_CHAIN_V1"))
        {
            validChainSnapshot = true;
            chainSnapshot.version = static_cast<std::uint32_t> (chainXml->getIntAttribute ("version", 0));
            chainSnapshot.nextInstanceId = static_cast<std::uint32_t> (chainXml->getIntAttribute ("nextId", 1));
            const int declaredCount = chainXml->getIntAttribute ("count", 0);
            if (declaredCount < 0 || declaredCount > static_cast<int> (gbdv::chain::maxChainNodes))
                validChainSnapshot = false;

            for (auto* nodeXml = chainXml->getFirstChildElement(); nodeXml != nullptr; nodeXml = nodeXml->getNextElement())
            {
                if (! nodeXml->hasTagName ("NODE") || chainSnapshot.count >= gbdv::chain::maxChainNodes)
                    continue;
                auto& node = chainSnapshot.nodes[chainSnapshot.count];
                const int id = nodeXml->getIntAttribute ("id", 0);
                const int type = nodeXml->getIntAttribute ("type", 0);
                const int parameterCount = nodeXml->getIntAttribute ("parameterCount", 0);
                if (id <= 0 || type <= 0 || type > 255 || parameterCount < 0
                    || parameterCount > static_cast<int> (gbdv::chain::maxParametersPerNode))
                {
                    validChainSnapshot = false;
                    continue;
                }
                node.instanceId = static_cast<std::uint32_t> (id);
                node.type = static_cast<gbdv::chain::EffectType> (type);
                node.enabled = nodeXml->getIntAttribute ("enabled", 1) != 0;
                node.parameterCount = static_cast<std::uint8_t> (parameterCount);
                for (auto* parameterXml = nodeXml->getFirstChildElement(); parameterXml != nullptr; parameterXml = parameterXml->getNextElement())
                {
                    if (! parameterXml->hasTagName ("PARAM")) continue;
                    const int index = parameterXml->getIntAttribute ("index", -1);
                    const double value = parameterXml->getDoubleAttribute ("value", 0.5);
                    if (index < 0 || index >= parameterCount || ! std::isfinite (value))
                    {
                        validChainSnapshot = false;
                        continue;
                    }
                    node.normalizedParameters[static_cast<std::size_t> (index)] = static_cast<float> (value);
                }
                ++chainSnapshot.count;
            }
            if (chainSnapshot.count != declaredCount)
                validChainSnapshot = false;
            xml->removeChildElement (chainXml, true);
        }

        {
            const juce::ScopedLock lock (effectChainLock);
            if (! validChainSnapshot || ! effectChain.restore (chainSnapshot))
                effectChain.clear();
            driveChainDSP.publish (effectChain.snapshot());
        }
        parameters.replaceState (juce::ValueTree::fromXml (*xml));
    }
}

std::uint32_t HuntericeGPProcessor::addEffectToChain (gbdv::chain::EffectType type, std::uint8_t parameterCount, bool enabled)
{
    const juce::ScopedLock lock (effectChainLock);
    const auto id = effectChain.add (type, parameterCount, enabled);
    if (id != 0) driveChainDSP.publish (effectChain.snapshot());
    return id;
}
bool HuntericeGPProcessor::removeEffectFromChain (std::uint32_t instanceId)
{
    const juce::ScopedLock lock (effectChainLock);
    const bool changed = effectChain.remove (instanceId);
    if (changed) driveChainDSP.publish (effectChain.snapshot());
    return changed;
}
bool HuntericeGPProcessor::moveEffectInChain (std::uint32_t instanceId, int direction)
{
    const juce::ScopedLock lock (effectChainLock);
    const bool changed = effectChain.move (instanceId, direction);
    if (changed) driveChainDSP.publish (effectChain.snapshot());
    return changed;
}
bool HuntericeGPProcessor::setEffectChainParameter (std::uint32_t instanceId, std::size_t parameterIndex, float normalizedValue)
{
    const juce::ScopedLock lock (effectChainLock);
    const bool changed = effectChain.setParameter (instanceId, parameterIndex, normalizedValue);
    if (changed) driveChainDSP.publish (effectChain.snapshot());
    return changed;
}
bool HuntericeGPProcessor::setEffectChainEnabled (std::uint32_t instanceId, bool enabled)
{
    const juce::ScopedLock lock (effectChainLock);
    const bool changed = effectChain.setEnabled (instanceId, enabled);
    if (changed) driveChainDSP.publish (effectChain.snapshot());
    return changed;
}
gbdv::chain::EffectChainSnapshot HuntericeGPProcessor::getEffectChainSnapshot() const
{
    const juce::ScopedLock lock (effectChainLock);
    return effectChain.snapshot();
}
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new HuntericeGPProcessor(); }
