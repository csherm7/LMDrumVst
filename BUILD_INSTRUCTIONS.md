# LM Drum Controller — VST3 Plugin

A MIDI controller VST3 plugin for the **Behringer LM Drum** (LinnDrum clone) and **Behringer RD-9** (TR-909 clone). Built with the JUCE framework.

## Features

- **14 drum pads** (LM Drum) / **11 drum pads** (RD-9) — click to trigger MIDI notes
- **Per-voice CC knobs** — Volume, Decay, Tone, Tuning per drum instrument
- **16-step sequencer** (expandable to 32/64 steps) with per-step velocity
- **16 patterns** with copy/clear
- **Swing control** for groove
- **BPM control** (20–300)
- **Machine switching** — flip between LM Drum and RD-9 maps on the fly
- **MIDI channel selection** (1–16)
- **Full state save/recall** — patterns, knobs, and settings persist with your DAW session

## Prerequisites

- **CMake** 3.22+
- A C++17 compiler (Clang, GCC, or MSVC)
- Git (JUCE is fetched automatically via CMake FetchContent)

## Build Instructions

### macOS / Linux

```bash
cd LMDrumController
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```

### Windows (Visual Studio)

```cmd
cd LMDrumController
cmake -B build -G "Visual Studio 17 2022"
cmake --build build --config Release
```

### Output Locations

After building, the VST3 plugin will be in:
- **macOS**: `build/LMDrumController_artefacts/Release/VST3/LM Drum Controller.vst3`
- **Windows**: `build\LMDrumController_artefacts\Release\VST3\LM Drum Controller.vst3`
- **Linux**: `build/LMDrumController_artefacts/Release/VST3/LM Drum Controller.vst3`

A **Standalone** app is also built alongside the VST3, useful for testing without a DAW.

### Install the VST3

Copy the `.vst3` bundle to your system's VST3 folder:
- **macOS**: `~/Library/Audio/Plug-Ins/VST3/`
- **Windows**: `C:\Program Files\Common Files\VST3\`
- **Linux**: `~/.vst3/`

## Usage

1. Load "LM Drum Controller" in your DAW on a MIDI/instrument track
2. Route its MIDI output to your Behringer LM Drum (or RD-9)
3. Select the correct machine and MIDI channel
4. Click pads to trigger sounds, twist knobs to shape parameters
5. Use the step sequencer to program patterns

## MIDI Map Customization

Edit `Source/MidiMaps.h` to adjust note numbers or CC assignments to match your specific firmware version. The maps are defined as simple structs — just change the numbers and rebuild.

## File Structure

```
LMDrumController/
├── CMakeLists.txt              # Build configuration (fetches JUCE automatically)
└── Source/
    ├── MidiMaps.h              # LM Drum + RD-9 MIDI note & CC definitions
    ├── StepSequencer.h/cpp     # 16/32/64-step sequencer engine
    ├── PluginProcessor.h/cpp   # Audio processor (MIDI output, state save)
    ├── PluginEditor.h/cpp      # Main UI (pads, knobs, sequencer grid)
    ├── DrumPadComponent.h/cpp  # Clickable drum pad widget
    └── CCKnobComponent.h/cpp   # Rotary CC knob widget
```
