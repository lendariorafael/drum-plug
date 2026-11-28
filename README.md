# Drum Plug

A JUCE-based VST3 drum-loop generator for FL Studio on Windows.

## Current foundation

- Four genre profiles: Afrobeats, Trap, R&B and Zouk.
- 16-step pattern generation with genre-specific rhythmic rules.
- Independent lock state for Kick, Snare / Clap, Hi-Hats, Percussion and Shaker.
- Regeneration changes only unlocked lanes.
- Audio playback inside the plugin.
- MIDI export and separate WAV stem export.
- Lightweight procedural drum synthesis; no large sample library or GPU required.

## Build

Requirements:
- Windows 10/11 64-bit
- Visual Studio 2022 with **Desktop development with C++**
- CMake 3.22+
- Internet connection for the first configure (JUCE is fetched by CMake)

From a Developer PowerShell:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

The VST3 bundle is produced under `build/DrumPlug_artefacts/Release/VST3`.

Copy the generated `.vst3` bundle to the user VST3 folder if needed:
`%LOCALAPPDATA%\Programs\Common\VST3`

Then open FL Studio, run Plugin Manager and scan for new plugins.

## Notes

This is the initial working foundation, not a finished commercial instrument. The sound engine currently uses synthesized drum voices. A curated, properly licensed sample library, richer genre presets, pattern variation controls, user sample import and deeper MIDI-host integration are planned next.
