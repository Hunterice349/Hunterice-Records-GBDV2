# Compact UI implementation status

## Verified baseline
- Windows x64 VST3 build #212 passed the APVTS compatibility guard, compilation, DSP tests and artifact upload.
- The guard checks that all 186 existing APVTS parameter IDs remain present and unique.
- Existing editor source still constructs the legacy individual-control interface; it is not yet the compact screen-driven interface.
- The processor currently uses a fixed sequential DSP path. It does not yet support a reorderable chain or independently instantiated repeated effects.

## Target layout (design locked)
- Three large encoders: PRESET, EFFECT, CHAIN.
- Twelve context-sensitive parameter encoders and one footswitch.
- Compact colour screen with preset status, complete chain, selected effect, module/mode, parameter names/values, bypass state and navigation feedback.
- Production artwork supplied by the user must be used as actual image layers. Until those files are received, use temporary neutral UI geometry only; do not fabricate replacement production artwork.

## Safe implementation order
1. Build the screen/navigation component independently of the audio callback and keep all legacy APVTS attachments intact.
2. Add a parameter-page adapter that maps only real existing APVTS parameters. Never show an effect mode that has no corresponding DSP implementation.
3. Add encoder interaction and bounded knob travel, with numeric entry and host automation preserved.
4. Add a versioned, bounded effect-chain model and instance state only after the DSP processor can process it safely without allocation, locking or file I/O in the audio callback.
5. Migrate the editor to the compact face only after the new UI and state migration pass CI and DAW validation. Keep a recoverable legacy fallback until then.

## Explicit non-claims
- No dynamic effect insertion, repeated independent instances, chain reordering, 12-knob mapping, firmware preset browser or finished production-artwork interface is claimed as implemented by build #212.
- CI success is not a substitute for loading and testing the VST3 in FL Studio and another DAW.
