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

FetchContent_MakeAvailable(JUCE)

juce_add_plugin(KameehBpmKeyDetector
    COMPANY_NAME                "Kameeh Audio Labs"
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
        Source/PluginProcessor.cpp
        Source/PluginProcessor.h
        Source/PluginEditor.cpp
        Source/PluginEditor.h
        Source/DSP/AnalysisData.h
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
)

target_compile_definitions(KameehBpmKeyDetector
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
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
