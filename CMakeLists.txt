cmake_minimum_required(VERSION 3.22)

project(KameehBpmKeyDetector VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        9.0.7
    GIT_SHALLOW    TRUE
)

FetchContent_Declare(
    minibpm
    GIT_REPOSITORY https://github.com/breakfastquay/minibpm.git
    GIT_TAG        43de9911eee6ebad20454732223dc141b73a9e6f
)

FetchContent_MakeAvailable(JUCE)

FetchContent_GetProperties(minibpm)
if(NOT minibpm_POPULATED)
    FetchContent_Populate(minibpm)
endif()

# Suppress strict warning flags on third-party MiniBpm.cpp while keeping strict warnings on Source/
set_source_files_properties(
    ${minibpm_SOURCE_DIR}/src/MiniBpm.cpp
    PROPERTIES COMPILE_OPTIONS "-w"
)

juce_add_plugin(KameehBpmKeyDetector
    COMPANY_NAME                "Kameeh Audio Labs"
    BUNDLE_ID                   "com.kameehaudiolabs.bpmkeydetector"
    COMPANY_WEBSITE             "https://instagram.com/kameeh_"
    PLUGIN_MANUFACTURER_CODE    KmAu
    PLUGIN_CODE                 Kbkd
    FORMATS                     VST3 AU Standalone
    PLUGIN_NAME                 "KAMEEH // BPM & KEY DETECTOR"
    PRODUCT_NAME                "Kameeh BPM Key Detector"
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE
)

target_sources(KameehBpmKeyDetector
    PRIVATE
        ${minibpm_SOURCE_DIR}/src/MiniBpm.cpp
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/DSP/AnalysisData.h
        Source/DSP/BpmDetector.cpp
        Source/DSP/BpmDetector.h
        Source/DSP/KeyDetector.cpp
        Source/DSP/KeyDetector.h
        Source/DSP/AudioFileAnalyzer.cpp
        Source/DSP/AudioFileAnalyzer.h
        Source/UI/KameehTheme.h
        Source/UI/KameehLookAndFeel.cpp
        Source/UI/KameehLookAndFeel.h
        Source/UI/HeaderBarComponent.h
        Source/UI/DropInputPanel.h
        Source/UI/TempoPanel.h
        Source/UI/TonalityPanel.h
        Source/UI/WaveformSection.h
)

target_include_directories(KameehBpmKeyDetector
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
    PRIVATE
        ${minibpm_SOURCE_DIR}/src
)

target_compile_definitions(KameehBpmKeyDetector
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(KameehBpmKeyDetector
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)

option(KAMEEH_BUILD_TESTS "Build DSP unit tests" ON)

if(KAMEEH_BUILD_TESTS)
    enable_testing()

    juce_add_console_app(KameehDspTests
        PRODUCT_NAME "KameehDspTests"
    )

    target_sources(KameehDspTests
        PRIVATE
            Tests/DspEngineTests.cpp
            ${minibpm_SOURCE_DIR}/src/MiniBpm.cpp
            Source/DSP/BpmDetector.cpp
            Source/DSP/KeyDetector.cpp
            Source/DSP/AudioFileAnalyzer.cpp
    )

    target_include_directories(KameehDspTests
        PRIVATE
            ${CMAKE_CURRENT_SOURCE_DIR}/Source
            ${minibpm_SOURCE_DIR}/src
    )

    target_compile_definitions(KameehDspTests
        PRIVATE
            JUCE_USE_MP3AUDIOFORMAT=1
            JUCE_WEB_BROWSER=0
            JUCE_USE_CURL=0
    )

    target_link_libraries(KameehDspTests
        PRIVATE
            juce::juce_core
            juce::juce_audio_basics
            juce::juce_audio_formats
            juce::juce_dsp
            juce::juce_events
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags
    )

    add_test(NAME KameehDspTests COMMAND KameehDspTests)
endif()

option(KAMEEH_BUILD_SNAPSHOT_TOOL "Build headless UI snapshot utility for visual verification" OFF)

if(KAMEEH_BUILD_SNAPSHOT_TOOL)
    juce_add_gui_app(KameehSnapshotTool
        PRODUCT_NAME "KameehSnapshotTool"
    )

    target_sources(KameehSnapshotTool
        PRIVATE
            Tools/RenderSnapshot.cpp
    )

    target_link_libraries(KameehSnapshotTool
        PRIVATE
            KameehBpmKeyDetector
            juce::juce_gui_basics
            juce::juce_graphics
    )
endif()
