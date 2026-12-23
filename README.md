# Hunterice Records - GBDV 2

A compact, Windows-first VST3 universal audio multi-processor for guitar, bass, vocals, synthesizers, keyboards, drum buses and other mono/stereo sources. It is an audio effect, not an instrument. FL Studio is the first DAW validation target, with host-neutral VST3 compatibility as a design goal.

## Current verified state
- JUCE 8.0.4 / C++17 / CMake project.
- Windows x64 VST3 GitHub Actions build; mono and stereo layouts; parameter state persistence.
- Linked stereo/mono gate, downward expander and compressor with smoothed gain transitions.
- Lookahead sample-peak limiter with adjustable ceiling/release, linked detection, 5 ms latency reporting and click-smoothed enable/disable. This is not an oversampled true-peak limiter.
- Input and master gain stages with 20 ms smoothing; polarity inversion and stereo balance.
- Fixed-path DSP effects: gate, expander, compressor, sample-peak limiter, Transient Shaper, overdrive, distortion, fuzz, saturation, parallel Harmonic Exciter, chorus, flanger, phaser, tremolo, stereo Auto-Pan, vibrato, Tape Wow & Flutter, modulated two-pole Auto Filter, Bitcrusher with bit-depth and sample-rate reduction, sine-carrier Ring Modulator, split-band De-Esser, envelope-controlled Auto-Wah, stereo delay with ping-pong routing, algorithmic room reverb, independent algorithmic Plate Reverb and long-decay Hall Reverb, three-band parametric peaking EQ, low/high shelving EQ, gentle 6 dB/oct high-pass and low-pass filters, notch filter, Tilt EQ and mid/side Stereo Widener.
- Latest verified CI build #214 succeeded: Windows x64 VST3 compiled, the APVTS compatibility guard passed, DSP tests passed and the VST3 artifact was uploaded. [Actions run #214](https://github.com/Hunterice349/Hunterice-Records-GBDV2/actions/runs/51283979569). This confirms CI packaging, not operation inside FL Studio.
- Stages 88–102 are CI-verified through build #198. Stage 102 adds a dual-rotor Rotary Speaker effect. Stage 101 adds linked low, mid and high-band compression. Stage 96 adds dedicated second-order Butterworth 12 dB/octave high-pass and low-pass filters; Stage 97 adds low-frequency Bass Mono; Stage 98 adds an independent algorithmic Plate Reverb. Stage 98's bypass-tail correction is CI-verified in build #135.
- Stage 97 (Bass Mono) is CI-verified in build #124. It narrows only the low-frequency side component after stereo widening and before limiter detection. Stage 98 (Plate Reverb) passed Windows x64 CI build #134, including DSP tests and artifact packaging. The subsequent bypass-tail correction passed build #135.
- Important limitation: the current processor is still a fixed sequential signal path. The full reorderable chain, library insertion workflow, six-knob context mapping and preset browser are not yet implemented.

## Target compact control layout
A compact screen-led enclosure with three large encoders — PRESET, EFFECT and CHAIN — twelve context-sensitive parameter encoders, and one footswitch. PRESET browses firmware-style state presets; EFFECT browses the module library and its press action requests insertion; CHAIN selects a specific effect instance and its press action requests removal with undo/confirmation protection. The twelve small controls map to the selected module's parameters, with additional screen pages for larger parameter sets. Unused controls are visibly inactive. All encoder travel is bounded from minimum to maximum, not endless 360-degree rotation.

The first compact screen-driven editor scaffold is now implemented: 27 pages expose existing DSP parameter groups, with twelve contextual controls and APVTS attachments preserving host automation. A legacy-interface fallback remains available. This is not yet the complete target layout: the three functional PRESET / EFFECT / CHAIN encoders, dynamic chain engine, preset browser, footswitch and production artwork are still outstanding.

## Processing concept
The intended design is input trim → ordered, reorderable effect chain → output/master stage. The chain will have a bounded capacity and CPU/resource guard. Presets store effect IDs, order, bypass states and parameter values—not audio. Presets and optional assets are loaded on demand. This is the target architecture, not the current implementation.

## Effect catalogue
- Utility: trim, polarity, stereo balance and gate.
- Dynamics: expander, compressor, sample-peak limiter and Transient Shaper (stage 88; CI verified).
- Drive: overdrive, distortion, fuzz, saturation and parallel Harmonic Exciter.
- Filters/EQ: three-band parametric EQ, low/high shelving EQ, gentle 6 dB/oct high-pass and low-pass, dedicated 12 dB/oct Butterworth high-pass and low-pass, notch filter, Tilt EQ and modulated Auto Filter.
- Envelope effects: Auto-Wah with a resonant state-variable band-pass filter.
- Modulation: chorus, flanger, phaser, tremolo, stereo Auto-Pan, vibrato, Tape Wow & Flutter, dual-rotor Rotary Speaker and Ring Modulator.
- Multiband dynamics: linked three-band compressor with independent low/mid/high gain reduction.
- Time/space: stereo delay with feedback filtering and ping-pong routing; algorithmic room reverb, a separate dense-delay Plate Reverb a long-decay Hall Reverb (stage 99; CI verified in build #149).
- Spatial: mid/side Stereo Widener and Bass Mono (low-frequency side reduction with preserved upper stereo).
- Planned: amp processing, cabinet/IR loader, reorderable chain engine, presets and vocal/creative transformations.

An effect is considered implemented only when its DSP, parameters, state restore, mono/stereo behavior and CPU cost are validated.

## Stability requirements
No allocation, disk/network I/O, mutex wait or blocking work in the audio callback. Parameter smoothing, click-free bypass and chain changes, safe background asset loading, accurate latency/tail reporting, bounded resource use and robust state validation are required. The plugin must continue processing with its editor closed.

## Development stages
See [ARCHITECTURE.md](ARCHITECTURE.md) for the full design, DSP safety rules, effect catalogue and acceptance gates:
1. Build foundation — complete.
2. Product shell and parameter model — partial; current UI exposes individual controls, not the final hardware workflow.
3. Reorderable chain engine — not yet implemented.
4. Core utility, drive, dynamics, EQ and filters — fixed-path effects implemented and extended.
5. Modulation, time and spatial effects — chorus, flanger, phaser, tremolo, vibrato, stereo delay, algorithmic room reverb, Plate Reverb and Stereo Widener have successful CI builds; Hall Reverb is CI-verified in build #149. Rotary Speaker (stage 102) is implemented and CI-verified in build #198.
6. Amp, cabinet and IR — planned.
7. Presets and library workflow — planned.
8. Optimization and DAW validation — ongoing; real-host testing is still required.

## Product interface direction

GBDV 2 is being redesigned as a compact guitar stompbox interface: one screen, two context-sensitive rotary encoders and one footswitch. The screen will host effect browsing, full parameter editing, signal-path status and presets. See [PEDAL_UI_SPEC.md](PEDAL_UI_SPEC.md) for the design baseline. This is the target design; screen navigation and dynamic parameter editing are not yet implemented. Existing DSP and APVTS parameter IDs are being preserved during the UI transition.

## Build
Use CMake 3.22+ and a supported Visual Studio C++ toolchain:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target HUNTERICE_GBDV_2_VST3
```

JUCE is fetched at configure time from its pinned upstream tag.


### Stage 100 — Tape Wow & Flutter

Adds a tape-style pitch-instability effect using separate slow wow and fast flutter LFOs driving a preallocated fractional-delay line. Controls: Wow Rate (0.1–2 Hz), Wow Depth (0–3 ms), Flutter Rate (3–12 Hz), Flutter Depth (0–1 ms), Stereo Phase (0–100%) and Mix (0–100%). The effect is bypassed by default, parameter transitions are smoothed, delay reads are interpolated, and the modulation delay is bounded to prevent invalid buffer reads. Delay memory is allocated only in `prepareToPlay`; no callback allocations are introduced. DSP tests cover neutral delay, modulation bounds and non-finite fallback. Stage 100 CI verification passed in build #162.


### Stage 102 — Rotary Speaker (CI verified in build #198)

Adds a dual-rotor rotary speaker effect with separate low-frequency drum and high-frequency horn rates. A complementary one-pole split feeds independently modulated rotor gains, with stereo phase offset for rotating movement. Rate changes are smoothed over 350 ms to emulate mechanical acceleration and braking; depth and wet mix are smoothed, and the effect is bypassed by default. The crossover coefficient is calculated once per block, state is fixed-size, and the audio callback allocates no memory. DSP tests cover transparent zero depth, finite/bounded gains and stereo movement. Windows x64 CI build #198 passed compilation, DSP tests and artifact packaging.

### Stage 101 — Three-Band Compressor

Adds linked low/mid/high compression using complementary one-pole crossover splits. Each band has its own linked stereo envelope and gain reduction; crossovers, threshold, ratio, attack, release and wet mix are exposed. The effect is bypassed by default, transitions are smoothed, and all state is fixed-size with no callback allocation. DSP tests cover silence, unity ratio, gain reduction bounds and non-finite detector fallback. Windows x64 CI verification passed in build #172; real-host DAW validation remains outstanding.
