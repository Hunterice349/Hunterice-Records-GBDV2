# HUNTERICE GP

A Windows-first VST3 guitar multi-effects processor inspired by compact hardware units such as the Valeton GP-5, with an original Hunterice Records identity and interface.

## Stage 1 — Foundation

- JUCE 8 / C++17 project using CMake.
- Windows x64 VST3 build through GitHub Actions.
- Mono and stereo audio layouts.
- Parameter state persistence.
- Initial dark hardware-inspired interface.
- Input and output gain controls.
- Real-time safe basic audio processing (no allocations or blocking calls in the audio callback).

## Planned signal architecture

Input → Gate → Stomp effects → Amplifier → Cabinet / IR → Modulation → Delay → Reverb → Output.

The signal chain will be modular and reorderable. Effects will be added in later stages after the plugin foundation is built and validated.

## Build

Use CMake 3.22+ and a supported Visual Studio C++ toolchain:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target HUNTERICE_GP_VST3
```

JUCE is fetched at configure time from its pinned upstream tag.
