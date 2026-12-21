# GBDV 2 — Architecture and Product Specification

## Product
Hunterice Records - GBDV 2 is a compact, low-latency, universal audio multi-processor VST3 for guitar, bass, vocals, synthesizers, keyboards, drum buses and other mono/stereo sources. It is an audio effect, not an instrument. Windows x64 and FL Studio are the first validation targets; the design must remain host-neutral for other VST3 DAWs.

## Hardware-style control surface
The control layout is fixed as follows:
- PRESET encoder: browse and load factory/user presets. Presets store chain topology and parameter values, never audio.
- LIBRARY encoder: browse the effect catalogue. Press to insert the highlighted effect at the selected insertion point.
- CHAIN SELECT encoder: select an existing effect card in the chain.
- MASTER encoder: final output level, independent of per-effect controls.
- Six SMART KNOBS: context-sensitive controls for the selected effect. The screen always displays each current label and value. The knobs retain fixed minimum/maximum travel; they are not endless 360-degree controls.
- POSITION slider: move the selected effect to another chain position. DSP order and screen order must always match.
- FS1: bypass the selected effect with click-free transitions.
- FS2: global bypass with click-free transitions.
- Main screen: library browsing, chain cards, selected effect, parameter names/values, preset name and bypass state.

## Implemented EQ and high-pass filter
The three-band parametric peaking EQ provides independent low/mid/high frequency, gain and Q controls. Frequency ranges are 30–500 Hz, 100–10000 Hz and 1000–18000 Hz; gain is ±18 dB and Q is 0.2–4.0. It uses RBJ peaking biquads, separate per-channel filter state, finite-value protection and an enable ramp. Coefficients are recalculated once per audio block; rapid frequency automation should be checked in real hosts for zippering. The high-pass filter uses a smoothed one-pole low-pass subtraction (6 dB/octave), with a 20–1000 Hz cutoff control, per-channel state and a 10 ms click-reduced enable ramp. The low-pass filter uses the matching one-pole low-pass output with a 200–20000 Hz cutoff control, per-channel state, 20 ms coefficient smoothing and a 10 ms click-reduced enable ramp. Both filters keep their states warm while bypassed; they are gentle 6 dB/octave tone-shaping filters, not steep surgical filters.

## Notch filter (stage 85 — CI verified)
The notch uses an RBJ biquad with adjustable centre frequency (20–18000 Hz) and Q (0.5–20). Higher Q values produce a narrower cut. It has independent mono/stereo state, finite-value protection and a 10 ms enable/disable crossfade. Coefficients are updated once per audio block, so fast automated frequency/Q sweeps still require listening tests in real hosts for zippering. The filter adds no latency and allocates no memory in the audio callback.

## Tilt EQ (stage 86)
One control spans -12 dB (darker) to +12 dB (brighter) around a fixed 1 kHz pivot. A complementary one-pole low/high split applies equal and opposite half-tilt gains. The amount is smoothed over 20 ms, enable/disable over 10 ms, filter state remains warm while bypassed, and processing is allocation-free. The pivot is fixed; this is broad tone shaping, not a surgical EQ.

## Stereo Widener (stage 87)
The Stereo Widener uses a mid/side width control from 0% (mono fold-down) through 100% (identity) to 200% (double side component). It is active only for stereo layouts; mono processing is unchanged. Width is smoothed over 20 ms and enable/disable over 10 ms. The widened signal feeds the existing linked sample-peak limiter, so width increases are included in peak detection. No buffers, latency, or callback allocations are added.

## Signal and processing model
Current implementation (fixed path, not yet reorderable): input trim → polarity inversion → three-band peaking EQ → low/high shelving EQ → gentle high-pass → gentle low-pass → notch filter → Tilt EQ → linked gate → linked downward expander → linked compressor → overdrive → distortion → fuzz → saturation → chorus → flanger → phaser → tremolo → vibrato → stereo delay → algorithmic room reverb → output/master gain → 5 ms lookahead sample-peak limiter → stereo widener → stereo balance. The limiter reports fixed latency even while bypassed to avoid host latency jumps. The limiter reports its fixed latency to the host, including while bypassed, to avoid latency changes during automation.
The intended chain is modular and reorderable, but this engine is not implemented yet. The current effects run in the fixed order stated above. Do not describe the current UI as an effect library or a reorderable chain. A future chain engine must use bounded slots and CPU/resource guards; insertion and reordering must update the visual and DSP order atomically.

## Initial effect catalogue
Effects are introduced in validated groups, not all at once:
1. Utility: input/output trim, polarity, mono/stereo utility, pan/balance, simple gate.
2. Dynamics: compressor and lookahead peak limiter are implemented in the current fixed processing path; a downward expander is implemented as a separate stage after the gate.
3. Drive: soft/hard clipping, overdrive, distortion, fuzz, saturation.
4. Filters/EQ: three-band parametric peaking EQ, low/high shelving EQ, gentle 6 dB/oct high-pass and low-pass filters, and a narrow-band notch filter are implemented; stage 86 adds a one-control Tilt EQ (CI verified); stage 87 adds a mid/side Stereo Widener (CI pending); steeper filter variants remain planned.
5. Modulation: chorus, flanger, phaser, tremolo, vibrato and stereo delay with ping-pong routing and algorithmic room reverb have been added to the fixed DSP path.
6. Time/space: delay, ping-pong delay, room/plate/hall reverb.
7. Guitar/bass: amp models, cabinet convolution/IR loader, bass shaping.
8. Vocal/special: pitch/formant-oriented effects and creative transformations, only after latency/quality validation.
Each effect has documented parameter ranges, sensible defaults, mono/stereo behavior, CPU cost and latency behavior.

## Six-knob mapping
Each effect exposes a compact, curated set of up to six primary controls. Unused controls are visibly inactive, not silently mapped to unrelated parameters. Fine parameter editing can also be available on the screen. Parameter names, units and values must update when the selected effect changes.

## Presets and state
A preset contains a versioned schema, effect identifiers, chain order, bypass states and parameter values. It does not contain rendered audio. Factory and user presets are stored as compact files on disk and loaded on demand; the plugin must not preload a large library into RAM. State restore validates IDs, versions, parameter ranges and missing effects. Unknown effects are skipped safely with a useful warning rather than crashing the host.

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
The current fixed path includes input trim, polarity, gate, downward expander, compressor, master gain, stereo balance and a lookahead sample-peak limiter. The limiter has a -12 to 0 dBFS ceiling, 10–500 ms release, linked mono/stereo peak detection, a 5 ms lookahead delay, smoothed enable/disable and host latency reporting. It is a sample-peak limiter, not an oversampled true-peak limiter. The expander has threshold, ratio, attenuation range, attack and release controls; it is a separate downward-expansion stage and does not replace the gate.
Add remaining utility, filters, gate, drive and dynamics with parameter smoothing, mono/stereo tests, CPU checks and null/edge-case tests.

### Stage 5 — Modulation and time effects
Chorus, flanger, phaser, tremolo, vibrato, stereo delay and algorithmic room reverb are implemented in the fixed DSP path. these effects have successful Windows CI builds. The current tests do not replace full callback stress tests or DAW validation.

### Stage 6 — Amp, cabinet and IR
Add amp/cabinet processing and optional user IR loading. Load/decode/precompute off the audio thread; validate sample rates, channel counts, file sizes and memory limits.

### Stage 7 — Presets and library workflow
Factory/user preset browser, versioned compact files, save/rename/delete, safe migration and no bulk RAM loading.

### Stage 8 — Optimization and host validation
Profile CPU and memory, verify install paths on different drives, test FL Studio first and then other VST3 hosts, check automation, reopen/restore, mono/stereo, sample rates and block sizes.

## Release gate
A successful GitHub Actions build proves compilation and packaging only. A release is not called DAW-validated until the VST3 is installed and exercised in a real host. Every stage must preserve the last known successful build and must not replace working behavior with placeholders.
