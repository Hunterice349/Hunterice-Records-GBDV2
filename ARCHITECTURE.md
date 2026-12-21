# GBDV 2 — Architecture and Product Specification

## Product
Hunterice Records - GBDV 2 is a compact, low-latency, universal audio multi-processor VST3 for guitar, bass, vocals, synthesizers, keyboards, drum buses and other mono/stereo sources. It is an audio effect, not an instrument. Windows x64 and FL Studio are the first validation targets; the design must remain host-neutral for other VST3 DAWs.

## Hardware-style control surface
The target control layout is fixed as follows:
- PRESET encoder: browse and load factory/user presets. Presets store chain topology and parameter values, never audio.
- LIBRARY encoder: browse the effect catalogue. Press to insert the highlighted effect at the selected insertion point.
- CHAIN SELECT encoder: select an existing effect card in the chain.
- MASTER encoder: final output level, independent of per-effect controls.
- Six SMART KNOBS: context-sensitive controls for the selected effect. The screen always displays each current label and value. The knobs retain fixed minimum/maximum travel; they are not endless 360-degree controls.
- POSITION slider: move the selected effect to another chain position. DSP order and screen order must always match.
- FS1: bypass the selected effect with click-free transitions.
- FS2: global bypass with click-free transitions.
- Main screen: library browsing, chain cards, selected effect, parameter names/values, preset name and bypass state.

These are product requirements; the current UI does not yet implement the complete hardware-style workflow.

## Implemented EQ and filters
The three-band parametric peaking EQ provides independent low/mid/high frequency, gain and Q controls. The high-pass and low-pass filters use one-pole processing (6 dB/octave), with per-channel state and smoothed enable/cutoff changes; they are gentle tone-shaping filters, not steep surgical filters. The low/high shelving EQ uses RBJ biquads. The notch filter uses an RBJ biquad with adjustable centre frequency and Q; coefficients update once per audio block, so fast automated sweeps still require listening tests in real hosts. The Tilt EQ is a complementary one-pole low/high split around a fixed 1 kHz pivot, with a -12 to +12 dB control.

## Bitcrusher (stage 90 — CI verified in build #92)
Bitcrusher provides a symmetric 4–16 bit quantizer and sample-and-hold downsampling from 1x to 32x. Per-channel held samples, bounded integer counters, smoothed bit-depth/rate/mix parameters and a dry/wet blend avoid callback allocation and keep the effect bypassed by default. It is intentionally a digital lo-fi effect; no oversampling or anti-alias reconstruction is claimed. Windows x64 CI build #92 passed, including DSP tests and artifact packaging; DAW validation remains outstanding.

## Auto-Pan (stage 94 — CI verified in build #109)
A stereo LFO gain modulator moves the left and right channels independently. Rate (0.05–10 Hz), depth, stereo phase spread (0–180 degrees) and wet/dry mix are adjustable. At 180 degrees the channels alternate; at 0 degrees they move together. All controls are smoothed, the effect is bypassed by default, and mono layouts are left unchanged. It uses no delay buffers or callback allocations.

## Auto-Wah (stage 93 — CI verified in build #107)
An envelope-controlled wah uses a topology-preserving-transform state-variable band-pass filter. The linked mono/stereo input envelope sweeps the centre frequency upward over a bounded 0.5–4 octave range. Base frequency, sweep range, sensitivity, resonance and wet/dry mix are adjustable and smoothed. The filter uses two state variables per channel, no delay buffers and no callback allocation. It is bypassed by default; host/DAW listening and CPU validation remain outstanding.

## De-Esser (stage 92 — CI verified in build #96)
A split-band de-esser detects linked high-frequency energy above an adjustable 3.5–12 kHz crossover and attenuates only that band. Threshold and maximum reduction are adjustable; reduction is capped at 18 dB. The detector uses a 1 ms attack and 80 ms release. Frequency, threshold, amount and enable mix are smoothed. The effect adds no latency or delay buffers and is bypassed by default. It is a compact broadband detector/split-band reducer, not a multiband dynamics processor.

## Ring Modulator (stage 91 — CI verified in build #94)
A sine-carrier ring modulator multiplies the signal by a continuous 20–2000 Hz carrier. The stereo phase control offsets the right channel up to 180 degrees; a dry/wet control blends the processed signal. Frequency, stereo spread and mix are smoothed. The effect uses no delay buffers or callback allocations and is bypassed by default. It creates metallic, bell-like or dissonant sidebands; it is not a pitch shifter.

## Auto Filter (stage 89 — CI verified in build #91)
The Auto Filter is a two-cascade one-pole low-pass (12 dB/octave nominal) with sine LFO and linked input-envelope modulation. The cutoff is bounded below 40% of sample rate and below 18 kHz; base cutoff, rate, depth, envelope amount and mix are smoothed. LFO and envelope each move the cutoff by up to two octaves. It uses two per-channel states and a linked envelope follower, with no delay buffers or callback allocation. It is intentionally non-resonant, not a ladder filter.

## Stereo Widener (stage 87 — CI verified in build #88)
The Stereo Widener uses a mid/side width control from 0% (mono fold-down) through 100% (identity) to 200% (double side component). It is active only for stereo layouts; mono processing is unchanged. Width is smoothed over 20 ms and enable/disable over 10 ms. The widened signal is placed after master gain and before the existing linked sample-peak lookahead limiter, so width increases are included in peak detection. It adds no buffers, latency, or callback allocations. The first CI attempt failed a DSP assertion; the corrected assertion passed in build #88.

## Signal and processing model
Current implementation (fixed path, not yet reorderable): input trim → polarity inversion → three-band peaking EQ → low/high shelving EQ → gentle high-pass → gentle low-pass → notch filter → Tilt EQ → linked gate → linked downward expander → linked Transient Shaper → Bitcrusher → modulated two-pole Auto Filter → envelope-controlled Auto-Wah → split-band De-Esser → linked compressor → overdrive → distortion → fuzz → saturation → chorus → flanger → phaser → tremolo → stereo Auto-Pan → vibrato → Ring Modulator → stereo delay → algorithmic room reverb → output/master gain → stereo widener → 5 ms lookahead sample-peak limiter → stereo balance. The limiter reports fixed latency even while bypassed to avoid host latency jumps. It is a sample-peak limiter, not an oversampled true-peak limiter.

The intended chain is modular and reorderable, but this engine is not implemented yet. The current effects run in the fixed order stated above. Do not describe the current UI as an effect library or a reorderable chain. A future chain engine must use bounded slots and CPU/resource guards; insertion and reordering must update the visual and DSP order atomically.

## Effect catalogue
1. Utility: input/master trim, polarity, stereo balance and gate.
2. Dynamics: downward expander, Transient Shaper, compressor and lookahead sample-peak limiter.
3. Drive: overdrive, distortion, fuzz and saturation.
4. Filters/EQ: three-band parametric EQ, low/high shelving EQ, gentle high-pass/low-pass, notch, Tilt EQ and modulated Auto Filter.
5. Modulation: chorus, flanger, phaser, tremolo, stereo Auto-Pan, vibrato and Ring Modulator.
6. Time/space: stereo delay with ping-pong routing and algorithmic room reverb.
7. Spatial: mid/side Stereo Widener.
8. Planned: steeper filter variants, plate/hall reverb, amp models, cabinet convolution/IR loader, bass shaping and vocal/creative transformations.

## Six-knob mapping
Each effect should expose a compact, curated set of up to six primary controls. Unused controls must be visibly inactive, not silently mapped to unrelated parameters. Fine parameter editing can also be available on the screen. Parameter names, units and values must update when the selected effect changes. This mapping is not yet implemented.

## Presets and state
A preset should contain a versioned schema, effect identifiers, chain order, bypass states and parameter values. It does not contain rendered audio. Factory and user presets should be stored as compact files on disk and loaded on demand; the plugin must not preload a large library into RAM. State restore must validate IDs, versions, parameter ranges and missing effects.

## Real-time safety requirements
- No heap allocation, file access, mutex waits, network calls or blocking operations in the audio callback.
- Smooth parameter changes to avoid zipper noise and clicks.
- Resource-heavy assets (especially cabinet IRs) are prepared off the audio thread and swapped safely.
- Explicit mono/stereo handling, denormal protection, finite-value protection and bounded processing.
- Report latency and tail length accurately when applicable.
- Bypass, chain edits and preset changes must not create discontinuities.
- Audio processing must continue if the editor is closed.
- Host automation and saved state must remain stable across releases.

## Portability and footprint
- Windows x64 VST3 first; avoid host-specific assumptions.
- No mandatory online service, cloud model, subscription or network dependency.
- Keep the binary and installed assets lean; share DSP code and UI resources; load optional large IR/preset content only when requested.
- Install location must be relocatable and must not assume a fixed C: drive.
- JUCE is pinned to a known version; dependency upgrades are deliberate and build-tested.

## Delivery stages and acceptance gates
### Stage 1 — Build foundation (complete)
JUCE/CMake project, Windows x64 VST3 CI, mono/stereo layout, state serialization and basic input/output gain.

### Stage 2 — Product shell and parameter model
Implement the full hardware-style screen and controls, persistent sizing, fixed-range encoder behavior, screen navigation, selected-effect model and host-automatable parameters. No unfinished control may pretend to process audio.

### Stage 3 — Chain engine
Implement bounded chain slots, stable effect IDs, insertion/removal/reordering, per-effect bypass, global bypass, click-free transitions and state migration. Add automated tests for order and state restoration.

### Stage 4 — Core effects
The current fixed path includes trim, polarity, gate, downward expander, compressor, master gain, stereo balance and a lookahead sample-peak limiter. Add and validate remaining utility, drive, dynamics, EQ and filter processing with parameter smoothing, mono/stereo tests, CPU checks and null/edge-case tests.

### Stage 4b — Transient dynamics
Stage 88 adds a linked-envelope Transient Shaper to the fixed signal path. Windows CI build #90 passed, including DSP tests and artifact packaging; this does not imply DAW validation.

### Stage 5b — Modulated filtering
Stage 89 adds a non-resonant two-pole Auto Filter with sine LFO and linked envelope modulation. Windows CI build #91 passed, including DSP tests and artifact packaging; DAW validation remains outstanding.

### Stage 6a — Digital degradation
Stage 90 adds a Bitcrusher with symmetric bit-depth quantization and sample-and-hold downsampling. Windows CI build #92 passed, including DSP tests and artifact packaging.

### Stage 6b — Ring modulation
Stage 91 adds a sine-carrier Ring Modulator with frequency, stereo phase spread and dry/wet controls. Corrected processor and editor wiring passed Windows x64 CI build #94.

### Stage 5 — Modulation, time and spatial effects
Chorus, flanger, phaser, tremolo, vibrato, stereo delay, algorithmic room reverb and Stereo Widener are implemented in the fixed DSP path with successful Windows CI builds. These tests do not replace full callback stress tests or DAW validation.

### Stage 6e — Auto-Pan (complete)
Stage 94 adds stereo LFO panning with rate, depth, phase spread and wet/dry controls. It is bypassed by default, smoothed, mono-transparent and has no callback allocations. Windows x64 CI build #109 passed, including DSP tests and artifact packaging; DAW validation remains outstanding.

### Stage 6d — Auto-Wah
Stage 93 adds an envelope-controlled TPT state-variable band-pass wah with adjustable base frequency, sweep range, sensitivity, resonance and mix. Windows x64 CI build #107 passed, including DSP tests and artifact packaging; DAW validation remains outstanding.

### Stage 6c — De-Esser (complete)
Stage 92 adds a split-band De-Esser with linked high-frequency detection, adjustable crossover, threshold and bounded reduction. Windows x64 CI build #96 passed, including DSP tests and artifact packaging; DAW validation remains outstanding.

### Stage 6 — Amp, cabinet and IR
Add amp/cabinet processing and optional user IR loading. Load/decode/precompute off the audio thread; validate sample rates, channel counts, file sizes and memory limits.

### Stage 7 — Presets and library workflow
Factory/user preset browser, versioned compact files, save/rename/delete, safe migration and no bulk RAM loading.

### Stage 8 — Optimization and host validation
Profile CPU and memory, verify install paths on different drives, test FL Studio first and then other VST3 hosts, check automation, reopen/restore, mono/stereo, sample rates and block sizes.

## Release gate
A successful GitHub Actions build proves compilation and packaging only. A release is not called DAW-validated until the VST3 is installed and exercised in a real host. Every stage must preserve the last known successful build and must not replace working behavior with placeholders.
