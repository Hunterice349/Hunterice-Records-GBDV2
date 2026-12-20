# Hunterice Records - GBDV 2

A compact, Windows-first VST3 universal audio multi-processor for guitar, bass, vocals, synthesizers and other audio sources. The product identity and interface are original to Hunterice Records.

## Stage 1 — Foundation

- JUCE 8 / C++17 project using CMake.
- Windows x64 VST3 build through GitHub Actions.
- Mono and stereo audio layouts.
- Parameter state persistence.
- Initial dark hardware-inspired interface.
- Input and output gain controls.
- Real-time safe basic audio processing (no allocations or blocking calls in the audio callback).

## Planned architecture

The plugin is being designed around a modular, reorderable effect chain and a shared effect library. Presets will store compact parameter and chain data rather than audio recordings. Effects will be implemented and validated in stages after the plugin foundation is built and tested in a DAW.

The long-term control layout includes PRESET, LIBRARY, CHAIN SELECT, MASTER, six SMART KNOBS, a POSITION slider, two footswitches and a chain/library screen.

## Build

Use CMake 3.22+ and a supported Visual Studio C++ toolchain:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target HUNTERICE_GBDV_2_VST3
```

JUCE is fetched at configure time from its pinned upstream tag.
