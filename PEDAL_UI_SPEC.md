# GBDV 2 — Guitar Pedal Interface Specification

Status: Stage 103 design baseline. The current editor is still the legacy parameter-heavy UI; this specification defines the replacement target and does not claim the screen-driven interface is already implemented.

## Physical face

- Compact stompbox-style metal enclosure, inspired by the usability of modern compact multi-effects units but not a clone of any product.
- Integrated colour display with effect chain, effect catalogue, full parameter editor, preset browser and system information.
- Two physical rotary encoders below the display and one footswitch.
- No permanent bank of per-effect knobs. All effect parameters remain accessible on the display.
- Production chassis, display and control artwork supplied by the user must be used as actual image layers, not redrawn approximations.

## Screen pages

1. **Performance** — current preset, selected effect, signal-path summary, bypass state and encoder assignments.
2. **Effects** — catalogue grouped into Drive, Distortion/Fuzz, Modulation, Delay, Reverb/Space, Filter/EQ, Dynamics, Pitch/Special and Utility.
3. **Effect editor** — every parameter for the selected effect, with name, value, unit and appropriate on-screen control. The editor must support scrolling where needed.
4. **Signal path** — display actual processing order and per-effect bypass. Reordering is disabled until the DSP chain engine supports it.
5. **Presets** — browse and recall presets; save and rename user presets when persistence is implemented. Target capacity: 200–300 lightweight parameter-state presets.
6. **System** — input/output level, sample rate, block size, latency and version/diagnostics.

## Physical controls

- Encoder A: PRESET navigation/selection on the performance page; context-sensitive screen action on other pages, with its assignment always visible.
- Encoder B: MASTER VOLUME on the performance page; context-sensitive screen action on other pages, with its assignment always visible.
- Encoder press actions are permitted only when the screen explicitly displays the action.
- The display provides access to all parameters, not just the two physical encoder assignments.
- Every control updates the existing APVTS parameter used by DSP and host automation.

## Bounded knob artwork

- Rotation is bounded: minimum is the left endpoint, maximum is the right endpoint; no 360-degree continuous rotation.
- The white line/dot marker is baked into the supplied knob artwork and rotates together with the knob image.
- Calibrate the rotation pivot to the actual artwork. Do not assume the geometric image centre is the visual pivot.
- Map normalized parameter value to the calibrated angular range; clamp at both endpoints.
- Mouse/touch drag and fine wheel adjustment must not allow the knob to pass its stops. Numeric value entry remains available where appropriate.
- Reusing one knob image must not couple the values or rotation state of separate controls.

## Compatibility and safety

- Preserve all existing APVTS parameter IDs, host automation, and serialized state.
- Do not remove or bypass existing DSP features during UI refactoring.
- No audio-thread allocations, locks, file access or editor dependencies.
- UI scaling preserves proportions and saved window size is range-checked.
- Bypass and parameter transitions must be click-free.
- The current DSP path is fixed-order. UI must not imply live chain reordering before a real bounded chain engine is implemented.
- CI build and DSP tests are required; successful CI is not a substitute for FL Studio/Ableton testing.

## Implementation order

1. Build the compact screen/navigation framework while retaining the legacy editor as a safe fallback.
2. Integrate supplied chassis/display/knob/footswitch artwork and calibrate the knob pivot and travel.
3. Add dynamic screen parameter editors and APVTS-bound physical encoder assignments.
4. Add footswitch actions with explicit state feedback and click-free transitions.
5. Add preset persistence and safe state migration.
6. Implement a bounded chain engine before enabling visual reordering.
