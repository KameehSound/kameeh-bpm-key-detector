# KAMEEH // BPM & KEY DETECTOR

Freeware multi-platform audio plugin (**VST3**, **AU**, **Standalone**) built with **C++20**, **JUCE**, and **CMake**, featuring a minimalist industrial vector interface and high-precision BPM + Tonality (Camelot) detection.

## Project Structure

```text
kameeh-bpm-key-detector/
├── CMakeLists.txt                     # JUCE 9.0.7 + Breakfast Quay MiniBPM via FetchContent (C++20)
├── Source/
│   ├── PluginProcessor.h / .cpp       # Zero-latency pass-through + async file analysis & ValueTree state
│   ├── PluginEditor.h / .cpp          # 760x420 vector chassis, FileDragAndDropTarget, native FileChooser
│   ├── DSP/
│   │   ├── AnalysisData.h             # Analysis states (Idle, Analyzing, Ready, Error) & waveform peaks
│   │   ├── BpmDetector.h / .cpp       # Mono downmix + -45 dBFS RMS Noise Gate + MiniBPM (60–190 BPM)
│   │   ├── KeyDetector.h / .cpp       # 80–4000 Hz bandpass + 8192 Hann FFT Chromagram + Krumhansl-Schmuckler
│   │   └── AudioFileAnalyzer.h / .cpp # Thread-safe background decoder (.wav/.mp3/.aiff/.flac) with cancellation
│   └── UI/
│       ├── KameehTheme.h              # Industrial color palette & technical monospace typography
│       ├── KameehLookAndFeel.h / .cpp # Custom tactile 3D buttons, clipboard/Instagram icons, LEDs, screws
│       ├── HeaderBarComponent.h       # Brand dot, title, DROP/LIVE hardware switch, v1.0.0
│       ├── DropInputPanel.h           # 01 // DROP INPUT: drag highlight, click-to-browse, smart truncation
│       ├── TempoPanel.h               # 02 // TEMPO: real BPM readout, ÷2 / ×2, COPY clipboard, LOCKED LED
│       ├── TonalityPanel.h            # 03 // TONALITY: Key, Camelot 1A–12A / 1B–12B wheel, Relative Key, COPY
│       └── WaveformSection.h          # Real file peak dot-matrix waveform display + orange LED & RESET
├── Tests/
│   └── DspEngineTests.cpp             # Automated DSP unit tests using synthetic WAV tracks
└── Tools/
    └── RenderSnapshot.cpp             # Optional UI snapshot exporter (-DKAMEEH_BUILD_SNAPSHOT_TOOL=ON)
```

## Build & Run DSP Tests

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j
ctest --test-dir build --output-on-failure -V
```
