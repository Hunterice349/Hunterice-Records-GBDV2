# GBDV 2 — Product and Interface Architecture

Status: consolidated design baseline. A first compact screen-driven editor scaffold is implemented and CI-verified in build #214, with 27 existing DSP parameter pages and twelve APVTS-linked controls; the legacy interface remains available as a fallback. The dynamic chain engine, independent chain instances, functional PRESET / EFFECT / CHAIN encoders, preset browser and production-artwork integration are not yet implemented. The UI migration must remain staged and retain the legacy fallback.

## Product direction

GBDV 2 is a compact, screen-led multi-effects processor for guitar, bass and vocals. It must remain compact inside FL Studio and other DAWs. The interface is inspired by the workflow of a physical multi-effects unit, not a copy of a particular product.

The product is organized around a small number of multi-purpose effect modules. Each module contains several algorithms and modes, including combined modes. The catalogue should not become a long list of near-identical individual pedals.

Existing working DSP must be preserved. New architecture is additive and introduced in tested milestones. Keep the legacy editor available as a fallback until the replacement UI is complete and validated.

## Physical face layout

Target layout, top to bottom:

1. Compact colour display.
2. Three large encoders:
   - **PRESET** — browse/select firmware-style sound presets.
   - **EFFECT** — browse the effect-module library; press to add the selected module to the chain.
   - **CHAIN** — select a specific instance in the active chain; press to request removal of that instance, with visible confirmation/undo protection.
3. Twelve small context-sensitive parameter encoders. They map to up to twelve parameters of the selected module/mode. Unused controls are visibly inactive. More than twelve parameters are available through additional screen pages.
4. One footswitch at the bottom.

Use the user's supplied chassis, display, knob and footswitch artwork as actual image layers when received. Do not approximate supplied production artwork. The plugin window is compact by default, scales proportionally, and remembers a validated last size.

## Screen and navigation

The display must show:
- preset name and whether the current sound differs from its original preset;
- complete chain, selected instance, order, active/bypass status;
- effect library and module modes;
- up to twelve parameter names, values, units and control assignments;
- clear encoder press actions and confirmation prompts;
- system and input/output information.

The three large encoder assignments remain fixed. Encoder presses must have clear on-screen feedback. EFFECT press adds an instance. CHAIN press requests removal of the selected instance; accidental removal must be recoverable by undo or confirmation. LEFT/RIGHT screen actions move the selected chain instance one position when chain reordering is supported.

## Module-based effect library

The library is grouped into multi-algorithm modules. Initial module families:

- **DRIVE** — overdrive, distortion, fuzz, soft/hard clipping, saturation, transistor/tube-inspired modes and combinations.
- **MODULATOR** — chorus, flanger, phaser, vibrato, tremolo, ring modulation, rotary and dual/triple/custom combinations.
- **SPACE / TIME** — room, hall, plate, spring-style ambience, shimmer-style modes, tape/analog/digital delay and delay+reverb combinations.
- **DYNAMICS / EQ** — compressor, multiband compressor, limiter, gate, expander, de-esser, equalizer, exciter and transient shaping.
- **AMP / CAB / MIC** — a composite module with independently selectable amplifier model, cabinet/speaker model and microphone model/position.
- **PITCH / HARMONY** — octave up/down, pitch shifting, detune, harmonization and pitch-based special effects.
- **BASS** — bass-oriented processing and voicings, including bass octave, low-frequency drive, bass envelope/filter options and bass dynamics.
- **VOCAL** — dedicated vocal processor described below.
- **UTILITY / STEREO** — routing, width, pan, phase and utility processing.

These are module families, not a promise that every named algorithm is already implemented. Each algorithm must be implemented and tested before being exposed as a working mode.

## Multi-mode and combined algorithms

A module can expose single, dual, triple and custom modes. Example MODULATOR modes include Chorus, Flanger, Phaser, Vibrato, Tremolo, Ring Mod, Chorus+Flanger, Tremolo+Vibrato and user-defined combinations.

Shared controls such as Rate, Depth and Mix should remain consistent where technically meaningful. Mode-specific parameters are dynamically assigned to the twelve encoders and screen. Combined modes expose independent amount/level controls for their component algorithms, plus shared controls where appropriate.

Do not fake combinations by merely renaming one algorithm. Each combined mode must run its actual component DSP in a documented order, with stable gain staging and bounded CPU use.

## Vocal processor

Add a dedicated **VOCAL** module with its own mode catalogue and parameter pages. Planned feature groups:

- Pitch correction / Auto-Tune-style correction, with key/scale selection, correction strength, speed and humanize controls.
- Pitch shifting and octave/harmony voices.
- Formant shifting and voice-character transformations, including higher/lower and stylized character modes.
- Creative vocal transformations: robotic, alien, monster/zombie-like, synthetic, whisper/telephone/radio-style textures where technically appropriate.
- Vocal dynamics: compressor, de-esser, gate/expander and level control.
- Vocal space: delay, reverb, doubling and stereo placement.

Pitch and formant must be separate concepts: pitch shift changes fundamental pitch; formant processing changes vocal-tract resonance/character. Avoid promising natural gender conversion at every range; quality depends on algorithm, source and latency. Real-time modes must have explicit latency/quality choices and safe CPU limits. Do not imitate a specific real person's voice.

## Bass, pitch and Rhodes-like motion

Add bass-specific modes without removing the shared guitar modules. Add octave and pitch-shift functionality as dedicated algorithms.

Add a new creative stereo motion effect inspired by the floating, wide, slowly moving character associated with a Rhodes-style stereo experience, while retaining the input instrument's own tone. It must not simply be another chorus or flanger preset. Explore independent pitch/time modulation, stereo image movement, phase relationships and depth/space cues; name and tune it as a distinct effect. Keep mono compatibility and avoid uncontrolled phase cancellation.

## Chain model and repeated instances

- A chain entry is an independent effect-module instance with a unique instance ID, selected mode, parameters and bypass state.
- The same module and same mode may appear multiple times. Three Fuzz instances, multiple Drives or multiple Modulators are valid.
- No artificial one-instance-per-type restriction.
- The chain engine must use a practical configurable maximum instance count and CPU/memory budget. Never claim literally unlimited simultaneous DSP; show a clear capacity/CPU warning instead of corrupting state or audio.
- Each instance has independent parameter state and bypass.
- Chain order displayed on screen must match actual DSP processing order.
- Do not enable chain reordering in the UI until the real DSP chain engine supports it.
- Repeated instances must be serialized and restored without collisions.

## Bypass and MIX interaction

For modules with a MIX control:
- rotating MIX changes the wet/dry balance;
- left-clicking the MIX control toggles that instance's bypass without changing the stored MIX value or knob position;
- show an unambiguous ON/BYPASS indicator on the module and in the chain;
- switching must be click-free and preserve tails where appropriate;
- bypass state and MIX value are independent and saved independently.

The global footswitch is not one physical switch per effect. Its default role is a clearly indicated global performance bypass (or user-selectable global action in a later stage). Individual effect bypass is controlled through the MIX control click and on-screen status. Avoid ambiguous simultaneous footswitch meanings.

## Preset model

Presets are lightweight parameter-state snapshots, not bundled audio files or samples. They store module instances, modes, chain order and parameter values. The target library is approximately 200–300 factory presets, with room for user presets, while keeping plugin size small.

Loading a factory preset creates an original/base state and a separate working state. Ordinary editing, adding/removing modules and changing parameters modify only the working state. The original preset remains unchanged and can be restored. Users may explicitly save a separate user copy. Do not silently overwrite factory presets.

Preset data must be versioned and migrated safely. Do not load arbitrary external code or audio assets as presets.

## DSP and compatibility requirements

- Preserve existing APVTS parameter IDs, automation and state wherever possible. New instance-based parameters need a stable, versioned parameter/state model.
- Audio callback: no heap allocation, locks, file I/O, blocking calls or UI dependencies.
- Preallocate bounded DSP resources in prepare; use smooth parameter transitions and finite-value guards.
- Keep existing effects working while the architecture is introduced.
- New modes must have DSP tests for silence/unity where applicable, finite output, bounds, transitions, stereo/mono behavior, and representative sound behavior.
- Vocal pitch/formant and high-quality pitch shifting may require explicit latency and quality tradeoffs.
- CI success is not a substitute for testing in FL Studio and other DAWs.

## Safe implementation roadmap

1. Inspect and document existing DSP and APVTS IDs; add regression tests before refactoring.
2. Implement compact screen/navigation UI with three large encoders, twelve parameter encoders and legacy-editor fallback.
3. Add effect-module metadata and dynamic parameter mapping without changing current audio routing.
4. Integrate supplied artwork and calibrate bounded knob travel/pivots.
5. Implement MIX-click bypass and global footswitch behavior with clear indicators.
6. Build a bounded, preallocated chain-instance engine supporting repeated modules; migrate existing fixed effects without removing them.
7. Add preset base/working-copy model, versioned serialization and user preset saving.
8. Consolidate existing algorithms into module modes only after parity tests; add genuine combined modes.
9. Add new pitch/octave, bass and Rhodes-like stereo-motion DSP.
10. Add the VOCAL module in tested milestones: vocal dynamics/space first, then pitch correction, pitch/formant and creative transformations.
11. Add AMP/CAB/MIC composite models and expand model libraries.
12. Run full DSP tests and CI after each substantial grouped milestone; then validate in FL Studio before removing legacy fallback.

## Bounded knob artwork

- Rotation is bounded, not continuous 360-degree rotation.
- Minimum is the left endpoint and maximum is the right endpoint.
- The marker is part of the supplied knob image and rotates with the image.
- Calibrate pivot and travel against the actual supplied artwork; do not assume the geometric centre.
- Each encoder/parameter instance has independent value and rotation.
- Numeric entry and host automation remain available where appropriate.
