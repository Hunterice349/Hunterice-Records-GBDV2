# HUNTERICE GP — Architecture

## Product target

An original hardware-inspired guitar multi-effects VST3 for Windows, with FL Studio as the primary validation host.

## Audio flow

`Input → Input stage → Gate → Stomp → Amp → Cabinet/IR → Modulation → Delay → Reverb → Output`

The first release will use a fixed, understandable chain. The engine is designed so later stages can introduce movable effect blocks without rewriting the plugin shell.

## Layers

- **Plugin shell:** JUCE AudioProcessor, buses, host parameters, state serialization.
- **DSP layer:** independent effect processors with prepare/process/reset lifecycle.
- **Chain layer:** owns effect order, bypass, and parameter routing.
- **Preset layer:** versioned ValueTree state, later with factory/user preset browser.
- **Presentation layer:** hardware-inspired UI, independent of DSP implementation.

## Real-time rules

- No heap allocation, file access, locks, logging, or network activity in processBlock.
- Load IR files and prepare convolution outside the audio callback.
- Smooth parameters that can cause discontinuities.
- Handle mono and stereo layouts deliberately.
- Preserve host automation and plugin state across sessions.

## Stage plan

1. **Foundation:** buildable VST3 shell, input/output gain, state persistence, CI.
2. **Core guitar input:** input meter, noise gate, compressor, parameter smoothing.
3. **Drive and amp:** overdrive/distortion and first amp model.
4. **Cabinet:** convolution engine and user IR loading.
5. **Time/modulation:** chorus, delay, reverb.
6. **Signal-chain UX:** reorderable blocks, bypass, presets and MIDI mapping.
7. **Polish:** visual assets, accessibility, CPU/latency checks and DAW validation.

## Compatibility

Windows x64 VST3 first. Validate in FL Studio before expanding host support. Installer and asset paths must not assume the system drive.
