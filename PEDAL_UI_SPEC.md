# GBDV 2 — Guitar Pedal Interface Specification

Status: Stage 103 design baseline. This document describes the target UI; it does not claim the screen-driven interface is already implemented.

## Physical face

- One compact stompbox-style metal enclosure.
- One integrated colour display, occupying the upper/central face.
- Exactly two rotary encoders below the display.
- One footswitch at the bottom.
- No other permanent knobs, sliders or banks of buttons.
- Industrial, legible design; controls must remain usable at common plugin window sizes.

## Screen pages

1. **Performance** — current preset, selected effect, signal-path summary, bypass state and two encoder assignments.
2. **Effects** — catalogue grouped into Drive, Distortion/Fuzz, Modulation, Delay, Reverb/Space, Filter/EQ, Dynamics, Pitch/Special and Utility.
3. **Effect editor** — every parameter for the selected effect, with name, value, unit and appropriate control. The screen is not limited to two parameters.
4. **Signal path** — display actual processing order and per-effect bypass. Reordering is disabled until the DSP chain engine supports it.
5. **Presets** — browse and recall presets; save and rename user presets when persistence is implemented.
6. **System** — input/output level, sample rate, block size, latency and version/diagnostics.

## Physical controls

- Encoder A and Encoder B are context-sensitive and edit the two focused parameters shown on screen.
- Encoder movement is bounded; minimum and maximum have clear end stops and values remain visible.
- Pressing an encoder may be used for focus/confirm only where the screen explicitly advertises it.
- Footswitch toggles the selected effect on the effect-edit page; on the performance page it toggles the active preset/chain bypass. The exact action is always shown on screen.
- All actions must update the same APVTS parameters that DSP and host automation use.

## Compatibility and safety

- Preserve existing APVTS parameter IDs and serialized state.
- Do not remove or bypass existing DSP features during UI refactoring.
- No audio-thread allocations, locks, file access or editor dependencies.
- UI scaling preserves proportions and saved window size is range-checked.
- Bypass and parameter transitions must be click-free.
- The current DSP path is fixed-order. UI must not imply live chain reordering before a real bounded chain engine is implemented.
- CI build and DSP tests are required; successful CI is not a substitute for FL Studio/Ableton testing.

## Implementation order

1. Add a compact pedal shell and screen navigation without changing DSP.
2. Add dynamic screen parameter editors and two APVTS-bound encoder assignments.
3. Add footswitch actions with explicit state feedback and click-free transitions.
4. Add preset persistence and safe state migration.
5. Implement a bounded chain engine before enabling visual reordering.
