# Hunterice Records - GBDV 2

A compact, Windows-first VST3 universal audio multi-processor for guitar, bass, vocals, synthesizers, keyboards, drum buses and other mono/stereo sources. It is an audio effect, not an instrument. FL Studio is the first DAW validation target, with host-neutral VST3 compatibility as a design goal.

## Current verified state
- JUCE 8.0.4 / C++17 / CMake project.
- Windows x64 VST3 GitHub Actions build.
- Mono and stereo layouts.
- Parameter state persistence.
- Linked stereo/mono gate, downward expander and compressor with smoothed gain transitions.
- Lookahead sample-peak limiter with adjustable ceiling/release, linked detection, 5 ms latency reporting and click-smoothed enable/disable.
- Basic input and output gain processing, now with a 20 ms shared gain ramp to reduce clicks/zipper noise during automation.
- Initial dark hardware-inspired interface.
- Latest verified CI build #86 succeeded: Windows x64 VST3 compiled, DSP tests passed and the VST3 artifact uploaded (2,367,106 bytes). This confirms CI packaging, not operation inside FL Studio.
- Implemented fixed-path DSP effects: gate, expander, compressor, sample-peak limiter, overdrive, distortion, fuzz, saturation, chorus, flanger, phaser, tremolo, vibrato, stereo delay with ping-pong routing, algorithmic room reverb, three-band parametric peaking EQ, low/high shelving EQ, and gentle 6 dB/oct high-pass and low-pass filters. A narrow-band notch filter is verified in stage 85; stage 86 adds a one-control Tilt EQ, also CI-verified. Stage 87 adds a mid/side Stereo Widener and awaits CI verification.
- Important limitation: the current processor is still a fixed sequential signal path. The full reorderable chain, library insertion workflow, six-knob context mapping and preset browser are not yet implemented.

## Product control layout
PRESET encoder, LIBRARY encoder (press to insert effect), CHAIN SELECT encoder, MASTER encoder, six context-sensitive SMART KNOBS, POSITION slider, FS1 selected-effect bypass, FS2 global bypass and one screen for library, chain, selected effect, parameter values and preset status.

The six smart knobs display their current parameter labels and values. Their travel is bounded (minimum to maximum), not endless 360-degree rotation. The screen order and actual DSP order must always agree.

## Processing concept
Input trim → ordered, reorderable effect chain → output/master stage. The chain will have a bounded capacity and CPU/resource guard. Presets store effect IDs, order, bypass states and parameter values—not audio. Presets and optional assets are loaded on demand.

## Effect catalogue (phased)
- Utility: trim, polarity, mono/stereo tools, pan/balance, gate.
- Dynamics: compressor, limiter, expander.
- Drive: overdrive, distortion, fuzz, saturation.
- Filters/EQ: three-band parametric peaking EQ, adjustable low/high shelving EQ, gentle 6 dB/oct high-pass and low-pass filters implemented; notch filter (stage 85), one-knob Tilt EQ (stage 86), and mid/side Stereo Widener (stage 87; CI pending).
- Modulation: chorus, flanger, phaser, tremolo and vibrato.
- Time/space: stereo delay with feedback filtering and ping-pong routing; algorithmic room reverb with decay, damping, width and wet mix.
- Time/space: delay variants and reverb.
- Guitar/bass: amp processing, cabinet and optional IR loader.
- Vocal/creative: additional transformations after quality and latency validation.

Effects will be added in tested groups. A catalogue entry is not considered implemented until its DSP, parameters, state restore, mono/stereo behavior and CPU cost are validated.

## Stability requirements
No allocation, disk/network I/O, mutex wait or blocking work in the audio callback. Parameter smoothing, click-free bypass and chain changes, safe background asset loading, accurate latency/tail reporting, bounded resource use and robust state validation are required. The plugin must continue processing with its editor closed.

## Development stages
See [ARCHITECTURE.md](ARCHITECTURE.md) for the full design, DSP safety rules, effect catalogue and acceptance gates:
1. Build foundation — complete.
2. Product shell and parameter model — partial; current UI exposes individual controls, not the final hardware workflow.
3. Reorderable chain engine — not yet implemented.
4. Core utility, drive and dynamics — fixed-path effects implemented; core EQ and filter stages are implemented and being extended.
5. Modulation and time — chorus, flanger, phaser, tremolo, vibrato, stereo delay and algorithmic room reverb have successful CI builds.
6. Amp, cabinet and IR.
7. Presets and library workflow.
8. Optimization and DAW validation.

## Build
Use CMake 3.22+ and a supported Visual Studio C++ toolchain:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target HUNTERICE_GBDV_2_VST3
```

JUCE is fetched at configure time from its pinned upstream tag.


Delay feedback is bounded to 95%; stereo delay buffers are allocated during preparation, not in the real-time audio callback. The first Delay CI attempt exposed and fixed a local variable-name collision with the existing limiter delay line; the corrected revision is pending Windows CI verification.
