# KAMEEH // BPM & KEY DETECTOR

Freeware multi-platform audio plugin (**VST3**, **AU**, **Standalone**) built with **C++20**, **JUCE**, and **CMake**, featuring a minimalist industrial vector interface.

## Project Structure

```text
kameeh-bpm-key-detector/
├── CMakeLists.txt
├── Source/
│   ├── PluginProcessor.h / .cpp      # Zero-latency pure audio pass-through + plugin state
│   ├── PluginEditor.h / .cpp         # 760x420 fixed vector chassis, 4 corner screws, footer
│   ├── DSP/
│   │   └── AnalysisData.h            # Analysis state model (Phase 1 placeholders -> Phase 2/3 DSP)
│   └── UI/
│       ├── KameehTheme.h             # Industrial color palette & technical monospace typography
│       ├── KameehLookAndFeel.h / .cpp# Custom vector buttons, clipboard icons, switches & LEDs
│       ├── HeaderBarComponent.h      # Title, orange dot, DROP/LIVE hardware switch, v1.0.0
│       ├── DropInputPanel.h          # 01 // DROP INPUT (cassette vector, drag & drop / live status)
│       ├── TempoPanel.h              # 02 // TEMPO (BPM display, ÷2 / ×2, COPY clipboard, LOCKED LED)
│       ├── TonalityPanel.h           # 03 // TONALITY (Key, 8A circle, relative key, Camelot wheel, COPY)
│       └── WaveformSection.h         # Dot-matrix waveform display + orange LED & RESET button
└── Tools/
    └── RenderSnapshot.cpp            # Optional UI snapshot exporter (-DKAMEEH_BUILD_SNAPSHOT_TOOL=ON)
```

## Build Instructions

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
```
