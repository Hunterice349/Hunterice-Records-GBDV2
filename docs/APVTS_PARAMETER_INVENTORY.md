# GBDV 2 — APVTS parameter compatibility inventory

Generated from `Source/PluginProcessor.cpp` → `HuntericeGPProcessor::createParameterLayout()`.

**Baseline:** 186 declared APVTS parameters at the time this inventory was created.

## Compatibility rules

- Treat every parameter ID in this table as a compatibility contract for existing DAW projects, automation lanes and saved plugin states.
- Do not rename or remove an existing ID during the compact-editor or module/chain refactor.
- A new instance-based chain model must use a versioned state representation and a migration path; it must not silently reinterpret these legacy IDs.
- The display name, range, default and unit are descriptive metadata. The exact ID is the primary compatibility key.
- Update this inventory whenever the parameter layout intentionally changes. Review any diff in this file before merging a DSP or state-format change.

## Existing parameter IDs

| ID | Display name | Type | Range / constructor arguments | Default | Unit |
|---|---|---|---|---:|---|
| `inputGain` | Input | Float | -24.0f, 24.0f, 0.1f | 0.0 | dB |
| `outputGain` | Output | Float | -24.0f, 12.0f, 0.1f | 0.0 | dB |
| `polarityInvert` | Polarity | Bool | — | false | — |
| `stereoBalance` | Stereo Balance | Float | -100.0f, 100.0f, 0.1f | 0.0 | % |
| `stereoWidenerEnabled` | Stereo Widener | Bool | — | false | — |
| `stereoWidth` | Stereo Width | Float | 0.0f, 200.0f, 0.1f | 100.0 | % |
| `bassMonoEnabled` | Bass Mono | Bool | — | false | — |
| `bassMonoCutoff` | Bass Mono Crossover | Float | 60.0f, 300.0f, 0.1f, 0.5f | 120.0 | Hz |
| `bassMonoAmount` | Bass Mono Amount | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `transientShaperEnabled` | Transient Shaper | Bool | — | false | — |
| `transientAttack` | Transient Attack | Float | -100.0f, 100.0f, 0.1f | 0.0 | % |
| `transientSustain` | Transient Sustain | Float | -100.0f, 100.0f, 0.1f | 0.0 | % |
| `autoFilterEnabled` | Auto Filter | Bool | — | false | — |
| `autoFilterCutoff` | Auto Filter Cutoff | Float | 80.0f, 12000.0f, 1.0f, 0.35f | 1000.0 | Hz |
| `autoFilterRate` | Auto Filter Rate | Float | 0.05f, 8.0f, 0.01f | 0.5 | Hz |
| `autoFilterDepth` | Auto Filter LFO Depth | Float | 0.0f, 100.0f, 0.1f | 50.0 | % |
| `autoFilterEnvelope` | Auto Filter Envelope | Float | -100.0f, 100.0f, 0.1f | 0.0 | % |
| `autoFilterMix` | Auto Filter Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `bitcrusherEnabled` | Bitcrusher | Bool | — | false | — |
| `bitcrusherBits` | Bitcrusher Bit Depth | Float | 4.0f, 16.0f, 1.0f | 12.0 | — |
| `bitcrusherRate` | Bitcrusher Downsample | Float | 1.0f, 32.0f, 1.0f | 1.0 | x |
| `bitcrusherMix` | Bitcrusher Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `ringModEnabled` | Ring Modulator | Bool | — | false | — |
| `ringModRate` | Ring Modulator Frequency | Float | 20.0f, 2000.0f, 0.1f | 440.0 | Hz |
| `ringModStereo` | Ring Modulator Stereo Phase | Float | 0.0f, 100.0f, 0.1f | 0.0 | % |
| `ringModMix` | Ring Modulator Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `deEsserEnabled` | De-Esser | Bool | — | false | — |
| `deEsserFrequency` | De-Esser Frequency | Float | 3500.0f, 12000.0f, 1.0f, 0.35f | 6500.0 | Hz |
| `deEsserThreshold` | De-Esser Threshold | Float | -60.0f, 0.0f, 0.1f | -24.0 | dB |
| `deEsserAmount` | De-Esser Maximum Reduction | Float | 0.0f, 18.0f, 0.1f | 8.0 | dB |
| `autoWahEnabled` | Auto-Wah | Bool | — | false | — |
| `autoWahBase` | Auto-Wah Base Frequency | Float | 200.0f, 2000.0f, 1.0f, 0.35f | 500.0 | Hz |
| `autoWahRange` | Auto-Wah Sweep Range | Float | 0.5f, 4.0f, 0.01f | 2.5 | oct |
| `autoWahSensitivity` | Auto-Wah Sensitivity | Float | 0.0f, 100.0f, 0.1f | 55.0 | % |
| `autoWahResonance` | Auto-Wah Resonance | Float | 0.5f, 8.0f, 0.01f | 3.0 | — |
| `autoWahMix` | Auto-Wah Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `autoPanEnabled` | Auto-Pan | Bool | — | false | — |
| `autoPanRate` | Auto-Pan Rate | Float | 0.05f, 10.0f, 0.01f, 0.5f | 0.5 | Hz |
| `autoPanDepth` | Auto-Pan Depth | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `autoPanPhase` | Auto-Pan Stereo Phase | Float | 0.0f, 180.0f, 0.1f | 180.0 | deg |
| `autoPanMix` | Auto-Pan Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `gateEnabled` | Gate | Bool | — | false | — |
| `gateThreshold` | Gate Threshold | Float | -80.0f, 0.0f, 0.1f | -60.0 | dB |
| `expanderEnabled` | Expander | Bool | — | false | — |
| `expanderThreshold` | Expander Threshold | Float | -80.0f, 0.0f, 0.1f | -45.0 | dB |
| `expanderRatio` | Expander Ratio | Float | 1.0f, 10.0f, 0.1f | 2.0 | :1 |
| `expanderRange` | Expander Range | Float | 0.0f, 48.0f, 0.1f | 24.0 | dB |
| `expanderAttack` | Expander Attack | Float | 0.1f, 100.0f, 0.1f | 5.0 | ms |
| `expanderRelease` | Expander Release | Float | 10.0f, 1000.0f, 1.0f | 120.0 | ms |
| `multibandEnabled` | Three-Band Compressor | Bool | — | false | — |
| `multibandLowCrossover` | Multiband Low Crossover | Float | 60.0f, 500.0f, 0.1f, 0.5f | 180.0 | Hz |
| `multibandHighCrossover` | Multiband High Crossover | Float | 500.0f, 12000.0f, 0.1f, 0.5f | 2500.0 | Hz |
| `multibandThreshold` | Multiband Threshold | Float | -60.0f, 0.0f, 0.1f | -18.0 | dB |
| `multibandRatio` | Multiband Ratio | Float | 1.0f, 20.0f, 0.1f | 3.0 | :1 |
| `multibandAttack` | Multiband Attack | Float | 0.1f, 100.0f, 0.1f | 15.0 | ms |
| `multibandRelease` | Multiband Release | Float | 10.0f, 1000.0f, 1.0f | 150.0 | ms |
| `multibandMix` | Multiband Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `rotaryEnabled` | Rotary Speaker | Bool | — | false | — |
| `rotaryLowRate` | Rotary Low Rotor Rate | Float | 0.5f, 8.0f, 0.01f | 0.8 | Hz |
| `rotaryHighRate` | Rotary High Horn Rate | Float | 1.0f, 12.0f, 0.01f | 6.0 | Hz |
| `rotaryDepth` | Rotary Depth | Float | 0.0f, 100.0f, 0.1f | 65.0 | % |
| `rotaryMix` | Rotary Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `compressorEnabled` | Compressor | Bool | — | false | — |
| `compressorThreshold` | Compressor Threshold | Float | -60.0f, 0.0f, 0.1f | -18.0 | dB |
| `compressorRatio` | Compressor Ratio | Float | 1.0f, 20.0f, 0.1f | 3.0 | :1 |
| `compressorAttack` | Compressor Attack | Float | 0.1f, 100.0f, 0.1f | 10.0 | ms |
| `compressorRelease` | Compressor Release | Float | 10.0f, 1000.0f, 1.0f | 120.0 | ms |
| `compressorMakeup` | Compressor Makeup | Float | -12.0f, 24.0f, 0.1f | 0.0 | dB |
| `limiterEnabled` | Limiter | Bool | — | false | — |
| `limiterCeiling` | Limiter Ceiling | Float | -12.0f, 0.0f, 0.1f | -1.0 | dBFS |
| `limiterRelease` | Limiter Release | Float | 10.0f, 500.0f, 1.0f | 80.0 | ms |
| `overdriveEnabled` | Overdrive | Bool | — | false | — |
| `overdriveDrive` | Overdrive Drive | Float | 0.0f, 30.0f, 0.1f | 8.0 | dB |
| `overdriveTone` | Overdrive Tone | Float | 500.0f, 16000.0f, 1.0f, 0.35f | 8000.0 | Hz |
| `overdriveMix` | Overdrive Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `overdriveLevel` | Overdrive Level | Float | -24.0f, 12.0f, 0.1f | 0.0 | dB |
| `distortionEnabled` | Distortion | Bool | — | false | — |
| `distortionDrive` | Distortion Drive | Float | 0.0f, 36.0f, 0.1f | 12.0 | dB |
| `distortionShape` | Distortion Shape | Float | 0.0f, 100.0f, 0.1f | 50.0 | % |
| `distortionTone` | Distortion Tone | Float | 500.0f, 16000.0f, 1.0f, 0.35f | 7000.0 | Hz |
| `distortionMix` | Distortion Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `distortionLevel` | Distortion Level | Float | -24.0f, 12.0f, 0.1f | 0.0 | dB |
| `fuzzEnabled` | Fuzz | Bool | — | false | — |
| `fuzzDrive` | Fuzz Drive | Float | 0.0f, 36.0f, 0.1f | 18.0 | dB |
| `fuzzBias` | Fuzz Bias | Float | -100.0f, 100.0f, 0.1f | 0.0 | % |
| `fuzzTone` | Fuzz Tone | Float | 500.0f, 16000.0f, 1.0f, 0.35f | 4500.0 | Hz |
| `fuzzMix` | Fuzz Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `fuzzLevel` | Fuzz Level | Float | -24.0f, 12.0f, 0.1f | 0.0 | dB |
| `saturationEnabled` | Saturation | Bool | — | false | — |
| `exciterEnabled` | Harmonic Exciter | Bool | — | false | — |
| `exciterCutoff` | Exciter Crossover | Float | 1000.0f, 12000.0f, 1.0f, 0.35f | 4500.0 | Hz |
| `exciterDrive` | Exciter Drive | Float | 0.0f, 24.0f, 0.1f | 8.0 | dB |
| `exciterWarmth` | Exciter Warmth | Float | 0.0f, 100.0f, 0.1f | 65.0 | % |
| `exciterMix` | Exciter Mix | Float | 0.0f, 100.0f, 0.1f | 25.0 | % |
| `exciterLevel` | Exciter Level | Float | -12.0f, 12.0f, 0.1f | 0.0 | dB |
| `saturationDrive` | Saturation Drive | Float | 0.0f, 30.0f, 0.1f | 12.0 | dB |
| `saturationWarmth` | Saturation Warmth | Float | 0.0f, 100.0f, 0.1f | 55.0 | % |
| `saturationMix` | Saturation Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `saturationLevel` | Saturation Level | Float | -24.0f, 12.0f, 0.1f | 0.0 | dB |
| `chorusEnabled` | Chorus | Bool | — | false | — |
| `chorusRate` | Chorus Rate | Float | 0.1f, 8.0f, 0.01f | 0.8 | Hz |
| `chorusDepth` | Chorus Depth | Float | 0.0f, 100.0f, 0.1f | 55.0 | % |
| `chorusDelay` | Chorus Delay | Float | 5.0f, 25.0f, 0.1f | 15.0 | ms |
| `chorusMix` | Chorus Mix | Float | 0.0f, 100.0f, 0.1f | 35.0 | % |
| `chorusWidth` | Chorus Width | Float | 0.0f, 100.0f, 0.1f | 75.0 | % |
| `flangerEnabled` | Flanger | Bool | — | false | — |
| `flangerRate` | Flanger Rate | Float | 0.05f, 5.0f, 0.01f | 0.35 | Hz |
| `flangerDepth` | Flanger Depth | Float | 0.0f, 5.0f, 0.01f | 2.5 | ms |
| `flangerManual` | Flanger Manual | Float | 0.2f, 10.0f, 0.01f | 2.0 | ms |
| `flangerFeedback` | Flanger Feedback | Float | -95.0f, 95.0f, 0.1f | 35.0 | % |
| `flangerMix` | Flanger Mix | Float | 0.0f, 100.0f, 0.1f | 50.0 | % |
| `phaserEnabled` | Phaser | Bool | — | false | — |
| `phaserRate` | Phaser Rate | Float | 0.05f, 5.0f, 0.01f | 0.4 | Hz |
| `phaserDepth` | Phaser Depth | Float | 0.0f, 100.0f, 0.1f | 65.0 | % |
| `phaserCentre` | Phaser Centre | Float | 150.0f, 2500.0f, 1.0f, 0.35f | 700.0 | Hz |
| `phaserFeedback` | Phaser Feedback | Float | -90.0f, 90.0f, 0.1f | 35.0 | % |
| `phaserMix` | Phaser Mix | Float | 0.0f, 100.0f, 0.1f | 50.0 | % |
| `tremoloEnabled` | Tremolo | Bool | — | false | — |
| `tremoloRate` | Tremolo Rate | Float | 0.1f, 15.0f, 0.01f | 4.0 | Hz |
| `tremoloDepth` | Tremolo Depth | Float | 0.0f, 100.0f, 0.1f | 60.0 | % |
| `tremoloShape` | Tremolo Shape | Float | 0.0f, 2.0f, 1.0f | 0.0 | — |
| `tremoloStereo` | Tremolo Stereo | Float | 0.0f, 100.0f, 0.1f | 0.0 | % |
| `tremoloMix` | Tremolo Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `vibratoEnabled` | Vibrato | Bool | — | false | — |
| `vibratoRate` | Vibrato Rate | Float | 0.1f, 12.0f, 0.01f | 5.0 | Hz |
| `vibratoDepth` | Vibrato Depth | Float | 0.0f, 5.0f, 0.01f | 2.0 | ms |
| `vibratoStereo` | Vibrato Stereo | Float | 0.0f, 100.0f, 0.1f | 0.0 | % |
| `vibratoMix` | Vibrato Mix | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `tapeWowEnabled` | Tape Wow & Flutter | Bool | — | false | — |
| `tapeWowRate` | Tape Wow Rate | Float | 0.1f, 2.0f, 0.01f | 0.4 | Hz |
| `tapeWowDepth` | Tape Wow Depth | Float | 0.0f, 3.0f, 0.01f | 0.8 | ms |
| `tapeFlutterRate` | Tape Flutter Rate | Float | 3.0f, 12.0f, 0.01f | 6.0 | Hz |
| `tapeFlutterDepth` | Tape Flutter Depth | Float | 0.0f, 1.0f, 0.01f | 0.18 | ms |
| `tapeWowStereo` | Tape Wow Stereo | Float | 0.0f, 100.0f, 0.1f | 25.0 | % |
| `tapeWowMix` | Tape Wow Mix | Float | 0.0f, 100.0f, 0.1f | 20.0 | % |
| `delayEnabled` | Delay | Bool | — | false | — |
| `delayTime` | Delay Time | Float | 1.0f, 2000.0f, 0.1f, 0.35f | 375.0 | ms |
| `delayFeedback` | Delay Feedback | Float | 0.0f, 95.0f, 0.1f | 35.0 | % |
| `delayTone` | Delay Tone | Float | 500.0f, 16000.0f, 1.0f, 0.35f | 8000.0 | Hz |
| `delayMix` | Delay Mix | Float | 0.0f, 100.0f, 0.1f | 25.0 | % |
| `delayPingPong` | Delay Ping Pong | Bool | — | false | — |
| `reverbEnabled` | Reverb | Bool | — | false | — |
| `reverbDecay` | Reverb Decay | Float | 0.2f, 12.0f, 0.01f | 2.8 | s |
| `reverbDamping` | Reverb Damping | Float | 0.0f, 100.0f, 0.1f | 45.0 | % |
| `reverbWidth` | Reverb Width | Float | 0.0f, 100.0f, 0.1f | 100.0 | % |
| `reverbMix` | Reverb Mix | Float | 0.0f, 100.0f, 0.1f | 20.0 | % |
| `plateEnabled` | Plate Reverb | Bool | — | false | — |
| `plateDecay` | Plate Decay | Float | 0.3f, 8.0f, 0.01f | 2.5 | s |
| `plateDamping` | Plate Damping | Float | 0.0f, 98.0f, 0.1f | 35.0 | % |
| `plateWidth` | Plate Width | Float | 0.0f, 150.0f, 0.1f | 100.0 | % |
| `plateMix` | Plate Mix | Float | 0.0f, 100.0f, 0.1f | 20.0 | % |
| `hallEnabled` | Hall Reverb | Bool | — | false | — |
| `hallDecay` | Hall Decay | Float | 0.5f, 15.0f, 0.01f | 5.0 | s |
| `hallDamping` | Hall Damping | Float | 0.0f, 98.0f, 0.1f | 40.0 | % |
| `hallWidth` | Hall Width | Float | 0.0f, 150.0f, 0.1f | 115.0 | % |
| `hallMix` | Hall Mix | Float | 0.0f, 100.0f, 0.1f | 18.0 | % |
| `eqEnabled` | Three Band EQ | Bool | — | false | — |
| `eqLowGain` | EQ Low | Float | -18.0f, 18.0f, 0.1f | 0.0 | dB |
| `eqMidGain` | EQ Mid | Float | -18.0f, 18.0f, 0.1f | 0.0 | dB |
| `eqHighGain` | EQ High | Float | -18.0f, 18.0f, 0.1f | 0.0 | dB |
| `eqLowFrequency` | EQ Low Frequency | Float | 30.0f, 500.0f, 0.1f, 0.35f | 120.0 | Hz |
| `eqMidFrequency` | EQ Mid Frequency | Float | 100.0f, 10000.0f, 1.0f, 0.35f | 1000.0 | Hz |
| `eqHighFrequency` | EQ High Frequency | Float | 1000.0f, 18000.0f, 1.0f, 0.35f | 8000.0 | Hz |
| `eqLowQ` | EQ Low Q | Float | 0.2f, 4.0f, 0.01f | 0.707 | — |
| `eqMidQ` | EQ Mid Q | Float | 0.2f, 4.0f, 0.01f | 0.707 | — |
| `eqHighQ` | EQ High Q | Float | 0.2f, 4.0f, 0.01f | 0.707 | — |
| `shelfEqEnabled` | Low/High Shelf EQ | Bool | — | false | — |
| `lowShelfFrequency` | Low Shelf Frequency | Float | 30.0f, 1000.0f, 0.1f, 0.35f | 120.0 | Hz |
| `lowShelfGain` | Low Shelf Gain | Float | -18.0f, 18.0f, 0.1f | 0.0 | dB |
| `lowShelfSlope` | Low Shelf Slope | Float | 0.1f, 1.0f, 0.01f | 1.0 | — |
| `highShelfFrequency` | High Shelf Frequency | Float | 1000.0f, 18000.0f, 1.0f, 0.35f | 8000.0 | Hz |
| `highShelfGain` | High Shelf Gain | Float | -18.0f, 18.0f, 0.1f | 0.0 | dB |
| `highShelfSlope` | High Shelf Slope | Float | 0.1f, 1.0f, 0.01f | 1.0 | — |
| `highpassEnabled` | High Pass Filter | Bool | — | false | — |
| `highpassCutoff` | High Pass Cutoff | Float | 20.0f, 1000.0f, 0.1f, 0.35f | 80.0 | Hz |
| `lowpassEnabled` | Low Pass Filter | Bool | — | false | — |
| `lowpassCutoff` | Low Pass Cutoff | Float | 200.0f, 20000.0f, 1.0f, 0.35f | 12000.0 | Hz |
| `steepHighpassEnabled` | Steep High Pass | Bool | — | false | — |
| `steepHighpassCutoff` | Steep High Pass Cutoff | Float | 20.0f, 1000.0f, 0.1f, 0.35f | 80.0 | Hz |
| `steepLowpassEnabled` | Steep Low Pass | Bool | — | false | — |
| `steepLowpassCutoff` | Steep Low Pass Cutoff | Float | 200.0f, 20000.0f, 1.0f, 0.35f | 12000.0 | Hz |
| `notchEnabled` | Notch Filter | Bool | — | false | — |
| `notchFrequency` | Notch Frequency | Float | 20.0f, 18000.0f, 0.1f, 0.35f | 1000.0 | Hz |
| `notchQ` | Notch Q | Float | 0.5f, 20.0f, 0.01f, 0.5f | 8.0 | — |
| `tiltEnabled` | Tilt EQ | Bool | — | false | — |
| `tiltAmount` | Tilt Amount | Float | -12.0f, 12.0f, 0.1f | 0.0 | dB |

## Audit notes

- The current editor is a legacy fixed-layout editor with one-off controls and APVTS attachments.
- The current processor uses a fixed processing order; this inventory does not imply that a dynamic chain engine exists.
- The new screen-driven editor must initially act as a presentation/control layer over existing parameters. It must not claim repeated independent instances until the underlying DSP/state model supports them.
- Build success verifies compilation and configured DSP tests only; DAW automation/state round-trip still requires host validation.
